// Module purpose: Validates the native PDB Universal reader and type/symbol application contract against compact and
// production integration fixtures, including aggregate fields, aliases, function prototypes, and malformed inputs.
module;

#include <gtest/gtest.h>

export module analyzer_pdb_universal_tests;

import analyzer_pdb_universal;
import analyzer_context;
import analyzer_manager;
import analyzer_test_support;
import analyzer_types;
import pe_loader;
import std;

namespace {

/// Returns the checked-in PDB fixture used to test MSF and CodeView parsing without depending on the process working
/// directory.
/// @return An absolute path to the analyzer's checked-in PDB fixture.
[[nodiscard]] std::filesystem::path fixture_path() {
    return std::filesystem::path(ANALYZER_FIXTURE_DIR) / "pdb_universal" / "tests" / "data" / "test_pdb_universal.pdb";
}

/// Resolves a parsed CodeView procedure's section offset to the preferred-image virtual address.
/// @param image Loaded PE image whose section table defines the PDB procedure coordinates.
/// @param procedure Parsed CodeView procedure record whose one-based section and offset are validated.
/// @return Preferred-image virtual address for the procedure entry.
/// @throws std::runtime_error when the PDB procedure references an invalid section or unmapped RVA.
[[nodiscard]] std::uint64_t procedure_va(const pe::LoadedPeImage& image,
                                         const recode::pdb::universal::PdbSymbol& procedure) {
    if (procedure.section == 0U || procedure.section > image.sections().size())
        throw std::runtime_error("Fixture PDB procedure section is invalid");
    const auto& section = image.sections()[procedure.section - 1U];
    const auto rva = static_cast<std::uint64_t>(section.virtual_address) + procedure.offset;
    const auto address = image.rva_to_va(static_cast<pe::Rva>(rva));
    if (!address)
        throw std::runtime_error("Fixture PDB procedure address is not mapped by its PE image");
    return *address;
}

} // namespace

/// Verifies the registered scheduling priority matches Ghidra's FORMAT_ANALYSIS.after() priority.
TEST(PdbUniversal, DescriptorMatchesGhidraFormatAnalysisAfterPriority) {
    const auto descriptor = recode::analyzer::PdbUniversalAnalyzer{}.descriptor();

    EXPECT_EQ(descriptor.name, "PDB Universal");
    EXPECT_EQ(descriptor.priority, 101);
    EXPECT_EQ(descriptor.triggers, (std::set<recode::analyzer::EventKind>{recode::analyzer::EventKind::memory_added}));
}

/// Verifies identity, named records, procedure symbols, and global data symbols from the real fixture.
TEST(PdbUniversal, ParsesSupportedMsfCodeViewRecords) {
    const auto parsed = recode::pdb::universal::PdbReader::parse(fixture_path());
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);
    EXPECT_EQ(parsed->identity.age, 12U);
    EXPECT_EQ(parsed->identity.guid_string(), "4d1a0d5b-567a-67c8-83ba-d3f22c4b9fbf");
    const auto record = std::find_if(parsed->types.begin(), parsed->types.end(),
                                     [](const auto& type) { return type.name == "PdbUniversalRecord"; });
    ASSERT_NE(record, parsed->types.end());
    EXPECT_EQ(record->kind, "struct");
    EXPECT_EQ(record->size, 24U);
    EXPECT_EQ(parsed->type_name(record->index), "PdbUniversalRecord");
    ASSERT_EQ(record->fields.size(), 3U);
    EXPECT_EQ(record->fields[0].first, "identifier");
    EXPECT_EQ(record->fields[1].first, "quantity");
    EXPECT_EQ(record->fields[2].first, "label");
    const auto graph_record = std::ranges::find_if(parsed->type_records, [&](const auto& type) {
        return type.type_index == record->index && !type.forward_reference;
    });
    ASSERT_NE(graph_record, parsed->type_records.end());
    EXPECT_EQ(graph_record->kind, "struct");
    ASSERT_EQ(graph_record->fields.size(), 3U);
    EXPECT_EQ(graph_record->fields[0].name, "identifier");
    EXPECT_EQ(graph_record->fields[0].offset, 0U);
    const auto function = std::find_if(parsed->symbols.begin(), parsed->symbols.end(),
                                       [](const auto& symbol) { return symbol.name == "pdb_universal_compute"; });
    ASSERT_NE(function, parsed->symbols.end());
    EXPECT_TRUE(function->function);
    EXPECT_EQ(function->section, 1U);
    EXPECT_EQ(function->offset, 0U);
    ASSERT_TRUE(parsed->procedure_signature(function->type_index));
    EXPECT_EQ(parsed->procedure_signature(function->type_index)->second.size(), 2U);
    const auto global = std::ranges::find(parsed->symbols, "pdb_universal_global", &recode::pdb::universal::PdbSymbol::name);
    ASSERT_NE(global, parsed->symbols.end());
    EXPECT_FALSE(global->function);
    EXPECT_TRUE(global->global);
    EXPECT_EQ(global->kind, "data");
    EXPECT_EQ(global->section, 3U);
    EXPECT_EQ(global->offset, 0U);
}

