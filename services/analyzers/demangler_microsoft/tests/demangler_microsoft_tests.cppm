// Verifies the native Microsoft demangler subset and analyzer output against decorated-symbol fixtures.

module;

#include <gtest/gtest.h>

export module demangler_microsoft_tests;

import analyzer_demangler_microsoft;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies member and static MSVC signatures, including the implicit member receiver.
TEST(MicrosoftDemanglerTest, ParsesMemberAndStaticFunctions) {
    const MicrosoftDemangler demangler;
    const auto member = demangler.demangle("?add@Calculator@fixture@@QEAAHHH@Z");
    ASSERT_TRUE(member.valid);
    EXPECT_EQ(member.short_name, "add");
    EXPECT_EQ(member.namespace_name, "fixture::Calculator");
    EXPECT_EQ(member.calling_convention, "__cdecl");
    EXPECT_EQ(member.return_type, "int");
    ASSERT_EQ(member.parameter_types.size(), 3U);
    EXPECT_EQ(member.parameter_types[0], "Calculator *");
    EXPECT_EQ(member.parameter_types[1], "int");
    EXPECT_EQ(member.parameter_types[2], "int");

    const auto static_member = demangler.demangle("?scale@Calculator@fixture@@SAHH@Z");
    ASSERT_TRUE(static_member.valid);
    EXPECT_EQ(static_member.calling_convention, "__cdecl");
    EXPECT_EQ(static_member.parameter_types, std::vector<std::string>{"int"});

    const auto global = demangler.demangle("?convert@@YAHH@Z");
    ASSERT_TRUE(global.valid);
    EXPECT_TRUE(global.function);
    EXPECT_EQ(global.short_name, "convert");
    EXPECT_TRUE(global.namespace_name.empty());
    EXPECT_EQ(global.return_type, "int");
    EXPECT_EQ(global.parameter_types, std::vector<std::string>{"int"});

    const auto pointer_back_reference = demangler.demangle("?copy@@YAXPAH0@Z");
    ASSERT_TRUE(pointer_back_reference.valid);
    EXPECT_EQ(pointer_back_reference.parameter_types, (std::vector<std::string>{"int *", "int *"}));

    const auto primitive_back_reference = demangler.demangle("?bad@@YAXH0@Z");
    EXPECT_FALSE(primitive_back_reference.valid);

    const auto constructor = demangler.demangle("??0Calculator@fixture@@QEAA@XZ");
    ASSERT_TRUE(constructor.valid);
    EXPECT_TRUE(constructor.function);
    EXPECT_EQ(constructor.short_name, "Calculator");
    EXPECT_EQ(constructor.namespace_name, "fixture::Calculator");
    EXPECT_EQ(constructor.class_name, "Calculator");
    EXPECT_EQ(constructor.return_type, "void");
    ASSERT_EQ(constructor.parameter_types.size(), 1U);
    EXPECT_EQ(constructor.parameter_types.front(), "Calculator *");

    const auto global_data = demangler.demangle("?value@Calculator@fixture@@3HA");
    ASSERT_TRUE(global_data.valid);
    EXPECT_FALSE(global_data.function);
    EXPECT_EQ(global_data.short_name, "value");
    EXPECT_EQ(global_data.namespace_name, "fixture::Calculator");

    const auto virtual_table = demangler.demangle("??_7Calculator@fixture@@6B@");
    ASSERT_TRUE(virtual_table.valid);
    EXPECT_EQ(virtual_table.short_name, "vftable");
    EXPECT_EQ(virtual_table.namespace_name, "fixture::Calculator");
}

