// Module purpose: This module verifies provider-boundary and end-to-end decompiler behavior, including direct
// hand-authored Low P-Code that reaches native analysis without invoking Sleigh.
module;

#include <gtest/gtest.h>

export module decompiler_integration_tests;

import decompiler;
import decompiler.report.generator;
import recode.decompiler;
import sleigh_runtime;
import std;

import decompiler_test_support;

static_assert(std::is_same_v<recode::decompiler::Storage, recode::core::StorageLocation>);
static_assert(std::is_same_v<recode::decompiler::PcodeOperation, recode::core::PcodeOp>);
static_assert(std::is_same_v<recode::decompiler::Instruction, recode::core::DecodedInstruction>);
static_assert(std::is_same_v<recode::decompiler::PcodeOpcode, recode::core::PcodeOpcode>);

namespace recode::decompiler::tests {

using namespace recode::decompiler::test_support;
namespace report = recode::decompiler::report;
namespace low_pcode = recode::core::low_pcode;

/// Verifies that typed parameters and a mixed arithmetic Low P-Code stream pass directly to native analysis.
/// The provider supplies COPY, arithmetic, comparison, extension, and return operations as one source record,
/// while the metadata binds its inputs and result to named C types and ABI register locations. Reaching complete
/// raw, high-level, control-flow, and C artifacts demonstrates that the frontend consumes P-Code without Sleigh.
TEST(DecompilerLowPcode, DecompilesArithmeticOperationsDirectly) {
    constexpr std::uint64_t entry = 0x4000;
    std::vector<PcodeOperation> operations{
        low_pcode::COPY(low_pcode::unique(0x00, 8), low_pcode::reg(0x08, 8)),
        low_pcode::INT_ADD(low_pcode::unique(0x08, 8), low_pcode::unique(0x00, 8), low_pcode::reg(0x10, 8)),
        low_pcode::INT_MULT(low_pcode::unique(0x10, 8), low_pcode::unique(0x08, 8), low_pcode::constant(3, 8)),
        low_pcode::INT_XOR(low_pcode::unique(0x18, 8), low_pcode::unique(0x10, 8), low_pcode::constant(0x55, 8)),
        low_pcode::INT_AND(low_pcode::unique(0x20, 8), low_pcode::unique(0x18, 8), low_pcode::constant(0xffff, 8)),
        low_pcode::INT_OR(low_pcode::unique(0x28, 8), low_pcode::unique(0x20, 8), low_pcode::constant(0x10000, 8)),
        low_pcode::INT_LEFT(low_pcode::unique(0x30, 8), low_pcode::unique(0x28, 8), low_pcode::constant(1, 8)),
        low_pcode::INT_RIGHT(low_pcode::unique(0x38, 8), low_pcode::unique(0x30, 8), low_pcode::constant(1, 8)),
        low_pcode::INT_SUB(low_pcode::unique(0x40, 8), low_pcode::unique(0x38, 8), low_pcode::constant(2, 8)),
        low_pcode::INT_EQUAL(low_pcode::unique(0x48, 1), low_pcode::unique(0x40, 8), low_pcode::constant(0, 8)),
        low_pcode::BOOL_NEGATE(low_pcode::unique(0x49, 1), low_pcode::unique(0x48, 1)),
        low_pcode::INT_ZEXT(low_pcode::unique(0x50, 8), low_pcode::unique(0x49, 1)),
        low_pcode::INT_ADD(low_pcode::unique(0x58, 8), low_pcode::unique(0x40, 8), low_pcode::unique(0x50, 8)),
        low_pcode::COPY(low_pcode::reg(0x00, 8), low_pcode::unique(0x58, 8)),
        low_pcode::RETURN(low_pcode::constant(0, 8)),
    };
    auto provider = std::make_shared<ScriptedPcodeProvider>(std::vector<Instruction>{
        Instruction{entry, 1, "LOW_PCODE", "15 directly supplied operations", std::move(operations)}});
    ProviderContext providers;
    providers.pcode = std::move(provider);
    providers.memory = std::make_shared<SparseMemory>(entry, std::vector<std::uint8_t>{0});
    ProviderContext metadata =
        MetadataBuilder{}
            .type(integer_type("uint64_t", 8, false))
            .prototype(entry, make_prototype("__cdecl", "uint64_t", storage("register", 0, 8),
                                             {parameter("value", "uint64_t", storage("register", 8, 8)),
                                              parameter("bias", "uint64_t", storage("register", 0x10, 8))}))
            .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(test_architecture(), providers);
    const DecompilationResult result = decompiler.decompile(FunctionDescription{"pcode_arithmetic", entry, entry + 1});

    expect_complete_analysis(result);
    ASSERT_EQ(result.raw_instructions.size(), 1U);
    EXPECT_EQ(result.raw_instructions.front().pcode.size(), 15U);
    EXPECT_NE(std::ranges::find(result.raw_instructions.front().pcode, PcodeOpcode::int_add, &PcodeOperation::opcode),
              result.raw_instructions.front().pcode.end());
    EXPECT_NE(std::ranges::find(result.raw_instructions.front().pcode, PcodeOpcode::int_mult, &PcodeOperation::opcode),
              result.raw_instructions.front().pcode.end());
    EXPECT_NE(std::ranges::find(result.raw_instructions.front().pcode, PcodeOpcode::int_xor, &PcodeOperation::opcode),
              result.raw_instructions.front().pcode.end());
    EXPECT_NE(std::ranges::find(result.raw_instructions.front().pcode, PcodeOpcode::int_equal, &PcodeOperation::opcode),
              result.raw_instructions.front().pcode.end());
    EXPECT_NE(result.c_source.find("pcode_arithmetic"), std::string::npos);
    EXPECT_NE(result.c_source.find("return"), std::string::npos);
    report::verify_function_report("DirectLowPcodeArithmeticEndToEnd",
                                   "Hand-authored Low P-Code arithmetic passed directly to native analysis.",
                                   "Direct P-Code provider; Sleigh was bypassed", entry, {}, providers, result, true);
}

/// Verifies that typed pointer parameters and canonical memory-space operands survive direct Low P-Code emission.
/// The provider uses LOAD, INT_ADD, STORE, a second LOAD, COPY, and RETURN with no Sleigh decoder; checking native
/// High P-Code selectors and producing a C function covers both the analysis path and its lossless graph boundary.
TEST(DecompilerLowPcode, DecompilesLoadAndStoreDirectly) {
    constexpr std::uint64_t entry = 0x4100;
    std::vector<PcodeOperation> operations{
        low_pcode::LOAD(low_pcode::unique(0x00, 8), low_pcode::reg(0x08, 8), "ram"),
        low_pcode::INT_ADD(low_pcode::unique(0x08, 8), low_pcode::unique(0x00, 8), low_pcode::reg(0x10, 8)),
        low_pcode::STORE(low_pcode::reg(0x08, 8), low_pcode::unique(0x08, 8), "ram"),
        low_pcode::LOAD(low_pcode::unique(0x10, 8), low_pcode::reg(0x08, 8), "ram"),
        low_pcode::COPY(low_pcode::reg(0x00, 8), low_pcode::unique(0x10, 8)),
        low_pcode::RETURN(low_pcode::constant(0, 8)),
    };
    auto provider = std::make_shared<ScriptedPcodeProvider>(std::vector<Instruction>{
        Instruction{entry, 1, "LOW_PCODE", "LOAD / INT_ADD / STORE / LOAD / COPY / RETURN", std::move(operations)}});
    ProviderContext providers;
    providers.pcode = std::move(provider);
    providers.memory = std::make_shared<SparseMemory>(entry, std::vector<std::uint8_t>{0});
    TypeDescription uint64_pointer;
    uint64_pointer.name = "uint64_t *";
    uint64_pointer.size = 8;
    uint64_pointer.kind = TypeKind::pointer;
    uint64_pointer.element_type = "uint64_t";
    ProviderContext metadata =
        MetadataBuilder{}
            .type(integer_type("uint64_t", 8, false))
            .type(std::move(uint64_pointer))
            .prototype(entry, make_prototype("__cdecl", "uint64_t", storage("register", 0, 8),
                                             {parameter("output", "uint64_t *", storage("register", 8, 8)),
                                              parameter("value", "uint64_t", storage("register", 0x10, 8))}))
            .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(test_architecture(), providers);
    const DecompilationResult result = decompiler.decompile(FunctionDescription{"pcode_memory", entry, entry + 1});

    expect_complete_analysis(result);
    ASSERT_EQ(result.raw_instructions.size(), 1U);
    ASSERT_EQ(result.raw_instructions.front().pcode.size(), 6U);
    EXPECT_EQ(std::ranges::count(result.raw_instructions.front().pcode, PcodeOpcode::load, &PcodeOperation::opcode), 2);
    EXPECT_EQ(std::ranges::count(result.raw_instructions.front().pcode, PcodeOpcode::store, &PcodeOperation::opcode),
              1);
    const auto captured_memory_operations = std::ranges::count_if(result.pcode_provenance, [](const auto& operation) {
        return operation.opcode == "LOAD" || operation.opcode == "load" || operation.opcode == "STORE" ||
               operation.opcode == "store";
    });
    EXPECT_GE(captured_memory_operations, 1);
    for (const auto& operation : result.pcode_provenance) {
        if (operation.opcode == "LOAD" || operation.opcode == "load" || operation.opcode == "STORE" ||
            operation.opcode == "store")
            EXPECT_EQ(operation.memory_space, std::optional<std::string>{"ram"});
    }
    EXPECT_NE(result.c_source.find("pcode_memory"), std::string::npos);
    EXPECT_NE(result.c_source.find("return"), std::string::npos);
    report::verify_function_report("DirectLowPcodeLoadStoreEndToEnd",
                                   "Hand-authored Low P-Code memory operations passed directly to native analysis.",
                                   "Direct P-Code provider; Sleigh was bypassed", entry, {}, providers, result, true);
}

/// Verifies that a condition in direct Low P-Code selects between two independently terminating paths.
/// The single provider record has an internal relative CBRANCH whose sequence offset targets the second arm;
/// the false arm falls through. Distinct return values ensure native flow recovery preserves both outcomes.
TEST(DecompilerLowPcode, DirectRelativeBranchDiamond) {
    constexpr std::uint64_t entry = 0x4300;
    std::vector<PcodeOperation> operations{
        low_pcode::INT_NOTEQUAL(low_pcode::unique(0x00, 1), low_pcode::reg(0x08, 8), low_pcode::constant(0, 8)),
        // The relative offset is measured in p-code sequence slots: operation 1 + 3 targets operation 4.
        low_pcode::CBRANCH(low_pcode::constant(3, 8), low_pcode::unique(0x00, 1)),
        low_pcode::COPY(low_pcode::reg(0x00, 8), low_pcode::constant(5, 8)),
        low_pcode::RETURN(low_pcode::constant(0, 8)),
        low_pcode::COPY(low_pcode::reg(0x00, 8), low_pcode::constant(9, 8)),
        low_pcode::RETURN(low_pcode::constant(0, 8)),
    };
    ProviderContext providers;
    providers.pcode = std::make_shared<ScriptedPcodeProvider>(std::vector<Instruction>{
        Instruction{entry, 1, "LOW_PCODE", "conditional branch diamond", std::move(operations)}});
    providers.memory = std::make_shared<SparseMemory>(entry, std::vector<std::uint8_t>{0});
    const ProviderContext metadata =
        MetadataBuilder{}
            .type(integer_type("uint64_t", 8, false))
            .prototype(entry, make_prototype("__cdecl", "uint64_t", storage("register", 0, 8),
                                             {parameter("condition", "uint64_t", storage("register", 8, 8))}))
            .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(test_architecture(), providers);
    const DecompilationResult result = decompiler.decompile(FunctionDescription{"pcode_branch_diamond", entry, entry + 1});

    expect_complete_analysis(result);
    ASSERT_EQ(result.raw_instructions.size(), 1U);
    const auto& raw = result.raw_instructions.front().pcode;
    ASSERT_EQ(raw.size(), 6U);
    EXPECT_EQ(raw[1].opcode, PcodeOpcode::cbranch);
    ASSERT_EQ(raw[1].inputs.size(), 2U);
    EXPECT_EQ(raw[1].inputs[0].offset, 3U);
    EXPECT_EQ(raw[1].inputs[1].size, 1U);
    expect_contains(result.control_flow, "If");
    expect_function_body_contains(result, "pcode_branch_diamond", "if");
    expect_function_body_contains(result, "pcode_branch_diamond", "5");
    expect_function_body_contains(result, "pcode_branch_diamond", "9");
    report::verify_function_report("DirectLowPcodeBranchDiamond",
                                   "A direct Low P-Code conditional sequence branch preserves both return arms.",
                                   "Direct P-Code provider; Sleigh was bypassed", entry, {}, providers, result, true);
}

/// Verifies a byte extraction that straddles the 64-bit boundary of a 128-bit PIECE value.
/// The SUBPIECE offset is seven bytes, so the returned 64-bit window combines the low operand's last byte
/// with the high operand's lower seven bytes. Checking both named inputs and the full report protects that
/// byte-order and truncation boundary without depending on a particular C printer's parentheses.
TEST(DecompilerLowPcode, SubpieceCrossesPieceBoundary) {
    constexpr std::uint64_t entry = 0x4400;
    std::vector<PcodeOperation> operations{
        low_pcode::PIECE(low_pcode::unique(0x20, 16), low_pcode::reg(0x08, 8), low_pcode::reg(0x10, 8)),
        low_pcode::SUBPIECE(low_pcode::unique(0x30, 8), low_pcode::unique(0x20, 16), low_pcode::constant(7, 8)),
        low_pcode::COPY(low_pcode::reg(0x00, 8), low_pcode::unique(0x30, 8)),
        low_pcode::RETURN(low_pcode::constant(0, 8)),
    };
    ProviderContext providers;
    providers.pcode = std::make_shared<ScriptedPcodeProvider>(
        std::vector<Instruction>{Instruction{entry, 1, "LOW_PCODE", "PIECE / SUBPIECE boundary", std::move(operations)}});
    providers.memory = std::make_shared<SparseMemory>(entry, std::vector<std::uint8_t>{0});
    const ProviderContext metadata =
        MetadataBuilder{}
            .type(integer_type("uint64_t", 8, false))
            .prototype(entry, make_prototype("__cdecl", "uint64_t", storage("register", 0, 8),
                                             {parameter("high", "uint64_t", storage("register", 8, 8)),
                                              parameter("low", "uint64_t", storage("register", 0x10, 8))}))
            .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(test_architecture(), providers);
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"pcode_subpiece_boundary", entry, entry + 1});

    expect_complete_analysis(result);
    ASSERT_EQ(result.raw_instructions.size(), 1U);
    const auto& raw = result.raw_instructions.front().pcode;
    ASSERT_EQ(raw.size(), 4U);
    ASSERT_TRUE(raw[0].output.has_value());
    EXPECT_EQ(raw[0].opcode, PcodeOpcode::piece);
    EXPECT_EQ(raw[0].output->size, 16U);
    ASSERT_EQ(raw[0].inputs.size(), 2U);
    EXPECT_EQ(raw[0].inputs[0].size, 8U);
    EXPECT_EQ(raw[0].inputs[1].size, 8U);
    ASSERT_TRUE(raw[1].output.has_value());
    EXPECT_EQ(raw[1].opcode, PcodeOpcode::subpiece);
    EXPECT_EQ(raw[1].output->size, 8U);
    ASSERT_EQ(raw[1].inputs.size(), 2U);
    EXPECT_EQ(raw[1].inputs[0].size, 16U);
    EXPECT_EQ(raw[1].inputs[1].offset, 7U);
    expect_function_body_contains(result, "pcode_subpiece_boundary", "high");
    expect_function_body_contains(result, "pcode_subpiece_boundary", "low");
    report::verify_function_report("DirectLowPcodeSubpieceBoundary",
                                   "A direct Low P-Code SUBPIECE window crosses the join between two 64-bit inputs.",
                                   "Direct P-Code provider; Sleigh was bypassed", entry, {}, providers, result, true);
}

