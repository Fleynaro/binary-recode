// Module purpose: This module verifies provider-boundary and end-to-end decompiler behavior, including direct
// hand-authored Low P-Code that reaches native analysis without invoking Sleigh.
module;

#include <gtest/gtest.h>

export module decompiler_integration_tests;

import decompiler;
import decompiler.report.generator;
import recode.decompiler;
import recode.observability.telemetry;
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
namespace telemetry = recode::observability::telemetry;
namespace low_pcode = recode::core::low_pcode;
using PcodeOp = recode::core::PcodeOp;
using StorageLocation = recode::core::StorageLocation;


/// Builds a generic 64-bit provider architecture with separate code and data spaces.
/// @param big_endian Whether data loads, stores, and memory metadata use big-endian byte order.
/// @return An architecture with explicit argument, return, stack, and scratch storage for direct Low P-Code tests.
[[nodiscard]] static ArchitectureDescription advanced_low_pcode_architecture(bool big_endian = false) {
    ArchitectureDescription architecture;
    architecture.name = "generic-64-low-pcode";
    architecture.calling_convention = "generic_lowpcode_cc";
    architecture.default_calling_convention = "generic_lowpcode_cc";
    architecture.pointer_size = 8;
    architecture.code_space = "program";
    architecture.data_space = "data";
    architecture.stack_register = "SP";
    architecture.wchar_size = 4;
    architecture.spaces = {
        SpaceDescription{"program", 8, 1, big_endian, 2, 0, true},
        SpaceDescription{"data", 8, 1, big_endian, 3, 0, true},
        SpaceDescription{"registers", 8, 1, false, 4, 0, true},
    };
    architecture.registers = {
        RegisterDescription{"RRET", Storage{"registers", 0, 8}},
        RegisterDescription{"SP", Storage{"registers", 8, 8}},
        RegisterDescription{"A0", Storage{"registers", 0x10, 8}},
        RegisterDescription{"A1", Storage{"registers", 0x18, 8}},
        RegisterDescription{"A2", Storage{"registers", 0x20, 8}},
        RegisterDescription{"A3", Storage{"registers", 0x28, 8}},
        RegisterDescription{"SAVED", Storage{"registers", 0x30, 8}},
        RegisterDescription{"PTR_SAVED", Storage{"registers", 0x38, 8}},
    };
    // Named eight-byte slots expose partial-width writes without machine-specific register aliases.
    for (std::uint64_t offset = 0x40; offset < 0x240; offset += 8) {
        architecture.registers.push_back(
            RegisterDescription{"V" + std::to_string(offset), Storage{"registers", offset, 8}});
    }
    return architecture;
}

/// Holds provider-only operations and resolves symbolic branches to code-space addresses.
class AdvancedLowPcodeProgram final {
public:
    /// Starts a deterministic sequence of one-byte synthetic instruction records.
    /// @param entry Address of the first record; each added operation advances by one byte.
    /// @param code_space Name of the architecture's code address space.
    explicit AdvancedLowPcodeProgram(std::uint64_t entry, std::string code_space = "program")
        : entry_(entry), code_space_(std::move(code_space)) {}

    /// Associates a unique label with the next instruction record.
    /// @param name Block identifier referenced by a branch.
    /// @throws std::invalid_argument when the same label is declared more than once.
    void label(std::string_view name) {
        if (!labels_.emplace(std::string(name), operations_.size()).second) {
            throw std::invalid_argument("Advanced Low P-Code label was declared twice");
        }
    }

    /// Converts a previously declared label into its synthetic code-space address.
    /// @param name Label whose instruction address is needed by a test-owned read-only jump table.
    /// @return Address of the first provider record associated with `name`.
    /// @throws std::invalid_argument when the label has no instruction inside the program.
    [[nodiscard]] std::uint64_t address_for_label(std::string_view name) const {
        const auto position = labels_.find(name);
        // An indirect table must never encode a dangling or end-exclusive block address.
        if (position == labels_.end() || position->second >= operations_.size()) {
            throw std::invalid_argument("Advanced Low P-Code label has no instruction address");
        }
        return entry_ + position->second;
    }

    /// Adds one p-code operation as one provider record.
    /// @param operation Canonical operation supplied directly to the native decompiler.
    /// @param assembly Optional readable scenario description stored with the input.
    /// @throws std::overflow_error if its synthetic source address would wrap.
    void add(PcodeOp operation, std::string assembly = {}) {
        // Every record gets a unique byte address so native branch targets can be resolved without a decoder.
        if (entry_ > std::numeric_limits<std::uint64_t>::max() - operations_.size()) {
            throw std::overflow_error("Advanced Low P-Code instruction address would overflow");
        }
        const std::uint64_t address = entry_ + operations_.size();
        if (assembly.empty()) {
            assembly = std::string(pcode_opcode_name(operation.opcode));
        }
        operations_.emplace_back(
            Instruction{address, 1, "LOW_PCODE", std::move(assembly), {std::move(operation)}});
    }

    /// Adds an unconditional transfer that is resolved when finish is called.
    /// @param target Destination label.
    /// @throws std::invalid_argument from finish if the target label is absent or outside the program.
    void branch(std::string_view target) {
        add_branch_fixup(low_pcode::BRANCH(low_pcode::constant(placeholder, 8)), target);
    }

    /// Adds a conditional transfer; the next provider record remains its false fallthrough.
    /// @param target Destination label selected by a nonzero condition.
    /// @param condition One-byte condition varnode.
    /// @throws std::invalid_argument from finish if the target label is absent or outside the program.
    void cbranch(std::string_view target, StorageLocation condition) {
        add_branch_fixup(low_pcode::CBRANCH(low_pcode::constant(placeholder, 8), std::move(condition)), target);
    }

    /// Reports the number of emitted provider instruction records.
    /// @return Instruction count for FunctionDescription's exclusive end address.
    [[nodiscard]] std::size_t instruction_count() const noexcept {
        return operations_.size();
    }

    /// Patches every symbolic label and returns the provider instructions.
    /// @return Ordered instructions with code-space branch targets.
    /// @throws std::invalid_argument if any branch fixup has no in-range label.
    [[nodiscard]] std::vector<Instruction> finish() const {
        std::vector<Instruction> result = operations_;
        for (const BranchFixup& fixup : fixups_) {
            const auto position = labels_.find(fixup.target);
            // Reject incomplete labels rather than silently routing a test block into another provider range.
            if (position == labels_.end() || position->second >= result.size()) {
                throw std::invalid_argument("Advanced Low P-Code branch target is missing or outside the body");
            }
            result.at(fixup.instruction).pcode.front().inputs.at(fixup.input) =
                StorageLocation{code_space_, entry_ + position->second, 8};
        }
        return result;
    }

private:
    /// Placeholder immediate that is replaced before provider construction.
    static constexpr std::uint64_t placeholder = std::numeric_limits<std::uint64_t>::max();
    /// Identifies one branch target awaiting label resolution.
    struct BranchFixup {
        /// Instruction record containing the branch.
        std::size_t instruction;
        /// Target operand index within the branch.
        std::size_t input;
        /// Name resolved against the program's label table.
        std::string target;
    };
    /// First synthetic instruction address.
    std::uint64_t entry_;
    /// Address-space name used by resolved branch operands.
    std::string code_space_;
    /// Ordered scripted instructions, one operation per record.
    std::vector<Instruction> operations_;
    /// Mapping from a block label to its instruction index.
    std::map<std::string, std::size_t, std::less<>> labels_;
    /// Unresolved branch target operands.
    std::vector<BranchFixup> fixups_;

    /// Appends a branch and remembers its placeholder input.
    /// @param operation Branch operation whose first operand is a temporary constant.
    /// @param target Block label to resolve after all instructions are known.
    void add_branch_fixup(PcodeOp operation, std::string_view target) {
        const std::size_t instruction = operations_.size();
        add(std::move(operation));
        fixups_.push_back(BranchFixup{instruction, 0, std::string(target)});
    }
};

/// Owns a native result together with providers needed for its deterministic golden report.
/// This keeps provider metadata alive while a report serializes the exact direct Low P-Code input and analysis output.
struct AdvancedLowPcodeRun {
    /// Providers that supplied Low P-Code, memory and metadata.
    ProviderContext providers;
    /// Raw, High, control-flow and C artifacts from native analysis.
    DecompilationResult result;
    /// Program entry printed into the report.
    std::uint64_t entry{};
    /// Number of one-operation input records offered to the provider.
    std::size_t input_operation_count{};
};

/// Runs a direct provider program through the generic 64-bit architecture.
/// @param entry Code-space address assigned to the program's first operation.
/// @param program Ordered test-authored Low P-Code and symbolic branch labels.
/// @param function_name Source-level function name passed to native analysis.
/// @param providers Types, prototypes, symbols, flow facts, or caller-supplied memory used by this scenario.
/// @param big_endian Selects target memory byte order for endian-specific scenarios.
/// @param volatile_ranges Default-memory ranges whose accesses retain volatile side effects.
/// @return Completed native artifacts and their provider context, or no value after reporting a provider/native error.
[[nodiscard]] static std::optional<AdvancedLowPcodeRun>
run_advanced_low_pcode(std::uint64_t entry, AdvancedLowPcodeProgram program, std::string function_name,
                       ProviderContext providers, bool big_endian = false,
                       std::vector<MemoryRangeDescription> volatile_ranges = {}) {
    std::vector<Instruction> instructions;
    try {
        instructions = program.finish();
    } catch (const std::exception& error) {
        ADD_FAILURE() << "Invalid test-owned Low P-Code program: " << error.what();
        return std::nullopt;
    }
    const std::size_t operation_count = instructions.size();
    providers.pcode = std::make_shared<ScriptedPcodeProvider>(instructions);
    if (!providers.memory) {
        providers.memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>(0x4000), std::move(volatile_ranges));
    }
    try {
        Decompiler decompiler(advanced_low_pcode_architecture(big_endian), providers);
        auto result =
            decompiler.decompile(FunctionDescription{std::move(function_name), entry, entry + operation_count});
        return AdvancedLowPcodeRun{std::move(providers), std::move(result), entry, operation_count};
    } catch (const ghidra::LowlevelError& error) {
        // Preserve the native diagnostic so a malformed test input is distinguishable from an output assertion.
        ADD_FAILURE() << "Native analysis rejected direct Low P-Code: " << error.explain;
    } catch (const std::exception& error) {
        // Include provider exceptions in the owning test rather than terminating the test executable.
        ADD_FAILURE() << "Direct Low P-Code decompilation failed: " << error.what();
    }
    return std::nullopt;
}

/// Converts a telemetry field into readable text for stable diagnostic parity assertions.
/// @param fields Captured structured fields emitted by a required log or typed span event.
/// @param key Semantic attribute name to resolve.
/// @return String value, canonical Boolean/integer text, or empty text when the field is absent.
[[nodiscard]] static std::string telemetry_field_text(const std::vector<telemetry::Field>& fields,
                                                       std::string_view key) {
    const auto found = std::ranges::find_if(fields, [key](const telemetry::Field& field) { return field.key == key; });
    if (found == fields.end())
        return {};
    return std::visit(
        [](const auto& value) {
            using Value = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<Value, std::string>)
                return value;
            else if constexpr (std::is_same_v<Value, bool>)
                return std::string{value ? "true" : "false"};
            else
                return std::to_string(value);
        },
        found->value);
}

/// Verifies that one visible warning comment has matching required WARN log and typed span evidence.
/// @param run Completed native output containing the warning comments and final reconciliation counters.
/// @param diagnostics Synchronous capture of required logs and diagnostic span events from this run.
/// @param warning_text Exact warning body emitted in the generated C comment.
/// @param diagnostic_code Stable diagnostic code attached to the warning.
/// @param function_name Bounded function identity expected on the log and event.
/// @param function_address Human-readable function entry expected on the log and event.
/// @param diagnostic_address Human-readable warning address, or the function entry when omitted.
static void expect_output_warning_parity(const AdvancedLowPcodeRun& run,
                                        const telemetry::DiagnosticCaptureScope& diagnostics,
                                        std::string_view warning_text, std::string_view diagnostic_code,
                                        std::string_view function_name, std::string_view function_address,
                                        std::string_view diagnostic_address = {}) {
    const std::string_view expected_diagnostic_address =
        diagnostic_address.empty() ? function_address : diagnostic_address;
    EXPECT_NE(run.result.c_source.find(warning_text), std::string::npos);
    EXPECT_GT(run.result.output_warning_comment_count, 0U);
    EXPECT_GT(run.result.rendered_warning_comment_count, 0U);
    EXPECT_EQ(run.result.rendered_warning_comment_count, run.result.output_warning_comment_count);
    EXPECT_EQ(run.result.warning_capture_failure_count, 0U);
    EXPECT_EQ(run.result.diagnostic_reconciliation_mismatch_count, 0U);

    const bool warning_logged = std::ranges::any_of(diagnostics.logs(), [&](const auto& log) {
        return log.component == "decompiler" && log.severity == telemetry::Severity::warning &&
               log.message == warning_text && telemetry_field_text(log.fields, "recode.diagnostic.code") == diagnostic_code &&
               telemetry_field_text(log.fields, "recode.function.name") == function_name &&
               telemetry_field_text(log.fields, "recode.function.address").find(function_address) != std::string::npos &&
               telemetry_field_text(log.fields, "recode.decompiler.address").find(expected_diagnostic_address) !=
                   std::string::npos;
    });
    EXPECT_TRUE(warning_logged);

    const bool warning_event_recorded = std::ranges::any_of(diagnostics.span_events(), [&](const auto& event) {
        return event.name == "decompiler.diagnostic" &&
               telemetry_field_text(event.fields, "recode.diagnostic.code") == diagnostic_code &&
               telemetry_field_text(event.fields, "recode.diagnostic.message") == warning_text &&
               telemetry_field_text(event.fields, "recode.function.name") == function_name &&
               telemetry_field_text(event.fields, "recode.decompiler.address").find(expected_diagnostic_address) !=
                   std::string::npos;
    });
    EXPECT_TRUE(warning_event_recorded);
}

/// Checks a representative work-shape profile without imposing timing thresholds on native analysis.
/// @param spans Completed span records captured while one function passed through native flow, structuring, and C output.
static void expect_native_stage_profile(const telemetry::SpanCaptureScope& spans) {
    const auto find_span = [&](std::string_view name) -> const telemetry::CapturedSpanRecord* {
        const auto found = std::ranges::find(spans.spans(), name, &telemetry::CapturedSpanRecord::name);
        return found == spans.spans().end() ? nullptr : &*found;
    };
    const auto find_integer_attribute = [](const telemetry::CapturedSpanRecord& span, std::string_view key)
        -> const std::int64_t* {
        const auto found = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (found == span.attributes.end())
            return nullptr;
        return std::get_if<std::int64_t>(&found->value);
    };
    const auto* raw_flow = find_span("decompiler.flow.raw_pcode");
    const auto* cfg = find_span("decompiler.flow.cfg");
    const auto* structure = find_span("decompiler.control_flow.structure");
    const auto* render = find_span("decompiler.c_render");
    ASSERT_NE(raw_flow, nullptr);
    ASSERT_NE(cfg, nullptr);
    ASSERT_NE(structure, nullptr);
    ASSERT_NE(render, nullptr);
    const auto* instruction_count = find_integer_attribute(*raw_flow, "recode.decompiler.flow.instruction_count");
    const auto* operation_count = find_integer_attribute(*raw_flow, "recode.decompiler.flow.raw_operation_count");
    const auto* block_count = find_integer_attribute(*cfg, "recode.decompiler.flow.block_count");
    const auto* edge_count = find_integer_attribute(*cfg, "recode.decompiler.flow.edge_count");
    ASSERT_NE(instruction_count, nullptr);
    ASSERT_NE(operation_count, nullptr);
    ASSERT_NE(block_count, nullptr);
    ASSERT_NE(edge_count, nullptr);
    EXPECT_GT(*instruction_count, 0);
    EXPECT_GT(*operation_count, 0);
    EXPECT_GT(*block_count, 0);
    EXPECT_GE(*edge_count, 0);
    EXPECT_GE(raw_flow->duration_ms, 0.0);
    EXPECT_GE(structure->duration_ms, 0.0);
    EXPECT_GE(render->duration_ms, 0.0);
}


/// Counts a canonical opcode in materialized provider instructions.
/// @param result Native result whose raw source operations are inspected.
/// @param opcode Operation family whose presence is part of this test's input contract.
/// @param minimum_count Smallest number of occurrences required after provider materialization.
/// @return No value; records a GoogleTest expectation when the count is too small.
static void expect_raw_opcode(const DecompilationResult& result, PcodeOpcode opcode, std::size_t minimum_count) {
    std::size_t actual_count = 0;
    for (const Instruction& instruction : result.raw_instructions) {
        actual_count += static_cast<std::size_t>(
            std::ranges::count(instruction.pcode, opcode, &PcodeOperation::opcode));
    }
    EXPECT_GE(actual_count, minimum_count) << "P-Code opcode " << pcode_opcode_name(opcode);
}

/// Checks complete artifacts, one required C contract and a complete per-case golden report.
/// @param run Native artifacts and the still-live providers used to construct the case.
/// @param report_name Stable filename stem for the complete Markdown golden.
/// @param function_name Expected source function identifier retained in generated C.
/// @param description Human-readable summary embedded in the report.
/// @param required_c C fragments that protect this scenario's key source-level structure.
/// @return No value; writes the generated report and records any artifact or contract mismatches as test failures.
static void expect_advanced_low_pcode_report(const AdvancedLowPcodeRun& run, std::string report_name,
                                             std::string function_name, std::string description,
                                             std::initializer_list<std::string_view> required_c) {
    expect_complete_analysis(run.result);
    EXPECT_LE(run.result.raw_instructions.size(), run.input_operation_count);
    expect_contains(run.result.c_source, function_name);
    for (const std::string_view token : required_c) {
        expect_contains(run.result.c_source, token);
    }
    report::verify_function_report(std::move(report_name), std::move(description),
                                   "Direct generic 64-bit P-Code provider; Sleigh was bypassed", run.entry, {},
                                   run.providers, run.result, true);
}


/// Builds scalar types shared by the advanced generic 64-bit fixtures.
/// @return A fresh set of integer, floating-point, pointer, and common composite types for one provider context.
[[nodiscard]] static std::vector<TypeDescription> advanced_common_types() {
    auto types = composite_types();
    types.push_back(integer_type("uint64_t", 8, false));
    types.push_back(integer_type("uint16_t", 2, false));
    types.push_back(integer_type("uint8_t", 1, false));
    types.push_back(integer_type("int8_t", 1, true));
    types.push_back(integer_type("int64_t", 8, true));
    types.push_back(floating_type("float64", 8));
    types.push_back(pointer_type("uint8_t *", "uint8_t"));
    types.push_back(pointer_type("uint16_t *", "uint16_t"));
    types.push_back(pointer_type("uint32_t *", "uint32"));
    types.push_back(pointer_type("uint64_t *", "uint64_t"));
    types.push_back(pointer_type("int32_t *", "int32"));
    types.push_back(pointer_type("int8_t *", "int8_t"));
    types.push_back(pointer_type("float64 *", "float64"));
    return types;
}

/// Creates generic register locations while retaining default widths when copied into fixture-local aliases.
struct AdvancedRegisterBuilder final {
    /// Builds one register-space varnode for the generic test architecture.
    /// @param offset Byte offset of the register in the architecture's register space.
    /// @param size Width in bytes; defaults to one full generic register.
    /// @return A provider storage location in the test architecture's register space.
    [[nodiscard]] StorageLocation operator()(std::uint64_t offset, std::uint32_t size = 8) const {
        return low_pcode::reg(offset, size, "registers");
    }
};

/// Creates constant locations while retaining default widths when copied into fixture-local aliases.
struct AdvancedConstantBuilder final {
    /// Builds one constant-space varnode with an optional explicit operand width.
    /// @param value Unsigned bit pattern represented by the constant offset.
    /// @param size Width in bytes; defaults to the generic pointer width.
    /// @return A constant-space storage location consumable by Low P-Code operations.
    [[nodiscard]] StorageLocation operator()(std::uint64_t value, std::uint32_t size = 8) const {
        return low_pcode::constant(value, size);
    }
};

/// Callable register builder shared by the hand-authored advanced fixtures.
static constexpr AdvancedRegisterBuilder advanced_reg{};
/// Callable immediate builder shared by the hand-authored advanced fixtures.
static constexpr AdvancedConstantBuilder advanced_const{};

/// Creates an expression temporary of a specified byte width.
/// @param offset Byte offset in the p-code unique address space.
/// @param size Temporary width in bytes.
/// @return A canonical unique-space varnode.
[[nodiscard]] static StorageLocation advanced_unique(std::uint64_t offset, std::uint32_t size) {
    return low_pcode::unique(offset, size);
}

/// Creates explicit prototype parameter storage from compact fixture rows.
/// @param rows Ordered tuples of source name, type spelling, register offset, and storage width.
/// @return Provider parameter records bound to the generic register space.
[[nodiscard]] static std::vector<PrototypeParameterDescription>
advanced_parameters(std::initializer_list<std::tuple<std::string, std::string, std::uint64_t, std::uint32_t>> rows) {
    std::vector<PrototypeParameterDescription> parameters;
    parameters.reserve(rows.size());
    for (const auto& [name, type, offset, size] : rows) {
        parameters.push_back(parameter(name, type, Storage{"registers", offset, size}));
    }
    return parameters;
}

/// Composes an entry prototype and zero or more direct-callee prototypes for one fixture.
/// @param entry Address keyed to the function being decompiled.
/// @param return_type Named return type of the entry function.
/// @param return_storage ABI location holding the entry function's scalar or pointer result.
/// @param parameters Ordered named input parameters with explicit generic-register storage.
/// @param types All types resolvable by this scenario, including any function-specific composites.
/// @param callees Address-keyed prototypes for direct calls referenced by the p-code.
/// @param symbols Named functions and data objects visible to the native emitter.
/// @param locals Explicit named local variables keyed by function address.
/// @return A populated provider context for the entry and any direct callees.
[[nodiscard]] static ProviderContext advanced_metadata(
    std::uint64_t entry, std::string return_type, Storage return_storage,
    std::vector<PrototypeParameterDescription> parameters, std::vector<TypeDescription> types,
    std::vector<std::pair<std::uint64_t, PrototypeDescription>> callees = {},
    std::vector<SymbolDescription> symbols = {},
    std::vector<std::pair<std::uint64_t, std::vector<VariableDescription>>> locals = {}) {
    std::vector<std::pair<std::uint64_t, PrototypeDescription>> prototypes;
    prototypes.emplace_back(entry, make_prototype("generic_lowpcode_cc", std::move(return_type),
                                                 std::move(return_storage), std::move(parameters)));
    prototypes.insert(prototypes.end(), std::make_move_iterator(callees.begin()),
                      std::make_move_iterator(callees.end()));
    return make_metadata(std::move(symbols), std::move(types), std::move(prototypes), std::move(locals));
}

/// Applies C++ mode only where a pointer or enum conversion requires explicit C++ syntax.
TEST(DecompilerLowPcode, EmitsNativeCastsOnlyForRequiredConversionsInCppMode) {
    constexpr std::uint64_t entry = 0x4052;
    const auto decompile = [entry](bool cpp_mode) {
        AdvancedLowPcodeProgram program{entry};
        const auto typed_pointer = advanced_unique(0x150, 8);
        const auto erased_pointer = advanced_unique(0x158, 8);
        const auto typed_value = advanced_unique(0x160, 4);
        const auto erased_value = advanced_unique(0x168, 4);
        const auto sum = advanced_unique(0x170, 4);
        program.add(low_pcode::STORE(advanced_const(0x2000, 8), advanced_reg(0x10, 8), "data"));
        program.add(low_pcode::STORE(advanced_const(0x2008, 8), advanced_reg(0x18, 8), "data"));
        program.add(low_pcode::STORE(advanced_const(0x2010, 8), advanced_reg(0x20, 8), "data"));
        program.add(low_pcode::LOAD(typed_pointer, advanced_const(0x2000, 8), "data"));
        program.add(low_pcode::LOAD(erased_pointer, advanced_const(0x2008, 8), "data"));
        program.add(low_pcode::LOAD(typed_value, typed_pointer, "data"));
        program.add(low_pcode::LOAD(erased_value, erased_pointer, "data"));
        program.add(low_pcode::INT_ADD(sum, typed_value, erased_value));
        program.add(low_pcode::COPY(advanced_reg(0, 4), sum));
        program.add(low_pcode::RETURN(advanced_const(0, 8)));

        auto types = advanced_common_types();
        types.push_back(legacy_type("void", 1, TypeKind::void_type));
        types.push_back(pointer_type("void *", "void"));
        SymbolDescription typed_symbol;
        typed_symbol.address = 0x2000;
        typed_symbol.name = "typed";
        typed_symbol.kind = SymbolKind::data;
        typed_symbol.size = 8;
        typed_symbol.type_name = "uint8_t *";
        typed_symbol.identity = 0x2000;
        SymbolDescription erased_symbol;
        erased_symbol.address = 0x2008;
        erased_symbol.name = "erased";
        erased_symbol.kind = SymbolKind::data;
        erased_symbol.size = 8;
        erased_symbol.type_name = "void *";
        erased_symbol.identity = 0x2008;
        SymbolDescription object_pointer_symbol;
        object_pointer_symbol.address = 0x2010;
        object_pointer_symbol.name = "typed_from_record";
        object_pointer_symbol.kind = SymbolKind::data;
        object_pointer_symbol.size = 8;
        object_pointer_symbol.type_name = "uint8_t *";
        object_pointer_symbol.identity = 0x2010;
        auto providers = advanced_metadata(
            entry, "uint32", Storage{"registers", 0, 4},
            advanced_parameters({{"opaque", "void *", 0x10, 8}, {"typed_source", "uint8_t *", 0x18, 8},
                                 {"record_source", "Record *", 0x20, 8}}),
            std::move(types), {},
            {std::move(typed_symbol), std::move(erased_symbol), std::move(object_pointer_symbol)});
        if (cpp_mode)
            providers.analysis_options.cpp_features_enabled = true;
        return run_advanced_low_pcode(entry, std::move(program), "void_pointer_assignment", std::move(providers));
    };

    const auto c_output = decompile(false);
    ASSERT_TRUE(c_output.has_value());
    EXPECT_NE(c_output->result.c_source.find("typed = opaque;"), std::string::npos) << c_output->result.c_source;
    EXPECT_NE(c_output->result.c_source.find("erased = typed_source;"), std::string::npos) << c_output->result.c_source;
    EXPECT_NE(c_output->result.c_source.find("typed_from_record = (uint8_t *)record_source;"), std::string::npos)
        << c_output->result.c_source;
    EXPECT_EQ(c_output->result.c_source.find("static_cast<"), std::string::npos) << c_output->result.c_source;

    const auto cpp_output = decompile(true);
    ASSERT_TRUE(cpp_output.has_value());
    const auto cast_offset = cpp_output->result.c_source.find("typed = static_cast<");
    ASSERT_NE(cast_offset, std::string::npos) << cpp_output->result.c_source;
    const auto cast_end = cpp_output->result.c_source.find(">(opaque);", cast_offset);
    ASSERT_NE(cast_end, std::string::npos) << cpp_output->result.c_source;
    EXPECT_NE(cpp_output->result.c_source.find("erased = typed_source;"), std::string::npos)
        << cpp_output->result.c_source;
    EXPECT_NE(cpp_output->result.c_source.find("typed_from_record = (uint8_t *)record_source;"),
              std::string::npos)
        << cpp_output->result.c_source;
    EXPECT_EQ(cpp_output->result.c_source.find("typed_from_record = static_cast<"), std::string::npos)
        << cpp_output->result.c_source;
}

/// Resolves an address constant to a named data symbol even when the function only returns the pointer value.
TEST(DecompilerLowPcode, NamesDataSymbolUsedOnlyAsAddressConstant) {
    constexpr std::uint64_t entry = 0x40a2;
    constexpr std::uint64_t vtable_address = 0x2200;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::COPY(advanced_reg(0, 8), advanced_const(vtable_address, 8)));
    program.add(low_pcode::RETURN(advanced_const(0, 8)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    SymbolDescription vtable;
    vtable.address = vtable_address;
    vtable.name = "__7Ped_engine_6B";
    vtable.kind = SymbolKind::data;
    vtable.size = 8;
    vtable.type_name = "void *";
    vtable.identity = vtable_address;
    vtable.referenced_data_target = true;
    auto providers = advanced_metadata(entry, "void *", Storage{"registers", 0, 8}, {}, std::move(types), {},
                                       {std::move(vtable)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "return_named_vtable_address",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("__7Ped_engine_6B"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("0x2200"), std::string::npos) << run->result.c_source;
}

/// Keeps a selected string following a vtable literal when the imported array extent includes that string's bytes.
TEST(DecompilerLowPcode, KeepsStringAfterBoundedFunctionPointerArray) {
    constexpr std::uint64_t entry = 0x40a3;
    constexpr std::uint64_t callee_entry = 0x40c3;
    constexpr std::uint64_t vtable_address = 0x2200;
    constexpr std::uint64_t string_address = vtable_address + 16U;
    constexpr std::string_view literal = "bad exception";

    AdvancedLowPcodeProgram program{entry};
    const auto string_value = advanced_unique(0x184, 8U);
    program.add(low_pcode::COPY(string_value, advanced_const(string_address, 8U)));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", callee_entry, 8U}, string_value}));
    program.add(low_pcode::COPY(advanced_reg(0U, 8U), advanced_const(vtable_address, 8U)));
    program.add(low_pcode::RETURN(advanced_reg(0U, 8U)));

    TypeDescription vtable_slot;
    vtable_slot.name = "ExceptionVftableSlot";
    vtable_slot.size = 1U;
    vtable_slot.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription slot_signature;
    slot_signature.return_type = "void";
    slot_signature.calling_convention = "generic_lowpcode_cc";
    vtable_slot.function_signature = std::move(slot_signature);

    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1U, TypeKind::void_type));
    types.push_back(std::move(vtable_slot));
    types.push_back(pointer_type("ExceptionVftableSlot *", "ExceptionVftableSlot"));
    types.push_back(array_type("ExceptionVftableArray", "ExceptionVftableSlot *", 3U, 8U));
    types.push_back(legacy_type("TerminatedCString", 0U, TypeKind::unknown));

    const auto sink = make_prototype(
        "generic_lowpcode_cc", "void", std::nullopt,
        advanced_parameters({{"text", "int8_t *", 0x10U, 8U}}));
    SymbolDescription vtable;
    vtable.address = vtable_address;
    vtable.name = "bad_exception_vftable";
    vtable.kind = SymbolKind::data;
    vtable.size = 24U;
    vtable.type_name = "ExceptionVftableArray";
    vtable.identity = vtable_address;
    vtable.referenced_data_target = true;
    vtable.array_extent_limit = 16U;
    SymbolDescription string_symbol;
    string_symbol.address = string_address;
    string_symbol.name = "bad_exception_message";
    string_symbol.kind = SymbolKind::data;
    string_symbol.size = static_cast<std::uint32_t>(literal.size() + 1U);
    string_symbol.type_name = "TerminatedCString";
    string_symbol.read_only = true;
    string_symbol.identity = string_address;
    string_symbol.string_data = true;
    SymbolDescription callee;
    callee.address = callee_entry;
    callee.name = "consume_exception_text";
    callee.kind = SymbolKind::function;
    callee.identity = callee_entry;

    auto providers = advanced_metadata(
        entry, "void *", Storage{"registers", 0U, 8U}, {}, std::move(types), {{callee_entry, sink}},
        {std::move(vtable), std::move(string_symbol), std::move(callee)});
    std::vector<std::uint8_t> image(0x4000U);
    std::ranges::copy(literal, image.begin() + static_cast<std::ptrdiff_t>(string_address));
    providers.memory = std::make_shared<SparseMemory>(0U, std::move(image));

    const auto run = run_advanced_low_pcode(entry, std::move(program), "bad_exception_constructor",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("\"bad exception\""), std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("bad_exception_vftable"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("bad_exception_vftable + 2"), std::string::npos) << run->result.c_source;
}

/// Uses literal syntax for immutable GZF `TerminatedCString` symbols omitted from materialized global headers.
TEST(DecompilerLowPcode, EmitsReadOnlyUntypedCStringSymbolsAsLiterals) {
    constexpr std::uint64_t entry = 0x40b0;
    constexpr std::uint64_t callee_entry = 0x40c0;
    constexpr std::uint64_t string_address = 0x2100;
    constexpr std::string_view literal = "immutable text";

    AdvancedLowPcodeProgram program{entry};
    const auto string_value = advanced_unique(0x180, 8);
    program.add(low_pcode::COPY(string_value, StorageLocation{"data", string_address, 8}));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", callee_entry, 8U}, string_value}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("TerminatedCString", 0, TypeKind::unknown));
    auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                 advanced_parameters({{"text", "int8_t *", 0x10, 8}}));
    SymbolDescription string_symbol;
    string_symbol.address = string_address;
    string_symbol.name = "string_data_symbol";
    string_symbol.kind = SymbolKind::data;
    string_symbol.size = static_cast<std::uint32_t>(literal.size() + 1);
    string_symbol.type_name = "TerminatedCString";
    string_symbol.read_only = true;
    string_symbol.identity = string_address;
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "consume_text";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, {}, std::move(types),
                                       {{callee_entry, std::move(callee)}},
                                       {std::move(string_symbol), std::move(callee_symbol)});
    std::vector<std::uint8_t> image(0x4000);
    for (std::size_t index = 0; index < literal.size(); ++index)
        image[static_cast<std::size_t>(string_address) + index] = static_cast<std::uint8_t>(literal[index]);
    providers.memory = std::make_shared<SparseMemory>(0, std::move(image));
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "read_only_string_global", std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("\"immutable text\""), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("string_data_symbol"), std::string::npos) << run->result.c_source;
}

/// Uses a selected symbol's string marker to recover a character-pointer return type without an imported type.
TEST(DecompilerLowPcode, InfersCharacterPointerReturnFromUntypedSelectedString) {
    constexpr std::uint64_t entry = 0x40b8;
    constexpr std::uint64_t string_address = 0x2100;
    constexpr std::string_view literal = "Entity";

    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::COPY(advanced_reg(0, 8), advanced_const(string_address, 8)));
    program.add(low_pcode::RETURN(advanced_reg(0, 8)));

    SymbolDescription string_symbol;
    string_symbol.address = string_address;
    string_symbol.name = "DAT_2100";
    string_symbol.kind = SymbolKind::data;
    string_symbol.size = static_cast<std::uint32_t>(literal.size() + 1U);
    string_symbol.read_only = true;
    string_symbol.string_data = true;
    auto providers = make_metadata({std::move(string_symbol)}, {}, {});
    std::vector<std::uint8_t> image(0x4000U);
    std::ranges::copy(literal, image.begin() + static_cast<std::ptrdiff_t>(string_address));
    providers.memory = std::make_shared<SparseMemory>(0U, std::move(image));

    const auto run = run_advanced_low_pcode(entry, std::move(program), "undefined_string_return", std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("char * generic_lowpcode_cc undefined_string_return(void)"),
              std::string::npos)
        << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("return \"Entity\";"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("unkbyte"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("&\"Entity\""), std::string::npos) << run->result.c_source;
}

/// Uses imported string metadata for untyped string storage without reinterpreting read-only binary data.
TEST(DecompilerLowPcode, EmitsMarkedUntypedStringsWithoutConvertingBinaryData) {
    constexpr std::uint64_t entry = 0x40b2;
    constexpr std::uint64_t callee_entry = 0x40c2;
    constexpr std::uint64_t string_address = 0x2300;
    constexpr std::uint64_t data_address = 0x2400;
    constexpr std::string_view literal = "read only bytes";

    AdvancedLowPcodeProgram program{entry};
    const auto string_value = advanced_unique(0x18c, 8);
    const auto data_value = advanced_unique(0x190, 8);
    program.add(low_pcode::COPY(string_value, StorageLocation{"data", string_address, 8}));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", callee_entry, 8U}, string_value}));
    program.add(low_pcode::COPY(data_value, StorageLocation{"data", data_address, 8}));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", callee_entry, 8U}, data_value}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("TerminatedCString", 0, TypeKind::unknown));
    auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                 advanced_parameters({{"text", "int8_t *", 0x10, 8}}));
    SymbolDescription string_symbol;
    string_symbol.address = string_address;
    string_symbol.name = "immutable_region_symbol";
    string_symbol.kind = SymbolKind::data;
    string_symbol.size = static_cast<std::uint32_t>(literal.size() + 1U);
    string_symbol.type_name = "TerminatedCString";
    string_symbol.identity = string_address;
    string_symbol.string_data = true;
    SymbolDescription binary_data_symbol;
    binary_data_symbol.address = data_address;
    binary_data_symbol.name = "untyped_binary_data";
    binary_data_symbol.kind = SymbolKind::data;
    binary_data_symbol.size = static_cast<std::uint32_t>(literal.size() + 1U);
    binary_data_symbol.type_name = "TerminatedCString";
    binary_data_symbol.identity = data_address;
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "consume_text";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, {}, std::move(types),
                                       {{callee_entry, std::move(callee)}},
                                       {std::move(string_symbol), std::move(binary_data_symbol),
                                        std::move(callee_symbol)});
    std::vector<std::uint8_t> image(0x4000U);
    for (std::size_t index = 0; index < literal.size(); ++index) {
        image[static_cast<std::size_t>(string_address) + index] = static_cast<std::uint8_t>(literal[index]);
    }
    image[static_cast<std::size_t>(data_address)] = 1U;
    providers.memory = std::make_shared<SparseMemory>(
        0, std::move(image), std::vector<MemoryRangeDescription>{},
        std::vector<MemoryRangeDescription>{{"data", string_address, literal.size() + 1U},
                                            {"data", data_address, literal.size() + 1U}});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "readonly_range_string", std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("\"read only bytes\""), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("immutable_region_symbol"), std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("untyped_binary_data"), std::string::npos) << run->result.c_source;
}

/// Keeps explicit imported-string recognition working when PTRSUB renders a named global without a varnode.
TEST(DecompilerLowPcode, EmitsMarkedUnknownStringFromPtrsubWithoutReinterpretingUnmarkedData) {
    constexpr std::uint64_t entry = 0x40b4;
    constexpr std::uint64_t callee_entry = 0x40c4;
    constexpr std::uint64_t string_address = 0x2500;
    constexpr std::uint64_t data_address = 0x2600;
    constexpr std::string_view literal = "wide ptrsub";
    constexpr std::string_view binary_label = "unknown ptrsub data";

    AdvancedLowPcodeProgram program{entry};
    const auto string_value = advanced_unique(0x194, 8);
    const auto data_value = advanced_unique(0x198, 8);
    program.add(low_pcode::operation(PcodeOpcode::ptrsub, string_value,
                                     {advanced_const(0), advanced_const(string_address)}));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", callee_entry, 8U}, string_value}));
    program.add(low_pcode::operation(PcodeOpcode::ptrsub, data_value,
                                     {advanced_const(0), advanced_const(data_address)}));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", callee_entry, 8U}, data_value}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("unicode", 0, TypeKind::unknown));
    types.push_back(legacy_type("TerminatedCString", 0, TypeKind::unknown));
    auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                 advanced_parameters({{"text", "uint16_t *", 0x10, 8}}));
    SymbolDescription string_symbol;
    string_symbol.address = string_address;
    string_symbol.name = "marked_unknown_string";
    string_symbol.kind = SymbolKind::data;
    string_symbol.size = static_cast<std::uint32_t>((literal.size() + 1U) * 2U);
    string_symbol.type_name = "unicode";
    string_symbol.identity = string_address;
    string_symbol.string_data = true;
    SymbolDescription binary_symbol;
    binary_symbol.address = data_address;
    binary_symbol.name = "unmarked_unknown_data";
    binary_symbol.kind = SymbolKind::data;
    binary_symbol.size = static_cast<std::uint32_t>(binary_label.size() + 1U);
    binary_symbol.type_name = "TerminatedCString";
    binary_symbol.identity = data_address;
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "consume_wide_text";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, {}, std::move(types),
                                       {{callee_entry, std::move(callee)}},
                                       {std::move(string_symbol), std::move(binary_symbol),
                                        std::move(callee_symbol)});
    std::vector<std::uint8_t> image(0x4000U);
    for (std::size_t index = 0; index < literal.size(); ++index)
        image[static_cast<std::size_t>(string_address) + index * 2U] = static_cast<std::uint8_t>(literal[index]);
    for (std::size_t index = 0; index < binary_label.size(); ++index)
        image[static_cast<std::size_t>(data_address) + index] = static_cast<std::uint8_t>(binary_label[index]);
    providers.memory = std::make_shared<SparseMemory>(
        0, std::move(image), std::vector<MemoryRangeDescription>{},
        std::vector<MemoryRangeDescription>{{"data", string_address, (literal.size() + 1U) * 2U},
                                            {"data", data_address, binary_label.size() + 1U}});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "marked_ptrsub_string", std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("L\"wide ptrsub\""), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("marked_unknown_string"), std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("unmarked_unknown_data"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("L\"unknown ptrsub data\""), std::string::npos)
        << run->result.c_source;
}