/// Verifies the production integration PDB retains namespaced structure members, typedefs, and function prototypes.
TEST(PdbUniversal, ParsesIntegrationFixtureTypesAndNamespaces) {
    const auto parsed = recode::pdb::universal::PdbReader::parse(
        std::filesystem::path{ANALYZER_PDB_SNAPSHOT_FIXTURE_PATH});
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);

    const auto ped = std::ranges::find_if(parsed->type_records, [](const auto& type) {
        return type.name == "Ped" && type.namespace_name == "engine" && type.kind == "struct" &&
               !type.forward_reference;
    });
    ASSERT_NE(ped, parsed->type_records.end()) << "the complete engine::Ped TPI record is needed for member recovery";
    const auto health = std::ranges::find_if(ped->fields, [](const auto& field) { return field.name == "health"; });
    ASSERT_NE(health, ped->fields.end());
    EXPECT_EQ(health->offset, 24U);
    EXPECT_FALSE(health->base_class);

    const auto function = std::ranges::find(parsed->symbols, std::string{"snapshot_damage"},
                                            &recode::pdb::universal::PdbSymbol::name);
    ASSERT_NE(function, parsed->symbols.end());
    const auto prototype = std::ranges::find_if(parsed->type_records, [&](const auto& type) {
        return type.type_index == function->type_index;
    });
    ASSERT_NE(prototype, parsed->type_records.end());
    EXPECT_EQ(prototype->kind, "procedure");
    ASSERT_EQ(prototype->parameter_type_indices.size(), 2U);
    const auto parameter_pointer = std::ranges::find_if(parsed->type_records, [&](const auto& type) {
        return type.type_index == prototype->parameter_type_indices.front();
    });
    ASSERT_NE(parameter_pointer, parsed->type_records.end());
    EXPECT_EQ(parameter_pointer->kind, "pointer");
    const auto parameter_target = std::ranges::find_if(parsed->type_records, [&](const auto& type) {
        return type.type_index == parameter_pointer->element_type_index;
    });
    ASSERT_NE(parameter_target, parsed->type_records.end());
    EXPECT_EQ(parameter_target->name, "Ped");
    EXPECT_EQ(parameter_target->namespace_name, "engine");
}

/// Builds one validated debug-directory fixture so the public identity checker receives the same value shape as PE parsing.
/// @param signature Four-byte CodeView record signature, such as `RSDS` or `NB10`.
/// @param identifier Raw RSDS GUID bytes or NB10 timestamp-and-age bytes.
/// @param age CodeView age paired with the selected identifier.
/// @return Valid CodeView debug entry suitable for identity matching tests.
[[nodiscard]] pe::DebugDirectoryEntry code_view_entry(std::string signature, std::vector<std::uint8_t> identifier,
                                                       std::uint32_t age) {
    pe::CodeViewInfo info;
    info.signature = std::move(signature);
    info.identifier = std::move(identifier);
    info.age = age;
    info.valid = true;
    pe::DebugDirectoryEntry entry;
    entry.type = pe::DebugType::code_view;
    entry.code_view = std::move(info);
    return entry;
}

/// Verifies RSDS GUID and age must both match and malformed/missing PE identity evidence fails closed.
TEST(PdbUniversal, RequiresExactRsdsGuidAndAgeMatch) {
    const auto parsed = recode::pdb::universal::PdbReader::parse(fixture_path());
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);
    std::vector<std::uint8_t> guid(parsed->identity.guid.begin(), parsed->identity.guid.end());
    const auto matching = code_view_entry("RSDS", guid, parsed->identity.age);
    ASSERT_TRUE(recode::pdb::universal::validate_pe_code_view_identity(parsed->identity, std::span{&matching, 1U}));

    auto wrong_age = matching;
    ++wrong_age.code_view->age;
    EXPECT_FALSE(recode::pdb::universal::validate_pe_code_view_identity(parsed->identity, std::span{&wrong_age, 1U}));
    auto wrong_guid = matching;
    wrong_guid.code_view->identifier.front() ^= 0x01U;
    EXPECT_FALSE(recode::pdb::universal::validate_pe_code_view_identity(parsed->identity, std::span{&wrong_guid, 1U}));
    EXPECT_FALSE(recode::pdb::universal::validate_pe_code_view_identity(parsed->identity, {}));
}

/// Verifies the older NB10 format matches its little-endian timestamp signature and age pair exactly.
TEST(PdbUniversal, RequiresExactNb10SignatureAndAgeMatch) {
    recode::pdb::universal::PdbIdentity identity;
    identity.signature = 0x78563412U;
    identity.age = 7U;
    const auto matching = code_view_entry("NB10", {0x12U, 0x34U, 0x56U, 0x78U, 0x07U, 0x00U, 0x00U, 0x00U}, 7U);
    EXPECT_TRUE(recode::pdb::universal::validate_pe_code_view_identity(identity, std::span{&matching, 1U}));

    auto wrong_signature = matching;
    wrong_signature.code_view->identifier[0] ^= 0x01U;
    EXPECT_FALSE(recode::pdb::universal::validate_pe_code_view_identity(identity,
                                                                        std::span{&wrong_signature, 1U}));
}