/// Verifies unsigned addition keeps its one-byte result width at the provider boundary.
/// The byte-sized destination forces modulo-256 truncation in Low P-Code itself, rather than relying only on
/// assignment to a narrow C return type after a wider addition has already occurred.
TEST(DecompilerLowPcode, NarrowUnsignedAdditionKeepsByteWidth) {
    constexpr std::uint64_t entry = 0x4500;
    std::vector<PcodeOperation> operations{
        low_pcode::INT_ADD(low_pcode::unique(0x00, 1), low_pcode::reg(0x08, 1), low_pcode::constant(1, 1)),
        low_pcode::COPY(low_pcode::reg(0x00, 1), low_pcode::unique(0x00, 1)),
        low_pcode::RETURN(low_pcode::constant(0, 8)),
    };
    ProviderContext providers;
    providers.pcode = std::make_shared<ScriptedPcodeProvider>(std::vector<Instruction>{
        Instruction{entry, 1, "LOW_PCODE", "one-byte unsigned increment", std::move(operations)}});
    providers.memory = std::make_shared<SparseMemory>(entry, std::vector<std::uint8_t>{0});
    const ProviderContext metadata =
        MetadataBuilder{}
            .type(integer_type("uint8_t", 1, false))
            .prototype(entry, make_prototype("__cdecl", "uint8_t", storage("register", 0, 1),
                                             {parameter("value", "uint8_t", storage("register", 8, 1))}))
            .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(test_architecture(), providers);
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"pcode_byte_increment", entry, entry + 1});

    expect_complete_analysis(result);
    ASSERT_EQ(result.raw_instructions.size(), 1U);
    const auto& raw = result.raw_instructions.front().pcode;
    ASSERT_EQ(raw.size(), 3U);
    ASSERT_TRUE(raw[0].output.has_value());
    EXPECT_EQ(raw[0].opcode, PcodeOpcode::int_add);
    EXPECT_EQ(raw[0].output->size, 1U);
    ASSERT_EQ(raw[0].inputs.size(), 2U);
    EXPECT_EQ(raw[0].inputs[0].size, 1U);
    EXPECT_EQ(raw[0].inputs[1].size, 1U);
    ASSERT_TRUE(raw[1].output.has_value());
    EXPECT_EQ(raw[1].output->size, 1U);
    ASSERT_EQ(raw[1].inputs.size(), 1U);
    EXPECT_EQ(raw[1].inputs[0].size, 1U);
    expect_function_body_contains(result, "pcode_byte_increment", "value");
    expect_function_body_contains(result, "pcode_byte_increment", "return");
    report::verify_function_report("DirectLowPcodeByteIncrement",
                                   "A direct one-byte unsigned addition retains modulo-256 result width.",
                                   "Direct P-Code provider; Sleigh was bypassed", entry, {}, providers, result, true);
}

/// Verifies the entire provider contract and the native engine's raw-flow path.
TEST(DecompilerFrontend, MaterializesProviderPcodeAndFlow) {
    try {
        auto provider = single_instruction_provider();
        auto memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>{0x90});
        Decompiler decompiler(test_architecture(), provider, memory);

        const DecompilationResult result = decompiler.decompile(FunctionDescription{"copy_one", 0, 1});

        ASSERT_EQ(result.raw_instructions.size(), 1U);
        ASSERT_EQ(result.raw_instructions.front().pcode.size(), 2U);
        EXPECT_EQ(result.raw_instructions.front().pcode.front().opcode, sleigh_runtime::PcodeOpcode::copy);
        EXPECT_FALSE(result.raw_pcode.empty());
        EXPECT_FALSE(result.high_pcode.empty());
        EXPECT_EQ(result.c_source, "\nundefined8 __cdecl copy_one(void)\n\n{\n  return 7;\n}\n");
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
}

/// Verifies that malformed provider ranges fail before native analysis starts.
TEST(DecompilerFrontend, RejectsInstructionOutsideFunctionRange) {
    try {
        auto provider = single_instruction_provider();
        auto memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>{0x90});
        Decompiler decompiler(test_architecture(), provider, memory);

        EXPECT_THROW(decompiler.decompile(FunctionDescription{"invalid", 0, 0}), std::invalid_argument);
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
}

/// Verifies that an architecture with provider-specific spaces, registers,
/// pointer width, and no stack register can bootstrap the native engine.
TEST(DecompilerFrontend, BootstrapsProviderArchitectureWithoutX86Names) {
    try {
        auto provider = generic_instruction_provider();
        auto memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>{0});
        Decompiler decompiler(generic_architecture(), provider, memory);

        const DecompilationResult result = decompiler.decompile(FunctionDescription{"generic_function", 0, 1});

        ASSERT_EQ(result.raw_instructions.size(), 1U);
        EXPECT_EQ(result.raw_instructions.front().length, 1U);
        EXPECT_EQ(result.c_source.find("RAX"), std::string::npos);
        EXPECT_EQ(result.c_source.find("RSP"), std::string::npos);
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
}

/// Verifies that LOAD/STORE address and value operands remain intact when the
/// target memory space is supplied through the canonical metadata field.
TEST(DecompilerFrontend, PreservesLoadStoreMemoryOperands) {
    try {
        auto provider = memory_operand_provider();
        auto memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>{0, 0, 0, 0, 0, 0, 0, 0});
        Decompiler decompiler(generic_architecture(), provider, memory);

        const DecompilationResult result = decompiler.decompile(FunctionDescription{"memory_function", 0, 1});

        ASSERT_EQ(result.raw_instructions.size(), 1U);
        EXPECT_EQ(result.raw_instructions.front().pcode.front().inputs.size(), 1U);
        EXPECT_FALSE(result.raw_pcode.empty());
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
}

/// Verifies the compiler-spec stack space is added to the global scope's range map before analysis uses it.
TEST(DecompilerFrontend, RegistersCompilerStackSpaceInExistingScopes) {
    constexpr std::uint64_t entry = 0x4200;
    const std::vector<std::uint8_t> function_bytes{
        0x48, 0x89, 0x4c, 0x24, 0x08, // MOV [RSP+8], RCX: create a stack-backed value.
        0x48, 0x8b, 0x44, 0x24, 0x08, // MOV RAX, [RSP+8]: recover the value from the same slot.
        0xc3,                         // RET.
    };
    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Provide the read-ahead bytes required by Sleigh.
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    auto provider = std::make_shared<SleighPcodeProvider>("x86-64.sla", memory, x86_64_context());
    ProviderContext providers;
    providers.pcode = provider;
    providers.memory = memory;
    Decompiler decompiler(test_architecture(), std::move(providers));

    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"stack_cache_growth", entry, entry + function_bytes.size()});

    ASSERT_EQ(result.raw_instructions.size(), 3U);
    EXPECT_FALSE(result.high_pcode.empty());
    EXPECT_NE(result.c_source.find("stack_cache_growth"), std::string::npos);
}

/// Verifies that union/typedef declarations, signedness, explicit composite
/// size, custom convention, custom storage, and a symbol namespace survive the
/// provider-to-native frontend boundary.
TEST(DecompilerFrontend, PreservesMetadataConventionStorageAndNamespace) {
    try {
        ProviderContext context;
        context.pcode = generic_instruction_provider();
        context.memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>{0});
        TypeDescription payload;
        payload.name = "Payload";
        payload.size = 8;
        payload.declaration = "union Payload { int32 value; uint32 bits; };";
        payload.kind = TypeKind::union_type;
        payload.fields = {TypeFieldDescription{"value", "int32", 0}, TypeFieldDescription{"bits", "uint32", 0}};
        TypeDescription payload_alias;
        payload_alias.name = "PayloadAlias";
        payload_alias.size = 8;
        payload_alias.declaration = "typedef union Payload PayloadAlias;";
        payload_alias.kind = TypeKind::typedef_type;
        payload_alias.element_type = "Payload";
        context.types = std::make_shared<MetadataProvider>(MetadataTables{
            {}, {integer_type("int32", 4, true), integer_type("uint32", 4, false), payload, payload_alias}, {}, {}});
        context.prototypes = std::make_shared<MetadataProvider>(MetadataTables{
            {},
            {},
            {{0, make_prototype("metadata_cc", "PayloadAlias", Storage{"registers", 0, 4},
                                {PrototypeParameterDescription{"payload", "Payload", Storage{"registers", 4, 4}}})}},
            {}});
        context.symbols = std::make_shared<MetadataProvider>(
            MetadataTables{{SymbolDescription{0, "run", "module::detail"}}, {}, {}, {}});
        Decompiler decompiler(generic_architecture(), std::move(context));

        const DecompilationResult result = decompiler.decompile(FunctionDescription{"fallback", 0, 1});

        EXPECT_NE(result.c_source.find("union Payload"), std::string::npos);
        EXPECT_NE(result.c_source.find("typedef union Payload PayloadAlias"), std::string::npos);
        EXPECT_NE(result.c_source.find("metadata_cc"), std::string::npos);
        EXPECT_NE(result.c_source.find("module::detail::run"), std::string::npos);
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
}

/// Verifies that instruction end-address arithmetic is checked before the
/// native flow builder can wrap back to address zero.
TEST(DecompilerFrontend, RejectsInstructionAddressOverflow) {
    auto provider = overflow_instruction_provider();
    auto memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>{0});
    Decompiler decompiler(test_architecture(), provider, memory);

    EXPECT_THROW(decompiler.decompile(FunctionDescription{"overflow", std::numeric_limits<std::uint64_t>::max() - 1,
                                                          std::numeric_limits<std::uint64_t>::max()}),
                 std::runtime_error);
}

/// Verifies that reserved numeric opcode values are rejected before casting to
/// the native OpCode enum.
TEST(DecompilerFrontend, RejectsInvalidPcodeOpcode) {
    auto provider = invalid_opcode_provider();
    auto memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>{0});
    Decompiler decompiler(test_architecture(), provider, memory);

    EXPECT_THROW(decompiler.decompile(FunctionDescription{"invalid_opcode", 0, 1}), std::runtime_error);
}

/// Captures Example 1 from machine bytes through Sleigh, native analysis, and the C printer.
TEST(DecompilerExamples, Example1StringLengthWorkerWEndToEnd) {
    // The bytes below are the complete contiguous function from Example 1.
    // Each group is one x86-64 instruction from the listing: the first three
    // save RCX/RDX/R8, SUB reserves the stack frame, and the following groups
    // implement the bounded UTF-16 scan, error assignment, optional output
    // write, epilogue, and RET. Branch targets are preserved by keeping the
    // original instruction order and relative branch bytes unchanged.
    const std::vector<std::uint8_t> function_bytes{
        0x4c, 0x89, 0x44, 0x24, 0x18,                   // MOV [RSP+0x18], R8: save param_3.
        0x48, 0x89, 0x54, 0x24, 0x10,                   // MOV [RSP+0x10], RDX: save param_2.
        0x48, 0x89, 0x4c, 0x24, 0x08,                   // MOV [RSP+0x08], RCX: save param_1.
        0x48, 0x83, 0xec, 0x18,                         // SUB RSP, 0x18: allocate locals.
        0xc7, 0x44, 0x24, 0x08, 0x00, 0x00, 0x00, 0x00, // MOV local_10, 0.
        0x48, 0x8b, 0x44, 0x24, 0x28,                   // MOV RAX, local_res10.
        0x48, 0x89, 0x04, 0x24,                         // MOV local_18, RAX: save original limit.
        0x48, 0x83, 0x7c, 0x24, 0x28, 0x00,             // CMP local_res10, 0.
        0x74, 0x2a,                                     // JZ LAB_1417515e6.
        0x48, 0x8b, 0x44, 0x24, 0x20,                   // MOV RAX, local_res8.
        0x0f, 0xb7, 0x00,                               // MOVZX EAX, word ptr [RAX]: read wchar_t.
        0x85, 0xc0,                                     // TEST EAX, EAX: test for L'\0'.
        0x74, 0x1e,                                     // JZ LAB_1417515e6.
        0x48, 0x8b, 0x44, 0x24, 0x20,                   // MOV RAX, local_res8.
        0x48, 0x83, 0xc0, 0x02,                         // ADD RAX, 2: advance UTF-16 pointer.
        0x48, 0x89, 0x44, 0x24, 0x20,                   // MOV local_res8, RAX.
        0x48, 0x8b, 0x44, 0x24, 0x28,                   // MOV RAX, local_res10.
        0x48, 0x83, 0xe8, 0x01,                         // SUB RAX, 1: decrement remaining count.
        0x48, 0x89, 0x44, 0x24, 0x28,                   // MOV local_res10, RAX.
        0xeb, 0xce,                                     // JMP LAB_1417515b4: loop back.
        0x48, 0x83, 0x7c, 0x24, 0x28, 0x00,             // CMP local_res10, 0.
        0x75, 0x08,                                     // JNZ LAB_1417515f6.
        0xc7, 0x44, 0x24, 0x08, 0x57, 0x00, 0x07, 0x80, // MOV local_10, 0x80070057.
        0x48, 0x83, 0x7c, 0x24, 0x30, 0x00,             // CMP param_3, 0.
        0x74, 0x29,                                     // JZ LAB_141751627: skip optional write.
        0x83, 0x7c, 0x24, 0x08, 0x00,                   // CMP local_10, 0.
        0x7c, 0x16,                                     // JL LAB_14175161b: failure path.
        0x48, 0x8b, 0x44, 0x24, 0x28,                   // MOV RAX, local_res10.
        0x48, 0x8b, 0x0c, 0x24,                         // MOV RCX, local_18.
        0x48, 0x2b, 0xc8,                               // SUB RCX, RAX: consumed count.
        0x48, 0x8b, 0x44, 0x24, 0x30,                   // MOV RAX, param_3.
        0x48, 0x89, 0x08,                               // MOV [RAX], RCX: store consumed count.
        0xeb, 0x0c,                                     // JMP LAB_141751627.
        0x48, 0x8b, 0x44, 0x24, 0x30,                   // MOV RAX, param_3: failure output pointer.
        0x48, 0xc7, 0x00, 0x00, 0x00, 0x00, 0x00,       // MOV [RAX], 0: clear output on failure.
        0x8b, 0x44, 0x24, 0x08,                         // MOV EAX, local_10: return status.
        0x48, 0x83, 0xc4, 0x18,                         // ADD RSP, 0x18: release locals.
        0xc3,                                           // RET.
    };

    // Sleigh reads a maximum 16-byte instruction window. Padding is mapped
    // after RET for that read-ahead, but is deliberately excluded from the
    // FunctionDescription range so it cannot become part of the function.
    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Read-ahead NOP padding.
    auto memory = std::make_shared<SparseMemory>(0x1000, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .symbol(0x1000, "StringLengthWorkerW")
            .type(legacy_type("wchar_t", 2, TypeKind::unicode_character))
            .type(legacy_type("wchar_t *", 8, TypeKind::pointer, "wchar_t"))
            .type(legacy_type("__uint64 *", 8, TypeKind::pointer, "__uint64"))
            .type(legacy_type("__uint64", 8, TypeKind::unsigned_integer))
            .type(legacy_type("long", 4, TypeKind::signed_integer))
            .type(legacy_type("int", 4, TypeKind::signed_integer))
            .prototype(0x1000, make_prototype("__cdecl", "long", storage("register", 0, 4),
                                              {parameter("param_1", "wchar_t *", storage("register", 8, 8)),
                                               parameter("param_2", "__uint64", storage("register", 0x10, 8)),
                                               parameter("param_3", "__uint64 *", storage("register", 0x80, 8))}))
            .locals(0x1000,
                    {variable("local_res8", "wchar_t *", storage("stack", 8, 8)),
                     variable("local_res10", "__uint64", storage("stack", 0x10, 8)),
                     variable("local_10", "int", storage("stack", static_cast<std::uint64_t>(-0x10), 4)),
                     variable("local_res18", "__uint64", storage("stack", static_cast<std::uint64_t>(-0x18), 8))})
            .build();
    install_metadata(providers, metadata);
    Decompiler decompiler(test_architecture(), std::move(providers));
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"StringLengthWorkerW", 0x1000, 0x1000 + function_bytes.size(), true});

    report::verify_function_report(
        "Example1StringLengthWorkerWEndToEnd", "Example 1: the complete StringLengthWorkerW machine-code function.",
        "addrsize=2, opsize=1, rexprefix=0, longMode=1", 0x1000, function_bytes, metadata, result);
}