/// Uses Ghidra's compact C-style cast when a selected string literal must become a mutable or unrelated pointer.
TEST(DecompilerLowPcode, PreservesCompactCastForMarkedStringPointerArgumentInCppMode) {
    constexpr std::uint64_t entry = 0x40b5;
    constexpr std::uint64_t callee_entry = 0x40c5;
    constexpr std::uint64_t string_address = 0x2700;
    constexpr std::uint64_t pointer_slot_address = 0x2800;
    constexpr std::string_view literal = "marked narrow text";

    AdvancedLowPcodeProgram program{entry};
    const auto string_value = advanced_unique(0x19c, 8);
    program.add(low_pcode::operation(PcodeOpcode::ptrsub, string_value,
                                    {advanced_const(0), advanced_const(string_address)}));
    program.add(low_pcode::STORE(advanced_const(pointer_slot_address, 8), string_value, "data"));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", callee_entry, 8U}, string_value}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("TerminatedCString", 0, TypeKind::unknown));
    auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                 advanced_parameters({{"text", "int8_t *", 0x10, 8}}));
    SymbolDescription string_symbol;
    string_symbol.address = string_address;
    string_symbol.name = "marked_narrow_string";
    string_symbol.kind = SymbolKind::data;
    string_symbol.size = static_cast<std::uint32_t>(literal.size() + 1U);
    string_symbol.type_name = "TerminatedCString";
    string_symbol.identity = string_address;
    string_symbol.string_data = true;
    SymbolDescription pointer_slot;
    pointer_slot.address = pointer_slot_address;
    pointer_slot.name = "string_pointer_slot";
    pointer_slot.kind = SymbolKind::data;
    pointer_slot.size = 8;
    pointer_slot.type_name = "int8_t *";
    pointer_slot.identity = pointer_slot_address;
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "consume_narrow_text";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, {}, std::move(types),
                                       {{callee_entry, std::move(callee)}},
                                       {std::move(string_symbol), std::move(pointer_slot), std::move(callee_symbol)});
    std::vector<std::uint8_t> image(0x4000U);
    for (std::size_t index = 0; index < literal.size(); ++index)
        image[static_cast<std::size_t>(string_address) + index] = static_cast<std::uint8_t>(literal[index]);
    providers.memory = std::make_shared<SparseMemory>(
        0, std::move(image), std::vector<MemoryRangeDescription>{},
        std::vector<MemoryRangeDescription>{{"data", string_address, literal.size() + 1U}});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "marked_string_cast", std::move(providers));
    ASSERT_TRUE(run.has_value());
    const std::string cast_expression = "(int8_t *)\"marked narrow text\"";
    const auto first_cast = run->result.c_source.find(cast_expression);
    ASSERT_NE(first_cast, std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find(cast_expression, first_cast + cast_expression.size()), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("static_cast<int8_t *>("), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("static_cast<void *>(\"marked narrow text\")"), std::string::npos)
        << run->result.c_source;
}

/// Infers a read-only GZF `unicode` symbol as a wide literal through a pointer-preserving cast.
TEST(DecompilerLowPcode, EmitsReadOnlyUntypedUnicodeSymbolsAsLiteralsThroughCasts) {
    constexpr std::uint64_t entry = 0x40b1;
    constexpr std::uint64_t callee_entry = 0x40c1;
    constexpr std::uint64_t string_address = 0x2200;
    constexpr std::string_view literal = "wide text";

    AdvancedLowPcodeProgram program{entry};
    const auto string_value = advanced_unique(0x184, 8);
    const auto typed_string_value = advanced_unique(0x188, 8);
    program.add(low_pcode::COPY(string_value, StorageLocation{"data", string_address, 8}));
    program.add(low_pcode::operation(PcodeOpcode::cast, typed_string_value, {string_value}));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", callee_entry, 8U}, typed_string_value}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("unicode", 0, TypeKind::unknown));
    auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                 advanced_parameters({{"text", "uint16_t *", 0x10, 8}}));
    SymbolDescription string_symbol;
    string_symbol.address = string_address;
    string_symbol.name = "wide_string_data_symbol";
    string_symbol.kind = SymbolKind::data;
    string_symbol.size = static_cast<std::uint32_t>((literal.size() + 1U) * 2U);
    string_symbol.type_name = "unicode";
    string_symbol.read_only = true;
    string_symbol.identity = string_address;
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "consume_wide_text";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, {}, std::move(types),
                                       {{callee_entry, std::move(callee)}},
                                       {std::move(string_symbol), std::move(callee_symbol)});
    std::vector<std::uint8_t> image(0x4000);
    for (std::size_t index = 0; index < literal.size(); ++index)
        image[static_cast<std::size_t>(string_address) + index * 2U] = static_cast<std::uint8_t>(literal[index]);
    providers.memory = std::make_shared<SparseMemory>(0, std::move(image));
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "read_only_wide_string_global",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("L\"wide text\""), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("wide_string_data_symbol"), std::string::npos) << run->result.c_source;
}

/// Ensures a typed pointer local loaded from a declared `void *` object receives a native cast in C++ mode.
TEST(DecompilerLowPcode, EmitsStaticCastForPointerLoadedFromVoidPointerObjectInCppMode) {
    constexpr std::uint64_t entry = 0x4053;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::LOAD(advanced_reg(0, 8), advanced_const(0x2020, 8), "data"));
    program.add(low_pcode::RETURN(advanced_reg(0, 8)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    SymbolDescription opaque_pointer;
    opaque_pointer.address = 0x2020;
    opaque_pointer.name = "opaque_pointer";
    opaque_pointer.kind = SymbolKind::data;
    opaque_pointer.size = 8;
    opaque_pointer.type_name = "void *";
    opaque_pointer.identity = 0x2020;
    auto providers = advanced_metadata(entry, "uint8_t *", Storage{"registers", 0, 8}, {}, std::move(types), {},
                                       {std::move(opaque_pointer)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "load_void_pointer", std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("return static_cast<uint8_t *>(opaque_pointer);"), std::string::npos)
        << run->result.c_source;
}

/// Recovers the declared pointer field type when a typed result is loaded through a structure member address.
TEST(DecompilerLowPcode, EmitsStaticCastForPointerLoadedFromVoidPointerFieldInCppMode) {
    constexpr std::uint64_t entry = 0x4056;
    constexpr std::uint64_t callee_entry = 0x4066;
    AdvancedLowPcodeProgram program{entry};
    const auto field_address = advanced_unique(0x1a0, 8);
    const Storage typed_local_storage{"registers", 0x18, 8};
    program.add(low_pcode::PTRSUB(field_address, advanced_reg(0x10, 8), advanced_const(8, 8)));
    program.add(low_pcode::LOAD(typed_local_storage, field_address, "data"));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", callee_entry, 8U}, typed_local_storage}));
    program.add(low_pcode::COPY(advanced_reg(0, 8), typed_local_storage));
    program.add(low_pcode::RETURN(advanced_reg(0, 8)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    TypeDescription holder;
    holder.name = "OpaqueHolder";
    holder.size = 16;
    holder.declaration = "struct OpaqueHolder { uint64_t reserved; void *opaque; };";
    holder.kind = TypeKind::structure;
    holder.fields = {TypeFieldDescription{"reserved", "uint64_t", 0},
                     TypeFieldDescription{"opaque", "void *", 8}};
    types.push_back(std::move(holder));
    types.push_back(pointer_type("OpaqueHolder *", "OpaqueHolder"));
    auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                 advanced_parameters({{"value", "uint8_t *", 0x10, 8}}));
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "consume_pointer_value";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto typed_local = variable("typed_value", "uint8_t *", typed_local_storage);
    typed_local.isolated = true;
    auto providers = advanced_metadata(entry, "uint8_t *", Storage{"registers", 0, 8},
                                       advanced_parameters({{"holder", "OpaqueHolder *", 0x10, 8}}),
                                       std::move(types), {{callee_entry, std::move(callee)}},
                                       {std::move(callee_symbol)}, {{entry, {std::move(typed_local)}}});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "load_void_pointer_field",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("typed_value = static_cast<uint8_t *>(holder->opaque);"),
              std::string::npos)
        << run->result.c_source;
}

/// Uses a global aggregate's declared pointer-field type when Low P-Code models the whole destination as a copy.
TEST(DecompilerLowPcode, EmitsStaticCastForPointerCopiedIntoGlobalPointerFieldInCppMode) {
    constexpr std::uint64_t entry = 0x40a0;
    constexpr std::uint64_t global_address = 0x2100;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::COPY(StorageLocation{"data", global_address + 8U, 8U}, advanced_reg(0x10, 8)));
    program.add(low_pcode::RETURN(advanced_const(0, 8)));

    TypeDescription node;
    node.name = "SnapshotLinkNode";
    node.size = 16;
    node.declaration = "struct SnapshotLinkNode { uint64_t value; SnapshotLinkNode *next; };";
    node.kind = TypeKind::structure;
    node.fields = {TypeFieldDescription{"value", "uint64_t", 0},
                   TypeFieldDescription{"next", "SnapshotLinkNode *", 8}};
    auto types = advanced_common_types();
    types.push_back(std::move(node));
    types.push_back(pointer_type("SnapshotLinkNode *", "SnapshotLinkNode"));
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));

    SymbolDescription root;
    root.address = global_address;
    root.name = "snapshot_retarget_root";
    root.kind = SymbolKind::data;
    root.size = 16;
    root.type_name = "SnapshotLinkNode";
    root.identity = global_address;
    auto providers = advanced_metadata(
        entry, "void", Storage{"registers", 0, 8}, advanced_parameters({{"source", "void *", 0x10, 8}}),
        std::move(types), {}, {std::move(root)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "copy_to_global_pointer_field",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find(
                  "snapshot_retarget_root.next = static_cast<SnapshotLinkNode *>(source);"),
              std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast<uint8>(source)"), std::string::npos)
        << run->result.c_source;
}

/// Recovers the sole pointer field when a global wrapper is copied as one pointer-sized value.
TEST(DecompilerLowPcode, EmitsStaticCastForPointerCopiedIntoSingleFieldGlobalWrapperInCppMode) {
    constexpr std::uint64_t entry = 0x40c3;
    constexpr std::uint64_t global_address = 0x2390;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::COPY(StorageLocation{"data", global_address, 8}, advanced_reg(0x10, 8)));
    program.add(low_pcode::RETURN(advanced_const(0, 8)));

    auto types = advanced_common_types();
    types.push_back(pointer_type("void *", "void"));
    types.push_back(pointer_type("int8_t *", "int8_t"));
    types.push_back(array_type("WrappedObjectPointerArray", "int8_t *", 1, 8));
    TypeDescription wrapper;
    wrapper.name = "WrappedObjectPointerSlot";
    wrapper.size = 8;
    wrapper.declaration = "struct WrappedObjectPointerSlot { int8_t * _value[1]; };";
    wrapper.kind = TypeKind::structure;
    wrapper.fields = {TypeFieldDescription{"_value", "WrappedObjectPointerArray", 0}};
    types.push_back(std::move(wrapper));
    SymbolDescription global;
    global.address = global_address;
    global.name = "wrapped_object_pointer_slot";
    global.kind = SymbolKind::data;
    global.size = 8;
    global.type_name = "WrappedObjectPointerSlot";
    global.identity = global_address;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8},
                                       advanced_parameters({{"opaque_pointer", "void *", 0x10, 8}}),
                                       std::move(types), {}, {std::move(global)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "copy_to_single_field_pointer_wrapper",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find(
                  "wrapped_object_pointer_slot._value[0] = static_cast<int8_t *>(opaque_pointer);"),
              std::string::npos)
        << run->result.c_source;
}

/// Uses the declared scalar member type when a P-Code STORE writes a full pointer wrapper in C++ mode.
TEST(DecompilerLowPcode, EmitsStaticCastForPointerStoredIntoSingleFieldGlobalWrapperInCppMode) {
    constexpr std::uint64_t entry = 0x40c5;
    constexpr std::uint64_t global_address = 0x23b0;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::STORE(advanced_const(global_address, 8), advanced_reg(0x10, 8), "data"));
    program.add(low_pcode::RETURN(advanced_const(0, 8)));

    auto types = advanced_common_types();
    types.push_back(pointer_type("void *", "void"));
    types.push_back(pointer_type("int8_t *", "int8_t"));
    types.push_back(array_type("WrappedPointerArray", "int8_t *", 1, 8));
    TypeDescription wrapper;
    wrapper.name = "WrappedPointerSlot";
    wrapper.size = 8;
    wrapper.declaration = "struct WrappedPointerSlot { int8_t * _value[1]; };";
    wrapper.kind = TypeKind::structure;
    wrapper.fields = {TypeFieldDescription{"_value", "WrappedPointerArray", 0}};
    types.push_back(std::move(wrapper));

    SymbolDescription global;
    global.address = global_address;
    global.name = "stored_pointer_slot";
    global.kind = SymbolKind::data;
    global.size = 8;
    global.type_name = "WrappedPointerSlot";
    global.identity = global_address;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8},
                                       advanced_parameters({{"opaque_pointer", "void *", 0x10, 8}}),
                                       std::move(types), {}, {std::move(global)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "store_to_single_field_pointer_wrapper",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find(
                  "stored_pointer_slot._value[0] = static_cast<int8_t *>(opaque_pointer);"),
              std::string::npos)
        << run->result.c_source;
}

/// Preserves array rank when deciding whether an array expression needs a C++ object-pointer cast.
TEST(DecompilerLowPcode, EmitsStaticCastForTwoDimensionalArrayStoredInSingleFieldPointerWrapperInCppMode) {
    constexpr std::uint64_t entry = 0x40c7;
    constexpr std::uint64_t global_address = 0x23d0;
    constexpr std::uint64_t table_address = 0x24d0;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::COPY(StorageLocation{"data", global_address, 8}, advanced_const(table_address, 8)));
    program.add(low_pcode::RETURN(advanced_const(0, 8)));

    auto types = advanced_common_types();
    types.push_back(pointer_type("int8_t *", "int8_t"));
    types.push_back(array_type("ByteRow", "int8_t", 256, 1));
    types.push_back(array_type("ByteMatrix", "ByteRow", 1, 256));
    types.push_back(array_type("WrappedPointerArray", "int8_t *", 1, 8));
    TypeDescription wrapper;
    wrapper.name = "WrappedPointerSlot";
    wrapper.size = 8;
    wrapper.declaration = "struct WrappedPointerSlot { int8_t * _value[1]; };";
    wrapper.kind = TypeKind::structure;
    wrapper.fields = {TypeFieldDescription{"_value", "WrappedPointerArray", 0}};
    types.push_back(std::move(wrapper));

    SymbolDescription slot;
    slot.address = global_address;
    slot.name = "array_pointer_slot";
    slot.kind = SymbolKind::data;
    slot.size = 8;
    slot.type_name = "WrappedPointerSlot";
    slot.identity = global_address;
    SymbolDescription table;
    table.address = table_address;
    table.name = "byte_matrix";
    table.kind = SymbolKind::data;
    table.size = 256;
    table.type_name = "ByteMatrix";
    table.identity = table_address;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, {}, std::move(types), {},
                                       {std::move(slot), std::move(table)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "array_decay_to_pointer_wrapper",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find(
                  "array_pointer_slot._value[0] = static_cast<int8_t *>(static_cast<void *>(byte_matrix));"),
              std::string::npos)
        << run->result.c_source;
}

/// Recovers an absolute array source when its P-Code value is represented by a PTRSUB temporary.
TEST(DecompilerLowPcode, EmitsStaticCastForAbsoluteArrayPtrsubCopiedIntoPointerWrapperInCppMode) {
    constexpr std::uint64_t entry = 0x40c9;
    constexpr std::uint64_t global_address = 0x23e0;
    constexpr std::uint64_t table_address = 0x24e0;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::PTRSUB(StorageLocation{"data", global_address, 8}, advanced_const(0, 8),
                                  advanced_const(table_address, 8)));
    program.add(low_pcode::RETURN(advanced_const(0, 8)));

    auto types = advanced_common_types();
    types.push_back(pointer_type("int8_t *", "int8_t"));
    types.push_back(array_type("ByteRow", "int8_t", 256, 1));
    types.push_back(array_type("ByteMatrix", "ByteRow", 1, 256));
    types.push_back(array_type("WrappedPointerArray", "int8_t *", 1, 8));
    TypeDescription wrapper;
    wrapper.name = "WrappedPointerSlot";
    wrapper.size = 8;
    wrapper.declaration = "struct WrappedPointerSlot { int8_t * _value[1]; };";
    wrapper.kind = TypeKind::structure;
    wrapper.fields = {TypeFieldDescription{"_value", "WrappedPointerArray", 0}};
    types.push_back(std::move(wrapper));

    SymbolDescription slot;
    slot.address = global_address;
    slot.name = "array_pointer_slot";
    slot.kind = SymbolKind::data;
    slot.size = 8;
    slot.type_name = "WrappedPointerSlot";
    slot.identity = global_address;
    SymbolDescription table;
    table.address = table_address;
    table.name = "byte_matrix";
    table.kind = SymbolKind::data;
    table.size = 256;
    table.type_name = "ByteMatrix";
    table.identity = table_address;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, {}, std::move(types), {},
                                       {std::move(slot), std::move(table)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "absolute_array_ptrsub_to_pointer_wrapper",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find(
                  "array_pointer_slot._value[0] = static_cast<int8_t *>(static_cast<void *>(byte_matrix));"),
              std::string::npos)
        << run->result.c_source;
    std::size_t target_cast_count = 0;
    std::size_t cursor = 0;
    while ((cursor = run->result.c_source.find("static_cast<int8_t *>", cursor)) != std::string::npos) {
        ++target_cast_count;
        ++cursor;
    }
    EXPECT_EQ(target_cast_count, 1U) << run->result.c_source;
}

/// Keeps a pointer field's declared type when the same mapped value is also consumed as an integer.
TEST(DecompilerLowPcode, PreservesGlobalPointerFieldTypeAcrossIntegerUseInCppMode) {
    constexpr std::uint64_t entry = 0x40a2;
    constexpr std::uint64_t global_address = 0x2100;
    AdvancedLowPcodeProgram program{entry};
    const StorageLocation field_value{"data", global_address + 8U, 8U};
    const auto integer_view = advanced_unique(0x188, 8);
    program.add(low_pcode::COPY(field_value, advanced_reg(0x10, 8)));
    program.add(low_pcode::INT_XOR(integer_view, field_value, advanced_const(1, 8)));
    program.add(low_pcode::COPY(advanced_reg(0, 8), integer_view));
    program.add(low_pcode::RETURN(advanced_reg(0, 8)));

    TypeDescription node;
    node.name = "SnapshotLinkNode";
    node.size = 16;
    node.declaration = "struct SnapshotLinkNode { uint64_t value; SnapshotLinkNode *next; };";
    node.kind = TypeKind::structure;
    node.fields = {TypeFieldDescription{"value", "uint64_t", 0},
                   TypeFieldDescription{"next", "SnapshotLinkNode *", 8}};
    auto types = advanced_common_types();
    types.push_back(std::move(node));
    types.push_back(pointer_type("SnapshotLinkNode *", "SnapshotLinkNode"));
    SymbolDescription root;
    root.address = global_address;
    root.name = "snapshot_retarget_root";
    root.kind = SymbolKind::data;
    root.size = 16;
    root.type_name = "SnapshotLinkNode";
    root.identity = global_address;
    auto providers = advanced_metadata(entry, "uint64_t", Storage{"registers", 0, 8},
                                       advanced_parameters({{"source", "SnapshotLinkNode *", 0x10, 8}}),
                                       std::move(types), {}, {std::move(root)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "pointer_field_integer_use",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("snapshot_retarget_root.next = source;"), std::string::npos)
        << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("return reinterpret_cast<uint8>(source) ^ 1;"), std::string::npos)
        << run->result.c_source;
}

/// Keeps a named pointer-valued global pointer-typed when another use widens its HighType to an integer.
TEST(DecompilerLowPcode, PreservesDeclaredGlobalPointerTypeAcrossConflictingIntegerUseInCppMode) {
    constexpr std::uint64_t entry = 0x40a1;
    constexpr std::uint64_t global_address = 0x2100;
    constexpr std::uint64_t replacement_address = 0x2120;
    AdvancedLowPcodeProgram program{entry};
    const auto loaded_pointer = advanced_unique(0x180, 8);
    const auto integer_view = advanced_unique(0x188, 8);
    program.add(low_pcode::LOAD(loaded_pointer, advanced_const(replacement_address, 8), "data"));
    program.add(low_pcode::INT_XOR(integer_view, loaded_pointer, advanced_const(1, 8)));
    program.add(low_pcode::COPY(StorageLocation{"data", global_address + 8U, 8U}, loaded_pointer));
    program.add(low_pcode::COPY(advanced_reg(0, 8), integer_view));
    program.add(low_pcode::RETURN(advanced_reg(0, 8)));

    TypeDescription node;
    node.name = "SnapshotLinkNode";
    node.size = 16;
    node.declaration = "struct SnapshotLinkNode { uint64_t value; SnapshotLinkNode *next; };";
    node.kind = TypeKind::structure;
    node.fields = {TypeFieldDescription{"value", "uint64_t", 0},
                   TypeFieldDescription{"next", "SnapshotLinkNode *", 8}};
    auto types = advanced_common_types();
    types.push_back(std::move(node));
    types.push_back(pointer_type("SnapshotLinkNode *", "SnapshotLinkNode"));
    SymbolDescription root;
    root.address = global_address;
    root.name = "snapshot_retarget_root";
    root.kind = SymbolKind::data;
    root.size = 16;
    root.type_name = "SnapshotLinkNode";
    root.identity = global_address;
    SymbolDescription replacement;
    replacement.address = replacement_address;
    replacement.name = "snapshot_retarget_replacement";
    replacement.kind = SymbolKind::data;
    replacement.size = 8;
    replacement.type_name = "SnapshotLinkNode *";
    replacement.identity = replacement_address;
    auto providers = advanced_metadata(entry, "uint64_t", Storage{"registers", 0, 8}, {}, std::move(types), {},
                                       {std::move(root), std::move(replacement)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "global_pointer_conflicting_integer_use",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find(
                  "snapshot_retarget_root.next = snapshot_retarget_replacement;"),
              std::string::npos)
        << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("return reinterpret_cast<uint8>(snapshot_retarget_replacement) ^ 1;"),
              std::string::npos)
        << run->result.c_source;
}