/// Verifies malformed, unsupported, or parser-invalid PE CodeView records cannot authorize PDB symbol application.
TEST(PdbUniversal, RejectsMalformedAndUnsupportedCodeViewIdentity) {
    const auto parsed = recode::pdb::universal::PdbReader::parse(fixture_path());
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);
    const std::vector<std::uint8_t> guid(parsed->identity.guid.begin(), parsed->identity.guid.end());

    const auto truncated = code_view_entry("RSDS", std::vector<std::uint8_t>(guid.begin(), guid.end() - 1),
                                           parsed->identity.age);
    EXPECT_FALSE(recode::pdb::universal::validate_pe_code_view_identity(parsed->identity, std::span{&truncated, 1U}));

    const auto unsupported = code_view_entry("GUID", guid, parsed->identity.age);
    EXPECT_FALSE(
        recode::pdb::universal::validate_pe_code_view_identity(parsed->identity, std::span{&unsupported, 1U}));

    auto invalid = code_view_entry("RSDS", guid, parsed->identity.age);
    invalid.code_view->valid = false;
    EXPECT_FALSE(recode::pdb::universal::validate_pe_code_view_identity(parsed->identity, std::span{&invalid, 1U}));
}

/// Verifies that LF_MFUNCTION records retain the hidden receiver, explicit arguments, and constructor flags needed by
/// both snapshot ABI recovery and imported project prototypes.
TEST(PdbUniversal, ParsesX64MemberFunctionAbiEvidence) {
    const auto parsed =
        recode::pdb::universal::PdbReader::parse(std::filesystem::path{ANALYZER_PDB_SNAPSHOT_FIXTURE_PATH});
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);
    const auto update_symbol = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return symbol.function && symbol.name == "engine::Player::update";
    });
    ASSERT_NE(update_symbol, parsed->symbols.end());
    const auto update = parsed->member_function_signature(update_symbol->type_index);
    ASSERT_TRUE(update);
    EXPECT_NE(update->class_type.find("Player"), std::string::npos);
    EXPECT_NE(update->this_type.find("Player"), std::string::npos);
    EXPECT_NE(update->this_type.find('*'), std::string::npos);
    EXPECT_EQ(update->return_type, "int");
    ASSERT_EQ(update->parameter_types.size(), 1U);
    EXPECT_EQ(update->parameter_types.front(), "int");
    EXPECT_EQ(update->calling_convention, "__cdecl");
    EXPECT_FALSE(update->variadic);
    EXPECT_FALSE(update->constructor);
    EXPECT_FALSE(update->has_this_adjustment);

    const auto damage_symbol = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return symbol.function && symbol.name == "engine::Ped::damage";
    });
    ASSERT_NE(damage_symbol, parsed->symbols.end())
        << "the Ped member function must retain its qualified PDB name";
    const auto damage = parsed->member_function_signature(damage_symbol->type_index);
    ASSERT_TRUE(damage);
    EXPECT_NE(damage->class_type.find("Ped"), std::string::npos);
    EXPECT_NE(damage->this_type.find("Ped"), std::string::npos);
    ASSERT_EQ(damage->parameter_types.size(), 1U);
    EXPECT_EQ(damage->parameter_types.front(), "int");

    const auto kind_symbol = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return symbol.function && symbol.name == "engine::Player::kind";
    });
    ASSERT_NE(kind_symbol, parsed->symbols.end());
    const auto kind = parsed->member_function_signature(kind_symbol->type_index);
    ASSERT_TRUE(kind);
    EXPECT_NE(kind->return_type.find('*'), std::string::npos);
    EXPECT_NE(kind->this_type.find("Player"), std::string::npos);
    EXPECT_TRUE(kind->parameter_types.empty());

    const auto constructor_symbol = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return symbol.function && symbol.name == "engine::Asset::Asset";
    });
    ASSERT_NE(constructor_symbol, parsed->symbols.end());
    const auto constructor = parsed->member_function_signature(constructor_symbol->type_index);
    ASSERT_TRUE(constructor);
    EXPECT_TRUE(constructor->constructor);
    EXPECT_EQ(constructor->return_type, "void");
    EXPECT_NE(constructor->this_type.find("Asset"), std::string::npos);
    EXPECT_NE(constructor->this_type.find('*'), std::string::npos);
    ASSERT_EQ(constructor->parameter_types.size(), 1U);
    EXPECT_EQ(constructor->parameter_types.front(), "unsigned int");
}