/// Verifies tagged Ghidra operator vectors and the Microsoft wrapper's default tag suppression.
TEST(MicrosoftDemanglerTest, ParsesGhidraOperatorOverloadVectors) {
    const MicrosoftDemangler demangler;
    // The upstream MDMang renderer defaults to tags; MicrosoftDemanglerOptions deliberately defaults to removing them.
    const MicrosoftDemanglerOptions raw_mdmang_output{true, true};
    const auto plus_with_class_parameter = demangler.demangle("??HFoo@@QAE?AV0@V0@@Z", raw_mdmang_output);
    ASSERT_TRUE(plus_with_class_parameter.valid);
    EXPECT_TRUE(plus_with_class_parameter.function);
    EXPECT_EQ(plus_with_class_parameter.short_name, "operator+");
    EXPECT_EQ(plus_with_class_parameter.qualified_name, "Foo::operator+");
    EXPECT_EQ(plus_with_class_parameter.class_name, "Foo");
    EXPECT_EQ(plus_with_class_parameter.calling_convention, "__thiscall");
    EXPECT_EQ(plus_with_class_parameter.return_type, "class Foo");
    EXPECT_EQ(plus_with_class_parameter.parameter_types, (std::vector<std::string>{"Foo *", "class Foo"}));

    const auto plus_with_integer_parameter = demangler.demangle("??HFoo@@QAE?AV0@H@Z", raw_mdmang_output);
    ASSERT_TRUE(plus_with_integer_parameter.valid);
    EXPECT_EQ(plus_with_integer_parameter.short_name, "operator+");
    EXPECT_EQ(plus_with_integer_parameter.return_type, "class Foo");
    EXPECT_EQ(plus_with_integer_parameter.parameter_types, (std::vector<std::string>{"Foo *", "int"}));

    const auto compound_assignment = demangler.demangle("??_4Foo@@QAEHH@Z", raw_mdmang_output);
    ASSERT_TRUE(compound_assignment.valid);
    EXPECT_EQ(compound_assignment.short_name, "operator&=");

    const auto array_allocation = demangler.demangle("??_UFoo@@SAPAXI@Z", raw_mdmang_output);
    ASSERT_TRUE(array_allocation.valid);
    EXPECT_EQ(array_allocation.short_name, "operator new[]");
    EXPECT_EQ(array_allocation.return_type, "void *");
    EXPECT_EQ(array_allocation.parameter_types, (std::vector<std::string>{"unsigned int"}));

    const auto global_plus = demangler.demangle("??H@YAHHH@Z", raw_mdmang_output);
    ASSERT_TRUE(global_plus.valid);
    EXPECT_EQ(global_plus.short_name, "operator+");
    EXPECT_TRUE(global_plus.namespace_name.empty());
    EXPECT_EQ(global_plus.return_type, "int");
    EXPECT_EQ(global_plus.parameter_types, (std::vector<std::string>{"int", "int"}));

    const auto wrapper_default = demangler.demangle("??HFoo@@QAE?AV0@V0@@Z");
    ASSERT_TRUE(wrapper_default.valid);
    EXPECT_EQ(wrapper_default.parameter_types, (std::vector<std::string>{"Foo *", "Foo"}));

    const auto unsupported_cast = demangler.demangle("??BFoo@@QAEHXZ");
    EXPECT_FALSE(unsupported_cast.valid);
}

/// Verifies Ghidra's x86 MFC method vector skips this-pointer modifiers before its actual convention and types.
TEST(MicrosoftDemanglerTest, ParsesGhidraMemberFunctionVector) {
    const MicrosoftDemangler demangler;
    const auto method = demangler.demangle("?InvokeHelperV@COleDispatchDriver@@QAEXJGGPAXPBEPAD@Z");

    ASSERT_TRUE(method.valid);
    EXPECT_EQ(method.calling_convention, "__thiscall");
    EXPECT_EQ(method.return_type, "void");
    ASSERT_EQ(method.parameter_types.size(), 7U);
    EXPECT_EQ(method.parameter_types[0], "COleDispatchDriver *");
    EXPECT_EQ(method.parameter_types[2], "unsigned short");
    EXPECT_EQ(method.parameter_types[5], "unsigned char const *");
    EXPECT_EQ(method.parameter_types[6], "char *");
}