/// Uses a named scalar's declared type when another use widens its HighType to a pointer.
TEST(DecompilerLowPcode, KeepsIntegerSymbolCastsIntegralWithConflictingPointerUseInCppMode) {
    constexpr std::uint64_t entry = 0x4059;
    constexpr std::uint64_t global_address = 0x2050;
    AdvancedLowPcodeProgram program{entry};
    const auto loaded_value = advanced_unique(0x190, 8);
    const auto pointer_view = advanced_unique(0x194, 8);
    const auto narrowed_value = advanced_unique(0x198, 1);
    program.add(low_pcode::LOAD(loaded_value, advanced_const(global_address, 8), "data"));
    program.add(low_pcode::operation(PcodeOpcode::cast, pointer_view, {loaded_value}));
    program.add(low_pcode::operation(PcodeOpcode::cast, narrowed_value, {loaded_value}));
    program.add(low_pcode::STORE(advanced_const(0x2058, 8), narrowed_value, "data"));
    program.add(low_pcode::COPY(advanced_reg(0, 8), pointer_view));
    program.add(low_pcode::RETURN(advanced_reg(0, 8)));

    SymbolDescription cookie;
    cookie.address = global_address;
    cookie.name = "integer_cookie";
    cookie.kind = SymbolKind::data;
    cookie.size = 8;
    cookie.type_name = "uint64_t";
    cookie.identity = global_address;
    SymbolDescription narrowed_copy;
    narrowed_copy.address = 0x2058;
    narrowed_copy.name = "narrowed_cookie_copy";
    narrowed_copy.kind = SymbolKind::data;
    narrowed_copy.size = 1;
    narrowed_copy.type_name = "uint8_t";
    narrowed_copy.identity = 0x2058;
    auto providers = advanced_metadata(entry, "uint8_t *", Storage{"registers", 0, 8}, {},
                                       advanced_common_types(), {}, {std::move(cookie), std::move(narrowed_copy)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "integer_symbol_with_pointer_use",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("narrowed_cookie_copy = (uint8_t)CONCAT44("), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast<uint8>(integer_cookie)"), std::string::npos)
        << run->result.c_source;
}

/// Retains zero as a null-pointer constant instead of preserving a redundant C-style pointer cast in C++ mode.
TEST(DecompilerLowPcode, LeavesZeroPointerCastsAsNullPointerConstantsInCppMode) {
    constexpr std::uint64_t entry = 0x40c1;
    AdvancedLowPcodeProgram program{entry};
    const auto null_pointer = advanced_unique(0x1a0, 8);
    const auto condition = advanced_unique(0x1a8, 1);
    program.add(low_pcode::operation(PcodeOpcode::cast, null_pointer, {advanced_const(0, 8)}));
    program.add(low_pcode::INT_NOTEQUAL(condition, advanced_reg(0x10, 8), null_pointer));
    program.cbranch("non_null", condition);
    program.add(low_pcode::COPY(advanced_reg(0, 4), advanced_const(0, 4)));
    program.add(low_pcode::RETURN(advanced_const(0)));
    program.label("non_null");
    program.add(low_pcode::COPY(advanced_reg(0, 4), advanced_const(1, 4)));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto providers = advanced_metadata(entry, "uint32", Storage{"registers", 0, 4},
                                       advanced_parameters({{"pointer_value", "int8_t *", 0x10, 8}}),
                                       advanced_common_types());
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "null_pointer_comparison", std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("pointer_value == 0"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("(int8_t *)0"), std::string::npos) << run->result.c_source;
}

/// Lets a typed null pointer constant initialize a differently typed object-pointer global without a void* cast.
TEST(DecompilerLowPcode, LeavesNullPointerCastAsNullForObjectPointerGlobalAssignmentInCppMode) {
    constexpr std::uint64_t entry = 0x40c6;
    constexpr std::uint64_t global_address = 0x23c0;
    AdvancedLowPcodeProgram program{entry};
    const auto casted_null = advanced_unique(0x1c0, 8);
    program.add(low_pcode::operation(PcodeOpcode::cast, casted_null, {advanced_const(0, 8)}));
    program.add(low_pcode::COPY(StorageLocation{"data", global_address, 8}, casted_null));
    program.add(low_pcode::RETURN(advanced_const(0, 8)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    types.push_back(pointer_type("int8_t *", "int8_t"));
    types.push_back(pointer_type("int8_t **", "int8_t *"));
    SymbolDescription global;
    global.address = global_address;
    global.name = "null_pointer_slot";
    global.kind = SymbolKind::data;
    global.size = 8;
    global.type_name = "int8_t **";
    global.identity = global_address;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, {}, std::move(types), {},
                                       {std::move(global)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "typed_null_pointer_store",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("null_pointer_slot = 0;"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("static_cast<int8_t **>"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("(void *)0"), std::string::npos) << run->result.c_source;
}

/// Keeps a typed null comparison valid when the compared pointer is stored in a one-element global wrapper.
TEST(DecompilerLowPcode, LeavesNullPointerConstantForWrappedGlobalPointerComparisonInCppMode) {
    constexpr std::uint64_t entry = 0x40c2;
    constexpr std::uint64_t global_address = 0x2380;
    AdvancedLowPcodeProgram program{entry};
    const auto null_pointer = advanced_unique(0x1a8, 8);
    const auto condition = advanced_unique(0x1b0, 1);
    program.add(low_pcode::operation(PcodeOpcode::cast, null_pointer, {advanced_const(0, 8)}));
    program.add(low_pcode::INT_NOTEQUAL(condition, StorageLocation{"data", global_address, 8}, null_pointer));
    program.cbranch("non_null", condition);
    program.add(low_pcode::COPY(advanced_reg(0, 4), advanced_const(0, 4)));
    program.add(low_pcode::RETURN(advanced_const(0)));
    program.label("non_null");
    program.add(low_pcode::COPY(advanced_reg(0, 4), advanced_const(1, 4)));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(pointer_type("uint64_t *", "uint64_t"));
    types.push_back(array_type("WrappedPointerArray", "int8_t *", 1, 8));
    TypeDescription wrapper;
    wrapper.name = "WrappedPointerSlot";
    wrapper.size = 8;
    wrapper.declaration = "struct WrappedPointerSlot { int8_t * _value[1]; };";
    wrapper.kind = TypeKind::structure;
    wrapper.fields = {TypeFieldDescription{"_value", "WrappedPointerArray", 0}};
    types.push_back(std::move(wrapper));
    SymbolDescription global;
    global.address = global_address;
    global.name = "wrapped_pointer_slot";
    global.kind = SymbolKind::data;
    global.size = 8;
    global.type_name = "WrappedPointerSlot";
    global.identity = global_address;

    auto providers = advanced_metadata(entry, "uint32", Storage{"registers", 0, 4}, {}, std::move(types), {},
                                       {std::move(global)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "wrapped_global_null_comparison",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("wrapped_pointer_slot._value[0] == 0"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("(int8_t *)0"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("(uint64_t *)0"), std::string::npos) << run->result.c_source;
}

/// Keeps an explicit object-pointer cast compact when comparing unrelated pointers in C++ mode.
TEST(DecompilerLowPcode, PreservesCompactExplicitCastForUnrelatedObjectPointerComparisonInCppMode) {
    constexpr std::uint64_t entry = 0x4055;
    AdvancedLowPcodeProgram program{entry};
    const auto condition = advanced_unique(0x200, 1);
    program.add(low_pcode::INT_EQUAL(condition, advanced_reg(0x10, 8), advanced_reg(0x18, 8)));
    program.cbranch("equal", condition);
    program.add(low_pcode::COPY(advanced_reg(0, 4), advanced_const(0, 4)));
    program.add(low_pcode::RETURN(advanced_const(0)));
    program.label("equal");
    program.add(low_pcode::COPY(advanced_reg(0, 4), advanced_const(1, 4)));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto providers = advanced_metadata(
        entry, "uint32", Storage{"registers", 0, 4},
        advanced_parameters({{"signed_pointer", "int8_t *", 0x10, 8},
                             {"unsigned_pointer", "uint8_t *", 0x18, 8}}),
        advanced_common_types());
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "compare_unrelated_object_pointers",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("(uint8_t *)signed_pointer == unsigned_pointer"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("static_cast<uint8_t *>"), std::string::npos) << run->result.c_source;
}

/// Avoids casting an object pointer to void* when C++ already permits comparing it with a void pointer.
TEST(DecompilerLowPcode, AvoidsRedundantCastForVoidPointerComparisonInCppMode) {
    constexpr std::uint64_t entry = 0x4058;
    AdvancedLowPcodeProgram program{entry};
    const auto condition = advanced_unique(0x208, 1);
    program.add(low_pcode::INT_EQUAL(condition, advanced_reg(0x10, 8), advanced_reg(0x18, 8)));
    program.cbranch("equal", condition);
    program.add(low_pcode::COPY(advanced_reg(0, 4), advanced_const(0, 4)));
    program.add(low_pcode::RETURN(advanced_const(0)));
    program.label("equal");
    program.add(low_pcode::COPY(advanced_reg(0, 4), advanced_const(1, 4)));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    auto providers = advanced_metadata(
        entry, "uint32", Storage{"registers", 0, 4},
        advanced_parameters({{"opaque_pointer", "void *", 0x10, 8},
                             {"object_pointer", "uint8_t *", 0x18, 8}}),
        std::move(types));
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "compare_void_and_object_pointers",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("opaque_pointer == object_pointer"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("static_cast<void *>(object_pointer)"), std::string::npos)
        << run->result.c_source;
}

/// Keeps an explicit pointer-to-integer cast compact in C++ mode.
TEST(DecompilerLowPcode, PreservesCompactExplicitPointerToIntegerCastInCppMode) {
    constexpr std::uint64_t entry = 0x4056;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::STORE(advanced_const(0x2040, 8), advanced_reg(0x10, 8), "data"));
    program.add(low_pcode::RETURN(advanced_const(0)));

    SymbolDescription stored_bits;
    stored_bits.address = 0x2040;
    stored_bits.name = "stored_pointer_bits";
    stored_bits.kind = SymbolKind::data;
    stored_bits.size = 8;
    stored_bits.type_name = "uint64_t";
    stored_bits.identity = 0x2040;
    auto providers = advanced_metadata(
        entry, "void", Storage{"registers", 0, 8},
        advanced_parameters({{"value", "uint8_t *", 0x10, 8}}),
        advanced_common_types(), {}, {std::move(stored_bits)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "store_pointer_bits", std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("stored_pointer_bits = (uint64_t)value;"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast<uint64_t>"), std::string::npos) << run->result.c_source;
}

/// Applies C array decay before converting a stack-array address to an integer in C++ mode.
TEST(DecompilerLowPcode, ReinterpretsStackArrayDecayWhenReturningPointerBitsAsIntegerInCppMode) {
    constexpr std::uint64_t entry = 0x40d0;
    constexpr std::uint64_t array_stack_offset = static_cast<std::uint64_t>(-0x40);
    AdvancedLowPcodeProgram program{entry};
    const auto array_address = advanced_unique(0x1c0, 8);
    program.add(low_pcode::INT_ADD(array_address, advanced_reg(8), advanced_const(array_stack_offset)));
    program.add(low_pcode::COPY(advanced_reg(0, 8), array_address));
    program.add(low_pcode::RETURN(advanced_reg(0, 8)));

    auto types = advanced_common_types();
    types.push_back(array_type("WordArray", "uint64_t", 4, 8));
    auto values = variable("values", "WordArray", Storage{"stack", array_stack_offset, 32});
    values.isolated = true;
    auto providers = advanced_metadata(entry, "uint64_t", Storage{"registers", 0, 8}, {}, std::move(types), {}, {},
                                       {{entry, {std::move(values)}}});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "return_array_pointer_bits",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    const auto cast = run->result.c_source.find("reinterpret_cast<uint64_t>(");
    ASSERT_NE(cast, std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("values", cast), std::string::npos) << run->result.c_source;
}

/// Preserves a stack-array base pointer through a control-flow merge before converting it to an integer.
TEST(DecompilerLowPcode, ReinterpretsMergedStackArrayBaseAsIntegerInCppMode) {
    constexpr std::uint64_t entry = 0x40d2;
    constexpr std::uint64_t array_stack_offset = static_cast<std::uint64_t>(-0x40);
    AdvancedLowPcodeProgram program{entry};
    const auto false_address = advanced_unique(0x1d0, 8);
    const auto true_address = advanced_unique(0x1d8, 8);
    program.cbranch("true_path", advanced_reg(0x10, 8));
    program.add(low_pcode::INT_ADD(false_address, advanced_reg(8), advanced_const(array_stack_offset)));
    program.add(low_pcode::COPY(advanced_reg(0x40, 8), false_address));
    program.branch("join");
    program.label("true_path");
    program.add(low_pcode::INT_ADD(true_address, advanced_reg(8), advanced_const(array_stack_offset)));
    program.add(low_pcode::COPY(advanced_reg(0x40, 8), true_address));
    program.label("join");
    program.add(low_pcode::COPY(advanced_reg(0, 8), advanced_reg(0x40, 8)));
    program.add(low_pcode::RETURN(advanced_reg(0, 8)));

    auto types = advanced_common_types();
    types.push_back(array_type("WordArray", "uint64_t", 4, 8));
    auto values = variable("values", "WordArray", Storage{"stack", array_stack_offset, 32});
    values.isolated = true;
    auto providers = advanced_metadata(entry, "uint64_t", Storage{"registers", 0, 8}, {}, std::move(types), {}, {},
                                       {{entry, {std::move(values)}}});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "merged_array_pointer_bits",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    const auto cast = run->result.c_source.find("reinterpret_cast<uint64_t>(");
    ASSERT_NE(cast, std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("values", cast), std::string::npos) << run->result.c_source;
}

/// Applies array decay when a stack-array address is stored in an integer field in C++ mode.
TEST(DecompilerLowPcode, ReinterpretsStackArrayDecayWhenStoredInIntegerFieldInCppMode) {
    constexpr std::uint64_t entry = 0x40cf;
    constexpr std::uint64_t record_address = 0x24b0;
    constexpr std::uint64_t array_stack_offset = static_cast<std::uint64_t>(-0x40);
    AdvancedLowPcodeProgram program{entry};
    const auto array_address = advanced_unique(0x1c8, 8);
    program.add(low_pcode::INT_ADD(array_address, advanced_reg(8), advanced_const(array_stack_offset)));
    program.add(low_pcode::COPY(StorageLocation{"data", record_address + 8U, 8}, array_address));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(array_type("WordArray", "uint64_t", 4, 8));
    TypeDescription record;
    record.name = "ContextRecord";
    record.size = 16;
    record.declaration = "struct ContextRecord { uint64_t Flags; uint64_t Rsp; };";
    record.kind = TypeKind::structure;
    record.fields = {TypeFieldDescription{"Flags", "uint64_t", 0},
                     TypeFieldDescription{"Rsp", "uint64_t", 8}};
    types.push_back(std::move(record));
    auto values = variable("values", "WordArray", Storage{"stack", array_stack_offset, 32});
    values.isolated = true;
    SymbolDescription global;
    global.address = record_address;
    global.name = "context_record";
    global.kind = SymbolKind::data;
    global.size = 16;
    global.type_name = "ContextRecord";
    global.identity = record_address;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, {}, std::move(types), {},
                                       {std::move(global)}, {{entry, {std::move(values)}}});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "store_array_pointer_bits",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("context_record.Rsp = (uint64_t)values"), std::string::npos)
        << run->result.c_source;
}

/// Keeps an integer read from a one-element global array wrapper scalar in C++ mode.
/// The native C printer renders the sole scalar member as `[0]`; C++ pointer-cast handling must not mistake that
/// lvalue for the array's address and emit an invalid reinterpret_cast from the integer value.
TEST(DecompilerLowPcode, KeepsScalarValueFromSingleElementGlobalArrayWrapperInCppMode) {
    constexpr std::uint64_t entry = 0x40d1;
    constexpr std::uint64_t global_address = 0x24a0;
    AdvancedLowPcodeProgram program{entry};
    const auto loaded_value = advanced_unique(0x1b0, 4);
    program.add(low_pcode::COPY(loaded_value, StorageLocation{"data", global_address, 4}));
    program.add(low_pcode::COPY(advanced_reg(0, 4), loaded_value));
    program.add(low_pcode::RETURN(advanced_reg(0, 4)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("long", 4, TypeKind::signed_integer));
    types.push_back(legacy_type("int4", 4, TypeKind::signed_integer));
    types.push_back(array_type("OneLongCell", "long", 1, 4));
    TypeDescription wrapper;
    wrapper.name = "OneLongState";
    wrapper.size = 4;
    wrapper.declaration = "struct OneLongState { int32 _value[1]; };";
    wrapper.kind = TypeKind::structure;
    wrapper.fields = {TypeFieldDescription{"_value", "OneLongCell", 0}};
    types.push_back(std::move(wrapper));
    SymbolDescription global;
    global.address = global_address;
    global.name = "scalar_array_state";
    global.kind = SymbolKind::data;
    global.size = 4;
    global.type_name = "OneLongState";
    global.identity = global_address;
    auto providers = advanced_metadata(entry, "int4", Storage{"registers", 0, 4}, {}, std::move(types), {},
                                       {std::move(global)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "read_scalar_array_wrapper",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("scalar_array_state._value[0]"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("(OneLongState)"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("(long [1])"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("static_cast"), std::string::npos) << run->result.c_source;
}

/// A native scalar store and read use the sole element, even when its type aliases differ from the ABI types.
TEST(DecompilerLowPcode, StoresScalarInSingleElementGlobalArrayWrapperInCppMode) {
    constexpr std::uint64_t entry = 0x40d5;
    constexpr std::uint64_t address = 0x24a0;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::COPY(StorageLocation{"data", address, 4}, advanced_reg(0x10, 4)));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("long", 4, TypeKind::signed_integer));
    types.push_back(array_type("SingleSample", "long", 1, 4));
    TypeDescription wrapper;
    wrapper.name = "SampleBuffer";
    wrapper.size = 4;
    wrapper.kind = TypeKind::structure;
    wrapper.fields = {TypeFieldDescription{"entries", "SingleSample", 0}};
    types.push_back(std::move(wrapper));
    SymbolDescription global;
    global.address = address;
    global.name = "sample_buffer";
    global.kind = SymbolKind::data;
    global.size = 4;
    global.type_name = "SampleBuffer";
    global.identity = address;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8},
                                       advanced_parameters({{"value", "uint32_t", 0x10, 4}}),
                                       std::move(types), {}, {std::move(global)});
    providers.analysis_options.cpp_features_enabled = true;
    const auto run = run_advanced_low_pcode(entry, std::move(program), "write_sample", std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("sample_buffer.entries[0] ="), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("(SampleBuffer)"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("[1])"), std::string::npos) << run->result.c_source;
}

/// Preserves the declared scalar member type when SUBPIECE extracts a field from a typed aggregate.
TEST(DecompilerLowPcode, PreservesScalarMemberTypeAcrossAggregateSubpieceInCppMode) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x40d3;
    constexpr std::uint64_t callee_entry = 0x40d4;
    AdvancedLowPcodeProgram program{entry};
    const auto record_value = advanced_unique(0x1c0, 8);
    const auto error_code = advanced_unique(0x1c8, 4);
    program.add(low_pcode::LOAD(record_value, advanced_reg(0x10, 8), "data"));
    program.add(low_pcode::SUBPIECE(error_code, record_value, advanced_const(0, 8)));
    program.add(low_pcode::COPY(advanced_reg(0x10, 4), error_code));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", callee_entry, 8U}}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    TypeDescription record;
    record.name = "ErrorRecord";
    record.size = 8;
    record.declaration = "struct ErrorRecord { uint32 error_code; uint32 flags; };";
    record.kind = TypeKind::structure;
    record.fields = {TypeFieldDescription{"error_code", "uint32", 0}, TypeFieldDescription{"flags", "uint32", 4}};
    auto types = advanced_common_types();
    types.push_back(std::move(record));
    types.push_back(pointer_type("ErrorRecord *", "ErrorRecord"));
    const auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                       advanced_parameters({{"error_code", "uint32", 0x10, 4}}));
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "consume_error_code";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8},
                                       advanced_parameters({{"record", "ErrorRecord *", 0x10, 8}}),
                                       std::move(types), {{callee_entry, callee}}, {std::move(callee_symbol)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "aggregate_subpiece_scalar",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("consume_error_code"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast"), std::string::npos) << run->result.c_source;
    const auto subpiece_span = std::ranges::find(spans.spans(), "decompiler.cpp.subpiece_member_type_recovery",
                                                 &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(subpiece_span, spans.spans().end())
        << run->result.c_source << "\n--- High P-Code ---\n" << run->result.high_pcode;
    const auto member_type =
        std::ranges::find(subpiece_span->attributes, "recode.decompiler.subpiece.member_type", &telemetry::Field::key);
    ASSERT_NE(member_type, subpiece_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&member_type->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&member_type->value), "uint32");
}

/// Does not wrap an explicit P-Code pointer-to-integer return conversion a second time in C++ mode.
TEST(DecompilerLowPcode, DoesNotDuplicateExplicitPointerIntegerCastAtReturnInCppMode) {
    constexpr std::uint64_t entry = 0x40c2;
    AdvancedLowPcodeProgram program{entry};
    const auto return_register = advanced_reg(0, 8);
    program.add(low_pcode::operation(PcodeOpcode::cast, return_register, {advanced_reg(0x10, 8)}));
    program.add(low_pcode::RETURN(advanced_reg(0, 8)));

    auto providers = advanced_metadata(entry, "int64_t", Storage{"registers", 0, 8},
                                       advanced_parameters({{"pointer_value", "uint8_t *", 0x10, 8}}),
                                       advanced_common_types());
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "casted_pointer_integer_return",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("return (undefined8)pointer_value;"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("(undefined8)(undefined8)"), std::string::npos)
        << run->result.c_source;
}

/// Emits one conversion when a pointer-valued COPY is returned as an integer.
TEST(DecompilerLowPcode, DoesNotRepeatPointerToIntegerCopyCastAtReturnInCppMode) {
    constexpr std::uint64_t entry = 0x40c4;
    constexpr std::uint64_t global_address = 0x23a0;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::COPY(advanced_reg(0, 8), StorageLocation{"data", global_address, 8}));
    program.add(low_pcode::RETURN(advanced_reg(0, 8)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    SymbolDescription heap;
    heap.address = global_address;
    heap.name = "opaque_heap_handle";
    heap.kind = SymbolKind::data;
    heap.size = 8;
    heap.type_name = "void *";
    heap.identity = global_address;
    auto providers = advanced_metadata(entry, "int64_t", Storage{"registers", 0, 8}, {}, std::move(types), {},
                                       {std::move(heap)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "pointer_integer_copy_return",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    const auto first_cast = run->result.c_source.find("reinterpret_cast<");
    ASSERT_NE(first_cast, std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast<", first_cast + 1), std::string::npos)
        << run->result.c_source;
}

/// Keeps an explicit narrowing pointer-to-integer cast compact in a call argument.
TEST(DecompilerLowPcode, PreservesCompactExplicitNarrowPointerIntegerCastInCppMode) {
    constexpr std::uint64_t entry = 0x4057;
    constexpr std::uint64_t callee_entry = 0x4068;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt, {Storage{"program", callee_entry, 8}}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    const auto caller_parameters = advanced_parameters({{"value", "uint8_t *", 0x10, 8}});
    const auto callee_parameters = advanced_parameters({{"value", "uint32", 0x10, 4}});
    const auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt, callee_parameters);
    std::vector<SymbolDescription> symbols{SymbolDescription{callee_entry, "take_low_pointer_bits", "",
                                                              SymbolKind::function}};
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, caller_parameters,
                                       advanced_common_types(), {{callee_entry, callee}}, std::move(symbols));
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "store_pointer_low_bits", std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("take_low_pointer_bits((uint32)value)"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("static_cast<uint32>"), std::string::npos) << run->result.c_source;
}

/// Preserves direct-call argument order and compact explicit P-Code casts in C++ mode.
TEST(DecompilerLowPcode, PreservesCallArgumentOrderWithCompactExplicitCasts) {
    constexpr std::uint64_t entry = 0x4054;
    constexpr std::uint64_t callee_entry = 0x4064;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt, {Storage{"program", callee_entry, 8}}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(pointer_type("uint16_t *", "uint16_t"));
    const auto caller_parameters = advanced_parameters({{"first", "uint8_t *", 0x10, 8},
                                                         {"second", "uint8_t *", 0x18, 8},
                                                         {"third", "uint8_t *", 0x20, 8},
                                                         {"fourth", "uint8_t *", 0x28, 8}});
    const auto callee_parameters = advanced_parameters({{"first", "uint8_t *", 0x10, 8},
                                                         {"second", "uint16_t *", 0x18, 8},
                                                         {"third", "uint8_t *", 0x20, 8},
                                                         {"fourth", "uint16_t *", 0x28, 8}});
    const auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt, callee_parameters);
    std::vector<SymbolDescription> symbols{SymbolDescription{callee_entry, "typed_pointer_call", "", SymbolKind::function}};
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, caller_parameters,
                                       std::move(types), {{callee_entry, callee}}, std::move(symbols));
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "call_order_with_casts", std::move(providers));
    ASSERT_TRUE(run.has_value());
    const std::regex ordered_call{
        R"(typed_pointer_call\s*\(\s*first\s*,\s*\(uint16_t \*\)second\s*,\s*third\s*,\s*\(uint16_t \*\)fourth\s*\))"};
    EXPECT_TRUE(std::regex_search(run->result.c_source, ordered_call)) << run->result.c_source;
}

/// Applies a native cast after a structure's pointer array field decays to an incompatible pointer return type.
TEST(DecompilerLowPcode, EmitsStaticCastForArrayDecayToIncompatiblePointerReturnInCppMode) {
    constexpr std::uint64_t entry = 0x405e;
    AdvancedLowPcodeProgram program{entry};
    const auto field_address = advanced_unique(0x130, 8);
    const Storage return_register{"registers", 0, 8};
    const Storage holder_parameter{"registers", 0x10, 8};
    program.add(low_pcode::PTRSUB(field_address, holder_parameter, advanced_const(0, 8)));
    program.add(low_pcode::COPY(return_register, field_address));
    program.add(low_pcode::RETURN(return_register));

    auto types = advanced_common_types();
    types.push_back(array_type("uint8_pointer_array7", "uint8_t *", 7, 8));
    TypeDescription holder;
    holder.name = "PointerArrayHolder";
    holder.size = 56;
    holder.declaration = "struct PointerArrayHolder { uint8_t *items[7]; };";
    holder.kind = TypeKind::structure;
    holder.fields = {TypeFieldDescription{"items", "uint8_pointer_array7", 0}};
    types.push_back(std::move(holder));
    types.push_back(pointer_type("PointerArrayHolder *", "PointerArrayHolder"));
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    types.push_back(pointer_type("void **", "void *"));
    const auto parameters = advanced_parameters({{"holder", "PointerArrayHolder *", 0x10, 8}});
    auto providers = advanced_metadata(entry, "void **", return_register, parameters, std::move(types));
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "array_decay_pointer_field_return",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find(
                  "return static_cast<void **>(static_cast<void *>(holder->items));"),
              std::string::npos)
        << run->result.c_source;
}

/// Applies a native cast when an array field decays to an incompatible direct-call pointer parameter.
TEST(DecompilerLowPcode, EmitsStaticCastForArrayDecayToIncompatibleCallArgumentInCppMode) {
    constexpr std::uint64_t entry = 0x405d;
    constexpr std::uint64_t callee_entry = 0x406d;
    AdvancedLowPcodeProgram program{entry};
    const auto field_address = advanced_unique(0x140, 8);
    program.add(low_pcode::PTRSUB(field_address, advanced_reg(0x18, 8), advanced_const(0, 8)));
    program.add(low_pcode::COPY(advanced_reg(0x10, 8), field_address));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt, {Storage{"program", callee_entry, 8U}}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(array_type("uint8_pointer_array7", "uint8_t *", 7, 8));
    TypeDescription holder;
    holder.name = "PointerArrayHolder";
    holder.size = 56;
    holder.declaration = "struct PointerArrayHolder { uint8_t *items[7]; };";
    holder.kind = TypeKind::structure;
    holder.fields = {TypeFieldDescription{"items", "uint8_pointer_array7", 0}};
    types.push_back(std::move(holder));
    types.push_back(pointer_type("PointerArrayHolder *", "PointerArrayHolder"));
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    types.push_back(pointer_type("void **", "void *"));

    const auto caller_parameters = advanced_parameters({{"holder", "PointerArrayHolder *", 0x18, 8}});
    const auto callee_parameters = advanced_parameters({{"values", "void **", 0x10, 8}});
    const auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt, callee_parameters);
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "consume_pointer_array";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, caller_parameters,
                                       std::move(types), {{callee_entry, callee}}, {std::move(callee_symbol)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "array_decay_pointer_field_call",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find(
                  "consume_pointer_array(static_cast<void **>(static_cast<void *>(holder->items)))"),
              std::string::npos)
        << run->result.c_source;
}

/// Recovers the declared array field when HighType propagation widens an offset-zero call argument.
TEST(DecompilerLowPcode, EmitsStaticCastForWidenedZeroOffsetArrayFieldCallArgumentInCppMode) {
    constexpr std::uint64_t entry = 0x405e;
    constexpr std::uint64_t callee_entry = 0x406e;
    AdvancedLowPcodeProgram program{entry};
    const auto field_address = advanced_unique(0x148, 8);
    program.add(low_pcode::PTRSUB(field_address, advanced_reg(0x18, 8), advanced_const(0, 8)));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", callee_entry, 8U}, field_address}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(array_type("uint8_pointer_array7", "uint8_t *", 7, 8));
    TypeDescription holder;
    holder.name = "PointerArrayHolder";
    holder.size = 56;
    holder.declaration = "struct PointerArrayHolder { uint8_t *items[7]; };";
    holder.kind = TypeKind::structure;
    holder.fields = {TypeFieldDescription{"items", "uint8_pointer_array7", 0}};
    types.push_back(std::move(holder));
    types.push_back(pointer_type("PointerArrayHolder *", "PointerArrayHolder"));
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    types.push_back(pointer_type("void **", "void *"));

    const auto caller_parameters = advanced_parameters({{"holder", "PointerArrayHolder *", 0x18, 8}});
    const auto callee_parameters = advanced_parameters({{"values", "void **", 0x10, 8}});
    const auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt, callee_parameters);
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "consume_pointer_array";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, caller_parameters,
                                       std::move(types), {{callee_entry, callee}}, {std::move(callee_symbol)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "widened_zero_offset_array_field_call",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find(
                  "consume_pointer_array(static_cast<void **>(static_cast<void *>(holder->items))"),
              std::string::npos)
        << run->result.c_source;
}

/// Keeps explicit scalar and pointer casts compact when one loaded scalar member feeds both ABI consumers.
TEST(DecompilerLowPcode, PreservesExplicitMixedUseCastsForScalarAggregateFieldInCppMode) {
    constexpr std::uint64_t entry = 0x40b4;
    constexpr std::uint64_t callee_entry = 0x40c4;
    constexpr std::uint64_t pointer_callee_entry = 0x40c5;
    constexpr std::uint64_t mutation_callee_entry = 0x40c8;
    AdvancedLowPcodeProgram program{entry};
    const auto field_address = advanced_unique(0x1a0, 8);
    const auto field_value = advanced_unique(0x1a8, 8);
    program.add(low_pcode::PTRSUB(field_address, advanced_reg(0x18, 8), advanced_const(8, 8)));
    program.add(low_pcode::LOAD(field_value, field_address, "data"));
    program.add(low_pcode::COPY(advanced_reg(0x10, 8), advanced_reg(0x18, 8)));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", mutation_callee_entry, 8U}}));
    program.add(low_pcode::COPY(advanced_reg(0x10, 8), field_value));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt, {Storage{"program", callee_entry, 8U}}));
    program.add(low_pcode::COPY(advanced_reg(0x10, 8), field_value));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", pointer_callee_entry, 8U}}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    TypeDescription holder;
    holder.name = "ScalarFieldHolder";
    holder.size = 16;
    holder.declaration = "struct ScalarFieldHolder { uint64_t padding; uint64_t value; };";
    holder.kind = TypeKind::structure;
    holder.fields = {TypeFieldDescription{"padding", "uint64_t", 0},
                     TypeFieldDescription{"value", "uint64_t", 8}};
    auto types = advanced_common_types();
    types.push_back(std::move(holder));
    types.push_back(pointer_type("ScalarFieldHolder *", "ScalarFieldHolder"));
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    const auto caller_parameters = advanced_parameters({{"holder", "ScalarFieldHolder *", 0x18, 8}});
    const auto callee_parameters = advanced_parameters({{"value", "uint64_t", 0x10, 8}});
    const auto pointer_callee_parameters = advanced_parameters({{"value", "void *", 0x10, 8}});
    const auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt, callee_parameters);
    const auto pointer_callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                               pointer_callee_parameters);
    const auto mutation_callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                                pointer_callee_parameters);
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "consume_scalar";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    SymbolDescription pointer_callee_symbol;
    pointer_callee_symbol.address = pointer_callee_entry;
    pointer_callee_symbol.name = "consume_pointer";
    pointer_callee_symbol.kind = SymbolKind::function;
    pointer_callee_symbol.identity = pointer_callee_entry;
    SymbolDescription mutation_callee_symbol;
    mutation_callee_symbol.address = mutation_callee_entry;
    mutation_callee_symbol.name = "touch_storage";
    mutation_callee_symbol.kind = SymbolKind::function;
    mutation_callee_symbol.identity = mutation_callee_entry;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, caller_parameters,
                                       std::move(types), {{callee_entry, callee},
                                                          {pointer_callee_entry, pointer_callee},
                                                          {mutation_callee_entry, mutation_callee}},
                                       {std::move(callee_symbol), std::move(pointer_callee_symbol),
                                        std::move(mutation_callee_symbol)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "scalar_aggregate_field_call",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("value = (void *)holder->value;"), std::string::npos)
        << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("consume_scalar((uint64_t)value);"), std::string::npos)
        << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("consume_pointer(value);"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast<uint64_t>"), std::string::npos)
        << run->result.c_source;
}

/// Recovers a scalar nested inside a stack array when HighType propagation widens its call-facing value type.
TEST(DecompilerLowPcode, RecoversNestedStackScalarTypeForMixedCallConsumersInCppMode) {
    constexpr std::uint64_t entry = 0x40b5;
    constexpr std::uint64_t scalar_callee_entry = 0x40c6;
    constexpr std::uint64_t pointer_callee_entry = 0x40c7;
    constexpr std::uint64_t stack_offset = static_cast<std::uint64_t>(-0x20);
    AdvancedLowPcodeProgram program{entry};
    const auto object_address = advanced_unique(0x1b0, 8);
    const auto object_value = advanced_unique(0x1b8, 8);
    const auto scalar_value = advanced_unique(0x1c0, 8);
    program.add(low_pcode::INT_ADD(object_address, advanced_reg(8), advanced_const(stack_offset)));
    program.add(low_pcode::LOAD(object_value, object_address, "data"));
    program.add(low_pcode::SUBPIECE(scalar_value, object_value, advanced_const(0)));
    program.add(low_pcode::COPY(advanced_reg(0x10, 8), scalar_value));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", scalar_callee_entry, 8U}}));
    program.add(low_pcode::COPY(advanced_reg(0x10, 8), scalar_value));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", pointer_callee_entry, 8U}}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    TypeDescription nested;
    nested.name = "NestedScalar";
    nested.size = 8;
    nested.declaration = "struct NestedScalar { uint64_t value; };";
    nested.kind = TypeKind::structure;
    nested.fields = {TypeFieldDescription{"value", "uint64_t", 0}};
    TypeDescription holder;
    holder.name = "NestedScalarHolder";
    holder.size = 8;
    holder.declaration = "struct NestedScalarHolder { NestedScalar inner; };";
    holder.kind = TypeKind::structure;
    holder.fields = {TypeFieldDescription{"inner", "NestedScalar", 0}};
    auto types = advanced_common_types();
    types.push_back(std::move(nested));
    types.push_back(std::move(holder));
    types.push_back(array_type("NestedScalarHolderArray2", "NestedScalarHolder", 2, 8));
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    const auto scalar_callee_parameters = advanced_parameters({{"value", "uint64_t", 0x10, 8}});
    const auto pointer_callee_parameters = advanced_parameters({{"value", "void *", 0x10, 8}});
    const auto scalar_callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                              scalar_callee_parameters);
    const auto pointer_callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                               pointer_callee_parameters);
    SymbolDescription scalar_symbol;
    scalar_symbol.address = scalar_callee_entry;
    scalar_symbol.name = "consume_scalar";
    scalar_symbol.kind = SymbolKind::function;
    scalar_symbol.identity = scalar_callee_entry;
    SymbolDescription pointer_symbol;
    pointer_symbol.address = pointer_callee_entry;
    pointer_symbol.name = "consume_pointer";
    pointer_symbol.kind = SymbolKind::function;
    pointer_symbol.identity = pointer_callee_entry;
    auto local = variable("nested_values", "NestedScalarHolderArray2", Storage{"stack", stack_offset, 16});
    local.isolated = true;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, {}, std::move(types),
                                       {{scalar_callee_entry, scalar_callee},
                                        {pointer_callee_entry, pointer_callee}},
                                       {std::move(scalar_symbol), std::move(pointer_symbol)},
                                       {{entry, {std::move(local)}}});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "nested_stack_scalar_mixed_calls",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("consume_scalar("), std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find(".inner.value"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast<uint64_t>"), std::string::npos)
        << run->result.c_source;
}

/// Casts a void-pointer call result before returning it as a typed object pointer in C++ mode.
TEST(DecompilerLowPcode, EmitsStaticCastForIncompatibleObjectPointerCallResultInCppMode) {
    constexpr std::uint64_t entry = 0x405f;
    constexpr std::uint64_t callee_entry = 0x406f;
    AdvancedLowPcodeProgram program{entry};
    const Storage return_register{"registers", 0, 8};
    program.add(low_pcode::operation(PcodeOpcode::call, return_register,
                                     {Storage{"program", callee_entry, 8}}));
    program.add(low_pcode::RETURN(return_register));

    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    types.push_back(pointer_type("uint8_t **", "uint8_t *"));
    const auto callee = make_prototype("generic_lowpcode_cc", "void *", return_register, {});
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "create_opaque_pointer";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto providers = advanced_metadata(entry, "uint8_t **", return_register, {}, std::move(types),
                                       {{callee_entry, callee}}, {std::move(callee_symbol)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "pointer_call_result_cast",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("return static_cast<uint8_t **>(pvVar1);"), std::string::npos)
        << run->result.c_source;
}

/// Routes a required cast between unrelated object-pointer depths through void* in C++ mode.
TEST(DecompilerLowPcode, CastsBetweenUnrelatedNestedObjectPointersThroughVoidInCppMode) {
    constexpr std::uint64_t entry = 0x40d1;
    AdvancedLowPcodeProgram program{entry};
    const Storage parameter_register{"registers", 0x10, 8};
    const Storage return_register{"registers", 0, 8};
    program.add(low_pcode::COPY(return_register, parameter_register));
    program.add(low_pcode::RETURN(return_register));

    auto types = advanced_common_types();
    types.push_back(pointer_type("int8_t *", "int8_t"));
    types.push_back(pointer_type("int8_t **", "int8_t *"));
    types.push_back(pointer_type("uint8_t *", "uint8_t"));
    types.push_back(pointer_type("uint8_t **", "uint8_t *"));
    auto providers = advanced_metadata(entry, "uint8_t **", return_register,
                                       advanced_parameters({{"source", "int8_t **", 0x10, 8}}),
                                       std::move(types));
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "nested_object_pointer_conversion",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find(
                  "return static_cast<uint8_t **>(static_cast<void *>(source));"),
              std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("source[0]"), std::string::npos) << run->result.c_source;
}

/// Casts a recovered pointer-to-function-pointer call result when its callback signature differs at the C++ type level.
TEST(DecompilerLowPcode, CastsPointerToFunctionPointerCallResultInCppMode) {
    constexpr std::uint64_t entry = 0x40d3U;
    constexpr std::uint64_t callee_entry = 0x40e3U;
    AdvancedLowPcodeProgram program{entry};
    const Storage return_register{"registers", 0U, 8U};
    program.add(low_pcode::operation(PcodeOpcode::call, return_register,
                                     {Storage{"program", callee_entry, 8U}}));
    program.add(low_pcode::RETURN(return_register));

    TypeDescription mutable_callback;
    mutable_callback.name = "MutableCallback";
    mutable_callback.size = 1U;
    mutable_callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription mutable_signature;
    mutable_signature.return_type = "void";
    mutable_signature.calling_convention = "generic_lowpcode_cc";
    mutable_signature.parameters = {{"text", "uint16_t *"}};
    mutable_callback.function_signature = std::move(mutable_signature);

    TypeDescription signed_callback;
    signed_callback.name = "SignedCallback";
    signed_callback.size = 1U;
    signed_callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription signed_signature;
    signed_signature.return_type = "void";
    signed_signature.calling_convention = "generic_lowpcode_cc";
    signed_signature.parameters = {{"text", "int8_t *"}};
    signed_callback.function_signature = std::move(signed_signature);

    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1U, TypeKind::void_type));
    types.push_back(pointer_type("uint16_t *", "uint16_t"));
    types.push_back(pointer_type("int8_t *", "int8_t"));
    types.push_back(std::move(mutable_callback));
    types.push_back(std::move(signed_callback));
    types.push_back(pointer_type("MutableCallback *", "MutableCallback"));
    types.push_back(pointer_type("MutableCallback **", "MutableCallback *"));
    types.push_back(pointer_type("SignedCallback *", "SignedCallback"));
    types.push_back(pointer_type("SignedCallback **", "SignedCallback *"));
    const auto callee = make_prototype("generic_lowpcode_cc", "MutableCallback **", return_register, {});
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "get_callback_slot";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto providers = advanced_metadata(entry, "SignedCallback **", return_register, {}, std::move(types),
                                       {{callee_entry, callee}}, {std::move(callee_symbol)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "callback_slot_call_result",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("ppMVar1 = get_callback_slot();"), std::string::npos)
        << run->result.c_source;
    EXPECT_NE(run->result.c_source.find(
                  "return static_cast<SignedCallback **>(static_cast<void *>(ppMVar1));"),
              std::string::npos)
        << run->result.c_source;
}

/// Keeps an explicit conversion when an array of pointers decays to a differently typed pointer-to-pointer.
TEST(DecompilerLowPcode, CastsIncompatiblePointerArrayDecayInCppMode) {
    constexpr std::uint64_t entry = 0x40d2;
    AdvancedLowPcodeProgram program{entry};
    const Storage parameter_register{"registers", 0x10, 8};
    const Storage return_register{"registers", 0, 8};
    program.add(low_pcode::COPY(return_register, parameter_register));
    program.add(low_pcode::RETURN(return_register));

    auto types = advanced_common_types();
    types.push_back(pointer_type("int8_t *", "int8_t"));
    types.push_back(pointer_type("int8_t **", "int8_t *"));
    types.push_back(array_type("int8_t_pointer_array", "int8_t *", 6, 8));
    types.push_back(pointer_type("uint8_t *", "uint8_t"));
    types.push_back(pointer_type("uint8_t **", "uint8_t *"));
    auto providers = advanced_metadata(entry, "uint8_t **", return_register,
                                       advanced_parameters({{"source", "int8_t_pointer_array", 0x10, 8}}),
                                       std::move(types));
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "pointer_array_decay_conversion",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find(
                  "return static_cast<uint8_t **>(static_cast<void *>(source[0]));"),
              std::string::npos)
        << run->result.c_source;
}

/// Uses the declared global type when a direct call result is assigned to a global pointer in C++ mode.
TEST(DecompilerLowPcode, EmitsStaticCastForOpaqueCallResultAssignedToGlobalPointerInCppMode) {
    constexpr std::uint64_t entry = 0x4060;
    constexpr std::uint64_t callee_entry = 0x4070;
    constexpr std::uint64_t global_address = 0x2080;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::operation(PcodeOpcode::call, advanced_reg(0, 8),
                                     {Storage{"program", callee_entry, 8U}}));
    program.add(low_pcode::STORE(advanced_const(global_address, 8), advanced_reg(0, 8), "data"));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    types.push_back(pointer_type("uint8_t **", "uint8_t *"));
    const auto callee = make_prototype("generic_lowpcode_cc", "void *", std::nullopt, {});
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "create_opaque_pointer";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    SymbolDescription global_symbol;
    global_symbol.address = global_address;
    global_symbol.name = "typed_global";
    global_symbol.kind = SymbolKind::data;
    global_symbol.size = 8;
    global_symbol.type_name = "uint8_t **";
    global_symbol.identity = global_address;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8}, {}, std::move(types),
                                       {{callee_entry, callee}},
                                       {std::move(callee_symbol), std::move(global_symbol)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "global_pointer_call_result_cast",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("typed_global = static_cast<uint8_t **>("), std::string::npos)
        << run->result.c_source;
}

TEST(DecompilerLowPcode, RoutesUnrelatedCallResultToGlobalThroughVoidPointer) {
    constexpr std::uint64_t entry = 0x4180;
    constexpr std::uint64_t callee_entry = 0x4190;
    constexpr std::uint64_t global_address = 0x2120;
    const Storage result{"registers", 0, 8};
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::operation(PcodeOpcode::call, result, {Storage{"program", callee_entry, 8U}}));
    program.add(low_pcode::STORE(advanced_const(global_address, 8), result, "data"));
    program.add(low_pcode::RETURN(advanced_const(0)));
    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("int8_t *", "int8_t"));
    types.push_back(pointer_type("uint8_t **", "uint8_t *"));
    const auto callee = make_prototype("generic_lowpcode_cc", "int8_t *", std::nullopt, {});
    SymbolDescription function_symbol;
    function_symbol.address = function_symbol.identity = callee_entry;
    function_symbol.name = "get_bytes";
    function_symbol.kind = SymbolKind::function;
    SymbolDescription global;
    global.address = global.identity = global_address;
    global.name = "typed_global";
    global.kind = SymbolKind::data;
    global.size = 8;
    global.type_name = "uint8_t **";
    auto providers = advanced_metadata(entry, "void", result, {}, std::move(types), {{callee_entry, callee}},
                                       {std::move(function_symbol), std::move(global)});
    providers.analysis_options.cpp_features_enabled = true;
    const auto run = run_advanced_low_pcode(entry, std::move(program), "unrelated_call_result", std::move(providers));
    ASSERT_TRUE(run.has_value());
    const auto& source = run->result.c_source;
    EXPECT_TRUE(source.contains("typed_global = static_cast<uint8_t **>(static_cast<void *>(") ||
                source.contains("typed_global = (uint8_t **)get_bytes();")) << source;
    EXPECT_FALSE(source.contains("typed_global = static_cast<uint8_t **>(get_bytes());")) << source;
}

TEST(DecompilerLowPcode, EmitsTypedNullForFixedPrototypeCallInCppMode) {
    constexpr std::uint64_t entry = 0x4140;
    constexpr std::uint64_t callee_entry = 0x4150;
    const Storage result{"registers", 0, 4};
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::COPY(advanced_reg(0x10, 8), advanced_const(0, 8)));
    program.add(low_pcode::operation(PcodeOpcode::call, result, {Storage{"program", callee_entry, 8U}}));
    program.add(low_pcode::RETURN(result));
    auto types = advanced_common_types();
    types.push_back(pointer_type("int8_t *", "int8_t"));
    const auto callee = make_prototype("generic_lowpcode_cc", "int32_t", result,
                                     advanced_parameters({{"value", "int8_t *", 0x10, 8}}));
    SymbolDescription symbol;
    symbol.address = callee_entry;
    symbol.identity = callee_entry;
    symbol.kind = SymbolKind::function;
    symbol.name = "select_value";
    auto providers = advanced_metadata(entry, "int32_t", result, {}, std::move(types),
                                       {{callee_entry, callee}}, {std::move(symbol)});
    providers.analysis_options.cpp_features_enabled = true;
    const auto run = run_advanced_low_pcode(entry, std::move(program), "typed_null_call", std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("select_value(static_cast<int8_t *>(nullptr))"), std::string::npos)
        << run->result.c_source;
}

/// Distinguishes a proven guarded return from an incidental call-register value by leaving the root type unlocked.
TEST(DecompilerLowPcode, RecoversTypedCallResultForwardedByGuardedReturn) {
    constexpr std::uint64_t entry = 0x4180;
    constexpr std::uint64_t callee_entry = 0x4190;
    constexpr std::uint64_t failure_entry = 0x41a0;
    const auto run = [&](bool cpp_mode, bool guard_checks_result) {
        AdvancedLowPcodeProgram program{entry};
        const Storage result{"registers", 0, 8};
        const auto condition = advanced_unique(0xd8, 1);
        const auto unrelated_input = advanced_reg(0x10, 8);
        program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                         {Storage{"program", callee_entry, 8U}}));
        program.add(low_pcode::INT_EQUAL(condition, guard_checks_result ? result : unrelated_input,
                                         advanced_const(0, 8)));
        program.cbranch("failure", condition);
        program.add(low_pcode::RETURN(advanced_const(0, 8)));
        program.label("failure");
        program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                         {Storage{"program", failure_entry, 8U}}));
        program.add(low_pcode::RETURN(advanced_const(0, 8)));

        const auto root = make_prototype("generic_lowpcode_cc", "undefined8", std::nullopt,
            guard_checks_result ? std::vector<PrototypeParameterDescription>{}
                                : advanced_parameters({{"flag", "uint64_t", 0x10, 8}}));
        const auto callee = make_prototype("generic_lowpcode_cc", "uint8_t *", result, {});
        auto failure = make_prototype("generic_lowpcode_cc", "void", std::nullopt, {});
        failure.no_return = true;
        SymbolDescription callee_symbol;
        callee_symbol.address = callee_entry;
        callee_symbol.identity = callee_entry;
        callee_symbol.kind = SymbolKind::function;
        callee_symbol.name = "get_buffer";
        auto failure_symbol = callee_symbol;
        failure_symbol.address = failure_entry;
        failure_symbol.identity = failure_entry;
        failure_symbol.name = "fail";
        auto types = advanced_common_types();
        types.push_back(legacy_type("undefined8", 8, TypeKind::unknown));
        types.push_back(pointer_type("uint8_t *", "uint8_t"));
        auto providers = make_metadata({callee_symbol, failure_symbol}, std::move(types),
                                       {{entry, root}, {callee_entry, callee}, {failure_entry, failure}}, {});
        providers.analysis_options.cpp_features_enabled = cpp_mode;
        return run_advanced_low_pcode(entry, std::move(program), "checked_buffer", std::move(providers));
    };
    const auto cpp = run(true, true);
    ASSERT_TRUE(cpp.has_value());
    EXPECT_TRUE(cpp->result.c_source.contains("return ")) << cpp->result.c_source;
    EXPECT_FALSE(cpp->result.c_source.contains("return;")) << cpp->result.c_source;
    ASSERT_TRUE(cpp->result.recovered_prototype.return_storage);
    EXPECT_EQ(cpp->result.recovered_prototype.return_storage->offset, 0U);

    for (const auto& unchanged : {run(false, true), run(true, false)}) {
        ASSERT_TRUE(unchanged.has_value());
        EXPECT_TRUE(unchanged->result.c_source.contains("return;")) << unchanged->result.c_source;
    }
}

TEST(DecompilerLowPcode, LowersSquareRootOpcodeToQualifiedHelperOnlyInCppMode) {
    for (const bool cpp : {false, true}) {
        constexpr std::uint64_t entry = 0x4160;
        const Storage input{"registers", 0x10, 8};
        const Storage output{"registers", 0, 8};
        AdvancedLowPcodeProgram program{entry};
        program.add(low_pcode::FLOAT_SQRT(output, input));
        program.add(low_pcode::RETURN(output));
        auto types = advanced_common_types();
        types.push_back(legacy_type("double", 8, TypeKind::floating_point));
        auto providers = advanced_metadata(entry, "double", output,
                                           advanced_parameters({{"value", "double", 0x10, 8}}), std::move(types));
        providers.analysis_options.cpp_features_enabled = cpp;
        const auto run = run_advanced_low_pcode(entry, std::move(program), "square_root", std::move(providers));
        ASSERT_TRUE(run.has_value());
        EXPECT_NE(run->result.c_source.find(cpp ? "::re::sqrt(" : "SQRT("), std::string::npos)
            << run->result.c_source;
    }
}

TEST(DecompilerLowPcode, EmitsScopedConstantFromRecoveredEnumInCppMode) {
    constexpr std::uint64_t entry = 0x4170;
    const Storage output{"registers", 0, 1};
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::INT_EQUAL(output, advanced_reg(0x10, 4), advanced_const(2, 4)));
    program.add(low_pcode::RETURN(output));
    auto types = advanced_common_types();
    auto mode = legacy_type("lighting::Mode", 4, TypeKind::enumeration);
    mode.enum_values.push_back({"uninitialized", 2});
    types.push_back(std::move(mode));
    auto providers = advanced_metadata(entry, "bool", output,
        advanced_parameters({{"mode", "lighting::Mode", 0x10, 4}}), std::move(types));
    providers.analysis_options.cpp_features_enabled = true;
    const auto run = run_advanced_low_pcode(entry, std::move(program), "read_mode", std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("lighting::Mode::uninitialized"), std::string::npos)
        << run->result.c_source;
}

/// Keeps the direct call and its compact C cast when the decompiler supplies a receiver conversion.
TEST(DecompilerLowPcode, KeepsDirectCallAndCompactReceiverConversionInCppMode) {
    constexpr std::uint64_t entry = 0x40a3;
    constexpr std::uint64_t callee_entry = 0x40b3;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                    {Storage{"program", callee_entry, 8U}}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    TypeDescription base;
    base.name = "Asset";
    base.size = 8;
    base.declaration = "struct Asset { uint64_t vtable; };";
    base.kind = TypeKind::structure;
    base.fields = {TypeFieldDescription{"vtable", "uint64_t", 0}};
    TypeDescription derived;
    derived.name = "ScriptAsset";
    derived.size = 16;
    derived.declaration = "struct ScriptAsset { uint64_t vtable; uint64_t payload; };";
    derived.kind = TypeKind::structure;
    derived.fields = {TypeFieldDescription{"vtable", "uint64_t", 0},
                      TypeFieldDescription{"payload", "uint64_t", 8}};
    auto types = advanced_common_types();
    types.push_back(std::move(base));
    types.push_back(std::move(derived));
    types.push_back(pointer_type("Asset *", "Asset"));
    types.push_back(pointer_type("ScriptAsset *", "ScriptAsset"));

    PrototypeParameterDescription caller_this{"this", "ScriptAsset *", Storage{"registers", 0x10, 8}};
    caller_this.this_pointer = true;
    PrototypeParameterDescription callee_this{"this", "Asset *", Storage{"registers", 0x10, 8}};
    callee_this.this_pointer = true;
    auto callee = make_prototype("__thiscall", "void", std::nullopt, {std::move(callee_this)});
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "_Asset";
    callee_symbol.namespace_name = "engine::Asset";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0, 8},
                                       {std::move(caller_this)}, std::move(types),
                                       {{callee_entry, std::move(callee)}}, {std::move(callee_symbol)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "script_asset_direct_destructor_call",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("engine::Asset::_Asset((Asset *)this);"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("static_cast<Asset *>"), std::string::npos) << run->result.c_source;
}