/// Verifies the production PDB's static aggregate-return member keeps its five explicit arguments without a fake this.
TEST(PdbUniversal, AppliesStaticMemberAggregateReturnFromIntegrationPdb) {
    const std::filesystem::path pdb_path{ANALYZER_PDB_SNAPSHOT_FIXTURE_PATH};
    const auto parsed = recode::pdb::universal::PdbReader::parse(pdb_path);
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);
    const auto symbol = std::ranges::find_if(parsed->symbols, [](const auto& candidate) {
        return candidate.function && candidate.name.ends_with("GetRangeOfTrysToCheck");
    });
    ASSERT_NE(symbol, parsed->symbols.end());
    const auto member = parsed->member_function_signature(symbol->type_index);
    ASSERT_TRUE(member);
    EXPECT_FALSE(member->has_this_pointer);
    EXPECT_TRUE(member->this_type.empty());
    EXPECT_NE(member->return_type.find("std::pair<"), std::string::npos);
    ASSERT_EQ(member->parameter_types.size(), 5U);
    EXPECT_NE(member->parameter_types[0].find("TryBlockMap"), std::string::npos);
    EXPECT_EQ(member->calling_convention, "__cdecl");

    auto executable_path = pdb_path;
    executable_path.replace_extension(".exe");
    auto image = pe::PeLoader::load_file(executable_path);
    ASSERT_TRUE(image) << (image ? "" : image.error().message);
    const auto entry = procedure_va(*image, *symbol);
    ASSERT_EQ(entry, 0x140006550ULL);
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().pdb_universal = true;
    context.options().pdb_path = pdb_path;
    context.options().pdb_function_rvas = {entry - 0x140000000ULL};

    recode::analyzer::PdbUniversalAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    ASSERT_TRUE(function->signature_committed);
    EXPECT_EQ(function->signature_source, recode::analyzer::SymbolSource::imported);
    EXPECT_EQ(function->return_type, member->return_type);
    EXPECT_EQ(function->calling_convention, "__cdecl");
    ASSERT_EQ(function->parameters.size(), 5U);
    EXPECT_EQ(function->parameters.front().name, "param_1");
    EXPECT_NE(function->parameters.front().type.find("TryBlockMap"), std::string::npos);
    EXPECT_EQ(function->parameters.back().name, "param_5");
}

/// Verifies ordinary exported callbacks keep explicit LF_PROCEDURE ABI data for indirect-call target recovery.
TEST(PdbUniversal, ParsesX64ProcedureAbiEvidence) {
    const auto parsed =
        recode::pdb::universal::PdbReader::parse(std::filesystem::path{ANALYZER_PDB_SNAPSHOT_FIXTURE_PATH});
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);

    for (const std::string_view callback_name : {"callback_add", "callback_rotate"}) {
        const auto symbol = std::ranges::find_if(parsed->symbols, [callback_name](const auto& candidate) {
            return candidate.function && candidate.name == callback_name;
        });
        ASSERT_NE(symbol, parsed->symbols.end()) << callback_name;
        const auto signature = parsed->procedure_abi_signature(symbol->type_index);
        ASSERT_TRUE(signature) << callback_name;
        EXPECT_EQ(signature->return_type, "unsigned int");
        ASSERT_EQ(signature->parameter_types.size(), 1U);
        EXPECT_EQ(signature->parameter_types.front(), "unsigned int");
        EXPECT_EQ(signature->calling_convention, "__cdecl");
        EXPECT_FALSE(signature->variadic);
    }
}