/// Verifies fastcall's R8 binding remains usable when legacy providers omit optional SIMD and flag registers.
TEST(DecompilerExamples, X64FastcallUsesR8ForThirdParameter) {
    constexpr std::uint64_t entry = 0x140001070;
    const std::vector<std::uint8_t> function_bytes{0x42, 0x8d, 0x04, 0x02, 0xc3}; // LEA EAX, [RDX+R8]; RET.
    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory, x86_64_context());
    ArchitectureDescription architecture = make_x86_64_architecture();
    architecture.calling_convention = "default";
    // The ABI still assigns GP arguments correctly when a legacy provider exports no optional state registers.
    std::erase_if(architecture.registers, [](const RegisterDescription& reg) {
        return reg.name == "MXCSR" || reg.name == "DF" || reg.name == "GS_OFFSET";
    });
    EXPECT_TRUE(
        std::none_of(architecture.registers.begin(), architecture.registers.end(), [](const RegisterDescription& reg) {
            return reg.name == "MXCSR" || reg.name == "DF" || reg.name == "GS_OFFSET";
        }));
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .symbol(entry, "add")
            .type(legacy_type("undefined8", 8, TypeKind::unsigned_integer))
            .type(legacy_type("int4", 4, TypeKind::signed_integer))
            .prototype(entry, make_prototype("__fastcall", "int4", storage("register", 0, 4),
                                             {PrototypeParameterDescription{"param_1", "undefined8", std::nullopt},
                                              PrototypeParameterDescription{"param_2", "int4", std::nullopt},
                                              PrototypeParameterDescription{"param_3", "int4", std::nullopt}}))
            .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"add", entry, entry + function_bytes.size()});

    ASSERT_FALSE(result.c_source.empty());
    EXPECT_NE(result.c_source.find("__fastcall add"), std::string::npos);
    EXPECT_EQ(result.c_source.find("WARNING: Unknown calling convention: __fastcall"), std::string::npos);
    EXPECT_NE(result.c_source.find("param_2 + param_3"), std::string::npos);
    EXPECT_EQ(result.c_source.find("in_register_00000080"), std::string::npos);
}

/// Verifies the implicit Windows x64 fastcall model selects positional XMM slots for floating-point parameters.
TEST(DecompilerExamples, X64DefaultPrototypeReportsFastcallAndFloatingStorage) {
    constexpr std::uint64_t entry = 0x1400010f0;
    const std::vector<std::uint8_t> function_bytes{0xf3, 0x0f, 0x58, 0xc1, 0xc3}; // ADDSS XMM0, XMM1; RET.
    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory, x86_64_context());
    ArchitectureDescription architecture = make_x86_64_architecture();
    architecture.calling_convention = "default";
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .type(legacy_type("float", 4, TypeKind::floating_point))
            .prototype(entry, make_prototype("default", "float", storage("register", 0x1200, 4),
                                             {PrototypeParameterDescription{"left", "float", std::nullopt},
                                              PrototypeParameterDescription{"right", "float", std::nullopt}}))
            .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"fastcall_add_floats", entry, entry + function_bytes.size()});

    ASSERT_FALSE(result.c_source.empty());
    EXPECT_EQ(result.recovered_prototype.calling_convention, "__fastcall");
    EXPECT_EQ(result.c_source.find("__fastcall fastcall_add_floats"), std::string::npos);
    ASSERT_EQ(result.recovered_prototype.parameters.size(), 2U);
    ASSERT_TRUE(result.recovered_prototype.parameters[0].storage.has_value());
    ASSERT_TRUE(result.recovered_prototype.parameters[1].storage.has_value());
    EXPECT_EQ(result.recovered_prototype.parameters[0].storage->space.name(), "register");
    EXPECT_EQ(result.recovered_prototype.parameters[0].storage->offset, 0x1200U);
    EXPECT_EQ(result.recovered_prototype.parameters[1].storage->space.name(), "register");
    EXPECT_EQ(result.recovered_prototype.parameters[1].storage->offset, 0x1210U);
    ASSERT_TRUE(result.recovered_prototype.return_storage.has_value());
    EXPECT_EQ(result.recovered_prototype.return_storage->offset, 0x1200U);
    // ParamID reports all native input varnodes, so extra ABI candidates may follow the two typed formals.
    ASSERT_GE(result.parameter_id_inputs.size(), 2U);
    EXPECT_EQ(result.parameter_id_inputs[0].type_name, "float");
    ASSERT_TRUE(result.parameter_id_inputs[0].storage.has_value());
    EXPECT_EQ(result.parameter_id_inputs[0].storage->offset, 0x1200U);
    EXPECT_EQ(result.parameter_id_inputs[1].type_name, "float");
    ASSERT_TRUE(result.parameter_id_inputs[1].storage.has_value());
    EXPECT_EQ(result.parameter_id_inputs[1].storage->offset, 0x1210U);
}

/// Verifies Microsoft's four position-based GP/XMM slots and the first stack argument beyond the 32-byte home area.
TEST(DecompilerExamples, X64FastcallAssignsMixedPositionedArgumentsAndFifthStackSlot) {
    constexpr std::uint64_t entry = 0x140001130;
    std::vector<std::uint8_t> image_bytes{0xc3};     // RET keeps the provider-declared arguments otherwise unused.
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory, x86_64_context());
    ArchitectureDescription architecture = make_x86_64_architecture();
    architecture.calling_convention = "default";
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .type(legacy_type("int4", 4, TypeKind::signed_integer))
            .type(legacy_type("float", 4, TypeKind::floating_point))
            .prototype(entry, make_prototype("default", "void", std::nullopt,
                                             {PrototypeParameterDescription{"integer_1", "int4", std::nullopt},
                                              PrototypeParameterDescription{"floating_2", "float", std::nullopt},
                                              PrototypeParameterDescription{"integer_3", "int4", std::nullopt},
                                              PrototypeParameterDescription{"floating_4", "float", std::nullopt},
                                              PrototypeParameterDescription{"stack_5", "int4", std::nullopt}}))
            .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"fastcall_mixed_slots", entry, entry + 1});

    ASSERT_FALSE(result.c_source.empty());
    EXPECT_EQ(result.recovered_prototype.calling_convention, "__fastcall");
    ASSERT_EQ(result.recovered_prototype.parameters.size(), 5U);
    const auto& parameters = result.recovered_prototype.parameters;
    ASSERT_TRUE(parameters[0].storage.has_value());
    EXPECT_EQ(parameters[0].storage->space.name(), "register");
    EXPECT_EQ(parameters[0].storage->offset, 0x08U); // RCX: first integer/pointer argument position.
    ASSERT_TRUE(parameters[1].storage.has_value());
    EXPECT_EQ(parameters[1].storage->space.name(), "register");
    EXPECT_EQ(parameters[1].storage->offset, 0x1210U); // XMM1: second argument position, not first float slot.
    ASSERT_TRUE(parameters[2].storage.has_value());
    EXPECT_EQ(parameters[2].storage->space.name(), "register");
    EXPECT_EQ(parameters[2].storage->offset, 0x80U); // R8: third argument position.
    ASSERT_TRUE(parameters[3].storage.has_value());
    EXPECT_EQ(parameters[3].storage->space.name(), "register");
    EXPECT_EQ(parameters[3].storage->offset, 0x1230U); // XMM3: fourth argument position.
    ASSERT_TRUE(parameters[4].storage.has_value());
    EXPECT_EQ(parameters[4].storage->space.name(), "stack");
    EXPECT_EQ(parameters[4].storage->offset, 40U); // Return address plus the 32-byte shadow space.
}

/// Verifies the compiler-spec aggregate-pointer rule applies to fastcall while explicit x64 thiscall keeps its own rule
/// set.
TEST(DecompilerExamples, X64FastcallAndThiscallUseDifferentSmallAggregateRules) {
    constexpr std::uint64_t fastcall_entry = 0x140001150;
    constexpr std::uint64_t thiscall_entry = 0x140001170;
    std::vector<std::uint8_t> image_bytes(0x20U + 1U + 16U, 0x90);
    image_bytes[0] = 0xc3;    // First declared aggregate return exercises the fastcall layout.
    image_bytes[0x20] = 0xc3; // Second aggregate return starts at the explicit thiscall entry.
    auto memory = std::make_shared<SparseMemory>(fastcall_entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory, x86_64_context());
    ArchitectureDescription architecture = make_x86_64_architecture();
    architecture.calling_convention = "default";
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    TypeDescription small_aggregate;
    small_aggregate.name = "SmallAggregate3";
    small_aggregate.size = 3;
    small_aggregate.kind = TypeKind::structure;
    small_aggregate.fields = {TypeFieldDescription{"first", "char", 0}, TypeFieldDescription{"second", "char", 1},
                              TypeFieldDescription{"third", "char", 2}};
    ProviderContext metadata =
        MetadataBuilder{}
            .type(legacy_type("char", 1, TypeKind::signed_integer))
            .type(std::move(small_aggregate))
            .prototype(fastcall_entry, make_prototype("__fastcall", "SmallAggregate3", std::nullopt, {}))
            .prototype(thiscall_entry, make_prototype("__thiscall", "SmallAggregate3", std::nullopt, {}))
            .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult fastcall_result =
        decompiler.decompile(FunctionDescription{"fastcall_small_return", fastcall_entry, fastcall_entry + 1});
    const DecompilationResult thiscall_result =
        decompiler.decompile(FunctionDescription{"thiscall_small_return", thiscall_entry, thiscall_entry + 1});

    ASSERT_FALSE(fastcall_result.c_source.empty());
    ASSERT_FALSE(thiscall_result.c_source.empty());
    ASSERT_TRUE(std::any_of(fastcall_result.recovered_prototype.parameters.begin(),
                            fastcall_result.recovered_prototype.parameters.end(),
                            [](const RecoveredParameterDescription& parameter) { return parameter.hidden_return; }));
    EXPECT_TRUE(std::none_of(thiscall_result.recovered_prototype.parameters.begin(),
                             thiscall_result.recovered_prototype.parameters.end(),
                             [](const RecoveredParameterDescription& parameter) { return parameter.hidden_return; }));
    ASSERT_TRUE(thiscall_result.recovered_prototype.return_storage.has_value());
    EXPECT_EQ(thiscall_result.recovered_prototype.return_storage->offset, 0U); // Small returns stay in RAX here.
}

/// Verifies Windows x64 uses its two-byte wchar_t size when selecting wide string-copy recovery.
TEST(DecompilerExamples, X64WindowsWcharWidthMatchesCompilerSpecification) {
    constexpr std::uint64_t entry = 0x140001190;
    const std::vector<std::uint8_t> function_bytes{
        0x48, 0xb8, 0x57, 0x00, 0x49, 0x00, 0x44, 0x00, 0x45, 0x00, // MOV RAX, UTF-16 "WIDE".
        0x48, 0x89, 0x01,                                           // MOV [RCX], RAX.
        0xc3,                                                       // RET.
    };
    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory, x86_64_context());
    ArchitectureDescription architecture = make_x86_64_architecture();
    architecture.calling_convention = "default";
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .type(legacy_type("wchar2", 2, TypeKind::unicode_character))
            .type(pointer_type("Wchar2Ptr", "wchar2"))
            .prototype(entry, make_prototype("default", "void", std::nullopt,
                                             {PrototypeParameterDescription{"destination", "Wchar2Ptr",
                                                                            storage("register", 8, 8)}}))
            .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"windows_wide_copy", entry, entry + function_bytes.size()});

    ASSERT_FALSE(result.c_source.empty());
    EXPECT_NE(result.c_source.find("builtin_wcsncpy"), std::string::npos);
    EXPECT_NE(result.c_source.find("L\"WIDE\""), std::string::npos);
    EXPECT_NE(result.c_source.find(",4);"), std::string::npos);
}

/// Verifies every Windows x64 convention resolves, while an unspecified convention stays out of C++ text.
TEST(DecompilerExamples, X64WindowsCallingConventionsAreKnown) {
    constexpr std::array<std::string_view, 5> conventions{"default", "__cdecl", "__fastcall", "__stdcall",
                                                          "__thiscall"};
    for (std::size_t index = 0; index < conventions.size(); ++index) {
        const std::uint64_t entry = 0x1400010a0 + index * 0x20;
        std::vector<std::uint8_t> image_bytes{0xc3};     // RET.
        image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
        auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
        SleighPcodeProvider provider("x86-64.sla", memory, x86_64_context());
        ArchitectureDescription architecture = make_x86_64_architecture();
        architecture.calling_convention = "default";
        ProviderContext providers;
        providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
        providers.memory = memory;
        ProviderContext metadata =
            MetadataBuilder{}
                .symbol(entry, "convention_target")
                .prototype(entry, make_prototype(std::string(conventions[index]), "void", std::nullopt, {}))
                .build();
        install_metadata(providers, metadata);

        Decompiler decompiler(std::move(architecture), std::move(providers));
        const DecompilationResult result =
            decompiler.decompile(FunctionDescription{"convention_target", entry, entry + 1});

        ASSERT_FALSE(result.c_source.empty()) << conventions[index];
        EXPECT_EQ(result.c_source.find("WARNING: Unknown calling convention"), std::string::npos) << conventions[index];
        if (conventions[index] == "default")
            EXPECT_EQ(result.c_source.find("default convention_target"), std::string::npos)
                << "the platform's implicit ABI must not be emitted as an invalid C++ token";
    }
}