/// Verifies that a user-selected stack-structure type controls native C member selection.
/// The Low P-Code loads one complete stack aggregate, extracts both adjacent fields, and returns their sum. Type
/// metadata locks the stack object to `Ped`; the C assertion and complete report protect behavior that must occur
/// before the printer, rather than merely changing the declaration text afterward.
TEST(DecompilerLowPcode, AppliesStructureTypeToStackLocal) {
    constexpr std::uint64_t entry = 0x4050;
    constexpr std::uint64_t ped_stack_offset = static_cast<std::uint64_t>(-0x20);
    AdvancedLowPcodeProgram program{entry};
    const auto ped_address = advanced_unique(0x100, 8);
    const auto ped_value = advanced_unique(0x108, 8);
    const auto health_value = advanced_unique(0x110, 4);
    const auto ammo_value = advanced_unique(0x118, 4);
    const auto fields_sum = advanced_unique(0x120, 4);
    // The full-width stack access lets the isolated HighSymbol type reach both SUBPIECE windows before C printing.
    program.add(low_pcode::INT_ADD(ped_address, advanced_reg(8), advanced_const(ped_stack_offset)));
    program.add(low_pcode::LOAD(ped_value, ped_address, "data"));
    program.add(low_pcode::SUBPIECE(health_value, ped_value, advanced_const(0)));
    program.add(low_pcode::SUBPIECE(ammo_value, ped_value, advanced_const(4)));
    program.add(low_pcode::INT_ADD(fields_sum, health_value, ammo_value));
    program.add(low_pcode::COPY(advanced_reg(0, 4), fields_sum));
    program.add(low_pcode::RETURN(advanced_const(0)));

    TypeDescription ped_type;
    ped_type.name = "Ped";
    ped_type.size = 8;
    ped_type.declaration = "struct Ped { uint32 health; uint32 ammo; };";
    ped_type.kind = TypeKind::structure;
    ped_type.fields = {TypeFieldDescription{"health", "uint32", 0},
                       TypeFieldDescription{"ammo", "uint32", 4}};
    auto types = advanced_common_types();
    types.push_back(std::move(ped_type));
    auto ped_local = variable("ped", "Ped", Storage{"stack", ped_stack_offset, 8});
    // This direct provider record represents an explicit type choice, so it opts into the forced mapping used by RPC
    // edits.
    ped_local.isolated = true;
    auto providers = advanced_metadata(
        entry, "uint32", Storage{"registers", 0, 4}, {}, std::move(types), {}, {},
        {{entry, {std::move(ped_local)}}});
    const auto run = run_advanced_low_pcode(entry, std::move(program), "typed_stack_ped", std::move(providers));
    ASSERT_TRUE(run.has_value());
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeTypedStackStructureLocal", "typed_stack_ped",
                                     "A provider-assigned stack structure type selects both named fields in C output.",
                                     {"ped.health", "ped.ammo"});
}

/// Preserves a typed stack aggregate member as a scalar instead of reinterpreting the whole stack object as an array.
TEST(DecompilerLowPcode, KeepsTypedStackAggregateMemberScalarAtCallBoundaryInCppMode) {
    constexpr std::uint64_t entry = 0x4051;
    constexpr std::uint64_t callee_entry = 0x4151;
    constexpr std::uint64_t record_stack_offset = static_cast<std::uint64_t>(-0x30);
    AdvancedLowPcodeProgram program{entry};
    const auto record_address = advanced_unique(0x130, 8);
    const auto field_address = advanced_unique(0x138, 8);
    const auto field_value = advanced_unique(0x140, 4);
    program.add(low_pcode::INT_ADD(record_address, advanced_reg(8, 8), advanced_const(record_stack_offset, 8)));
    program.add(low_pcode::PTRSUB(field_address, record_address, advanced_const(0, 8)));
    program.add(low_pcode::LOAD(field_value, field_address, "data"));
    program.add(low_pcode::operation(PcodeOpcode::call, std::nullopt,
                                     {Storage{"program", callee_entry, 8}, field_value}));
    program.add(low_pcode::RETURN(advanced_const(0, 8)));

    TypeDescription record_type;
    record_type.name = "WriteResult";
    record_type.size = 12;
    record_type.declaration = "struct WriteResult { uint32 error_code; uint32 char_count; uint32 lf_count; };";
    record_type.kind = TypeKind::structure;
    record_type.fields = {TypeFieldDescription{"error_code", "uint32", 0},
                          TypeFieldDescription{"char_count", "uint32", 4},
                          TypeFieldDescription{"lf_count", "uint32", 8}};
    auto types = advanced_common_types();
    types.push_back(std::move(record_type));
    auto record = variable("result", "WriteResult", Storage{"stack", record_stack_offset, 12});
    record.isolated = true;

    auto callee = make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                 {parameter("error_code", "uint32", Storage{"registers", 0x10, 4})});
    SymbolDescription callee_symbol;
    callee_symbol.address = callee_entry;
    callee_symbol.name = "consume_error";
    callee_symbol.kind = SymbolKind::function;
    callee_symbol.identity = callee_entry;
    auto providers = advanced_metadata(entry, "uint64_t", Storage{"registers", 0, 8}, {}, std::move(types),
                                       {{callee_entry, std::move(callee)}}, {std::move(callee_symbol)},
                                       {{entry, {std::move(record)}}});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "typed_stack_member_call",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("consume_error(result.error_code,"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast<uint8>(result.error_code)"), std::string::npos)
        << run->result.c_source;
}

/// Verifies a stack array's complete provider type reaches indirect element stores before type propagation runs.
/// The base pointer and index are derived in Low P-Code, so no whole-array input Varnode exists for a size-based
/// recommendation; the mapped array symbol must instead supply its signed element type to the native STORE printer.
TEST(DecompilerLowPcode, AppliesArrayElementTypeToIndexedStackStoreWithoutFirstUse) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x4054;
    constexpr std::uint64_t array_stack_offset = static_cast<std::uint64_t>(-0x40);
    AdvancedLowPcodeProgram program{entry};
    const auto array_address = advanced_unique(0x180, 8);
    const auto element_offset = advanced_unique(0x188, 8);
    const auto element_address = advanced_unique(0x190, 8);
    const auto loaded_value = advanced_unique(0x198, 8);

    // Reconstruct the common indexed-array address shape: frame base plus scaled index, then indirect memory access.
    program.add(low_pcode::INT_ADD(array_address, advanced_reg(8), advanced_const(array_stack_offset)));
    program.add(low_pcode::INT_MULT(element_offset, advanced_reg(0x18), advanced_const(8)));
    program.add(low_pcode::INT_ADD(element_address, array_address, element_offset));
    program.add(low_pcode::STORE(element_address, advanced_reg(0x10), "data"));
    program.add(low_pcode::LOAD(loaded_value, element_address, "data"));
    program.add(low_pcode::COPY(advanced_reg(0, 8), loaded_value));
    program.add(low_pcode::RETURN(advanced_const(0)));

    TypeDescription signed_word_array;
    signed_word_array.name = "SignedWordArray2";
    signed_word_array.size = 16;
    signed_word_array.kind = TypeKind::array;
    signed_word_array.element_type = "int64_t";
    signed_word_array.element_count = 2;
    auto types = advanced_common_types();
    types.push_back(std::move(signed_word_array));
    auto items = variable("items", "SignedWordArray2", Storage{"stack", array_stack_offset, 16});
    // The selected array type must be present as a mapped HighSymbol before indirect element accesses are typed.
    items.isolated = true;
    auto providers = advanced_metadata(
        entry, "uint64_t", Storage{"registers", 0, 8},
        advanced_parameters({{"source", "uint8_t *", 0x10, 8}, {"index", "uint64_t", 0x18, 8}}),
        std::move(types), {}, {}, {{entry, {std::move(items)}}});
    const auto run = run_advanced_low_pcode(entry, std::move(program), "typed_array_store", std::move(providers));
    ASSERT_TRUE(run.has_value());
    expect_advanced_low_pcode_report(
        *run, "DirectLowPcodeTypedStackArrayIndexedStore", "typed_array_store",
        "A mapped int64 array supplies its element type to indexed STORE and LOAD expressions without a whole-array input.",
        {"int64_t items [2];", "items[index] = (int64_t)source;"});

    const auto provider_span = std::ranges::find(spans.spans(), "decompiler.local_variable.provider",
                                                 &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(provider_span, spans.spans().end());
    const auto scoped_count = std::ranges::find(provider_span->attributes,
                                                "recode.decompiler.local_variable.scope_bound_count",
                                                &telemetry::Field::key);
    ASSERT_NE(scoped_count, provider_span->attributes.end());
    const auto* scoped_count_value = std::get_if<std::int64_t>(&scoped_count->value);
    ASSERT_NE(scoped_count_value, nullptr);
    EXPECT_EQ(*scoped_count_value, 1);
    const auto recommendation_count = std::ranges::find(
        provider_span->attributes, "recode.decompiler.local_variable.recommendation_count", &telemetry::Field::key);
    ASSERT_NE(recommendation_count, provider_span->attributes.end());
    const auto* recommendation_count_value = std::get_if<std::int64_t>(&recommendation_count->value);
    ASSERT_NE(recommendation_count_value, nullptr);
    EXPECT_EQ(*recommendation_count_value, 0);
}

/// Keeps a selected signed byte-array element type on a pointer-valued indexed STORE.
/// This is the native decompiler contract behind source edits that replace an unsigned stack-byte array with int8.
TEST(DecompilerLowPcode, AppliesSignedByteArrayElementTypeToPointerStore) {
    constexpr std::uint64_t entry = 0x4058;
    constexpr std::uint64_t array_stack_offset = static_cast<std::uint64_t>(-0x40);
    AdvancedLowPcodeProgram program{entry};
    const auto array_address = advanced_unique(0x1a0, 8);
    const auto element_address = advanced_unique(0x1a8, 8);
    const auto byte_value = advanced_unique(0x1b0, 1);
    const auto loaded_value = advanced_unique(0x1b8, 1);
    program.add(low_pcode::INT_ADD(array_address, advanced_reg(8), advanced_const(array_stack_offset)));
    program.add(low_pcode::INT_ADD(element_address, array_address, advanced_reg(0x18)));
    program.add(low_pcode::SUBPIECE(byte_value, advanced_reg(0x10), advanced_const(0)));
    program.add(low_pcode::STORE(element_address, byte_value, "data"));
    program.add(low_pcode::LOAD(loaded_value, element_address, "data"));
    program.add(low_pcode::COPY(advanced_reg(0, 1), loaded_value));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto signed_byte_array = array_type("SignedByteArray2", "int8_t", 2, 1);
    auto types = advanced_common_types();
    types.push_back(std::move(signed_byte_array));
    auto items = variable("items", "SignedByteArray2", Storage{"stack", array_stack_offset, 2});
    items.isolated = true;
    auto providers = advanced_metadata(
        entry, "int8_t", Storage{"registers", 0, 1},
        advanced_parameters({{"source", "uint8_t *", 0x10, 8}, {"index", "uint64_t", 0x18, 8}}),
        std::move(types), {}, {}, {{entry, {std::move(items)}}});
    const auto run = run_advanced_low_pcode(entry, std::move(program), "typed_signed_byte_array_store",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("items[index] = (int8_t)source;"), std::string::npos)
        << run->result.c_source;
}

/// Checks that a first-use scoped unique-space local receives its selected scalar type before C expressions render.
/// The local is initially inferred as a pointer, then locked as an integer; the final source must cast that integer
/// back to the pointer required by LOAD, while the mapped provider span proves the exact unique storage was rebound.
TEST(DecompilerLowPcode, AppliesTypeToMappedUniquePointerLocalAndCastsItsUses) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x4058;
    constexpr std::uint64_t local_offset = 0x500;
    AdvancedLowPcodeProgram program{entry};
    const auto local_value = advanced_unique(local_offset, 8);
    const auto loaded_value = advanced_unique(0x508, 4);
    program.add(low_pcode::operation(PcodeOpcode::cast, local_value, {advanced_reg(0x10)}));
    program.add(low_pcode::LOAD(loaded_value, local_value, "data"));
    program.add(low_pcode::COPY(advanced_reg(0, 4), loaded_value));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto local = variable("piVar1", "uint64_t", Storage{"unique", local_offset, 8});
    local.first_use_address = entry;
    local.isolated = true;
    auto providers = advanced_metadata(
        entry, "int32", Storage{"registers", 0, 4}, advanced_parameters({{"source", "int32_t *", 0x10, 8}}),
        advanced_common_types(), {}, {}, {{entry, {std::move(local)}}});
    const auto run = run_advanced_low_pcode(entry, std::move(program), "unique_typed_pointer", std::move(providers));
    ASSERT_TRUE(run.has_value());
    expect_advanced_low_pcode_report(
        *run, "DirectLowPcodeMappedUniquePointerLocalCastUses", "unique_typed_pointer",
        "A locked integer type on a mapped unique-space local remains visible in assignments and pointer-valued LOADs.",
        {"uint64_t piVar1;", "piVar1 = (uint64_t)source;", "*(undefined4 *)piVar1"});

    const auto finalize_span = std::ranges::find(spans.spans(), "decompiler.local_variable.provider_finalize",
                                                 &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(finalize_span, spans.spans().end());
    /// Reads one numeric lifecycle metric while treating missing or differently typed fields as absent.
    /// @param name Stable span attribute key to look up.
    /// @return The numeric metric value, or zero when the attribute is unavailable.
    const auto numeric_attribute = [finalize_span](std::string_view name) {
        const auto attribute = std::ranges::find(finalize_span->attributes, name, &telemetry::Field::key);
        if (attribute == finalize_span->attributes.end())
            return std::int64_t{};
        const auto* value = std::get_if<std::int64_t>(&attribute->value);
        return value == nullptr ? std::int64_t{} : *value;
    };
    const auto provider_span = std::ranges::find(spans.spans(), "decompiler.local_variable.provider",
                                                 &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(provider_span, spans.spans().end());
    const auto scope_bound = std::ranges::find(provider_span->attributes,
                                               "recode.decompiler.local_variable.scope_bound_count",
                                               &telemetry::Field::key);
    ASSERT_NE(scope_bound, provider_span->attributes.end());
    const auto* scope_bound_value = std::get_if<std::int64_t>(&scope_bound->value);
    ASSERT_NE(scope_bound_value, nullptr);
    EXPECT_EQ(*scope_bound_value, 1);
    EXPECT_EQ(numeric_attribute("recode.decompiler.local_variable.mapped_count"), 1);
    EXPECT_EQ(numeric_attribute("recode.decompiler.local_variable.missing_mapping_count"), 0);
    EXPECT_EQ(numeric_attribute("recode.decompiler.local_variable.mapping_scope_mismatch_count"), 0);
    EXPECT_EQ(numeric_attribute("recode.decompiler.local_variable.unique_type_lock_match_count"), 1);
}

/// Verifies a wide stack-local type makes a Low P-Code truncation visible as a native C cast.
/// The stack value is loaded at its full eight-byte storage width, locked to `uint64_t`, and narrowed to the function's
/// four-byte result with SUBPIECE. This protects the native cast path from declaration-only type presentation edits.
TEST(DecompilerLowPcode, CastsWideTypedStackLocalAtNarrowReturn) {
    constexpr std::uint64_t entry = 0x4060;
    constexpr std::uint64_t result_stack_offset = static_cast<std::uint64_t>(-0x28);
    AdvancedLowPcodeProgram program{entry};
    const auto result_address = advanced_unique(0x200, 8);
    const auto loaded_value = advanced_unique(0x208, 8);
    const auto low_value = advanced_unique(0x210, 4);
    const auto high_value = advanced_unique(0x218, 4);
    const auto returned_value = advanced_unique(0x220, 4);
    program.add(low_pcode::INT_ADD(result_address, advanced_reg(8), advanced_const(result_stack_offset)));
    program.add(low_pcode::LOAD(loaded_value, result_address, "data"));
    // Consume both halves so stack recovery must retain the full eight-byte input instead of folding it into a
    // four-byte local. The selected uint64 type can then drive casts on the two explicit Low P-Code projections.
    program.add(low_pcode::SUBPIECE(low_value, loaded_value, advanced_const(0)));
    program.add(low_pcode::SUBPIECE(high_value, loaded_value, advanced_const(4)));
    program.add(low_pcode::INT_ADD(returned_value, low_value, high_value));
    program.add(low_pcode::COPY(advanced_reg(0, 4), returned_value));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto providers = advanced_metadata(
        entry, "int32", Storage{"registers", 0, 4}, {}, advanced_common_types(), {}, {},
        {{entry, {variable("resultCode", "uint64_t", Storage{"stack", result_stack_offset, 8})}}});
    const auto run = run_advanced_low_pcode(entry, std::move(program), "typed_wide_local_return", std::move(providers));
    ASSERT_TRUE(run.has_value());
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeWideTypedStackLocalNarrowReturn", "typed_wide_local_return",
                                     "A uint64 stack-local type preserves explicit narrow projections in C output.",
                                     {"uint64_t resultCode;", "(int4)resultCode"});
}

/// Emits an operation with an output and ordered inputs, including opcodes without named builder wrappers.
/// @param opcode Canonical Low P-Code operation identifier.
/// @param output Destination varnode written by the operation.
/// @param inputs Ordered input varnodes consumed by the operation.
/// @return One canonical operation record with the supplied operands.
[[nodiscard]] static PcodeOp advanced_operation(PcodeOpcode opcode, StorageLocation output,
                                                std::initializer_list<StorageLocation> inputs) {
    return low_pcode::operation(opcode, std::move(output), inputs);
}

/// Emits one side-effect or flow operation with no output.
/// @param opcode Canonical Low P-Code operation identifier, such as CALL or BRANCHIND.
/// @param inputs Ordered inputs consumed by the side effect or control transfer.
/// @return One canonical no-output operation record.
[[nodiscard]] static PcodeOp advanced_effect(PcodeOpcode opcode, std::initializer_list<StorageLocation> inputs) {
    return low_pcode::operation(opcode, std::nullopt, inputs);
}

/// Applies a provider function-definition signature to an indirect call through a typed function pointer.
TEST(DecompilerLowPcode, AppliesFunctionDefinitionSignatureToIndirectCall) {
    constexpr std::uint64_t entry = 0x40B0U;
    AdvancedLowPcodeProgram program{entry};
    program.add(advanced_effect(PcodeOpcode::call_ind, {advanced_reg(0x20U)}));
    program.add(low_pcode::RETURN(advanced_const(0U)));

    TypeDescription callback;
    callback.name = "Callback";
    callback.size = 1U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "void";
    callback_signature.calling_convention = "generic_lowpcode_cc";
    callback_signature.parameters = {{"object", "void *"}, {"index", "uint16_t"}};
    callback.function_signature = std::move(callback_signature);

    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1U, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    types.push_back(std::move(callback));
    types.push_back(pointer_type("Callback *", "Callback"));
    ProviderContext metadata = make_metadata(
        {}, std::move(types),
        {{entry, make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                {parameter("object", "void *", Storage{"registers", 0x10U, 8U}),
                                 parameter("index", "uint16_t", Storage{"registers", 0x18U, 2U}),
                                 parameter("callback", "Callback *", Storage{"registers", 0x20U, 8U})})}});

    const auto run = run_advanced_low_pcode(entry, std::move(program), "typed_indirect_callback",
                                             std::move(metadata));

    ASSERT_TRUE(run.has_value());
    expect_complete_analysis(run->result);
    const std::regex typed_callback_call{R"(\(\*callback\)\s*\(\s*object\s*,\s*index\s*\))"};
    EXPECT_TRUE(std::regex_search(run->result.c_source, typed_callback_call)) << run->result.c_source;
}

/// Casts an indirect-call argument to the recovered callee signature when the call-site specification is weaker.
TEST(DecompilerLowPcode, CastsIndirectCallArgumentsToSynthesizedSignatureInCppMode) {
    constexpr std::uint64_t entry = 0x40B0U + 0x100U;
    AdvancedLowPcodeProgram program{entry};
    program.add(advanced_effect(PcodeOpcode::call_ind, {advanced_reg(0x20U), advanced_reg(0x10U)}));
    program.add(low_pcode::RETURN(advanced_const(0U)));

    TypeDescription callback;
    callback.name = "CallbackWithAddressArgument";
    callback.size = 1U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "void";
    callback_signature.calling_convention = "generic_lowpcode_cc";
    callback_signature.parameters = {{"node", "Node *"}};
    callback.function_signature = std::move(callback_signature);

    TypeDescription node;
    node.name = "Node";
    node.size = 8U;
    node.kind = TypeKind::structure;
    node.declaration = "struct Node { uint64_t value; };";

    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1U, TypeKind::void_type));
    types.push_back(std::move(node));
    types.push_back(std::move(callback));
    types.push_back(pointer_type("CallbackWithAddressArgument *", "CallbackWithAddressArgument"));
    types.push_back(pointer_type("Node *", "Node"));
    types.push_back(pointer_type("void *", "void"));
    auto providers = advanced_metadata(
        entry, "void", Storage{"registers", 0U, 8U},
        advanced_parameters({{"opaque_address", "void *", 0x10U, 8U},
                             {"callback", "CallbackWithAddressArgument *", 0x20U, 8U}}),
        std::move(types));
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "typed_indirect_address_argument",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("static_cast<Node *>(opaque_address)"), std::string::npos)
        << run->result.c_source << "\n--- High P-Code ---\n" << run->result.high_pcode;
}

/// Adds a function-pointer type at the indirect call site when imported storage only says void*.
TEST(DecompilerLowPcode, CastsOpaquePointerBeforeIndirectCallInCppMode) {
    constexpr std::uint64_t entry = 0x40b1U;
    AdvancedLowPcodeProgram program{entry};
    program.add(advanced_effect(PcodeOpcode::call_ind, {advanced_reg(0x20U, 8U)}));
    program.add(low_pcode::RETURN(advanced_const(0U)));

    auto providers = advanced_metadata(
        entry, "void", Storage{"registers", 0U, 8U}, advanced_parameters({{"callback", "void *", 0x20U, 8U}}),
        advanced_common_types());
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "opaque_indirect_callback",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("reinterpret_cast<"), std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("reinterpret_cast<void (*)(void)>"), std::string::npos)
        << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("(*::re::unverified_call_target(reinterpret_cast<"), std::string::npos)
        << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("callback)))();"), std::string::npos)
        << run->result.c_source;
}

/// Preserves pointer bits when a function pointer participates in integer masking and is then stored as a callback.
TEST(DecompilerLowPcode, CastsFunctionPointerAroundIntegerBitwiseOperationInCppMode) {
    constexpr std::uint64_t entry = 0x40b2U;
    constexpr std::uint64_t slot_address = 0x2310U;
    AdvancedLowPcodeProgram program{entry};
    const auto encoded_handler = advanced_unique(0x1d0U, 8U);
    program.add(low_pcode::INT_XOR(encoded_handler, advanced_reg(0x10U, 8U), advanced_const(0x1234U, 8U)));
    program.add(low_pcode::COPY(StorageLocation{"data", slot_address, 8U}, encoded_handler));
    program.add(low_pcode::RETURN(advanced_const(0U)));

    TypeDescription callback;
    callback.name = "Handler";
    callback.size = 8U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "void";
    callback_signature.calling_convention = "generic_lowpcode_cc";
    callback.function_signature = std::move(callback_signature);
    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1U, TypeKind::void_type));
    types.push_back(std::move(callback));
    types.push_back(pointer_type("Handler *", "Handler"));

    SymbolDescription slot;
    slot.address = slot_address;
    slot.name = "callback_slot";
    slot.kind = SymbolKind::data;
    slot.size = 8U;
    slot.type_name = "Handler *";
    slot.identity = slot_address;

    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0U, 8U},
                                       advanced_parameters({{"handler", "Handler *", 0x10U, 8U}}),
                                       std::move(types), {}, {std::move(slot)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "masked_callback_pointer",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("reinterpret_cast<"), std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("0x1234"), std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("callback_slot ="), std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("reinterpret_cast<uint8>(handler)"), std::string::npos)
        << run->result.c_source;
}

/// Keeps a declared integer global integral when a function pointer is the other XOR operand.
TEST(DecompilerLowPcode, KeepsIntegralGlobalOutOfPointerBitwiseCastInCppMode) {
    constexpr std::uint64_t entry = 0x40b7U;
    constexpr std::uint64_t global_address = 0x2340U;
    AdvancedLowPcodeProgram program{entry};
    const auto mixed_bits = advanced_unique(0x200U, 8U);
    program.add(low_pcode::INT_XOR(mixed_bits, StorageLocation{"data", global_address, 8U},
                                   advanced_reg(0x10U, 8U)));
    program.add(low_pcode::COPY(advanced_reg(0U, 8U), mixed_bits));
    program.add(low_pcode::RETURN(advanced_reg(0U, 8U)));

    TypeDescription callback;
    callback.name = "Handler";
    callback.size = 1U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "void";
    callback_signature.calling_convention = "generic_lowpcode_cc";
    callback.function_signature = std::move(callback_signature);
    auto types = advanced_common_types();
    types.push_back(std::move(callback));
    types.push_back(pointer_type("Handler *", "Handler"));
    SymbolDescription integer_global;
    integer_global.address = global_address;
    integer_global.name = "integer_cookie";
    integer_global.kind = SymbolKind::data;
    integer_global.size = 8U;
    integer_global.type_name = "uint64_t";
    integer_global.identity = global_address;
    auto providers = advanced_metadata(entry, "uint64_t", Storage{"registers", 0U, 8U},
                                       advanced_parameters({{"handler", "Handler *", 0x10U, 8U}}),
                                       std::move(types), {}, {std::move(integer_global)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "integer_global_and_function_pointer_xor",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("integer_cookie ^ reinterpret_cast<uint8>(handler)"),
              std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast<uint8>(integer_cookie)"), std::string::npos)
        << run->result.c_source;
}

/// A qualified provider name is canonical when the same namespace is also carried as metadata.
TEST(DecompilerSymbolProvider, DoesNotDuplicateNamespaceOnQualifiedDataSymbolNames) {
    constexpr std::uint64_t entry = 0x40b3U;
    constexpr std::uint64_t global_address = 0x2380U;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::LOAD(advanced_reg(0U, 8U), advanced_const(global_address, 8U), "data"));
    program.add(low_pcode::RETURN(advanced_reg(0U, 8U)));

    SymbolDescription symbol;
    symbol.address = global_address;
    symbol.name = "std_::exception::vftable";
    symbol.namespace_name = "exception";
    symbol.kind = SymbolKind::data;
    symbol.size = 8U;
    symbol.type_name = "uint64_t";
    symbol.identity = global_address;
    SymbolDescription function_symbol;
    function_symbol.address = entry;
    function_symbol.name = "_bad_exception";
    function_symbol.namespace_name = "std_::bad_exception";
    function_symbol.kind = SymbolKind::function;
    auto providers = advanced_metadata(entry, "uint64_t", Storage{"registers", 0U, 8U}, {},
                                       advanced_common_types(), {},
                                       {std::move(symbol), std::move(function_symbol)});

    const auto run = run_advanced_low_pcode(entry, std::move(program), "qualified_data_symbol",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("exception::vftable"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("exception::std_::exception::vftable"), std::string::npos)
        << run->result.c_source;
}

/// Keeps a trusted imported global's declared pointer type even when it has no native alias identity.
TEST(DecompilerSymbolProvider, PreservesTrustedGlobalPointerTypeWithoutIdentity) {
    constexpr std::uint64_t entry = 0x40b8U;
    constexpr std::uint64_t global_address = 0x2390U;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::COPY(advanced_reg(0U, 8U), StorageLocation{"data", global_address, 8U}));
    program.add(low_pcode::RETURN(advanced_reg(0U, 8U)));

    TypeDescription stream_data;
    stream_data.name = "StreamData";
    stream_data.size = 8U;
    stream_data.kind = TypeKind::structure;
    stream_data.declaration = "struct StreamData { uint64_t value; };";
    auto types = advanced_common_types();
    types.push_back(std::move(stream_data));
    types.push_back(pointer_type("StreamData *", "StreamData"));
    types.push_back(pointer_type("StreamData **", "StreamData *"));

    SymbolDescription global;
    global.address = global_address;
    global.name = "stream_table";
    global.kind = SymbolKind::data;
    global.size = 8U;
    global.type_name = "StreamData **";
    global.type_is_authoritative = true;
    auto providers = advanced_metadata(entry, "StreamData **", Storage{"registers", 0U, 8U}, {},
                                       std::move(types), {}, {std::move(global)});

    const auto run = run_advanced_low_pcode(entry, std::move(program), "trusted_global_pointer_type",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("return stream_table;"), std::string::npos) << run->result.c_source;
}

/// Treats a one-element function-pointer array member as its scalar value in integer bitwise operations.
TEST(DecompilerLowPcode, CastsFunctionTypeValueAroundIntegerBitwiseOperationInCppMode) {
    constexpr std::uint64_t entry = 0x40b4U;
    AdvancedLowPcodeProgram program{entry};
    const auto callback_address = advanced_unique(0x1d0U, 8U);
    const auto callback_value = advanced_unique(0x1d8U, 8U);
    const auto handler_bits = advanced_unique(0x1e0U, 8U);
    program.add(low_pcode::PTRSUB(callback_address, advanced_reg(0x10U, 8U), advanced_const(0U, 8U)));
    program.add(low_pcode::LOAD(callback_value, callback_address, "data"));
    program.add(low_pcode::INT_XOR(handler_bits, callback_value, advanced_const(0x1234U, 8U)));
    program.add(low_pcode::COPY(advanced_reg(0U, 8U), handler_bits));
    program.add(low_pcode::RETURN(advanced_reg(0U, 8U)));

    TypeDescription callback;
    callback.name = "Handler";
    callback.size = 1U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "void";
    callback_signature.calling_convention = "generic_lowpcode_cc";
    callback.function_signature = std::move(callback_signature);
    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1U, TypeKind::void_type));
    types.push_back(std::move(callback));
    types.push_back(pointer_type("Handler *", "Handler"));
    types.push_back(array_type("Handler_array", "Handler *", 1U, 8U));
    TypeDescription holder;
    holder.name = "CallbackHolder";
    holder.size = 8U;
    holder.declaration = "struct CallbackHolder { void_t (*callback[1])(void); };";
    holder.kind = TypeKind::structure;
    holder.fields = {TypeFieldDescription{"callback", "Handler_array", 0U}};
    types.push_back(std::move(holder));
    types.push_back(pointer_type("CallbackHolder *", "CallbackHolder"));
    auto providers = advanced_metadata(entry, "uint64_t", Storage{"registers", 0U, 8U},
                                       advanced_parameters({{"holder", "CallbackHolder *", 0x10U, 8U}}),
                                       std::move(types));
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "masked_function_type_value",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("reinterpret_cast<uint8>(holder->callback[0])"),
              std::string::npos)
        << run->result.c_source;
}

/// Resolves a first-field function pointer before the same-sized one-field global aggregate in C++ mode.
TEST(DecompilerLowPcode, CastsFirstFieldOfSingleFieldGlobalFunctionPointerAggregateInCppMode) {
    constexpr std::uint64_t entry = 0x40b5U;
    constexpr std::uint64_t global_address = 0x2320U;
    AdvancedLowPcodeProgram program{entry};
    const auto handler_bits = advanced_unique(0x1f0U, 8U);
    program.add(low_pcode::INT_XOR(handler_bits, StorageLocation{"data", global_address, 8U},
                                   advanced_const(0x1234U, 8U)));
    program.add(low_pcode::COPY(advanced_reg(0U, 8U), handler_bits));
    program.add(low_pcode::RETURN(advanced_reg(0U, 8U)));

    TypeDescription callback;
    callback.name = "Handler";
    callback.size = 1U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "void";
    callback_signature.calling_convention = "generic_lowpcode_cc";
    callback.function_signature = std::move(callback_signature);
    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1U, TypeKind::void_type));
    types.push_back(std::move(callback));
    types.push_back(pointer_type("Handler *", "Handler"));
    types.push_back(array_type("Handler_array", "Handler *", 1U, 8U));
    TypeDescription holder;
    holder.name = "CallbackHolder";
    holder.size = 8U;
    holder.declaration = "struct CallbackHolder { void_t (*callback[1])(void); };";
    holder.kind = TypeKind::structure;
    holder.fields = {TypeFieldDescription{"callback", "Handler_array", 0U}};
    types.push_back(std::move(holder));
    SymbolDescription global;
    global.address = global_address;
    global.name = "callback_holder";
    global.kind = SymbolKind::data;
    global.size = 8U;
    global.type_name = "CallbackHolder";
    global.identity = global_address;
    auto providers = advanced_metadata(entry, "uint64_t", Storage{"registers", 0U, 8U}, {},
                                       std::move(types), {}, {std::move(global)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "masked_global_callback", std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("reinterpret_cast<uint8>(callback_holder.callback[0])"),
              std::string::npos)
        << run->result.c_source;
}

/// Preserves the compact explicit cast for an opaque pointer stored into a function-pointer global.
TEST(DecompilerLowPcode, PreservesExplicitOpaqueToFunctionPointerCastInCppMode) {
    constexpr std::uint64_t entry = 0x40b6U;
    constexpr std::uint64_t global_address = 0x2330U;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::STORE(advanced_const(global_address, 8U), advanced_reg(0x10U, 8U), "data"));
    program.add(low_pcode::RETURN(advanced_const(0U)));

    TypeDescription callback;
    callback.name = "Handler";
    callback.size = 1U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "void";
    callback_signature.calling_convention = "generic_lowpcode_cc";
    callback.function_signature = std::move(callback_signature);
    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1U, TypeKind::void_type));
    types.push_back(std::move(callback));
    types.push_back(pointer_type("Handler *", "Handler"));

    SymbolDescription global;
    global.address = global_address;
    global.name = "callback_slot";
    global.kind = SymbolKind::data;
    global.size = 8U;
    global.type_name = "Handler *";
    global.identity = global_address;
    auto providers = advanced_metadata(
        entry, "void", Storage{"registers", 0U, 8U},
        advanced_parameters({{"opaque_callback", "void *", 0x10U, 8U}}), std::move(types), {},
        {std::move(global)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "store_opaque_callback",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("callback_slot = (Handler *)opaque_callback;"), std::string::npos)
        << run->result.c_source;
}

/// Recovers a function-pointer destination inside a one-element array field of a global wrapper.
TEST(DecompilerLowPcode, CastsOpaqueValueIntoWrappedFunctionPointerArrayInCppMode) {
    constexpr std::uint64_t entry = 0x40b9U;
    constexpr std::uint64_t global_address = 0x2360U;
    constexpr std::uint64_t store_global_address = 0x2370U;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::COPY(StorageLocation{"data", global_address, 8U}, advanced_reg(0x10U, 8U)));
    program.add(low_pcode::STORE(advanced_const(store_global_address, 8U), advanced_reg(0x10U, 8U), "data"));
    program.add(low_pcode::RETURN(advanced_const(0U)));

    TypeDescription callback;
    callback.name = "Handler";
    callback.size = 1U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "void";
    callback_signature.calling_convention = "generic_lowpcode_cc";
    callback.function_signature = std::move(callback_signature);
    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1U, TypeKind::void_type));
    types.push_back(std::move(callback));
    types.push_back(pointer_type("Handler *", "Handler"));
    types.push_back(pointer_type("void *", "void"));
    types.push_back(array_type("HandlerArray", "Handler *", 1U, 8U));
    TypeDescription wrapper;
    wrapper.name = "HandlerSlot";
    wrapper.size = 8U;
    wrapper.declaration = "struct HandlerSlot { Handler * _value[1]; };";
    wrapper.kind = TypeKind::structure;
    wrapper.fields = {TypeFieldDescription{"_value", "HandlerArray", 0U}};
    types.push_back(std::move(wrapper));
    SymbolDescription global;
    global.address = global_address;
    global.name = "handler_slot";
    global.kind = SymbolKind::data;
    global.size = 8U;
    global.type_name = "HandlerSlot";
    global.identity = global_address;
    SymbolDescription store_global;
    store_global.address = store_global_address;
    store_global.name = "handler_store_slot";
    store_global.kind = SymbolKind::data;
    store_global.size = 8U;
    store_global.type_name = "HandlerSlot";
    store_global.identity = store_global_address;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0U, 8U},
                                       advanced_parameters({{"opaque_callback", "void *", 0x10U, 8U}}),
                                       std::move(types), {}, {std::move(global), std::move(store_global)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "wrapped_function_pointer_array",
                                            std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("handler_slot._value[0] = reinterpret_cast<"), std::string::npos)
        << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("handler_store_slot._value[0] = reinterpret_cast<"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("(Handler * [1])"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("handler_slot._value[0] = opaque_callback;"), std::string::npos)
        << run->result.c_source;
}

/// Keeps a decoded callback value typed through a rotate and cookie-XOR before storing it in a callback slot.
TEST(DecompilerLowPcode, CastsRotatedCookieEncodedValueIntoFunctionPointerArrayWrapperInCppMode) {
    constexpr std::uint64_t entry = 0x40bdU;
    constexpr std::uint64_t global_address = 0x23a0U;
    AdvancedLowPcodeProgram program{entry};
    const auto shift = advanced_unique(0x200U, 8U);
    const auto right = advanced_unique(0x208U, 8U);
    const auto left = advanced_unique(0x210U, 8U);
    const auto rotated = advanced_unique(0x218U, 8U);
    program.add(low_pcode::INT_AND(shift, advanced_reg(0x18U, 8U), advanced_const(0x3fU, 8U)));
    program.add(low_pcode::INT_RIGHT(right, advanced_reg(0x10U, 8U), shift));
    program.add(low_pcode::INT_SUB(advanced_unique(0x228U, 8U), advanced_const(0x40U, 8U), shift));
    program.add(low_pcode::INT_LEFT(left, advanced_reg(0x10U, 8U), advanced_unique(0x228U, 8U)));
    program.add(low_pcode::INT_OR(rotated, right, left));
    program.add(low_pcode::INT_XOR(StorageLocation{"data", global_address, 8U}, rotated,
                                   advanced_reg(0x20U, 8U)));
    program.add(low_pcode::COPY(advanced_reg(0U, 8U), advanced_const(0U, 8U)));
    program.add(low_pcode::RETURN(advanced_reg(0U, 8U)));

    TypeDescription callback;
    callback.name = "Handler";
    callback.size = 1U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "int4";
    callback_signature.calling_convention = "__cdecl";
    callback_signature.parameters = {{"value", "uint8"}};
    callback.function_signature = std::move(callback_signature);
    auto types = advanced_common_types();
    types.push_back(legacy_type("int4", 4U, TypeKind::signed_integer));
    types.push_back(legacy_type("uint8", 8U, TypeKind::unsigned_integer));
    types.push_back(std::move(callback));
    types.push_back(pointer_type("Handler *", "Handler"));
    types.push_back(array_type("HandlerArray", "Handler *", 1U, 8U));
    TypeDescription wrapper;
    wrapper.name = "HandlerSlot";
    wrapper.size = 8U;
    wrapper.declaration = "struct HandlerSlot { Handler * _value[1]; };";
    wrapper.kind = TypeKind::structure;
    wrapper.fields = {TypeFieldDescription{"_value", "HandlerArray", 0U}};
    types.push_back(std::move(wrapper));
    SymbolDescription global;
    global.address = global_address;
    global.name = "handler_slot";
    global.kind = SymbolKind::data;
    global.size = 8U;
    global.type_name = "HandlerSlot";
    global.identity = global_address;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0U, 8U},
                                       advanced_parameters({{"handler", "Handler *", 0x10U, 8U},
                                                            {"cookie", "uint64_t", 0x20U, 8U},
                                                            {"shift_source", "uint64_t", 0x18U, 8U}}),
                                       std::move(types), {}, {std::move(global)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "store_rotated_encoded_callback",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("handler_slot._value[0] ="), std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("reinterpret_cast<Handler *>"), std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("^ cookie)"), std::string::npos) << run->result.c_source;
}