/// Verifies imported CRT jump-wrapper records retain the explicit ABI types needed to publish callable prototypes.
TEST(PdbUniversal, ParsesImportedCrtWrapperProcedureAbi) {
    const auto parsed =
        recode::pdb::universal::PdbReader::parse(std::filesystem::path{ANALYZER_PDB_SNAPSHOT_FIXTURE_PATH});
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);

    /// Keeps each imported wrapper's complete expected CodeView spelling aligned with its symbol name.
    struct ExpectedWrapperSignature {
        /// PDB procedure name selected from the function-symbol stream.
        std::string_view name;
        /// Return-type spelling reconstructed from the CodeView type graph.
        std::string_view return_type;
        /// Ordered explicit parameter spellings; unused trailing slots stay empty.
        std::array<std::string_view, 3> parameter_types;
        /// Number of leading parameter spellings that belong to this function.
        std::size_t parameter_count;
    };
    constexpr std::array<ExpectedWrapperSignature, 3> wrappers{{
        {"__acrt_FlsGetValue", "void *", {"unsigned long", {}, {}}, 1U},
        {"__acrt_FlsSetValue", "int", {"unsigned long", "void *", {}}, 2U},
        {"__acrt_InitializeCriticalSectionEx", "int",
         {"_RTL_CRITICAL_SECTION *", "unsigned long", "unsigned long"}, 3U},
    }};
    for (const auto& expected : wrappers) {
        const auto symbol = std::ranges::find_if(parsed->symbols, [&](const auto& candidate) {
            return candidate.function && candidate.name == expected.name;
        });
        ASSERT_NE(symbol, parsed->symbols.end()) << expected.name;
        const auto signature = parsed->procedure_abi_signature(symbol->type_index);
        ASSERT_TRUE(signature) << expected.name;
        EXPECT_EQ(signature->return_type, expected.return_type) << expected.name;
        ASSERT_EQ(signature->parameter_types.size(), expected.parameter_count) << expected.name;
        for (std::size_t index = 0; index < expected.parameter_count; ++index)
            EXPECT_EQ(signature->parameter_types[index], expected.parameter_types[index]) << expected.name;
        EXPECT_EQ(signature->calling_convention, "__cdecl") << expected.name;
        EXPECT_FALSE(signature->variadic) << expected.name;
    }

    /// Identifies the imported runtime signatures whose missing primitive pointers or function-pointer returns broke
    /// project promotion and erased live wrapper arguments.
    struct ExpectedRuntimeSignature {
        /// PDB function symbol spelling, including its namespace when the CRT owns one.
        std::string_view name;
        /// Number of explicit TPI argument entries in the procedure record.
        std::size_t parameter_count;
        /// Whether the CodeView return is void rather than an observable result.
        bool returns_void;
    };
    constexpr std::array<ExpectedRuntimeSignature, 8> runtime_signatures{{
        {"_invalid_parameter", 5U, true},
        {"__acrt_MultiByteToWideChar", 6U, false},
        {"__acrt_WideCharToMultiByte", 8U, false},
        {"__C_specific_handler_noexcept", 4U, false},
        {"CatchIt<__FrameHandler3>", 12U, true},
        {"__InternalCxxFrameHandler<__FrameHandler3>", 8U, false},
        {"__InternalCxxFrameHandlerWrapper<__FrameHandler3>", 8U, false},
        {"__crt_mbstring::__mbrtowc_utf8", 5U, false},
    }};
    for (const auto& expected : runtime_signatures) {
        const auto symbol = std::ranges::find_if(parsed->symbols, [&](const auto& candidate) {
            return candidate.function && candidate.name == expected.name;
        });
        ASSERT_NE(symbol, parsed->symbols.end()) << expected.name;
        const auto signature = parsed->procedure_abi_signature(symbol->type_index);
        ASSERT_TRUE(signature) << expected.name;
        ASSERT_EQ(signature->parameter_types.size(), expected.parameter_count) << expected.name;
        EXPECT_EQ(signature->return_type == "void", expected.returns_void) << expected.name << ": "
                                                                               << signature->return_type;
        EXPECT_EQ(signature->return_type.find("type_0x"), std::string::npos) << expected.name;
        for (const auto& parameter_type : signature->parameter_types) {
            EXPECT_EQ(parameter_type.find("type_0x"), std::string::npos) << expected.name << ": " << parameter_type;
            EXPECT_NE(parameter_type, "unknown") << expected.name;
        }
    }

    // The setter overload returns a function pointer; its declarator must remain observable instead of degrading to
    // an unknown type or a void result in project reports.
    const auto new_handler = std::ranges::find_if(parsed->symbols, [](const auto& candidate) {
        return candidate.function && candidate.name == "_set_new_handler";
    });
    ASSERT_NE(new_handler, parsed->symbols.end());
    const auto new_handler_signature = parsed->procedure_abi_signature(new_handler->type_index);
    ASSERT_TRUE(new_handler_signature);
    ASSERT_EQ(new_handler_signature->parameter_types.size(), 1U);
    EXPECT_NE(new_handler_signature->return_type.find('*'), std::string::npos);
}

/// Verifies CodeView procedure flags retain explicit non-returning metadata for the six oracle-disputed runtime entries.
TEST(PdbUniversal, ParsesNoReturnProcedureFlags) {
    const auto parsed =
        recode::pdb::universal::PdbReader::parse(std::filesystem::path{ANALYZER_PDB_SNAPSHOT_FIXTURE_PATH});
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);

    // LLVM's CodeView ProcSymFlags defines IsNoReturn as CV_PROCFLAGS bit 3; these fixture records set that bit.
    constexpr std::array<std::string_view, 6> no_return_names{
        "shutdown_engine", "_invoke_watson", "_exit", "__std_terminate", "_CxxThrowException", "__report_gsfailure"};
    for (const std::string_view name : no_return_names) {
        const auto symbol = std::ranges::find_if(parsed->symbols, [name](const auto& candidate) {
            return candidate.function && candidate.name == name;
        });
        ASSERT_NE(symbol, parsed->symbols.end()) << name;
        EXPECT_TRUE(symbol->no_return) << name;
    }

    const auto returning_callback = std::ranges::find_if(parsed->symbols, [](const auto& candidate) {
        return candidate.function && candidate.name == "callback_add";
    });
    ASSERT_NE(returning_callback, parsed->symbols.end());
    EXPECT_FALSE(returning_callback->no_return);
}

/// Verifies that malformed input fails with a diagnostic instead of being treated as a name-only PDB.
TEST(PdbUniversal, RejectsNonPdbInput) {
    const auto parsed = recode::pdb::universal::PdbReader::parse(
        std::filesystem::path(ANALYZER_FIXTURE_DIR) / "pdb_universal" / "tests" / "data" / "test_pdb_universal.cpp");
    ASSERT_FALSE(parsed);
    EXPECT_NE(parsed.error().message.find("not a Microsoft PDB"), std::string::npos);
}