/// Verifies tagged upstream template vectors and the wrapper-default spelling of complex function parameters.
TEST(MicrosoftDemanglerTest, ParsesGhidraPrimitiveTemplateVectors) {
    const MicrosoftDemangler demangler;
    const MicrosoftDemanglerOptions raw_mdmang_output{true, true};
    const auto templated_data = demangler.demangle("?Ti@@3V?$Tc@H@@A");
    ASSERT_TRUE(templated_data.valid);
    EXPECT_EQ(templated_data.short_name, "Ti");
    EXPECT_EQ(templated_data.data_type, "class Tc<int>");

    const auto templated_function = demangler.demangle("??$name0@D@name1@@YAIPAD0PBD1PBUname2@@@Z", raw_mdmang_output);
    ASSERT_TRUE(templated_function.valid);
    EXPECT_EQ(templated_function.short_name, "name0<char>");
    EXPECT_EQ(templated_function.namespace_name, "name1");
    EXPECT_EQ(templated_function.qualified_name, "name1::name0<char>");
    EXPECT_EQ(templated_function.return_type, "unsigned int");
    ASSERT_EQ(templated_function.parameter_types.size(), 5U);
    EXPECT_EQ(templated_function.parameter_types[0], "char *");
    EXPECT_EQ(templated_function.parameter_types[1], "char *");
    EXPECT_EQ(templated_function.parameter_types[2], "char const *");
    EXPECT_EQ(templated_function.parameter_types[3], "char const *");
    EXPECT_EQ(templated_function.parameter_types[4], "struct name2 const *");

    const auto wrapper_default = demangler.demangle("??$name0@D@name1@@YAIPAD0PBD1PBUname2@@@Z");
    ASSERT_TRUE(wrapper_default.valid);
    EXPECT_EQ(wrapper_default.parameter_types[4], "name2 const *");
}

/// Verifies nested UDT templates preserve upstream tags when requested and strip argument tags by wrapper default.
TEST(MicrosoftDemanglerTest, ParsesGhidraNestedTemplateTypeVector) {
    const MicrosoftDemangler demangler;
    const MicrosoftDemanglerOptions raw_mdmang_output{true, true};
    const auto nested_template = demangler.demangle("?Ti@@3V?$Tc@V?$Tb@H@@@@A", raw_mdmang_output);

    ASSERT_TRUE(nested_template.valid);
    EXPECT_EQ(nested_template.short_name, "Ti");
    EXPECT_EQ(nested_template.data_type, "class Tc<class Tb<int> >");

    const auto wrapper_default = demangler.demangle("?Ti@@3V?$Tc@V?$Tb@H@@@@A");
    ASSERT_TRUE(wrapper_default.valid);
    EXPECT_EQ(wrapper_default.data_type, "class Tc<Tb<int> >");

    const auto truncated_template = demangler.demangle("?Ti@@3V?$Tc@V?$Tb@H@@A");
    EXPECT_FALSE(truncated_template.valid);
}