/// Preserves a CRT-style callback signature through a one-element imported global wrapper.
TEST(DecompilerLowPcode, CastsEncodedCrtHandlerIntoFunctionPointerArrayWrapperInCppMode) {
    constexpr std::uint64_t entry = 0x40beU;
    constexpr std::uint64_t global_address = 0x23b0U;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::INT_XOR(StorageLocation{"data", global_address, 8U}, advanced_reg(0x10U, 8U),
                                   advanced_reg(0x20U, 8U)));
    program.add(low_pcode::RETURN(advanced_const(0U)));

    TypeDescription callback;
    callback.name = "Handler";
    callback.size = 1U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "int4";
    callback_signature.calling_convention = "__cdecl";
    callback_signature.parameters = {{"value", "uint8"}};
    callback.function_signature = std::move(callback_signature);
    auto types = advanced_common_types();
    types.push_back(legacy_type("int4", 4U, TypeKind::signed_integer));
    types.push_back(legacy_type("uint8", 8U, TypeKind::unsigned_integer));
    types.push_back(std::move(callback));
    types.push_back(pointer_type("Handler *", "Handler"));
    types.push_back(array_type("HandlerArray", "Handler *", 1U, 8U));
    TypeDescription wrapper;
    wrapper.name = "dual_state_global_int____cdecl_unsigned___int64_";
    wrapper.size = 8U;
    wrapper.declaration = "struct dual_state_global_int____cdecl_unsigned___int64_ { Handler * _value[1]; };";
    wrapper.kind = TypeKind::structure;
    wrapper.fields = {TypeFieldDescription{"_value", "HandlerArray", 0U}};
    types.push_back(std::move(wrapper));

    SymbolDescription global;
    global.address = global_address;
    global.name = "__acrt_new_handler";
    global.kind = SymbolKind::data;
    global.size = 8U;
    global.type_name = "dual_state_global_int____cdecl_unsigned___int64_";
    global.identity = global_address;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0U, 8U},
                                       advanced_parameters({{"handler", "Handler *", 0x10U, 8U},
                                                            {"cookie", "uint8", 0x20U, 8U}}),
                                       std::move(types), {}, {std::move(global)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "store_encoded_crt_handler",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    const auto assignment = run->result.c_source.find("__acrt_new_handler._value[0] =");
    ASSERT_NE(assignment, std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("reinterpret_cast<Handler *>(", assignment), std::string::npos)
        << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("^ cookie)"), std::string::npos) << run->result.c_source;
}

/// Keeps the STORE target an lvalue and attaches the required function-pointer conversion to its value.
TEST(DecompilerLowPcode, CastsFunctionPointerStoreValueWithoutCastingItsTargetInCppMode) {
    constexpr std::uint64_t entry = 0x40b8U;
    constexpr std::uint64_t global_address = 0x2350U;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::STORE(advanced_const(global_address, 8U), advanced_reg(0x10U, 8U), "data"));
    program.add(low_pcode::RETURN(advanced_const(0U)));

    TypeDescription callback;
    callback.name = "Handler";
    callback.size = 1U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "void";
    callback_signature.calling_convention = "generic_lowpcode_cc";
    callback.function_signature = std::move(callback_signature);
    auto types = advanced_common_types();
    types.push_back(std::move(callback));
    types.push_back(pointer_type("Handler *", "Handler"));
    types.push_back(pointer_type("void *", "void"));
    SymbolDescription global;
    global.address = global_address;
    global.name = "raw_function_slot";
    global.kind = SymbolKind::data;
    global.size = 8U;
    global.type_name = "void *";
    global.identity = global_address;
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0U, 8U},
                                       advanced_parameters({{"handler", "Handler *", 0x10U, 8U}}),
                                       std::move(types), {}, {std::move(global)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "store_function_pointer_as_object_pointer",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("raw_function_slot = "), std::string::npos) << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("raw_function_slot = reinterpret_cast<void *>(handler);"),
              std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast<void *>(raw_function_slot)"), std::string::npos)
        << run->result.c_source;
}

/// Uses the pointee type of a named address when deciding whether an indirect STORE value needs conversion.
TEST(DecompilerLowPcode, DoesNotCastScalarStoreValueToItsAddressPointerTypeInCppMode) {
    constexpr std::uint64_t entry = 0x40b9U;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::STORE(advanced_reg(0x10U, 8U), advanced_reg(0x18U, 4U), "data"));
    program.add(low_pcode::RETURN(advanced_const(0U)));

    auto providers = advanced_metadata(
        entry, "void", Storage{"registers", 0U, 8U},
        advanced_parameters({{"destination", "uint32_t *", 0x10U, 8U}, {"value", "uint32", 0x18U, 4U}}),
        advanced_common_types());
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "store_through_typed_pointer",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("*destination = value;"), std::string::npos) << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("static_cast<uint32_t *>(value)"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast<uint32_t *>(value)"), std::string::npos)
        << run->result.c_source;
}

/// Uses native reinterpret_cast when C++ stores an integer or object pointer in a function-pointer destination.
TEST(DecompilerLowPcode, ReinterpretsIntegerAndObjectPointerFunctionPointerStoresInCppMode) {
    constexpr std::uint64_t entry = 0x40baU;
    constexpr std::uint64_t opaque_slot_address = 0x2370U;
    constexpr std::uint64_t integer_slot_address = 0x2380U;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::STORE(advanced_const(opaque_slot_address, 8U), advanced_reg(0x10U, 8U), "data"));
    program.add(low_pcode::STORE(advanced_const(integer_slot_address, 8U), advanced_reg(0x18U, 8U), "data"));
    program.add(low_pcode::RETURN(advanced_const(0U)));

    TypeDescription callback;
    callback.name = "Handler";
    callback.size = 1U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "void";
    callback_signature.calling_convention = "generic_lowpcode_cc";
    callback.function_signature = std::move(callback_signature);
    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1U, TypeKind::void_type));
    types.push_back(std::move(callback));
    types.push_back(pointer_type("Handler *", "Handler"));
    types.push_back(pointer_type("void *", "void"));

    SymbolDescription opaque_slot;
    opaque_slot.address = opaque_slot_address;
    opaque_slot.name = "opaque_slot";
    opaque_slot.kind = SymbolKind::data;
    opaque_slot.size = 8U;
    opaque_slot.type_name = "Handler *";
    opaque_slot.identity = opaque_slot_address;
    SymbolDescription integer_slot;
    integer_slot.address = integer_slot_address;
    integer_slot.name = "integer_slot";
    integer_slot.kind = SymbolKind::data;
    integer_slot.size = 8U;
    integer_slot.type_name = "Handler *";
    integer_slot.identity = integer_slot_address;
    auto providers = advanced_metadata(
        entry, "void", Storage{"registers", 0U, 8U},
        advanced_parameters({{"opaque", "void *", 0x10U, 8U}, {"address_bits", "uint64_t", 0x18U, 8U}}),
        std::move(types), {}, {std::move(opaque_slot), std::move(integer_slot)});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "store_function_pointer_bits",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("opaque_slot = reinterpret_cast<Handler *>(opaque);"), std::string::npos)
        << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("integer_slot = (Handler *)address_bits;"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("reinterpret_cast<Handler *>((Handler *)address_bits)"),
              std::string::npos)
        << run->result.c_source;
}

/// Preserves Ghidra's explicit function-pointer conversion when an integer-valued user-op result is called indirectly.
TEST(DecompilerLowPcode, CastsUnspecializedUserOpResultToFunctionPointerInCppMode) {
    constexpr std::uint64_t entry = 0x40bbU;
    constexpr std::uint32_t userop_index = 42U;
    constexpr std::uint64_t handler_slot_register = 0x40U;
    const auto handler_value = advanced_unique(0x260U, 8U);
    AdvancedLowPcodeProgram program{entry};
    program.add(PcodeOp{recode::core::PcodeOpcode::call_other, handler_value,
                        {advanced_const(userop_index, 8U), advanced_const(0x29U, 8U)}});
    program.add(low_pcode::COPY(advanced_reg(handler_slot_register, 8U), handler_value));
    program.add(advanced_effect(recode::core::PcodeOpcode::call_ind,
                                {advanced_reg(handler_slot_register, 8U)}));
    program.add(low_pcode::RETURN(advanced_const(0U)));

    TypeDescription callback;
    callback.name = "Handler";
    callback.size = 1U;
    callback.kind = TypeKind::function_definition;
    TypeFunctionSignatureDescription callback_signature;
    callback_signature.return_type = "void";
    callback_signature.calling_convention = "generic_lowpcode_cc";
    callback.function_signature = std::move(callback_signature);
    auto types = advanced_common_types();
    types.push_back(legacy_type("void", 1U, TypeKind::void_type));
    types.push_back(std::move(callback));
    types.push_back(pointer_type("Handler *", "Handler"));
    auto providers = advanced_metadata(entry, "void", Storage{"registers", 0U, 8U}, {}, std::move(types), {}, {},
                                       {{entry, {variable("handler_slot", "Handler *",
                                                         Storage{"registers", handler_slot_register, 8U})}}});
    providers.analysis_options.cpp_features_enabled = true;

    const auto run = run_advanced_low_pcode(entry, std::move(program), "unspecialized_userop_function_pointer",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("pcVar1 = (code *)userop_42(0x29);"),
              std::string::npos)
        << run->result.c_source << "\n--- High P-Code ---\n" << run->result.high_pcode;
    EXPECT_NE(run->result.c_source.find("reinterpret_cast<void (*)(void)>(pcVar1)"), std::string::npos)
        << run->result.c_source << "\n--- High P-Code ---\n" << run->result.high_pcode;
}

/// Verifies a selected wide type still drives a cast when the native value occupies a narrow return register.
/// The helper returns `int32`, while the caller's mapped four-byte return value is named `lol` and selected as
/// `uint64_t`. The output must assign to the scalar local, then narrow it explicitly at return without inventing a field;
/// the provider span must confirm that the storage and first-use scoped symbol mapping was installed.
TEST(DecompilerLowPcode, CastsWideTypedRegisterLocalAtNarrowReturn) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x4070;
    constexpr std::uint64_t callee_entry = 0x4080;
    AdvancedLowPcodeProgram program{entry};
    // The callee's 32-bit return is written to the same register-backed storage selected for the local.
    program.add(advanced_operation(PcodeOpcode::call, Storage{"registers", 0, 4},
                                   {Storage{"program", callee_entry, 8}}));
    program.add(low_pcode::RETURN(advanced_const(0)));

    auto callee = make_prototype("generic_lowpcode_cc", "int32", Storage{"registers", 0, 4}, {});
    const std::vector<SymbolDescription> symbols{
        SymbolDescription{callee_entry, "update_entity", "", SymbolKind::function}};
    auto local = variable("lol", "uint64_t", Storage{"registers", 0, 4});
    local.first_use_address = entry;
    auto providers = advanced_metadata(
        entry, "int32", Storage{"registers", 0, 4}, {}, advanced_common_types(), {{callee_entry, callee}}, symbols,
        {{entry, {std::move(local)}}});
    const auto run = run_advanced_low_pcode(entry, std::move(program), "update_entity_pointer", std::move(providers));
    ASSERT_TRUE(run.has_value());
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeWideTypedRegisterLocalNarrowReturn", "update_entity_pointer",
                                     "A selected uint64 register local narrows explicitly at an int32 function return.",
                                     {"uint64_t lol;", "lol = update_entity();", "return (int32)lol;"});
    expect_excludes(run->result.c_source, "lol._0_4_");
    const auto local_provider_span =
        std::ranges::find(spans.spans(), "decompiler.local_variable.provider", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(local_provider_span, spans.spans().end());
    const auto scoped_mapping_count = std::ranges::find(
        local_provider_span->attributes, "recode.decompiler.local_variable.scope_bound_count", &telemetry::Field::key);
    ASSERT_NE(scoped_mapping_count, local_provider_span->attributes.end());
    const auto* scoped_mapping_count_value = std::get_if<std::int64_t>(&scoped_mapping_count->value);
    ASSERT_NE(scoped_mapping_count_value, nullptr);
    EXPECT_EQ(*scoped_mapping_count_value, 1);
}

/// Keeps a call result when its callee has an unknown-width return type and no explicit ABI storage.
TEST(DecompilerLowPcode, KeepsUnknownCalleeReturnValueAvailable) {
    constexpr std::uint64_t entry = 0x4090;
    constexpr std::uint64_t callee_entry = 0x40A0;
    AdvancedLowPcodeProgram program{entry};
    const Storage return_register{"registers", 0, 8};
    program.add(advanced_operation(PcodeOpcode::call, return_register,
                                   {Storage{"program", callee_entry, 8}}));
    program.add(low_pcode::RETURN(return_register));

    auto types = advanced_common_types();
    types.push_back(legacy_type("undefined8", 8, TypeKind::unknown));
    auto callee = make_prototype("generic_lowpcode_cc", "undefined8", std::nullopt, {});
    const std::vector<SymbolDescription> symbols{
        SymbolDescription{callee_entry, "unknown_return_helper", "", SymbolKind::function}};
    auto providers = advanced_metadata(entry, "undefined8", return_register, {}, std::move(types),
                                       {{callee_entry, std::move(callee)}}, symbols);

    const auto run = run_advanced_low_pcode(entry, std::move(program), "unknown_return_caller",
                                             std::move(providers));
    ASSERT_TRUE(run.has_value());
    expect_complete_analysis(run->result);
    expect_raw_opcode(run->result, PcodeOpcode::call, 1);
    EXPECT_NE(run->result.c_source.find("uVar1 = unknown_return_helper();"), std::string::npos)
        << run->result.c_source;
    EXPECT_NE(run->result.c_source.find("return uVar1;"), std::string::npos) << run->result.c_source;
}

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

/// Applies processor-spec entry register defaults to the initial SSA state while preserving later register writes.
TEST(DecompilerLowPcode, AppliesEntryRegisterDefaultsBeforeFunctionPcode) {
    constexpr std::uint64_t entry = 0x4300;
    const auto run = [&](bool writes_direction_flag) {
        std::vector<PcodeOperation> operations;
        if (writes_direction_flag) {
            operations.push_back(low_pcode::COPY(low_pcode::reg(0x20a, 1), low_pcode::constant(1, 1)));
        }
        operations.push_back(low_pcode::COPY(low_pcode::unique(0x00, 1), low_pcode::reg(0x20a, 1)));
        operations.push_back(low_pcode::INT_ZEXT(low_pcode::reg(0x00, 8), low_pcode::unique(0x00, 1)));
        operations.push_back(low_pcode::RETURN(low_pcode::constant(0, 8)));
        ProviderContext providers;
        providers.pcode = std::make_shared<ScriptedPcodeProvider>(std::vector<Instruction>{
            Instruction{entry, 1, "LOW_PCODE", "DF input and return", std::move(operations)}});
        providers.memory = std::make_shared<SparseMemory>(entry, std::vector<std::uint8_t>{0});
        ProviderContext metadata = MetadataBuilder{}
                                       .type(integer_type("uint64_t", 8, false))
                                       .prototype(entry, make_prototype("__cdecl", "uint64_t",
                                                                        storage("register", 0, 8), {}))
                                       .build();
        install_metadata(providers, metadata);
        Decompiler decompiler(make_x86_64_architecture(), std::move(providers));
        return decompiler.decompile(FunctionDescription{"direction_flag_entry_default", entry, entry + 1});
    };

    const DecompilationResult default_clear = run(false);
    EXPECT_NE(default_clear.c_source.find("return 0;"), std::string::npos) << default_clear.c_source;
    EXPECT_EQ(default_clear.c_source.find("unaff_DF"), std::string::npos) << default_clear.c_source;

    const DecompilationResult explicitly_set = run(true);
    EXPECT_NE(explicitly_set.c_source.find("return 1;"), std::string::npos) << explicitly_set.c_source;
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


/// Places a scalar into the declared generic return register and terminates the current Low P-Code path.
/// @param program Program receiving the return-value copy and RETURN operation.
/// @param value Value whose width and bits become the function result.
/// @return No value; the function appends its result-register copy and terminal operation to `program`.
static void advanced_return(AdvancedLowPcodeProgram& program, StorageLocation value) {
    program.add(low_pcode::COPY(Storage{"registers", 0, value.size}, value));
    program.add(low_pcode::RETURN(low_pcode::constant(0, 8)));
}

/// Tests an irreducible component that can be entered at A, B or C and exits only after its budget runs out.
TEST(DecompilerLowPcode, AdvancedIrreducibleThreeEntryStateMachine) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x8000;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage state = r(0x80, 4), left = r(0x88, 4), start = r(0x90, 4), bit = r(0x98, 4);
    const Storage condition = r(0xa0, 1);
    p.label("entry");
    p.add(low_pcode::COPY(state, r(0x10, 4)));
    p.add(low_pcode::COPY(left, r(0x18, 4)));
    p.add(low_pcode::INT_AND(start, r(0x20, 4), k(3, 4)));
    p.add(low_pcode::INT_EQUAL(condition, start, k(0, 4)));
    p.cbranch("A", condition);
    p.add(low_pcode::INT_EQUAL(condition, start, k(1, 4)));
    p.cbranch("B", condition);
    p.branch("C");
    p.label("A");
    p.add(low_pcode::INT_EQUAL(condition, left, k(0, 4)));
    p.cbranch("done", condition);
    p.add(low_pcode::INT_SUB(left, left, k(1, 4)));
    p.add(low_pcode::INT_XOR(state, state, k(1, 4)));
    p.add(low_pcode::INT_AND(bit, state, k(1, 4)));
    p.add(low_pcode::INT_NOTEQUAL(condition, bit, k(0, 4)));
    p.cbranch("B", condition);
    p.branch("C");
    p.label("B");
    p.add(low_pcode::INT_EQUAL(condition, left, k(0, 4)));
    p.cbranch("done", condition);
    p.add(low_pcode::INT_SUB(left, left, k(1, 4)));
    p.add(low_pcode::INT_ADD(state, state, k(3, 4)));
    p.add(low_pcode::INT_AND(bit, state, k(3, 4)));
    p.add(low_pcode::INT_EQUAL(condition, bit, k(0, 4)));
    p.cbranch("C", condition);
    p.branch("A");
    p.label("C");
    p.add(low_pcode::INT_EQUAL(condition, left, k(0, 4)));
    p.cbranch("done", condition);
    p.add(low_pcode::INT_SUB(left, left, k(1, 4)));
    p.add(low_pcode::INT_MULT(state, state, k(5, 4)));
    p.add(low_pcode::INT_ADD(state, state, k(7, 4)));
    p.add(low_pcode::INT_AND(bit, state, k(0x80000000, 4)));
    p.add(low_pcode::INT_NOTEQUAL(condition, bit, k(0, 4)));
    p.cbranch("A", condition);
    p.branch("B");
    p.label("done");
    p.add(low_pcode::COPY(r(0, 4), state));
    p.add(low_pcode::RETURN(k(0, 8)));

    auto metadata = advanced_metadata(
        entry, "uint32", Storage{"registers", 0, 4},
        advanced_parameters({{"seed", "uint32", 0x10, 4}, {"budget", "uint32", 0x18, 4},
                             {"selector", "uint32", 0x20, 4}}),
        advanced_common_types());
    const auto run = run_advanced_low_pcode(entry, std::move(p), "irreducible_state_machine", std::move(metadata));
    ASSERT_TRUE(run);
    expect_native_stage_profile(spans);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedIrreducibleThreeEntryStateMachine",
                                     "irreducible_state_machine",
                                     "A three-entry irreducible Low P-Code loop with a wrapping state and bounded exit.",
                                     {"irreducible_state_machine", "return"});
    expect_raw_opcode(run->result, PcodeOpcode::cbranch, 8);
    expect_raw_opcode(run->result, PcodeOpcode::int_mult, 1);

    // Irreducible control flow is a representative expensive structuring shape even when timings are too noisy to gate.
    const bool structure_stage_recorded = std::ranges::any_of(
        spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "decompiler.control_flow.structure";
        });
    EXPECT_TRUE(structure_stage_recorded);
}

/// Verifies cyclic three-value heritage across two distinct loop latches.
TEST(DecompilerLowPcode, AdvancedCyclicPhiPermutationWithTwoLatches) {
    constexpr std::uint64_t entry = 0x8200;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage a = r(0x80, 4), b = r(0x88, 4), d = r(0x90, 4), old = advanced_unique(0, 4);
    const Storage count = r(0x98, 4), condition = r(0xa0, 1), bit = r(0xa8, 4);
    p.label("entry");
    p.add(low_pcode::COPY(a, r(0x10, 4)));
    p.add(low_pcode::COPY(b, r(0x18, 4)));
    p.add(low_pcode::COPY(d, r(0x20, 4)));
    p.add(low_pcode::COPY(count, r(0x28, 4)));
    p.branch("head");
    p.label("head");
    p.add(low_pcode::INT_EQUAL(condition, count, k(0, 4)));
    p.cbranch("done", condition);
    p.add(low_pcode::COPY(old, a));
    p.add(low_pcode::COPY(a, b));
    p.add(low_pcode::COPY(b, d));
    p.add(low_pcode::COPY(d, old));
    p.add(low_pcode::INT_SUB(count, count, k(1, 4)));
    p.add(low_pcode::INT_AND(bit, a, k(1, 4)));
    p.add(low_pcode::INT_NOTEQUAL(condition, bit, k(0, 4)));
    p.cbranch("odd_latch", condition);
    p.label("even_latch");
    p.add(low_pcode::INT_ADD(d, d, b));
    p.branch("head");
    p.label("odd_latch");
    p.add(low_pcode::INT_XOR(b, b, a));
    p.branch("head");
    p.label("done");
    const Storage out = r(0x30), address = advanced_unique(0x20, 8);
    p.add(low_pcode::COPY(address, out));
    p.add(low_pcode::STORE(address, a, "data"));
    p.add(low_pcode::INT_ADD(address, address, k(4)));
    p.add(low_pcode::STORE(address, b, "data"));
    p.add(low_pcode::INT_ADD(address, address, k(4)));
    p.add(low_pcode::STORE(address, d, "data"));
    advanced_return(p, a);
    TypeDescription triple;
    triple.name = "Triple";
    triple.size = 12;
    triple.declaration = "struct Triple { uint32_t a; uint32_t b; uint32_t d; };";
    triple.kind = TypeKind::structure;
    triple.signed_value = false;
    triple.fields = {{"a", "uint32", 0}, {"b", "uint32", 4}, {"d", "uint32", 8}};
    auto types = advanced_common_types();
    types.push_back(triple);
    types.push_back(pointer_type("Triple *", "Triple"));
    auto metadata = advanced_metadata(
        entry, "uint32", Storage{"registers", 0, 4},
        advanced_parameters({{"a", "uint32", 0x10, 4}, {"b", "uint32", 0x18, 4},
                             {"d", "uint32", 0x20, 4}, {"count", "uint32", 0x28, 4},
                             {"out", "Triple *", 0x30, 8}}),
        std::move(types));
    const auto run = run_advanced_low_pcode(entry, std::move(p), "cyclic_permutation", std::move(metadata));
    ASSERT_TRUE(run);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedCyclicPhiPermutationWithTwoLatches",
                                     "cyclic_permutation",
                                     "A cyclic register permutation with two distinct loop-back edges.", {"while"});
    expect_raw_opcode(run->result, PcodeOpcode::int_xor, 1);
    expect_raw_opcode(run->result, PcodeOpcode::int_add, 1);
}

/// Verifies that two branches overwrite intersecting byte ranges of one register before a loop-carried whole read.
TEST(DecompilerLowPcode, AdvancedOverlappingSubregisterWritesThroughLoopJoins) {
    constexpr std::uint64_t entry = 0x8400;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage whole = r(0x80), count = r(0x88, 4), condition = r(0x90, 1);
    const Storage before = r(0x98), bits = r(0xa0);
    p.label("entry");
    p.add(low_pcode::COPY(whole, r(0x10)));
    p.add(low_pcode::COPY(count, r(0x28, 4)));
    p.branch("head");
    p.label("head");
    p.add(low_pcode::INT_EQUAL(condition, count, k(0, 4)));
    p.cbranch("done", condition);
    p.add(low_pcode::COPY(before, whole));
    p.add(low_pcode::INT_AND(bits, count, k(1, 4)));
    p.add(low_pcode::INT_NOTEQUAL(condition, bits, k(0, 4)));
    p.cbranch("narrow", condition);
    p.label("wide");
    p.add(low_pcode::COPY(r(0x82, 4), r(0x20, 4)));
    p.branch("join");
    p.label("narrow");
    p.add(low_pcode::COPY(r(0x81, 2), r(0x18, 2)));
    p.label("join");
    p.add(low_pcode::INT_RIGHT(bits, whole, k(1, 4)));
    p.add(low_pcode::INT_XOR(whole, bits, before));
    p.add(low_pcode::INT_SUB(count, count, k(1, 4)));
    p.branch("head");
    p.label("done");
    const Storage slice = advanced_unique(0x20, 5);
    p.add(low_pcode::SUBPIECE(slice, whole, k(1, 4)));
    p.add(low_pcode::INT_ZEXT(r(0, 8), slice));
    p.add(low_pcode::RETURN(k(0, 8)));
    auto metadata = advanced_metadata(
        entry, "uint64_t", Storage{"registers", 0, 8},
        advanced_parameters({{"initial", "uint64_t", 0x10, 8}, {"patch16", "uint16_t", 0x18, 2},
                             {"patch32", "uint32", 0x20, 4}, {"count", "uint32", 0x28, 4}}),
        advanced_common_types());
    const auto run = run_advanced_low_pcode(entry, std::move(p), "partial_register_feedback", std::move(metadata));
    ASSERT_TRUE(run);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedOverlappingSubregisterWritesThroughLoopJoins",
                                     "partial_register_feedback",
                                     "Overlapping two-byte and four-byte register writes feed a five-byte extraction.",
                                     {"partial_register_feedback", "return"});
    expect_raw_opcode(run->result, PcodeOpcode::subpiece, 1);
    expect_raw_opcode(run->result, PcodeOpcode::int_right, 1);
}

/// Exercises carry and borrow across four independent 64-bit limbs.
TEST(DecompilerLowPcode, AdvancedFourLimbCarryBorrowChain) {
    constexpr std::uint64_t entry = 0x8600;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage index = r(0x80, 4), carry = r(0x88, 1), condition = r(0x90, 1);
    const Storage addr_a = r(0x98), addr_b = r(0xa0), addr_out = r(0xa8);
    const Storage a = r(0xb0), b = r(0xb8), temp = r(0xc0), result = r(0xc8);
    const Storage flag_a = r(0xd0, 1), flag_b = r(0xd8, 1), ci = r(0xe0), word_index = r(0xe8);
    p.label("entry");
    p.add(low_pcode::INT_AND(carry, r(0x28, 1), k(1, 1)));
    p.add(low_pcode::COPY(index, k(0, 4)));
    p.branch("head");
    p.label("head");
    p.add(low_pcode::INT_LESS(condition, index, k(4, 4)));
    p.cbranch("body", condition);
    p.branch("done");
    p.label("body");
    p.add(low_pcode::INT_ZEXT(word_index, index));
    p.add(low_pcode::INT_LEFT(word_index, word_index, k(3, 4)));
    p.add(low_pcode::INT_ADD(addr_a, r(0x10), word_index));
    p.add(low_pcode::INT_ADD(addr_b, r(0x18), word_index));
    p.add(low_pcode::INT_ADD(addr_out, r(0x20), word_index));
    p.add(low_pcode::LOAD(a, addr_a, "data"));
    p.add(low_pcode::LOAD(b, addr_b, "data"));
    p.add(low_pcode::INT_NOTEQUAL(condition, r(0x30, 1), k(0, 1)));
    p.cbranch("subtract", condition);
    p.label("add");
    p.add(low_pcode::INT_ZEXT(ci, carry));
    p.add(low_pcode::INT_ADD(temp, a, b));
    p.add(advanced_operation(PcodeOpcode::int_carry, flag_a, {a, b}));
    p.add(low_pcode::INT_ADD(result, temp, ci));
    p.add(advanced_operation(PcodeOpcode::int_carry, flag_b, {temp, ci}));
    p.add(low_pcode::BOOL_OR(carry, flag_a, flag_b));
    p.add(low_pcode::STORE(addr_out, result, "data"));
    p.branch("advance");
    p.label("subtract");
    p.add(low_pcode::INT_ZEXT(ci, carry));
    p.add(low_pcode::INT_SUB(temp, a, b));
    p.add(low_pcode::INT_LESS(flag_a, a, b));
    p.add(low_pcode::INT_SUB(result, temp, ci));
    p.add(low_pcode::INT_LESS(flag_b, temp, ci));
    p.add(low_pcode::BOOL_OR(carry, flag_a, flag_b));
    p.add(low_pcode::STORE(addr_out, result, "data"));
    p.label("advance");
    p.add(low_pcode::INT_ADD(index, index, k(1, 4)));
    p.branch("head");
    p.label("done");
    const Storage wide_flag = r(0xf0);
    p.add(low_pcode::INT_ZEXT(wide_flag, carry));
    advanced_return(p, wide_flag);
    const auto run = run_advanced_low_pcode(entry, std::move(p), "arithmetic_256",
        advanced_metadata(entry, "uint64_t", Storage{"registers", 0, 8},
            advanced_parameters({{"a", "uint64_t *", 0x10, 8}, {"b", "uint64_t *", 0x18, 8},
                                 {"out", "uint64_t *", 0x20, 8}, {"incoming", "uint8_t", 0x28, 1},
                                 {"subtract", "uint8_t", 0x30, 1}}), advanced_common_types()));
    ASSERT_TRUE(run);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedFourLimbCarryBorrowChain", "arithmetic_256",
                                     "Four-limb unsigned addition or subtraction carries one boundary flag per limb.",
                                     {"arithmetic_256", "return"});
    expect_raw_opcode(run->result, PcodeOpcode::int_carry, 2);
    expect_raw_opcode(run->result, PcodeOpcode::int_less, 3);
}

/// Exercises a bounded 128-step unsigned restoring division whose trial remainder has a 65th bit.
TEST(DecompilerLowPcode, AdvancedRestoringDivision128By64With65BitTrial) {
    constexpr std::uint64_t entry = 0x8800;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage nh = r(0x80), nl = r(0x88), qh = r(0x90), ql = r(0x98), rem = r(0xa0);
    const Storage left = r(0xa8, 4), bit = r(0xb0), bridge = r(0xb8), carry = r(0xc0);
    const Storage trial = r(0xc8), take = r(0xd0, 1), cond = r(0xd8, 1), addr = r(0xe0);
    p.label("entry");
    p.add(low_pcode::INT_EQUAL(cond, r(0x20), k(0)));
    p.cbranch("invalid", cond);
    p.add(low_pcode::COPY(nh, r(0x10)));
    p.add(low_pcode::COPY(nl, r(0x18)));
    p.add(low_pcode::COPY(qh, k(0)));
    p.add(low_pcode::COPY(ql, k(0)));
    p.add(low_pcode::COPY(rem, k(0)));
    p.add(low_pcode::COPY(left, k(128, 4)));
    p.branch("head");
    p.label("head");
    p.add(low_pcode::INT_RIGHT(bit, nh, k(63, 4)));
    p.add(low_pcode::INT_RIGHT(bridge, nl, k(63, 4)));
    p.add(low_pcode::INT_LEFT(nh, nh, k(1, 4)));
    p.add(low_pcode::INT_OR(nh, nh, bridge));
    p.add(low_pcode::INT_LEFT(nl, nl, k(1, 4)));
    p.add(low_pcode::INT_RIGHT(carry, rem, k(63, 4)));
    p.add(low_pcode::INT_LEFT(trial, rem, k(1, 4)));
    p.add(low_pcode::INT_OR(trial, trial, bit));
    p.add(low_pcode::INT_NOTEQUAL(cond, carry, k(0)));
    p.add(low_pcode::INT_LESSEQUAL(take, r(0x20), trial));
    p.add(low_pcode::BOOL_OR(take, cond, take));
    p.add(low_pcode::COPY(rem, trial));
    p.cbranch("subtract_trial", take);
    p.branch("append");
    p.label("subtract_trial");
    p.add(low_pcode::INT_SUB(rem, trial, r(0x20)));
    p.label("append");
    p.add(low_pcode::INT_RIGHT(bridge, ql, k(63, 4)));
    p.add(low_pcode::INT_LEFT(qh, qh, k(1, 4)));
    p.add(low_pcode::INT_OR(qh, qh, bridge));
    p.add(low_pcode::INT_LEFT(ql, ql, k(1, 4)));
    p.add(low_pcode::INT_ZEXT(bridge, take));
    p.add(low_pcode::INT_OR(ql, ql, bridge));
    p.add(low_pcode::INT_SUB(left, left, k(1, 4)));
    p.add(low_pcode::INT_NOTEQUAL(cond, left, k(0, 4)));
    p.cbranch("head", cond);
    p.add(low_pcode::COPY(addr, r(0x28)));
    p.add(low_pcode::STORE(addr, qh, "data"));
    p.add(low_pcode::INT_ADD(addr, addr, k(8)));
    p.add(low_pcode::STORE(addr, ql, "data"));
    p.add(low_pcode::INT_ADD(addr, addr, k(8)));
    p.add(low_pcode::STORE(addr, rem, "data"));
    p.add(low_pcode::COPY(r(0, 1), k(1, 1)));
    p.add(low_pcode::RETURN(k(0, 8)));
    p.label("invalid");
    p.add(low_pcode::COPY(addr, r(0x28)));
    p.add(low_pcode::STORE(addr, k(0), "data"));
    p.add(low_pcode::INT_ADD(addr, addr, k(8)));
    p.add(low_pcode::STORE(addr, k(0), "data"));
    p.add(low_pcode::INT_ADD(addr, addr, k(8)));
    p.add(low_pcode::STORE(addr, k(0), "data"));
    p.add(low_pcode::COPY(r(0, 1), k(0, 1)));
    p.add(low_pcode::RETURN(k(0, 8)));
    TypeDescription div;
    div.name = "Div128";
    div.size = 24;
    div.declaration = "struct Div128 { uint64_t quotient_hi; uint64_t quotient_lo; uint64_t remainder; };";
    div.kind = TypeKind::structure;
    div.signed_value = false;
    div.fields = {{"quotient_hi", "uint64_t", 0}, {"quotient_lo", "uint64_t", 8}, {"remainder", "uint64_t", 16}};
    auto types = advanced_common_types();
    types.push_back(div);
    types.push_back(pointer_type("Div128 *", "Div128"));
    const auto run = run_advanced_low_pcode(entry, std::move(p), "divide_128_by_64",
        advanced_metadata(entry, "uint8_t", Storage{"registers", 0, 1},
            advanced_parameters({{"numerator_hi", "uint64_t", 0x10, 8}, {"numerator_lo", "uint64_t", 0x18, 8},
                                 {"divisor", "uint64_t", 0x20, 8}, {"out", "Div128 *", 0x28, 8}}), std::move(types)));
    ASSERT_TRUE(run);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedRestoringDivision128By64With65BitTrial",
                                     "divide_128_by_64", "A 128-step restoring division preserves the high trial bit.",
                                     {"divide_128_by_64", "return"});
    expect_raw_opcode(run->result, PcodeOpcode::int_less_equal, 1);
    expect_raw_opcode(run->result, PcodeOpcode::int_left, 3);
}


/// Verifies that signed-add and signed-subtract overflow each clamp before a narrower output clamp.
TEST(DecompilerLowPcode, AdvancedSignedFlagSaturationBeforeNarrowing) {
    constexpr std::uint64_t entry = 0x8a00;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage sum = r(0x80, 4), value = r(0x88, 4), flag = r(0x90, 1), negative = r(0x98, 1);
    p.label("entry");
    p.add(advanced_operation(PcodeOpcode::int_add, sum, {r(0x10, 4), r(0x18, 4)}));
    p.add(advanced_operation(PcodeOpcode::int_scarry, flag, {r(0x10, 4), r(0x18, 4)}));
    p.cbranch("add_overflow", flag);
    p.branch("subtract");
    p.label("add_overflow");
    p.add(low_pcode::INT_SLESS(negative, r(0x10, 4), k(0, 4)));
    p.cbranch("add_min", negative);
    p.add(low_pcode::COPY(sum, k(0x7fffffff, 4)));
    p.branch("subtract");
    p.label("add_min");
    p.add(low_pcode::COPY(sum, k(0x80000000, 4)));
    p.label("subtract");
    p.add(advanced_operation(PcodeOpcode::int_sub, value, {sum, r(0x20, 4)}));
    p.add(advanced_operation(PcodeOpcode::int_sborrow, flag, {sum, r(0x20, 4)}));
    p.cbranch("sub_overflow", flag);
    p.branch("clamp_byte");
    p.label("sub_overflow");
    p.add(low_pcode::INT_SLESS(negative, sum, k(0, 4)));
    p.cbranch("sub_min", negative);
    p.add(low_pcode::COPY(value, k(0x7fffffff, 4)));
    p.branch("clamp_byte");
    p.label("sub_min");
    p.add(low_pcode::COPY(value, k(0x80000000, 4)));
    p.label("clamp_byte");
    p.add(low_pcode::STORE(r(0x28), value, "data"));
    p.add(low_pcode::INT_SLESS(negative, value, k(0xffffff80, 4)));
    p.cbranch("byte_min", negative);
    p.add(low_pcode::INT_SLESS(flag, k(127, 4), value));
    p.cbranch("byte_max", flag);
    p.add(low_pcode::SUBPIECE(r(0xe0, 1), value, k(0, 4)));
    advanced_return(p, r(0xe0, 1));
    p.label("byte_min");
    p.add(low_pcode::COPY(r(0, 1), k(0x80, 1)));
    p.add(low_pcode::RETURN(k(0, 8)));
    p.label("byte_max");
    p.add(low_pcode::COPY(r(0, 1), k(0x7f, 1)));
    p.add(low_pcode::RETURN(k(0, 8)));
    const auto run = run_advanced_low_pcode(entry, std::move(p), "saturating_chain",
        advanced_metadata(entry, "int8_t", Storage{"registers", 0, 1},
            advanced_parameters({{"a", "int32", 0x10, 4}, {"b", "int32", 0x18, 4},
                                 {"c", "int32", 0x20, 4}, {"wide_out", "int32_t *", 0x28, 8}}),
            advanced_common_types()));
    ASSERT_TRUE(run);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedSignedFlagSaturationBeforeNarrowing",
                                     "saturating_chain", "Two signed overflow flags select 32-bit clamps before a signed-byte clamp.",
                                     {"saturating_chain", "return"});
    expect_raw_opcode(run->result, PcodeOpcode::int_scarry, 1);
    expect_raw_opcode(run->result, PcodeOpcode::int_sborrow, 1);
}