/// Verifies readable PDB labels replace decorated aliases, preserve C++ namespaces, and normalize invalid spaces.
TEST(PdbUniversal, PromotesReadableProcedureNameOverMangledImportedLabel) {
    constexpr std::uint64_t expected_entry = 0x140002C18ULL;
    constexpr std::string_view decorated_name = "?construct_ptd_array@@YAXQEAU__acrt_ptd@@@Z";
    const auto parsed =
        recode::pdb::universal::PdbReader::parse(std::filesystem::path{ANALYZER_PDB_SNAPSHOT_FIXTURE_PATH});
    ASSERT_TRUE(parsed) << (parsed ? "" : parsed.error().message);
    const auto image_path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                            "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(image_path);
    ASSERT_TRUE(image) << image.error().message;

    const auto engine_state = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return !symbol.function && symbol.name == "engine_state";
    });
    ASSERT_NE(engine_state, parsed->symbols.end());
    EXPECT_EQ(engine_state->kind, "data");
    EXPECT_EQ(engine_state->type_index, 0x1132U);
    const auto engine_state_export = std::ranges::find_if(image->exported_symbols(), [](const auto& symbol) {
        return symbol.name == "engine_state";
    });
    ASSERT_NE(engine_state_export, image->exported_symbols().end());
    ASSERT_NE(engine_state->section, 0U);
    ASSERT_LE(engine_state->section, image->sections().size());
    const auto engine_state_rva = static_cast<std::uint64_t>(
                                      image->sections()[engine_state->section - 1U].virtual_address) +
                                  engine_state->offset;
    EXPECT_EQ(engine_state_rva, engine_state_export->address_rva);

    const auto procedure = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return symbol.function && symbol.name == "construct_ptd_array";
    });
    ASSERT_NE(procedure, parsed->symbols.end());
    const auto entry = procedure_va(*image, *procedure);
    ASSERT_EQ(entry, expected_entry);

    const auto member_procedure = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return symbol.function && symbol.name == "demangle_fixture::Calculator::add";
    });
    const auto delete_procedure = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return symbol.function && symbol.name == "operator delete";
    });
    const auto destructor_procedure = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return symbol.function && symbol.name == "std::bad_exception::`scalar deleting destructor'";
    });
    ASSERT_NE(member_procedure, parsed->symbols.end());
    ASSERT_NE(delete_procedure, parsed->symbols.end());
    ASSERT_NE(destructor_procedure, parsed->symbols.end());
    const auto member_entry = procedure_va(*image, *member_procedure);
    const auto delete_entry = procedure_va(*image, *delete_procedure);
    const auto destructor_entry = procedure_va(*image, *destructor_procedure);
    ASSERT_EQ(member_entry, 0x140001070ULL);
    ASSERT_EQ(delete_entry, 0x1400090ACULL);
    ASSERT_EQ(destructor_entry, 0x140008204ULL);

    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().pdb_universal = true;
    context.options().pdb_path = ANALYZER_PDB_SNAPSHOT_FIXTURE_PATH;
    context.options().pdb_function_rvas = {entry - 0x140000000ULL, member_entry - 0x140000000ULL,
                                           delete_entry - 0x140000000ULL, destructor_entry - 0x140000000ULL};
    ASSERT_TRUE(context.disassemble_flow(entry));
    ASSERT_TRUE(context.create_function(entry, std::string{decorated_name}));
    ASSERT_TRUE(context.set_function_name(entry, std::string{decorated_name},
                                          recode::analyzer::SymbolSource::imported));
    ASSERT_TRUE(context.add_symbol(recode::analyzer::SymbolRecord{entry, std::string{decorated_name},
                                                                  std::string{decorated_name}, {}, "function", false,
                                                                  true, recode::analyzer::SymbolSource::imported}));

    recode::analyzer::PdbUniversalAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "construct_ptd_array");
    EXPECT_TRUE(function->namespace_name.empty());
    EXPECT_EQ(function->name_source, recode::analyzer::SymbolSource::imported);
    const auto readable_symbol = std::ranges::find_if(context.symbols(), [entry](const auto& symbol) {
        return symbol.address == entry && symbol.demangled_name == "construct_ptd_array" && symbol.primary &&
               symbol.source == recode::analyzer::SymbolSource::imported;
    });
    ASSERT_NE(readable_symbol, context.symbols().end());
    EXPECT_TRUE(std::ranges::any_of(context.symbols(), [entry, decorated_name](const auto& symbol) {
        return symbol.address == entry && symbol.mangled_name == decorated_name && !symbol.primary;
    }));

    const auto* member = context.function_at(member_entry);
    ASSERT_NE(member, nullptr);
    EXPECT_EQ(member->name, "add");
    EXPECT_EQ(member->namespace_name, "demangle_fixture::Calculator");
    const auto member_record = std::ranges::find_if(context.pdb_symbols(), [member_entry](const auto& symbol) {
        return symbol.address == member_entry && symbol.function;
    });
    ASSERT_NE(member_record, context.pdb_symbols().end());
    EXPECT_EQ(member_record->name, "demangle_fixture::Calculator::add");
    EXPECT_EQ(member_record->namespace_name, "demangle_fixture::Calculator");
    EXPECT_TRUE(std::ranges::any_of(context.symbols(), [member_entry](const auto& symbol) {
        return symbol.address == member_entry && symbol.demangled_name == "add" &&
               symbol.namespace_name == "demangle_fixture::Calculator" && symbol.primary;
    }));

    const auto* deleting_operator = context.function_at(delete_entry);
    ASSERT_NE(deleting_operator, nullptr);
    EXPECT_EQ(deleting_operator->name, "operator_delete");
    EXPECT_TRUE(deleting_operator->namespace_name.empty());

    const auto* scalar_destructor = context.function_at(destructor_entry);
    ASSERT_NE(scalar_destructor, nullptr);
    EXPECT_EQ(scalar_destructor->name, "`scalar_deleting_destructor'");
    EXPECT_EQ(scalar_destructor->namespace_name, "std::bad_exception");

    const auto vftable_record = std::ranges::find_if(context.pdb_symbols(), [](const auto& symbol) {
        return !symbol.function && symbol.name == "engine::Asset::`vftable'";
    });
    ASSERT_NE(vftable_record, context.pdb_symbols().end());
    EXPECT_EQ(vftable_record->namespace_name, "engine::Asset");
    EXPECT_EQ(vftable_record->display_name, "`vftable'");
    EXPECT_TRUE(std::ranges::any_of(context.symbols(), [](const auto& symbol) {
        return symbol.demangled_name == "`vftable'" && symbol.namespace_name == "engine::Asset";
    }));
}