/// Verifies tagged template back-references and untagged wrapper output both reuse the prior complex argument.
TEST(MicrosoftDemanglerTest, ParsesGhidraTemplateArgumentBackReference) {
    const MicrosoftDemangler demangler;
    const MicrosoftDemanglerOptions raw_mdmang_output{true, true};
    const auto repeated_argument = demangler.demangle("?Ti@@3V?$Tc@V?$Tb@H@@0@@A", raw_mdmang_output);

    ASSERT_TRUE(repeated_argument.valid);
    EXPECT_EQ(repeated_argument.data_type, "class Tc<class Tb<int>, class Tb<int> >");

    const auto wrapper_default = demangler.demangle("?Ti@@3V?$Tc@V?$Tb@H@@0@@A");
    ASSERT_TRUE(wrapper_default.valid);
    EXPECT_EQ(wrapper_default.data_type, "class Tc<Tb<int>, Tb<int> >");

    // The template list has only one prior complex argument, so index one must not alias or invent a type.
    EXPECT_FALSE(demangler.demangle("?Ti@@3V?$Tc@V?$Tb@H@@1@@A").valid);
}
/// Verifies MicrosoftDemangler's default encoded-anonymous-namespace option uses Ghidra's canonical spelling.
TEST(MicrosoftDemanglerTest, NormalizesEncodedAnonymousNamespaces) {
    const MicrosoftDemangler demangler;
    const auto virtual_table = demangler.demangle("??_7a@?A0xfedcba98@b@@6B@");

    ASSERT_TRUE(virtual_table.valid);
    EXPECT_EQ(virtual_table.short_name, "vftable");
    EXPECT_EQ(virtual_table.namespace_name, "b::_anon_FEDCBA98::a");
    EXPECT_EQ(virtual_table.qualified_name, "b::_anon_FEDCBA98::a::vftable");

    // This longer upstream vector carries vftable owner back-references after the qualified name.
    const auto owner_backreferences = demangler.demangle("??_7a@?A0xfedcba98@b@@6B012@01@@");
    ASSERT_TRUE(owner_backreferences.valid);
    EXPECT_EQ(owner_backreferences.namespace_name, "b::_anon_FEDCBA98::a");
    EXPECT_EQ(owner_backreferences.qualified_name, "b::_anon_FEDCBA98::a::vftable");

    const auto local = demangler.demangle("?value@?A0xabc@b@@3HA");
    ASSERT_TRUE(local.valid);
    EXPECT_EQ(local.namespace_name, "b::_anon_00000ABC");

    const auto generic_namespace =
        demangler.demangle("??_7a@?A0xfedcba98@b@@6B@", MicrosoftDemanglerOptions{false, false});
    ASSERT_TRUE(generic_namespace.valid);
    EXPECT_EQ(generic_namespace.namespace_name, "b::anonymous namespace::a");
    EXPECT_EQ(generic_namespace.qualified_name, "b::anonymous namespace::a::vftable");

    // Ghidra rejects a vftable whose type-information suffix is absent or malformed.
    EXPECT_FALSE(demangler.demangle("??_7Calculator@fixture@@6B").valid);
    EXPECT_FALSE(demangler.demangle("??_7Calculator@fixture@@garbage").valid);
    EXPECT_FALSE(demangler.demangle("??_7Calculator@fixture@@6Bgarbage@@").valid);
}

/// Verifies Microsoft output options independently control UDT tags on template and function arguments.
TEST(MicrosoftDemanglerTest, HonorsUdtArgumentTypeTagOption) {
    const MicrosoftDemangler demangler;
    const std::string_view decorated_template = "?Ti@@3V?$Tc@V?$Tb@H@@@@A";
    const auto tagged_template = demangler.demangle(decorated_template, MicrosoftDemanglerOptions{true, true});
    const auto untagged_template = demangler.demangle(decorated_template, MicrosoftDemanglerOptions{true, false});
    ASSERT_TRUE(tagged_template.valid);
    ASSERT_TRUE(untagged_template.valid);
    EXPECT_EQ(tagged_template.data_type, "class Tc<class Tb<int> >");
    EXPECT_EQ(untagged_template.data_type, "class Tc<Tb<int> >");

    const std::string_view decorated_argument = "?take@@YAXVThing@@@Z";
    const auto tagged_argument = demangler.demangle(decorated_argument, MicrosoftDemanglerOptions{true, true});
    const auto untagged_argument = demangler.demangle(decorated_argument, MicrosoftDemanglerOptions{true, false});
    ASSERT_TRUE(tagged_argument.valid);
    ASSERT_TRUE(untagged_argument.valid);
    EXPECT_EQ(tagged_argument.parameter_types, (std::vector<std::string>{"class Thing"}));
    EXPECT_EQ(untagged_argument.parameter_types, (std::vector<std::string>{"Thing"}));
}

/// Verifies Ghidra's default trailing-input rejection and its explicit permissive processing option.
TEST(MicrosoftDemanglerTest, HonorsRemainingCharacterOption) {
    MicrosoftDemangler demangler;
    const auto decorated = "?convert@@YAHH@Ztrailing";

    EXPECT_FALSE(demangler.demangle(decorated).valid);
    EXPECT_TRUE(demangler.demangle(decorated, MicrosoftDemanglerOptions{true, false, false}).valid);
}