/// Verifies zero, half-word and cross-limb routes of a variable rotate over 128 bits.
TEST(DecompilerLowPcode, AdvancedRotate128WithWordBoundaryCounts) {
    constexpr std::uint64_t entry = 0x8c00;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage hi = r(0x80), lo = r(0x88), count = r(0x90), reduced = r(0x98);
    const Storage condition = r(0xa0, 1), other = r(0xa8);
    const Storage shift_hi = r(0xb0), shift_lo = r(0xb8), cross_hi = r(0xc0), cross_lo = r(0xc8);
    const Storage out = r(0x20), address = r(0xd0);
    p.label("entry");
    p.add(low_pcode::COPY(hi, r(0x10)));
    p.add(low_pcode::COPY(lo, r(0x18)));
    p.add(low_pcode::INT_AND(reduced, r(0x20), k(127)));
    p.add(low_pcode::INT_EQUAL(condition, reduced, k(0)));
    p.cbranch("store", condition);
    p.add(low_pcode::INT_LESSEQUAL(condition, k(64), reduced));
    p.cbranch("swap", condition);
    p.branch("cross");
    p.label("swap");
    p.add(low_pcode::COPY(other, hi));
    p.add(low_pcode::COPY(hi, lo));
    p.add(low_pcode::COPY(lo, other));
    p.add(low_pcode::INT_SUB(reduced, reduced, k(64)));
    p.add(low_pcode::INT_EQUAL(condition, reduced, k(0)));
    p.cbranch("store", condition);
    p.label("cross");
    p.add(low_pcode::INT_SUB(other, k(64), reduced));
    p.add(low_pcode::INT_LEFT(shift_hi, hi, reduced));
    p.add(low_pcode::INT_RIGHT(cross_hi, lo, other));
    p.add(low_pcode::INT_OR(shift_hi, shift_hi, cross_hi));
    p.add(low_pcode::INT_LEFT(shift_lo, lo, reduced));
    p.add(low_pcode::INT_RIGHT(cross_lo, hi, other));
    p.add(low_pcode::INT_OR(shift_lo, shift_lo, cross_lo));
    p.add(low_pcode::COPY(hi, shift_hi));
    p.add(low_pcode::COPY(lo, shift_lo));
    p.label("store");
    p.add(low_pcode::COPY(address, r(0x28)));
    p.add(low_pcode::STORE(address, hi, "data"));
    p.add(low_pcode::INT_ADD(address, address, k(8)));
    p.add(low_pcode::STORE(address, lo, "data"));
    p.add(low_pcode::PIECE(advanced_unique(0x10, 16), hi, lo));
    advanced_return(p, hi);
    TypeDescription pair;
    pair.name = "U128";
    pair.size = 16;
    pair.declaration = "struct U128 { uint64_t hi; uint64_t lo; };";
    pair.kind = TypeKind::structure;
    pair.signed_value = false;
    pair.fields = {{"hi", "uint64_t", 0}, {"lo", "uint64_t", 8}};
    auto types = advanced_common_types();
    types.push_back(pair);
    types.push_back(pointer_type("U128 *", "U128"));
    const auto run = run_advanced_low_pcode(entry, std::move(p), "rotate_128",
        advanced_metadata(entry, "uint64_t", Storage{"registers", 0, 8},
            advanced_parameters({{"hi", "uint64_t", 0x10, 8}, {"lo", "uint64_t", 0x18, 8},
                                 {"count", "uint64_t", 0x20, 8}, {"out", "U128 *", 0x28, 8}}),
            std::move(types)));
    ASSERT_TRUE(run);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedRotate128WithWordBoundaryCounts",
                                     "rotate_128", "A masked variable rotate crosses both 64-bit limbs.", {"rotate_128"});
    expect_raw_opcode(run->result, PcodeOpcode::int_right, 2);
    expect_raw_opcode(run->result, PcodeOpcode::int_left, 2);
}

/// Verifies that null, divisor and shift guards dominate the operations that can trap or become undefined.
TEST(DecompilerLowPcode, AdvancedGuardedSignedDivisionRemainderAndShift) {
    constexpr std::uint64_t entry = 0x8e00;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage condition = r(0x80, 1), value = r(0x88, 4), quotient = r(0x90, 4);
    const Storage remainder = r(0x98, 4), shifted = r(0xa0, 4), answer = r(0xa8, 4);
    p.label("entry");
    p.add(low_pcode::STORE(r(0x28), k(0, 1), "data"));
    p.add(low_pcode::INT_EQUAL(condition, r(0x10), k(0)));
    p.cbranch("null_error", condition);
    p.add(low_pcode::LOAD(value, r(0x10), "data"));
    p.add(low_pcode::INT_EQUAL(condition, r(0x18, 4), k(0, 4)));
    p.cbranch("divide_error", condition);
    p.add(low_pcode::INT_EQUAL(r(0xb0, 1), value, k(0x80000000, 4)));
    p.add(low_pcode::INT_EQUAL(r(0xb8, 1), r(0x18, 4), k(0xffffffff, 4)));
    p.add(low_pcode::BOOL_AND(condition, r(0xb0, 1), r(0xb8, 1)));
    p.cbranch("overflow_error", condition);
    p.add(low_pcode::INT_LESSEQUAL(condition, k(32, 4), r(0x20, 4)));
    p.cbranch("shift_error", condition);
    p.add(low_pcode::INT_SDIV(quotient, value, r(0x18, 4)));
    p.add(low_pcode::INT_SREM(remainder, value, r(0x18, 4)));
    p.add(low_pcode::INT_LEFT(shifted, quotient, r(0x20, 4)));
    p.add(low_pcode::INT_XOR(answer, shifted, remainder));
    advanced_return(p, answer);
    p.label("null_error");
    p.add(low_pcode::STORE(r(0x28), k(1, 1), "data"));
    p.add(low_pcode::COPY(r(0, 4), k(0, 4)));
    p.add(low_pcode::RETURN(k(0)));
    p.label("divide_error");
    p.add(low_pcode::STORE(r(0x28), k(2, 1), "data"));
    p.add(low_pcode::COPY(r(0, 4), k(0, 4)));
    p.add(low_pcode::RETURN(k(0)));
    p.label("overflow_error");
    p.add(low_pcode::STORE(r(0x28), k(3, 1), "data"));
    p.add(low_pcode::COPY(r(0, 4), k(0, 4)));
    p.add(low_pcode::RETURN(k(0)));
    p.label("shift_error");
    p.add(low_pcode::STORE(r(0x28), k(4, 1), "data"));
    p.add(low_pcode::COPY(r(0, 4), k(0, 4)));
    p.add(low_pcode::RETURN(k(0)));
    const auto run = run_advanced_low_pcode(entry, std::move(p), "guarded_arithmetic",
        advanced_metadata(entry, "uint32", Storage{"registers", 0, 4},
            advanced_parameters({{"input", "int32_t *", 0x10, 8}, {"divisor", "int32", 0x18, 4},
                                 {"shift", "uint32", 0x20, 4}, {"status", "uint8_t *", 0x28, 8}}),
            advanced_common_types()));
    ASSERT_TRUE(run);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedGuardedSignedDivisionRemainderAndShift",
                                     "guarded_arithmetic", "Ordered guards protect signed division, remainder and shift.",
                                     {"guarded_arithmetic", "/"});
    expect_raw_opcode(run->result, PcodeOpcode::int_sdiv, 1);
    expect_raw_opcode(run->result, PcodeOpcode::int_srem, 1);
}

/// Preserves forward or backward copy direction when movement overlaps and the checksum exposes iteration order.
TEST(DecompilerLowPcode, AdvancedOverlapSensitiveMoveWithOrderedChecksum) {
    constexpr std::uint64_t entry = 0x9000;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage hash = r(0x80, 4), index = r(0x88), condition = r(0x90, 1);
    const Storage distance = r(0x98), address = r(0xa0), byte = r(0xa8, 1), wide_byte = r(0xb0);
    p.label("entry");
    p.add(low_pcode::COPY(hash, k(0, 4)));
    p.add(low_pcode::INT_LESS(condition, r(0x20), r(0x18)));
    p.cbranch("check_overlap", condition);
    p.branch("forward_init");
    p.label("check_overlap");
    p.add(low_pcode::INT_SUB(distance, r(0x18), r(0x20)));
    p.add(low_pcode::INT_LESS(condition, distance, r(0x28)));
    p.cbranch("backward_init", condition);
    p.label("forward_init");
    p.add(low_pcode::COPY(index, k(0)));
    p.branch("forward_head");
    p.label("forward_head");
    p.add(low_pcode::INT_LESS(condition, index, r(0x28)));
    p.cbranch("forward_body", condition);
    p.branch("done");
    p.label("forward_body");
    p.add(low_pcode::INT_ADD(address, r(0x20), index));
    p.add(low_pcode::INT_ADD(address, r(0x10), address));
    p.add(low_pcode::LOAD(byte, address, "data"));
    p.add(low_pcode::INT_ADD(address, r(0x18), index));
    p.add(low_pcode::INT_ADD(address, r(0x10), address));
    p.add(low_pcode::STORE(address, byte, "data"));
    p.add(low_pcode::INT_ZEXT(wide_byte, byte));
    p.add(low_pcode::INT_MULT(hash, hash, k(33, 4)));
    p.add(low_pcode::INT_ADD(hash, hash, wide_byte));
    p.add(low_pcode::INT_ADD(index, index, k(1)));
    p.branch("forward_head");
    p.label("backward_init");
    p.add(low_pcode::COPY(index, r(0x28)));
    p.label("backward_head");
    p.add(low_pcode::INT_EQUAL(condition, index, k(0)));
    p.cbranch("done", condition);
    p.add(low_pcode::INT_SUB(index, index, k(1)));
    p.add(low_pcode::INT_ADD(address, r(0x20), index));
    p.add(low_pcode::INT_ADD(address, r(0x10), address));
    p.add(low_pcode::LOAD(byte, address, "data"));
    p.add(low_pcode::INT_ADD(address, r(0x18), index));
    p.add(low_pcode::INT_ADD(address, r(0x10), address));
    p.add(low_pcode::STORE(address, byte, "data"));
    p.add(low_pcode::INT_ZEXT(wide_byte, byte));
    p.add(low_pcode::INT_MULT(hash, hash, k(33, 4)));
    p.add(low_pcode::INT_ADD(hash, hash, wide_byte));
    p.branch("backward_head");
    p.label("done");
    advanced_return(p, hash);
    const auto run = run_advanced_low_pcode(entry, std::move(p), "overlap_move_hash",
        advanced_metadata(entry, "uint32", Storage{"registers", 0, 4},
            advanced_parameters({{"arena", "uint8_t *", 0x10, 8}, {"dst", "uint64_t", 0x18, 8},
                                 {"src", "uint64_t", 0x20, 8}, {"count", "uint64_t", 0x28, 8}}),
            advanced_common_types()));
    ASSERT_TRUE(run);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedOverlapSensitiveMoveWithOrderedChecksum",
                                     "overlap_move_hash", "Overlapping byte copies preserve direction and order-sensitive hash.",
                                     {"overlap_move_hash", "while"});
    expect_raw_opcode(run->result, PcodeOpcode::load, 2);
    expect_raw_opcode(run->result, PcodeOpcode::store, 2);
}

/// Runs one signed-field replacement in little-endian and big-endian data spaces.
TEST(DecompilerLowPcode, AdvancedEndianAwareUnalignedSignedFieldRmw) {
    const auto make_run = [](std::uint64_t entry, bool big_endian) -> std::optional<AdvancedLowPcodeRun> {
        const auto r = advanced_reg;
        const auto k = advanced_const;
        AdvancedLowPcodeProgram p(entry);
        const Storage first = r(0x80), last = r(0x88), word = r(0x90, 4);
        const Storage raw = r(0x98, 4), sign = r(0xa0, 4), bits = r(0xa8, 4);
        const Storage kept = r(0xb0, 4), updated = r(0xb8, 4), low = r(0xc0, 2), high = r(0xc8, 2);
        const Storage condition = r(0xd0, 1), shifted = r(0xd8, 4), result = r(0xe0, 4);
        p.label("entry");
        p.add(low_pcode::INT_ADD(first, r(0x10), k(1)));
        p.add(low_pcode::INT_ADD(last, r(0x10), k(3)));
        p.add(low_pcode::LOAD(low, first, "data"));
        p.add(low_pcode::LOAD(high, last, "data"));
        if (big_endian) {
            p.add(low_pcode::PIECE(word, low, high));
        } else {
            p.add(low_pcode::PIECE(word, high, low));
        }
        p.add(low_pcode::INT_RIGHT(raw, word, k(7, 4)));
        p.add(low_pcode::INT_AND(raw, raw, k(0x1fff, 4)));
        p.add(low_pcode::INT_LEFT(sign, raw, k(19, 4)));
        p.add(low_pcode::INT_SRIGHT(sign, sign, k(19, 4)));
        p.add(low_pcode::INT_AND(bits, r(0x18, 4), k(0x1fff, 4)));
        p.add(low_pcode::INT_LEFT(bits, bits, k(7, 4)));
        p.add(low_pcode::INT_AND(kept, word, k(0xfff0007f, 4)));
        p.add(low_pcode::INT_OR(updated, kept, bits));
        p.add(low_pcode::SUBPIECE(low, updated, k(0, 4)));
        p.add(low_pcode::SUBPIECE(high, updated, k(2, 4)));
        if (big_endian) {
            p.add(low_pcode::STORE(first, high, "data"));
            p.add(low_pcode::STORE(last, low, "data"));
        } else {
            p.add(low_pcode::STORE(first, low, "data"));
            p.add(low_pcode::STORE(last, high, "data"));
        }
        advanced_return(p, sign);
        auto run = run_advanced_low_pcode(entry, std::move(p), "replace_signed13",
            advanced_metadata(entry, "int32", Storage{"registers", 0, 4},
                advanced_parameters({{"base", "uint8_t *", 0x10, 8}, {"replacement", "int32", 0x18, 4}}),
                advanced_common_types()), big_endian);
        return run;
    };
    const auto little = make_run(0x9200, false);
    ASSERT_TRUE(little);
    expect_advanced_low_pcode_report(*little, "DirectLowPcodeAdvancedEndianAwareUnalignedSignedFieldRmwLittle",
                                     "replace_signed13", "Little-endian unaligned signed 13-bit field replacement.",
                                     {"replace_signed13", "return"});
    const auto big = make_run(0x9300, true);
    ASSERT_TRUE(big);
    expect_advanced_low_pcode_report(*big, "DirectLowPcodeAdvancedEndianAwareUnalignedSignedFieldRmwBig",
                                     "replace_signed13", "Big-endian unaligned signed 13-bit field replacement.",
                                     {"replace_signed13", "return"});
    expect_raw_opcode(little->result, PcodeOpcode::piece, 1);
    expect_raw_opcode(big->result, PcodeOpcode::piece, 1);
}

/// Carries an escaped stack object through a partial write performed by an opaque direct call.
/// The interior pointer aliases two adjacent words in a frame reserved by Low P-Code, and the caller reloads both
/// words after CALL because the provider call contract invalidates memory. The old first word is separately saved
/// in frame storage so no undocumented scratch-register preservation becomes part of the test's semantics.
TEST(DecompilerLowPcode, AdvancedEscapedStackObjectPartialWriteAcrossOpaqueCall) {
    constexpr std::uint64_t entry = 0x9400;
    constexpr std::uint64_t mutate_address = 0xa400;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage address = r(0x80), local = r(0x88), low_after = r(0x90), high_after = r(0x98);
    const Storage saved = r(0xa0), result = r(0xa8), interior = r(0xb0), mode = r(0xb8, 4);
    p.label("entry");
    p.add(low_pcode::INT_SUB(r(8), r(8), k(32)));
    p.add(low_pcode::COPY(local, r(8)));
    p.add(low_pcode::STORE(local, r(0x18), "data"));
    p.add(low_pcode::INT_ADD(address, local, k(8)));
    p.add(low_pcode::STORE(address, r(0x20), "data"));
    p.add(low_pcode::INT_ADD(address, local, k(16)));
    p.add(low_pcode::STORE(address, r(0x18), "data"));
    p.add(low_pcode::INT_ADD(interior, local, k(3)));
    p.add(low_pcode::COPY(r(0x10), interior));
    p.add(low_pcode::COPY(mode, r(0x28, 4)));
    p.add(low_pcode::COPY(r(0x18, 4), mode));
    p.add(advanced_effect(PcodeOpcode::call, {Storage{"program", mutate_address, 8}}));
    p.add(low_pcode::COPY(local, r(8)));
    p.add(low_pcode::LOAD(low_after, local, "data"));
    p.add(low_pcode::INT_ADD(address, local, k(8)));
    p.add(low_pcode::LOAD(high_after, address, "data"));
    p.add(low_pcode::INT_ADD(address, local, k(16)));
    p.add(low_pcode::LOAD(saved, address, "data"));
    p.add(low_pcode::INT_XOR(result, low_after, saved));
    p.add(low_pcode::INT_XOR(result, result, high_after));
    p.add(low_pcode::INT_ADD(r(8), r(8), k(32)));
    advanced_return(p, result);

    auto mutate = make_prototype(
        "generic_lowpcode_cc", "void", std::nullopt,
        advanced_parameters({{"bytes", "uint8_t *", 0x10, 8}, {"mode", "uint32", 0x18, 4}}));
    const SymbolDescription mutate_symbol{mutate_address, "mutate_escaped_bytes", "", SymbolKind::function};
    const auto run = run_advanced_low_pcode(
        entry, std::move(p), "escaped_stack_object",
        advanced_metadata(entry, "uint64_t", Storage{"registers", 0, 8},
                          advanced_parameters({{"low", "uint64_t", 0x18, 8}, {"high", "uint64_t", 0x20, 8},
                                               {"mode", "uint32", 0x28, 4}}),
                          advanced_common_types(), {{mutate_address, std::move(mutate)}}, {mutate_symbol}));
    ASSERT_TRUE(run);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedEscapedStackObjectPartialWriteAcrossOpaqueCall",
                                     "escaped_stack_object",
                                     "An interior stack pointer escapes through a call that invalidates overlapping bytes.",
                                     {"escaped_stack_object", "mutate_escaped_bytes", "return"});
    expect_raw_opcode(run->result, PcodeOpcode::call, 1);
    expect_raw_opcode(run->result, PcodeOpcode::load, 3);
    expect_raw_opcode(run->result, PcodeOpcode::store, 3);
}

/// Preserves repeated device reads and the acknowledgment write in a bounded volatile polling loop.
/// The status loads intentionally use the same address twice so volatile memory metadata makes both observations
/// externally visible to analysis. This case verifies provider attributes and generated control flow; it does not
/// claim a simulated hardware event trace because the integration harness has no Low P-Code execution oracle.
TEST(DecompilerLowPcode, AdvancedVolatilePollingReadReadAckReadOrdering) {
    constexpr std::uint64_t entry = 0x9600;
    constexpr std::uint64_t status_address = 0x2000;
    constexpr std::uint64_t data_address = 0x2010;
    constexpr std::uint64_t ack_address = 0x2014;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage budget = r(0x80, 4), first = r(0x90, 4), second = r(0x98, 4);
    const Storage first_mask = r(0xa0, 4), second_mask = r(0xa8, 4), first_ready = r(0xb0, 1);
    const Storage second_ready = r(0xb8, 1), ready = r(0xc0, 1), value = r(0xc8, 4);
    const Storage token = r(0xd0, 4), final_status = r(0xd8, 4), result = r(0xe0, 4);
    p.label("entry");
    p.add(low_pcode::COPY(budget, r(0x10, 4)));
    p.label("poll_head");
    p.add(low_pcode::INT_EQUAL(ready, budget, k(0, 4)));
    p.cbranch("timeout", ready);
    p.add(low_pcode::INT_SUB(budget, budget, k(1, 4)));
    p.add(low_pcode::LOAD(first, k(status_address), "data"));
    p.add(low_pcode::LOAD(second, k(status_address), "data"));
    p.add(low_pcode::INT_AND(first_mask, first, k(1, 4)));
    p.add(low_pcode::INT_AND(second_mask, second, k(2, 4)));
    p.add(low_pcode::INT_NOTEQUAL(first_ready, first_mask, k(0, 4)));
    p.add(low_pcode::INT_NOTEQUAL(second_ready, second_mask, k(0, 4)));
    p.add(low_pcode::BOOL_AND(ready, first_ready, second_ready));
    p.cbranch("success", ready);
    p.branch("poll_head");
    p.label("success");
    p.add(low_pcode::LOAD(value, k(data_address), "data"));
    p.add(low_pcode::INT_XOR(token, first, second));
    p.add(low_pcode::STORE(k(ack_address), token, "data"));
    p.add(low_pcode::LOAD(final_status, k(status_address), "data"));
    p.add(low_pcode::INT_XOR(result, value, final_status));
    advanced_return(p, result);
    p.label("timeout");
    advanced_return(p, k(0, 4));

    auto types = advanced_common_types();
    std::vector<SymbolDescription> symbols;
    for (const auto& [address, name] :
         std::array<std::pair<std::uint64_t, std::string_view>, 3>{{{status_address, "status"},
                                                                   {data_address, "data_register"},
                                                                   {ack_address, "ack"}}}) {
        symbols.push_back(SymbolDescription{address, std::string(name), "", SymbolKind::data, 4, "uint32",
                                            false, DisplayFormat::none, "data"});
    }
    auto providers = advanced_metadata(entry, "uint32", Storage{"registers", 0, 4},
                                       advanced_parameters({{"budget", "uint32", 0x10, 4}}), std::move(types), {},
                                       std::move(symbols));
    providers.memory = std::make_shared<SparseMemory>(
        0, std::vector<std::uint8_t>(0x4000),
        std::vector<MemoryRangeDescription>{{"data", status_address, 4}, {"data", data_address, 4},
                                            {"data", ack_address, 4}});
    const auto run = run_advanced_low_pcode(entry, std::move(p), "poll_device", std::move(providers));
    ASSERT_TRUE(run);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedVolatilePollingReadReadAckReadOrdering",
                                     "poll_device", "Volatile polling retains duplicate status reads and acknowledgment order.",
                                     {"poll_device", "status", "ack", "while"});
    expect_raw_opcode(run->result, PcodeOpcode::load, 4);
    expect_raw_opcode(run->result, PcodeOpcode::store, 1);
}

/// Distinguishes quiet NaNs, signed zero and differences erased by a float32 rounding step.
/// Same-width COPY exposes IEEE sign bits only after both values compare as zero; every normal difference is
/// narrowed and widened before any reciprocal, so transformations must preserve both conversion width and guards.
TEST(DecompilerLowPcode, AdvancedIeeeNaNSignedZeroAndNarrowedDifference) {
    constexpr std::uint64_t entry = 0x9800;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage nan_x = r(0x80, 1), nan_y = r(0x88, 1), nan_any = r(0x90, 1);
    const Storage zero_x = r(0x98, 1), zero_y = r(0xa0, 1), both_zero = r(0xa8, 1);
    const Storage diff = r(0xb0), narrow = r(0xb8, 4), wide = r(0xc0);
    const Storage zero = r(0xc8, 1), reciprocal = r(0xd0), negative = r(0xd8, 1);
    const Storage bits_x = r(0xe0), bits_y = r(0xe8), sign_x = r(0xf0), sign_y = r(0xf8);
    const Storage tag = r(0x100), result = r(0x108, 4);
    p.label("entry");
    p.add(advanced_operation(PcodeOpcode::float_nan, nan_x, {r(0x10)}));
    p.add(advanced_operation(PcodeOpcode::float_nan, nan_y, {r(0x18)}));
    p.add(low_pcode::BOOL_OR(nan_any, nan_x, nan_y));
    p.cbranch("input_nan", nan_any);
    p.add(low_pcode::FLOAT_EQUAL(zero_x, r(0x10), k(0, 8)));
    p.add(low_pcode::FLOAT_EQUAL(zero_y, r(0x18), k(0, 8)));
    p.add(low_pcode::BOOL_AND(both_zero, zero_x, zero_y));
    p.cbranch("zeros", both_zero);
    p.add(low_pcode::FLOAT_SUB(diff, r(0x10), r(0x18)));
    p.add(low_pcode::FLOAT2FLOAT(narrow, diff));
    p.add(low_pcode::FLOAT2FLOAT(wide, narrow));
    p.add(advanced_operation(PcodeOpcode::float_nan, nan_any, {wide}));
    p.cbranch("derived_nan", nan_any);
    p.add(low_pcode::FLOAT_EQUAL(zero, wide, k(0, 8)));
    p.cbranch("rounded_zero", zero);
    p.add(low_pcode::FLOAT_DIV(reciprocal, k(0x3ff0000000000000ULL, 8), wide));
    p.add(low_pcode::FLOAT_LESS(negative, reciprocal, k(0, 8)));
    p.cbranch("negative_result", negative);
    advanced_return(p, k(4, 4));
    p.label("negative_result");
    advanced_return(p, k(5, 4));
    p.label("zeros");
    p.add(low_pcode::COPY(bits_x, r(0x10)));
    p.add(low_pcode::COPY(bits_y, r(0x18)));
    p.add(low_pcode::INT_RIGHT(sign_x, bits_x, k(63, 4)));
    p.add(low_pcode::INT_RIGHT(sign_y, bits_y, k(63, 4)));
    p.add(low_pcode::INT_LEFT(tag, sign_x, k(1, 4)));
    p.add(low_pcode::INT_ADD(tag, tag, sign_y));
    p.add(low_pcode::INT_ADD(tag, tag, k(10, 8)));
    p.add(low_pcode::SUBPIECE(result, tag, k(0, 4)));
    advanced_return(p, result);
    p.label("input_nan");
    advanced_return(p, k(3, 4));
    p.label("rounded_zero");
    advanced_return(p, k(6, 4));
    p.label("derived_nan");
    advanced_return(p, k(7, 4));

    auto types = advanced_common_types();
    types.push_back(floating_type("float32", 4));
    const auto run = run_advanced_low_pcode(
        entry, std::move(p), "classify_difference",
        advanced_metadata(entry, "uint32", Storage{"registers", 0, 4},
                          advanced_parameters({{"x", "float64", 0x10, 8}, {"y", "float64", 0x18, 8}}),
                          std::move(types)));
    ASSERT_TRUE(run);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedIeeeNaNSignedZeroAndNarrowedDifference",
                                     "classify_difference",
                                     "IEEE classification preserves NaN guards, zero signs and binary32 narrowing.",
                                     {"classify_difference", "return"});
    expect_raw_opcode(run->result, PcodeOpcode::float_nan, 3);
    expect_raw_opcode(run->result, PcodeOpcode::float_float_to_float, 2);
    expect_raw_opcode(run->result, PcodeOpcode::float_div, 1);
}

/// Recovers an eight-way signed sparse switch from a read-only table, including shared fallthrough and loop exits.
/// The table stores actual code-space addresses for keys -3 through 4, while an unsigned normalized-index guard
/// excludes every negative outlier and every positive outlier before the indirect branch can read a table entry.
TEST(DecompilerLowPcode, AdvancedSignedSparseSwitchFallthroughInsideLoop) {
    constexpr std::uint64_t entry = 0x9a00;
    constexpr std::uint64_t table_address = 0x2100;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage index = r(0x80), acc = r(0x88, 4), condition = r(0x90, 1);
    const Storage pointer = r(0x98), code = r(0xa0, 1), key = r(0xa8, 4), normalized = r(0xb0, 4);
    const Storage outside = r(0xb8, 1), wide_index = r(0xc0), offset = r(0xc8), target = r(0xd0);
    const Storage word = r(0xd8, 4);
    p.label("entry");
    p.add(low_pcode::COPY(index, k(0)));
    p.add(low_pcode::COPY(acc, r(0x20, 4)));
    p.branch("loop_head");
    p.label("loop_head");
    p.add(low_pcode::INT_LESS(condition, index, r(0x18)));
    p.cbranch("loop_body", condition);
    p.branch("done");
    p.label("loop_body");
    p.add(low_pcode::INT_ADD(pointer, r(0x10), index));
    p.add(low_pcode::LOAD(code, pointer, "data"));
    p.add(low_pcode::INT_SEXT(key, code));
    p.add(low_pcode::INT_ADD(normalized, key, k(3, 4)));
    p.add(low_pcode::INT_LESS(outside, k(7, 4), normalized));
    p.cbranch("default_case", outside);
    p.add(low_pcode::INT_ZEXT(wide_index, normalized));
    p.add(low_pcode::INT_LEFT(offset, wide_index, k(3, 4)));
    p.add(low_pcode::INT_ADD(pointer, k(table_address), offset));
    p.add(low_pcode::LOAD(target, pointer, "data"));
    p.add(advanced_effect(PcodeOpcode::branch_ind, {target}));
    p.label("case_a");
    p.add(low_pcode::INT_ADD(acc, acc, k(10, 4)));
    p.branch("case_b");
    p.label("case_b");
    p.add(low_pcode::INT_XOR(acc, acc, k(5, 4)));
    p.branch("post_switch");
    p.label("case_c");
    p.branch("increment");
    p.label("case_d");
    p.branch("done");
    p.label("case_e");
    p.add(low_pcode::INT_SUB(acc, acc, k(7, 4)));
    p.branch("case_f");
    p.label("case_f");
    p.add(low_pcode::SUBPIECE(word, index, k(0, 4)));
    p.add(low_pcode::INT_ADD(acc, acc, word));
    p.branch("post_switch");
    p.label("default_case");
    p.add(low_pcode::INT_XOR(acc, acc, k(255, 4)));
    p.label("post_switch");
    p.add(low_pcode::INT_MULT(acc, acc, k(3, 4)));
    p.add(low_pcode::INT_ADD(acc, acc, k(1, 4)));
    p.label("increment");
    p.add(low_pcode::INT_ADD(index, index, k(1, 8)));
    p.branch("loop_head");
    p.label("done");
    advanced_return(p, acc);

    const std::array<std::uint64_t, 8> targets{p.address_for_label("case_a"), p.address_for_label("case_a"),
                                               p.address_for_label("case_b"), p.address_for_label("case_c"),
                                               p.address_for_label("case_c"), p.address_for_label("case_d"),
                                               p.address_for_label("case_e"), p.address_for_label("case_f")};
    std::vector<std::uint8_t> image(0x4000);
    for (std::size_t index_value = 0; index_value < targets.size(); ++index_value) {
        // Generic data space is little-endian here, so the table bytes encode the exact eight-byte code addresses.
        for (std::size_t byte = 0; byte < sizeof(std::uint64_t); ++byte) {
            image[table_address + index_value * sizeof(std::uint64_t) + byte] =
                static_cast<std::uint8_t>(targets[index_value] >> (byte * 8U));
        }
    }
    auto jump_array = array_type("SwitchTargets", "uint64_t", 8, 8);
    auto types = advanced_common_types();
    types.push_back(jump_array);
    SymbolDescription table_symbol{table_address, "switch_targets", "", SymbolKind::data, 64, "SwitchTargets",
                                   true, DisplayFormat::none, "data"};
    auto providers = advanced_metadata(
        entry, "uint32", Storage{"registers", 0, 4},
        advanced_parameters({{"codes", "int8_t *", 0x10, 8}, {"count", "uint64_t", 0x18, 8},
                             {"seed", "uint32", 0x20, 4}}),
        std::move(types), {}, {table_symbol});
    providers.memory = std::make_shared<SparseMemory>(0, std::move(image));
    telemetry::SpanCaptureScope spans;
    const auto run = run_advanced_low_pcode(entry, std::move(p), "dispatch_codes", std::move(providers));
    ASSERT_TRUE(run);
    expect_native_stage_profile(spans);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedSignedSparseSwitchFallthroughInsideLoop",
                                     "dispatch_codes",
                                     "A signed sparse indirect switch shares destinations and exits an enclosing loop.",
                                     {"dispatch_codes", "switch", "case -3"});
    expect_raw_opcode(run->result, PcodeOpcode::branch_ind, 1);
    expect_raw_opcode(run->result, PcodeOpcode::int_sext, 1);

    const auto jump_table_span = std::ranges::find(
        spans.spans(), "decompiler.jump_table_recovery", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(jump_table_span, spans.spans().end());
    const auto recovery_mode = std::ranges::find(jump_table_span->attributes,
                                                 "recode.decompiler.jump_table.recovery_mode",
                                                 &telemetry::Field::key);
    ASSERT_NE(recovery_mode, jump_table_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&recovery_mode->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&recovery_mode->value), "recovered");
    const auto case_count = std::ranges::find(jump_table_span->attributes,
                                              "recode.decompiler.jump_table.case_count", &telemetry::Field::key);
    ASSERT_NE(case_count, jump_table_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&case_count->value), nullptr);
    EXPECT_GT(*std::get_if<std::int64_t>(&case_count->value), 0);
}

/// Joins two hidden-structure-return calls, preserves frame state across them, and terminates one route via no-return.
/// Both factories write the same 24-byte stack buffer and receive an alias to mutable input; the caller reloads its
/// pre-call scalar and pointer from frame slots, then combines the returned fields with the post-call input value.
/// The fatal branch is followed by an intentionally unreachable write so the no-return edge is observable.
TEST(DecompilerLowPcode, AdvancedHiddenStructureReturnJoinWithNoReturnExit) {
    telemetry::DiagnosticCaptureScope diagnostics;
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x9c00;
    constexpr std::uint64_t make_zero_address = 0xa500;
    constexpr std::uint64_t make_one_address = 0xa600;
    constexpr std::uint64_t fatal_address = 0xa700;
    constexpr std::uint64_t forbidden_address = 0x3300;
    const auto r = advanced_reg;
    const auto k = advanced_const;
    AdvancedLowPcodeProgram p(entry);
    const Storage local = r(0x80), address = r(0x88), input_saved = r(0x90), before = r(0x98);
    const Storage condition = r(0xa0, 1), status = r(0xa8, 4), lo = r(0xb0), hi = r(0xb8);
    const Storage returned_tag = r(0xc0, 1), signed_tag = r(0xc8), after = r(0xd0);
    const Storage result = r(0xd8), tag_argument = r(0xe0), tag_byte = r(0xe8, 1);
    p.label("entry");
    p.add(low_pcode::INT_SUB(r(8), r(8), k(48)));
    p.add(low_pcode::COPY(local, r(8)));
    p.add(low_pcode::INT_ADD(address, local, k(32)));
    p.add(low_pcode::STORE(address, r(0x10), "data"));
    p.add(low_pcode::INT_ADD(address, local, k(24)));
    p.add(low_pcode::STORE(address, r(0x18, 1), "data"));
    p.add(low_pcode::LOAD(before, r(0x10), "data"));
    p.add(low_pcode::INT_ADD(address, local, k(40)));
    p.add(low_pcode::STORE(address, before, "data"));
    p.add(low_pcode::INT_NOTEQUAL(condition, r(0x20, 1), k(0, 1)));
    p.cbranch("factory_one", condition);
    p.label("factory_zero");
    p.add(low_pcode::COPY(local, r(8)));
    p.add(low_pcode::COPY(r(0x10), local));
    p.add(low_pcode::INT_ADD(address, local, k(32)));
    p.add(low_pcode::LOAD(input_saved, address, "data"));
    p.add(low_pcode::COPY(r(0x18), input_saved));
    p.add(low_pcode::INT_ADD(address, local, k(40)));
    p.add(low_pcode::LOAD(before, address, "data"));
    p.add(low_pcode::COPY(r(0x20), before));
    p.add(low_pcode::INT_ADD(address, local, k(24)));
    p.add(low_pcode::LOAD(tag_byte, address, "data"));
    p.add(low_pcode::INT_SEXT(tag_argument, tag_byte));
    p.add(low_pcode::COPY(r(0x28, 4), tag_argument));
    p.add(advanced_effect(PcodeOpcode::call, {Storage{"program", make_zero_address, 8}}));
    p.branch("joined");
    p.label("factory_one");
    p.add(low_pcode::COPY(local, r(8)));
    p.add(low_pcode::COPY(r(0x10), local));
    p.add(low_pcode::INT_ADD(address, local, k(32)));
    p.add(low_pcode::LOAD(input_saved, address, "data"));
    p.add(low_pcode::COPY(r(0x18), input_saved));
    p.add(low_pcode::INT_ADD(address, local, k(40)));
    p.add(low_pcode::LOAD(before, address, "data"));
    p.add(low_pcode::COPY(r(0x20), before));
    p.add(low_pcode::INT_ADD(address, local, k(24)));
    p.add(low_pcode::LOAD(tag_byte, address, "data"));
    p.add(low_pcode::INT_SEXT(tag_argument, tag_byte));
    p.add(low_pcode::COPY(r(0x28, 4), tag_argument));
    p.add(advanced_effect(PcodeOpcode::call, {Storage{"program", make_one_address, 8}}));
    p.label("joined");
    p.add(low_pcode::COPY(local, r(8)));
    p.add(low_pcode::INT_ADD(address, local, k(32)));
    p.add(low_pcode::LOAD(input_saved, address, "data"));
    p.add(low_pcode::INT_ADD(address, local, k(40)));
    p.add(low_pcode::LOAD(before, address, "data"));
    p.add(low_pcode::INT_ADD(address, local, k(16)));
    p.add(low_pcode::LOAD(status, address, "data"));
    p.add(low_pcode::INT_EQUAL(condition, status, k(255, 4)));
    p.cbranch("failure", condition);
    p.add(low_pcode::LOAD(lo, local, "data"));
    p.add(low_pcode::INT_ADD(address, local, k(8)));
    p.add(low_pcode::LOAD(hi, address, "data"));
    p.add(low_pcode::INT_ADD(address, local, k(20)));
    p.add(low_pcode::LOAD(returned_tag, address, "data"));
    p.add(low_pcode::INT_SEXT(signed_tag, returned_tag));
    p.add(low_pcode::LOAD(after, input_saved, "data"));
    p.add(low_pcode::INT_XOR(result, before, after));
    p.add(low_pcode::INT_XOR(result, result, lo));
    p.add(low_pcode::INT_XOR(result, result, hi));
    p.add(low_pcode::INT_XOR(result, result, signed_tag));
    p.add(low_pcode::INT_ADD(r(8), r(8), k(48)));
    advanced_return(p, result);
    p.label("failure");
    p.add(advanced_effect(PcodeOpcode::call, {Storage{"program", fatal_address, 8}}));
    p.add(low_pcode::STORE(k(forbidden_address), k(1, 1), "data"));
    p.add(low_pcode::RETURN(k(0, 8)));

    TypeDescription record;
    record.name = "FactoryRecord";
    record.size = 24;
    record.declaration = "struct FactoryRecord { uint64_t lo; uint64_t hi; uint32_t status; int8_t tag; };";
    record.kind = TypeKind::structure;
    record.signed_value = false;
    record.fields = {{"lo", "uint64_t", 0}, {"hi", "uint64_t", 8}, {"status", "uint32", 16},
                     {"tag", "int8_t", 20}};
    auto types = advanced_common_types();
    types.push_back(record);
    types.push_back(pointer_type("FactoryRecord *", "FactoryRecord"));

    // Both factories share one hidden-return ABI while retaining independently addressable direct-call metadata.
    const auto factory_prototype = [&]() {
        auto prototype = make_prototype(
            "generic_lowpcode_cc", "FactoryRecord", std::nullopt,
            advanced_parameters({{"input", "FactoryRecord *", 0x18, 8}, {"before", "uint64_t", 0x20, 8},
                                 {"tag", "int32", 0x28, 4}}));
        prototype.hidden_return_storage = Storage{"registers", 0x10, 8};
        return prototype;
    };
    auto fatal = make_prototype("generic_lowpcode_cc", "void", std::nullopt, {});
    fatal.no_return = true;
    const std::vector<std::pair<std::uint64_t, PrototypeDescription>> callees{
        {make_zero_address, factory_prototype()}, {make_one_address, factory_prototype()}, {fatal_address, fatal}};
    const std::vector<SymbolDescription> symbols{
        SymbolDescription{make_zero_address, "make_zero", "", SymbolKind::function},
        SymbolDescription{make_one_address, "make_one", "", SymbolKind::function},
        SymbolDescription{fatal_address, "fatal", "", SymbolKind::function},
        SymbolDescription{forbidden_address, "forbidden_sink", "", SymbolKind::data, 1, "uint8_t"}};
    const auto run = run_advanced_low_pcode(
        entry, std::move(p), "joined_return",
        advanced_metadata(entry, "uint64_t", Storage{"registers", 0, 8},
                          advanced_parameters({{"input", "FactoryRecord *", 0x10, 8}, {"tag", "int8_t", 0x18, 1},
                                               {"choose", "uint8_t", 0x20, 1}}),
                          std::move(types), callees, symbols));
    ASSERT_TRUE(run);
    expect_native_stage_profile(spans);
    expect_advanced_low_pcode_report(*run, "DirectLowPcodeAdvancedHiddenStructureReturnJoinWithNoReturnExit",
                                     "joined_return",
                                     "Conditional hidden structure returns share a join while fatal exits remain terminal.",
                                     {"joined_return", "make_zero", "make_one", "fatal", "return"});
    EXPECT_EQ(run->result.c_source.find("forbidden_sink"), std::string::npos);
    expect_raw_opcode(run->result, PcodeOpcode::call, 3);
    expect_raw_opcode(run->result, PcodeOpcode::int_sext, 2);

    // The hidden-return fixture exercises type recovery on a larger ABI-driven graph than the single-op baseline.
    const bool type_summary_recorded = std::ranges::any_of(
        spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "decompiler.type_recovery.summary";
        });
    EXPECT_TRUE(type_summary_recorded);

    // The no-return edge is a bounded native recovery decision, so retain its readable category as a DEBUG span event.
    const bool no_return_decision_recorded = std::ranges::any_of(diagnostics.span_events(), [](const auto& event) {
        if (event.name != "decompiler.flow.decision")
            return false;
        const auto kind = std::ranges::find_if(event.fields, [](const telemetry::Field& field) {
            return field.key == "recode.decompiler.flow.decision.kind";
        });
        const auto severity = std::ranges::find_if(event.fields, [](const telemetry::Field& field) {
            return field.key == "recode.log.severity";
        });
        return kind != event.fields.end() && std::get_if<std::string>(&kind->value) != nullptr &&
               *std::get_if<std::string>(&kind->value) == "no_return_call" && severity != event.fields.end() &&
               std::get_if<std::string>(&severity->value) != nullptr &&
               *std::get_if<std::string>(&severity->value) == "DEBUG";
    });
    EXPECT_TRUE(no_return_decision_recorded);
}