/// Verifies PDB application imports TPI type graph nodes, names, and ordinary procedure ABI facts together.
TEST(PdbUniversal, AppliesRecordsToAnalysisContext) {
    auto context = recode::analyzer::tests::load_fixture("pdb_universal");
    context.options().pdb_universal = true;
    context.options().pdb_path = fixture_path();
    recode::analyzer::PdbUniversalAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    // The real PE/PDB fixture pair proves the analyzer admits records only after exact CodeView identity validation.
    const auto* function = context.function_at(0x140001000ULL);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "pdb_universal_compute");
    EXPECT_EQ(function->body_ranges,
              (std::vector<recode::analyzer::AddressRange>{{0x140001000ULL, 0x140001000ULL}}));
    EXPECT_TRUE(function->instruction_starts.empty());
    EXPECT_FALSE(context.instructions().contains(0x140001000ULL));
    ASSERT_TRUE(function->signature_committed);
    EXPECT_EQ(function->signature_source, recode::analyzer::SymbolSource::imported);
    ASSERT_TRUE(function->pdb_signature_type_index);
    EXPECT_EQ(function->calling_convention, "__cdecl");
    EXPECT_EQ(function->return_type, "__int64");
    ASSERT_EQ(function->parameters.size(), 2U);
    EXPECT_EQ(function->parameters[0].name, "param_1");
    EXPECT_EQ(function->parameters[0].type, "PdbUniversalRecord *");
    EXPECT_EQ(function->parameters[1].name, "param_2");
    EXPECT_EQ(function->parameters[1].type, "PdbUniversalMode");
    EXPECT_FALSE(context.pdb_types().empty());
    EXPECT_TRUE(std::ranges::any_of(context.pdb_types(), [](const auto& type) {
        return type.name == "PdbUniversalRecord" && type.kind == "struct" && type.fields.size() == 3U;
    }));
    const auto global = std::ranges::find_if(context.pdb_symbols(),
                                             [](const auto& symbol) { return symbol.name == "pdb_universal_global"; });
    ASSERT_NE(global, context.pdb_symbols().end());
    EXPECT_FALSE(global->function);
    EXPECT_EQ(global->address, 0x140003000ULL);
    EXPECT_NE(global->type_index, 0U);
    const auto global_data = context.data().find(global->address);
    ASSERT_NE(global_data, context.data().end())
        << "Ghidra's DataSymbolApplier creates a Listing data unit for this global PDB symbol";
    EXPECT_EQ(global_data->second.size, 8U);
    EXPECT_NE(global_data->second.type.find("unsigned"), std::string::npos);
    ASSERT_FALSE(context.bookmarks().empty());
    EXPECT_NE(context.bookmarks().back().comment.find("PDB Loaded: 4d1a0d5b"), std::string::npos);
}

/// Verifies PDB COFF-group section records become imported labels, matching Ghidra's section-symbol applier.
TEST(PdbUniversal, AppliesCoffGroupSectionLabels) {
    auto pdb = recode::pdb::universal::PdbReader::parse(fixture_path());
    ASSERT_TRUE(pdb) << (pdb ? "" : pdb.error().message);
    const auto section = std::ranges::find_if(pdb->symbols, [](const auto& symbol) {
        return symbol.kind == "section" && symbol.name == ".text$mn";
    });
    ASSERT_NE(section, pdb->symbols.end()) << "the Ghidra behavioral fixture contains the .text$mn COFF group";

    auto context = recode::analyzer::tests::load_fixture("pdb_universal");
    const auto section_address = procedure_va(context.image(), *section);
    context.options().pdb_universal = true;
    context.options().pdb_path = fixture_path();

    recode::analyzer::PdbUniversalAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::ranges::any_of(context.symbols(), [section_address, section_name = section->name](const auto& symbol) {
        return symbol.address == section_address && symbol.demangled_name == section_name &&
               symbol.source == recode::analyzer::SymbolSource::imported;
    })) << "Ghidra's PeCoffGroupSymbolApplier creates the group label at its PDB address";
}