/// Verifies Ghidra's demangleType vector preserves the UDT tag and reverses encoded namespace components.
TEST(MicrosoftDemanglerTest, ParsesGhidraTaggedTypeVector) {
    const MicrosoftDemangler demangler;
    EXPECT_EQ(demangler.demangle_type(".?AUname0@name1@@"), std::optional<std::string>{"struct name1::name0"});
    EXPECT_EQ(demangler.demangle_type(".?AVThing@scope@@"), std::optional<std::string>{"class scope::Thing"});
    EXPECT_EQ(demangler.demangle_type(".?AW4Mode@scope@@"), std::optional<std::string>{"enum scope::Mode"});
    EXPECT_FALSE(demangler.demangle_type(".?AXname0@name1@@"));
    EXPECT_FALSE(demangler.demangle_type(".?AUunterminated@name1@"));
}

/// Verifies standard operator IDs map to the spellings declared by Ghidra's MDSpecialName parser.
TEST(MicrosoftDemanglerTest, MapsSupportedOperatorCodes) {
    const MicrosoftDemangler demangler;
    const std::array<std::pair<std::string_view, std::string_view>, 36> expected{{
        {"2", "operator new"}, {"3", "operator delete"}, {"4", "operator="},   {"5", "operator>>"},
        {"6", "operator<<"},   {"7", "operator!"},       {"8", "operator=="},  {"9", "operator!="},
        {"A", "operator[]"},   {"C", "operator->"},      {"D", "operator*"},   {"E", "operator++"},
        {"F", "operator--"},   {"G", "operator-"},       {"H", "operator+"},   {"I", "operator&"},
        {"J", "operator->*"},  {"K", "operator/"},       {"L", "operator%"},   {"M", "operator<"},
        {"N", "operator<="},   {"O", "operator>"},       {"P", "operator>="},  {"Q", "operator,"},
        {"R", "operator()"},   {"S", "operator~"},       {"T", "operator^"},   {"U", "operator|"},
        {"V", "operator&&"},   {"W", "operator||"},      {"X", "operator*="},  {"Y", "operator+="},
        {"Z", "operator-="},   {"_0", "operator/="},     {"_1", "operator%="}, {"_2", "operator>>="},
    }};
    for (const auto& [code, spelling] : expected) {
        const std::string mangled = "??" + std::string(code) + "Foo@@QAEHXZ";
        const auto symbol = demangler.demangle(mangled);
        ASSERT_TRUE(symbol.valid) << mangled;
        EXPECT_EQ(symbol.short_name, spelling) << mangled;
    }

    const std::array<std::pair<std::string_view, std::string_view>, 5> remaining{{
        {"_3", "operator<<="},
        {"_4", "operator&="},
        {"_5", "operator|="},
        {"_6", "operator^="},
        {"_V", "operator delete[]"},
    }};
    for (const auto& [code, spelling] : remaining) {
        const std::string mangled = "??" + std::string(code) + "Foo@@QAEHXZ";
        const auto symbol = demangler.demangle(mangled);
        ASSERT_TRUE(symbol.valid) << mangled;
        EXPECT_EQ(symbol.short_name, spelling) << mangled;
    }
    const auto array_allocation = demangler.demangle("??_UFoo@@SAPAXI@Z");
    ASSERT_TRUE(array_allocation.valid);
    EXPECT_EQ(array_allocation.short_name, "operator new[]");
}