/// Verifies that a warning written into generated C survives the configured log floor and has a typed span event.
TEST(DecompilerTelemetry, OutputFlowWarningHasRequiredLogAndSpanEvent) {
    telemetry::DiagnosticCaptureScope diagnostics;
    AdvancedLowPcodeProgram program{0x100};
    program.add(low_pcode::BRANCH(low_pcode::constant(0x5000, 8)), "branch_out_of_function");

    // The destination is outside the one-instruction body, forcing the native flow-recovery warning path.
    const auto run = run_advanced_low_pcode(0x100, std::move(program), "out_of_bounds_telemetry", {});
    ASSERT_TRUE(run.has_value());
    expect_output_warning_parity(*run, diagnostics, "WARNING: Function flows out of bounds", "flow.out_of_bounds",
                                 "out_of_bounds_telemetry", "0x100");
}

/// Verifies a configured instruction cap emits the exact truncation warning through every required channel.
TEST(DecompilerTelemetry, TruncatedFlowWarningHasRequiredLogAndSpanEvent) {
    telemetry::DiagnosticCaptureScope diagnostics;
    AdvancedLowPcodeProgram program{0x120};
    program.branch("body");
    program.label("body");
    advanced_return(program, advanced_const(7, 4));
    ProviderContext providers;
    providers.analysis_options.maximum_instructions = 1;
    providers.analysis_options.instruction_limit_error = false;

    const auto run = run_advanced_low_pcode(0x120, std::move(program), "truncated_flow_telemetry", std::move(providers));
    ASSERT_TRUE(run.has_value());
    expect_output_warning_parity(*run, diagnostics,
                                 "WARNING: Exceeded maximum allowable instructions: Some flow is truncated",
                                 "flow.instruction_limit", "truncated_flow_telemetry", "0x120");
}

/// Verifies an unimplemented instruction recovered as an artificial halt has a matching warning comment and telemetry.
TEST(DecompilerTelemetry, UnimplementedInstructionWarningHasRequiredLogAndSpanEvent) {
    telemetry::DiagnosticCaptureScope diagnostics;
    constexpr std::uint64_t entry = 0x130;
    const auto decode_count = std::make_shared<std::atomic_uint>();
    auto provider = std::make_shared<CallbackPcodeProvider>([decode_count, entry](std::uint64_t address)
                                                                -> std::expected<Instruction, ProviderError> {
        if (address == entry && decode_count->fetch_add(1) == 1U) {
            throw ghidra::UnimplError("Test provider cannot translate this instruction", 1);
        }
        return Instruction{address, 1, "LOW_PCODE", "fallback_return", {low_pcode::RETURN(advanced_const(0, 8))}};
    });
    ProviderContext providers;
    providers.pcode = std::move(provider);
    providers.memory = std::make_shared<SparseMemory>(entry, std::vector<std::uint8_t>{0});
    Decompiler decompiler(advanced_low_pcode_architecture(), providers);

    const DecompilationResult result = decompiler.decompile(FunctionDescription{"unimplemented_telemetry", entry, entry + 1});
    const AdvancedLowPcodeRun run{std::move(providers), result, entry, 1};
    expect_output_warning_parity(run, diagnostics, "WARNING: Control flow encountered unimplemented instructions",
                                 "flow.unimplemented_instruction", "unimplemented_telemetry", "0x130");
}

/// Verifies a provider decode failure inside the claimed function body becomes a bad-instruction warning, not a silent gap.
TEST(DecompilerTelemetry, BadInstructionWarningHasRequiredLogAndSpanEvent) {
    telemetry::DiagnosticCaptureScope diagnostics;
    constexpr std::uint64_t entry = 0x160;
    const auto entry_decode_count = std::make_shared<std::atomic_uint>();
    ProviderContext providers;
    providers.pcode = std::make_shared<CallbackPcodeProvider>([entry_decode_count, entry](std::uint64_t address)
                                                                  -> std::expected<Instruction, ProviderError> {
        if (address == entry) {
            if (entry_decode_count->fetch_add(1) == 1U) {
                return std::unexpected(ProviderError{"Synthetic decode failure while native flow follows the function"});
            }
            return Instruction{address, 1, "LOW_PCODE", "branch_to_missing_instruction",
                               {low_pcode::BRANCH(advanced_const(entry + 2))}};
        }
        return Instruction{address, 1, "LOW_PCODE", "fallback_return", {low_pcode::RETURN(advanced_const(0, 8))}};
    });
    providers.memory = std::make_shared<SparseMemory>(entry, std::vector<std::uint8_t>{0, 0, 0});
    Decompiler decompiler(advanced_low_pcode_architecture(), providers);

    const DecompilationResult result = decompiler.decompile(FunctionDescription{"bad_instruction_telemetry", entry, entry + 3});
    const AdvancedLowPcodeRun run{std::move(providers), result, entry, 1};
    expect_output_warning_parity(run, diagnostics, "WARNING: Control flow encountered bad instruction data",
                                 "flow.bad_instruction_data", "bad_instruction_telemetry", "0x160");
}

/// Verifies an indirect transfer with no recoverable target table records its bounded recovery mode and reason.
TEST(DecompilerTelemetry, FailedJumpTableRecoveryHasBoundedModeAndStageSpan) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x170;
    AdvancedLowPcodeProgram program{entry};
    program.add(advanced_effect(PcodeOpcode::branch_ind, {advanced_const(0x9000)}), "unresolved_indirect_branch");

    const auto run = run_advanced_low_pcode(entry, std::move(program), "failed_jump_table_telemetry", {});
    ASSERT_TRUE(run.has_value());
    const auto recovery_span =
        std::ranges::find(spans.spans(), "decompiler.jump_table_recovery", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(recovery_span, spans.spans().end());
    const auto mode = std::ranges::find(recovery_span->attributes, "recode.decompiler.jump_table.recovery_mode",
                                        &telemetry::Field::key);
    ASSERT_NE(mode, recovery_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&mode->value), nullptr);
    EXPECT_NE(*std::get_if<std::string>(&mode->value), "recovered");
    const auto reason = std::ranges::find(recovery_span->attributes, "recode.decompiler.jump_table.recovery_reason",
                                          &telemetry::Field::key);
    ASSERT_NE(reason, recovery_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&reason->value), nullptr);
    EXPECT_FALSE(std::get<std::string>(reason->value).empty());
    EXPECT_GE(recovery_span->duration_ms, 0.0);
}

/// Verifies a read-only jump table whose final target is unavailable emits the native table-truncation warning.
TEST(DecompilerTelemetry, TruncatedJumpTableWarningHasRequiredLogAndSpanEvent) {
    telemetry::DiagnosticCaptureScope diagnostics;
    constexpr std::uint64_t entry = 0x180000;
    constexpr std::size_t case_count = 3;
    JumpTableFixture fixture = make_jump_table_fixture(entry, case_count, false, false);
    // Keep the dispatch table discoverable as immutable data, then make its last target fall outside loaded memory.
    const std::uint64_t out_of_image_target = entry + 0x20000;
    write_fixture_u64(fixture.image, 0x200U + 2U * sizeof(std::uint64_t), out_of_image_target);
    SymbolDescription table_symbol;
    table_symbol.address = entry + 0x200U;
    table_symbol.name = "switch_targets";
    table_symbol.kind = SymbolKind::data;
    table_symbol.size = static_cast<std::uint32_t>(case_count * sizeof(std::uint64_t));
    table_symbol.read_only = true;
    auto metadata = make_metadata({table_symbol}, {}, {});

    const DecompilationResult result = decompile_embedded(entry, std::move(fixture.image), fixture.function_size,
                                                          "truncated_jump_table_telemetry", std::move(metadata));
    SCOPED_TRACE(result.c_source);
    std::string diagnostic_log_summary;
    for (const auto& log : diagnostics.logs()) {
        diagnostic_log_summary +=
            log.message + " | function=" + telemetry_field_text(log.fields, "recode.function.name") +
            " | function_address=" + telemetry_field_text(log.fields, "recode.function.address") +
            " | diagnostic_address=" + telemetry_field_text(log.fields, "recode.decompiler.address") +
            " | code=" + telemetry_field_text(log.fields, "recode.diagnostic.code") + "\n";
    }
    SCOPED_TRACE(diagnostic_log_summary);
    const AdvancedLowPcodeRun run{ProviderContext{}, result, entry, 0};
    expect_output_warning_parity(run, diagnostics,
                                 "WARNING (jumptable): Sanity check requires truncation of jumptable",
                                 "jump_table.table_truncated", "truncated_jump_table_telemetry", "0x180000",
                                 "0x180006");
    expect_output_warning_parity(run, diagnostics,
                                 "WARNING: Could not find normalized switch variable to match jumptable",
                                 "jump_table.normalized_variable_missing", "truncated_jump_table_telemetry", "0x180000",
                                 "0x180006");
}

/// Verifies the C printer's cast-suppression warning is a required WARN diagnostic, not TRACE-only output.
TEST(DecompilerTelemetry, PrinterWarningHasRequiredLogAndSpanEvent) {
    telemetry::DiagnosticCaptureScope diagnostics;
    AdvancedLowPcodeProgram program{0x140};
    advanced_return(program, advanced_const(9, 4));
    ProviderContext providers;
    providers.analysis_options.disable_cast_printing = true;

    const auto run = run_advanced_low_pcode(0x140, std::move(program), "printer_warning_telemetry", std::move(providers));
    ASSERT_TRUE(run.has_value());
    expect_output_warning_parity(*run, diagnostics, "DISPLAY WARNING: Type casts are NOT being printed",
                                 "printer.type_casts_disabled", "printer_warning_telemetry", "0x140");
}

/// Verifies a malformed provider instruction yields one typed required ERROR before the native exception escapes.
TEST(DecompilerTelemetry, ProviderContractFailureHasRequiredError) {
    telemetry::DiagnosticCaptureScope diagnostics;
    telemetry::SpanCaptureScope spans;
    auto provider = invalid_opcode_provider();
    auto memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>{0x90});
    Decompiler decompiler(test_architecture(), provider, memory);
    EXPECT_THROW(decompiler.decompile(FunctionDescription{"invalid_opcode_telemetry", 0, 1}), std::runtime_error);

    // Match the stable provider failure code because native exception wording can vary by invalid instruction.
    const auto has_provider_error = [](const std::vector<telemetry::Field>& fields) {
        const auto code = std::ranges::find_if(fields, [](const telemetry::Field& field) {
            return field.key == "recode.diagnostic.code";
        });
        return code != fields.end() && std::get_if<std::string>(&code->value) != nullptr &&
               *std::get_if<std::string>(&code->value) == "provider_instruction_invalid";
    };
    EXPECT_TRUE(std::ranges::any_of(diagnostics.logs(), [&](const auto& log) {
        return log.component == "decompiler" && log.severity == telemetry::Severity::error &&
               has_provider_error(log.fields);
    }));
    EXPECT_TRUE(std::ranges::any_of(diagnostics.span_events(), [&](const auto& event) {
        return event.name == "decompiler.diagnostic.provider_contract" && has_provider_error(event.fields);
    }));
    const auto provider_error_count = std::ranges::count_if(diagnostics.logs(), [&](const auto& log) {
        return log.component == "decompiler" && log.severity == telemetry::Severity::error &&
               has_provider_error(log.fields);
    });
    EXPECT_EQ(provider_error_count, 1);
    const auto native_span = std::ranges::find(spans.spans(), "decompiler.native", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(native_span, spans.spans().end());
    EXPECT_EQ(native_span->outcome, "error");
}

/// Verifies one ordinary native decompilation emits timed stage spans with matching graph and IR counts.
TEST(DecompilerTelemetry, StageSpansExposeFunctionComplexity) {
    telemetry::SpanCaptureScope spans;
    auto provider = single_instruction_provider();
    auto memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>{0x90});
    Decompiler decompiler(test_architecture(), provider, memory);
    FunctionDescription function{"stage_span_telemetry", 0, 1};
    function.capture_provenance = true;

    const DecompilationResult result = decompiler.decompile(function);

    ASSERT_EQ(result.raw_instructions.size(), 1U);
    ASSERT_FALSE(spans.spans().empty());
    EXPECT_EQ(spans.truncated_span_count(), 0U);
    // Resolve a captured stage by its stable name to keep later assertions focused on span contracts.
    const auto find_span = [&](std::string_view name) -> const telemetry::CapturedSpanRecord* {
        const auto found = std::ranges::find(spans.spans(), name, &telemetry::CapturedSpanRecord::name);
        return found == spans.spans().end() ? nullptr : &*found;
    };
    // Resolve the first bounded attribute value without relying on serialization order.
    const auto find_attribute = [](const telemetry::CapturedSpanRecord& span, std::string_view key)
        -> const telemetry::Field* {
        const auto found = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        return found == span.attributes.end() ? nullptr : &*found;
    };
    const auto* native_span = find_span("decompiler.native");
    const auto* raw_flow_span = find_span("decompiler.flow.raw_pcode");
    const auto* cfg_span = find_span("decompiler.flow.cfg");
    const auto* action_span = find_span("decompiler.native_action_pipeline");
    const auto* type_span = find_span("decompiler.type_recovery.summary");
    const auto* artifact_span = find_span("decompiler.graph_ast_provenance");
    const auto* render_span = find_span("decompiler.c_render");
    const auto* markup_span = find_span("decompiler.markup_render");
    ASSERT_NE(native_span, nullptr);
    ASSERT_NE(raw_flow_span, nullptr);
    ASSERT_NE(cfg_span, nullptr);
    ASSERT_NE(action_span, nullptr);
    ASSERT_NE(type_span, nullptr);
    ASSERT_NE(artifact_span, nullptr);
    ASSERT_NE(render_span, nullptr);
    ASSERT_NE(markup_span, nullptr);
    EXPECT_GE(native_span->duration_ms, 0.0);
    EXPECT_GE(cfg_span->duration_ms, 0.0);
    const auto* flowed_instructions =
        find_attribute(*raw_flow_span, "recode.decompiler.flow.instruction_count");
    ASSERT_NE(flowed_instructions, nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&flowed_instructions->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&flowed_instructions->value),
              static_cast<std::int64_t>(result.raw_instructions.size()));
    const auto* processor_family = find_attribute(*raw_flow_span, "recode.decompiler.processor_family");
    const auto* input_size_bucket = find_attribute(*raw_flow_span, "recode.decompiler.input_size_bucket");
    ASSERT_NE(processor_family, nullptr);
    ASSERT_NE(input_size_bucket, nullptr);
    ASSERT_NE(std::get_if<std::string>(&processor_family->value), nullptr);
    ASSERT_NE(std::get_if<std::string>(&input_size_bucket->value), nullptr);
    // The readable dimensions are deliberately finite so they can safely label performance histograms.
    EXPECT_EQ(*std::get_if<std::string>(&processor_family->value), "x86");
    EXPECT_EQ(*std::get_if<std::string>(&input_size_bucket->value), "1-16");
    ASSERT_NE(find_attribute(*cfg_span, "recode.decompiler.flow.block_count"), nullptr);
    ASSERT_NE(find_attribute(*cfg_span, "recode.decompiler.flow.live_operation_count"), nullptr);
    ASSERT_NE(find_attribute(*type_span, "recode.decompiler.type.unknown_fallback_count"), nullptr);
    const auto* graph_phase = find_attribute(*artifact_span, "recode.decompiler.graph.phase");
    ASSERT_NE(graph_phase, nullptr);
    ASSERT_NE(std::get_if<std::string>(&graph_phase->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&graph_phase->value), "post_structuring");
    ASSERT_NE(find_attribute(*artifact_span, "recode.decompiler.high_pcode.operation_count"), nullptr);
    ASSERT_NE(find_attribute(*artifact_span, "recode.decompiler.graph.edge_count"), nullptr);
    EXPECT_NE(result.c_source.find("stage_span_telemetry"), std::string::npos);

    // At least one leaf action must expose both ends of its p-code count so the captured profile is measurable.
    const bool action_profile_has_operation_counts = std::ranges::any_of(
        spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            if (span.name != "decompiler.action_group")
                return false;
            return std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                return field.key.ends_with(".pcode_operation_count_before");
            }) && std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                       return field.key.ends_with(".pcode_operation_count_after");
                   });
        });
    EXPECT_TRUE(action_profile_has_operation_counts);
}

/// Verifies provider p-code and decoded flow artifacts remain available after the observability contract is applied.
/// This exercises the full provider contract and the native engine's raw-flow path.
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

/// Verifies complex control flow, typed memory, globals, and a scripted direct callee survive cached C re-rendering.
/// The root parameter changes from opaque void * to CacheWidget *, so complete C goldens show the structure declaration
/// and typed signature with field expressions after reuse. Direct repeated renders reuse one graph; JSON import into a
/// fresh Decompiler proves the persisted graph can be reconstructed without decoding instructions or retaining pointers
/// from the producing session.
TEST(DecompilerFrontend, RedecompilesFromCachedHighPcodeAfterParameterTypeChange) {
    std::string active_step = "constructing the scripted functions and providers";
    try {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x5200;
    constexpr std::uint64_t helper_entry = 0x5300;
    constexpr std::uint64_t global_bias_address = 0x2200;
    const auto r = advanced_reg;
    const auto k = advanced_const;

    AdvancedLowPcodeProgram root_program{entry};
    const Storage object = r(0x80), iteration_limit = r(0x88, 4), seed = r(0x90, 4);
    const Storage field_value = r(0x98, 4), field_mode = r(0xa0, 4), index = r(0xa8, 4);
    const Storage accumulator = r(0xb0, 4), condition = r(0xb8, 1), call_argument = r(0xc0, 4);
    const Storage value_address = advanced_unique(0x20, 8), mode_address = advanced_unique(0x28, 8);
    const Storage selected_result = r(0xc8, 4);
    root_program.label("entry");
    root_program.add(low_pcode::COPY(object, r(0x10)));
    root_program.add(low_pcode::COPY(iteration_limit, r(0x18, 4)));
    root_program.add(low_pcode::LOAD(seed, k(global_bias_address), "data"));
    root_program.add(low_pcode::INT_ADD(value_address, object, k(8, 8)));
    root_program.add(low_pcode::LOAD(field_value, value_address, "data"));
    root_program.add(low_pcode::INT_ADD(mode_address, object, k(4, 8)));
    root_program.add(low_pcode::LOAD(field_mode, mode_address, "data"));
    root_program.add(low_pcode::INT_ADD(accumulator, seed, field_value));
    root_program.add(low_pcode::COPY(index, k(0, 4)));
    root_program.label("loop_head");
    root_program.add(low_pcode::INT_LESS(condition, index, iteration_limit));
    root_program.cbranch("loop_body", condition);
    root_program.branch("loop_done");
    root_program.label("loop_body");
    root_program.add(low_pcode::INT_NOTEQUAL(condition, field_mode, k(0, 4)));
    root_program.cbranch("use_field", condition);
    root_program.add(low_pcode::COPY(call_argument, index));
    root_program.branch("call_helper");
    root_program.label("use_field");
    root_program.add(low_pcode::COPY(call_argument, field_value));
    root_program.label("call_helper");
    // Preserve the original object and iteration count in locals before assigning the helper's ABI argument registers.
    root_program.add(low_pcode::COPY(r(0x10, 4), call_argument));
    root_program.add(low_pcode::COPY(r(0x18, 4), accumulator));
    root_program.add(advanced_effect(PcodeOpcode::call, {Storage{"program", helper_entry, 8}}));
    root_program.add(low_pcode::COPY(accumulator, r(0, 4)));
    root_program.add(low_pcode::INT_ADD(index, index, k(1, 4)));
    root_program.branch("loop_head");
    root_program.label("loop_done");
    root_program.add(low_pcode::STORE(value_address, accumulator, "data"));
    root_program.add(low_pcode::INT_LESS(condition, accumulator, seed));
    root_program.cbranch("return_seed", condition);
    root_program.add(low_pcode::COPY(selected_result, accumulator));
    advanced_return(root_program, selected_result);
    root_program.label("return_seed");
    advanced_return(root_program, seed);

    AdvancedLowPcodeProgram helper_program{helper_entry};
    const Storage helper_argument = r(0x80, 4), helper_accumulator = r(0x88, 4);
    const Storage helper_condition = r(0x90, 1), helper_result = r(0x98, 4);
    helper_program.label("entry");
    helper_program.add(low_pcode::COPY(helper_argument, r(0x10, 4)));
    helper_program.add(low_pcode::COPY(helper_accumulator, r(0x18, 4)));
    helper_program.add(low_pcode::INT_EQUAL(helper_condition, helper_argument, k(0, 4)));
    helper_program.cbranch("return_accumulator", helper_condition);
    helper_program.add(low_pcode::INT_ADD(helper_result, helper_accumulator, helper_argument));
    helper_program.branch("return_result");
    helper_program.label("return_accumulator");
    helper_program.add(low_pcode::COPY(helper_result, helper_accumulator));
    helper_program.label("return_result");
    advanced_return(helper_program, helper_result);

    std::vector<Instruction> instructions = root_program.finish();
    const std::size_t root_instruction_count = instructions.size();
    std::vector<Instruction> helper_instructions = helper_program.finish();
    const std::size_t helper_instruction_count = helper_instructions.size();
    instructions.insert(instructions.end(), std::make_move_iterator(helper_instructions.begin()),
                        std::make_move_iterator(helper_instructions.end()));
    const auto decoded_record_count = std::make_shared<std::size_t>(0);
    const auto decoded_addresses = std::make_shared<std::vector<std::uint64_t>>();

    TypeDescription widget;
    widget.name = "CacheWidget";
    widget.size = 12;
    widget.declaration = "struct CacheWidget { uint32 reserved; uint32 mode; uint32 value; };";
    widget.kind = TypeKind::structure;
    widget.signed_value = false;
    // Keep both accessed fields off the structure base so cached recovery renders direct member expressions.
    widget.fields = {{"reserved", "uint32", 0}, {"mode", "uint32", 4}, {"value", "uint32", 8}};
    auto types = advanced_common_types();
    types.push_back(widget);
    // The initial prototype knows the object is an address but intentionally has no structure layout information.
    types.push_back(legacy_type("void", 1, TypeKind::void_type));
    types.push_back(pointer_type("void *", "void"));
    types.push_back(pointer_type("CacheWidget *", "CacheWidget"));
    const PrototypeDescription helper_prototype = make_prototype(
        "generic_lowpcode_cc", "uint32", Storage{"registers", 0, 4},
        advanced_parameters({{"value", "uint32", 0x10, 4}, {"accumulator", "uint32", 0x18, 4}}));
    const SymbolDescription helper_symbol{helper_entry, "accumulate_if_nonzero", "", SymbolKind::function};
    const SymbolDescription global_bias_symbol{global_bias_address, "global_bias", "", SymbolKind::data, 4,
                                               "uint32", false, DisplayFormat::none, "data"};
    ProviderContext providers = advanced_metadata(
        entry, "uint32", Storage{"registers", 0, 4},
        advanced_parameters({{"item", "void *", 0x10, 8}, {"iterations", "uint32", 0x18, 4}}),
        std::move(types), {{helper_entry, helper_prototype}}, {helper_symbol, global_bias_symbol});
    providers.functions = std::make_shared<FunctionTableProvider>(std::vector<FunctionDescription>{
        FunctionDescription{"accumulate_if_nonzero", helper_entry, helper_entry + helper_instruction_count}});
    providers.memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>(0x4000));
    /// Supplies root and helper instructions from a single address-keyed provider and records every decode request.
    /// @param address Synthetic instruction address requested for one of the declared function bodies.
    /// @return Matching scripted instruction or a provider error for an undeclared address.
    /// Each successful lookup records its address so the test can prove the helper body was supplied and reused.
    providers.pcode = std::make_shared<CallbackPcodeProvider>(
        [instructions, decoded_record_count, decoded_addresses](std::uint64_t address)
            -> std::expected<Instruction, ProviderError> {
            ++*decoded_record_count;
            decoded_addresses->push_back(address);
            const auto found = std::ranges::find(instructions, address, &Instruction::address);
            // A missing address means a bad control-flow target or undeclared child body, so do not invent an instruction.
            if (found == instructions.end())
                return std::unexpected(ProviderError{"CachedHighPcodeTest has no instruction at the requested address"});
            return *found;
        });
    ProviderContext import_providers = providers;
    const FunctionDescription function{"cached_widget_update", entry, entry + root_instruction_count};
    const PrototypeDescription updated_prototype = make_prototype(
        "generic_lowpcode_cc", "uint32", Storage{"registers", 0, 4},
        advanced_parameters({{"item", "CacheWidget *", 0x10, 8}, {"iterations", "uint32", 0x18, 4}}));
    std::string original_c_source;
    std::string serialized_cache_json;
    const std::filesystem::path persisted_cache_path = std::filesystem::temp_directory_path() /
        ("recode-high-pcode-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".json");
    std::string redecompiled_c;
    std::string second_recompiled_c;
    std::weak_ptr<const HighPcodeCache> original_cache_handle;
    std::size_t provider_reads_after_full_analysis{};
    std::size_t raw_flow_span_count_after_full_analysis{};
    std::size_t action_span_count_after_full_analysis{};
    {
        Decompiler decompiler(advanced_low_pcode_architecture(), std::move(providers));
        DecompilationResult full_result = decompiler.decompile(function);

        ASSERT_NE(full_result.high_pcode_cache, nullptr);
        ASSERT_FALSE(full_result.high_pcode.empty());
        EXPECT_EQ(full_result.high_pcode_cache->high_pcode(), full_result.high_pcode);
        EXPECT_EQ(full_result.raw_instructions.size(), root_instruction_count);
        EXPECT_NE(std::ranges::find(*decoded_addresses, helper_entry), decoded_addresses->end());
        EXPECT_NE(std::ranges::find(*decoded_addresses, entry), decoded_addresses->end());
        original_c_source = full_result.c_source;
        provider_reads_after_full_analysis = *decoded_record_count;
        raw_flow_span_count_after_full_analysis = std::ranges::count(
            spans.spans(), "decompiler.flow.raw_pcode", &telemetry::CapturedSpanRecord::name);
        action_span_count_after_full_analysis = std::ranges::count(
            spans.spans(), "decompiler.native_action_pipeline", &telemetry::CapturedSpanRecord::name);
        EXPECT_GT(provider_reads_after_full_analysis, 0U);
        EXPECT_EQ(raw_flow_span_count_after_full_analysis, 2U);
        EXPECT_EQ(action_span_count_after_full_analysis, 1U);

        // Capture the untouched graph so both direct reuse and later JSON import start from the original IR state.
        active_step = "serializing the portable cache";
        serialized_cache_json = decompiler.serialize_high_pcode_cache(*full_result.high_pcode_cache);
        // Diagnostic listings contain native object addresses, so persisted JSON must contain the value-only graph and no listing.
        EXPECT_EQ(serialized_cache_json.find("\"sessionId\""), std::string::npos);
        EXPECT_EQ(serialized_cache_json.find("\"highPcode\""), std::string::npos);
        EXPECT_EQ(serialized_cache_json.find("internal="), std::string::npos);
        // The portable operation name must distinguish BRANCH from CBRANCH even though both print as `goto`.
        EXPECT_NE(serialized_cache_json.find("\"opcode\":\"BRANCH\""), std::string::npos);
        EXPECT_NE(serialized_cache_json.find("\"opcode\":\"CBRANCH\""), std::string::npos);
        // Write the value-only cache to disk so the next importer reads the same artifact a later launch would load.
        std::ofstream persisted_cache_file(persisted_cache_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(persisted_cache_file.is_open());
        persisted_cache_file.write(serialized_cache_json.data(),
                                   static_cast<std::streamsize>(serialized_cache_json.size()));
        persisted_cache_file.close();
        ASSERT_TRUE(persisted_cache_file.good());
        active_step = "rendering the first direct cache reuse";
        redecompiled_c =
            decompiler.redecompile_from_high_pcode(function, *full_result.high_pcode_cache, updated_prototype);
        // A second cached render checks that the first render leaves the shared High-Pcode input reusable.
        active_step = "rendering the second direct cache reuse";
        second_recompiled_c =
            decompiler.redecompile_from_high_pcode(function, *full_result.high_pcode_cache, updated_prototype);
        original_cache_handle = full_result.high_pcode_cache;
        full_result.high_pcode_cache.reset();
        ASSERT_TRUE(original_cache_handle.expired());
    }
    // Leaving scope destroys the source Architecture and its Funcdata graph before JSON import begins.
    EXPECT_TRUE(original_cache_handle.expired());
    // Reload only the persisted bytes after native source objects have been destroyed.
    {
        std::ifstream persisted_cache_file(persisted_cache_path, std::ios::binary);
        ASSERT_TRUE(persisted_cache_file.is_open());
        serialized_cache_json.assign(std::istreambuf_iterator<char>(persisted_cache_file),
                                     std::istreambuf_iterator<char>());
        ASSERT_FALSE(persisted_cache_file.bad());
        ASSERT_FALSE(serialized_cache_json.empty());
    }
    std::error_code persisted_cache_remove_error;
    std::filesystem::remove(persisted_cache_path, persisted_cache_remove_error);
    EXPECT_FALSE(persisted_cache_remove_error);

    // A corrupted graph digest is rejected before the importing Architecture creates any native graph objects.
    active_step = "checking the corrupted cache digest";
    std::string altered_cache_json = serialized_cache_json;
    const std::size_t digest_field = altered_cache_json.find("\"portableGraphDigest\":\"");
    ASSERT_NE(digest_field, std::string::npos);
    const std::size_t digest_value = digest_field + std::string_view{"\"portableGraphDigest\":\""}.size();
    ASSERT_LT(digest_value, altered_cache_json.size());
    altered_cache_json[digest_value] = altered_cache_json[digest_value] == '0' ? '1' : '0';
    active_step = "constructing a fresh importing decompiler";
    Decompiler importing_decompiler(advanced_low_pcode_architecture(), std::move(import_providers));
    EXPECT_THROW(static_cast<void>(importing_decompiler.deserialize_high_pcode_cache(altered_cache_json)),
                 std::invalid_argument);
    active_step = "restoring the portable cache JSON";
    const std::shared_ptr<const HighPcodeCache> cache_restored_from_json =
        importing_decompiler.deserialize_high_pcode_cache(serialized_cache_json);
    ASSERT_NE(cache_restored_from_json, nullptr);
    // The JSON import reconstructs graph objects after the original Architecture and Funcdata have been destroyed.
    EXPECT_FALSE(cache_restored_from_json->high_pcode().empty());
    // Re-serializing the rebuilt graph must reproduce the exact persisted bytes without process-local identities.
    EXPECT_EQ(importing_decompiler.serialize_high_pcode_cache(*cache_restored_from_json), serialized_cache_json);
    active_step = "rendering from the restored portable cache";
    const std::string json_recompiled_c =
        importing_decompiler.redecompile_from_high_pcode(function, *cache_restored_from_json, updated_prototype);

    EXPECT_EQ(*decoded_record_count, provider_reads_after_full_analysis);
    EXPECT_TRUE(original_cache_handle.expired());
    EXPECT_NE(original_c_source, redecompiled_c);
    // The initial render has no structure type for item, while the cached render adopts the new composite pointer.
    EXPECT_NE(original_c_source.find("cached_widget_update(void * item"), std::string::npos);
    EXPECT_NE(redecompiled_c.find("cached_widget_update(CacheWidget * item"), std::string::npos);
    EXPECT_NE(redecompiled_c.find("item->value"), std::string::npos);
    EXPECT_NE(redecompiled_c.find("item->mode"), std::string::npos);
    // Exact goldens protect declarations, fields/globals, loop/branch layout, call arguments, and returns in both passes.
    // Encode the printer's two-space blank line explicitly so the source file itself has no trailing whitespace.
    const std::string expected_full_c = R"golden(
uint32 generic_lowpcode_cc cached_widget_update(void * item,uint32 iterations)

{
  uint4 uVar1;
  uint4 uVar2;
  int4 iVar3;
  uint4 uVar4;
  uint32 accumulator;
  uint32 value;
)golden"
        "  \n"
        R"golden(  uVar2 = *(uint4 *)((int8)item + 8);
  iVar3 = *(int4 *)((int8)item + 4);
  accumulator = global_bias + uVar2;
  uVar1 = global_bias;
  for (uVar4 = 0; uVar4 < iterations; uVar4 = uVar4 + 1) {
    if (iVar3 == 0) {
      value = uVar4;
    }
    else {
      value = uVar2;
    }
    accumulator = accumulate_if_nonzero(value,accumulator);
  }
  *(uint4 *)((int8)item + 8) = accumulator;
  if (accumulator < uVar1) {
    return uVar1;
  }
  return accumulator;
}
)golden";
    const std::string expected_recompiled_c = R"golden(struct CacheWidget { uint32 reserved; uint32 mode; uint32 value; };

uint32 generic_lowpcode_cc cached_widget_update(CacheWidget * item,uint32 iterations)

{
  uint4 uVar1;
  uint4 uVar2;
  int4 iVar3;
  uint4 uVar4;
  uint32 accumulator;
  uint32 value;
)golden"
        "  \n"
        R"golden(  uVar2 = item->value;
  iVar3 = item->mode;
  accumulator = global_bias + uVar2;
  uVar1 = global_bias;
  for (uVar4 = 0; uVar4 < iterations; uVar4 = uVar4 + 1) {
    if (iVar3 == 0) {
      value = uVar4;
    }
    else {
      value = uVar2;
    }
    accumulator = accumulate_if_nonzero(value,accumulator);
  }
  item->value = accumulator;
  if (accumulator < uVar1) {
    return uVar1;
  }
  return accumulator;
}
)golden";
    EXPECT_EQ(original_c_source, expected_full_c);
    EXPECT_EQ(redecompiled_c, expected_recompiled_c);
    EXPECT_EQ(second_recompiled_c, expected_recompiled_c);
    EXPECT_EQ(json_recompiled_c, expected_recompiled_c);
    EXPECT_EQ(decoded_addresses->size(), provider_reads_after_full_analysis);
    EXPECT_EQ(std::ranges::count(spans.spans(), "decompiler.flow.raw_pcode", &telemetry::CapturedSpanRecord::name),
              raw_flow_span_count_after_full_analysis);
    EXPECT_EQ(std::ranges::count(spans.spans(), "decompiler.native_action_pipeline",
                                 &telemetry::CapturedSpanRecord::name),
              action_span_count_after_full_analysis);
    // Three successful cache renders cover two direct uses and one separately reconstructed portable graph.
    EXPECT_EQ(std::ranges::count(spans.spans(), "decompiler.high_pcode.reuse", &telemetry::CapturedSpanRecord::name),
              3U);
    const auto reuse_span =
        std::ranges::find(spans.spans(), "decompiler.high_pcode.reuse", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(reuse_span, spans.spans().end());
    EXPECT_EQ(reuse_span->outcome, "ok");
    /// Verifies the reuse span records the fast path and skipped provider decoding.
    /// @param field Captured span attribute inspected for the provider-decode flag.
    EXPECT_TRUE(std::ranges::any_of(reuse_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.decompiler.provider_decode_skipped" &&
               std::get_if<bool>(&field.value) != nullptr && std::get<bool>(field.value);
    }));
    /// Verifies the cache-hit classification remains a bounded, queryable telemetry attribute.
    /// @param field Captured span attribute inspected for the cache-hit flag.
    EXPECT_TRUE(std::ranges::any_of(reuse_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.decompiler.high_pcode.cache_hit" &&
               std::get_if<bool>(&field.value) != nullptr && std::get<bool>(field.value);
    }));
    // Separate stage outcomes prove JSON was encoded and parsed before its handle entered the normal reuse path.
    const auto json_serialize_span =
        std::ranges::find(spans.spans(), "decompiler.high_pcode.json.serialize", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(json_serialize_span, spans.spans().end());
    EXPECT_EQ(json_serialize_span->outcome, "ok");
    // The intentionally corrupted-digest attempt produces an earlier error span; inspect the successful import.
    const auto json_deserialize_span = std::ranges::find_if(
        spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "decompiler.high_pcode.json.deserialize" && span.outcome == "ok";
        });
    ASSERT_NE(json_deserialize_span, spans.spans().end());
    EXPECT_EQ(json_deserialize_span->outcome, "ok");
    EXPECT_TRUE(std::ranges::any_of(json_deserialize_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.decompiler.high_pcode.json.restore_mode" &&
               std::get_if<std::string>(&field.value) != nullptr &&
               std::get<std::string>(field.value) == "portable_graph";
    }));
    // Confirms cached type recovery removed stale source casts and ran as its own bounded phase.
    const auto type_recovery_span = std::ranges::find(spans.spans(), "decompiler.high_pcode.type_recovery",
                                                       &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(type_recovery_span, spans.spans().end());
    EXPECT_EQ(type_recovery_span->outcome, "ok");
    EXPECT_TRUE(std::ranges::any_of(type_recovery_span->attributes, [](const telemetry::Field& field) {
        const auto* cast_count = std::get_if<std::int64_t>(&field.value);
        return field.key == "recode.decompiler.synthesized_cast_count" && cast_count != nullptr && *cast_count > 0;
    }));
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << "Native failure while " << active_step << ": " << error.explain;
    } catch (const std::exception& error) {
        FAIL() << "Failure while " << active_step << ": " << error.what();
    } catch (...) {
        FAIL() << "Unknown exception while " << active_step;
    }
}

/// Verifies malformed JSON and unsupported versions are rejected before portable graph materialization begins.
/// The test constructs a normal importer but provides neither a valid envelope nor graph records, proving the public
/// JSON boundary reports invalid input without asking the provider to decode a function body.
TEST(DecompilerFrontend, RejectsMalformedHighPcodeCacheJson) {
    auto provider = single_instruction_provider();
    auto memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>{0x90});
    Decompiler decompiler(test_architecture(), provider, memory);

    EXPECT_THROW(static_cast<void>(decompiler.deserialize_high_pcode_cache("{")), std::invalid_argument);
    EXPECT_THROW(static_cast<void>(decompiler.deserialize_high_pcode_cache(
                     R"({"schema":"recode.decompiler.high_pcode_cache","version":3})")),
                 std::invalid_argument);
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