/// Verifies the default analyzer option imports a matching PDB found beside a file-loaded PE without an explicit path.
TEST(PdbUniversal, FindsMatchingSiblingPdbWithDefaultOptions) {
    const auto executable_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                                "test_analyzers_integration.exe";
    auto sibling_pdb_path = executable_path;
    sibling_pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(sibling_pdb_path)) << sibling_pdb_path.string();
    auto image = pe::PeLoader::load_file(executable_path);
    ASSERT_TRUE(image) << image.error().message;
    ASSERT_EQ(image->source_path(), std::filesystem::absolute(executable_path).lexically_normal());
    ASSERT_TRUE(std::ranges::any_of(image->debug_entries(), [](const auto& entry) {
        return entry.code_view && entry.code_view->valid;
    }));
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    ASSERT_TRUE(context.options().pdb_universal);
    ASSERT_TRUE(context.options().pdb_path.empty());

    recode::analyzer::PdbUniversalAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_FALSE(context.pdb_symbols().empty()) << "PDB resolution source was " << context.image().source_path();
    const auto* function = context.function_at(0x140002090ULL);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "kind");
    EXPECT_EQ(function->name_source, recode::analyzer::SymbolSource::imported);
}

/// Verifies normal PDB application preserves PE unwind placeholders and leaves code discovery to other analyzers.
TEST(PdbUniversal, PreservesProviderSeededPlaceholdersWithoutDisassembling) {
    std::filesystem::path pdb_path{ANALYZER_PDB_SNAPSHOT_FIXTURE_PATH};
    auto executable_path = pdb_path;
    executable_path.replace_extension(".exe");
    auto image = pe::PeLoader::load_file(executable_path);
    ASSERT_TRUE(image) << (image ? "" : image.error().message);
    const auto parsed_pdb = recode::pdb::universal::PdbReader::parse(pdb_path);
    ASSERT_TRUE(parsed_pdb) << (parsed_pdb ? "" : parsed_pdb.error().message);
    std::optional<std::uint64_t> seeded_entry;
    for (const auto& procedure : parsed_pdb->symbols) {
        if (!procedure.function) {
            continue;
        }
        const auto address = procedure_va(*image, procedure);
        const auto runtime = std::ranges::find_if(image->exception_functions(), [&](const auto& candidate) {
            return !candidate.chained_function && candidate.begin_va == address && candidate.end_va > address;
        });
        if (runtime != image->exception_functions().end()) {
            seeded_entry = address;
            break;
        }
    }
    ASSERT_TRUE(seeded_entry.has_value());

    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().pdb_universal = true;
    context.options().pdb_path = pdb_path;

    recode::analyzer::AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<recode::analyzer::PdbUniversalAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    const auto* function = context.function_at(*seeded_entry);
    ASSERT_NE(function, nullptr);
    EXPECT_TRUE(function->provider_end.has_value());
    EXPECT_EQ(function->body_ranges,
              (std::vector<recode::analyzer::AddressRange>{{*seeded_entry, *seeded_entry}}));
    EXPECT_FALSE(function->instruction_starts.contains(*seeded_entry));
    EXPECT_FALSE(context.instructions().contains(*seeded_entry));
}

/// Verifies a valid but unrelated PDB is rejected before it can contribute symbols or an identity bookmark.
TEST(PdbUniversal, RejectsMismatchedPeCodeViewIdentityBeforeApplyingRecords) {
    auto context = recode::analyzer::tests::load_fixture("pdb_msdia");
    context.options().pdb_universal = true;
    context.options().pdb_path = fixture_path();
    recode::analyzer::PdbUniversalAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;

    EXPECT_THROW(analyzer.analyze(context, {}, cancellation), std::runtime_error);
    EXPECT_TRUE(context.pdb_symbols().empty());
    EXPECT_TRUE(context.bookmarks().empty());
}

/// Verifies a focused procedure filter excludes unrelated code while preserving global PDB name records.
TEST(PdbUniversal, RestrictsProcedureCreationToSelectedRvas) {
    auto context = recode::analyzer::tests::load_fixture("pdb_universal");
    context.options().pdb_universal = true;
    context.options().pdb_path = fixture_path();
    context.options().pdb_function_rvas = {0x2000U};
    recode::analyzer::PdbUniversalAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(context.function_at(0x140001000ULL), nullptr);
    EXPECT_TRUE(std::ranges::any_of(context.pdb_symbols(), [](const auto& symbol) {
        return symbol.name == "pdb_universal_global" && !symbol.function;
    }));
}