/// Verifies an architecture whose selected default is `__cdecl` still installs a real named fastcall model.
TEST(DecompilerExamples, X64CdeclDefaultKeepsNamedFastcallModel) {
    constexpr std::uint64_t entry = 0x140001120;
    std::vector<std::uint8_t> image_bytes{0xc3};     // RET.
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory, x86_64_context());
    ArchitectureDescription architecture = make_x86_64_architecture();
    architecture.calling_convention = "__cdecl";
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata = MetadataBuilder{}
                                   .symbol(entry, "cdecl_default_fastcall_target")
                                   .prototype(entry, make_prototype("__fastcall", "void", std::nullopt, {}))
                                   .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"cdecl_default_fastcall_target", entry, entry + 1});

    EXPECT_EQ(result.recovered_prototype.calling_convention, "__fastcall");
    EXPECT_NE(result.c_source.find("__fastcall cdecl_default_fastcall_target"), std::string::npos);
    EXPECT_EQ(result.c_source.find("WARNING: Unknown calling convention"), std::string::npos);
}

/// Verifies that an unmatched x86-64 R8 input uses its register name instead of a raw storage offset.
TEST(DecompilerExamples, X64IrregularRegisterInputUsesReadableName) {
    constexpr std::uint64_t entry = 0x140001090;
    const std::vector<std::uint8_t> function_bytes{0x42, 0x8d, 0x04, 0x02, 0xc3}; // LEA EAX, [RDX+R8]; RET.
    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory, x86_64_context());
    ArchitectureDescription architecture = make_x86_64_architecture();
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .symbol(entry, "unmatched_r8_input")
            .type(legacy_type("int4", 4, TypeKind::signed_integer))
            .prototype(entry, make_prototype("__fastcall", "int4", storage("register", 0, 4),
                                             {PrototypeParameterDescription{"param_1", "int4", std::nullopt}}))
            .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"unmatched_r8_input", entry, entry + function_bytes.size()});

    ASSERT_FALSE(result.c_source.empty());
    EXPECT_NE(result.c_source.find("in_R8"), std::string::npos);
    EXPECT_EQ(result.c_source.find("in_register_00000080"), std::string::npos);
}

/// Runs the Visual Studio `bsearch` example through the real decoder and
/// decompiler, including provider-backed `__doserrno` and callback metadata.
TEST(DecompilerExamples, Example2BsearchEndToEnd) {
    // The following groups are the complete Example 2 instruction listing.
    const std::vector<std::uint8_t> function_bytes{
        0x48, 0x8b, 0xc4,                   // MOV RAX, RSP.
        0x48, 0x89, 0x58, 0x08,             // MOV [RAX+local_res8], RBX.
        0x48, 0x89, 0x68, 0x10,             // MOV [RAX+local_res10], RBP.
        0x48, 0x89, 0x70, 0x18,             // MOV [RAX+local_res18], RSI.
        0x48, 0x89, 0x78, 0x20,             // MOV [RAX+local_res20], RDI.
        0x41, 0x55,                         // PUSH R13.
        0x41, 0x56,                         // PUSH R14.
        0x41, 0x57,                         // PUSH R15.
        0x48, 0x83, 0xec, 0x20,             // SUB RSP, 0x20.
        0x49, 0x8d, 0x78, 0xff,             // LEA RDI, [_NumOfElements-1].
        0x45, 0x33, 0xf6,                   // XOR R14D, R14D.
        0x4d, 0x8b, 0xf9,                   // MOV R15, _SizeOfElements.
        0x49, 0x8b, 0xf0,                   // MOV RSI, _NumOfElements.
        0x48, 0x8b, 0xda,                   // MOV RBX, _Base.
        0x4c, 0x8b, 0xe9,                   // MOV R13, _Key.
        0x49, 0x0f, 0xaf, 0xf9,             // IMUL RDI, _SizeOfElements.
        0x48, 0x03, 0xfa,                   // ADD RDI, _Base.
        0x48, 0x85, 0xd2,                   // TEST _Base, _Base.
        0x75, 0x36,                         // JNZ LAB_14170cae6.
        0x4d, 0x85, 0xc0,                   // TEST _NumOfElements, _NumOfElements.
        0x74, 0x31,                         // JZ LAB_14170cae6.
        0xe8, 0x4a, 0x45, 0x00, 0x00,       // CALL __doserrno.
        0xc7, 0x00, 0x16, 0x00, 0x00, 0x00, // MOV [RAX], 0x16.
        0xe8, 0xaf, 0x94, 0x00, 0x00,       // CALL FUN_141715f74.
        0x33, 0xc0,                         // XOR EAX, EAX.
        0x48, 0x8b, 0x5c, 0x24, 0x40,       // MOV RBX, [RSP+local_res8].
        0x48, 0x8b, 0x6c, 0x24, 0x48,       // MOV RBP, [RSP+local_res10].
        0x48, 0x8b, 0x74, 0x24, 0x50,       // MOV RSI, [RSP+local_res18].
        0x48, 0x8b, 0x7c, 0x24, 0x58,       // MOV RDI, [RSP+local_res20].
        0x48, 0x83, 0xc4, 0x20,             // ADD RSP, 0x20.
        0x41, 0x5f,                         // POP R15.
        0x41, 0x5e,                         // POP R14.
        0x41, 0x5d,                         // POP R13.
        0xc3,                               // RET.
        0x4d, 0x85, 0xc9,                   // TEST _SizeOfElements, _SizeOfElements.
        0x74, 0xca,                         // JZ LAB_14170cab5.
        0x4c, 0x39, 0x74, 0x24, 0x60,       // CMP [_PtFuncCompare], R14.
        0x74, 0xc3,                         // JZ LAB_14170cab5.
        0x48, 0x3b, 0xd7,                   // CMP _Base, RDI.
        0x77, 0xce,                         // JA LAB_14170cac5.
        0x48, 0x8b, 0xee,                   // MOV RBP, RSI.
        0x48, 0xd1, 0xed,                   // SHR RBP, 0x1.
        0x74, 0x41,                         // JZ LAB_14170cb40.
        0x40, 0xf6, 0xc6, 0x01,             // TEST SIL, 0x1.
        0x48, 0x8d, 0x75, 0xff,             // LEA RSI, [RBP-1].
        0x49, 0x8b, 0xcd,                   // MOV _Key, R13.
        0x48, 0x0f, 0x45, 0xf5,             // CMOVNZ RSI, RBP.
        0x4c, 0x8b, 0xf6,                   // MOV R14, RSI.
        0x4d, 0x0f, 0xaf, 0xf7,             // IMUL R14, R15.
        0x4c, 0x03, 0xf3,                   // ADD R14, RBX.
        0x49, 0x8b, 0xd6,                   // MOV _Base, R14.
        0xff, 0x54, 0x24, 0x60,             // CALL [_PtFuncCompare].
        0x85, 0xc0,                         // TEST EAX, EAX.
        0x74, 0x18,                         // JZ LAB_14170cb3b.
        0x79, 0x08,                         // JNS LAB_14170cb2d.
        0x49, 0x8b, 0xfe,                   // MOV RDI, R14.
        0x49, 0x2b, 0xff,                   // SUB RDI, R15.
        0xeb, 0x07,                         // JMP LAB_14170cb34.
        0x4b, 0x8d, 0x1c, 0x3e,             // LEA RBX, [R14+R15].
        0x48, 0x8b, 0xf5,                   // MOV RSI, RBP.
        0x48, 0x3b, 0xdf,                   // CMP RBX, RDI.
        0x76, 0xbe,                         // JBE LAB_14170caf7.
        0xeb, 0x8a,                         // JMP LAB_14170cac5.
        0x49, 0x8b, 0xc6,                   // MOV RAX, R14.
        0xeb, 0x87,                         // JMP LAB_14170cac7.
        0x45, 0x33, 0xf6,                   // XOR R14D, R14D.
        0x48, 0x85, 0xf6,                   // TEST RSI, RSI.
        0x0f, 0x84, 0x79, 0xff, 0xff, 0xff, // JZ LAB_14170cac5.
        0x48, 0x8b, 0xd3,                   // MOV _Base, RBX.
        0x49, 0x8b, 0xcd,                   // MOV _Key, R13.
        0xff, 0x54, 0x24, 0x60,             // CALL [_PtFuncCompare].
        0x85, 0xc0,                         // TEST EAX, EAX.
        0x49, 0x0f, 0x45, 0xde,             // CMOVNZ RBX, R14.
        0x48, 0x8b, 0xc3,                   // MOV RAX, RBX.
        0xe9, 0x63, 0xff, 0xff, 0xff,       // JMP LAB_14170cac7.
    };
    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    auto memory = std::make_shared<SparseMemory>(0x14170ca74, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ArchitectureDescription architecture = test_architecture();
    architecture.calling_convention = "__cdecl";
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    auto children = std::make_shared<std::map<std::uint64_t, std::string>>();
    ProviderContext metadata =
        MetadataBuilder{}
            .on_symbol([children](std::uint64_t address) -> std::optional<SymbolDescription> {
                if (address == 0x14170ca74)
                    return SymbolDescription{address, "bsearch", ""};
                if (address == 0)
                    return std::nullopt;
                if (children->empty())
                    (*children)[address] = "__doserrno";
                else if (!children->contains(address))
                    (*children)[address] = "FUN_141715f74";
                return SymbolDescription{address, children->at(address), ""};
            })
            .type(legacy_type("void", 1, TypeKind::void_type))
            .type(legacy_type("int", 4, TypeKind::signed_integer))
            .type(legacy_type("size_t", 8, TypeKind::unsigned_integer))
            .type(legacy_type("ulonglong", 8, TypeKind::unsigned_integer))
            .type(legacy_type("ulong", 8, TypeKind::unsigned_integer))
            .type(legacy_type("void *", 8, TypeKind::pointer, "void"))
            .type(legacy_type("ulong *", 8, TypeKind::pointer, "ulong"))
            .type(legacy_type("_PtFuncCompare *", 8, TypeKind::pointer, "void"))
            .on_prototype([children](std::uint64_t address) -> std::optional<PrototypeDescription> {
                if (address == 0x14170ca74)
                    return make_prototype("__cdecl", "void *", storage("register", 0, 8),
                                          {parameter("_Key", "void *", storage("register", 8, 8)),
                                           parameter("_Base", "void *", storage("register", 0x10, 8)),
                                           parameter("_NumOfElements", "size_t", storage("register", 0x80, 8)),
                                           parameter("_SizeOfElements", "size_t", storage("register", 0x88, 8)),
                                           parameter("_PtFuncCompare", "_PtFuncCompare *", storage("stack", 0x60, 8))});
                const auto child = children->find(address);
                if (child != children->end() && child->second == "__doserrno")
                    return make_prototype("default", "ulong *", storage("register", 0, 8), {});
                if (child != children->end())
                    return make_prototype("default", "void", std::nullopt, {});
                return std::nullopt;
            })
            .locals(0x14170ca74, {variable("local_res8", "undefined8", storage("stack", 8, 8)),
                                  variable("local_res10", "undefined8", storage("stack", 0x10, 8)),
                                  variable("local_res18", "undefined8", storage("stack", 0x18, 8)),
                                  variable("local_res20", "undefined8", storage("stack", 0x20, 8))})
            .build();
    install_metadata(providers, metadata);
    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"bsearch", 0x14170ca74, 0x14170ca74 + function_bytes.size(), true});

    // The High CFG table is the graph that owns SSA blocks; checking reciprocal slots here protects phi routing from
    // accidentally using the separately decoded machine CFG or a display-order reconstruction.
    ASSERT_FALSE(result.high_control_flow_blocks.empty());
    ASSERT_FALSE(result.high_control_flow_edges.empty());
    std::set<std::uint32_t> high_block_ids;
    for (const auto& block : result.high_control_flow_blocks)
        EXPECT_TRUE(high_block_ids.insert(block.id).second);
    std::set<std::pair<std::uint32_t, std::uint32_t>> high_outgoing_slots;
    std::set<std::pair<std::uint32_t, std::uint32_t>> high_incoming_slots;
    std::size_t captured_cbranch_edge_count = 0U;
    for (const auto& edge : result.high_control_flow_edges) {
        EXPECT_TRUE(high_block_ids.contains(edge.source_block));
        EXPECT_TRUE(high_block_ids.contains(edge.target_block));
        EXPECT_TRUE(high_outgoing_slots.emplace(edge.source_block, edge.outgoing_ordinal).second);
        EXPECT_TRUE(high_incoming_slots.emplace(edge.target_block, edge.incoming_ordinal).second);
        if (edge.condition_state == recode::core::DecompilationHighControlFlowConditionState::cbranch) {
            ++captured_cbranch_edge_count;
            ASSERT_TRUE(edge.branch_condition_value.has_value());
            ASSERT_TRUE(edge.condition_boolean_flip.has_value());
            ASSERT_TRUE(edge.fallthrough_when_true.has_value());
            // Ghidra's `beginOpAll` exports alive PcodeOps, while CFG terminators can remain available only through
            // their BlockBasic after optimization. The condition Varnode must still exist in the captured DFG.
            EXPECT_TRUE(std::ranges::any_of(result.varnode_provenance, [&](const auto& value) {
                return value.create_index == *edge.branch_condition_value;
            }));
        } else if (edge.condition_state == recode::core::DecompilationHighControlFlowConditionState::no_condition) {
            EXPECT_FALSE(edge.branch_condition_value.has_value());
            EXPECT_FALSE(edge.native_true_edge.has_value());
            EXPECT_FALSE(edge.condition_boolean_flip.has_value());
            EXPECT_FALSE(edge.fallthrough_when_true.has_value());
        }
    }
    EXPECT_GT(captured_cbranch_edge_count, 0U)
        << "the bsearch fixture must exercise native CBRANCH operand and polarity capture";

    // Each MULTIEQUAL operand stays indexed by its native input ordinal and names the exact reciprocal CFG edge.
    std::size_t phi_operation_count = 0U;
    for (const auto& operation : result.pcode_provenance) {
        if (operation.opcode != "MULTIEQUAL") {
            EXPECT_TRUE(operation.phi_inputs.empty());
            continue;
        }
        ++phi_operation_count;
        ASSERT_TRUE(operation.parent_block.has_value());
        ASSERT_EQ(operation.phi_inputs.size(), operation.input_varnodes.size());
        for (std::size_t operand = 0; operand < operation.phi_inputs.size(); ++operand) {
            const auto& phi_input = operation.phi_inputs[operand];
            EXPECT_EQ(phi_input.operand_ordinal, operand);
            ASSERT_TRUE(phi_input.predecessor_block.has_value());
            ASSERT_TRUE(phi_input.predecessor_outgoing_ordinal.has_value());
            ASSERT_TRUE(phi_input.incoming_ordinal.has_value());
            bool matching_high_edge_found = false;
            for (const auto& edge : result.high_control_flow_edges)
                if (edge.source_block == *phi_input.predecessor_block && edge.target_block == *operation.parent_block &&
                    edge.outgoing_ordinal == *phi_input.predecessor_outgoing_ordinal &&
                    edge.incoming_ordinal == *phi_input.incoming_ordinal)
                    matching_high_edge_found = true;
            EXPECT_TRUE(matching_high_edge_found);
        }
    }
    EXPECT_GT(phi_operation_count, 0U) << "the bsearch loop must exercise native MULTIEQUAL predecessor capture";

    report::verify_function_report("Example2BsearchEndToEnd", "Example 2: the complete x64 bsearch implementation.",
                                   "addrsize=2, opsize=1, rexprefix=0, longMode=1", 0x14170ca74, function_bytes,
                                   metadata, result);
}