/// Selects a scalar field when a Low P-Code cast reads a full-width union field.
TEST(DecompilerLowPcode, CastsFromFullWidthUnionMemberInsteadOfUnionObject) {
    constexpr std::uint64_t entry = 0x40d0;
    AdvancedLowPcodeProgram program{entry};
    const auto member_address = advanced_unique(0x300, 8);
    const auto union_value = advanced_unique(0x308, 4);
    program.add(low_pcode::PTRSUB(member_address, advanced_reg(0x10, 8), advanced_const(8, 8)));
    program.add(low_pcode::LOAD(union_value, member_address, "data"));
    program.add(low_pcode::operation(PcodeOpcode::cast, advanced_reg(0, 4), {union_value}));
    program.add(low_pcode::RETURN(advanced_reg(0, 4)));

    TypeDescription misc;
    misc.name = "SectionMisc";
    misc.size = 4;
    misc.declaration = "union SectionMisc { uint32_t PhysicalAddress; uint32_t VirtualSize; };";
    misc.kind = TypeKind::union_type;
    misc.fields = {TypeFieldDescription{"PhysicalAddress", "uint32", 0},
                   TypeFieldDescription{"VirtualSize", "uint32", 0}};
    TypeDescription header;
    header.name = "SectionHeader";
    header.size = 16;
    header.declaration = "struct SectionHeader { uint64_t Name; SectionMisc Misc; uint32_t VirtualAddress; };";
    header.kind = TypeKind::structure;
    header.fields = {TypeFieldDescription{"Name", "uint64_t", 0},
                     TypeFieldDescription{"Misc", "SectionMisc", 8},
                     TypeFieldDescription{"VirtualAddress", "uint32", 12}};
    auto types = advanced_common_types();
    types.push_back(std::move(misc));
    types.push_back(std::move(header));
    types.push_back(pointer_type("SectionHeader *", "SectionHeader"));
    auto providers = advanced_metadata(entry, "int32", Storage{"registers", 0, 4},
                                       advanced_parameters({{"section", "SectionHeader *", 0x10, 8}}),
                                       std::move(types));

    const auto run = run_advanced_low_pcode(entry, std::move(program), "cast_union_member", std::move(providers));

    ASSERT_TRUE(run.has_value());
    EXPECT_NE(run->result.c_source.find("PhysicalAddress"), std::string::npos)
        << run->result.c_source;
    EXPECT_EQ(run->result.c_source.find("(int4)section->Misc"), std::string::npos) << run->result.c_source;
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
/// Captures the complete optimized Visual Studio memset body, including external jump-table data.
TEST(DecompilerExamples, ExampleMemsetFullFunctionEndToEnd) {
    constexpr std::uint64_t entry = 0x140005c80;
    // The 843-byte function image plus 61 bytes of adjacent case blocks recovered from its final jump table.
    const std::vector<std::uint8_t> function_bytes{
        0x48, 0x8b, 0xc1, 0x4c, 0x8b, 0xc9, 0x4c, 0x8d, 0x15, 0x73, 0xa3, 0xff,
        0xff, 0x0f, 0xb6, 0xd2, 0x49, 0xbb, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
        0x01, 0x01, 0x4c, 0x0f, 0xaf, 0xda, 0x66, 0x49, 0x0f, 0x6e, 0xc3, 0x49,
        0x83, 0xf8, 0x0f, 0x0f, 0x87, 0x83, 0x00, 0x00, 0x00, 0x0f, 0x1f, 0x00,
        0x49, 0x03, 0xc8, 0x47, 0x8b, 0x8c, 0x82, 0x00, 0xb0, 0x01, 0x00, 0x4d,
        0x03, 0xca, 0x41, 0xff, 0xe1, 0x4c, 0x89, 0x59, 0xf1, 0x44, 0x89, 0x59,
        0xf9, 0x66, 0x44, 0x89, 0x59, 0xfd, 0x44, 0x88, 0x59, 0xff, 0xc3, 0x4c,
        0x89, 0x59, 0xf2, 0x44, 0x89, 0x59, 0xfa, 0x66, 0x44, 0x89, 0x59, 0xfe,
        0xc3, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x0f, 0x1f, 0x84, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x4c, 0x89, 0x59, 0xf3, 0x44, 0x89, 0x59, 0xfb,
        0x44, 0x88, 0x59, 0xff, 0xc3, 0x0f, 0x1f, 0x00, 0x4c, 0x89, 0x59, 0xf4,
        0x44, 0x89, 0x59, 0xfc, 0xc3, 0x4c, 0x89, 0x59, 0xf5, 0x66, 0x44, 0x89,
        0x59, 0xfd, 0x44, 0x88, 0x59, 0xff, 0xc3, 0x4c, 0x89, 0x59, 0xf7, 0x44,
        0x88, 0x59, 0xff, 0xc3, 0x4c, 0x89, 0x59, 0xf6, 0x66, 0x44, 0x89, 0x59,
        0xfe, 0xc3, 0x4c, 0x89, 0x59, 0xf8, 0xc3, 0x90, 0x66, 0x0f, 0x6c, 0xc0,
        0x49, 0x83, 0xf8, 0x20, 0x77, 0x0c, 0xf3, 0x0f, 0x7f, 0x01, 0xf3, 0x42,
        0x0f, 0x7f, 0x44, 0x01, 0xf0, 0xc3, 0x83, 0x3d, 0xa3, 0x1a, 0x01, 0x00,
        0x03, 0x0f, 0x82, 0xdd, 0x01, 0x00, 0x00, 0x4c, 0x3b, 0x05, 0x9e, 0x1a,
        0x01, 0x00, 0x76, 0x16, 0x4c, 0x3b, 0x05, 0x9d, 0x1a, 0x01, 0x00, 0x77,
        0x0d, 0xf6, 0x05, 0x18, 0x28, 0x01, 0x00, 0x02, 0x0f, 0x85, 0xee, 0xfe,
        0xff, 0xff, 0xc4, 0xe3, 0x7d, 0x18, 0xc0, 0x01, 0x4c, 0x8b, 0xc9, 0x49,
        0x83, 0xe1, 0x1f, 0x49, 0x83, 0xe9, 0x20, 0x49, 0x2b, 0xc9, 0x49, 0x2b,
        0xd1, 0x4d, 0x03, 0xc1, 0x49, 0x81, 0xf8, 0x00, 0x01, 0x00, 0x00, 0x76,
        0x65, 0x4c, 0x3b, 0x05, 0x64, 0x1a, 0x01, 0x00, 0x0f, 0x87, 0xce, 0x00,
        0x00, 0x00, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x0f, 0x1f, 0x84, 0x00,
        0x00, 0x00, 0x00, 0x00, 0xc5, 0xfd, 0x7f, 0x01, 0xc5, 0xfd, 0x7f, 0x41,
        0x20, 0xc5, 0xfd, 0x7f, 0x41, 0x40, 0xc5, 0xfd, 0x7f, 0x41, 0x60, 0xc5,
        0xfd, 0x7f, 0x81, 0x80, 0x00, 0x00, 0x00, 0xc5, 0xfd, 0x7f, 0x81, 0xa0,
        0x00, 0x00, 0x00, 0xc5, 0xfd, 0x7f, 0x81, 0xc0, 0x00, 0x00, 0x00, 0xc5,
        0xfd, 0x7f, 0x81, 0xe0, 0x00, 0x00, 0x00, 0x48, 0x81, 0xc1, 0x00, 0x01,
        0x00, 0x00, 0x49, 0x81, 0xe8, 0x00, 0x01, 0x00, 0x00, 0x49, 0x81, 0xf8,
        0x00, 0x01, 0x00, 0x00, 0x73, 0xb6, 0x4d, 0x8d, 0x48, 0x1f, 0x49, 0x83,
        0xe1, 0xe0, 0x4d, 0x8b, 0xd9, 0x49, 0xc1, 0xeb, 0x05, 0x47, 0x8b, 0x9c,
        0x9a, 0x40, 0xb0, 0x01, 0x00, 0x4d, 0x03, 0xda, 0x41, 0xff, 0xe3, 0xc4,
        0xa1, 0x7e, 0x7f, 0x84, 0x09, 0x00, 0xff, 0xff, 0xff, 0xc4, 0xa1, 0x7e,
        0x7f, 0x84, 0x09, 0x20, 0xff, 0xff, 0xff, 0xc4, 0xa1, 0x7e, 0x7f, 0x84,
        0x09, 0x40, 0xff, 0xff, 0xff, 0xc4, 0xa1, 0x7e, 0x7f, 0x84, 0x09, 0x60,
        0xff, 0xff, 0xff, 0xc4, 0xa1, 0x7e, 0x7f, 0x44, 0x09, 0x80, 0xc4, 0xa1,
        0x7e, 0x7f, 0x44, 0x09, 0xa0, 0xc4, 0xa1, 0x7e, 0x7f, 0x44, 0x09, 0xc0,
        0xc4, 0xa1, 0x7e, 0x7f, 0x44, 0x01, 0xe0, 0xc5, 0xfe, 0x7f, 0x00, 0xc5,
        0xf8, 0x77, 0xc3, 0x66, 0x66, 0x66, 0x66, 0x66, 0x0f, 0x1f, 0x84, 0x00,
        0x00, 0x00, 0x00, 0x00, 0xc5, 0xfd, 0xe7, 0x01, 0xc5, 0xfd, 0xe7, 0x41,
        0x20, 0xc5, 0xfd, 0xe7, 0x41, 0x40, 0xc5, 0xfd, 0xe7, 0x41, 0x60, 0xc5,
        0xfd, 0xe7, 0x81, 0x80, 0x00, 0x00, 0x00, 0xc5, 0xfd, 0xe7, 0x81, 0xa0,
        0x00, 0x00, 0x00, 0xc5, 0xfd, 0xe7, 0x81, 0xc0, 0x00, 0x00, 0x00, 0xc5,
        0xfd, 0xe7, 0x81, 0xe0, 0x00, 0x00, 0x00, 0x48, 0x81, 0xc1, 0x00, 0x01,
        0x00, 0x00, 0x49, 0x81, 0xe8, 0x00, 0x01, 0x00, 0x00, 0x49, 0x81, 0xf8,
        0x00, 0x01, 0x00, 0x00, 0x73, 0xb6, 0x4d, 0x8d, 0x48, 0x1f, 0x49, 0x83,
        0xe1, 0xe0, 0x4d, 0x8b, 0xd9, 0x49, 0xc1, 0xeb, 0x05, 0x47, 0x8b, 0x9c,
        0x9a, 0x64, 0xb0, 0x01, 0x00, 0x4d, 0x03, 0xda, 0x41, 0xff, 0xe3, 0xc4,
        0xa1, 0x7d, 0xe7, 0x84, 0x09, 0x00, 0xff, 0xff, 0xff, 0xc4, 0xa1, 0x7d,
        0xe7, 0x84, 0x09, 0x20, 0xff, 0xff, 0xff, 0xc4, 0xa1, 0x7d, 0xe7, 0x84,
        0x09, 0x40, 0xff, 0xff, 0xff, 0xc4, 0xa1, 0x7d, 0xe7, 0x84, 0x09, 0x60,
        0xff, 0xff, 0xff, 0xc4, 0xa1, 0x7d, 0xe7, 0x44, 0x09, 0x80, 0xc4, 0xa1,
        0x7d, 0xe7, 0x44, 0x09, 0xa0, 0xc4, 0xa1, 0x7d, 0xe7, 0x44, 0x09, 0xc0,
        0xc4, 0xa1, 0x7e, 0x7f, 0x44, 0x01, 0xe0, 0xc5, 0xfe, 0x7f, 0x00, 0x0f,
        0xae, 0xf8, 0xc5, 0xf8, 0x77, 0xc3, 0x66, 0x66, 0x0f, 0x1f, 0x84, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x4c, 0x3b, 0x05, 0xc1, 0x18, 0x01, 0x00, 0x76,
        0x0d, 0xf6, 0x05, 0x44, 0x26, 0x01, 0x00, 0x02, 0x0f, 0x85, 0x1a, 0xfd,
        0xff, 0xff, 0x4c, 0x8b, 0xc9, 0x49, 0x83, 0xe1, 0x0f, 0x49, 0x83, 0xe9,
        0x10, 0x49, 0x2b, 0xc9, 0x49, 0x2b, 0xd1, 0x4d, 0x03, 0xc1, 0x49, 0x81,
        0xf8, 0x80, 0x00, 0x00, 0x00, 0x76, 0x4b, 0x66, 0x66, 0x66, 0x66, 0x66,
        0x0f, 0x1f, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x66, 0x0f, 0x7f, 0x01,
        0x66, 0x0f, 0x7f, 0x41, 0x10, 0x66, 0x0f, 0x7f, 0x41, 0x20, 0x66, 0x0f,
        0x7f, 0x41, 0x30, 0x66, 0x0f, 0x7f, 0x41, 0x40, 0x66, 0x0f, 0x7f, 0x41,
        0x50, 0x66, 0x0f, 0x7f, 0x41, 0x60, 0x66, 0x0f, 0x7f, 0x41, 0x70, 0x48,
        0x81, 0xc1, 0x80, 0x00, 0x00, 0x00, 0x49, 0x81, 0xe8, 0x80, 0x00, 0x00,
        0x00, 0x49, 0x81, 0xf8, 0x80, 0x00, 0x00, 0x00, 0x73, 0xc2, 0x4d, 0x8d,
        0x48, 0x0f, 0x49, 0x83, 0xe1, 0xf0, 0x4d, 0x8b, 0xd9, 0x49, 0xc1, 0xeb,
        0x04, 0x47, 0x8b, 0x9c, 0x9a, 0x88, 0xb0, 0x01, 0x00, 0x4d, 0x03, 0xda,
        0x41, 0xff, 0xe3,
        0xf3, 0x42, 0x0f, 0x7f, 0x44, 0x09, 0x80, 0xf3, 0x42, 0x0f, 0x7f, 0x44,
        0x09, 0x90, 0xf3, 0x42, 0x0f, 0x7f, 0x44, 0x09, 0xa0, 0xf3, 0x42, 0x0f,
        0x7f, 0x44, 0x09, 0xb0, 0xf3, 0x42, 0x0f, 0x7f, 0x44, 0x09, 0xc0, 0xf3,
        0x42, 0x0f, 0x7f, 0x44, 0x09, 0xd0, 0xf3, 0x42, 0x0f, 0x7f, 0x44, 0x09,
        0xe0, 0xf3, 0x42, 0x0f, 0x7f, 0x44, 0x01, 0xf0, 0xf3, 0x0f, 0x7f, 0x00,
        0xc3
    };

    // The native switch recovery reads relative-address tables and CPU-feature globals outside the function.
    std::vector<std::uint8_t> image_bytes(0x1b100, 0);
    std::ranges::copy(function_bytes, image_bytes.begin() + 0x5c80);
    const auto write_bytes = [&](std::size_t offset, std::initializer_list<std::uint8_t> bytes) {
        std::ranges::copy(bytes, image_bytes.begin() + static_cast<std::ptrdiff_t>(offset));
    };
    write_bytes(0x1b000, {0xd2,0x5c,0,0,0xce,0x5c,0,0,0xdb,0x5c,0,0,0xc9,0x5c,0,0,
                          0x04,0x5d,0,0,0xf4,0x5c,0,0,0xd7,0x5c,0,0,0xc5,0x5c,0,0,
                          0x2a,0x5d,0,0,0x17,0x5d,0,0,0x20,0x5d,0,0,0x09,0x5d,0,0,
                          0x00,0x5d,0,0,0xf0,0x5c,0,0,0xd3,0x5c,0,0,0xc1,0x5c,0,0,
                          0x5b,0x5e,0,0,0x54,0x5e,0,0,0x4d,0x5e,0,0,0x46,0x5e,0,0,
                          0x3f,0x5e,0,0,0x35,0x5e,0,0,0x2b,0x5e,0,0,0x21,0x5e,0,0,
                          0x17,0x5e,0,0,0x1b,0x5f,0,0,0x14,0x5f,0,0,0x0d,0x5f,0,0,
                          0x06,0x5f,0,0,0xff,0x5e,0,0,0xf5,0x5e,0,0,0xeb,0x5e,0,0,
                          0xe1,0x5e,0,0,0xd7,0x5e,0,0,0x03,0x60,0,0,0xfc,0x5f,0,0,
                          0xf5,0x5f,0,0,0xee,0x5f,0,0,0xe7,0x5f,0,0,0xe0,0x5f,0,0,
                          0xd9,0x5f,0,0,0xd2,0x5f,0,0,0xcb,0x5f,0,0});
    write_bytes(0x5c60, {0x57,0x8b,0xc2,0x48,0x8b,0xf9,0x49,0x8b,0xc8,0xf3,0xaa,
                         0x49,0x8b,0xc1,0x5f,0xc3});
    write_bytes(0x177f0, {1,0,0,0,2,0,0,0,0,0,8,0,0,0,0,0,0,0,0,2,0,0,0,0});
    write_bytes(0x18584, {0});
    image_bytes.insert(image_bytes.end(), 16, 0x90);
    auto memory = std::make_shared<SparseMemory>(0x140000000, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory, x86_64_context());
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    providers.functions = std::make_shared<FunctionTableProvider>(
        std::vector<FunctionDescription>{{"memset_repstos", 0x140005c60, 0x140005c70}});
    ProviderContext metadata = MetadataBuilder{}.symbol(entry, "memset").build();
    install_metadata(providers, metadata);

    Decompiler decompiler(test_architecture(), providers);
    FunctionDescription function{"memset", entry, entry + function_bytes.size(), true};
    function.body_ranges = {{entry, 0x140005ce1}, {0x140005cf0, 0x140005cfd},
                            {0x140005d00, 0x140005d2f}, {0x140005d30, 0x140005e63},
                            {0x140005e70, 0x140005f26}, {0x140005f30, 0x140005fcb},
                            {0x140005fcb, 0x140006008}};
    const DecompilationResult result = decompiler.decompile(function);
    EXPECT_EQ(result.c_source.find("Too many branches"), std::string::npos) << result.c_source;
    const auto first_switch = result.c_source.find("switch");
    ASSERT_NE(first_switch, std::string::npos) << result.c_source;
    EXPECT_NE(result.c_source.find("switch", first_switch + 1U), std::string::npos) << result.c_source;
    EXPECT_EQ(result.c_source.find("Function flow out of bounds: r0x000140005fc8"), std::string::npos)
        << result.c_source;
    EXPECT_EQ(result.c_source.find("halt_missing()"), std::string::npos) << result.c_source;
    report::verify_function_report(
        "ExampleMemsetFullFunctionEndToEnd",
        "Complete 843-byte Visual Studio memset function plus all 61 bytes of its final jump-table case blocks.",
        "addrsize=2, opsize=1, rexprefix=0, longMode=1", entry, function_bytes, metadata, result);
}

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
    EXPECT_EQ(result.recovered_prototype.parameters[1].storage->offset, 0x1240U);
    ASSERT_TRUE(result.recovered_prototype.return_storage.has_value());
    EXPECT_EQ(result.recovered_prototype.return_storage->offset, 0x1200U);
    // ParamID reports all native input varnodes, so extra ABI candidates may follow the two typed formals.
    ASSERT_GE(result.parameter_id_inputs.size(), 2U);
    EXPECT_EQ(result.parameter_id_inputs[0].type_name, "float");
    ASSERT_TRUE(result.parameter_id_inputs[0].storage.has_value());
    EXPECT_EQ(result.parameter_id_inputs[0].storage->offset, 0x1200U);
    EXPECT_EQ(result.parameter_id_inputs[1].type_name, "float");
    ASSERT_TRUE(result.parameter_id_inputs[1].storage.has_value());
    EXPECT_EQ(result.parameter_id_inputs[1].storage->offset, 0x1240U);
}

/// Verifies a packed MOVAPS load is divided into scalar lanes before a scalar float operation consumes it.
TEST(DecompilerExamples, X64ProviderArchitectureSplitsPackedLoadForScalarFloatUse) {
    constexpr std::uint64_t entry = 0x140001110;
    const std::vector<std::uint8_t> function_bytes{
        0x0f, 0x28, 0x01,       // MOVAPS XMM0, [RCX].
        0xf3, 0x0f, 0x58, 0xc1, // ADDSS XMM0, XMM1.
        0xc3,                   // RET.
    };
    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16U, 0x90U);
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    auto provider = std::make_shared<SleighPcodeProvider>("x86-64.sla", memory, x86_64_context());
    const auto make_providers = [&]() {
        ProviderContext providers = make_metadata(
            {}, {floating_type("float", 4), pointer_type("float *", "float")},
            {{entry, make_prototype("__fastcall", "float", Storage{"register", 0x1200U, 4U},
                                    {PrototypeParameterDescription{"param_1", "float *",
                                                                  Storage{"register", 0x08U, 8U}},
                                     PrototypeParameterDescription{"param_2", "float",
                                                                  Storage{"register", 0x1240U, 4U}}})}});
        providers.pcode = provider;
        providers.memory = memory;
        return providers;
    };

    Decompiler decompiler(make_x86_64_architecture(), make_providers());
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"packed_load_scalar_float", entry, entry + function_bytes.size()});
    ArchitectureDescription without_lane_metadata = make_x86_64_architecture();
    for (RegisterDescription& register_description : without_lane_metadata.registers) {
        register_description.vector_lane_sizes.clear();
    }
    Decompiler baseline_decompiler(std::move(without_lane_metadata), make_providers());
    const DecompilationResult baseline_result = baseline_decompiler.decompile(
        FunctionDescription{"packed_load_scalar_float", entry, entry + function_bytes.size()});

    ASSERT_FALSE(result.c_source.empty());
    ASSERT_FALSE(result.high_pcode.empty());
    SCOPED_TRACE(result.c_source);
    EXPECT_NE(result.high_pcode, baseline_result.high_pcode);
    EXPECT_NE(result.c_source.find("param_1"), std::string::npos);
    EXPECT_NE(result.c_source.find("param_2"), std::string::npos);
    EXPECT_NE(result.c_source.find("+"), std::string::npos);
    EXPECT_EQ(result.c_source.find("uint4"), std::string::npos);
}

/// Verifies a provider prototype without an explicit return register does not lock the x64 default RAX location when
/// the function's return data-flow is carried by XMM0. This matches GZF's saved function metadata, which retains the
/// return type but omits an ABI return-storage field.
TEST(DecompilerExamples, X64ProviderPrototypeRecoversImplicitXmmReturnStorage) {
    constexpr std::uint64_t entry = 0x140374108;
    std::vector<std::uint8_t> function_bytes{
        0x48, 0x8b, 0x81, 0xa0, 0x05, 0x00, 0x00, // MOV RAX, [RCX + 0x5a0].
        0x0f, 0x28, 0x48, 0x70,                   // MOVAPS XMM1, [RAX + 0x70].
        0x0f, 0x28, 0xc1,                         // MOVAPS XMM0, XMM1.
        0x0f, 0x28, 0xd1,                         // MOVAPS XMM2, XMM1.
        0xf3, 0x0f, 0x59, 0x81, 0x40, 0x01, 0x00, 0x00, // MULSS XMM0, [RCX + 0x140].
        0x0f, 0xc6, 0xd1, 0x55,                   // SHUFPS XMM2, XMM1, 0x55.
        0xf3, 0x0f, 0x10, 0x48, 0x78,             // MOVSS XMM1, [RAX + 0x78].
        0xf3, 0x0f, 0x59, 0x91, 0x44, 0x01, 0x00, 0x00, // MULSS XMM2, [RCX + 0x144].
        0xf3, 0x0f, 0x59, 0x89, 0x48, 0x01, 0x00, 0x00, // MULSS XMM1, [RCX + 0x148].
        0xf3, 0x0f, 0x58, 0xd0,                   // ADDSS XMM2, XMM0.
        0xf3, 0x0f, 0x10, 0x05, 0x86, 0x8b, 0x58, 0x01, // MOVSS XMM0, [0x1418fcccc].
        0xf3, 0x0f, 0x58, 0xd1,                   // ADDSS XMM2, XMM1.
        0xf3, 0x0f, 0x59, 0x15, 0x9a, 0xee, 0x4c, 0x01, // MULSS XMM2, [0x141842fec].
        0x0f, 0x2f, 0xd0,                         // COMISS XMM2, XMM0.
        0x77, 0x03,                               // JA RET.
        0x0f, 0x28, 0xc2,                         // MOVAPS XMM0, XMM2.
        0xc3,                                     // RET.
    };
    const std::size_t function_size = function_bytes.size();
    function_bytes.insert(function_bytes.end(), 16U, 0x90U); // Sleigh read-ahead padding.
    auto memory = std::make_shared<SparseMemory>(entry, std::move(function_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory, x86_64_context());
    ArchitectureDescription architecture = make_x86_64_architecture();
    architecture.calling_convention = "default";
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata = MetadataBuilder{}
                                   .type(legacy_type("undefined8", 8, TypeKind::unknown))
                                   .type(pointer_type("undefined8 *", "undefined8"))
                                   .prototype(entry,
                                              make_prototype("__thiscall", "undefined8", std::nullopt,
                                                             {PrototypeParameterDescription{
                                                                 .name = "this",
                                                                 .type_name = "undefined8 *",
                                                                 .this_pointer = true,
                                                             }}))
                                   .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"implicit_xmm_return", entry, entry + function_size});

    ASSERT_FALSE(result.c_source.empty());
    ASSERT_TRUE(result.recovered_prototype.return_storage.has_value());
    EXPECT_EQ(result.recovered_prototype.return_storage->space.name(), "register");
    EXPECT_EQ(result.recovered_prototype.return_storage->offset, 0x1200U); // XMM0.
    EXPECT_EQ(result.c_source.find("return this->"), std::string::npos);
}

/// Keeps a provider's class-pointer receiver type when native ABI assignment supplies its register location.
TEST(DecompilerExamples, X64ProviderReceiverKeepsDeclaredTypeWithoutExplicitStorage) {
    constexpr std::uint64_t entry = 0x140374208;
    std::vector<std::uint8_t> image_bytes{0xc3};
    image_bytes.insert(image_bytes.end(), 16U, 0x90U);
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory, x86_64_context());
    ArchitectureDescription architecture = make_x86_64_architecture();
    architecture.calling_convention = "default";
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata = MetadataBuilder{}
                                   .type(legacy_type("crt::cached_ptd_host_", 0x40U, TypeKind::structure))
                                   .type(pointer_type("crt::cached_ptd_host_ *", "crt::cached_ptd_host_"))
                                   .prototype(entry,
                                              make_prototype("__thiscall", "void", std::nullopt,
                                                             {PrototypeParameterDescription{
                                                                 .name = "this",
                                                                 .type_name = "crt::cached_ptd_host_ *",
                                                                 .this_pointer = true,
                                                             }}))
                                   .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(std::move(architecture), std::move(providers));
    const DecompilationResult result =
        decompiler.decompile(FunctionDescription{"typed_implicit_receiver", entry, entry + 1U});

    ASSERT_FALSE(result.c_source.empty());
    EXPECT_NE(result.c_source.find("crt::cached_ptd_host_ * this"), std::string::npos) << result.c_source;
    EXPECT_EQ(result.recovered_prototype.parameters.size(), 1U);
    EXPECT_EQ(result.recovered_prototype.parameters.front().type_name, "crt::cached_ptd_host_ *");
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
    EXPECT_EQ(parameters[1].storage->offset, 0x1240U); // XMM1: second argument position, not first float slot.
    ASSERT_TRUE(parameters[2].storage.has_value());
    EXPECT_EQ(parameters[2].storage->space.name(), "register");
    EXPECT_EQ(parameters[2].storage->offset, 0x80U); // R8: third argument position.
    ASSERT_TRUE(parameters[3].storage.has_value());
    EXPECT_EQ(parameters[3].storage->space.name(), "register");
    EXPECT_EQ(parameters[3].storage->offset, 0x12c0U); // XMM3: fourth argument position.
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

/// Preserves an explicit receiver marker when the selected native calling-convention model has no this-pointer rule.
TEST(DecompilerLowPcode, RetainsExplicitThisPointerRoleInRecoveredPrototype) {
    constexpr std::uint64_t entry = 0x140001180U;
    AdvancedLowPcodeProgram program{entry};
    program.add(low_pcode::RETURN(advanced_const(0U)));

    TypeDescription object_type;
    object_type.name = "Object";
    object_type.size = 8U;
    object_type.alignment = 8U;
    object_type.kind = TypeKind::structure;
    auto receiver = parameter("this", "Object *", Storage{"registers", 0x10U, 8U});
    receiver.this_pointer = true;
    ProviderContext metadata = MetadataBuilder{}
                                   .type(std::move(object_type))
                                   .type(pointer_type("Object *", "Object"))
                                   .prototype(entry, make_prototype("generic_lowpcode_cc", "void", std::nullopt,
                                                                    {std::move(receiver)}))
                                   .build();

    const auto run = run_advanced_low_pcode(entry, std::move(program), "receiver_marker", std::move(metadata));

    ASSERT_TRUE(run.has_value());
    ASSERT_EQ(run->result.recovered_prototype.parameters.size(), 1U);
    EXPECT_TRUE(run->result.recovered_prototype.parameters.front().this_pointer);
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

/// Keeps byte-lane indices alive when an x64 function spills and reloads a parameter through a stack pointer.
TEST(DecompilerExamples, Gta5StackSpilledIndexedLoadsKeepParameterByteIndices) {
    constexpr std::uint64_t entry = 0x1417623e0U;
    const std::vector<std::uint8_t> function_bytes{
        0x48U, 0x89U, 0x54U, 0x24U, 0x10U, 0x89U, 0x4cU, 0x24U, 0x08U, 0x48U, 0x83U, 0xecU,
        0x18U, 0x48U, 0x8dU, 0x44U, 0x24U, 0x20U, 0x48U, 0x89U, 0x04U, 0x24U, 0xb8U, 0x01U,
        0x00U, 0x00U, 0x00U, 0x48U, 0x6bU, 0xc0U, 0x00U, 0x48U, 0x8bU, 0x0cU, 0x24U, 0x0fU,
        0xb6U, 0x04U, 0x01U, 0xb9U, 0x01U, 0x00U, 0x00U, 0x00U, 0x48U, 0x6bU, 0xc9U, 0x00U,
        0x48U, 0x8bU, 0x14U, 0x24U, 0x4cU, 0x8bU, 0x44U, 0x24U, 0x28U, 0x41U, 0x0fU, 0xb6U,
        0x04U, 0x00U, 0x88U, 0x04U, 0x0aU, 0xb8U, 0x01U, 0x00U, 0x00U, 0x00U, 0x48U, 0x6bU,
        0xc0U, 0x01U, 0x48U, 0x8bU, 0x0cU, 0x24U, 0x0fU, 0xb6U, 0x04U, 0x01U, 0xb9U, 0x01U,
        0x00U, 0x00U, 0x00U, 0x48U, 0x6bU, 0xc9U, 0x01U, 0x48U, 0x8bU, 0x14U, 0x24U, 0x4cU,
        0x8bU, 0x44U, 0x24U, 0x28U, 0x41U, 0x0fU, 0xb6U, 0x04U, 0x00U, 0x88U, 0x04U, 0x0aU,
        0xb8U, 0x01U, 0x00U, 0x00U, 0x00U, 0x48U, 0x6bU, 0xc0U, 0x02U, 0x48U, 0x8bU, 0x0cU,
        0x24U, 0x0fU, 0xb6U, 0x04U, 0x01U, 0xb9U, 0x01U, 0x00U, 0x00U, 0x00U, 0x48U, 0x6bU,
        0xc9U, 0x02U, 0x48U, 0x8bU, 0x14U, 0x24U, 0x4cU, 0x8bU, 0x44U, 0x24U, 0x28U, 0x41U,
        0x0fU, 0xb6U, 0x04U, 0x00U, 0x88U, 0x04U, 0x0aU, 0xb8U, 0x01U, 0x00U, 0x00U, 0x00U,
        0x48U, 0x6bU, 0xc0U, 0x03U, 0x48U, 0x8bU, 0x0cU, 0x24U, 0x0fU, 0xb6U, 0x04U, 0x01U,
        0xb9U, 0x01U, 0x00U, 0x00U, 0x00U, 0x48U, 0x6bU, 0xc9U, 0x03U, 0x48U, 0x8bU, 0x14U,
        0x24U, 0x4cU, 0x8bU, 0x44U, 0x24U, 0x28U, 0x41U, 0x0fU, 0xb6U, 0x04U, 0x00U, 0x88U,
        0x04U, 0x0aU, 0x8bU, 0x44U, 0x24U, 0x20U, 0x48U, 0x83U, 0xc4U, 0x18U, 0xc3U,
    };
    ASSERT_EQ(function_bytes.size(), 203U);

    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16U, 0x90U); // Sleigh read-ahead padding.
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata = MetadataBuilder{}
                                  .type(legacy_type("void", 1, TypeKind::void_type))
                                  .type(legacy_type("undefined4", 4, TypeKind::unknown))
                                  .type(legacy_type("longlong", 8, TypeKind::signed_integer))
                                  .prototype(entry,
                                             make_prototype("__cdecl", "undefined4", storage("register", 0, 4),
                                                            {parameter("param_1", "undefined4", storage("register", 8, 4)),
                                                             parameter("param_2", "longlong",
                                                                       storage("register", 0x10, 8))}))
                                  .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(make_x86_64_architecture(), std::move(providers));
    const DecompilationResult result = decompiler.decompile(FunctionDescription{"FUN_1417623e0", entry,
                                                                                entry + function_bytes.size(), true});

    ASSERT_EQ(result.raw_instructions.size(), 48U);
    EXPECT_EQ(result.c_source.find("halt_missing()"), std::string::npos) << result.c_source;
    EXPECT_EQ(result.c_source.find("return *param_2;"), std::string::npos) << result.c_source;
    std::size_t second_parameter_uses{};
    for (std::size_t cursor = 0U;
         (cursor = result.c_source.find("param_2", cursor)) != std::string::npos; ++cursor)
        ++second_parameter_uses;
    EXPECT_GE(second_parameter_uses, 5U) << result.c_source;
}

/// Retains byte writes whose ranges overlap a spilled four-byte parameter.
TEST(DecompilerExamples, Gta5OverlappingStackByteStoresReconstructReturn) {
    constexpr std::uint64_t entry = 0x1417624c0U;
    const std::vector<std::uint8_t> function_bytes{
        0x89U, 0x4CU, 0x24U, 0x08U, 0x48U, 0x83U, 0xECU, 0x18U, 0x48U, 0x8DU, 0x44U, 0x24U, 0x20U, 0x48U, 0x89U, 0x44U,
        0x24U, 0x08U, 0xB8U, 0x01U, 0x00U, 0x00U, 0x00U, 0x48U, 0x6BU, 0xC0U, 0x00U, 0x48U, 0x8BU, 0x4CU, 0x24U, 0x08U,
        0x0FU, 0xB6U, 0x04U, 0x01U, 0x88U, 0x04U, 0x24U, 0xB8U, 0x01U, 0x00U, 0x00U, 0x00U, 0x48U, 0x6BU, 0xC0U, 0x01U,
        0xB9U, 0x01U, 0x00U, 0x00U, 0x00U, 0x48U, 0x6BU, 0xC9U, 0x00U, 0x48U, 0x8BU, 0x54U, 0x24U, 0x08U, 0x4CU, 0x8BU,
        0x44U, 0x24U, 0x08U, 0x41U, 0x0FU, 0xB6U, 0x04U, 0x00U, 0x88U, 0x04U, 0x0AU, 0xB8U, 0x01U, 0x00U, 0x00U, 0x00U,
        0x48U, 0x6BU, 0xC0U, 0x02U, 0xB9U, 0x01U, 0x00U, 0x00U, 0x00U, 0x48U, 0x6BU, 0xC9U, 0x01U, 0x48U, 0x8BU, 0x54U,
        0x24U, 0x08U, 0x4CU, 0x8BU, 0x44U, 0x24U, 0x08U, 0x41U, 0x0FU, 0xB6U, 0x04U, 0x00U, 0x88U, 0x04U, 0x0AU, 0xB8U,
        0x01U, 0x00U, 0x00U, 0x00U, 0x48U, 0x6BU, 0xC0U, 0x03U, 0xB9U, 0x01U, 0x00U, 0x00U, 0x00U, 0x48U, 0x6BU, 0xC9U,
        0x02U, 0x48U, 0x8BU, 0x54U, 0x24U, 0x08U, 0x4CU, 0x8BU, 0x44U, 0x24U, 0x08U, 0x41U, 0x0FU, 0xB6U, 0x04U, 0x00U,
        0x88U, 0x04U, 0x0AU, 0xB8U, 0x01U, 0x00U, 0x00U, 0x00U, 0x48U, 0x6BU, 0xC0U, 0x03U, 0x48U, 0x8BU, 0x4CU, 0x24U,
        0x08U, 0x0FU, 0xB6U, 0x14U, 0x24U, 0x88U, 0x14U, 0x01U, 0x8BU, 0x44U, 0x24U, 0x20U, 0x48U, 0x83U, 0xC4U, 0x18U,
        0xC3U,
    };
    ASSERT_EQ(function_bytes.size(), 177U);

    std::vector<std::uint8_t> image_bytes = function_bytes;
    image_bytes.insert(image_bytes.end(), 16U, 0x90U); // Sleigh read-ahead padding.
    auto memory = std::make_shared<SparseMemory>(entry, std::move(image_bytes));
    SleighPcodeProvider provider("x86-64.sla", memory,
                                 {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}});
    ProviderContext providers;
    providers.pcode = std::make_shared<SleighPcodeProvider>(std::move(provider));
    providers.memory = memory;
    ProviderContext metadata = MetadataBuilder{}
                                  .type(legacy_type("undefined4", 4, TypeKind::unknown))
                                  .prototype(entry,
                                             make_prototype("__cdecl", "undefined4", storage("register", 0, 4),
                                                            {parameter("param_1", "undefined4", storage("register", 8, 4))}))
                                  .build();
    install_metadata(providers, metadata);

    Decompiler decompiler(make_x86_64_architecture(), std::move(providers));
    const DecompilationResult result = decompiler.decompile(FunctionDescription{"FUN_1417624c0", entry,
                                                                                entry + function_bytes.size(), true});

    ASSERT_EQ(result.raw_instructions.size(), 41U);
    EXPECT_EQ(result.c_source.find("halt_missing()"), std::string::npos) << result.c_source;
    EXPECT_EQ(result.c_source.find("return param_1;"), std::string::npos) << result.c_source;
    // Ghidra spells this byte rotation as four field assignments; the C printer
    // combines the low byte and upper 24 bits into the equivalent CONCAT13.
    EXPECT_NE(result.c_source.find("CONCAT13("), std::string::npos) << result.c_source;
    EXPECT_NE(result.c_source.find("._1_3_"), std::string::npos) << result.c_source;
    EXPECT_EQ(result.c_source.find("return param_1;"), std::string::npos) << result.c_source;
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
    providers.functions = std::make_shared<FunctionIdentityTableProvider>(
        std::vector<FunctionDescription>{{"first_helper", 0x14032b6f4, 0x14032b6f5},
                                        {"second_helper", 0x14032b5e0, 0x14032b5e1}});
    ProviderContext metadata =
        MetadataBuilder{}
            .symbol(0x140333210, "FUN_140333210")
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

    EXPECT_NE(result.c_source.find("first_helper("), std::string::npos) << result.c_source;
    EXPECT_NE(result.c_source.find("second_helper("), std::string::npos) << result.c_source;
    EXPECT_EQ(result.c_source.find("FUN_536"), std::string::npos) << result.c_source;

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
        // Keep the SLEIGH operation name in generated code so this unsupported vector instruction remains explicit.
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