/// Verifies convention codes map to the same convention names as Ghidra's MDCallingConvention parser.
TEST(MicrosoftDemanglerTest, MapsOriginalCallingConventionCodes) {
    const MicrosoftDemangler demangler;
    const std::array<std::pair<char, std::string_view>, 26> expected{{
        {'A', "__cdecl"},
        {'B', "__cdecl"},
        {'C', "__pascal"},
        {'D', "__pascal"},
        {'E', "__thiscall"},
        {'F', "__thiscall"},
        {'G', "__stdcall"},
        {'H', "__stdcall"},
        {'I', "__fastcall"},
        {'J', "__fastcall"},
        {'K', ""},
        {'L', ""},
        {'M', "__clrcall"},
        {'N', "__clrcall"},
        {'O', "__eabi"},
        {'P', "__eabi"},
        {'Q', "__vectorcall"},
        {'R', "__vectorcall"},
        {'S', "__swift_1"},
        {'T', "__swift_1"},
        {'U', "__swift_2"},
        {'V', "__swift_2"},
        {'W', "__swiftasynccall"},
        {'X', "__swiftasynccall"},
        {'Y', ""},
        {'Z', ""},
    }};

    for (const auto& [code, convention] : expected) {
        const std::string mangled = std::string("?convention@@Y") + code + "AHH@Z";
        const auto function = demangler.demangle(mangled);
        ASSERT_TRUE(function.valid) << mangled;
        EXPECT_EQ(function.calling_convention, convention) << mangled;
    }
}

/// Verifies truncated function encodings are rejected instead of applying a plausible partial name.
TEST(MicrosoftDemanglerTest, RejectsIncompleteFunctionEncoding) {
    const MicrosoftDemangler demangler;
    const auto incomplete = demangler.demangle("?broken@@YAH");
    EXPECT_FALSE(incomplete.valid);
    EXPECT_FALSE(incomplete.function);
}

/// Verifies ordinary C-linkage names are not normalized as Microsoft-decorated symbols.
TEST(MicrosoftDemanglerTest, RejectsUndecoratedLeadingUnderscoreNames) {
    const MicrosoftDemangler demangler;
    EXPECT_FALSE(demangler.demangle("_guard_check_icall").valid);
    EXPECT_FALSE(demangler.demangle("__chkstk").valid);
}

/// Verifies namespace output follows the analyzer option while preserving the leaf symbol name.
TEST(MicrosoftDemanglerAnalyzerTest, HonorsNamespaceApplicationOption) {
    auto context = load_fixture("demangler_microsoft");
    context.options().seed_provider_functions = false;
    context.options().demangler_apply_namespaces = false;
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    CancellationToken cancellation;
    DemanglerMicrosoftAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto symbol = std::find_if(context.symbols().begin(), context.symbols().end(), [](const SymbolRecord& item) {
        return item.mangled_name == "?add@Calculator@fixture@@QEAAHHH@Z";
    });
    ASSERT_NE(symbol, context.symbols().end());
    EXPECT_EQ(symbol->demangled_name, "add");
    EXPECT_TRUE(symbol->namespace_name.empty());
}

/// Verifies exported decorated functions are disassembled and receive their recovered names and prototypes.
TEST(MicrosoftDemanglerAnalyzerTest, CreatesDecoratedFunctionsAndAppliesFixtureSignatures) {
    auto context = load_fixture("demangler_microsoft");
    context.options().seed_provider_functions = false;
    CancellationToken cancellation;
    DemanglerMicrosoftAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto add = std::find_if(context.functions().begin(), context.functions().end(),
                                  [](const auto& item) { return item.second.name == "add"; });
    ASSERT_NE(add, context.functions().end());
    EXPECT_EQ(add->second.calling_convention, "__cdecl");
    ASSERT_EQ(add->second.parameters.size(), 3U);
    EXPECT_EQ(add->second.parameters[0].name, "this");
    EXPECT_EQ(add->second.parameters[0].type, "Calculator *");
    EXPECT_EQ(add->second.parameters[1].type, "int");
    EXPECT_TRUE(std::any_of(context.symbols().begin(), context.symbols().end(), [](const SymbolRecord& symbol) {
        return symbol.mangled_name == "?scale@Calculator@fixture@@SAHH@Z" && symbol.demangled_name == "scale";
    }));
    EXPECT_TRUE(std::any_of(context.symbols().begin(), context.symbols().end(), [](const SymbolRecord& symbol) {
        return symbol.mangled_name == "?add@Calculator@fixture@@QEAAHHH@Z" &&
               symbol.namespace_name == "fixture::Calculator";
    }));
}