/// Runs Example 3 through the complete native pipeline, including typed child
/// calls to the two helpers and the external `rand()` function.
TEST(DecompilerExamples, Example3TypedChildCallEndToEnd) {
    // These bytes are the complete contiguous function from Example 3.
    // The prologue saves RBX/RDI and reserves 0x40 bytes; MOVAPS saves XMM6
    // and XMM7; the first two CALL instructions target the supplied helper
    // symbols; the conditional body blends floating-point values; the second
    // branch calls rand(); and the epilogue restores all nonvolatile state.
    const std::vector<std::uint8_t> function_bytes{
        0x48, 0x89, 0x5c, 0x24, 0x08,                   // MOV [RSP+8], RBX: save local_res8.
        0x57,                                           // PUSH RDI: save the nonvolatile integer register.
        0x48, 0x83, 0xec, 0x40,                         // SUB RSP, 0x40: allocate the stack frame.
        0x0f, 0x29, 0x74, 0x24, 0x30,                   // MOVAPS [RSP+0x30], XMM6: save local_18.
        0x8b, 0xfa,                                     // MOV EDI, EDX: copy param_2 into the selector register.
        0x48, 0x8b, 0xd9,                               // MOV RBX, RCX: copy param_1 into the saved context.
        0x0f, 0x29, 0x7c, 0x24, 0x20,                   // MOVAPS [RSP+0x20], XMM7: save local_28.
        0xe8, 0xc6, 0x84, 0xff, 0xff,                   // CALL FUN_14032b6f4: first helper call.
        0x48, 0x8b, 0xcb,                               // MOV RCX, RBX: pass param_1 to the second helper.
        0x0f, 0x28, 0xf8,                               // MOVAPS XMM7, XMM0: preserve the helper result.
        0xe8, 0xa7, 0x83, 0xff, 0xff,                   // CALL FUN_14032b5e0: second helper call.
        0x0f, 0x28, 0xf0,                               // MOVAPS XMM6, XMM0: preserve the second result.
        0x85, 0xff,                                     // TEST EDI, EDI: select the random/direct branch.
        0x74, 0x24,                                     // JZ LAB_140333264: use rand when param_2 is zero.
        0xf3, 0x0f, 0x5c, 0xf7,                         // SUBSS XMM6, XMM7: subtract helper results.
        0x40, 0x0f, 0xb6, 0xc7,                         // MOVZX EAX, DIL: reduce param_2 to one byte.
        0x66, 0x0f, 0x6e, 0xc8,                         // MOVD XMM1, EAX: move selector into an XMM register.
        0x0f, 0x5b, 0xc9,                               // CVTDQ2PS XMM1, XMM1: convert selector to float.
        0xf3, 0x0f, 0x59, 0x0d, 0x79, 0xfd, 0x50, 0x01, // MULSS XMM1, [DAT_141842fd0].
        0xf3, 0x0f, 0x59, 0xf1,                         // MULSS XMM6, XMM1: scale the difference.
        0xf3, 0x0f, 0x58, 0xf7,                         // ADDSS XMM6, XMM7: add the base value.
        0x0f, 0x28, 0xc6,                               // MOVAPS XMM0, XMM6: select the direct result.
        0xeb, 0x20,                                     // JMP LAB_140333284: join both branches.
        0xe8, 0xa7, 0x27, 0x3d, 0x01,                   // CALL rand: typed child call returning int in EAX.
        0xf3, 0x0f, 0x5c, 0xf7,                         // SUBSS XMM6, XMM7: subtract helper results.
        0x66, 0x0f, 0x6e, 0xc0,                         // MOVD XMM0, EAX: convert rand result input.
        0x0f, 0x5b, 0xc0,                               // CVTDQ2PS XMM0, XMM0: convert rand result to float.
        0xf3, 0x0f, 0x59, 0x05, 0xfc, 0xd1, 0x53, 0x01, // MULSS XMM0, [DAT_141870478].
        0xf3, 0x0f, 0x59, 0xc6,                         // MULSS XMM0, XMM6: scale the random result.
        0xf3, 0x0f, 0x58, 0xc7,                         // ADDSS XMM0, XMM7: add the base value.
        0x48, 0x8b, 0x5c, 0x24, 0x50,                   // MOV RBX, [RSP+0x50]: restore local_res8.
        0x0f, 0x28, 0x74, 0x24, 0x30,                   // MOVAPS XMM6, [RSP+0x30]: restore local_18.
        0x0f, 0x28, 0x7c, 0x24, 0x20,                   // MOVAPS XMM7, [RSP+0x20]: restore local_28.
        0x48, 0x83, 0xc4, 0x40,                         // ADD RSP, 0x40: release the stack frame.
        0x5f,                                           // POP RDI: restore the nonvolatile integer register.
        0xc3,                                           // RET: return the selected value.
    };

    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    auto memory = std::make_shared<SparseMemory>(0x140333210, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ArchitectureDescription architecture = test_architecture();
    architecture.calling_convention = "__fastcall";
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .symbol(0x140333210, "FUN_140333210")
            .symbol(0x14032b6f4, "FUN_14032b6f4")
            .symbol(0x14032b5e0, "FUN_14032b5e0")
            .symbol(0x141705a10, "rand")
            .type(legacy_type("undefined1", 1, TypeKind::unsigned_integer))
            .type(legacy_type("undefined8", 8, TypeKind::unsigned_integer))
            .type(legacy_type("undefined1[16]", 16, TypeKind::array, "undefined1", 16))
            .type(legacy_type("int", 4, TypeKind::signed_integer))
            .type(legacy_type("uint", 4, TypeKind::unsigned_integer))
            .type(legacy_type("float", 4, TypeKind::floating_point))
            .prototype(0x140333210, make_prototype("__fastcall", "int", storage("register", 0, 4),
                                                   {parameter("param_1", "undefined8", storage("register", 8, 8)),
                                                    parameter("param_2", "int", storage("register", 0x10, 4))}))
            .prototype(0x14032b6f4, make_prototype("default", "void", std::nullopt, {}))
            .prototype(0x14032b5e0, make_prototype("default", "void", std::nullopt,
                                                   {parameter("param_1", "undefined8", storage("register", 8, 8))}))
            .prototype(0x141705a10, make_prototype("default", "int", storage("register", 0, 4), {}))
            .locals(0x140333210,
                    {variable("local_res8", "undefined8", storage("stack", 8, 8)),
                     variable("local_18", "undefined1[16]", storage("stack", static_cast<std::uint64_t>(-0x18), 16)),
                     variable("local_28", "undefined1[16]", storage("stack", static_cast<std::uint64_t>(-0x28), 16))})
            .build();
    install_metadata(providers, metadata);
    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult result = decompiler.decompile(
        FunctionDescription{"FUN_140333210", 0x140333210, 0x140333210 + function_bytes.size(), true});

    report::verify_function_report(
        "Example3TypedChildCallEndToEnd",
        "Example 3: a typed caller with direct helpers, floating-point branches, and rand().",
        "addrsize=2, opsize=1, rexprefix=0, longMode=1", 0x140333210, function_bytes, metadata, result);
}

/// Exercises the iterator loop and indirect callback call from Example 4.
TEST(DecompilerExamples, Example4VectorConstructorIteratorEndToEnd) {
    // Shared metadata bricks keep the provider declaration compact while the following groups remain the complete
    // Example 4 instruction listing.
    const std::vector<std::uint8_t> function_bytes{
        0x48, 0x89, 0x5c, 0x24, 0x08, // MOV [RSP+local_res8], RBX: save RBX.
        0x48, 0x89, 0x6c, 0x24, 0x10, // MOV [RSP+local_res10], RBP: save RBP.
        0x48, 0x89, 0x74, 0x24, 0x18, // MOV [RSP+local_res18], RSI: save RSI.
        0x57,                         // PUSH RDI: save RDI.
        0x48, 0x83, 0xec, 0x20,       // SUB RSP, 0x20: allocate the stack frame.
        0x49, 0x8b, 0xf1,             // MOV RSI, R9: save callback.
        0x41, 0x8b, 0xd8,             // MOV EBX, R8D: save element count.
        0x48, 0x8b, 0xea,             // MOV RBP, RDX: save element stride.
        0x48, 0x8b, 0xf9,             // MOV RDI, RCX: save current element.
        0xeb, 0x08,                   // JMP LAB_14000153a: enter loop check.
        0x48, 0x8b, 0xcf,             // MOV RCX, RDI: pass current element.
        0xff, 0xd6,                   // CALL RSI: invoke element constructor.
        0x48, 0x03, 0xfd,             // ADD RDI, RBP: advance by stride.
        0xff, 0xcb,                   // DEC EBX: decrement remaining count.
        0x79, 0xf4,                   // JNS LAB_140001532: continue while non-negative.
        0x48, 0x8b, 0x5c, 0x24, 0x30, // MOV RBX, [RSP+local_res8]: restore RBX.
        0x48, 0x8b, 0x6c, 0x24, 0x38, // MOV RBP, [RSP+local_res10]: restore RBP.
        0x48, 0x8b, 0x74, 0x24, 0x40, // MOV RSI, [RSP+local_res18]: restore RSI.
        0x48, 0x83, 0xc4, 0x20,       // ADD RSP, 0x20: release the stack frame.
        0x5f,                         // POP RDI: restore RDI.
        0xc3,                         // RET: return.
    };
    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90);
    auto memory = std::make_shared<SparseMemory>(0x140001500, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ArchitectureDescription architecture = test_architecture();
    architecture.calling_convention = "__cdecl";
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .symbol(0x140001500, "vector_constructor_iterator")
            .type(legacy_type("void", 1, TypeKind::void_type))
            .type(legacy_type("int", 4, TypeKind::signed_integer))
            .type(legacy_type("__uint64", 8, TypeKind::unsigned_integer))
            .type(legacy_type("void *", 8, TypeKind::pointer, "void"))
            .type(legacy_type("_func_void_ptr_void_ptr *", 8, TypeKind::pointer, "void"))
            .prototype(0x140001500, make_prototype("__cdecl", "void", std::nullopt,
                                                   {parameter("param_1", "void *", storage("register", 8, 8)),
                                                    parameter("param_2", "__uint64", storage("register", 0x10, 8)),
                                                    parameter("param_3", "int", storage("register", 0x80, 4)),
                                                    parameter("param_4", "_func_void_ptr_void_ptr *",
                                                              storage("register", 0x88, 8))}))
            .locals(0x140001500, {variable("local_res8", "undefined8", storage("stack", 8, 8)),
                                  variable("local_res10", "undefined8", storage("stack", 0x10, 8)),
                                  variable("local_res18", "undefined8", storage("stack", 0x18, 8))})
            .build();
    install_metadata(providers, metadata);
    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult result = decompiler.decompile(
        FunctionDescription{"vector_constructor_iterator", 0x140001500, 0x140001500 + function_bytes.size(), true});

    report::verify_function_report("Example4VectorConstructorIteratorEndToEnd",
                                   "Example 4: a vector constructor iterator function with loop control flow.",
                                   "addrsize=2, opsize=1, rexprefix=0, longMode=1", 0x140001500, function_bytes,
                                   metadata, result);
}

/// Exercises the bounded slot append and typed allocation call from Example 5.
TEST(DecompilerExamples, Example5SlotAppendEndToEnd) {
    // Shared metadata bricks keep this scenario's provider declaration beside its machine bytes.
    // The following groups are the complete Example 5 instruction listing.
    const std::vector<std::uint8_t> function_bytes{
        0x48, 0x89, 0x5c, 0x24, 0x08, // MOV [RSP+local_res8], RBX: save RBX.
        0x48, 0x89, 0x6c, 0x24, 0x10, // MOV [RSP+local_res10], RBP: save RBP.
        0x48, 0x89, 0x74, 0x24, 0x18, // MOV [RSP+local_res18], RSI: save RSI.
        0x57,                         // PUSH RDI: save RDI.
        0x48, 0x83, 0xec, 0x20,       // SUB RSP, 0x20: allocate the stack frame.
        0x0f, 0xb6, 0xfa,             // MOVZX EDI, DL: mask the slot selector.
        0x49, 0x8b, 0xe8,             // MOV RBP, R8: save param_3.
        0x48, 0x8b, 0xf2,             // MOV RSI, RDX: save param_2.
        0x48, 0x8b, 0x04, 0xf9,       // MOV RAX, [RCX+RDI*8]: load the slot record.
        0x48, 0x8b, 0xd9,             // MOV RBX, RCX: save table base.
        0x48, 0x85, 0xc0,             // TEST RAX, RAX: check for an empty slot.
        0x74, 0x06,                   // JZ LAB_1415016b3: allocate when empty.
        0x83, 0x78, 0x40, 0x07,       // CMP [RAX+0x40], 0x7: check record capacity.
        0x75, 0x19,                   // JNZ LAB_1415016cc: append to a non-full record.
        0xb9, 0x80, 0x00, 0x00, 0x00, // MOV ECX, 0x80: request record allocation.
        0xe8, 0x87, 0xf9, 0xaf, 0xfe, // CALL FUN_140001044: allocate a record.
        0x48, 0x8b, 0x0c, 0xfb,       // MOV RCX, [RBX+RDI*8]: load previous slot head.
        0x83, 0x60, 0x40, 0x00,       // AND [RAX+0x40], 0: clear record count.
        0x48, 0x89, 0x08,             // MOV [RAX], RCX: link previous slot head.
        0x48, 0x89, 0x04, 0xfb,       // MOV [RBX+RDI*8], RAX: publish new record.
        0x8b, 0x48, 0x40,             // MOV ECX, [RAX+0x40]: load record count.
        0x48, 0x8b, 0x5c, 0x24, 0x30, // MOV RBX, [RSP+local_res8]: restore RBX.
        0x48, 0x89, 0x74, 0xc8, 0x48, // MOV [RAX+RCX*8+0x48], RSI: store param_2.
        0x48, 0x8b, 0x48, 0x40,       // MOV RCX, [RAX+0x40]: reload record count.
        0x48, 0x8b, 0x74, 0x24, 0x40, // MOV RSI, [RSP+local_res18]: restore RSI.
        0x48, 0x89, 0x6c, 0xc8, 0x08, // MOV [RAX+RCX*8+0x8], RBP: store param_3.
        0xff, 0x40, 0x40,             // INC [RAX+0x40]: increment record count.
        0x48, 0x8b, 0x6c, 0x24, 0x38, // MOV RBP, [RSP+local_res10]: restore RBP.
        0x48, 0x83, 0xc4, 0x20,       // ADD RSP, 0x20: release the stack frame.
        0x5f,                         // POP RDI: restore RDI.
        0xc3,                         // RET: return.
    };
    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90);
    auto memory = std::make_shared<SparseMemory>(0x141501684, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ArchitectureDescription architecture = test_architecture();
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .on_symbol([](std::uint64_t address) -> std::optional<SymbolDescription> {
                if (address == 0x141501684)
                    return SymbolDescription{address, "FUN_141501684", ""};
                if (address != 0)
                    return SymbolDescription{address, "FUN_140001044", ""};
                return std::nullopt;
            })
            .type(legacy_type("void", 1, TypeKind::void_type))
            .type(legacy_type("int", 4, TypeKind::signed_integer))
            .type(legacy_type("longlong", 8, TypeKind::unsigned_integer))
            .type(legacy_type("ulonglong", 8, TypeKind::unsigned_integer))
            .type(legacy_type("undefined8", 8, TypeKind::unsigned_integer))
            .type(legacy_type("longlong *", 8, TypeKind::pointer, "undefined8"))
            .type(legacy_type("undefined8 *", 8, TypeKind::pointer, "undefined8"))
            .type(legacy_type("void *", 8, TypeKind::pointer, "undefined8"))
            .on_prototype([](std::uint64_t address) -> std::optional<PrototypeDescription> {
                if (address == 0x141501684)
                    return make_prototype("default", "void", std::nullopt,
                                          {parameter("param_1", "longlong", storage("register", 8, 8)),
                                           parameter("param_2", "ulonglong", storage("register", 0x10, 8)),
                                           parameter("param_3", "undefined8", storage("register", 0x80, 8))});
                if (address != 0)
                    return make_prototype("default", "void *", storage("register", 0, 8), {});
                return std::nullopt;
            })
            .locals(0x141501684, {variable("local_res8", "undefined8", storage("stack", 8, 8)),
                                  variable("local_res10", "undefined8", storage("stack", 0x10, 8)),
                                  variable("local_res18", "undefined8", storage("stack", 0x18, 8))})
            .build();
    install_metadata(providers, metadata);
    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult result = decompiler.decompile(
        FunctionDescription{"FUN_141501684", 0x141501684, 0x141501684 + function_bytes.size(), true});

    report::verify_function_report("Example5SlotAppendEndToEnd", "Example 5: the complete slot-append helper function.",
                                   "addrsize=2, opsize=1, rexprefix=0, longMode=1", 0x141501684, function_bytes,
                                   metadata, result);
}

/// Captures the MetricSpentOnBankInterest constructor/destructor through the complete native pipeline.
TEST(DecompilerExamples, Example6MetricSpentOnBankInterestEndToEnd) {
    // Shared metadata bricks keep this scenario's provider declaration beside its machine bytes and output contract.

    // These bytes reproduce the complete contiguous Example 6 listing.
    const std::vector<std::uint8_t> function_bytes{
        0x85, 0xc9,                                     // TEST param_1, param_1.
        0x0f, 0x88, 0xc2, 0x00, 0x00, 0x00,             // JS LAB_140a6d1e2.
        0x48, 0x89, 0x5c, 0x24, 0x10,                   // MOV [RSP+local_res10], RBX.
        0x48, 0x89, 0x74, 0x24, 0x18,                   // MOV [RSP+local_res18], RSI.
        0x57,                                           // PUSH RDI.
        0x48, 0x81, 0xec, 0x00, 0x01, 0x00, 0x00,       // SUB RSP, 0x100.
        0x48, 0x63, 0xd9,                               // MOVSXD RBX, param_1.
        0x48, 0x8d, 0x4c, 0x24, 0x60,                   // LEA param_1, [RSP+0x60].
        0x41, 0x8a, 0xf0,                               // MOV SIL, param_3.
        0x40, 0x8a, 0xfa,                               // MOV DIL, param_2.
        0xe8, 0x17, 0xa3, 0x8b, 0x00,                   // CALL FUN_14132745c.
        0x48, 0x8d, 0x4c, 0x24, 0x78,                   // LEA param_1, [RSP+0x78].
        0xe8, 0x9d, 0x0b, 0x6f, 0xff,                   // CALL FUN_14015dcec.
        0x48, 0x8d, 0x8c, 0x24, 0xb0, 0x00, 0x00, 0x00, // LEA param_1, [RSP+0xb0].
        0xe8, 0x2c, 0x0c, 0x6f, 0xff,                   // CALL FUN_14015dd88.
        0x83, 0xa4, 0x24, 0x10, 0x01, 0x00, 0x00, 0x00, // AND [RSP+local_res8], 0.
        0xc6, 0x44, 0x24, 0x50, 0x00,                   // MOV [RSP+local_b8], 0.
        0xc6, 0x44, 0x24, 0x48, 0x00,                   // MOV [RSP+local_c0], 0.
        0x83, 0x4c, 0x24, 0x40, 0xff,                   // OR [RSP+local_c8], -1.
        0xc7, 0x44, 0x24, 0x38, 0x5b, 0x12, 0xba, 0x0b, // MOV [RSP+local_d0], 0x0bba125b.
        0x48, 0x8d, 0x05, 0x36, 0x3f, 0xe8, 0x00,       // LEA RAX, MetricSpentOnBankInterest::vftable.
        0x48, 0x8b, 0xcb,                               // MOV param_1, RBX.
        0x45, 0x33, 0xc9,                               // XOR R9D, R9D.
        0x48, 0x89, 0x44, 0x24, 0x60,                   // MOV [RSP+local_a8], RAX.
        0x48, 0x8d, 0x84, 0x24, 0x10, 0x01, 0x00, 0x00, // LEA RAX, [RSP+local_res8].
        0x44, 0x8a, 0xc6,                               // MOV param_3, SIL.
        0x48, 0x89, 0x44, 0x24, 0x30,                   // MOV [RSP+local_d8], RAX.
        0x48, 0x8d, 0x44, 0x24, 0x60,                   // LEA RAX, [RSP+local_a8].
        0x40, 0x8a, 0xd7,                               // MOV param_2, DIL.
        0x48, 0x89, 0x44, 0x24, 0x28,                   // MOV [RSP+local_e0], RAX.
        0x48, 0x89, 0x9c, 0x24, 0xe0, 0x00, 0x00, 0x00, // MOV [RSP+local_28], RBX.
        0x40, 0x88, 0xbc, 0x24, 0xf0, 0x00, 0x00, 0x00, // MOV [RSP+local_18], DIL.
        0xc6, 0x44, 0x24, 0x20, 0x00,                   // MOV [RSP+local_e8], 0.
        0xe8, 0x74, 0xf6, 0xff, 0xff,                   // CALL rage::fwEvent::~fwEvent.
        0x48, 0x8d, 0x4c, 0x24, 0x60,                   // LEA param_1, [RSP+local_a8].
        0xe8, 0xea, 0xbe, 0x8b, 0x00,                   // CALL FUN_1413290b8.
        0x4c, 0x8d, 0x9c, 0x24, 0x00, 0x01, 0x00, 0x00, // LEA R11, [RSP+0x100].
        0x49, 0x8b, 0x5b, 0x18,                         // MOV RBX, [R11+local_res10].
        0x49, 0x8b, 0x73, 0x20,                         // MOV RSI, [R11+local_res18].
        0x49, 0x8b, 0xe3,                               // MOV RSP, R11.
        0x5f,                                           // POP RDI.
        0xc3,                                           // RET.
    };

    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    constexpr std::uint64_t entry = 0x140a6d118;
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ArchitectureDescription architecture = test_architecture();
    architecture.calling_convention = "__fastcall";
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .symbol(0x140a6d118, "MetricSpentOnBankInterest::MetricSpentOnBankInterest_Constructor_or_Destructor")
            .symbol(0x14132745c, "FUN_14132745c")
            .symbol(0x14015dcec, "FUN_14015dcec")
            .symbol(0x14015dd88, "FUN_14015dd88")
            .symbol(0x140a6c838, "rage::fwEvent::~fwEvent")
            .symbol(0x1413290b8, "FUN_1413290b8")
            .type(legacy_type("void", 1, TypeKind::void_type))
            .type(legacy_type("int", 4, TypeKind::signed_integer))
            .type(legacy_type("undefined", 1, TypeKind::unsigned_integer))
            .type(legacy_type("undefined1", 1, TypeKind::unsigned_integer))
            .type(legacy_type("undefined4", 4, TypeKind::unsigned_integer))
            .type(legacy_type("undefined8", 8, TypeKind::unsigned_integer))
            .type(legacy_type("undefined4[2]", 8, TypeKind::array, "undefined4", 2))
            .type(legacy_type("undefined1[56]", 56, TypeKind::array, "undefined1", 56))
            .type(legacy_type("undefined1[48]", 48, TypeKind::array, "undefined1", 48))
            .type(legacy_type("MetricSpentOnBankInterest_vftable *[3]", 24, TypeKind::array,
                              "MetricSpentOnBankInterest_vftable *", 3))
            .type(legacy_type("MetricSpentOnBankInterest_vftable *", 8, TypeKind::pointer,
                              "MetricSpentOnBankInterest_vftable"))
            .type(legacy_type("fwEvent *", 8, TypeKind::pointer, "fwEvent"))
            .prototype(0x140a6d118, make_prototype("__fastcall", "void", std::nullopt,
                                                   {parameter("param_1", "int", storage("register", 8, 4)),
                                                    parameter("param_2", "undefined1", storage("register", 0x10, 1)),
                                                    parameter("param_3", "undefined1", storage("register", 0x80, 1))}))
            .prototype(0x14132745c, make_prototype("default", "void", std::nullopt,
                                                   {parameter("param_1", "MetricSpentOnBankInterest_vftable *",
                                                              storage("register", 8, 8))}))
            .prototype(0x14015dcec, make_prototype("default", "void", std::nullopt,
                                                   {parameter("param_1", "undefined1 *", storage("register", 8, 8))}))
            .prototype(0x14015dd88, make_prototype("default", "void", std::nullopt,
                                                   {parameter("param_1", "undefined1 *", storage("register", 8, 8))}))
            .prototype(0x140a6c838, make_prototype("default", "undefined1", std::nullopt, {}))
            .prototype(0x1413290b8, make_prototype("default", "void", std::nullopt,
                                                   {parameter("param_1", "MetricSpentOnBankInterest_vftable *",
                                                              storage("register", 8, 8))}))
            .locals(0x140a6d118,
                    {variable("local_res8", "undefined4[2]", storage("stack", 0x8, 8)),
                     variable("local_a8", "MetricSpentOnBankInterest_vftable *[3]",
                              storage("stack", static_cast<std::uint64_t>(-0xa8), 24)),
                     variable("local_90", "undefined1[56]", storage("stack", static_cast<std::uint64_t>(-0x90), 56)),
                     variable("local_58", "undefined1[48]", storage("stack", static_cast<std::uint64_t>(-0x58), 48)),
                     variable("local_res18", "undefined8", storage("stack", 0x18, 8)),
                     variable("local_res10", "undefined8", storage("stack", 0x10, 8)),
                     variable("local_8", "undefined", storage("stack", static_cast<std::uint64_t>(-0x8), 1)),
                     variable("local_18", "undefined1", storage("stack", static_cast<std::uint64_t>(-0x18), 1)),
                     variable("local_28", "undefined8", storage("stack", static_cast<std::uint64_t>(-0x28), 8)),
                     variable("local_b8", "undefined1", storage("stack", static_cast<std::uint64_t>(-0xb8), 1)),
                     variable("local_c0", "undefined1", storage("stack", static_cast<std::uint64_t>(-0xc0), 1)),
                     variable("local_c8", "undefined4", storage("stack", static_cast<std::uint64_t>(-0xc8), 4)),
                     variable("local_d0", "undefined4", storage("stack", static_cast<std::uint64_t>(-0xd0), 4)),
                     variable("local_d8", "undefined8", storage("stack", static_cast<std::uint64_t>(-0xd8), 8)),
                     variable("local_e0", "undefined8", storage("stack", static_cast<std::uint64_t>(-0xe0), 8)),
                     variable("local_e8", "undefined1", storage("stack", static_cast<std::uint64_t>(-0xe8), 1))})
            .build();
    install_metadata(providers, metadata);
    try {
        Decompiler decompiler(std::move(architecture), std::move(providers));
        const DecompilationResult result = decompiler.decompile(FunctionDescription{
            "MetricSpentOnBankInterest_Constructor_or_Destructor", entry, entry + function_bytes.size(), true});

        report::verify_function_report(
            "Example6MetricSpentOnBankInterestEndToEnd",
            "Example 6: the MetricSpentOnBankInterest constructor/destructor path. The report "
            "also records the current stack-variable typing, which remains less complete than "
            "the original TEST/dec_code_examples/6.md fixture.",
            "addrsize=2, opsize=1, rexprefix=0, longMode=1", entry, function_bytes, metadata, result);

    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
}

/// Runs the Visual Studio malloc implementation through the native decompiler pipeline.
TEST(DecompilerExamples, Example7MallocEndToEnd) {
    // Shared metadata bricks keep this scenario's provider declaration beside its machine bytes.

    // These bytes reproduce the address-ordered Example 7 listing. The LAB_14170f57c
    // block is placed before the common epilogue because its branch target precedes
    // LAB_14170f58e in the original address space.
    const std::vector<std::uint8_t> function_bytes{
        0x48, 0x89, 0x5c, 0x24, 0x08,             // MOV [RSP+local_res8], RBX.
        0x48, 0x89, 0x74, 0x24, 0x10,             // MOV [RSP+local_res10], RSI.
        0x57,                                     // PUSH RDI.
        0x48, 0x83, 0xec, 0x20,                   // SUB RSP, 0x20.
        0x48, 0x8b, 0xd9,                         // MOV RBX, _Size.
        0x48, 0x83, 0xf9, 0xe0,                   // CMP _Size, -0x20.
        0x77, 0x7c,                               // JA LAB_14170f57c.
        0xbf, 0x01, 0x00, 0x00, 0x00,             // MOV EDI, 0x1.
        0x48, 0x85, 0xc9,                         // TEST _Size, _Size.
        0x48, 0x0f, 0x45, 0xf9,                   // CMOVNZ RDI, _Size.
        0x48, 0x8b, 0x0d, 0xf5, 0x93, 0x5d, 0x01, // MOV _Size, [DAT_142ce8908].
        0x48, 0x85, 0xc9,                         // TEST _Size, _Size.
        0x75, 0x20,                               // JNZ LAB_14170f538.
        0xe8, 0xe3, 0x54, 0x00, 0x00,             // CALL _FF_MSGBANNER.
        0xb9, 0x1e, 0x00, 0x00, 0x00,             // MOV ECX, 0x1e.
        0xe8, 0x4d, 0x55, 0x00, 0x00,             // CALL FUN_141714a74.
        0xb9, 0xff, 0x00, 0x00, 0x00,             // MOV ECX, 0xff.
        0xe8, 0xb3, 0x1d, 0x00, 0x00,             // CALL __crtExitProcess.
        0x48, 0x8b, 0x0d, 0xd0, 0x93, 0x5d, 0x01, // MOV _Size, [DAT_142ce8908].
        0x4c, 0x8b, 0xc7,                         // MOV R8, RDI.
        0x33, 0xd2,                               // XOR EDX, EDX.
        0xff, 0x15, 0xe5, 0x6d, 0x07, 0x00,       // CALL [KERNEL32.DLL::HeapAlloc].
        0x48, 0x8b, 0xf0,                         // MOV RSI, RAX.
        0x48, 0x85, 0xc0,                         // TEST RAX, RAX.
        0x75, 0x2c,                               // JNZ LAB_14170f577.
        0x39, 0x05, 0xef, 0x9e, 0x5d, 0x01,       // CMP [DAT_142ce9440], EAX.
        0x74, 0x0e,                               // JZ LAB_14170f561.
        0x48, 0x8b, 0xcb,                         // MOV _Size, RBX.
        0xe8, 0xa5, 0xf5, 0x00, 0x00,             // CALL _callnewh.
        0x85, 0xc0,                               // TEST EAX, EAX.
        0x74, 0x0d,                               // JZ LAB_14170f56c.
        0xeb, 0xab,                               // JMP LAB_14170f50c.
        0xe8, 0x9e, 0x1a, 0x00, 0x00,             // CALL __doserrno.
        0xc7, 0x00, 0x0c, 0x00, 0x00, 0x00,       // MOV [RAX], 0xc.
        0xe8, 0x93, 0x1a, 0x00, 0x00,             // CALL __doserrno.
        0xc7, 0x00, 0x0c, 0x00, 0x00, 0x00,       // MOV [RAX], 0xc.
        0x48, 0x8b, 0xc6,                         // MOV RAX, RSI.
        0xeb, 0x12,                               // JMP LAB_14170f58e.
        0xe8, 0x7f, 0xf5, 0x00, 0x00,             // CALL _callnewh.
        0xe8, 0x7e, 0x1a, 0x00, 0x00,             // CALL __doserrno.
        0xc7, 0x00, 0x0c, 0x00, 0x00, 0x00,       // MOV [RAX], 0xc.
        0x33, 0xc0,                               // XOR EAX, EAX.
        0x48, 0x8b, 0x5c, 0x24, 0x30,             // MOV RBX, [RSP+local_res8].
        0x48, 0x8b, 0x74, 0x24, 0x38,             // MOV RSI, [RSP+local_res10].
        0x48, 0x83, 0xc4, 0x20,                   // ADD RSP, 0x20.
        0x5f,                                     // POP RDI.
        0xc3,                                     // RET.
    };

    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    constexpr std::uint64_t entry = 0x14170f4e8;
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ArchitectureDescription architecture = test_architecture();
    architecture.calling_convention = "__cdecl";
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .symbol(0x14170f4e8, "malloc")
            .symbol(0x141714a00, "_FF_MSGBANNER")
            .symbol(0x141714a74, "FUN_141714a74")
            .symbol(0x1417112e4, "__crtExitProcess")
            .symbol(0x14171eb00, "_callnewh")
            .symbol(0x141711004, "__doserrno")
            .type(legacy_type("void", 1, TypeKind::void_type))
            .type(legacy_type("int", 4, TypeKind::signed_integer))
            .type(legacy_type("size_t", 8, TypeKind::unsigned_integer))
            .type(legacy_type("SIZE_T", 8, TypeKind::unsigned_integer))
            .type(legacy_type("ulong", 8, TypeKind::unsigned_integer))
            .type(legacy_type("ulong *", 8, TypeKind::pointer, "ulong"))
            .type(legacy_type("void *", 8, TypeKind::pointer, "void"))
            .type(legacy_type("LPVOID", 8, TypeKind::pointer, "void"))
            .type(legacy_type("HANDLE", 8, TypeKind::pointer, "void"))
            .prototype(0x14170f4e8, make_prototype("__cdecl", "void *", storage("register", 0, 8),
                                                   {parameter("_Size", "size_t", storage("register", 8, 8))}))
            .prototype(0x141714a00, make_prototype("default", "void", std::nullopt, {}))
            .prototype(0x141714a74, make_prototype("default", "void", std::nullopt,
                                                   {parameter("param_1", "int", storage("register", 8, 4))}))
            .prototype(0x1417112e4, make_prototype("default", "void", std::nullopt,
                                                   {parameter("param_1", "int", storage("register", 8, 4))}))
            .prototype(0x14171eb00, make_prototype("default", "int", storage("register", 0, 4),
                                                   {parameter("_Size", "size_t", storage("register", 8, 8))}))
            .prototype(0x141711004, make_prototype("default", "ulong *", storage("register", 0, 8), {}))
            .locals(0x14170f4e8, {variable("local_res8", "undefined8", storage("stack", 0x8, 8)),
                                  variable("local_res10", "undefined8", storage("stack", 0x10, 8))})
            .build();
    install_metadata(providers, metadata);
    try {
        Decompiler decompiler(std::move(architecture), std::move(providers));
        const DecompilationResult result =
            decompiler.decompile(FunctionDescription{"malloc", entry, entry + function_bytes.size(), true});

        report::verify_function_report(
            "Example7MallocEndToEnd",
            "Example 7: the complete Visual Studio malloc function. The current native model "
            "represents HeapAlloc as an indirect call and recovers an int8 result rather than "
            "the LPVOID shown in TEST/dec_code_examples/7.md.",
            "addrsize=2, opsize=1, rexprefix=0, longMode=1", entry, function_bytes, metadata, result);
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
}

/// Runs the SIMD floating-point rounding helper through the native decompiler pipeline.
TEST(DecompilerExamples, Example8FloatingPointRoundEndToEnd) {
    // Shared metadata bricks keep this scenario's provider declaration beside its machine bytes.

    // These bytes reproduce the complete Example 8 SIMD instruction listing.
    const std::vector<std::uint8_t> function_bytes{
        0x48, 0x8b, 0x41, 0x10,                         // MOV RAX, [RCX+0x10].
        0x4c, 0x8b, 0xc1,                               // MOV R8, RCX.
        0xf3, 0x0f, 0x10, 0x08,                         // MOVSS XMM1, [RAX].
        0xf3, 0x0f, 0x58, 0x0d, 0x41, 0xc8, 0x33, 0x00, // ADDSS XMM1, [DAT_14183d5dc].
        0xf3, 0x0f, 0x2c, 0xd1,                         // CVTTSS2SI EDX, XMM1.
        0x81, 0xfa, 0x00, 0x00, 0x00, 0x80,             // CMP EDX, 0x80000000.
        0x74, 0x1e,                                     // JZ LAB_141500dc5.
        0x66, 0x0f, 0x6e, 0xc2,                         // MOVD XMM0, EDX.
        0x0f, 0x5b, 0xc0,                               // CVTDQ2PS XMM0, XMM0.
        0x0f, 0x2e, 0xc1,                               // UCOMISS XMM0, XMM1.
        0x74, 0x12,                                     // JZ LAB_141500dc5.
        0x0f, 0x14, 0xc9,                               // UNPCKLPS XMM1, XMM1.
        0x0f, 0x50, 0xc1,                               // MOVMSKPS EAX, XMM1.
        0x83, 0xe0, 0x01,                               // AND EAX, 0x1.
        0x2b, 0xd0,                                     // SUB EDX, EAX.
        0x66, 0x0f, 0x6e, 0xca,                         // MOVD XMM1, EDX.
        0x0f, 0x5b, 0xc9,                               // CVTDQ2PS XMM1, XMM1.
        0x49, 0x8b, 0x00,                               // MOV RAX, [R8].
        0xf3, 0x0f, 0x2c, 0xc9,                         // CVTTSS2SI ECX, XMM1.
        0x89, 0x08,                                     // MOV [RAX], ECX.
        0xc3,                                           // RET.
    };

    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    constexpr std::uint64_t entry = 0x141500d88;
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ArchitectureDescription architecture = test_architecture();
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    const ProviderContext metadata = MetadataBuilder{}.symbol(0x141500d88, "UndefinedFunction_141500d88").build();
    install_metadata(providers, metadata);
    try {
        Decompiler decompiler(std::move(architecture), std::move(providers));
        const DecompilationResult result = decompiler.decompile(
            FunctionDescription{"UndefinedFunction_141500d88", entry, entry + function_bytes.size(), true});

        report::verify_function_report("Example8FloatingPointRoundEndToEnd",
                                       "Example 8: the floating-point rounding helper and global constant access.",
                                       "addrsize=2, opsize=1, rexprefix=0, longMode=1", entry, function_bytes, metadata,
                                       result);
        // MOVMSKPS is exposed by the minimal architecture as an unknown
        // user-op, so the safe fallback name userop_162 is retained here.
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
}

/// Runs the TLS-backed event context update through the native decompiler pipeline.
TEST(DecompilerExamples, Example9TlsContextUpdateEndToEnd) {
    // Shared metadata bricks keep this scenario's provider declaration beside its machine bytes.

    // These bytes reproduce the complete Example 9 TLS instruction listing.
    const std::vector<std::uint8_t> function_bytes{
        0x48, 0x8b, 0x51, 0x10,                               // MOV RDX, [RCX+0x10].
        0x65, 0x48, 0x8b, 0x0c, 0x25, 0x58, 0x00, 0x00, 0x00, // MOV RCX, GS:[0x58].
        0x8b, 0x05, 0x29, 0x73, 0x7e, 0x01,                   // MOV EAX, [_tls_index].
        0x48, 0x8b, 0x04, 0xc1,                               // MOV RAX, [RCX+RAX*8].
        0x41, 0xb8, 0x30, 0x08, 0x00, 0x00,                   // MOV R8D, 0x830.
        0x4a, 0x8b, 0x0c, 0x00,                               // MOV RCX, [RAX+R8].
        0x8b, 0x02,                                           // MOV EAX, [RDX].
        0x89, 0x41, 0x68,                                     // MOV [RCX+0x68], EAX.
        0xc3,                                                 // RET.
    };

    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    constexpr std::uint64_t entry = 0x141500e30;
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ArchitectureDescription architecture = test_architecture();
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .symbol(0x141500e30, "UndefinedFunction_141500e30")
            .type(legacy_type("longlong", 8, TypeKind::signed_integer))
            .prototype(0x141500e30, make_prototype("default", "void", std::nullopt,
                                                   {parameter("param_1", "longlong", storage("register", 8, 8))}))
            .build();
    install_metadata(providers, metadata);
    try {
        Decompiler decompiler(std::move(architecture), std::move(providers));
        const DecompilationResult result = decompiler.decompile(
            FunctionDescription{"UndefinedFunction_141500e30", entry, entry + function_bytes.size(), true});

        report::verify_function_report(
            "Example9TlsContextUpdateEndToEnd", "Example 9: the complete TLS-backed event context update helper.",
            "addrsize=2, opsize=1, rexprefix=0, longMode=1", entry, function_bytes, metadata, result);
        // Without GS/TLS or global-data metadata, memory references use generated
        // DAT_ labels rather than typed address-space fallback names.
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
}

/// Runs the global table-entry initialization loop through the native decompiler pipeline.
TEST(DecompilerExamples, Example10GlobalTableInitializationEndToEnd) {
    // Shared metadata bricks keep this scenario's provider declaration beside its machine bytes.

    // These bytes reproduce the complete Example 10 table initialization listing.
    const std::vector<std::uint8_t> function_bytes{
        0x85, 0xc9,                                     // TEST ECX, ECX.
        0x0f, 0x84, 0x8b, 0x00, 0x00, 0x00,             // JZ LAB_141500c43.
        0x48, 0x89, 0x5c, 0x24, 0x08,                   // MOV [RSP+local_res8], RBX.
        0x48, 0x89, 0x6c, 0x24, 0x10,                   // MOV [RSP+local_res10], RBP.
        0x48, 0x89, 0x74, 0x24, 0x18,                   // MOV [RSP+local_res18], RSI.
        0x57,                                           // PUSH RDI.
        0x41, 0x56,                                     // PUSH R14.
        0x41, 0x57,                                     // PUSH R15.
        0x48, 0x83, 0xec, 0x20,                         // SUB RSP, 0x20.
        0x48, 0x63, 0xea,                               // MOVSXD RBP, EDX.
        0x8b, 0xf1,                                     // MOV ESI, ECX.
        0x41, 0xbf, 0x01, 0x00, 0x00, 0x00,             // MOV R15D, 0x1.
        0x4c, 0x8b, 0xf5,                               // MOV R14, RBP.
        0x44, 0x0f, 0xb7, 0x05, 0x72, 0xb6, 0x6e, 0x01, // MOVZX R8D, [DAT_142bec258].
        0x48, 0x8b, 0x1d, 0x63, 0xb6, 0x6e, 0x01,       // MOV RBX, [DAT_142bec250].
        0x48, 0xc7, 0xc1, 0xff, 0xff, 0xff, 0xff,       // MOV RCX, -1.
        0x4b, 0x8d, 0x3c, 0x40,                         // LEA RDI, [R8+R8*2].
        0x66, 0x45, 0x03, 0xc7,                         // ADD R8W, R15W.
        0xb8, 0x08, 0x00, 0x00, 0x00,                   // MOV EAX, 0x8.
        0x66, 0x44, 0x89, 0x05, 0x4f, 0xb6, 0x6e, 0x01, // MOV [DAT_142bec258], R8W.
        0x48, 0x83, 0x24, 0xfb, 0x00,                   // AND [RBX+RDI*8], 0.
        0x89, 0x6c, 0xfb, 0x08,                         // MOV [RBX+RDI*8+8], EBP.
        0x49, 0xf7, 0xe6,                               // MUL R14.
        0x48, 0x0f, 0x40, 0xc1,                         // CMOVO RAX, RCX.
        0x48, 0x8b, 0xc8,                               // MOV RCX, RAX.
        0xe8, 0x23, 0x04, 0xb0, 0xfe,                   // CALL FUN_140001044.
        0x48, 0x89, 0x44, 0xfb, 0x10,                   // MOV [RBX+RDI*8+0x10], RAX.
        0x41, 0x2b, 0xf7,                               // SUB ESI, R15D.
        0x75, 0xb3,                                     // JNZ LAB_141500bde.
        0x48, 0x8b, 0x5c, 0x24, 0x40,                   // MOV RBX, [RSP+local_res8].
        0x48, 0x8b, 0x6c, 0x24, 0x48,                   // MOV RBP, [RSP+local_res10].
        0x48, 0x8b, 0x74, 0x24, 0x50,                   // MOV RSI, [RSP+local_res18].
        0x48, 0x83, 0xc4, 0x20,                         // ADD RSP, 0x20.
        0x41, 0x5f,                                     // POP R15.
        0x41, 0x5e,                                     // POP R14.
        0x5f,                                           // POP RDI.
        0xc3,                                           // RET.
    };

    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    constexpr std::uint64_t entry = 0x141500bb0;
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ArchitectureDescription architecture = test_architecture();
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .symbol(0x141500bb0, "FUN_141500bb0")
            .symbol(0x140001044, "FUN_140001044")
            .type(legacy_type("void", 1, TypeKind::void_type))
            .type(legacy_type("int", 4, TypeKind::signed_integer))
            .type(legacy_type("longlong", 8, TypeKind::signed_integer))
            .type(legacy_type("undefined8", 8, TypeKind::unsigned_integer))
            .type(legacy_type("ulonglong", 8, TypeKind::unsigned_integer))
            .type(legacy_type("undefined1", 1, TypeKind::unsigned_integer))
            .type(legacy_type("undefined1[16]", 16, TypeKind::array, "undefined1", 16))
            .prototype(0x141500bb0, make_prototype("default", "void", std::nullopt,
                                                   {parameter("param_1", "int", storage("register", 8, 4)),
                                                    parameter("param_2", "int", storage("register", 0x10, 4))}))
            .prototype(0x140001044, make_prototype("default", "undefined8", storage("register", 0, 8),
                                                   {parameter("param_1", "undefined8", storage("register", 8, 8))}))
            .locals(0x141500bb0, {variable("local_res8", "undefined8", storage("stack", 0x8, 8)),
                                  variable("local_res10", "undefined8", storage("stack", 0x10, 8)),
                                  variable("local_res18", "undefined8", storage("stack", 0x18, 8))})
            .build();
    install_metadata(providers, metadata);
    try {
        Decompiler decompiler(std::move(architecture), std::move(providers));
        const DecompilationResult result =
            decompiler.decompile(FunctionDescription{"FUN_141500bb0", entry, entry + function_bytes.size(), true});

        report::verify_function_report("Example10GlobalTableInitializationEndToEnd",
                                       "Example 10: the complete global table-entry initialization loop.",
                                       "addrsize=2, opsize=1, rexprefix=0, longMode=1", entry, function_bytes, metadata,
                                       result);
        // The native port preserves the loop and overflow calculation but
        // currently recovers narrower temporary integer types than 10.md.
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
}

/// Runs the first-free global-slot registration helper through the native decompiler pipeline.
TEST(DecompilerExamples, Example11GlobalSlotRegistrationEndToEnd) {
    // Shared metadata bricks keep this scenario's provider declaration beside its machine bytes.

    // These bytes reproduce the complete Example 11 global-slot registration listing.
    const std::vector<std::uint8_t> function_bytes{
        0x83, 0x79, 0x58, 0x00,                   // CMP [RCX+0x58], 0.
        0x4c, 0x8b, 0xc9,                         // MOV R9, RCX.
        0x75, 0x34,                               // JNZ LAB_141500c81.
        0x0f, 0xb7, 0x05, 0x04, 0xb6, 0x6e, 0x01, // MOVZX EAX, [DAT_142bec258].
        0x45, 0x33, 0xc0,                         // XOR R8D, R8D.
        0x33, 0xc9,                               // XOR ECX, ECX.
        0x44, 0x8b, 0xd0,                         // MOV R10D, EAX.
        0x85, 0xc0,                               // TEST EAX, EAX.
        0x7e, 0x21,                               // JLE LAB_141500c81.
        0x48, 0x8b, 0x05, 0xe9, 0xb5, 0x6e, 0x01, // MOV RAX, [DAT_142bec250].
        0x48, 0x83, 0x38, 0x00,                   // CMP [RAX], 0.
        0x75, 0x05,                               // JNZ LAB_141500c72.
        0x39, 0x50, 0x08,                         // CMP [RAX+8], EDX.
        0x74, 0x12,                               // JZ LAB_141500c84.
        0x48, 0xff, 0xc1,                         // INC RCX.
        0x41, 0xff, 0xc0,                         // INC R8D.
        0x48, 0x83, 0xc0, 0x18,                   // ADD RAX, 0x18.
        0x49, 0x3b, 0xca,                         // CMP RCX, R10.
        0x7c, 0xe6,                               // JL LAB_141500c67.
        0x32, 0xc0,                               // XOR AL, AL.
        0xc3,                                     // RET.
        0x41, 0x89, 0x51, 0x58,                   // MOV [R9+0x58], EDX.
        0x48, 0x8b, 0x0d, 0xc1, 0xb5, 0x6e, 0x01, // MOV RCX, [DAT_142bec250].
        0x4f, 0x8d, 0x04, 0x40,                   // LEA R8, [R8+R8*2].
        0x4a, 0x8b, 0x54, 0xc1, 0x10,             // MOV RDX, [RCX+R8*8+0x10].
        0xb0, 0x01,                               // MOV AL, 0x1.
        0x49, 0x89, 0x91, 0xb0, 0x00, 0x00, 0x00, // MOV [R9+0xb0], RDX.
        0x48, 0x8b, 0x0d, 0xa8, 0xb5, 0x6e, 0x01, // MOV RCX, [DAT_142bec250].
        0x4e, 0x89, 0x0c, 0xc1,                   // MOV [RCX+R8*8], R9.
        0xc3,                                     // RET.
    };

    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16, 0x90); // Sleigh read-ahead padding.
    constexpr std::uint64_t entry = 0x141500c44;
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ArchitectureDescription architecture = test_architecture();
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata =
        MetadataBuilder{}
            .symbol(0x141500c44, "FUN_141500c44")
            .type(legacy_type("void", 1, TypeKind::void_type))
            .type(legacy_type("int", 4, TypeKind::signed_integer))
            .type(legacy_type("uint", 4, TypeKind::unsigned_integer))
            .type(legacy_type("longlong", 8, TypeKind::signed_integer))
            .type(legacy_type("ulonglong", 8, TypeKind::unsigned_integer))
            .prototype(0x141500c44, make_prototype("default", "ulonglong", storage("register", 0, 8),
                                                   {parameter("param_1", "longlong", storage("register", 8, 8)),
                                                    parameter("param_2", "int", storage("register", 0x10, 4))}))
            .build();
    install_metadata(providers, metadata);
    try {
        Decompiler decompiler(std::move(architecture), std::move(providers));
        const DecompilationResult result =
            decompiler.decompile(FunctionDescription{"FUN_141500c44", entry, entry + function_bytes.size(), true});

        report::verify_function_report(
            "Example11GlobalSlotRegistrationEndToEnd", "Example 11: the global slot-search and registration helper.",
            "addrsize=2, opsize=1, rexprefix=0, longMode=1", entry, function_bytes, metadata, result);
        // The slot-search control flow matches 11.md; DAT_ globals and narrowed
        // temporaries reflect the current port metadata.
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
    } catch (const std::exception& error) {
        FAIL() << error.what();
    }
}

/// Verifies that the production p-code provider consumes bytes through ReCode's
/// compiled Sleigh runtime rather than a decoder embedded in this module.
TEST(SleighProvider, DecodesX86BytesIntoProviderPcode) {
    // This is the x86-64 instruction `sub rsp, 0x40` used by the runtime's
    // own instruction-family tests. The REX.W prefix selects 64-bit operands;
    // opcode 83 selects an immediate sign-extended arithmetic operation;
    // ModR/M EC selects RSP as both the destination and source; and 40 is the
    // stack-frame decrement. No read-ahead padding is mapped: the frontend
    // must retry a shorter mapped window instead of requiring 16 bytes.
    const std::vector<std::uint8_t> instruction_bytes{
        0x48, // REX.W: use 64-bit register arithmetic.
        0x83, // Group-1 arithmetic with an 8-bit immediate.
        0xec, // SUB the immediate from RSP.
        0x40, // Allocate 0x40 bytes of stack space.
    };
    auto memory = std::make_shared<SparseMemory>(0x100, instruction_bytes);
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});

    const auto decoded = provider.decode(0x100);

    if (!decoded) {
        FAIL() << decoded.error().message;
    }
    EXPECT_EQ(decoded->length, 4U);
    ASSERT_FALSE(decoded->pcode.empty());
    for (const PcodeOperation& operation : decoded->pcode) {
        EXPECT_FALSE(operation.inputs.empty());
        EXPECT_NE(std::to_underlying(operation.opcode), 0U);
    }
}

/// Verifies that pugixml-backed parsing preserves the native DOM shape,
/// decoded attribute/content values, storage ownership, and tag registration.
TEST(DecompilerXml, PreservesDomAndStorageContract) {
    std::istringstream stream("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                              "<root attr=\"a&amp;b\"><child count=\"0x2\">left &lt; right</child>"
                              "<![CDATA[raw &lt;]]><!-- ignored --></root>");
    ghidra::DocumentStorage storage;

    ghidra::Document* document = nullptr;
    ASSERT_NO_THROW(document = storage.parseDocument(stream));
    ASSERT_NE(document, nullptr);

    ghidra::Element* root = document->getRoot();
    ASSERT_NE(root, nullptr);
    EXPECT_EQ(root->getName(), "root");
    EXPECT_EQ(root->getAttributeValue("attr"), "a&b");
    ASSERT_EQ(root->getChildren().size(), 1U);
    EXPECT_EQ(root->getContent(), "raw &lt;");

    const ghidra::Element* child = root->getChildren().front();
    ASSERT_NE(child, nullptr);
    EXPECT_EQ(child->getParent(), root);
    EXPECT_EQ(child->getAttributeValue("count"), "0x2");
    EXPECT_EQ(child->getContent(), "left < right");

    storage.registerTag(child);
    EXPECT_EQ(storage.getTag("child"), child);
    EXPECT_EQ(storage.getTag("missing"), nullptr);
    EXPECT_THROW(root->getAttributeValue("missing"), ghidra::DecoderError);
}

/// Verifies that stream output keeps the native five-character XML escaping
/// contract used by the decompiler's XML encoder.
TEST(DecompilerXml, EscapesXmlSpecialCharacters) {
    std::ostringstream output;
    ghidra::xml_escape(output, "<&>\"'");
    EXPECT_EQ(output.str(), "&lt;&amp;&gt;&quot;&apos;");
}

/// Verifies that malformed XML and unsupported DTD input are rejected with
/// useful DecoderError diagnostics instead of returning partial DOM objects.
TEST(DecompilerXml, RejectsMalformedAndDtdDocuments) {
    std::istringstream malformed("<root>");
    try {
        const std::unique_ptr<ghidra::Document> document(ghidra::xml_tree(malformed));
        FAIL() << "Malformed XML unexpectedly produced a document";
    } catch (const ghidra::DecoderError& error) {
        EXPECT_FALSE(error.explain.empty());
    }

    std::istringstream dtd("<!DOCTYPE root><root/>");
    try {
        const std::unique_ptr<ghidra::Document> document(ghidra::xml_tree(dtd));
        FAIL() << "DTD input unexpectedly produced a document";
    } catch (const ghidra::DecoderError& error) {
        EXPECT_EQ(error.explain, "DTD's not supported");
    }

    std::istringstream incomplete_dtd("<!DOCTYPE");
    try {
        const std::unique_ptr<ghidra::Document> document(ghidra::xml_tree(incomplete_dtd));
        FAIL() << "Incomplete DTD unexpectedly produced a document";
    } catch (const ghidra::DecoderError& error) {
        EXPECT_EQ(error.explain, "DTD's not supported");
    }
}

/// Verifies that the compatibility parser preserves CRLF and tab bytes in
/// both character data and attributes instead of applying XML normalization.
TEST(DecompilerXml, PreservesCrlfAndAttributeWhitespace) {
    std::istringstream stream("<root attr=\"first\r\n\t second\">left\r\n\t right</root>");
    const std::unique_ptr<ghidra::Document> document(ghidra::xml_tree(stream));
    ASSERT_NE(document, nullptr);
    const ghidra::Element* root = document->getRoot();
    ASSERT_NE(root, nullptr);
    EXPECT_EQ(root->getAttributeValue("attr"), "first\r\n\t second");
    EXPECT_EQ(root->getContent(), "left\r\n\t right");
}

/// Verifies the five predefined entities and the original one-byte numeric
/// reference result rather than pugixml's UTF-8 code-point result.
TEST(DecompilerXml, PreservesLegacyEntityConversions) {
    std::istringstream stream(
        "<root attr=\"&lt;&amp;&gt;&quot;&apos;&#x41;&#169;\">&lt;&amp;&gt;&quot;&apos;&#x41;&#169;</root>");
    const std::unique_ptr<ghidra::Document> document(ghidra::xml_tree(stream));
    ASSERT_NE(document, nullptr);
    const ghidra::Element* root = document->getRoot();
    ASSERT_NE(root, nullptr);

    std::string expected("<&>\"'A");
    expected.push_back(static_cast<char>(0xa9));
    EXPECT_EQ(root->getAttributeValue("attr"), expected);
    EXPECT_EQ(root->getContent(), expected);
}

/// Verifies that processing instructions fail with the exact diagnostic used
/// by the original generated parser rather than being silently discarded.
TEST(DecompilerXml, RejectsProcessingInstructions) {
    std::istringstream stream("<root><?instruction data?></root>");
    try {
        const std::unique_ptr<ghidra::Document> document(ghidra::xml_tree(stream));
        FAIL() << "Processing instruction unexpectedly produced a document";
    } catch (const ghidra::DecoderError& error) {
        EXPECT_EQ(error.explain, "Processing instructions are not supported");
    }
}

/// Verifies source-level entity boundaries and that failed parsing does not
/// emit an end-document callback after reporting an error.
TEST(DecompilerXml, PreservesContentHandlerEvents) {
    XmlEventRecorder valid;
    std::istringstream valid_stream("<?xml version=\"1.0\" encoding=\"UTF-8\"?><root>a&amp;b&#x41;</root>");
    EXPECT_EQ(ghidra::xml_parse(valid_stream, &valid), 0);
    EXPECT_EQ(valid.start_documents, 1);
    EXPECT_EQ(valid.end_documents, 1);
    ASSERT_EQ(valid.start_elements, std::vector<std::string>{"root"});
    ASSERT_EQ(valid.end_elements, std::vector<std::string>{"root"});
    EXPECT_EQ(valid.version, "1.0");
    EXPECT_EQ(valid.encoding, "UTF-8");
    EXPECT_EQ(valid.character_chunks, (std::vector<std::string>{"a", "&", "b", "A"}));

    XmlEventRecorder malformed;
    std::istringstream malformed_stream("<root>");
    EXPECT_NE(ghidra::xml_parse(malformed_stream, &malformed), 0);
    EXPECT_EQ(malformed.start_documents, 1);
    EXPECT_EQ(malformed.end_documents, 0);
    EXPECT_FALSE(malformed.error.empty());
}

/// Verifies that a practical nesting depth survives pugixml parsing and the
/// recursive DOM replay without truncating the original hierarchy.
TEST(DecompilerXml, PreservesDeepNesting) {
    constexpr int depth = 256;
    std::string source;
    for (int index = 0; index < depth; ++index)
        source += "<node>";
    source += "payload";
    for (int index = 0; index < depth; ++index)
        source += "</node>";

    std::istringstream stream(source);
    const std::unique_ptr<ghidra::Document> document(ghidra::xml_tree(stream));
    ASSERT_NE(document, nullptr);
    const ghidra::Element* current = document->getRoot();
    for (int index = 1; index < depth; ++index) {
        ASSERT_EQ(current->getName(), "node");
        ASSERT_EQ(current->getChildren().size(), 1U);
        current = current->getChildren().front();
    }
    ASSERT_EQ(current->getName(), "node");
    EXPECT_EQ(current->getContent(), "payload");
}

} // namespace recode::decompiler::tests