/// Verifies the primary demangled name can replace its own imported decorated export label.
TEST(MicrosoftDemanglerAnalyzerTest, DemanglesExistingImportedPrimaryExportName) {
    auto context = load_fixture("demangler_microsoft");
    context.options().seed_provider_functions = false;
    const auto exported = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "?add@Calculator@fixture@@QEAAHHH@Z"; });
    ASSERT_NE(exported, context.image().exported_symbols().end());
    ASSERT_TRUE(context.disassemble_flow(exported->address_va));
    ASSERT_TRUE(context.create_function(exported->address_va, *exported->name));
    ASSERT_TRUE(context.set_function_name(exported->address_va, *exported->name, SymbolSource::imported));

    const auto* before = context.function_at(exported->address_va);
    ASSERT_NE(before, nullptr);
    EXPECT_EQ(before->name_source, SymbolSource::imported);
    EXPECT_EQ(before->signature_source, SymbolSource::default_source);

    CancellationToken cancellation;
    DemanglerMicrosoftAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto* after = context.function_at(exported->address_va);
    ASSERT_NE(after, nullptr);
    EXPECT_EQ(after->name, "add");
    EXPECT_EQ(after->name_source, SymbolSource::imported);
    EXPECT_EQ(after->signature_source, SymbolSource::analysis);
    EXPECT_EQ(after->calling_convention, "__cdecl");
}

/// Verifies Demangler uses the Function ID label name that Ghidra exposes in its symbol table.
TEST(MicrosoftDemanglerAnalyzerTest, DemanglesFunctionIdDecoratedPrimaryLabel) {
    auto context = load_fixture("demangler_microsoft");
    context.options().seed_provider_functions = false;
    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry.has_value());
    ASSERT_GT(context.disassemble_flow(*entry), 0U);
    ASSERT_TRUE(context.create_function(*entry));
    ASSERT_TRUE(context.set_function_name(*entry, "FUN_140001000", SymbolSource::analysis));
    constexpr std::string_view fid_mangled_name = "?getSystemCP@@YAHH@Z";
    ASSERT_TRUE(context.add_symbol(SymbolRecord{*entry, "FUN_140001000", std::string(fid_mangled_name), {},
                                                "function_id", false, true, SymbolSource::analysis}));

    CancellationToken cancellation;
    DemanglerMicrosoftAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto* function = context.function_at(*entry);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "getSystemCP");
    EXPECT_TRUE(std::any_of(context.symbols().begin(), context.symbols().end(), [&](const SymbolRecord& symbol) {
        return symbol.address == *entry && symbol.kind == "demangler_microsoft" &&
               symbol.mangled_name == fid_mangled_name && symbol.demangled_name == "getSystemCP";
    }));
}

/// Verifies local mangled listing symbols are processed even when the PE does not expose them as exports.
TEST(MicrosoftDemanglerAnalyzerTest, DemanglesKnownLocalDataSymbols) {
    auto context = load_fixture("demangler_microsoft");
    context.options().seed_provider_functions = false;
    const auto data_region = std::find_if(
        context.image().memory_regions().begin(), context.image().memory_regions().end(),
        [](const pe::MemoryRegion& region) { return region.readable && !region.executable && region.size != 0U; });
    ASSERT_NE(data_region, context.image().memory_regions().end());
    const Address address = data_region->start;
    ASSERT_TRUE(context.add_symbol(
        SymbolRecord{address, "?value@Calculator@fixture@@3HA", {}, {}, "global_data", false, true}));

    CancellationToken cancellation;
    DemanglerMicrosoftAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto symbol = std::find_if(context.symbols().begin(), context.symbols().end(), [&](const SymbolRecord& item) {
        return item.address == address && item.mangled_name == "?value@Calculator@fixture@@3HA" &&
               item.kind == "demangler_microsoft";
    });
    ASSERT_NE(symbol, context.symbols().end());
    EXPECT_EQ(symbol->demangled_name, "value");
    EXPECT_EQ(symbol->namespace_name, "fixture::Calculator");
    const auto data = context.data().find(address);
    ASSERT_NE(data, context.data().end());
    EXPECT_EQ(data->second.type, "int");
    EXPECT_EQ(data->second.size, 4U);
}

/// Verifies a secondary FID-style symbol can gain a demangled alias without replacing the function's primary name.
/// The fixture models Ghidra's `DemangledFunction.applyTo()` path, which preserves `isPrimary` when applying a label;
/// the function name must remain stable so name-only events cannot make Function ID and Demangler reschedule forever.
TEST(MicrosoftDemanglerAnalyzerTest, PreservesFunctionNameWhenDemanglingSecondarySymbol) {
    auto context = load_fixture("demangler_microsoft");
    context.options().seed_provider_functions = false;
    const auto exported = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "?add@Calculator@fixture@@QEAAHHH@Z"; });
    ASSERT_NE(exported, context.image().exported_symbols().end());
    const Address entry = exported->address_va;
    ASSERT_TRUE(context.disassemble_flow(entry));
    ASSERT_TRUE(context.create_function(entry));
    ASSERT_NE(context.function_at(entry), nullptr);
    ASSERT_TRUE(context.set_function_name(entry, "user_name", SymbolSource::user_defined));
    ASSERT_TRUE(context.add_symbol(SymbolRecord{entry, "?add@Calculator@fixture@@QEAAHHH@Z", {}, {},
                                                "function_id", false, false, SymbolSource::analysis}));

    CancellationToken cancellation;
    DemanglerMicrosoftAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "user_name");
    const auto demangled_label = std::find_if(
        context.symbols().begin(), context.symbols().end(), [&](const SymbolRecord& symbol) {
            return symbol.address == entry && symbol.mangled_name == "?add@Calculator@fixture@@QEAAHHH@Z" &&
                   symbol.demangled_name == "add" && symbol.kind == "demangler_microsoft";
        });
    ASSERT_NE(demangled_label, context.symbols().end());
    EXPECT_FALSE(demangled_label->primary);
}

/// Verifies Ghidra's default-source filter and imported-signature guard protect trusted function state.
TEST(MicrosoftDemanglerAnalyzerTest, PreservesDefaultAndImportedSymbols) {
    auto context = load_fixture("demangler_microsoft");
    context.options().seed_provider_functions = false;
    constexpr Address data_address = 0x140002000ULL;
    ASSERT_TRUE(context.add_symbol(
        SymbolRecord{data_address, "?ignored@@3HA", {}, {}, "global_data", false, true, SymbolSource::default_source}));

    const auto exported = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "?add@Calculator@fixture@@QEAAHHH@Z"; });
    ASSERT_NE(exported, context.image().exported_symbols().end());
    ASSERT_TRUE(context.disassemble_flow(exported->address_va));
    ASSERT_TRUE(context.create_function(exported->address_va, "provider_name"));
    ASSERT_TRUE(context.set_function_name(exported->address_va, "user_name", SymbolSource::user_defined));
    ASSERT_TRUE(context.set_function_signature(exported->address_va, "__cdecl", "long", {}, false, true,
                                               SymbolSource::imported));

    CancellationToken cancellation;
    DemanglerMicrosoftAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(std::any_of(context.symbols().begin(), context.symbols().end(), [](const SymbolRecord& symbol) {
        return symbol.mangled_name == "?ignored@@3HA" && symbol.kind == "demangler_microsoft";
    }));
    const auto* function = context.function_at(exported->address_va);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "user_name");
    EXPECT_EQ(function->return_type, "long");
    EXPECT_EQ(function->signature_source, SymbolSource::imported);
}

} // namespace
} // namespace recode::analyzer::tests
