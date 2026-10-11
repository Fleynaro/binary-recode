// Module purpose: This module implements the standalone native decompiler pipeline over ReCode providers. It validates
// decoded p-code, drives Ghidra-compatible flow/SSA/actions, and captures immutable graph and source provenance before
// native state is released.
module;

#include <pugixml.hpp>

module decompiler;
import std;
import recode.runtime.telemetry;
import recode.decompiler;
import recode.decompiler.paramid;
import recode.decompiler.signature;
import sleigh_runtime;

// Provider frontend provenance: this adapter invokes the ported Ghidra engine
// under this project's explicit provider boundary; analysis algorithms remain in the
// source files mapped by services/decompiler/CMakeLists.txt.

namespace recode::decompiler {
namespace telemetry = recode::runtime::telemetry;
namespace detail {

/// Summarizes visible warning and error comments in generated C source.
struct OutputDiagnosticCommentCounts final {
    /// Number of block comments rendered as warnings.
    std::uint64_t warning_count{};
    /// Number of block comments rendered as errors.
    std::uint64_t error_count{};
    /// Exact warning bodies needed to backfill any source path that bypasses Funcdata warning helpers.
    std::vector<std::string> warning_bodies;
    /// Exact error bodies, which are always mirrored to mandatory ERROR telemetry.
    std::vector<std::string> error_bodies;
};

/// Counts visible warning and error comments while ignoring string and character literals.
/// @param source Generated C source whose visible diagnostics are reconciled with structured telemetry.
/// @return Number of warning and error block comments found in actual source comments.
[[nodiscard]] static OutputDiagnosticCommentCounts count_output_diagnostic_comments(std::string_view source) {
    OutputDiagnosticCommentCounts counts;
    std::size_t index{};
    while (index < source.size()) {
        // Skip quoted text so a string literal containing comment syntax cannot inflate output diagnostics.
        if (source[index] == '"' || source[index] == '\'') {
            const char delimiter = source[index++];
            bool escaped = false;
            while (index < source.size()) {
                const char value = source[index++];
                if (escaped) {
                    escaped = false;
                } else if (value == '\\') {
                    escaped = true;
                } else if (value == delimiter) {
                    break;
                }
            }
            continue;
        }
        // Line comments are not native warning comments and cannot contain a block-comment boundary.
        if (source[index] == '/' && index + 1U < source.size() && source[index + 1U] == '/') {
            const auto line_end = source.find('\n', index + 2U);
            index = line_end == std::string_view::npos ? source.size() : line_end + 1U;
            continue;
        }
        // Inspect only actual block-comment bodies because these are how PrintC emits warning diagnostics.
        if (source[index] == '/' && index + 1U < source.size() && source[index + 1U] == '*') {
            const auto comment_end = source.find("*/", index + 2U);
            if (comment_end == std::string_view::npos)
                break;
            std::size_t content = index + 2U;
            while (content < comment_end && std::isspace(static_cast<unsigned char>(source[content])))
                ++content;
            const auto body = source.substr(content, comment_end - content);
            if (body.starts_with("WARNING") || body.starts_with("DISPLAY WARNING")) {
                ++counts.warning_count;
                counts.warning_bodies.emplace_back(body);
            } else if (body.starts_with("ERROR") || body.starts_with("DISPLAY ERROR") || body.starts_with("FATAL")) {
                ++counts.error_count;
                counts.error_bodies.emplace_back(body);
            }
            index = comment_end + 2U;
            continue;
        }
        ++index;
    }
    return counts;
}

/// Stores bounded shape counts for C source without retaining source text in ordinary telemetry.
struct CRenderQuality final {
    /// Number of lines in generated source, including a final unterminated line.
    std::uint64_t line_count{};
    /// Number of statement terminators outside comments and literals.
    std::uint64_t statement_count{};
    /// Number of declaration-like type tokens in generated source.
    std::uint64_t declaration_token_count{};
    /// Number of labels, goto statements, switch statements, and switch cases.
    std::uint64_t label_count{};
    std::uint64_t goto_count{};
    std::uint64_t switch_count{};
    std::uint64_t switch_case_count{};
    /// Number of identifier-led call-like expressions, including a small number of declaration false positives.
    std::uint64_t call_like_count{};
    /// Number of explicit native `undefined` type spellings in output.
    std::uint64_t undefined_type_count{};
    /// Number of cast-like type tokens immediately following an opening parenthesis.
    std::uint64_t cast_like_count{};
    /// Number of C block or line comments outside string and character literals.
    std::uint64_t comment_count{};
};

/// Counts readable source-shape indicators while skipping comments and quoted literals.
/// @param source Generated C text whose complexity is summarized as numeric attributes.
/// @return Approximate source shape counts; no source body is copied into telemetry.
[[nodiscard]] static CRenderQuality count_c_render_quality(std::string_view source) {
    CRenderQuality result;
    result.line_count = static_cast<std::uint64_t>(std::ranges::count(source, '\n')) +
                        static_cast<std::uint64_t>(!source.empty() && source.back() != '\n');
    constexpr std::array<std::string_view, 12> declaration_tokens{
        "void", "char", "short", "int", "long", "float", "double", "struct", "union", "enum", "typedef",
        "undefined"};
    constexpr std::array<std::string_view, 4> cast_tokens{"char", "int", "long", "undefined"};
    constexpr std::array<std::string_view, 5> non_call_tokens{"if", "while", "for", "switch", "sizeof"};
    std::string_view previous_identifier;
    std::size_t index{};
    while (index < source.size()) {
        if (source[index] == '"' || source[index] == '\'') {
            const char delimiter = source[index++];
            bool escaped = false;
            while (index < source.size()) {
                const char value = source[index++];
                if (escaped)
                    escaped = false;
                else if (value == '\\')
                    escaped = true;
                else if (value == delimiter)
                    break;
            }
            previous_identifier = {};
            continue;
        }
        if (source[index] == '/' && index + 1U < source.size() && source[index + 1U] == '/') {
            ++result.comment_count;
            const auto end = source.find('\n', index + 2U);
            index = end == std::string_view::npos ? source.size() : end;
            previous_identifier = {};
            continue;
        }
        if (source[index] == '/' && index + 1U < source.size() && source[index + 1U] == '*') {
            ++result.comment_count;
            const auto end = source.find("*/", index + 2U);
            index = end == std::string_view::npos ? source.size() : end + 2U;
            previous_identifier = {};
            continue;
        }
        const auto character = static_cast<unsigned char>(source[index]);
        if (std::isalpha(character) || character == '_') {
            const std::size_t start = index++;
            while (index < source.size()) {
                const auto next = static_cast<unsigned char>(source[index]);
                if (!std::isalnum(next) && next != '_')
                    break;
                ++index;
            }
            const std::string_view token = source.substr(start, index - start);
            if (std::ranges::find(declaration_tokens, token) != declaration_tokens.end())
                ++result.declaration_token_count;
            if (token == "undefined")
                ++result.undefined_type_count;
            if (token == "goto")
                ++result.goto_count;
            if (token == "switch")
                ++result.switch_count;
            if (token == "case" || token == "default")
                ++result.switch_case_count;
            previous_identifier = token;
            continue;
        }
        if (source[index] == ';')
            ++result.statement_count;
        if (source[index] == ':' && !previous_identifier.empty())
            ++result.label_count;
        if (source[index] == '(' && !previous_identifier.empty()) {
            if (std::ranges::find(cast_tokens, previous_identifier) != cast_tokens.end())
                ++result.cast_like_count;
            if (std::ranges::find(non_call_tokens, previous_identifier) == non_call_tokens.end())
                ++result.call_like_count;
        }
        if (!std::isspace(character))
            previous_identifier = {};
        ++index;
    }
    return result;
}

/// Formats an address-space offset as unsigned hexadecimal text for readable telemetry attributes.
/// @param offset Address offset to render without narrowing it to a signed integer.
/// @return Lowercase `0x`-prefixed hexadecimal offset.
[[nodiscard]] static std::string hex_offset(std::uint64_t offset) {
    std::ostringstream text;
    text << "0x" << std::hex << offset;
    return text.str();
}

/// Returns the stable numeric encoding of a canonical p-code opcode.
[[nodiscard]] constexpr std::uint32_t opcode_value(recode::core::PcodeOpcode opcode) noexcept {
    return std::to_underlying(opcode);
}

/// Emits a bounded full-stage snapshot only when decompiler TRACE logging is enabled.
static void trace_stage_snapshot(std::string_view stage, std::string_view snapshot,
                                 const FunctionDescription& function) {
    if (!telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
        return;
    }

    try {
        constexpr std::size_t snapshot_limit = 64U * 1024U;
        const std::size_t captured_size = std::min(snapshot.size(), snapshot_limit);
        telemetry::Span snapshot_span{"decompiler.trace.snapshot", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "decompiler"};
        snapshot_span.attribute("recode.function.name", function.name.substr(0, 256));
        snapshot_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        snapshot_span.attribute("recode.decompiler.snapshot.stage", stage);
        snapshot_span.attribute("recode.decompiler.snapshot.source_bytes", static_cast<std::int64_t>(snapshot.size()));
        snapshot_span.attribute("recode.decompiler.snapshot.captured_bytes",
                                static_cast<std::int64_t>(captured_size));
        snapshot_span.attribute("recode.decompiler.snapshot.truncated", captured_size != snapshot.size());
        std::string message;
        message.reserve(captured_size + stage.size() + 64U);
        message.append(stage);
        message.append(" snapshot\n");
        message.append(snapshot.substr(0, captured_size));
        const bool truncated = captured_size != snapshot.size();
        if (truncated) {
            message.append("\n...[truncated ");
            message.append(std::to_string(snapshot.size() - captured_size));
            message.append(" trailing bytes]");
        }

        telemetry::log(
            telemetry::Severity::trace, "decompiler", message,
            std::array{telemetry::Field{"recode.decompiler.stage", std::string{stage}},
                       telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                       telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                       telemetry::Field{"recode.decompiler.snapshot_bytes", static_cast<std::int64_t>(snapshot.size())},
                       telemetry::Field{"recode.decompiler.snapshot_truncated", truncated}});
        snapshot_span.result(truncated ? "captured_truncated" : "captured");
    } catch (...) {
        telemetry::log_required(
            telemetry::Severity::warning, "decompiler", "Decompiler stage snapshot could not be constructed",
            std::array{telemetry::Field{"recode.diagnostic.code", "decompiler.snapshot_capture_failed"},
                       telemetry::Field{"recode.diagnostic.scope", "telemetry"},
                       telemetry::Field{"recode.diagnostic.origin", std::string{stage}},
                       telemetry::Field{"recode.diagnostic.severity", "WARN"},
                       telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                       telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)}});
    }
}

/// Checks one provider storage record before it is converted to native
/// VarnodeData. Non-empty spaces and non-zero, non-wrapping ranges are
/// required because the native engine cannot represent malformed varnodes.
static void validate_storage(const Storage& storage, std::string_view context) {
    if (storage.space.empty() || storage.size == 0) {
        throw ghidra::BadDataError(std::string(context) + " has an empty space or zero size");
    }
    if (storage.size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
        throw ghidra::BadDataError(std::string(context) + " exceeds the native varnode size limit");
    }
    // Constant-space offsets are values, not byte addresses, and may use the
    // full uint64 range without making the represented varnode wrap.
    if (storage.space.name() != "const" &&
        storage.offset > std::numeric_limits<std::uint64_t>::max() - (storage.size - 1U)) {
        throw ghidra::BadDataError(std::string(context) + " address range overflows");
    }
}

/// Validates the provider input count against the native p-code operation
/// contract before `validate_instruction` accepts the record.
static void validate_provider_pcode_arity(const PcodeOperation& operation);

/// Validates one complete provider instruction at the frontend boundary.
/// Opcode values are checked before the native enum cast, while every storage
/// range and the instruction end address are checked for representability.
/// This is the provider-side equivalent of the bounds assumptions in
/// `Ghidra/Features/Decompiler/src/decompile/cpp/translate.cc`.
static void validate_instruction(const Instruction& instruction, std::uint64_t requested_address) {
    if (instruction.address != requested_address) {
        throw ghidra::BadDataError("Provider returned an instruction at a different address");
    }
    if (instruction.length == 0 ||
        instruction.length > static_cast<std::size_t>(std::numeric_limits<ghidra::int4>::max()) ||
        requested_address > std::numeric_limits<std::uint64_t>::max() - instruction.length) {
        throw ghidra::BadDataError("Provider returned an invalid instruction length or overflowing address");
    }
    for (const PcodeOperation& operation : instruction.pcode) {
        if (opcode_value(operation.opcode) == 0 ||
            opcode_value(operation.opcode) >= static_cast<std::uint32_t>(ghidra::CPUI_MAX)) {
            throw ghidra::BadDataError("Provider returned an invalid p-code opcode");
        }
        validate_provider_pcode_arity(operation);
        if (operation.output) {
            validate_storage(*operation.output, "P-code output");
        }
        if (operation.inputs.size() > static_cast<std::size_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw ghidra::BadDataError("P-code input count exceeds the native limit");
        }
        for (const Storage& input : operation.inputs) {
            validate_storage(input, "P-code input");
        }
    }
}

/// Returns whether a legacy LOAD/STORE constant selector names the supplied
/// memory space. `memory_space` is the canonical frontend field, but the old
/// selector is accepted without dropping a real constant address.
static bool has_matching_memory_selector(const PcodeOperation& operation, ghidra::AddrSpace* memory_space,
                                         const ghidra::Translate* translator) {
    if (operation.inputs.empty() || operation.inputs.front().space.name() != "const") {
        return false;
    }
    const ghidra::Address encoded_space = translator->createConstFromSpace(memory_space);
    return operation.inputs.front().offset == encoded_space.getOffset();
}

/// Checks a provider storage range against the actual native address space
/// limit after its name has been resolved.
static void validate_space_range(const Storage& storage, ghidra::AddrSpace* space, std::string_view context) {
    if (space->getType() == ghidra::IPTR_CONSTANT) {
        return;
    }
    if (storage.offset > space->getHighest() || storage.size - 1U > space->getHighest() - storage.offset) {
        throw ghidra::BadDataError(std::string(context) + " exceeds its address space");
    }
}

/// Returns one provider storage sequence while rejecting ambiguous single and
/// split representations. Ordered sequences use the native decompiler's
/// most-significant-to-least-significant convention from `translate.cc`.
static std::vector<Storage> provider_storage_sequence(const std::optional<Storage>& single,
                                                      const std::vector<Storage>& ordered, std::string_view context) {
    if (single && !ordered.empty()) {
        throw ghidra::BadDataError(std::string(context) + " specifies both one storage location and ordered pieces");
    }
    if (!ordered.empty()) {
        return ordered;
    }
    if (single) {
        return {*single};
    }
    return {};
}

/// Validates provider input counts before the native `PcodeEmitFd::dump`
/// implementation can index its `vars` array. The fixed arities mirror the
/// operation contracts in `typeop.cc`; CALL-like and metadata operations retain
/// their original variable-tail forms. LOAD/STORE use one fewer public operand
/// when `memory_space` carries the address-space selector, while a matching
/// leading constant remains accepted for compatibility with native p-code.
/// The frontend rejects malformed records before native emission, preserving
/// the provider boundary's diagnostic rather than exposing a native crash.
/// Original indexing boundary: `Ghidra/Features/Decompiler/src/decompile/cpp/funcdata.cc`,
/// `PcodeEmitFd::dump`, and `translate.cc`, `PcodeEmit::dump` callers.
static void validate_provider_pcode_arity(const PcodeOperation& operation) {
    const auto opname = [&] {
        return std::string(ghidra::get_opname(static_cast<ghidra::OpCode>(opcode_value(operation.opcode))));
    };
    const auto fail_exact = [&](std::size_t expected) {
        if (operation.inputs.size() != expected) {
            throw ghidra::BadDataError("Provider p-code " + opname() + " has " +
                                       std::to_string(operation.inputs.size()) + " inputs; expected " +
                                       std::to_string(expected));
        }
    };
    const auto fail_minimum = [&](std::size_t expected) {
        if (operation.inputs.size() < expected) {
            throw ghidra::BadDataError("Provider p-code " + opname() + " has " +
                                       std::to_string(operation.inputs.size()) + " inputs; expected at least " +
                                       std::to_string(expected));
        }
    };
    const auto fail_memory = [&](std::size_t canonical, std::size_t native) {
        if (!operation.memory_space) {
            fail_exact(native);
            return;
        }
        if (operation.inputs.size() == canonical) {
            return;
        }
        if (operation.inputs.size() == native && !operation.inputs.front().space.empty() &&
            operation.inputs.front().space.name() == "const") {
            return;
        }
        throw ghidra::BadDataError("Provider p-code " + opname() + " has " + std::to_string(operation.inputs.size()) +
                                   " inputs; expected " + std::to_string(canonical) + " canonical operands or " +
                                   std::to_string(native) + " operands with a leading constant-space selector");
    };

    switch (static_cast<ghidra::OpCode>(opcode_value(operation.opcode))) {
        case ghidra::CPUI_COPY:
            fail_exact(1);
            break;
        case ghidra::CPUI_LOAD:
            fail_memory(1, 2);
            break;
        case ghidra::CPUI_STORE:
            fail_memory(2, 3);
            break;
        case ghidra::CPUI_BRANCH:
        case ghidra::CPUI_BRANCHIND:
            fail_exact(1);
            break;
        case ghidra::CPUI_CBRANCH:
            fail_exact(2);
            break;
        case ghidra::CPUI_CALL:
        case ghidra::CPUI_CALLIND:
        case ghidra::CPUI_CALLOTHER:
        case ghidra::CPUI_RETURN:
        case ghidra::CPUI_MULTIEQUAL:
        case ghidra::CPUI_CPOOLREF:
        case ghidra::CPUI_NEW:
            fail_minimum(1);
            break;
        case ghidra::CPUI_INDIRECT:
        case ghidra::CPUI_PIECE:
        case ghidra::CPUI_SUBPIECE:
        case ghidra::CPUI_PTRSUB:
            fail_exact(2);
            break;
        case ghidra::CPUI_PTRADD:
        case ghidra::CPUI_SEGMENTOP:
        case ghidra::CPUI_INSERT:
        case ghidra::CPUI_ZPULL:
        case ghidra::CPUI_SPULL:
            fail_exact(3);
            break;
        case ghidra::CPUI_INT_EQUAL:
        case ghidra::CPUI_INT_NOTEQUAL:
        case ghidra::CPUI_INT_SLESS:
        case ghidra::CPUI_INT_SLESSEQUAL:
        case ghidra::CPUI_INT_LESS:
        case ghidra::CPUI_INT_LESSEQUAL:
        case ghidra::CPUI_INT_ADD:
        case ghidra::CPUI_INT_SUB:
        case ghidra::CPUI_INT_CARRY:
        case ghidra::CPUI_INT_SCARRY:
        case ghidra::CPUI_INT_SBORROW:
        case ghidra::CPUI_INT_XOR:
        case ghidra::CPUI_INT_AND:
        case ghidra::CPUI_INT_OR:
        case ghidra::CPUI_INT_LEFT:
        case ghidra::CPUI_INT_RIGHT:
        case ghidra::CPUI_INT_SRIGHT:
        case ghidra::CPUI_INT_MULT:
        case ghidra::CPUI_INT_DIV:
        case ghidra::CPUI_INT_SDIV:
        case ghidra::CPUI_INT_REM:
        case ghidra::CPUI_INT_SREM:
        case ghidra::CPUI_BOOL_XOR:
        case ghidra::CPUI_BOOL_AND:
        case ghidra::CPUI_BOOL_OR:
        case ghidra::CPUI_FLOAT_EQUAL:
        case ghidra::CPUI_FLOAT_NOTEQUAL:
        case ghidra::CPUI_FLOAT_LESS:
        case ghidra::CPUI_FLOAT_LESSEQUAL:
        case ghidra::CPUI_FLOAT_ADD:
        case ghidra::CPUI_FLOAT_DIV:
        case ghidra::CPUI_FLOAT_MULT:
        case ghidra::CPUI_FLOAT_SUB:
            fail_exact(2);
            break;
        case ghidra::CPUI_INT_ZEXT:
        case ghidra::CPUI_INT_SEXT:
        case ghidra::CPUI_INT_2COMP:
        case ghidra::CPUI_INT_NEGATE:
        case ghidra::CPUI_BOOL_NEGATE:
        case ghidra::CPUI_FLOAT_NAN:
        case ghidra::CPUI_FLOAT_NEG:
        case ghidra::CPUI_FLOAT_ABS:
        case ghidra::CPUI_FLOAT_SQRT:
        case ghidra::CPUI_FLOAT_INT2FLOAT:
        case ghidra::CPUI_FLOAT_FLOAT2FLOAT:
        case ghidra::CPUI_FLOAT_TRUNC:
        case ghidra::CPUI_FLOAT_CEIL:
        case ghidra::CPUI_FLOAT_FLOOR:
        case ghidra::CPUI_FLOAT_ROUND:
        case ghidra::CPUI_CAST:
        case ghidra::CPUI_POPCOUNT:
        case ghidra::CPUI_LZCOUNT:
            fail_exact(1);
            break;
        default:
            throw ghidra::BadDataError("Provider p-code opcode has no native arity contract: " +
                                       std::to_string(opcode_value(operation.opcode)));
    }
}

/// Copies the live native Funcdata provenance graph into stable value records.
///
/// Original sources: `Ghidra/Features/Decompiler/src/decompile/cpp/funcdata.cc`
/// (`Funcdata::beginOpAll`, `Funcdata::beginLoc`) and
/// `Ghidra/Features/Decompiler/src/decompile/cpp/prettyprint.cc`
/// (`EmitMarkup::tagVariable`, `EmitMarkup::tagOp`).  The sequence time is
/// deliberately retained because it is the cross-representation key used by
/// Clang markup `opref` attributes.
static void capture_native_provenance(const ghidra::Funcdata& data, DecompilationResult& result) {
    result.pcode_provenance.clear();
    result.varnode_provenance.clear();
    result.high_control_flow_blocks.clear();
    result.high_control_flow_edges.clear();

    // Funcdata owns the basic graph used by its High P-Code operations. Function-local
    // vector positions provide IDs so edges and phi operands remain portable after release.
    const ghidra::BlockGraph& graph = data.getBasicBlocks();
    std::unordered_map<const ghidra::FlowBlock*, std::uint32_t> block_ids;
    block_ids.reserve(static_cast<std::size_t>(graph.getSize()));
    for (ghidra::int4 index = 0; index < graph.getSize(); ++index) {
        const auto block_id = static_cast<std::uint32_t>(index);
        const ghidra::FlowBlock* flow_block = graph.getBlock(index);
        block_ids.emplace(flow_block, block_id);
        const auto* block = static_cast<const ghidra::BlockBasic*>(flow_block);
        HighControlFlowBlockProvenance snapshot;
        snapshot.id = block_id;
        const ghidra::Address entry_address = block->getEntryAddr();
        if (!entry_address.isInvalid() && entry_address.getSpace() != nullptr) {
            snapshot.address_space = entry_address.getSpace()->getName();
            snapshot.entry_address = entry_address.getOffset();
        }
        result.high_control_flow_blocks.push_back(std::move(snapshot));
    }
    for (ghidra::int4 index = 0; index < graph.getSize(); ++index) {
        const auto* block = static_cast<const ghidra::FlowBlock*>(graph.getBlock(index));
        const auto* basic_block = static_cast<const ghidra::BlockBasic*>(block);
        const ghidra::PcodeOp* terminator = basic_block->lastOp();
        for (ghidra::int4 outgoing = 0; outgoing < block->sizeOut(); ++outgoing) {
            const ghidra::FlowBlock* target = block->getOut(outgoing);
            const auto target_id = block_ids.find(target);
            const auto incoming = block->getOutRevIndex(outgoing);
            if (target_id == block_ids.end() || incoming < 0 || incoming >= target->sizeIn() ||
                target->getIn(incoming) != block)
                throw std::logic_error("Native High CFG edge has inconsistent endpoint slots");
            HighControlFlowEdgeProvenance edge{
                static_cast<std::uint32_t>(index),    target_id->second,
                static_cast<std::uint32_t>(outgoing), static_cast<std::uint32_t>(incoming),
                block->isBackEdgeOut(outgoing),       block->isLoopOut(outgoing),
                block->isIrreducibleOut(outgoing),    block->isGotoOut(outgoing),
                block->isLoopExitOut(outgoing),       block->isDefaultBranch(outgoing),
            };

            // Ghidra's output ordering and PcodeOp polarity flags are separate contracts. Preserve both
            // so later guard analysis can normalize them with the original condition Varnode in hand.
            if (terminator != nullptr && terminator->code() == ghidra::CPUI_CBRANCH) {
                if (terminator->numInput() > 1 && terminator->getIn(1) != nullptr) {
                    edge.condition_state = recode::core::DecompilationHighControlFlowConditionState::cbranch;
                    edge.branch_condition_value = static_cast<std::uint32_t>(terminator->getIn(1)->getCreateIndex());
                    edge.condition_boolean_flip = terminator->isBooleanFlip();
                    edge.fallthrough_when_true = terminator->isFallthruTrue();
                    const ghidra::FlowBlock* true_output = basic_block->getTrueOut();
                    const ghidra::FlowBlock* false_output = basic_block->getFalseOut();
                    if (true_output != nullptr && false_output != nullptr && true_output != false_output) {
                        if (target == true_output)
                            edge.native_true_edge = true;
                        else if (target == false_output)
                            edge.native_true_edge = false;
                    }
                }
            } else if ((terminator == nullptr || terminator->code() != ghidra::CPUI_BRANCHIND) &&
                       block->sizeOut() <= 1) {
                // A single-successor direct/fall-through block has no captured CBRANCH predicate. Indirect
                // branches and multi-target dispatches remain unknown even if the current CFG is narrow.
                edge.condition_state = recode::core::DecompilationHighControlFlowConditionState::no_condition;
            }
            result.high_control_flow_edges.push_back(std::move(edge));
        }
    }

    for (auto iter = data.beginLoc(); iter != data.endLoc(); ++iter) {
        const ghidra::Varnode* varnode = *iter;
        VarnodeProvenance snapshot;
        snapshot.create_index = varnode->getCreateIndex();
        snapshot.space = varnode->getSpace() == nullptr ? std::string{} : varnode->getSpace()->getName();
        snapshot.offset = varnode->getOffset();
        snapshot.size = static_cast<std::uint32_t>(varnode->getSize());
        if (snapshot.space == "iop") {
            // iop stores a native PcodeOp pointer; resolve it while the Funcdata graph is alive so persistence can use
            // the operation's stable sequence number instead of process-specific address bits.
            if (const ghidra::PcodeOp* referenced = ghidra::PcodeOp::getOpFromConst(varnode->getAddr());
                referenced != nullptr)
                snapshot.referenced_operation = referenced->getTime();
        }
        if (const ghidra::PcodeOp* definition = varnode->getDef(); definition != nullptr) {
            snapshot.defining_op = definition->getTime();
        }
        if (!varnode->isFree()) {
            // Some transient SSA Varnodes intentionally have no HighVariable;
            // the native accessor reports that state with LowlevelError rather
            // than a nullable result, so provenance capture must not alter
            // successful decompilation of those graphs.
            try {
                ghidra::HighVariable* high = varnode->getHigh();
                if (high != nullptr) {
                    if (ghidra::Symbol* symbol = high->getSymbol(); symbol != nullptr) {
                        snapshot.high_variable_name = symbol->getName();
                    }
                }
            } catch (const ghidra::LowlevelError&) {
                snapshot.high_variable_name.clear();
            }
        }
        result.varnode_provenance.push_back(std::move(snapshot));
    }

    for (auto iter = data.beginOpAll(); iter != data.endOpAll(); ++iter) {
        const ghidra::PcodeOp* operation = iter->second;
        PcodeOpProvenance snapshot;
        snapshot.sequence = operation->getTime();
        snapshot.opcode = operation->getOpName();
        snapshot.opcode_value = static_cast<std::uint32_t>(operation->code());
        // Native opcode tables use BUILD as an internal Sleigh placeholder for MULTIEQUAL; the exported graph keeps
        // the semantic opcode so merge categorization and consumers agree with the actual SSA operation.
        if (operation->code() == ghidra::CPUI_MULTIEQUAL)
            snapshot.opcode = "MULTIEQUAL";
        snapshot.address_space =
            operation->getAddr().getSpace() == nullptr ? std::string{} : operation->getAddr().getSpace()->getName();
        snapshot.address = operation->getAddr().getOffset();
        if (const ghidra::Varnode* output = operation->getOut(); output != nullptr) {
            snapshot.output_varnode = output->getCreateIndex();
        }
        for (ghidra::int4 slot = 0; slot < operation->numInput(); ++slot) {
            snapshot.input_varnodes.push_back(operation->getIn(slot)->getCreateIndex());
        }
        if ((operation->code() == ghidra::CPUI_LOAD || operation->code() == ghidra::CPUI_STORE) &&
            operation->numInput() > 0) {
            // LOAD/STORE input zero names the target space through a constant Varnode; keeping this separately
            // prevents consumers from mistaking the selector for the effective-address operand.
            try {
                if (ghidra::AddrSpace* memory_space = operation->getIn(0)->getSpaceFromConst(); memory_space != nullptr)
                    snapshot.memory_space = memory_space->getName();
            } catch (const ghidra::LowlevelError&) {
                // Preserve the memory operation with unknown space when native metadata is malformed or incomplete.
            }
        }
        if (const ghidra::BlockBasic* parent = operation->getParent(); parent != nullptr) {
            if (const auto parent_id = block_ids.find(parent); parent_id != block_ids.end())
                snapshot.parent_block = parent_id->second;
            if (operation->code() == ghidra::CPUI_MULTIEQUAL) {
                snapshot.phi_inputs.reserve(static_cast<std::size_t>(operation->numInput()));
                for (ghidra::int4 slot = 0; slot < operation->numInput(); ++slot) {
                    PhiInputProvenance phi_input;
                    phi_input.operand_ordinal = static_cast<std::uint32_t>(slot);
                    if (slot < parent->sizeIn()) {
                        const ghidra::FlowBlock* predecessor = parent->getIn(slot);
                        const auto predecessor_id = block_ids.find(predecessor);
                        const auto predecessor_outgoing = parent->getInRevIndex(slot);
                        if (predecessor_id != block_ids.end() && predecessor_outgoing >= 0 &&
                            predecessor_outgoing < predecessor->sizeOut() &&
                            predecessor->getOut(predecessor_outgoing) == parent) {
                            phi_input.predecessor_block = predecessor_id->second;
                            phi_input.predecessor_outgoing_ordinal = static_cast<std::uint32_t>(predecessor_outgoing);
                            phi_input.incoming_ordinal = static_cast<std::uint32_t>(slot);
                        }
                    }
                    snapshot.phi_inputs.push_back(std::move(phi_input));
                }
            }
        }
        result.pcode_provenance.push_back(std::move(snapshot));
    }
}

/// Reads one signed markup integer while accepting the decimal and hexadecimal
/// forms emitted by the native XML encoder.
static std::optional<std::int64_t> read_markup_signed(const pugi::xml_node& node, const char* name) {
    const pugi::xml_attribute attribute = node.attribute(name);
    if (!attribute) {
        return std::nullopt;
    }
    try {
        std::size_t consumed = 0;
        const std::string value = attribute.as_string();
        const std::int64_t parsed = std::stoll(value, &consumed, 0);
        if (consumed != value.size()) {
            return std::nullopt;
        }
        return parsed;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

/// Reads one unsigned markup reference such as `opref` or `varref`.
static std::optional<std::uint64_t> read_markup_unsigned(const pugi::xml_node& node, const char* name) {
    const pugi::xml_attribute attribute = node.attribute(name);
    if (!attribute) {
        return std::nullopt;
    }
    try {
        std::size_t consumed = 0;
        const std::string value = attribute.as_string();
        const std::uint64_t parsed = std::stoull(value, &consumed, 0);
        if (consumed != value.size()) {
            return std::nullopt;
        }
        return parsed;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

/// Appends one identity to a small deterministic provenance set.
template <typename Value> static void append_unique(std::vector<Value>& values, const Value& value) {
    if (!std::ranges::contains(values, value)) {
        values.push_back(value);
    }
}

/// Identifies markup elements that a viewer can present as clickable tokens.
static bool is_selectable_markup_element(std::string_view element) {
    return element == "variable" || element == "field" || element == "bitfield" || element == "op" ||
           element == "funcname" || element == "value" || element == "syntax" || element == "type" ||
           element == "label" || element == "comment" || element == "return_type";
}

/// Recursively snapshots the native markup tree and returns all operation
/// references below the current element. The returned set lets the caller
/// associate every token in a statement with all of that statement's PcodeOps.
static std::vector<std::uint64_t>
collect_markup_tree(const pugi::xml_node& xml_node, std::optional<std::uint64_t> parent_id,
                    std::optional<std::uint64_t> inherited_statement_id, std::vector<ClangMarkupNodeProvenance>& nodes,
                    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>>& statement_operations) {
    const std::uint64_t node_id = nodes.size();
    const bool statement = std::string_view(xml_node.name()) == "statement";
    const std::optional<std::uint64_t> statement_id = statement ? std::optional{node_id} : inherited_statement_id;
    ClangMarkupNodeProvenance node;
    node.id = node_id;
    node.element = xml_node.name();
    node.content = xml_node.attribute("content").as_string();
    if (node.content.empty()) {
        node.content = xml_node.text().as_string();
    }
    node.selectable = is_selectable_markup_element(node.element);
    node.parent_id = parent_id;
    node.statement_id = statement_id;
    if (const std::optional<std::uint64_t> varnode = read_markup_unsigned(xml_node, "varref"); varnode) {
        node.varnode_ref = static_cast<std::uint32_t>(*varnode);
    }
    node.field_offset = read_markup_signed(xml_node, "off");
    if (const std::optional<std::uint64_t> operation = read_markup_unsigned(xml_node, "opref"); operation) {
        node.primary_operation_ref = *operation;
        node.operation_refs.push_back(*operation);
    }
    nodes.push_back(std::move(node));

    std::vector<std::uint64_t> subtree_operations = nodes.back().operation_refs;
    for (pugi::xml_node child = xml_node.first_child(); child; child = child.next_sibling()) {
        if (child.type() != pugi::node_element) {
            continue;
        }
        const std::vector<std::uint64_t> child_operations =
            collect_markup_tree(child, node_id, statement_id, nodes, statement_operations);
        // A nested statement owns its own source range. Do not fold its
        // operations into the parent's range, otherwise selecting an outer
        // condition also selects every instruction in its body. Non-statement
        // markup remains part of the current statement and keeps multi-op
        // expressions mapped to all of their originating instructions.
        if (std::string_view(child.name()) != "statement") {
            for (const std::uint64_t operation : child_operations) {
                append_unique(subtree_operations, operation);
            }
        }
    }
    if (statement) {
        statement_operations.emplace(node_id, subtree_operations);
    }
    return subtree_operations;
}

/// Converts native Clang XML markup into stable node records and complete
/// Pcode/ASM reverse indexes for the viewer-facing result.
static void capture_structured_clang_provenance(DecompilationResult& result) {
    result.clang_nodes.clear();
    result.instruction_provenance.clear();
    for (PcodeOpProvenance& operation : result.pcode_provenance) {
        operation.clang_node_ids.clear();
        const auto decoded_instruction =
            std::ranges::find_if(result.raw_instructions, [&operation](const Instruction& candidate) {
                return candidate.address == operation.address;
            });
        const std::uint32_t instruction_length = decoded_instruction == result.raw_instructions.end()
                                                     ? 0
                                                     : static_cast<std::uint32_t>(decoded_instruction->length);
        auto instruction =
            std::ranges::find_if(result.instruction_provenance, [&operation](const InstructionProvenance& candidate) {
                return candidate.address_space == operation.address_space && candidate.address == operation.address;
            });
        if (instruction == result.instruction_provenance.end()) {
            result.instruction_provenance.push_back(InstructionProvenance{
                operation.address_space, operation.address, instruction_length, {operation.sequence}, {}});
        } else {
            append_unique(instruction->pcode_operations, operation.sequence);
        }
    }
    std::ranges::sort(result.instruction_provenance,
                      [](const InstructionProvenance& left, const InstructionProvenance& right) {
                          if (left.address_space != right.address_space) {
                              return left.address_space < right.address_space;
                          }
                          return left.address < right.address;
                      });
    for (VarnodeProvenance& varnode : result.varnode_provenance) {
        varnode.clang_node_ids.clear();
    }

    pugi::xml_document document;
    const pugi::xml_parse_result parsed = document.load_string(result.clang_markup.c_str());
    if (!parsed) {
        throw ghidra::LowlevelError("Native Clang markup could not be parsed: " + std::string(parsed.description()));
    }
    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> statement_operations;
    for (pugi::xml_node child = document.first_child(); child; child = child.next_sibling()) {
        if (child.type() == pugi::node_element) {
            collect_markup_tree(child, std::nullopt, std::nullopt, result.clang_nodes, statement_operations);
        }
    }
    for (ClangMarkupNodeProvenance& node : result.clang_nodes) {
        if (node.statement_id.has_value()) {
            node.operation_refs = statement_operations.at(*node.statement_id);
        }
    }

    // The original emitter annotates the case value, while the visible `case`
    // keyword is a syntax token. Link that syntax token to its adjacent value
    // so either part of a case label has deterministic viewer provenance.
    for (std::size_t index = 0; index < result.clang_nodes.size(); ++index) {
        ClangMarkupNodeProvenance& node = result.clang_nodes[index];
        if (node.element != "syntax" || (node.content != "case" && node.content != "default") ||
            !node.operation_refs.empty()) {
            continue;
        }
        for (std::size_t candidate = index + 1; candidate < result.clang_nodes.size(); ++candidate) {
            const ClangMarkupNodeProvenance& value = result.clang_nodes[candidate];
            if (value.parent_id == node.parent_id && value.element == "value" && !value.operation_refs.empty()) {
                node.operation_refs = value.operation_refs;
                break;
            }
        }
    }

    for (ClangMarkupNodeProvenance& node : result.clang_nodes) {
        for (const std::uint64_t sequence : node.operation_refs) {
            const auto operation =
                std::ranges::find_if(result.pcode_provenance, [sequence](const PcodeOpProvenance& candidate) {
                    return candidate.sequence == sequence;
                });
            if (operation == result.pcode_provenance.end()) {
                continue;
            }
            append_unique(operation->clang_node_ids, node.id);
            append_unique(node.originating_addresses, operation->address);
            const auto instruction = std::ranges::find_if(
                result.instruction_provenance, [&operation](const InstructionProvenance& candidate) {
                    return candidate.address_space == operation->address_space &&
                           candidate.address == operation->address;
                });
            if (instruction != result.instruction_provenance.end()) {
                append_unique(instruction->clang_node_ids, node.id);
            }
        }
        if (node.varnode_ref.has_value()) {
            const auto varnode =
                std::ranges::find_if(result.varnode_provenance, [&node](const VarnodeProvenance& candidate) {
                    return candidate.create_index == *node.varnode_ref;
                });
            if (varnode != result.varnode_provenance.end()) {
                append_unique(varnode->clang_node_ids, node.id);
            }
        }
    }
}

/// Builds a debugger-only, one-statement-per-instruction map without changing exact Clang provenance.
/// Direct Clang operation references seed a reverse SSA def-use search; decoded storage operands recover references
/// optimized out of the native graph; any remaining instruction receives the nearest statement for debug coverage.
static void capture_debug_instruction_mappings(DecompilationResult& result) {
    using Mapping = recode::core::DecompilationDebugInstructionMapping;
    using MappingKind = recode::core::DecompilationDebugMappingKind;

    result.debug_instruction_mappings.clear();
    if (result.raw_instructions.empty()) {
        return;
    }

    std::unordered_map<std::uint64_t, const PcodeOpProvenance*> operations_by_sequence;
    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> operations_by_address;
    for (const PcodeOpProvenance& operation : result.pcode_provenance) {
        operations_by_sequence.emplace(operation.sequence, &operation);
        append_unique(operations_by_address[operation.address], operation.sequence);
    }

    std::unordered_map<std::uint64_t, std::uint64_t> direct_statement_by_operation;
    std::vector<std::uint64_t> statement_ids;
    std::optional<std::uint64_t> function_source_anchor_id;
    for (const ClangMarkupNodeProvenance& node : result.clang_nodes) {
        if (node.element == "function") {
            function_source_anchor_id = node.id;
        }
        if (node.element != "statement" || !node.statement_id.has_value()) {
            continue;
        }
        statement_ids.push_back(*node.statement_id);
        for (const std::uint64_t sequence : node.operation_refs) {
            if (!operations_by_sequence.contains(sequence)) {
                continue;
            }
            const auto [statement, inserted] = direct_statement_by_operation.emplace(sequence, *node.statement_id);
            if (!inserted && *node.statement_id < statement->second) {
                statement->second = *node.statement_id;
            }
        }
    }
    if (statement_ids.empty()) {
        if (!function_source_anchor_id.has_value()) {
            return;
        }
        statement_ids.push_back(*function_source_anchor_id);
    }

    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> operation_addresses_by_statement;
    std::unordered_set<std::uint64_t> directly_mapped_statements;
    for (const auto& [sequence, statement_id] : direct_statement_by_operation) {
        const auto operation = operations_by_sequence.find(sequence);
        if (operation == operations_by_sequence.end()) {
            continue;
        }
        directly_mapped_statements.insert(statement_id);
        append_unique(operation_addresses_by_statement[statement_id], operation->second->address);
    }

    std::unordered_map<std::uint32_t, const VarnodeProvenance*> varnodes_by_id;
    for (const VarnodeProvenance& varnode : result.varnode_provenance) {
        varnodes_by_id.emplace(varnode.create_index, &varnode);
    }
    std::map<std::pair<std::string, std::uint64_t>, std::vector<std::uint64_t>> statements_by_storage;
    for (const ClangMarkupNodeProvenance& node : result.clang_nodes) {
        if (!node.statement_id.has_value() || !directly_mapped_statements.contains(*node.statement_id) ||
            !node.varnode_ref.has_value()) {
            continue;
        }
        const auto varnode = varnodes_by_id.find(*node.varnode_ref);
        if (varnode == varnodes_by_id.end() || varnode->second->high_variable_name.empty()) {
            continue;
        }
        append_unique(statements_by_storage[{varnode->second->space, varnode->second->offset}], *node.statement_id);
    }

    const auto statement_for_storage =
        [&statements_by_storage, &operation_addresses_by_statement](
            const Storage& storage,
            std::uint64_t instruction_address) -> std::optional<std::pair<std::uint64_t, std::uint64_t>> {
        const auto statements = statements_by_storage.find({storage.space.name(), storage.offset});
        if (statements == statements_by_storage.end()) {
            return std::nullopt;
        }
        std::optional<std::pair<std::uint64_t, std::uint64_t>> best;
        for (const std::uint64_t statement_id : statements->second) {
            const auto addresses = operation_addresses_by_statement.find(statement_id);
            if (addresses == operation_addresses_by_statement.end()) {
                continue;
            }
            for (const std::uint64_t address : addresses->second) {
                const std::uint64_t distance =
                    address < instruction_address ? instruction_address - address : address - instruction_address;
                const std::pair candidate{distance, statement_id};
                if (!best.has_value() || candidate < *best) {
                    best = candidate;
                }
            }
        }
        return best;
    };

    std::unordered_map<std::uint32_t, std::uint64_t> definition_by_varnode;
    for (const VarnodeProvenance& varnode : result.varnode_provenance) {
        if (varnode.defining_op.has_value() && operations_by_sequence.contains(*varnode.defining_op)) {
            definition_by_varnode.emplace(varnode.create_index, *varnode.defining_op);
        }
    }

    // Edges are intentionally built from SSA definitions and uses only. They support debug line selection without
    // adding inferred nodes or addresses to the original, exact Clang markup provenance graph.
    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> operation_neighbors;
    const auto connect_operations = [&operation_neighbors](std::uint64_t definition, std::uint64_t use) {
        if (definition == use) {
            return;
        }
        append_unique(operation_neighbors[definition], use);
        append_unique(operation_neighbors[use], definition);
    };
    for (const PcodeOpProvenance& operation : result.pcode_provenance) {
        for (const std::uint32_t input : operation.input_varnodes) {
            const auto definition = definition_by_varnode.find(input);
            if (definition != definition_by_varnode.end()) {
                connect_operations(definition->second, operation.sequence);
            }
        }
    }

    // A multi-source breadth-first search propagates the closest source statement over the SSA graph in linear time.
    using SearchItem = std::tuple<std::size_t, std::uint64_t, std::uint64_t>;
    std::priority_queue<SearchItem, std::vector<SearchItem>, std::greater<>> pending;
    std::unordered_map<std::uint64_t, std::pair<std::size_t, std::uint64_t>> closest_statement_by_operation;
    for (const auto& [sequence, statement_id] : direct_statement_by_operation) {
        const auto candidate = std::pair<std::size_t, std::uint64_t>{0, statement_id};
        const auto [found, inserted] = closest_statement_by_operation.emplace(sequence, candidate);
        if (inserted || candidate < found->second) {
            found->second = candidate;
            pending.emplace(candidate.first, candidate.second, sequence);
        }
    }
    while (!pending.empty()) {
        const auto [distance, statement_id, sequence] = pending.top();
        pending.pop();
        const auto current = closest_statement_by_operation.find(sequence);
        if (current == closest_statement_by_operation.end() || current->second != std::pair{distance, statement_id}) {
            continue;
        }
        const auto neighbors = operation_neighbors.find(sequence);
        if (neighbors == operation_neighbors.end()) {
            continue;
        }
        for (const std::uint64_t neighbor : neighbors->second) {
            const std::pair<std::size_t, std::uint64_t> candidate{distance + 1, statement_id};
            const auto [found, inserted] = closest_statement_by_operation.emplace(neighbor, candidate);
            if (!inserted && !(candidate < found->second)) {
                continue;
            }
            found->second = candidate;
            pending.emplace(candidate.first, candidate.second, neighbor);
        }
    }

    std::vector<std::optional<std::pair<std::uint64_t, MappingKind>>> assignments(result.raw_instructions.size());
    std::vector<std::pair<std::uint64_t, std::uint64_t>> semantic_anchors;
    for (std::size_t index = 0; index < result.raw_instructions.size(); ++index) {
        const Instruction& instruction = result.raw_instructions[index];
        const auto operations = operations_by_address.find(instruction.address);
        std::optional<std::pair<std::size_t, std::uint64_t>> best;
        if (operations != operations_by_address.end()) {
            for (const std::uint64_t sequence : operations->second) {
                const auto candidate = closest_statement_by_operation.find(sequence);
                if (candidate != closest_statement_by_operation.end() &&
                    (!best.has_value() || candidate->second < *best)) {
                    best = candidate->second;
                }
            }
        }
        if (best.has_value() && best->first == 0) {
            assignments[index] = std::pair{best->second, MappingKind::semantic};
            semantic_anchors.emplace_back(instruction.address, best->second);
            continue;
        }

        std::optional<std::pair<std::uint64_t, std::uint64_t>> storage_match;
        for (const PcodeOperation& operation : instruction.pcode) {
            const auto consider_storage = [&](const Storage& storage) {
                const auto candidate = statement_for_storage(storage, instruction.address);
                if (!candidate.has_value()) {
                    return;
                }
                if (!storage_match.has_value() || *candidate < *storage_match) {
                    storage_match = *candidate;
                }
            };
            if (operation.output.has_value()) {
                consider_storage(*operation.output);
            }
            for (const Storage& input : operation.inputs) {
                consider_storage(input);
            }
        }
        if (storage_match.has_value()) {
            assignments[index] = std::pair{storage_match->second, MappingKind::data_flow};
            semantic_anchors.emplace_back(instruction.address, storage_match->second);
        } else if (best.has_value()) {
            assignments[index] = std::pair{best->second, MappingKind::data_flow};
            semantic_anchors.emplace_back(instruction.address, best->second);
        }
    }

    // Sort and collapse instruction anchors once so large functions do not require scanning every semantic
    // instruction for each uncovered bookkeeping instruction.
    std::ranges::sort(semantic_anchors);
    std::vector<std::pair<std::uint64_t, std::uint64_t>> unique_semantic_anchors;
    for (const auto& anchor : semantic_anchors) {
        if (unique_semantic_anchors.empty() || unique_semantic_anchors.back().first != anchor.first) {
            unique_semantic_anchors.push_back(anchor);
        } else {
            unique_semantic_anchors.back().second = std::min(unique_semantic_anchors.back().second, anchor.second);
        }
    }
    semantic_anchors = std::move(unique_semantic_anchors);

    // Any instruction left outside the semantic/SSA graph uses a stable nearest source anchor. Binary search keeps
    // lookup logarithmic, and ties select the preceding instruction so trailing cleanup belongs to its last source
    // statement.
    for (std::size_t index = 0; index < result.raw_instructions.size(); ++index) {
        if (assignments[index].has_value()) {
            continue;
        }
        const Instruction& instruction = result.raw_instructions[index];
        std::uint64_t statement_id = statement_ids.front();
        if (!semantic_anchors.empty()) {
            const auto after = std::ranges::lower_bound(semantic_anchors, instruction.address, std::ranges::less{},
                                                        [](const auto& anchor) { return anchor.first; });
            std::optional<std::pair<std::uint64_t, std::uint64_t>> nearest;
            const auto consider_anchor = [&instruction, &nearest](const auto& candidate) {
                const std::uint64_t distance = candidate.first < instruction.address
                                                   ? instruction.address - candidate.first
                                                   : candidate.first - instruction.address;
                if (!nearest.has_value()) {
                    nearest = candidate;
                    return;
                }
                const std::uint64_t nearest_distance = nearest->first < instruction.address
                                                           ? instruction.address - nearest->first
                                                           : nearest->first - instruction.address;
                if (std::tuple{distance, candidate.first > instruction.address, candidate.first, candidate.second} <
                    std::tuple{nearest_distance, nearest->first > instruction.address, nearest->first,
                               nearest->second}) {
                    nearest = candidate;
                }
            };
            if (after != semantic_anchors.end()) {
                consider_anchor(*after);
            }
            if (after != semantic_anchors.begin()) {
                consider_anchor(*std::prev(after));
            }
            statement_id = nearest->second;
        }
        assignments[index] = std::pair{statement_id, MappingKind::coverage};
    }

    for (std::size_t index = 0; index < result.raw_instructions.size(); ++index) {
        const Instruction& instruction = result.raw_instructions[index];
        const auto& assignment = *assignments[index];
        result.debug_instruction_mappings.push_back(Mapping{
            instruction.address, static_cast<std::uint32_t>(instruction.length), assignment.first, assignment.second});
    }
}

/// Normalizes native Sleigh LOAD/STORE selector operands into the shared provider contract.
///
/// The runtime retains the native constant-space selector as provenance. The
/// decompiler frontend materializes that selector itself from `memory_space`,
/// so it removes only the leading selector while retaining real constants.
[[nodiscard]] static PcodeOperation normalize_sleigh_operation(const PcodeOperation& operation) {
    PcodeOperation normalized = operation;
    std::size_t first_input = 0;
    if (operation.memory_space.has_value() &&
        (operation.opcode == PcodeOpcode::load || operation.opcode == PcodeOpcode::store) &&
        !operation.inputs.empty() && operation.inputs.front().space.name() == "const") {
        first_input = 1;
    }
    normalized.inputs.assign(operation.inputs.begin() + static_cast<std::ptrdiff_t>(first_input),
                             operation.inputs.end());
    return normalized;
}

/// Converts a provider storage sequence into a native parameter address. The
/// native `ParameterPieces` algorithm creates a formal join address when the
/// physical locations are not contiguous, preserving the original ABI piece
/// ordering and endian behavior described by `fspec.cc` and `translate.cc`.
static ghidra::ParameterPieces make_provider_storage(ghidra::Architecture* architecture, ghidra::Datatype* type,
                                                     const std::vector<Storage>& storage, ghidra::uint4 flags,
                                                     std::string_view context) {
    ghidra::ParameterPieces result{};
    result.type = type;
    result.flags = flags;
    if (storage.empty()) {
        return result;
    }

    std::vector<ghidra::VarnodeData> native_pieces;
    native_pieces.reserve(storage.size());
    for (const Storage& piece : storage) {
        validate_storage(piece, context);
        ghidra::AddrSpace* space = architecture->getSpaceByName(piece.space.name());
        if (space == nullptr) {
            throw std::runtime_error(std::string(context) +
                                     " references an unknown storage space: " + piece.space.name());
        }
        validate_space_range(piece, space, context);
        native_pieces.push_back(ghidra::VarnodeData{space, piece.offset, static_cast<ghidra::uint4>(piece.size)});
    }
    result.assignAddressFromPieces(native_pieces, true, architecture);
    return result;
}

/// Adapts the provider contract to the native Ghidra Translate interface.
class ProviderTranslate final : public ghidra::Translate {
public:
    /// Builds address spaces and register mappings from provider metadata.
    ProviderTranslate(const ArchitectureDescription& description, std::shared_ptr<PcodeProvider> provider)
        : provider_(std::move(provider)), pointer_size_(description.pointer_size) {
        if (!provider_) {
            throw std::invalid_argument("A p-code provider is required");
        }
        if (pointer_size_ == 0 ||
            pointer_size_ > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Architecture pointer size is outside the native range");
        }
        insertSpace(new ghidra::ConstantSpace(this, this));

        std::vector<SpaceDescription> descriptions = description.spaces;
        if (descriptions.empty()) {
            descriptions.push_back(SpaceDescription{"ram", 8, 1, false, 2, 0, true});
            descriptions.push_back(SpaceDescription{"register", 8, 1, false, 3, 0, true});
        }
        // Insert physical spaces first so provider overlays can resolve their
        // containment relationship without depending on XML decode order.
        for (const SpaceDescription& space : descriptions) {
            if (space.name == "const" || space.name == "unique" || space.name.empty() || !space.overlay_base.empty()) {
                continue;
            }
            const int index = space.index < 1 ? numSpaces() : space.index;
            insertSpace(new ghidra::AddrSpace(
                this, this, ghidra::IPTR_PROCESSOR, space.name, space.big_endian, space.address_size, space.word_size,
                index, space.physical ? ghidra::AddrSpace::hasphysical : 0, space.delay, space.delay));
        }
        for (const SpaceDescription& space : descriptions) {
            if (space.overlay_base.empty()) {
                continue;
            }
            ghidra::AddrSpace* base = getSpaceByName(space.overlay_base);
            if (base == nullptr) {
                throw std::invalid_argument("Provider overlay references an unknown base space: " + space.overlay_base);
            }
            const int index = space.index < 1 ? numSpaces() : space.index;
            insertSpace(new ghidra::OverlaySpace(this, this, space.name, index, base));
        }
        insertSpace(new ghidra::UniqueSpace(this, this, numSpaces(), ghidra::AddrSpace::hasphysical));

        code_space_name_ = description.code_space;
        data_space_name_ = description.data_space;
        if (getSpaceByName(code_space_name_) == nullptr) {
            code_space_name_ = firstProcessorSpace();
        }
        if (getSpaceByName(data_space_name_) == nullptr) {
            data_space_name_ = code_space_name_;
        }
        setDefaultCodeSpace(getSpaceByName(code_space_name_)->getIndex());
        setDefaultDataSpace(getSpaceByName(data_space_name_)->getIndex());

        for (const RegisterDescription& register_description : description.registers) {
            ghidra::AddrSpace* space = getSpaceByName(register_description.location.space.name());
            if (space == nullptr) {
                throw std::invalid_argument("Register references an unknown address space: " +
                                            register_description.location.space.name());
            }
            validate_storage(register_description.location, "Register description");
            validate_space_range(register_description.location, space, "Register description");
            registers_.emplace(register_description.name,
                               ghidra::VarnodeData{space, register_description.location.offset,
                                                   static_cast<ghidra::uint4>(register_description.location.size)});
        }
    }

    /// Provides the provider's no-op XML initialization hook.
    void initialize(ghidra::DocumentStorage&) override {}

    /// Resolves a named register location.
    const ghidra::VarnodeData& getRegister(const ghidra::string& name) const override {
        const auto iterator = registers_.find(name);
        if (iterator == registers_.end()) {
            throw ghidra::LowlevelError("Unknown provider register: " + name);
        }
        return iterator->second;
    }

    /// Returns the smallest named register containing a location.
    ghidra::string getRegisterName(ghidra::AddrSpace* space, ghidra::uintb offset, ghidra::int4 size) const override {
        if (size <= 0 || offset > std::numeric_limits<ghidra::uintb>::max() - static_cast<ghidra::uintb>(size)) {
            return {};
        }
        ghidra::string result;
        for (const auto& entry : registers_) {
            const ghidra::VarnodeData& location = entry.second;
            if (location.space == space && location.offset <= offset &&
                location.offset <= std::numeric_limits<ghidra::uintb>::max() - location.size &&
                offset + static_cast<ghidra::uintb>(size) <= location.offset + location.size &&
                (result.empty() || location.size < getRegister(result).size)) {
                result = entry.first;
            }
        }
        return result;
    }

    /// Returns a named register with an exactly matching location.
    ghidra::string getExactRegisterName(ghidra::AddrSpace* space, ghidra::uintb offset,
                                        ghidra::int4 size) const override {
        for (const auto& entry : registers_) {
            const ghidra::VarnodeData& location = entry.second;
            if (location.space == space && location.offset == offset && location.size == size) {
                return entry.first;
            }
        }
        return {};
    }

    /// Copies all named register mappings into the requested map.
    void getAllRegisters(std::map<ghidra::VarnodeData, ghidra::string>& result) const override {
        for (const auto& entry : registers_) {
            result.emplace(entry.second, entry.first);
        }
    }

    /// Returns no architecture-specific user operations.
    void getUserOpNames(std::vector<ghidra::string>& result) const override {
        result.clear();
    }

    /// Decodes only enough information to determine instruction length.
    ghidra::int4 instructionLength(const ghidra::Address& address) const override {
        const auto result = provider_->decode(address.getOffset());
        if (!result) {
            throw ghidra::BadDataError(result.error().message);
        }
        validate_instruction(*result, address.getOffset());
        return static_cast<ghidra::int4>(result->length);
    }

    /// Emits provider p-code as native VarnodeData values.
    ghidra::int4 oneInstruction(ghidra::PcodeEmit& emit, const ghidra::Address& address) const override {
        const auto result = provider_->decode(address.getOffset());
        if (!result) {
            throw ghidra::BadDataError(result.error().message);
        }
        validate_instruction(*result, address.getOffset());
        const bool has_call = std::any_of(result->pcode.begin(), result->pcode.end(), [](const PcodeOperation& op) {
            return opcode_value(op.opcode) == static_cast<ghidra::uint4>(ghidra::CPUI_CALL) ||
                   opcode_value(op.opcode) == static_cast<ghidra::uint4>(ghidra::CPUI_CALLIND);
        });
        for (const PcodeOperation& operation : result->pcode) {
            // x86 CALL semantics materialize the return PC as a STORE before
            // the CALL op. The native compiler specification models this
            // location as the function return-address effect; discard only
            // that exact synthetic store so it cannot become a user local.
            if (has_call && opcode_value(operation.opcode) == static_cast<ghidra::uint4>(ghidra::CPUI_STORE) &&
                !operation.inputs.empty() && operation.inputs.back().space.name() == "const" &&
                address.getOffset() <= std::numeric_limits<std::uint64_t>::max() - result->length &&
                operation.inputs.back().offset == address.getOffset() + result->length) {
                continue;
            }
            std::vector<ghidra::VarnodeData> inputs;
            std::size_t input_index = 0;
            if (operation.memory_space.has_value() &&
                (opcode_value(operation.opcode) == static_cast<ghidra::uint4>(ghidra::CPUI_LOAD) ||
                 opcode_value(operation.opcode) == static_cast<ghidra::uint4>(ghidra::CPUI_STORE))) {
                ghidra::AddrSpace* memory_space = getSpaceByName(operation.memory_space->name());
                if (memory_space == nullptr) {
                    throw ghidra::BadDataError("P-code references an unknown memory space: " +
                                               operation.memory_space->name());
                }
                // The original PcodeEmitFd::dump implementation treats the
                // first input as a native varnode before creating the PcodeOp.
                // Validate any legacy selector after resolving its target so a
                // mismatch becomes a diagnostic, not an array access; see
                // `funcdata.cc`, `PcodeEmitFd::dump`.
                if (operation.inputs.size() ==
                        (opcode_value(operation.opcode) == static_cast<ghidra::uint4>(ghidra::CPUI_LOAD) ? 2U : 3U) &&
                    !has_matching_memory_selector(operation, memory_space, this)) {
                    throw ghidra::BadDataError(
                        "Provider p-code " +
                        std::string(ghidra::get_opname(static_cast<ghidra::OpCode>(opcode_value(operation.opcode)))) +
                        " has a legacy selector for a different memory space");
                }
                const ghidra::Address encoded_space = createConstFromSpace(memory_space);
                inputs.push_back(ghidra::VarnodeData{getConstantSpace(), encoded_space.getOffset(),
                                                     static_cast<ghidra::uint4>(pointer_size_)});
                if (has_matching_memory_selector(operation, memory_space, this)) {
                    input_index = 1;
                }
            }
            inputs.reserve(inputs.size() + operation.inputs.size());
            for (; input_index < operation.inputs.size(); ++input_index) {
                inputs.push_back(materialize(operation.inputs[input_index]));
            }
            ghidra::VarnodeData output{};
            ghidra::VarnodeData* output_pointer = nullptr;
            if (operation.output.has_value()) {
                output = materialize(*operation.output);
                output_pointer = &output;
            }
            emit.dump(address, static_cast<ghidra::OpCode>(opcode_value(operation.opcode)), output_pointer,
                      inputs.empty() ? nullptr : inputs.data(), static_cast<ghidra::int4>(inputs.size()));
        }
        return static_cast<ghidra::int4>(result->length);
    }

    /// Emits provider assembly text through the native assembly callback.
    ghidra::int4 printAssembly(ghidra::AssemblyEmit& emit, const ghidra::Address& address) const override {
        const auto result = provider_->decode(address.getOffset());
        if (!result) {
            throw ghidra::BadDataError(result.error().message);
        }
        validate_instruction(*result, address.getOffset());
        emit.dump(address, result->mnemonic, result->assembly);
        return static_cast<ghidra::int4>(result->length);
    }

private:
    /// Converts one public storage record into the native storage triple.
    ghidra::VarnodeData materialize(const Storage& storage) const {
        validate_storage(storage, "P-code storage");
        ghidra::AddrSpace* space = getSpaceByName(storage.space.name());
        if (space == nullptr) {
            throw ghidra::BadDataError("P-code references an unknown address space: " + storage.space.name());
        }
        validate_space_range(storage, space, "P-code storage");
        return ghidra::VarnodeData{space, storage.offset, static_cast<ghidra::uint4>(storage.size)};
    }

    /// Finds the first processor space when a provider omits a default name.
    ghidra::string firstProcessorSpace() const {
        for (int index = 0; index < numSpaces(); ++index) {
            ghidra::AddrSpace* space = getSpace(index);
            if (space != nullptr && space->getType() == ghidra::IPTR_PROCESSOR) {
                return space->getName();
            }
        }
        throw std::invalid_argument("Architecture description has no processor address space");
    }

    std::shared_ptr<PcodeProvider> provider_;
    std::uint32_t pointer_size_;
    std::map<ghidra::string, ghidra::VarnodeData> registers_;
    ghidra::string code_space_name_;
    ghidra::string data_space_name_;
};

/// Supplies memory to the native LoadImage interface.
class ProviderLoadImage final : public ghidra::LoadImage {
public:
    /// Creates a load image backed by the caller's memory provider.
    explicit ProviderLoadImage(std::shared_ptr<MemoryProvider> memory)
        : ghidra::LoadImage("provider-memory"), memory_(std::move(memory)) {}

    /// Reads bytes from the provider and reports unavailable ranges as native errors.
    void loadFill(ghidra::uint1* destination, ghidra::int4 size, const ghidra::Address& address) override {
        if (destination == nullptr || size < 0) {
            throw ghidra::DataUnavailError("Invalid provider memory request");
        }
        if (!memory_) {
            throw ghidra::DataUnavailError("No memory provider is configured");
        }
        const ghidra::AddrSpace* space = address.getSpace();
        if (space == nullptr) {
            throw ghidra::DataUnavailError("Provider memory request has no address space");
        }
        // The native LoadImage contract always carries an Address, not merely
        // an offset. Preserve its space when crossing into the provider API;
        // this follows `loadimage_ghidra.cc`, `LoadImageGhidra::loadFill`, and
        // the address construction in `emulateutil.cc` and `memstate.cc`.
        const auto result = memory_->read(space->getName(), address.getOffset(), static_cast<std::size_t>(size));
        if (!result) {
            throw ghidra::DataUnavailError(result.error().message);
        }
        std::copy(result->begin(), result->end(), destination);
    }

    /// Identifies the provider-backed image.
    ghidra::string getArchType() const override {
        return "provider";
    }

    /// Leaves provider addresses unchanged.
    void adjustVma(long) override {}

private:
    std::shared_ptr<MemoryProvider> memory_;
};

/// Materializes one provider-owned p-code injection against the native context.
class ProviderInjectPayload final : public ghidra::InjectPayload {
public:
    /// Constructs a payload from parameter names and already materialized operations.
    ProviderInjectPayload(ghidra::Architecture* architecture, const std::string& name, ghidra::int4 type,
                          const std::vector<std::string>& input_names, const std::vector<std::string>& output_names,
                          const std::vector<InjectionOperation>& operations, ghidra::int4 parameter_shift,
                          bool incidental_copy)
        : ghidra::InjectPayload(name, type), architecture_(architecture), operations_(operations) {
        paramshift = parameter_shift;
        this->incidentalCopy = incidental_copy;
        for (const std::string& input_name : input_names) {
            inputlist.emplace_back(input_name, 0);
        }
        for (const std::string& output_name : output_names) {
            output.emplace_back(output_name, 0);
        }
        orderParameters();
    }

    /// Emits each provider operation after resolving context input and output placeholders.
    void inject(ghidra::InjectContext& context, ghidra::PcodeEmit& emit) const override {
        for (const InjectionOperation& operation : operations_) {
            if (operation.opcode == 0 || operation.opcode >= static_cast<std::uint32_t>(ghidra::CPUI_MAX)) {
                throw ghidra::BadDataError("Provider injection contains an invalid p-code opcode");
            }
            std::vector<ghidra::VarnodeData> inputs;
            inputs.reserve(operation.inputs.size());
            for (const InjectionVarnode& varnode : operation.inputs) {
                inputs.push_back(resolve(varnode, context));
            }
            ghidra::VarnodeData output{};
            ghidra::VarnodeData* output_pointer = nullptr;
            if (operation.output) {
                output = resolve(*operation.output, context);
                output_pointer = &output;
            }
            emit.dump(context.baseaddr, static_cast<ghidra::OpCode>(operation.opcode), output_pointer,
                      inputs.empty() ? nullptr : inputs.data(), static_cast<ghidra::int4>(inputs.size()));
        }
    }

    /// Rejects XML decoding because provider payloads are supplied as structured records.
    void decode(ghidra::Decoder&) override {
        throw ghidra::LowlevelError("Provider injection payloads do not decode XML");
    }

    /// Prints a compact operation listing useful in native diagnostics.
    void printTemplate(std::ostream& stream) const override {
        stream << "provider injection " << name << " (" << operations_.size() << " operations)";
    }

    /// Identifies the provider metadata source of this payload.
    ghidra::string getSource() const override {
        return "provider injection: " + name;
    }

private:
    /// Resolves one provider varnode against the current injection context.
    ghidra::VarnodeData resolve(const InjectionVarnode& varnode, const ghidra::InjectContext& context) const {
        if (varnode.kind == InjectionVarnodeKind::input) {
            if (varnode.index >= context.inputlist.size()) {
                throw ghidra::BadDataError("Provider injection input index is out of range");
            }
            return context.inputlist[varnode.index];
        }
        if (varnode.kind == InjectionVarnodeKind::output) {
            if (varnode.index >= context.output.size()) {
                throw ghidra::BadDataError("Provider injection output index is out of range");
            }
            return context.output[varnode.index];
        }
        detail::validate_storage(varnode.storage, "Provider injection storage");
        ghidra::AddrSpace* space = architecture_->getSpaceByName(varnode.storage.space.name());
        if (space == nullptr) {
            throw ghidra::BadDataError("Provider injection references an unknown address space: " +
                                       varnode.storage.space.name());
        }
        detail::validate_space_range(varnode.storage, space, "Provider injection storage");
        return ghidra::VarnodeData{space, varnode.storage.offset, static_cast<ghidra::uint4>(varnode.storage.size)};
    }

    ghidra::Architecture* architecture_;
    std::vector<InjectionOperation> operations_;
};

/// Implements provider-owned call-fixup and callother-fixup registration.
class ProviderInjectLibrary final : public ghidra::PcodeInjectLibrary {
public:
    /// Constructs an injection library and registers supplied payloads before analysis.
    ProviderInjectLibrary(ghidra::Architecture* architecture, ghidra::uint4 temporary_base,
                          std::vector<CallFixupDescription> call_fixups,
                          std::vector<CallOtherFixupDescription> call_other_fixups)
        : ghidra::PcodeInjectLibrary(architecture, temporary_base), architecture_(architecture) {
        for (const CallFixupDescription& description : call_fixups) {
            registerCallFixupDescription(description);
        }
        for (const CallOtherFixupDescription& description : call_other_fixups) {
            registerCallOtherFixupDescription(description);
        }
    }

    /// Rejects dynamic XML allocation because provider payloads are structured records.
    ghidra::int4 allocateInject(const ghidra::string&, const ghidra::string&, ghidra::int4) override {
        throw ghidra::LowlevelError("Provider injection allocation requires a structured provider payload");
    }

    /// Leaves provider payloads finalized during construction.
    void registerInject(ghidra::int4) override {}

    /// Rejects textual SLEIGH because this boundary accepts structured p-code only.
    ghidra::int4 manualCallFixup(const ghidra::string&, const ghidra::string&) override {
        throw ghidra::LowlevelError("Provider call-fixup requires InjectionOperation records, not SLEIGH text");
    }

    /// Rejects textual callother SLEIGH for the same structured-provider reason.
    ghidra::int4 manualCallOtherFixup(const ghidra::string&, const ghidra::string&, const std::vector<ghidra::string>&,
                                      const ghidra::string&) override {
        throw ghidra::LowlevelError("Provider callother-fixup requires InjectionOperation records, not SLEIGH text");
    }

    /// Returns the reusable provider injection context.
    ghidra::InjectContext& getCachedContext() override {
        return context_;
    }

    /// Returns native p-code behaviors for provider payload consumers.
    const std::vector<ghidra::OpBehavior*>& getBehaviors() override {
        if (behaviors_.empty()) {
            architecture_->collectBehaviors(behaviors_);
        }
        return behaviors_;
    }

private:
    /// Registers one call-fixup and publishes its name-to-id mapping.
    void registerCallFixupDescription(const CallFixupDescription& description) {
        if (description.name.empty()) {
            throw std::invalid_argument("Provider call-fixup name must not be empty");
        }
        const ghidra::int4 id = static_cast<ghidra::int4>(injection.size());
        injection.push_back(new ProviderInjectPayload(architecture_, description.name,
                                                      ghidra::InjectPayload::CALLFIXUP_TYPE, description.input_names,
                                                      description.output_names, description.operations,
                                                      description.parameter_shift, description.incidental_copy));
        registerCallFixup(description.name, id);
    }

    /// Registers one callother-fixup and publishes its target-op mapping.
    void registerCallOtherFixupDescription(const CallOtherFixupDescription& description) {
        if (description.name.empty()) {
            throw std::invalid_argument("Provider callother-fixup name must not be empty");
        }
        const std::vector<std::string> outputs = description.output_name.empty()
                                                     ? std::vector<std::string>{}
                                                     : std::vector<std::string>{description.output_name};
        const ghidra::int4 id = static_cast<ghidra::int4>(injection.size());
        injection.push_back(
            new ProviderInjectPayload(architecture_, description.name, ghidra::InjectPayload::CALLOTHERFIXUP_TYPE,
                                      description.input_names, outputs, description.operations, 0, false));
        registerCallOtherFixup(description.name, id);
    }

    /// Concrete context required by the native abstract injection API.
    class EmptyContext final : public ghidra::InjectContext {
    public:
        /// Encodes no state because provider contexts never cross an XML boundary.
        void encode(ghidra::Encoder&) const override {}
    };

    EmptyContext context_;
    std::vector<ghidra::OpBehavior*> behaviors_;
    ghidra::Architecture* architecture_;
};

/// Owns the native Architecture subsystems configured from explicit providers.
class ProviderArchitecture final : public ghidra::Architecture {
public:
    /// Constructs the native engine and all in-memory provider-backed services.
    ProviderArchitecture(const ArchitectureDescription& description, std::shared_ptr<PcodeProvider> provider,
                         std::shared_ptr<MemoryProvider> memory, std::shared_ptr<InjectionProvider> injections,
                         AnalysisOptions analysis_options)
        : description_(description), provider_(std::move(provider)), memory_(std::move(memory)),
          injections_(std::move(injections)), analysis_options_(analysis_options) {
        ghidra::forcePrintCLanguageRegistration();
        if (description_.pointer_size == 0) {
            throw std::invalid_argument("Architecture pointer size must be greater than zero");
        }
        const auto supplied_space = [&](const std::string& name) {
            return std::any_of(description_.spaces.begin(), description_.spaces.end(),
                               [&](const SpaceDescription& space) { return space.name == name; });
        };
        if (!description_.spaces.empty()) {
            const auto first_space = std::find_if(description_.spaces.begin(), description_.spaces.end(),
                                                  [](const SpaceDescription& space) { return !space.name.empty(); });
            if (first_space == description_.spaces.end()) {
                throw std::invalid_argument("Architecture description has no named processor address space");
            }
            if (!supplied_space(description_.code_space)) {
                description_.code_space = first_space->name;
            }
            if (!supplied_space(description_.data_space)) {
                description_.data_space = description_.code_space;
            }
        }
        initialize();
    }

    /// Returns the owned provider translator.
    ProviderTranslate* providerTranslate() const {
        return static_cast<ProviderTranslate*>(const_cast<ghidra::Translate*>(translate));
    }

    /// Prints warnings to the provider diagnostic stream and emits the native warning boundary.
    /// @param message Warning text selected by a native action or rule.
    /// @sideeffect Preserves the legacy warning stream and emits a WARN log with a typed span event.
    void printWarning(const ghidra::string& message) const override {
        warnings_ << message << '\n';
        ++warning_count_;
        const std::string_view message_view{message};
        std::string diagnostic_code{"architecture.warning"};
        std::string warning_kind{"architecture"};
        std::string warning_identity;
        constexpr std::string_view action_prefix{"Applied action "};
        constexpr std::string_view rule_prefix{"Applied rule "};
        if (message_view.starts_with(action_prefix)) {
            diagnostic_code = "action.applied_warning";
            warning_kind = "action";
            warning_identity = message_view.substr(action_prefix.size(), 256U);
        } else if (message_view.starts_with(rule_prefix)) {
            diagnostic_code = "rule.applied_warning";
            warning_kind = "rule";
            warning_identity = message_view.substr(rule_prefix.size(), 256U);
        }
        telemetry::Span warning_span{"decompiler.diagnostic", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "decompiler"};
        std::vector<telemetry::Field> fields{
            telemetry::Field{"recode.diagnostic.code", diagnostic_code},
            telemetry::Field{"recode.diagnostic.message", std::string{message}},
            telemetry::Field{"recode.diagnostic.scope", std::string{"architecture"}},
            telemetry::Field{"recode.diagnostic.origin", std::string{"native_action_or_rule"}},
            telemetry::Field{"recode.diagnostic.severity", std::string{"WARN"}},
            telemetry::Field{"recode.diagnostic.affects_output", false},
            telemetry::Field{"recode.decompiler.warning.kind", warning_kind},
            telemetry::Field{"recode.decompiler.architecture.warning_count",
                             static_cast<std::int64_t>(warning_count_)},
        };
        if (!warning_identity.empty()) {
            fields.push_back(telemetry::Field{warning_kind == "action" ? "recode.decompiler.action.name"
                                                                        : "recode.decompiler.rule.name",
                                              warning_identity});
        }
        warning_span.attribute("recode.diagnostic.code", diagnostic_code);
        warning_span.attribute("recode.diagnostic.scope", "architecture");
        warning_span.attribute("recode.diagnostic.origin", "native_action_or_rule");
        warning_span.attribute("recode.diagnostic.affects_output", false);
        warning_span.attribute("recode.decompiler.warning.kind", warning_kind);
        if (!warning_identity.empty()) {
            warning_span.attribute(warning_kind == "action" ? "recode.decompiler.action.name"
                                                              : "recode.decompiler.rule.name",
                                  warning_identity);
        }
        warning_span.event("decompiler.diagnostic", fields);
        warning_span.result("recorded");
        telemetry::log_required(telemetry::Severity::warning, "decompiler", message, fields);
    }

    /// Returns the number of native action or rule warnings retained for this architecture instance.
    /// @return Aggregate warning count, used on function and rendering spans.
    [[nodiscard]] std::uint64_t warningCount() const noexcept {
        return warning_count_;
    }

private:
    /// Applies provider volatile ranges after the compiler-spec bootstrap has
    /// created the final global scope and address-space map.
    void apply_provider_volatile_ranges() {
        if (!memory_) {
            return;
        }
        for (const MemoryRangeDescription& volatile_range : memory_->volatile_ranges()) {
            if (volatile_range.size == 0 ||
                volatile_range.first > std::numeric_limits<std::uint64_t>::max() - (volatile_range.size - 1U)) {
                throw std::invalid_argument("Provider volatile range is empty or overflows its address space");
            }
            ghidra::AddrSpace* space = translate->getSpaceByName(volatile_range.space);
            if (space == nullptr) {
                throw std::invalid_argument("Provider volatile range references an unknown space: " +
                                            volatile_range.space);
            }
            const std::uint64_t last = volatile_range.first + volatile_range.size - 1U;
            if (volatile_range.first > space->getHighest() || last > space->getHighest()) {
                throw std::invalid_argument("Provider volatile range exceeds its address space: " +
                                            volatile_range.space);
            }
            symboltab->setPropertyRange(ghidra::Varnode::volatil, ghidra::Range(space, volatile_range.first, last));
        }
    }

    /// Marks provider-declared immutable bytes so native read-only propagation can resolve their values.
    void apply_provider_readonly_ranges() {
        if (!memory_) {
            return;
        }
        for (const MemoryRangeDescription& readonly_range : memory_->readonly_ranges()) {
            if (readonly_range.size == 0 ||
                readonly_range.first > std::numeric_limits<std::uint64_t>::max() - (readonly_range.size - 1U)) {
                throw std::invalid_argument("Provider read-only range is empty or overflows its address space");
            }
            ghidra::AddrSpace* space = translate->getSpaceByName(readonly_range.space);
            if (space == nullptr) {
                throw std::invalid_argument("Provider read-only range references an unknown space: " +
                                            readonly_range.space);
            }
            const std::uint64_t last = readonly_range.first + readonly_range.size - 1U;
            if (readonly_range.first > space->getHighest() || last > space->getHighest()) {
                throw std::invalid_argument("Provider read-only range exceeds its address space: " +
                                            readonly_range.space);
            }
            symboltab->setPropertyRange(ghidra::Varnode::readonly,
                                        ghidra::Range(space, readonly_range.first, last));
        }
    }

    /// Applies provider-owned analysis options through the native option
    /// dispatcher before action construction. This preserves the original
    /// option validation and side effects instead of assigning only a subset
    /// of the corresponding Architecture fields.
    void apply_provider_analysis_options() {
        if (analysis_options_.readonly_propagate) {
            options->set(ghidra::ElementId::find("readonly", 0), "on");
        }
        if (analysis_options_.disable_cast_printing) {
            // The option owns a visible user-facing warning, so provider runs can verify printer diagnostics too.
            options->set(ghidra::ElementId::find("nocastprinting", 0), "on");
        }
        if (analysis_options_.maximum_instructions) {
            if (*analysis_options_.maximum_instructions >
                static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
                throw std::invalid_argument("Provider instruction limit exceeds the native supported range");
            }
            options->set(ghidra::ElementId::find("maxinstruction", 0),
                         std::to_string(*analysis_options_.maximum_instructions));
        }
        if (!analysis_options_.instruction_limit_error) {
            // Preserve native defaults while allowing callers to opt into the documented truncation recovery path.
            options->set(ghidra::ElementId::find("errortoomanyinstructions", 0), "off");
        }
        if (analysis_options_.integer_format != DisplayFormat::none) {
            const auto format_name = [&]() -> std::string {
                switch (analysis_options_.integer_format) {
                    case DisplayFormat::hexadecimal:
                        return "hex";
                    case DisplayFormat::decimal:
                        return "dec";
                    case DisplayFormat::octal:
                        return "oct";
                    case DisplayFormat::binary:
                        return "bin";
                    case DisplayFormat::character:
                        return "char";
                    case DisplayFormat::none:
                        break;
                }
                throw std::invalid_argument("Provider integer format is invalid");
            }();
            options->set(ghidra::ElementId::find("integerformat", 0), format_name);
        }
        switch (analysis_options_.nan_handling) {
            case NanHandling::native_default:
                break;
            case NanHandling::none:
                options->set(ghidra::ElementId::find("nanignore", 0), "none");
                break;
            case NanHandling::compare:
                options->set(ghidra::ElementId::find("nanignore", 0), "compare");
                break;
            case NanHandling::all:
                options->set(ghidra::ElementId::find("nanignore", 0), "all");
                break;
        }
    }

    /// Builds every native subsystem that does not require XML or Java state.
    void initialize() {
        loader = new ProviderLoadImage(memory_);
        translate = new ProviderTranslate(description_, provider_);
        copySpaces(translate);
        insertSpace(new ghidra::OtherSpace(this, translate, ghidra::OtherSpace::INDEX));
        insertSpace(new ghidra::FspecSpace(this, translate, numSpaces()));
        insertSpace(new ghidra::IopSpace(this, translate, numSpaces()));
        insertSpace(new ghidra::JoinSpace(this, translate, numSpaces()));
        context = new ghidra::ContextInternal();
        types = new ghidra::TypeFactory(this);
        types->setupSizes();
        types->setCoreType("void", 1, ghidra::TYPE_VOID, false);
        types->setCoreType("bool", 1, ghidra::TYPE_BOOL, false);
        types->setCoreType("uint1", 1, ghidra::TYPE_UINT, false);
        types->setCoreType("uint2", 2, ghidra::TYPE_UINT, false);
        types->setCoreType("uint4", 4, ghidra::TYPE_UINT, false);
        types->setCoreType("uint8", 8, ghidra::TYPE_UINT, false);
        types->setCoreType("int1", 1, ghidra::TYPE_INT, false);
        types->setCoreType("int2", 2, ghidra::TYPE_INT, false);
        types->setCoreType("int4", 4, ghidra::TYPE_INT, false);
        types->setCoreType("int8", 8, ghidra::TYPE_INT, false);
        types->setCoreType("float4", 4, ghidra::TYPE_FLOAT, false);
        types->setCoreType("float8", 8, ghidra::TYPE_FLOAT, false);
        types->setCoreType("float10", 10, ghidra::TYPE_FLOAT, false);
        types->setCoreType("float16", 16, ghidra::TYPE_FLOAT, false);
        types->setCoreType("xunknown1", 1, ghidra::TYPE_UNKNOWN, false);
        types->setCoreType("xunknown2", 2, ghidra::TYPE_UNKNOWN, false);
        types->setCoreType("xunknown4", 4, ghidra::TYPE_UNKNOWN, false);
        types->setCoreType("xunknown8", 8, ghidra::TYPE_UNKNOWN, false);
        types->setCoreType("code", 1, ghidra::TYPE_CODE, false);
        types->setCoreType("char", 1, ghidra::TYPE_INT, true);
        types->setCoreType("wchar2", 2, ghidra::TYPE_INT, true);
        types->setCoreType("wchar4", 4, ghidra::TYPE_INT, true);
        types->cacheCoreTypes();
        commentdb = new ghidra::CommentDatabaseInternal();
        stringManager = new ghidra::StringManagerUnicode(this, 4096);
        cpool = new ghidra::ConstantPoolInternal();
        symboltab = new ghidra::Database(this, true);
        symboltab->attachScope(new ghidra::ScopeInternal(0, "", this), nullptr);
        symboltab->addRange(symboltab->getGlobalScope(), getDefaultDataSpace(), 0, getDefaultDataSpace()->getHighest());
        const std::vector<CallFixupDescription> call_fixups =
            injections_ ? injections_->call_fixups() : std::vector<CallFixupDescription>{};
        const std::vector<CallOtherFixupDescription> call_other_fixups =
            injections_ ? injections_->call_other_fixups() : std::vector<CallOtherFixupDescription>{};
        pcodeinjectlib = new ProviderInjectLibrary(this, translate->getUniqueStart(ghidra::Translate::INJECT),
                                                   call_fixups, call_other_fixups);
        userops.initialize(this);
        for (const CallOtherFixupDescription& description : call_other_fixups) {
            const ghidra::int4 payload_id =
                pcodeinjectlib->getPayloadId(ghidra::InjectPayload::CALLOTHERFIXUP_TYPE, description.name);
            if (payload_id < 0) {
                throw std::invalid_argument("Provider callother-fixup was not registered: " + description.name);
            }
            userops.registerInjected(description.name, description.userop_index, payload_id);
        }
        // XML compiler specifications normally register these operations while
        // decoding <volatile>. Provider architectures have no XML document, so
        // install the native defaults explicitly before volatile analysis runs.
        userops.registerBuiltin(ghidra::UserPcodeOp::BUILTIN_VOLATILE_READ);
        userops.registerBuiltin(ghidra::UserPcodeOp::BUILTIN_VOLATILE_WRITE);
        ghidra::DocumentStorage specification;
        // The bootstrap model follows `architecture.cc`'s compiler-spec
        // boundary but is deliberately assembled only from provider metadata.
        // It must not mention x86 registers, `ram`, or `stack` for an
        // architecture that did not supply those names.
        const auto xml_escape = [](std::string_view value) {
            std::string escaped;
            for (const char character : value) {
                switch (character) {
                    case '&':
                        escaped += "&amp;";
                        break;
                    case '<':
                        escaped += "&lt;";
                        break;
                    case '>':
                        escaped += "&gt;";
                        break;
                    case '\"':
                        escaped += "&quot;";
                        break;
                    case '\'':
                        escaped += "&apos;";
                        break;
                    default:
                        escaped += character;
                        break;
                }
            }
            return escaped;
        };
        const std::string model_name =
            description_.calling_convention.empty() || description_.calling_convention == "__thiscall"
                ? "provider-default"
                : description_.calling_convention;
        std::string bootstrap_stack_register = description_.stack_register;
        const auto stack_register_exists = [&](std::string_view name) {
            return std::any_of(description_.registers.begin(), description_.registers.end(),
                               [&](const RegisterDescription& reg) { return reg.name == name; });
        };
        const bool has_declared_stack_register = stack_register_exists(description_.stack_register);
        if (!stack_register_exists(bootstrap_stack_register)) {
            const auto first_register = std::find_if(
                description_.registers.begin(), description_.registers.end(),
                [](const RegisterDescription& reg) { return !reg.name.empty() && reg.location.size != 0; });
            if (first_register == description_.registers.end()) {
                throw std::invalid_argument("Architecture bootstrap requires at least one named register");
            }
            // The native ProtoModel requires a stack space even for a
            // provider that has no declared ABI stack register. Use the first
            // provider register only as a generic bootstrap anchor; never
            // synthesize an x86 register or address-space name.
            bootstrap_stack_register = first_register->name;
        }
        std::string input_register_entries;
        std::string output_register_entry;
        std::vector<std::pair<std::string, std::string>> input_register_candidates;
        for (const RegisterDescription& register_description : description_.registers) {
            if (register_description.name.empty() || register_description.location.size == 0) {
                continue;
            }
            const std::string entry = "<pentry minsize=\"1\" maxsize=\"" +
                                      std::to_string(register_description.location.size) + "\"><register name=\"" +
                                      xml_escape(register_description.name) + "\"/></pentry>";
            if (output_register_entry.empty()) {
                output_register_entry = entry;
            } else if (register_description.name != bootstrap_stack_register) {
                input_register_candidates.emplace_back(register_description.name, entry);
            }
        }
        // Keep the bootstrap model small and deterministic. Provider register
        // order remains authoritative; when more than four inputs are offered,
        // retain the first and last two slots rather than introducing an ABI
        // name or architecture-specific calling convention.
        const auto append_input = [&](std::size_t index) {
            input_register_entries += input_register_candidates[index].second;
        };
        if (input_register_candidates.size() <= 4) {
            for (std::size_t index = 0; index < input_register_candidates.size(); ++index) {
                append_input(index);
            }
        } else {
            append_input(0);
            append_input(1);
            append_input(input_register_candidates.size() - 2);
            append_input(input_register_candidates.size() - 1);
        }
        const std::string data_space = xml_escape(description_.data_space);
        const auto has_register = [&](std::string_view name) {
            return std::any_of(description_.registers.begin(), description_.registers.end(),
                               [&](const RegisterDescription& reg) { return reg.name == name; });
        };
        const bool legacy_x86 = description_.data_space == "ram" && description_.stack_register == "RSP" &&
                                has_register("RCX") && has_register("RDX") && has_register("R8") &&
                                has_register("R9") && has_register("RAX");
        std::string specification_xml;
        if (legacy_x86) {
            // Preserve the original provider's x86-64 bootstrap contract and
            // generated C output while allowing generic descriptions below.
            // Keep wide-character lowering tied to the caller's ABI description; Windows x64 uses two-byte wchar_t.
            // Ghidra distinguishes the selected default model from the named `__fastcall` model even though
            // both use the same Windows x64 register ABI. That distinction keeps default C declarations quiet.
            const bool uses_default_model =
                description_.calling_convention.empty() || description_.calling_convention == "default";
            const std::string legacy_model_name = uses_default_model ? "default" : description_.calling_convention;
            const bool has_windows_x64_float_args = has_register("XMM0_Qa") && has_register("XMM1_Qa") &&
                                                    has_register("XMM2_Qa") && has_register("XMM3_Qa");
            std::string x64_input_contents;
            std::string x64_output_contents;
            const std::string small_aggregate_input_rule =
                "<rule><datatype name=\"struct\" sizes=\"3,5,6,7\"/><convert_to_ptr/></rule>";
            const std::string small_aggregate_output_rule =
                "<rule><datatype name=\"struct\" sizes=\"3,5,6,7\"/><hidden_return/></rule>";
            if (has_windows_x64_float_args) {
                // Only advertise positional XMM alternatives when the caller supplied their Sleigh register aliases.
                x64_input_contents =
                    "<group><pentry minsize=\"4\" maxsize=\"8\" metatype=\"float\"><register name=\"XMM0_Qa\"/>"
                    "</pentry><pentry minsize=\"1\" maxsize=\"8\"><register name=\"RCX\"/></pentry></group>"
                    "<group><pentry minsize=\"4\" maxsize=\"8\" metatype=\"float\"><register name=\"XMM1_Qa\"/>"
                    "</pentry><pentry minsize=\"1\" maxsize=\"8\"><register name=\"RDX\"/></pentry></group>"
                    "<group><pentry minsize=\"4\" maxsize=\"8\" metatype=\"float\"><register name=\"XMM2_Qa\"/>"
                    "</pentry><pentry minsize=\"1\" maxsize=\"8\"><register name=\"R8\"/></pentry></group>"
                    "<group><pentry minsize=\"4\" maxsize=\"8\" metatype=\"float\"><register name=\"XMM3_Qa\"/>"
                    "</pentry><pentry minsize=\"1\" maxsize=\"8\"><register name=\"R9\"/></pentry></group>"
                    "<pentry minsize=\"1\" maxsize=\"500\" align=\"8\"><addr offset=\"40\" space=\"stack\"/>"
                    "</pentry>";
                x64_output_contents =
                    "<output><pentry minsize=\"4\" maxsize=\"8\" metatype=\"float\"><register name=\"XMM0_Qa\"/>"
                    "</pentry><pentry minsize=\"1\" maxsize=\"8\"><register name=\"RAX\"/></pentry></output>";
            } else {
                // Sparse legacy providers lack XMM aliases; retain their earlier integer-only model and wchar setup.
                x64_input_contents = "<pentry minsize=\"1\" maxsize=\"8\"><register name=\"RCX\"/></pentry>"
                                     "<pentry minsize=\"1\" maxsize=\"8\"><register name=\"RDX\"/></pentry>"
                                     "<pentry minsize=\"1\" maxsize=\"8\"><register name=\"R8\"/></pentry>"
                                     "<pentry minsize=\"1\" maxsize=\"8\"><register name=\"R9\"/></pentry>";
                x64_output_contents =
                    "<output><pentry minsize=\"1\" maxsize=\"8\"><register name=\"RAX\"/></pentry></output>";
            }
            const auto x64_prototype = [&](std::string_view name, bool this_before_return) {
                if (!has_windows_x64_float_args) {
                    // Legacy providers without XMM aliases retain their exact integer-only bootstrap contract.
                    return "<prototype name=\"" + xml_escape(name) + "\" extrapop=\"8\" stackshift=\"8\"><input>" +
                           x64_input_contents + "</input>" + x64_output_contents + "</prototype>";
                }
                std::string prototype = "<prototype name=\"" + xml_escape(name) + "\" extrapop=\"8\" stackshift=\"8\">";
                prototype += "<input pointermax=\"8\"";
                if (this_before_return) {
                    // Windows thiscall inserts its object pointer before any hidden structure-return pointer.
                    prototype += " thisbeforeretpointer=\"true\"";
                }
                prototype += ">" + x64_input_contents;
                if (!this_before_return) {
                    // The original fastcall model converts only 3/5/6/7-byte aggregates; x86-64 __thiscall does not.
                    prototype += small_aggregate_input_rule;
                }
                prototype += "</input>" + x64_output_contents;
                if (!this_before_return) {
                    // Keep the hidden return-pointer rule scoped to the original Windows fastcall model.
                    prototype.insert(prototype.size() - std::string("</output>").size(), small_aggregate_output_rule);
                }
                // Sparse providers may omit registers they never model, so only name preserved locations they declared.
                prototype += "<unaffected>";
                // Optional architectural state is declared only when this provider exports its Sleigh register.
                for (const std::string_view register_name : {std::string_view{"DF"}, std::string_view{"GS_OFFSET"}}) {
                    if (has_register(register_name)) {
                        prototype += "<register name=\"" + std::string(register_name) + "\"/>";
                    }
                }
                constexpr std::array<std::string_view, 9> windows_x64_preserved_gp{"RBX", "RBP", "RDI", "RSI", "RSP",
                                                                                   "R12", "R13", "R14", "R15"};
                for (const std::string_view register_name : windows_x64_preserved_gp) {
                    if (has_register(register_name)) {
                        prototype += "<register name=\"" + std::string(register_name) + "\"/>";
                    }
                }
                if (has_windows_x64_float_args) {
                    for (std::uint32_t index = 6; index < 16; ++index) {
                        const std::string register_name = "XMM" + std::to_string(index);
                        if (has_register(register_name)) {
                            prototype += "<register name=\"" + register_name + "\"/>";
                        }
                    }
                }
                prototype += "</unaffected><killedbycall><register name=\"RAX\"/>";
                if (has_register("XMM0")) {
                    prototype += "<register name=\"XMM0\"/>";
                }
                // The compiler spec excludes the return-address/home-space area from local stack discovery.
                prototype += "</killedbycall><localrange>"
                             "<range space=\"stack\" first=\"0xfffffffffff0bdc1\" last=\"0xffffffffffffffff\"/>"
                             "<range space=\"stack\" first=\"8\" last=\"39\"/>"
                             "</localrange></prototype>";
                return prototype;
            };
            specification_xml = "<compiler_spec><data_organization><wchar_size value=\"" +
                                std::to_string(description_.wchar_size) +
                                "\"/></data_organization><global><range space=\"ram\"/>";
            if (has_register("MXCSR")) {
                // Some legacy providers omit SIMD control state; never reference a register absent from their model.
                specification_xml += "<register name=\"MXCSR\"/>";
            }
            specification_xml += "</global>";
            specification_xml += "<stackpointer register=\"RSP\" space=\"ram\"/>";
            specification_xml += "<returnaddress><varnode space=\"stack\" offset=\"0\" size=\"8\"/></returnaddress>";
            specification_xml += "<default_proto>" +
                                 x64_prototype(legacy_model_name, legacy_model_name == "__thiscall") +
                                 "</default_proto>";
            if (legacy_model_name != "__fastcall") {
                // Alias targets must be real models; Ghidra rejects aliases whose parent is itself an alias.
                specification_xml += x64_prototype("__fastcall", false);
            }
            if (legacy_model_name != "__thiscall") {
                specification_xml += x64_prototype("__thiscall", true);
            }
            // Both standard aliases resolve directly to the real fastcall model, never through an alias chain.
            constexpr std::string_view windows_x64_alias_parent = "__fastcall";
            for (const std::string_view convention : {std::string_view{"__cdecl"}, std::string_view{"__stdcall"}}) {
                if (convention != legacy_model_name) {
                    specification_xml += "<modelalias name=\"" + xml_escape(convention) + "\" parent=\"" +
                                         xml_escape(windows_x64_alias_parent) + "\"/>";
                }
            }
            specification_xml += "</compiler_spec>";
        } else {
            specification_xml = "<compiler_spec><global><range space=\"" + data_space + "\"/></global>";
            if (getSpaceByName(description_.data_space) != nullptr) {
                specification_xml += "<stackpointer register=\"" + xml_escape(bootstrap_stack_register) +
                                     "\" space=\"" + data_space + "\"/>";
                if (has_declared_stack_register && getSpaceByName("stack") != nullptr) {
                    specification_xml += "<returnaddress><varnode space=\"stack\" offset=\"0\" size=\"" +
                                         std::to_string(description_.pointer_size) + "\"/></returnaddress>";
                }
            }
            specification_xml += "<default_proto><prototype name=\"" + xml_escape(model_name) +
                                 "\" extrapop=\"0\"><input>" + input_register_entries + "</input><output>" +
                                 output_register_entry + "</output></prototype></default_proto></compiler_spec>";
        }
        try {
            std::istringstream specification_text(specification_xml);
            ghidra::Document* document = specification.parseDocument(specification_text);
            specification.registerTag(document->getRoot());
            parseCompilerConfig(specification);
            // Compiler-spec parsing creates the stack address space after the provider's global scope exists;
            // resize each scope's range map now, matching Architecture::init before native analysis uses stack vars.
            symboltab->adjustCaches();
            apply_provider_analysis_options();
            apply_provider_volatile_ranges();
            apply_provider_readonly_ranges();
            if (defaultfp != nullptr) {
                // The architecture's implicit convention is ABI metadata, not a valid C++ identifier.
                // Preserve explicitly named models while allowing an empty/default choice to use the host ABI.
                const bool has_explicit_convention =
                    !description_.calling_convention.empty() && description_.calling_convention != "default";
                defaultfp->setPrintInDecl(has_explicit_convention);
            }
            const_cast<ghidra::Translate*>(translate)->setDefaultFloatFormats();
            ghidra::DocumentStorage empty;
            buildInstructions(empty);
            buildAction(empty);
            print->initializeFromArchitecture();
        } catch (const ghidra::LowlevelError& error) {
            // LowlevelError is not a std::exception; normalize it so frontend callers receive a stage-specific reason.
            throw std::runtime_error("Native architecture/compiler specification setup failed: " + error.explain);
        }
    }

    /// Provides the factory hook for the native Architecture base.
    ghidra::Translate* buildTranslator(ghidra::DocumentStorage&) override {
        return const_cast<ghidra::Translate*>(translate);
    }

    /// Provides the factory hook for the native Architecture base.
    void buildLoader(ghidra::DocumentStorage&) override {}

    /// Returns the already-created empty injection library.
    ghidra::PcodeInjectLibrary* buildPcodeInjectLibrary() override {
        return pcodeinjectlib;
    }

    /// Keeps the provider-created type factory.
    void buildTypegrp(ghidra::DocumentStorage&) override {}

    /// Keeps primitive type defaults supplied by TypeFactory.
    void buildCoreTypes(ghidra::DocumentStorage&) override {}

    /// Keeps the in-memory comment database.
    void buildCommentDB(ghidra::DocumentStorage&) override {}

    /// Keeps the in-memory string manager.
    void buildStringManager(ghidra::DocumentStorage&) override {}

    /// Keeps the in-memory constant pool.
    void buildConstantPool(ghidra::DocumentStorage&) override {}

    /// Keeps the empty context database.
    void buildContext(ghidra::DocumentStorage&) override {}

    /// Does not import external symbols; callers provide them through the contract.
    void buildSymbols(ghidra::DocumentStorage&) override {}

    /// Does not load processor XML; provider metadata is already materialized.
    void buildSpecFile(ghidra::DocumentStorage&) override {}

    /// Does not mutate provider address spaces after construction.
    void modifySpaces(ghidra::Translate*) override {}

    /// Resolves no architecture fields beyond the explicit description.
    void resolveArchitecture() override {
        archid = description_.name;
    }

    ArchitectureDescription description_;
    std::shared_ptr<PcodeProvider> provider_;
    std::shared_ptr<MemoryProvider> memory_;
    std::shared_ptr<InjectionProvider> injections_;
    AnalysisOptions analysis_options_;
    /// Counts native architecture warning callbacks for this request-owned engine instance.
    mutable std::uint64_t warning_count_{};
    mutable std::ostringstream warnings_;
};

/// Converts the provider display-format enum to the native decompiler encoding.
///
/// The native `Datatype` and `Scope` APIs use the historical ordinal values
/// 1=hex, 2=decimal, 3=octal, 4=binary, and 5=character.
static ghidra::uint4 native_display_format(DisplayFormat format) {
    switch (format) {
        case DisplayFormat::none:
            return 0;
        case DisplayFormat::hexadecimal:
            return 1;
        case DisplayFormat::decimal:
            return 2;
        case DisplayFormat::octal:
            return 3;
        case DisplayFormat::binary:
            return 4;
        case DisplayFormat::character:
            return 5;
    }
    throw std::invalid_argument("Provider display format is invalid");
}

/// Applies a provider format only when it explicitly forces one.
///
/// Leaving the native default untouched is important for compiler-spec types
/// shared by multiple provider records. The caller owns the returned type.
static ghidra::Datatype* apply_type_display_format(ghidra::TypeFactory* types, ghidra::Datatype* type,
                                                   DisplayFormat format) {
    if (format != DisplayFormat::none) {
        types->setDisplayFormat(type, native_display_format(format));
    }
    return type;
}

/// Resolves a provider type into the native type factory while retaining the
/// provider's composite shape, signedness, explicit sizes, typedef identity,
/// and optional source declaration. Recursive types are inserted into the
/// cache before their fields are resolved so self-referential providers can be
/// represented by the native factory.
/// Composite construction follows `type.cc`'s TypeFactory/TypeStruct/TypeUnion
/// responsibilities rather than reducing provider declarations to integers.
static ghidra::Datatype* resolve_provider_type(const ProviderContext& context, ghidra::TypeFactory* types,
                                               const std::string& name, std::map<std::string, ghidra::Datatype*>& cache,
                                               std::uint32_t pointer_size, std::vector<std::string>* declarations) {
    const auto cached = cache.find(name);
    if (cached != cache.end()) {
        return cached->second;
    }
    if (name == "void") {
        return types->getTypeVoid();
    }

    TypeDescription description;
    description.name = name;
    description.size = pointer_size;
    description.kind = name == "wchar_t" ? TypeKind::unicode_character
                                         : (name.find("unsigned") != std::string::npos ? TypeKind::unsigned_integer
                                                                                       : TypeKind::signed_integer);
    if (context.types) {
        if (const std::optional<TypeDescription> supplied = context.types->type_named(name)) {
            description = *supplied;
        }
    }
    const std::string effective_name = description.name.empty() ? name : description.name;
    if (declarations != nullptr && !description.declaration.empty() &&
        std::find(declarations->begin(), declarations->end(), description.declaration) == declarations->end()) {
        declarations->push_back(description.declaration);
    }
    // Compiler specifications can predeclare provider names. Reusing those
    // native datatypes avoids redefining a composite when several functions
    // reference the same metadata name.
    if (ghidra::Datatype* existing = types->findByName(effective_name); existing != nullptr) {
        cache.emplace(name, existing);
        return apply_type_display_format(types, existing, description.display_format);
    }

    if (description.kind == TypeKind::void_type || name == "void") {
        cache.emplace(name, types->getTypeVoid());
        return types->getTypeVoid();
    }
    if (description.kind == TypeKind::pointer) {
        ghidra::Datatype* pointed_to =
            resolve_provider_type(context, types, description.element_type, cache, pointer_size, declarations);
        const std::uint32_t size = description.size == 0 ? pointer_size : description.size;
        if (size == 0 || size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider pointer type has an invalid size: " + effective_name);
        }
        if (!description.relative_parent_type.empty()) {
            ghidra::Datatype* parent = resolve_provider_type(context, types, description.relative_parent_type, cache,
                                                             pointer_size, declarations);
            if (parent->getMetatype() != ghidra::TYPE_STRUCT && parent->getMetatype() != ghidra::TYPE_ARRAY) {
                throw std::invalid_argument("Provider relative pointer parent is not a structure or array: " +
                                            effective_name);
            }
            if (description.relative_offset == 0 || description.relative_offset >= parent->getSize() ||
                description.relative_offset < -parent->getSize()) {
                throw std::invalid_argument("Provider relative pointer offset is outside its parent: " +
                                            effective_name);
            }
            const ghidra::uint4 word_size = types->getArch()->getDefaultDataSpace()->getWordSize();
            ghidra::TypePointerRel* relative =
                types->getTypePointerRel(static_cast<ghidra::int4>(size), parent, pointed_to, word_size,
                                         description.relative_offset, effective_name);
            cache.emplace(name, relative);
            return apply_type_display_format(types, relative, description.display_format);
        }
        if (ghidra::Datatype* existing = types->findByName(effective_name); existing != nullptr) {
            if (existing->getMetatype() != ghidra::TYPE_PTR || existing->getSize() != static_cast<ghidra::int4>(size)) {
                throw std::invalid_argument("Provider pointer conflicts with an existing type: " + effective_name);
            }
            cache.emplace(name, existing);
            return apply_type_display_format(types, existing, description.display_format);
        }
        // `TypeFactory::getTypePointer` stores the addressable-unit width in
        // each pointer. Use the architecture data space, not byte-addressing
        // by default; this is the same invariant used by `type.cc` and the
        // pointer construction in `fspec.cc`.
        const ghidra::uint4 word_size = types->getArch()->getDefaultDataSpace()->getWordSize();
        ghidra::TypePointer* pointer =
            types->getTypePointer(static_cast<ghidra::int4>(size), pointed_to, word_size, effective_name);
        cache.emplace(name, pointer);
        return apply_type_display_format(types, pointer, description.display_format);
    }
    if (description.kind == TypeKind::array) {
        if (description.element_count > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider array has too many elements: " + effective_name);
        }
        ghidra::Datatype* element =
            resolve_provider_type(context, types, description.element_type, cache, pointer_size, declarations);
        // Native TypeArray uses the aligned element stride, not the packed
        // nominal size. Match its constructor in `type.cc` so arrays of types
        // with tail padding retain the original field layout.
        const std::uint64_t element_stride = static_cast<std::uint64_t>(element->getAlignSize());
        if (element_stride == 0 && description.element_count != 0) {
            throw std::invalid_argument("Provider array element has no aligned storage: " + effective_name);
        }
        if (description.element_count != 0 &&
            element_stride > std::numeric_limits<std::uint64_t>::max() / description.element_count) {
            throw std::invalid_argument("Provider array size overflows the native type limit: " + effective_name);
        }
        const std::uint64_t array_size = element_stride * description.element_count;
        if (array_size > static_cast<std::uint64_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider array size overflows the native type limit: " + effective_name);
        }
        if (description.size != 0 && description.size != array_size) {
            throw std::invalid_argument("Provider array size does not match its element layout: " + effective_name);
        }
        if (ghidra::Datatype* existing = types->findByName(effective_name); existing != nullptr) {
            if (existing->getMetatype() != ghidra::TYPE_ARRAY ||
                existing->getSize() != static_cast<ghidra::int4>(array_size)) {
                throw std::invalid_argument("Provider array conflicts with an existing type: " + effective_name);
            }
            cache.emplace(name, existing);
            return apply_type_display_format(types, existing, description.display_format);
        }
        ghidra::TypeArray* array = types->getTypeArray(static_cast<ghidra::int4>(description.element_count), element);
        cache.emplace(name, array);
        return apply_type_display_format(types, array, description.display_format);
    }
    if (description.kind == TypeKind::enumeration) {
        const std::uint32_t enum_size = description.size == 0 ? pointer_size : description.size;
        if (enum_size == 0 || enum_size > 8U ||
            enum_size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider enumeration has an invalid size: " + effective_name);
        }
        ghidra::Datatype* existing = types->findByName(effective_name);
        if (existing != nullptr &&
            (!existing->isEnumType() || existing->getSize() != static_cast<ghidra::int4>(enum_size))) {
            throw std::invalid_argument("Provider enumeration conflicts with an existing type: " + effective_name);
        }
        auto* enumeration =
            existing == nullptr
                ? types->getTypeEnum(effective_name, static_cast<ghidra::int4>(enum_size), description.signed_value)
                : static_cast<ghidra::TypeEnum*>(existing);
        const std::uint64_t value_mask = enum_size >= sizeof(std::uint64_t)
                                             ? std::numeric_limits<std::uint64_t>::max()
                                             : (std::uint64_t{1} << (enum_size * 8U)) - 1U;
        std::map<ghidra::uintb, ghidra::string> values;
        for (const TypeEnumValueDescription& value : description.enum_values) {
            if (value.name.empty()) {
                throw std::invalid_argument("Provider enumeration contains an unnamed value: " + effective_name);
            }
            values[static_cast<ghidra::uintb>(static_cast<std::uint64_t>(value.value) & value_mask)] = value.name;
        }
        types->setEnumValues(values, enumeration);
        cache.emplace(name, enumeration);
        return apply_type_display_format(types, enumeration, description.display_format);
    }
    if (description.kind == TypeKind::structure || description.kind == TypeKind::union_type) {
        const bool is_union = description.kind == TypeKind::union_type;
        const ghidra::type_metatype expected_metatype = is_union ? ghidra::TYPE_UNION : ghidra::TYPE_STRUCT;
        ghidra::Datatype* composite = types->findByName(effective_name);
        if (composite != nullptr) {
            if (composite->getMetatype() != expected_metatype) {
                throw std::invalid_argument("Provider type changes composite kind: " + effective_name);
            }
            // A complete native definition may have come from another
            // provider lookup or compiler specification. Reuse it instead of
            // passing it through assignRawFields a second time.
            if (!composite->isIncomplete()) {
                if (description.size != 0 && composite->getSize() != static_cast<ghidra::int4>(description.size)) {
                    throw std::invalid_argument("Provider composite conflicts with an existing type: " +
                                                effective_name);
                }
                cache.emplace(name, composite);
                return apply_type_display_format(types, composite, description.display_format);
            }
        } else {
            composite = is_union ? static_cast<ghidra::Datatype*>(types->getTypeUnion(effective_name))
                                 : static_cast<ghidra::Datatype*>(types->getTypeStruct(effective_name));
        }
        cache.emplace(name, composite);
        std::vector<ghidra::TypeField> fields;
        ghidra::int4 field_id = 0;
        std::vector<ghidra::TypeBitField> bitfields;
        const auto align_up = [&](std::uint64_t value, std::uint64_t alignment) -> std::uint64_t {
            if (alignment <= 1) {
                return value;
            }
            const std::uint64_t remainder = value % alignment;
            if (remainder == 0) {
                return value;
            }
            const std::uint64_t result = value + alignment - remainder;
            if (result < value) {
                throw std::invalid_argument("Provider composite layout overflows: " + effective_name);
            }
            return result;
        };

        std::uint64_t inferred_size = 0;
        std::uint64_t maximum_alignment = 1;
        ghidra::uint4 exact_layout_flags = 0;
        if (is_union) {
            if (!description.bitfields.empty()) {
                throw std::invalid_argument("Provider unions do not support bitfields: " + effective_name);
            }
            for (const TypeFieldDescription& field : description.fields) {
                ghidra::Datatype* field_type =
                    resolve_provider_type(context, types, field.type_name, cache, pointer_size, declarations);
                if (field_type->getSize() <= 0) {
                    throw std::invalid_argument("Provider union field has no storage: " + effective_name);
                }
                fields.emplace_back(field_id++, 0, field.name, field_type);
                inferred_size = std::max(inferred_size, static_cast<std::uint64_t>(field_type->getSize()));
                maximum_alignment = std::max(maximum_alignment, static_cast<std::uint64_t>(field_type->getAlignment()));
            }
        } else if (description.explicit_bitfield_layout && !description.bitfields.empty()) {
            auto* structure = static_cast<ghidra::TypeStruct*>(composite);
            std::uint64_t explicit_end = 0;
            const bool is_big_endian = types->getArch()->getDefaultDataSpace()->isBigEndian();
            // Exact provider offsets must survive installation; native auto-layout would repack them by declaration
            // order.
            exact_layout_flags = ghidra::Datatype::has_bitfields;
            for (const TypeFieldDescription& field : description.fields) {
                ghidra::Datatype* field_type =
                    resolve_provider_type(context, types, field.type_name, cache, pointer_size, declarations);
                if (field_type->getSize() <= 0) {
                    throw std::invalid_argument("Provider structure field has no storage: " + effective_name);
                }
                explicit_end = std::max(explicit_end, static_cast<std::uint64_t>(field.offset) +
                                                          static_cast<std::uint64_t>(field_type->getSize()));
                maximum_alignment = std::max(maximum_alignment, static_cast<std::uint64_t>(field_type->getAlignment()));
                fields.emplace_back(field_id++, static_cast<ghidra::int4>(field.offset), field.name, field_type);
            }
            for (const TypeBitFieldDescription& description_bitfield : description.bitfields) {
                if (description_bitfield.name.empty() || description_bitfield.bit_count == 0 ||
                    description_bitfield.storage_length == 0 ||
                    static_cast<std::uint64_t>(description_bitfield.bit_offset) + description_bitfield.bit_count >
                        static_cast<std::uint64_t>(description_bitfield.storage_length) * 8U ||
                    description_bitfield.group > description.fields.size()) {
                    throw std::invalid_argument("Provider structure contains an invalid bitfield: " + effective_name);
                }
                ghidra::Datatype* field_type = resolve_provider_type(context, types, description_bitfield.type_name,
                                                                     cache, pointer_size, declarations);
                const ghidra::type_metatype metatype = field_type->getMetatype();
                if (metatype != ghidra::TYPE_INT && metatype != ghidra::TYPE_UINT && metatype != ghidra::TYPE_BOOL) {
                    throw std::invalid_argument("Provider bitfield type is not an integer: " + effective_name);
                }
                const std::uint64_t type_bits = static_cast<std::uint64_t>(field_type->getSize()) * 8U;
                if (description_bitfield.bit_count > type_bits) {
                    throw std::invalid_argument("Provider bitfield exceeds its storage type: " + effective_name);
                }
                const auto byte_offset = static_cast<ghidra::int4>(description_bitfield.byte_offset);
                const auto storage_length = static_cast<ghidra::int4>(description_bitfield.storage_length);
                const auto bit_offset = static_cast<ghidra::int4>(description_bitfield.bit_offset);
                const auto bit_count = static_cast<ghidra::int4>(description_bitfield.bit_count);
                explicit_end = std::max(explicit_end, static_cast<std::uint64_t>(description_bitfield.byte_offset) +
                                                          description_bitfield.storage_length);
                maximum_alignment = std::max(maximum_alignment, static_cast<std::uint64_t>(field_type->getAlignment()));
                bitfields.emplace_back(static_cast<ghidra::int4>(bitfields.size()), bit_count, is_big_endian,
                                       description_bitfield.name, field_type);
                bitfields.back().bits =
                    ghidra::BitRange(byte_offset, storage_length, bit_offset, bit_count, is_big_endian);
            }

            for (std::size_t left = 0; left < bitfields.size(); ++left) {
                for (std::size_t right = left + 1; right < bitfields.size(); ++right) {
                    const auto overlap = bitfields[left].bits.overlapTest(bitfields[right].bits);
                    if (overlap != -1 && overlap != 1) {
                        throw std::invalid_argument("Provider bitfields overlap: " + effective_name);
                    }
                }
                for (const ghidra::TypeField& field : fields) {
                    const ghidra::BitRange field_range(field.offset, field.type->getSize(), is_big_endian);
                    const auto overlap = bitfields[left].bits.overlapTest(field_range);
                    if (overlap != -1 && overlap != 1) {
                        throw std::invalid_argument("Provider bitfield overlaps an ordinary field: " + effective_name);
                    }
                }
            }
            std::ranges::stable_sort(fields, {}, &ghidra::TypeField::offset);
            std::ranges::stable_sort(bitfields, [](const auto& left, const auto& right) {
                const auto left_end = left.bits.byteOffset + left.bits.byteSize;
                const auto right_end = right.bits.byteOffset + right.bits.byteSize;
                if (left_end != right_end)
                    return left_end < right_end;
                if (left.bits.byteOffset != right.bits.byteOffset)
                    return left.bits.byteOffset < right.bits.byteOffset;
                return left.bits.leastSigBit < right.bits.leastSigBit;
            });
            for (std::size_t index = 0; index < bitfields.size(); ++index)
                bitfields[index].ident = static_cast<ghidra::int4>(index);
            inferred_size = align_up(explicit_end, maximum_alignment);
        } else {
            const bool has_bitfields = !description.bitfields.empty();
            std::uint64_t cursor = 0;
            std::vector<std::uint32_t> adjusted_groups(description.fields.size() + 1U);
            std::uint32_t padding_count = 0;
            for (std::size_t index = 0; index < description.fields.size(); ++index) {
                const TypeFieldDescription& field = description.fields[index];
                ghidra::Datatype* field_type =
                    resolve_provider_type(context, types, field.type_name, cache, pointer_size, declarations);
                if (field_type->getSize() <= 0) {
                    throw std::invalid_argument("Provider structure field has no storage: " + effective_name);
                }
                if (has_bitfields && field.offset != 0) {
                    throw std::invalid_argument(
                        "Provider structures with bitfields must use native declaration-order offsets: " +
                        effective_name);
                }
                const std::uint64_t aligned_cursor =
                    align_up(cursor, static_cast<std::uint64_t>(field_type->getAlignment()));
                const std::uint64_t requested_offset = field.offset;
                if (!has_bitfields && requested_offset < aligned_cursor) {
                    throw std::invalid_argument("Provider structure field offsets overlap or are out of order: " +
                                                effective_name);
                }
                const std::uint64_t target = has_bitfields ? aligned_cursor : requested_offset;
                if (!has_bitfields && target > aligned_cursor) {
                    const std::uint64_t gap = target - aligned_cursor;
                    if (gap > static_cast<std::uint64_t>(std::numeric_limits<ghidra::int4>::max())) {
                        throw std::invalid_argument("Provider structure padding is too large: " + effective_name);
                    }
                    fields.emplace_back(field_id++, -1, "__provider_padding_" + std::to_string(padding_count++),
                                        types->getBase(static_cast<ghidra::int4>(gap), ghidra::TYPE_UNKNOWN));
                    cursor = target;
                }
                if (has_bitfields) {
                    adjusted_groups[index] = static_cast<std::uint32_t>(fields.size());
                }
                fields.emplace_back(field_id++, -1, field.name, field_type);
                cursor = target + static_cast<std::uint64_t>(field_type->getAlignSize());
                maximum_alignment = std::max(maximum_alignment, static_cast<std::uint64_t>(field_type->getAlignment()));
            }
            adjusted_groups.back() = static_cast<std::uint32_t>(fields.size());

            std::optional<std::uint32_t> previous_group;
            std::map<std::uint32_t, std::uint64_t> group_bits;
            std::map<std::uint32_t, std::uint32_t> group_alignment;
            for (const TypeBitFieldDescription& bitfield : description.bitfields) {
                if (bitfield.name.empty() || bitfield.bit_count == 0 || bitfield.group > description.fields.size()) {
                    throw std::invalid_argument("Provider structure contains an invalid bitfield: " + effective_name);
                }
                if (previous_group && bitfield.group < *previous_group) {
                    throw std::invalid_argument("Provider bitfield groups are not in declaration order: " +
                                                effective_name);
                }
                previous_group = bitfield.group;
                ghidra::Datatype* field_type =
                    resolve_provider_type(context, types, bitfield.type_name, cache, pointer_size, declarations);
                const ghidra::type_metatype metatype = field_type->getMetatype();
                if (metatype != ghidra::TYPE_INT && metatype != ghidra::TYPE_UINT && metatype != ghidra::TYPE_BOOL) {
                    throw std::invalid_argument("Provider bitfield type is not an integer: " + effective_name);
                }
                const std::uint64_t type_bits = static_cast<std::uint64_t>(field_type->getSize()) * 8U;
                if (bitfield.bit_count > type_bits) {
                    throw std::invalid_argument("Provider bitfield exceeds its storage type: " + effective_name);
                }
                const std::uint32_t native_group = adjusted_groups[bitfield.group];
                bitfields.emplace_back(
                    static_cast<ghidra::int4>(native_group), static_cast<ghidra::int4>(bitfield.bit_count),
                    types->getArch()->getDefaultDataSpace()->isBigEndian(), bitfield.name, field_type);
                group_bits[native_group] += bitfield.bit_count;
                group_alignment[native_group] =
                    std::max(group_alignment[native_group], static_cast<std::uint32_t>(field_type->getAlignment()));
            }

            // Recalculate the exact layout used by TypeStruct::assignFieldOffsets
            // so an explicitly reported size can be checked before and after
            // native field assignment, including interleaved bitfield groups.
            cursor = 0;
            maximum_alignment = 1;
            for (std::size_t position = 0; position <= fields.size(); ++position) {
                const auto group = group_bits.find(static_cast<std::uint32_t>(position));
                if (group != group_bits.end()) {
                    const std::uint64_t alignment = group_alignment.at(group->first);
                    cursor = align_up(cursor, alignment);
                    cursor += (group->second + 7U) / 8U;
                    maximum_alignment = std::max(maximum_alignment, alignment);
                }
                if (position == fields.size()) {
                    break;
                }
                const ghidra::Datatype* field_type = fields[position].type;
                cursor = align_up(cursor, static_cast<std::uint64_t>(field_type->getAlignment()));
                cursor += static_cast<std::uint64_t>(field_type->getAlignSize());
                maximum_alignment = std::max(maximum_alignment, static_cast<std::uint64_t>(field_type->getAlignment()));
            }
            inferred_size = align_up(cursor, maximum_alignment);
        }
        if (description.size != 0) {
            if (description.size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max()) ||
                description.size < inferred_size) {
                throw std::invalid_argument("Provider composite type has an incompatible size: " + effective_name);
            }
            if (is_union) {
                if (description.size > inferred_size) {
                    fields.emplace_back(
                        field_id++, 0, "__provider_padding",
                        types->getBase(static_cast<ghidra::int4>(description.size), ghidra::TYPE_UNKNOWN));
                }
            } else if (!description.explicit_bitfield_layout && description.size > inferred_size) {
                const ghidra::int4 padding_size = static_cast<ghidra::int4>(description.size - inferred_size);
                fields.emplace_back(field_id++, -1, "__provider_padding",
                                    types->getBase(padding_size, ghidra::TYPE_UNKNOWN));
            }
        }
        if (is_union) {
            auto* union_type = static_cast<ghidra::TypeUnion*>(composite);
            types->assignRawFields(union_type, fields);
        } else if (description.explicit_bitfield_layout && !description.bitfields.empty()) {
            auto* structure = static_cast<ghidra::TypeStruct*>(composite);
            const std::uint64_t final_size = description.size == 0 ? inferred_size : description.size;
            const std::uint64_t final_alignment =
                description.alignment == 0 ? maximum_alignment : description.alignment;
            if (final_size > static_cast<std::uint64_t>(std::numeric_limits<ghidra::int4>::max()) ||
                final_alignment > static_cast<std::uint64_t>(std::numeric_limits<ghidra::int4>::max())) {
                throw std::invalid_argument("Provider structure layout exceeds native limits: " + effective_name);
            }
            types->assignExplicitFields(structure, fields, bitfields, static_cast<ghidra::int4>(final_size),
                                        static_cast<ghidra::int4>(final_alignment), exact_layout_flags);
        } else {
            auto* structure = static_cast<ghidra::TypeStruct*>(composite);
            types->assignRawFields(structure, fields, bitfields);
        }
        if (description.size != 0 && composite->getSize() != static_cast<ghidra::int4>(description.size)) {
            throw std::invalid_argument("Native composite layout does not match provider size: " + effective_name);
        }
        return apply_type_display_format(types, composite, description.display_format);
    }

    if (description.kind == TypeKind::unicode_character) {
        const std::uint32_t size = description.size == 0 ? 2 : description.size;
        if (size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider unicode type has an invalid size: " + effective_name);
        }
        if (ghidra::Datatype* existing = types->findByName(effective_name); existing != nullptr) {
            if (existing->getMetatype() != ghidra::TYPE_INT || existing->getSize() != static_cast<ghidra::int4>(size)) {
                throw std::invalid_argument("Provider unicode type conflicts with an existing type: " + effective_name);
            }
            cache.emplace(name, existing);
            return apply_type_display_format(types, existing, description.display_format);
        }
        ghidra::Datatype* result =
            types->getProviderUnicode(effective_name, static_cast<ghidra::int4>(size), ghidra::TYPE_INT);
        cache.emplace(name, result);
        return apply_type_display_format(types, result, description.display_format);
    }
    if (description.kind == TypeKind::typedef_type) {
        if (description.size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider typedef has an invalid size: " + effective_name);
        }
        ghidra::Datatype* underlying =
            description.element_type.empty()
                ? types->getBase(static_cast<ghidra::int4>(description.size == 0 ? 1 : description.size),
                                 description.signed_value ? ghidra::TYPE_INT : ghidra::TYPE_UINT)
                : resolve_provider_type(context, types, description.element_type, cache, pointer_size, declarations);
        if (ghidra::Datatype* existing = types->findByName(effective_name); existing != nullptr) {
            if (existing->getTypedef() != underlying || existing->getSize() != underlying->getSize()) {
                throw std::invalid_argument("Provider typedef conflicts with an existing type: " + effective_name);
            }
            cache.emplace(name, existing);
            return apply_type_display_format(types, existing, description.display_format);
        }
        ghidra::Datatype* result = types->getTypedef(underlying, effective_name, 0, 0);
        cache.emplace(name, result);
        return apply_type_display_format(types, result, description.display_format);
    }
    const ghidra::type_metatype metatype = description.kind == TypeKind::unknown            ? ghidra::TYPE_UNKNOWN
                                           : description.kind == TypeKind::boolean          ? ghidra::TYPE_BOOL
                                           : description.kind == TypeKind::floating_point   ? ghidra::TYPE_FLOAT
                                           : description.kind == TypeKind::unsigned_integer ? ghidra::TYPE_UINT
                                           : description.kind == TypeKind::signed_integer && !description.signed_value
                                               ? ghidra::TYPE_UINT
                                               : ghidra::TYPE_INT;
    if (description.size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
        throw std::invalid_argument("Provider type has an invalid size: " + effective_name);
    }
    const ghidra::int4 size = static_cast<ghidra::int4>(description.size == 0 ? 1 : description.size);
    if (ghidra::Datatype* existing = types->findByName(effective_name); existing != nullptr) {
        if (existing->getMetatype() != metatype || existing->getSize() != size) {
            throw std::invalid_argument("Provider base type conflicts with an existing type: " + effective_name);
        }
        cache.emplace(name, existing);
        return apply_type_display_format(types, existing, description.display_format);
    }
    ghidra::Datatype* result = types->getBase(size, metatype, effective_name);
    cache.emplace(name, result);
    return apply_type_display_format(types, result, description.display_format);
}

/// Resolves a provider calling-convention name to a native model. The
/// architecture default is used for the explicit `default` value. Recognized
/// conventions are registered by the provider compiler-spec bootstrap; any
/// other name remains a native unknown model and is retained in declarations.
static ghidra::ProtoModel* resolve_provider_model(ghidra::Architecture* architecture, std::string_view convention) {
    if (convention.empty() || convention == "default") {
        return architecture->defaultfp;
    }
    if (ghidra::ProtoModel* model = architecture->getModel(std::string(convention)); model != nullptr) {
        return model;
    }
    return architecture->createUnknownModel(std::string(convention));
}

/// Builds the flags that preserve one provider parameter's declared storage interpretation.
/// @param parameter Provider parameter whose indirect-storage contract must survive native symbol creation.
/// @return Type/name/size locks plus the native indirect-storage bit when ABI storage holds a pointer to the value.
static ghidra::uint4 provider_parameter_flags(const PrototypeParameterDescription& parameter) {
    // `indirectstorage` changes how native analysis relates the ABI slot to the logical value; pointer spelling alone
    // cannot preserve that distinction when compiler-spec storage and the provider's declared type differ.
    return ghidra::ParameterPieces::typelock | ghidra::ParameterPieces::namelock | ghidra::ParameterPieces::sizelock |
           (parameter.indirect_storage ? ghidra::ParameterPieces::indirectstorage : 0U);
}

/// Reuses a convention-assigned parameter location while imposing the provider's indirect-value interpretation.
/// @param assigned Native parameter slot whose ABI address and type have already been selected by the model.
/// @param parameter Provider metadata supplying the logical name and indirect-storage assertion.
/// @return Locked parameter pieces at the assigned location with the indirect-storage bit applied.
static ghidra::ParameterPieces reflag_assigned_parameter(ghidra::ProtoParameter* assigned,
                                                         const PrototypeParameterDescription& parameter) {
    if (assigned == nullptr)
        throw ghidra::BadDataError("Indirect provider parameter has no convention-assigned ABI location");

    ghidra::ParameterPieces result{};
    result.addr = assigned->getAddress();
    result.type = assigned->getType();
    result.flags = provider_parameter_flags(parameter);
    // Preserve ABI roles already assigned by the model when replacing the native parameter record.
    if (assigned->isThisPointer())
        result.flags |= ghidra::ParameterPieces::isthis;
    if (assigned->isHiddenReturn())
        result.flags |= ghidra::ParameterPieces::hiddenretparm;
    return result;
}

/// Applies provider types, the requested calling convention, and exact
/// parameter/return storage without asking the bootstrap ABI to reassign any
/// explicitly supplied locations. The model fills omitted locations, while
/// provider locations override those entries exactly.
/// Storage installation follows `fspec.cc`'s FuncProto::setPieces/setParam
/// contract so void returns without explicit storage remain valid native
/// prototypes.
static void apply_provider_prototype(ghidra::Architecture* architecture, ghidra::Funcdata* data,
                                     const std::string& function_name, const PrototypeDescription& prototype,
                                     const ProviderContext& context, std::uint32_t pointer_size,
                                     std::map<std::string, ghidra::Datatype*>& type_cache,
                                     std::vector<std::string>* declarations) {
    telemetry::Span prototype_span{"decompiler.prototype.install", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "decompiler"};
    prototype_span.attribute("recode.function.name", function_name.substr(0, 256));
    prototype_span.attribute("recode.function.address_hex", detail::hex_offset(data->getAddress().getOffset()));
    prototype_span.attribute("recode.decompiler.prototype.source", "provider_metadata");
    prototype_span.attribute("recode.decompiler.prototype.parameter_count",
                             static_cast<std::int64_t>(prototype.parameters.size()));
    prototype_span.attribute("recode.decompiler.prototype.return_storage_piece_count",
                             static_cast<std::int64_t>(prototype.return_storage_pieces.size() +
                                                       static_cast<std::size_t>(prototype.return_storage.has_value())));
    prototype_span.attribute("recode.decompiler.prototype.calling_convention", prototype.calling_convention);
    prototype_span.attribute("recode.decompiler.prototype.variadic", prototype.variadic);
    prototype_span.attribute("recode.decompiler.prototype.no_return", prototype.no_return);
    prototype_span.attribute("recode.decompiler.prototype.inline", prototype.inline_function);
    prototype_span.attribute("recode.decompiler.prototype.hidden_return_storage",
                             prototype.hidden_return_storage.has_value());
    prototype_span.attribute("recode.decompiler.prototype.call_fixup_present", prototype.call_fixup.has_value());
    ghidra::PrototypePieces pieces{};
    pieces.model = resolve_provider_model(architecture, prototype.calling_convention);
    pieces.name = function_name;
    pieces.outtype = resolve_provider_type(context, architecture->types, prototype.return_type, type_cache,
                                           pointer_size, declarations);
    pieces.firstVarArgSlot = -1;
    if (prototype.hidden_return_storage) {
        if (prototype.return_type.empty() || prototype.return_type == "void") {
            throw std::invalid_argument("A hidden return storage requires a non-void provider return type");
        }
        const std::string hidden_type_name = prototype.return_type + " *";
        ghidra::Datatype* hidden_type = architecture->types->findByName(hidden_type_name);
        if (hidden_type == nullptr) {
            const ghidra::uint4 word_size = architecture->getDefaultDataSpace()->getWordSize();
            hidden_type = architecture->types->getTypePointer(static_cast<ghidra::int4>(pointer_size), pieces.outtype,
                                                              word_size, hidden_type_name);
        }
        pieces.innames.push_back("rethidden");
        pieces.intypes.push_back(hidden_type);
    }
    for (const PrototypeParameterDescription& parameter : prototype.parameters) {
        pieces.innames.push_back(parameter.name);
        pieces.intypes.push_back(resolve_provider_type(context, architecture->types, parameter.type_name, type_cache,
                                                       pointer_size, declarations));
    }
    if (prototype.variadic) {
        if (pieces.intypes.size() > static_cast<std::size_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider variadic prototype has too many fixed parameters");
        }
        // Ghidra's firstVarArgSlot counts the fixed native input slots, including
        // an explicitly described hidden return pointer.
        pieces.firstVarArgSlot = static_cast<ghidra::int4>(pieces.intypes.size());
    }

    ghidra::FuncProto& function_prototype = data->getFuncProto();
    const bool has_ordered_storage =
        !prototype.return_storage_pieces.empty() ||
        std::any_of(prototype.parameters.begin(), prototype.parameters.end(),
                    [](const PrototypeParameterDescription& parameter) { return !parameter.storage_pieces.empty(); });
    const std::vector<Storage> return_storage = provider_storage_sequence(
        prototype.return_storage, prototype.return_storage_pieces, "Prototype return storage");
    if (has_ordered_storage && !return_storage.empty()) {
        // A custom storage vector lets FuncProto install one logical parameter
        // over a native join address without allowing the bootstrap model to
        // reinterpret an explicitly supplied ABI. This follows `fspec.cc`'s
        // setCustomPieces path and the original JoinRecord contract.
        std::vector<ghidra::ParameterPieces> storage;
        storage.reserve(prototype.parameters.size() + 2U);
        storage.push_back(make_provider_storage(architecture, pieces.outtype, return_storage,
                                                ghidra::ParameterPieces::typelock | ghidra::ParameterPieces::sizelock,
                                                "Prototype return storage"));
        if (prototype.hidden_return_storage) {
            const std::vector<Storage> hidden_storage =
                provider_storage_sequence(prototype.hidden_return_storage, {}, "Prototype hidden return storage");
            storage.push_back(
                make_provider_storage(architecture, pieces.intypes.front(), hidden_storage,
                                      ghidra::ParameterPieces::hiddenretparm | ghidra::ParameterPieces::typelock |
                                          ghidra::ParameterPieces::namelock | ghidra::ParameterPieces::sizelock,
                                      "Prototype hidden return storage"));
        }
        const std::size_t parameter_type_offset = prototype.hidden_return_storage ? 1U : 0U;
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& parameter = prototype.parameters[index];
            const std::vector<Storage> parameter_storage =
                provider_storage_sequence(parameter.storage, parameter.storage_pieces, "Prototype parameter storage");
            if (parameter_storage.empty()) {
                throw ghidra::BadDataError("Ordered provider prototype requires storage for every parameter");
            }
            storage.push_back(make_provider_storage(architecture, pieces.intypes[index + parameter_type_offset],
                                                    parameter_storage, provider_parameter_flags(parameter),
                                                    "Prototype parameter storage"));
        }
        function_prototype.setCustomPieces(pieces, storage);
    } else if (has_ordered_storage) {
        // Without an explicit output location, keep the native output intact
        // and override only explicitly supplied input locations. This covers
        // void functions and non-void prototypes whose ABI model supplies the
        // return location.
        function_prototype.setCustomStorage(true);
        function_prototype.setPieces(pieces);
        if (prototype.hidden_return_storage) {
            const std::vector<Storage> hidden_storage =
                provider_storage_sequence(prototype.hidden_return_storage, {}, "Prototype hidden return storage");
            ghidra::ParameterPieces hidden =
                make_provider_storage(architecture, pieces.intypes.front(), hidden_storage,
                                      ghidra::ParameterPieces::hiddenretparm | ghidra::ParameterPieces::typelock |
                                          ghidra::ParameterPieces::namelock | ghidra::ParameterPieces::sizelock,
                                      "Prototype hidden return storage");
            function_prototype.setParam(0, "rethidden", hidden);
        }
        const std::size_t parameter_type_offset = prototype.hidden_return_storage ? 1U : 0U;
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& parameter = prototype.parameters[index];
            const std::vector<Storage> parameter_storage =
                provider_storage_sequence(parameter.storage, parameter.storage_pieces, "Prototype parameter storage");
            if (parameter_storage.empty()) {
                throw ghidra::BadDataError("Ordered provider prototype requires storage for every parameter");
            }
            ghidra::ParameterPieces native_parameter =
                make_provider_storage(architecture, pieces.intypes[index + parameter_type_offset], parameter_storage,
                                      provider_parameter_flags(parameter), "Prototype parameter storage");
            function_prototype.setParam(static_cast<ghidra::int4>(index + parameter_type_offset), parameter.name,
                                        native_parameter);
        }
    } else {
        function_prototype.setCustomStorage(true);
        function_prototype.setPieces(pieces);
        if (prototype.return_storage) {
            validate_storage(*prototype.return_storage, "Prototype return storage");
            ghidra::AddrSpace* output_space = architecture->getSpaceByName(prototype.return_storage->space.name());
            if (output_space == nullptr) {
                throw std::runtime_error("Prototype references an unknown return storage space: " +
                                         prototype.return_storage->space.name());
            }
            validate_space_range(*prototype.return_storage, output_space, "Prototype return storage");
            ghidra::ParameterPieces output{};
            output.type = pieces.outtype;
            output.flags = ghidra::ParameterPieces::typelock | ghidra::ParameterPieces::sizelock;
            output.addr = ghidra::Address(output_space, prototype.return_storage->offset);
            function_prototype.setOutput(output);
        }
        if (prototype.hidden_return_storage) {
            validate_storage(*prototype.hidden_return_storage, "Prototype hidden return storage");
            ghidra::AddrSpace* hidden_space =
                architecture->getSpaceByName(prototype.hidden_return_storage->space.name());
            if (hidden_space == nullptr) {
                throw std::runtime_error("Prototype references an unknown hidden return storage space: " +
                                         prototype.hidden_return_storage->space.name());
            }
            validate_space_range(*prototype.hidden_return_storage, hidden_space, "Prototype hidden return storage");
            ghidra::ParameterPieces hidden{};
            hidden.type = pieces.intypes.front();
            hidden.flags = ghidra::ParameterPieces::hiddenretparm | ghidra::ParameterPieces::typelock |
                           ghidra::ParameterPieces::namelock | ghidra::ParameterPieces::sizelock;
            hidden.addr = ghidra::Address(hidden_space, prototype.hidden_return_storage->offset);
            function_prototype.setParam(0, "rethidden", hidden);
        }
        const std::size_t parameter_index_offset = prototype.hidden_return_storage ? 1U : 0U;
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& parameter = prototype.parameters[index];
            if (!parameter.storage) {
                continue;
            }
            ghidra::ParameterPieces parameter_storage{};
            parameter_storage.type = pieces.intypes[index + parameter_index_offset];
            parameter_storage.flags = provider_parameter_flags(parameter);
            validate_storage(*parameter.storage, "Prototype parameter storage");
            ghidra::AddrSpace* parameter_space = architecture->getSpaceByName(parameter.storage->space.name());
            if (parameter_space == nullptr) {
                throw std::runtime_error("Prototype references an unknown parameter storage space: " +
                                         parameter.storage->space.name());
            }
            validate_space_range(*parameter.storage, parameter_space, "Prototype parameter storage");
            parameter_storage.addr = ghidra::Address(parameter_space, parameter.storage->offset);
            function_prototype.setParam(static_cast<ghidra::int4>(index + parameter_index_offset), parameter.name,
                                        parameter_storage);
        }
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& parameter = prototype.parameters[index];
            if (!parameter.indirect_storage || parameter.storage || !parameter.storage_pieces.empty())
                continue;
            const auto parameter_index = static_cast<ghidra::int4>(index + parameter_index_offset);
            const ghidra::ParameterPieces parameter_storage =
                reflag_assigned_parameter(function_prototype.getParam(parameter_index), parameter);
            function_prototype.setParam(parameter_index, parameter.name, parameter_storage);
        }
    }
    function_prototype.setNoReturn(prototype.no_return);
    // The provider-storage branches bypass updateAllTypes, so preserve the same
    // variadic state explicitly for both model-assigned and custom ABIs.
    function_prototype.setDotdotdot(prototype.variadic);
    function_prototype.setInline(prototype.inline_function);
    if (prototype.call_fixup) {
        const ghidra::int4 injection_id =
            architecture->pcodeinjectlib->getPayloadId(ghidra::InjectPayload::CALLFIXUP_TYPE, *prototype.call_fixup);
        if (injection_id < 0) {
            throw std::invalid_argument("Unknown provider call-fixup: " + *prototype.call_fixup);
        }
        function_prototype.setInjectId(injection_id);
    }
    function_prototype.clearProviderErrors();
    prototype_span.result("installed");
}

/// Counts the distinct provider flow corrections applied to one native function.
struct ProviderFlowOverrideCounts final {
    /// Direct destinations supplied for indirect calls.
    std::uint64_t indirect_call_target_count{};
    /// Manually supplied jump table models.
    std::uint64_t jump_table_count{};
    /// Raw p-code control-flow overrides.
    std::uint64_t flow_override_count{};
    /// Destination address substitutions.
    std::uint64_t destination_override_count{};
    /// Forced goto edges.
    std::uint64_t force_goto_count{};
    /// Total case destinations contained in manual jump-table models.
    std::uint64_t jump_table_case_count{};
};

/// Applies provider flow records before the native `Funcdata::followFlow` pass.
static ProviderFlowOverrideCounts apply_flow_description(ghidra::Architecture* architecture, ghidra::Funcdata* data,
                                                         const FlowDescription& description) {
    telemetry::Span override_span{"decompiler.override.apply", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "decompiler"};
    override_span.attribute("recode.function.name", data->getDisplayName().substr(0, 256));
    override_span.attribute("recode.function.address_hex", detail::hex_offset(data->getAddress().getOffset()));
    override_span.attribute("recode.decompiler.override.origin", "provider_metadata");
    ProviderFlowOverrideCounts counts;
    ghidra::AddrSpace* code_space = architecture->getDefaultCodeSpace();
    for (const IndirectCallTargetDescription& target : description.indirect_call_targets) {
        data->getOverride().insertDeindirect(ghidra::Address(code_space, target.call_address),
                                             ghidra::Address(code_space, target.target_address));
        ++counts.indirect_call_target_count;
    }
    for (const JumpTableDescription& jump_table : description.jump_tables) {
        if (jump_table.target_addresses.empty()) {
            throw std::invalid_argument("Provider jump-table override must contain at least one target");
        }
        std::vector<ghidra::Address> targets;
        targets.reserve(jump_table.target_addresses.size());
        for (const std::uint64_t target : jump_table.target_addresses) {
            targets.emplace_back(code_space, target);
        }
        ghidra::JumpTable* native_table =
            data->installJumpTable(ghidra::Address(code_space, jump_table.branch_address));
        const ghidra::Address normalized = jump_table.normalized_switch_address
                                               ? ghidra::Address(code_space, *jump_table.normalized_switch_address)
                                               : ghidra::Address();
        native_table->setOverride(targets, normalized, jump_table.normalized_switch_hash, jump_table.starting_value);
        ++counts.jump_table_count;
        counts.jump_table_case_count += jump_table.target_addresses.size();
    }
    for (const FlowOverrideDescription& override_description : description.flow_overrides) {
        if (override_description.type.empty()) {
            throw std::invalid_argument("Provider flow override type must not be empty");
        }
        data->getOverride().insertFlowOverride(ghidra::Address(code_space, override_description.address),
                                               override_description.type);
        ++counts.flow_override_count;
    }
    for (const DestinationOverrideDescription& override_description : description.destination_overrides) {
        if (override_description.type.empty()) {
            throw std::invalid_argument("Provider destination override type must not be empty");
        }
        data->getOverride().insertDestinationOverride(ghidra::Address(code_space, override_description.address),
                                                      ghidra::Address(code_space, override_description.target_address),
                                                      override_description.type);
        ++counts.destination_override_count;
    }
    for (const ForceGotoDescription& force_goto : description.force_gotos) {
        data->getOverride().insertForceGoto(ghidra::Address(code_space, force_goto.address),
                                            ghidra::Address(code_space, force_goto.target_address));
        ++counts.force_goto_count;
    }
    override_span.attribute("recode.decompiler.override.indirect_call_target_count",
                            static_cast<std::int64_t>(counts.indirect_call_target_count));
    override_span.attribute("recode.decompiler.override.jump_table_count",
                            static_cast<std::int64_t>(counts.jump_table_count));
    override_span.attribute("recode.decompiler.override.jump_table_case_count",
                            static_cast<std::int64_t>(counts.jump_table_case_count));
    override_span.attribute("recode.decompiler.override.flow_override_count",
                            static_cast<std::int64_t>(counts.flow_override_count));
    override_span.attribute("recode.decompiler.override.destination_override_count",
                            static_cast<std::int64_t>(counts.destination_override_count));
    override_span.attribute("recode.decompiler.override.force_goto_count",
                            static_cast<std::int64_t>(counts.force_goto_count));
    override_span.attribute("recode.decompiler.override.precedence", "provider_before_native_flow");
    override_span.result("applied");
    return counts;
}

} // namespace detail

/// Owns providers, native architecture state, and reusable High-Pcode graph handles for a decompilation session.
class Decompiler::State {
public:
    /// Associates one completed High P-Code cache token with its owning native function graph and source prototype.
    struct CachedHighPcode final {
        /// Native function object retained by the owning Architecture.
        ghidra::Funcdata* function_data{};
        /// Provider prototype whose source-level types can be updated without changing its ABI layout.
        std::optional<PrototypeDescription> provider_prototype;
        /// Weak token identity avoids a second owner-side copy of potentially large High-Pcode text.
        std::weak_ptr<const HighPcodeCache> cache_token;
    };

    /// Constructs one standalone native architecture and a focused action group for cached type recovery.
    State(ArchitectureDescription description, ProviderContext context)
        : description(std::move(description)), context(std::move(context)), provider(this->context.pcode),
          memory(this->context.memory),
          architecture(std::make_unique<detail::ProviderArchitecture>(this->description, this->provider, this->memory,
                                                                      this->context.injections,
                                                                      this->context.analysis_options)),
          high_pcode_cache_owner(std::make_shared<const std::uint8_t>(0)) {
        // Cached graphs already completed full analysis, so expose just the native type-recovery group for later
        // source-type changes without replaying provider flow or unrelated transformations.
        static const char* high_pcode_type_groups[] = {"typerecovery", "casts", ""};
        architecture->allacts.setGroup("high_pcode_typerecovery", high_pcode_type_groups);
    }

    ArchitectureDescription description;
    ProviderContext context;
    std::shared_ptr<PcodeProvider> provider;
    std::shared_ptr<MemoryProvider> memory;
    std::map<std::string, ghidra::Datatype*> type_cache;
    std::vector<std::string> type_declarations;
    std::unique_ptr<detail::ProviderArchitecture> architecture;
    /// Shared session identity kept alive while the Architecture owns every cached Funcdata graph.
    std::shared_ptr<const std::uint8_t> high_pcode_cache_owner;
    /// Next session-local token; zero is reserved to detect counter exhaustion.
    std::uint64_t next_high_pcode_cache_id{1};
    /// Native High-Pcode graphs available for source-only re-decompilation.
    std::map<std::uint64_t, CachedHighPcode> high_pcode_cache_entries;
};

/// Owns the stateful Sleigh decoder and its conversion context.
class SleighPcodeProvider::State {
public:
    /// Loads a compiled SLA and stores decoder inputs.
    State(std::filesystem::path path, std::shared_ptr<MemoryProvider> memory,
          std::vector<std::pair<std::string, std::uint64_t>> context)
        : decoder(std::move(path)), memory(std::move(memory)) {
        for (const auto& value : context) {
            processor_context.values.push_back({value.first, value.second});
        }
    }

    sleigh_runtime::Decoder decoder;
    std::shared_ptr<MemoryProvider> memory;
    sleigh_runtime::ProcessorContext processor_context;
};

/// Loads a compiled SLA and stores its provider-backed decoder state.
SleighPcodeProvider::SleighPcodeProvider(std::filesystem::path path, std::shared_ptr<MemoryProvider> memory,
                                         std::vector<std::pair<std::string, std::uint64_t>> context)
    : state_(std::make_unique<State>(std::move(path), std::move(memory), std::move(context))) {}

/// Releases the opaque decoder state.
SleighPcodeProvider::~SleighPcodeProvider() = default;

/// Transfers ownership of decoder state.
SleighPcodeProvider::SleighPcodeProvider(SleighPcodeProvider&&) noexcept = default;

/// Transfers ownership of decoder state.
SleighPcodeProvider& SleighPcodeProvider::operator=(SleighPcodeProvider&&) noexcept = default;

/// Decodes one instruction through the existing public Sleigh runtime.
std::expected<Instruction, ProviderError> SleighPcodeProvider::decode(std::uint64_t address) const {
    if (!state_->memory) {
        return std::unexpected(ProviderError{"SleighPcodeProvider requires a memory provider"});
    }
    std::expected<std::vector<std::uint8_t>, ProviderError> bytes =
        std::unexpected(ProviderError{"No mapped bytes are available"});
    ProviderError last_error{"No mapped bytes are available"};
    for (std::size_t window = 16; window != 0; --window) {
        const auto attempt = state_->memory->read(address, window);
        if (attempt) {
            bytes = *attempt;
            break;
        }
        last_error = attempt.error();
    }
    if (!bytes) {
        return std::unexpected(last_error);
    }
    const auto decoded = state_->decoder.decode(address, *bytes, state_->processor_context);
    if (!decoded) {
        return std::unexpected(ProviderError{decoded.error().message});
    }
    // Sleigh already returns the canonical decode snapshot. Normalize only the
    // native selector encoding while keeping the same domain value types.
    Instruction result = *decoded;
    for (PcodeOperation& operation : result.pcode) {
        operation = detail::normalize_sleigh_operation(operation);
    }
    if (result.length == 0 || result.length > bytes->size()) {
        return std::unexpected(ProviderError{"Sleigh decoder returned an instruction longer than its mapped window"});
    }
    try {
        detail::validate_instruction(result, address);
    } catch (const ghidra::LowlevelError& error) {
        return std::unexpected(ProviderError{error.explain});
    } catch (const std::exception& error) {
        return std::unexpected(ProviderError{error.what()});
    }
    return result;
}

/// Initializes native identifier and capability registries before any Architecture owns option handlers.
static void initialize_native_registries_once() {
    static std::once_flag capability_initialization;
    std::call_once(capability_initialization, [] {
        // OptionDatabase is constructed by Architecture's base before ProviderArchitecture::initialize runs.
        // Register IDs first so option names such as `readonly` never collapse to the uninitialized ID zero.
        ghidra::AttributeId::initialize();
        ghidra::ElementId::initialize();
        ghidra::CapabilityPoint::initializeAll();
    });
}

/// Constructs the provider-backed native decompiler.
Decompiler::Decompiler(ArchitectureDescription description, std::shared_ptr<PcodeProvider> provider,
                       std::shared_ptr<MemoryProvider> memory) {
    ghidra::forcePrintCLanguageRegistration();
    initialize_native_registries_once();
    ProviderContext context;
    context.pcode = std::move(provider);
    context.memory = std::move(memory);
    state_ = std::make_unique<State>(std::move(description), std::move(context));
}

/// Constructs the provider-backed native decompiler with all external services.
Decompiler::Decompiler(ArchitectureDescription description, ProviderContext context) {
    ghidra::forcePrintCLanguageRegistration();
    initialize_native_registries_once();
    if (!context.pcode) {
        throw std::invalid_argument("A p-code provider is required");
    }
    state_ = std::make_unique<State>(std::move(description), std::move(context));
}

/// Releases the opaque native architecture state.
Decompiler::~Decompiler() = default;

/// Transfers native ownership state.
Decompiler::Decompiler(Decompiler&&) noexcept = default;

/// Transfers native ownership state.
Decompiler& Decompiler::operator=(Decompiler&&) noexcept = default;

/// Runs the original Funcdata pipeline and captures its diagnostic representations.
DecompilationResult Decompiler::decompile(const FunctionDescription& function) const {
    ghidra::TokenSplit::resetCountBase();
    telemetry::Span decompile_span{"decompiler.native", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "decompiler"};
    std::string native_stage{"request_validation"};
    telemetry::RequiredErrorCaptureScope required_error_capture;
    const auto record_native_failure = [&](std::string_view code, std::string_view exception_class,
                                           std::string_view message) {
        decompile_span.attribute("recode.decompiler.failure_stage", native_stage);
        decompile_span.attribute("recode.error.code", code);
        decompile_span.attribute("recode.error.exception_class", exception_class);
        decompile_span.attribute("recode.error.recoverable", false);
        decompile_span.fail(message);
        if (required_error_capture.observed())
            return;
        const std::array fields{
            telemetry::Field{"recode.diagnostic.code", std::string{code}},
            telemetry::Field{"recode.diagnostic.message", std::string{message.substr(0, 1024)}},
            telemetry::Field{"recode.diagnostic.scope", std::string{"native_decompilation"}},
            telemetry::Field{"recode.diagnostic.origin", native_stage},
            telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
            telemetry::Field{"recode.diagnostic.recoverable", false},
            telemetry::Field{"recode.error.exception_class", std::string{exception_class}},
            telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
            telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
        };
        decompile_span.event("decompiler.diagnostic.native_failure", fields);
        telemetry::log_required(telemetry::Severity::error, "decompiler", message, fields);
    };
    try {
    ghidra::WarningCaptureScope output_warning_capture;
    decompile_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
    decompile_span.attribute("recode.function.address_hex", detail::hex_offset(function.entry));
    decompile_span.attribute("recode.function.name", function.name.substr(0, 256));
    decompile_span.attribute("recode.function.end", std::to_string(function.end));
    decompile_span.attribute("recode.function.end_hex", detail::hex_offset(function.end));
    decompile_span.attribute("recode.decompiler.capture_provenance", function.capture_provenance);
    decompile_span.attribute("recode.decompiler.generate_signature", function.generate_signature);
    decompile_span.attribute("recode.decompiler.request_mode",
                             function.body_ranges.empty() && function.instruction_starts.empty() ? "ordinary"
                                                                                                 : "candidate_body");
    decompile_span.attribute("recode.decompiler.body_range_count",
                             static_cast<std::int64_t>(function.body_ranges.empty() ? 1U : function.body_ranges.size()));
    decompile_span.attribute("recode.decompiler.instruction_start_count",
                             static_cast<std::int64_t>(function.instruction_starts.size()));
    decompile_span.attribute("recode.decompiler.requested_text", true);
    decompile_span.attribute("recode.decompiler.requested_control_flow", true);
    decompile_span.attribute("recode.decompiler.requested_provenance", function.capture_provenance);
    decompile_span.attribute("recode.decompiler.requested_signature", function.generate_signature);
    decompile_span.attribute("recode.decompiler.provider.pcode_present", state_->context.pcode != nullptr);
    decompile_span.attribute("recode.decompiler.provider.memory_present", state_->context.memory != nullptr);
    decompile_span.attribute("recode.decompiler.provider.functions_present", state_->context.functions != nullptr);
    decompile_span.attribute("recode.decompiler.provider.flow_present", state_->context.flow != nullptr);
    decompile_span.attribute("recode.decompiler.provider.symbols_present", state_->context.symbols != nullptr);
    decompile_span.attribute("recode.decompiler.provider.types_present", state_->context.types != nullptr);
    decompile_span.attribute("recode.decompiler.provider.prototypes_present", state_->context.prototypes != nullptr);
    decompile_span.attribute("recode.decompiler.architecture.name", state_->description.name.substr(0, 128));
    decompile_span.attribute("recode.decompiler.architecture.code_space", state_->description.code_space);
    decompile_span.attribute("recode.decompiler.architecture.data_space", state_->description.data_space);
    decompile_span.attribute("recode.decompiler.architecture.pointer_size",
                             static_cast<std::int64_t>(state_->description.pointer_size));
    decompile_span.attribute("recode.decompiler.architecture.calling_convention",
                             state_->description.default_calling_convention.substr(0, 128));
    const auto code_space_description =
        std::ranges::find(state_->description.spaces, state_->description.code_space, &SpaceDescription::name);
    if (code_space_description != state_->description.spaces.end()) {
        decompile_span.attribute("recode.decompiler.architecture.code_space_word_size_bytes",
                                 static_cast<std::int64_t>(code_space_description->word_size));
        decompile_span.attribute("recode.decompiler.architecture.code_space_big_endian",
                                 code_space_description->big_endian);
    }
    if (function.end <= function.entry) {
        decompile_span.fail("Function body range is invalid");
        throw std::invalid_argument("FunctionDescription requires an end address greater than entry");
    }
    /// Identifies expired cache records and old graphs before this full pass mutates the Funcdata state.
    /// @param cache_entry Session cache record paired with its weak token and native function graph.
    /// @return True when the record cannot safely identify the next graph state for this function entry.
    const auto cache_entry_is_stale = [&](const auto& cache_entry) {
        const std::shared_ptr<const HighPcodeCache> token = cache_entry.second.cache_token.lock();
        return !token || token->function_entry_ == function.entry;
    };
    std::erase_if(state_->high_pcode_cache_entries, cache_entry_is_stale);
    decompile_span.attribute("recode.function.body_bytes", static_cast<std::int64_t>(function.end - function.entry));
    if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
        telemetry::log(
            telemetry::Severity::trace, "decompiler", "Native decompilation started",
            std::array{telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                       telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                       telemetry::Field{"recode.decompiler.body_bytes",
                                        static_cast<std::int64_t>(function.end - function.entry)},
                       telemetry::Field{"recode.decompiler.capture_provenance", function.capture_provenance},
                       telemetry::Field{"recode.decompiler.generate_signature", function.generate_signature}});
    }
    DecompilationResult result;
    /// Attaches the bounded function-size denominator used by normalized stage-duration metrics.
    const auto annotate_function_complexity = [&](telemetry::Span& stage_span) {
        stage_span.attribute("recode.decompiler.instruction_count",
                             static_cast<std::int64_t>(result.raw_instructions.size()));
    };
    /// Copies warning totals onto the result and detects loss between comment insertion and C rendering.
    const auto reconcile_output_warnings = [&] {
        const ghidra::WarningCaptureSummary captured = output_warning_capture.summary();
        result.output_warning_record_count = captured.output_warning_record_count;
        result.output_warning_comment_count = captured.output_warning_comment_count;
        result.duplicate_warning_comment_count = captured.duplicate_warning_comment_count;
        result.warning_capture_failure_count = captured.capture_failure_count;
        const detail::OutputDiagnosticCommentCounts rendered = detail::count_output_diagnostic_comments(result.c_source);
        result.rendered_warning_comment_count = rendered.warning_count;
        result.output_error_count = rendered.error_count;
        const bool warning_counts_match = result.output_warning_comment_count == result.rendered_warning_comment_count;
        // Rendered errors are emitted below as required ERROR records; they are output quality findings, not parity failures.
        result.diagnostic_reconciliation_mismatch_count = warning_counts_match ? 0U : 1U;
        decompile_span.attribute("recode.decompiler.output_warning_record_count",
                                 static_cast<std::int64_t>(result.output_warning_record_count));
        decompile_span.attribute("recode.decompiler.output_warning_comment_count",
                                 static_cast<std::int64_t>(result.output_warning_comment_count));
        decompile_span.attribute("recode.decompiler.duplicate_warning_comment_count",
                                 static_cast<std::int64_t>(result.duplicate_warning_comment_count));
        decompile_span.attribute("recode.decompiler.rendered_warning_comment_count",
                                 static_cast<std::int64_t>(result.rendered_warning_comment_count));
        decompile_span.attribute("recode.decompiler.output_error_count",
                                 static_cast<std::int64_t>(result.output_error_count));
        decompile_span.attribute("recode.decompiler.has_output_error", result.output_error_count != 0U);
        decompile_span.attribute("recode.decompiler.has_output_warning",
                                 result.rendered_warning_comment_count != 0U);
        decompile_span.attribute("recode.decompiler.diagnostic_reconciliation_mismatch_count",
                                 static_cast<std::int64_t>(result.diagnostic_reconciliation_mismatch_count));
        decompile_span.attribute("recode.decompiler.warning_capture_failure_count",
                                 static_cast<std::int64_t>(captured.capture_failure_count));
        for (const std::string& warning_body : rendered.warning_bodies) {
            if (output_warning_capture.has_output_warning(warning_body))
                continue;
            const std::array fields{
                telemetry::Field{"recode.diagnostic.code", std::string{"output_warning_without_native_diagnostic"}},
                telemetry::Field{"recode.diagnostic.message", warning_body},
                telemetry::Field{"recode.diagnostic.scope", std::string{"rendered_source"}},
                telemetry::Field{"recode.diagnostic.origin", std::string{"c_output_reconciliation"}},
                telemetry::Field{"recode.diagnostic.severity", std::string{"WARN"}},
                telemetry::Field{"recode.diagnostic.affects_output", true},
                telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
            };
            decompile_span.event("decompiler.diagnostic.output_warning_without_native_diagnostic", fields);
            telemetry::log_required(telemetry::Severity::warning, "decompiler", warning_body, fields);
        }
        if (!warning_counts_match) {
            const std::array fields{
                telemetry::Field{"recode.diagnostic.code", std::string{"output_warning_parity_mismatch"}},
                telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
                telemetry::Field{"recode.decompiler.output_warning_comment_count",
                                 static_cast<std::int64_t>(result.output_warning_comment_count)},
                telemetry::Field{"recode.decompiler.rendered_warning_comment_count",
                                 static_cast<std::int64_t>(result.rendered_warning_comment_count)},
            };
            decompile_span.event("decompiler.diagnostic.reconciliation_mismatch", fields);
            telemetry::log_required(telemetry::Severity::error, "decompiler",
                                    "Decompiler output warning count does not match structured diagnostics", fields);
        }
        for (const std::string& error_body : rendered.error_bodies) {
            const std::array fields{
                telemetry::Field{"recode.diagnostic.code", std::string{"rendered_output_error"}},
                telemetry::Field{"recode.diagnostic.message", error_body},
                telemetry::Field{"recode.diagnostic.scope", std::string{"rendered_source"}},
                telemetry::Field{"recode.diagnostic.origin", std::string{"c_output_reconciliation"}},
                telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
                telemetry::Field{"recode.diagnostic.affects_output", true},
                telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
            };
            decompile_span.event("decompiler.diagnostic.rendered_output_error", fields);
            telemetry::log_required(telemetry::Severity::error, "decompiler", error_body, fields);
        }
    };
    const auto decompilation_outcome = [&]() -> std::string_view {
        if (result.diagnostic_reconciliation_mismatch_count != 0U)
            return "completed_with_telemetry_mismatch";
        if (result.output_error_count != 0U)
            return "completed_with_output_errors";
        if (result.rendered_warning_comment_count != 0U)
            return "completed_with_warnings";
        return "complete";
    };
    /// Emits one mandatory provider-contract ERROR before the exception reaches the owning native boundary.
    const auto record_provider_contract_failure = [&](std::string_view code, std::string_view message,
                                                      std::optional<std::uint64_t> address) {
        telemetry::Span failure_span{"decompiler.provider.contract", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "decompiler"};
        failure_span.attribute("recode.function.name", function.name.substr(0, 256));
        failure_span.attribute("recode.function.address_hex", detail::hex_offset(function.entry));
        failure_span.attribute("recode.decompiler.provider.contract_code", code);
        if (address)
            failure_span.attribute("recode.decompiler.provider.contract_address_hex", detail::hex_offset(*address));
        const std::array fields{
            telemetry::Field{"recode.diagnostic.code", std::string{code}},
            telemetry::Field{"recode.diagnostic.message", std::string{message.substr(0, 1024)}},
            telemetry::Field{"recode.diagnostic.scope", std::string{"provider_contract"}},
            telemetry::Field{"recode.diagnostic.origin", std::string{"provider_adapter"}},
            telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
            telemetry::Field{"recode.diagnostic.recoverable", false},
            telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
            telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
            telemetry::Field{"recode.decompiler.provider.contract_address_hex",
                             address ? detail::hex_offset(*address) : std::string{"unavailable"}},
        };
        failure_span.event("decompiler.diagnostic.provider_contract", fields);
        failure_span.fail(message);
        telemetry::log_required(telemetry::Severity::error, "decompiler", message, fields);
    };
    /// Decodes one bounded provider body and validates its instruction and p-code contract.
    const auto decode_body = [&](const FunctionDescription& body) {
        telemetry::Span body_span{"decompiler.decode_body", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "decompiler"};
        body_span.attribute("recode.decompiler.body.name", body.name.substr(0, 256));
        body_span.attribute("recode.decompiler.body.entry_hex", detail::hex_offset(body.entry));
        body_span.attribute("recode.decompiler.body.end_exclusive_hex", detail::hex_offset(body.end));
        body_span.attribute("recode.decompiler.body.root", body.entry == function.entry);
        body_span.attribute("recode.decompiler.body.exact_instruction_evidence", !body.instruction_starts.empty());
        body_span.attribute("recode.decompiler.body.instruction_start_count",
                            static_cast<std::int64_t>(body.instruction_starts.size()));
        if (body.end <= body.entry) {
            record_provider_contract_failure("invalid_provider_body_range",
                                             "Function provider returned an invalid body range", body.entry);
            throw std::invalid_argument("FunctionProvider returned an invalid function range");
        }
        auto body_ranges = body.body_ranges;
        if (body_ranges.empty())
            body_ranges.push_back(FunctionCodeRange{body.entry, body.end});
        body_span.attribute("recode.decompiler.body.range_count", static_cast<std::int64_t>(body_ranges.size()));
        constexpr std::size_t body_range_sample_limit = 8U;
        const auto body_range_sample_count = std::min(body_ranges.size(), body_range_sample_limit);
        for (std::size_t index = 0; index < body_range_sample_count; ++index) {
            const std::string prefix = "recode.decompiler.body.range." + std::to_string(index) + ".";
            body_span.attribute(prefix + "start_hex", detail::hex_offset(body_ranges[index].start));
            body_span.attribute(prefix + "end_exclusive_hex", detail::hex_offset(body_ranges[index].end_exclusive));
        }
        body_span.attribute("recode.decompiler.body.range_sample_truncated_count",
                            static_cast<std::int64_t>(body_ranges.size() - body_range_sample_count));
        std::uint64_t previous_range_end{};
        for (std::size_t index = 0; index < body_ranges.size(); ++index) {
            const auto& range = body_ranges[index];
            if (range.start >= range.end_exclusive || range.end_exclusive > body.end ||
                (index > 0U && range.start < previous_range_end))
                throw std::invalid_argument("FunctionDescription has invalid or overlapping body ranges");
            previous_range_end = range.end_exclusive;
        }
        if (!body.body_ranges.empty() && !std::ranges::any_of(body_ranges, [&](const auto& range) {
                return range.start <= body.entry && body.entry < range.end_exclusive;
            }))
            throw std::invalid_argument("FunctionDescription body ranges do not contain the function entry");

        // Candidate starts are exact decode evidence; they prevent bytes from a competing body in a hole from being
        // accepted merely because the native frontend represents a function with one outer symbol range.
        const auto decode_at = [&](std::uint64_t address, std::uint64_t range_end) {
            const auto decoded = state_->provider->decode(address);
            if (!decoded) {
                record_provider_contract_failure("provider_decode_failed",
                                                 "Instruction provider rejected an address", address);
                throw std::runtime_error(decoded.error().message);
            }
            try {
                detail::validate_instruction(*decoded, address);
            } catch (const ghidra::LowlevelError& error) {
                record_provider_contract_failure("provider_instruction_invalid",
                                                 "Instruction provider returned invalid p-code", address);
                throw std::runtime_error(error.explain);
            }
            if (address >= range_end || decoded->length > range_end - address) {
                record_provider_contract_failure("provider_instruction_out_of_range",
                                                 "Decoded instruction exceeds its body range", address);
                throw std::runtime_error("Provider returned an instruction outside the function range");
            }
            return *decoded;
        };

        std::vector<Instruction> instructions;
        if (!body.instruction_starts.empty()) {
            std::uint64_t previous_instruction_end{};
            for (std::size_t index = 0; index < body.instruction_starts.size(); ++index) {
                const auto address = body.instruction_starts[index];
                if ((index > 0U && address <= body.instruction_starts[index - 1U]) ||
                    (index > 0U && address < previous_instruction_end))
                    throw std::invalid_argument("FunctionDescription instruction starts overlap or are unordered");
                const auto range = std::ranges::find_if(body_ranges, [&](const auto& candidate) {
                    return candidate.start <= address && address < candidate.end_exclusive;
                });
                if (range == body_ranges.end())
                    throw std::invalid_argument("FunctionDescription instruction start is outside its body ranges");
                auto decoded = decode_at(address, range->end_exclusive);
                previous_instruction_end = address + decoded.length;
                instructions.push_back(std::move(decoded));
            }
        } else {
            // Compatibility descriptions retain sequential decoding but never scan across an explicit body gap.
            for (const auto& range : body_ranges)
                for (std::uint64_t address = range.start; address < range.end_exclusive;) {
                    auto decoded = decode_at(address, range.end_exclusive);
                    address += decoded.length;
                    instructions.push_back(std::move(decoded));
                }
        }
        std::uint64_t decoded_pcode_operation_count{};
        std::uint64_t decoded_instruction_byte_count{};
        for (const Instruction& instruction : instructions) {
            decoded_pcode_operation_count += instruction.pcode.size();
            decoded_instruction_byte_count += instruction.length;
        }
        std::uint64_t captured_body_bytes{};
        for (const auto& range : body_ranges)
            captured_body_bytes += range.end_exclusive - range.start;
        body_span.attribute("recode.decompiler.body.outer_range_byte_count",
                            static_cast<std::int64_t>(body.end - body.entry));
        body_span.attribute("recode.decompiler.body.captured_range_byte_count",
                            static_cast<std::int64_t>(captured_body_bytes));
        body_span.attribute("recode.decompiler.body.uncovered_gap_byte_count",
                            static_cast<std::int64_t>((body.end - body.entry) - captured_body_bytes));
        body_span.attribute("recode.decompiler.body.decoded_instruction_count",
                            static_cast<std::int64_t>(instructions.size()));
        body_span.attribute("recode.decompiler.body.decoded_instruction_byte_count",
                            static_cast<std::int64_t>(decoded_instruction_byte_count));
        body_span.attribute("recode.decompiler.body.decoded_provider_pcode_operation_count",
                            static_cast<std::int64_t>(decoded_pcode_operation_count));
        body_span.result("decoded");
        return instructions;
    };

    std::vector<FunctionDescription> bodies{function};
    if (state_->context.functions) {
        for (const FunctionDescription& supplied : state_->context.functions->functions()) {
            if (supplied.entry == function.entry) {
                if (supplied.end != function.end) {
                    record_provider_contract_failure("provider_root_range_conflict",
                                                     "Function provider conflicts with the root body", supplied.entry);
                    throw std::invalid_argument("FunctionProvider conflicts with the requested root body");
                }
                continue;
            }
            bodies.push_back(supplied);
        }
    }
    std::map<std::uint64_t, std::vector<Instruction>> decoded_bodies;
    {
        native_stage = "decode_bodies";
        telemetry::Span decode_span{"decompiler.decode_bodies", telemetry::current_operation_id(),
                                    telemetry::SpanKind::internal, "decompiler"};
        decode_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        try {
            for (const FunctionDescription& body : bodies) {
                if (!decoded_bodies.emplace(body.entry, decode_body(body)).second) {
                    record_provider_contract_failure("duplicate_provider_body",
                                                     "Function provider returned duplicate body entries", body.entry);
                    throw std::invalid_argument("FunctionProvider returned duplicate function entries");
                }
            }
            result.raw_instructions = decoded_bodies.at(function.entry);
            std::size_t total_decoded_instructions{};
            std::size_t total_provider_pcode_operations{};
            for (const auto& [address, body] : decoded_bodies) {
                static_cast<void>(address);
                total_decoded_instructions += body.size();
                for (const Instruction& instruction : body) {
                    total_provider_pcode_operations += instruction.pcode.size();
                }
            }
            decode_span.attribute("recode.decompiler.body_count", static_cast<std::int64_t>(decoded_bodies.size()));
            decode_span.attribute("recode.decompiler.instruction_count",
                                  static_cast<std::int64_t>(total_decoded_instructions));
            decompile_span.attribute("recode.decompiler.raw_instruction_count",
                                     static_cast<std::int64_t>(result.raw_instructions.size()));
            decode_span.attribute("recode.decompiler.provider_pcode_operation_count",
                                  static_cast<std::int64_t>(total_provider_pcode_operations));
            decode_span.result("ok");
            if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
                telemetry::log(
                    telemetry::Severity::trace, "decompiler", "Provider instruction decoding completed",
                    std::array{telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                               telemetry::Field{"recode.decompiler.body_count",
                                                static_cast<std::int64_t>(decoded_bodies.size())},
                               telemetry::Field{"recode.decompiler.instruction_count",
                                                static_cast<std::int64_t>(total_decoded_instructions)},
                               telemetry::Field{"recode.decompiler.provider_pcode_operation_count",
                                                static_cast<std::int64_t>(total_provider_pcode_operations)}});
            }
        } catch (...) {
            decode_span.fail("Provider instruction decoding failed");
            throw;
        }
    }

    ghidra::AddrSpace* code_space = state_->architecture->getDefaultCodeSpace();
    const ghidra::Address entry(code_space, function.entry);
    native_stage = "metadata_install";
    telemetry::Span metadata_span{"decompiler.metadata.install", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "decompiler"};
    annotate_function_complexity(metadata_span);
    metadata_span.attribute("recode.function.name", function.name.substr(0, 256));
    metadata_span.attribute("recode.function.address_hex", detail::hex_offset(function.entry));
    metadata_span.attribute("recode.decompiler.metadata.symbol_provider_present", state_->context.symbols != nullptr);
    metadata_span.attribute("recode.decompiler.metadata.type_provider_present", state_->context.types != nullptr);
    metadata_span.attribute("recode.decompiler.metadata.prototype_provider_present",
                            state_->context.prototypes != nullptr);
    metadata_span.attribute("recode.decompiler.metadata.flow_provider_present", state_->context.flow != nullptr);
    auto lookup_symbol = [&](std::uint64_t address) -> std::optional<SymbolDescription> {
        if (!state_->context.symbols) {
            return std::nullopt;
        }
        return state_->context.symbols->symbol_at(address);
    };
    std::vector<SymbolDescription> enumerated_symbols;
    std::size_t provider_data_symbol_count{};
    std::size_t provider_function_symbol_count{};
    if (state_->context.symbols) {
        for (const SymbolDescription& symbol : state_->context.symbols->symbols()) {
            enumerated_symbols.push_back(symbol);
            if (symbol.kind == SymbolKind::data) {
                ++provider_data_symbol_count;
            } else if (symbol.kind == SymbolKind::function) {
                ++provider_function_symbol_count;
            }
        }
    }
    if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
        telemetry::log(
            telemetry::Severity::trace, "decompiler", "Provider symbol inventory captured",
            std::array{telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                       telemetry::Field{"recode.decompiler.symbol_count",
                                        static_cast<std::int64_t>(enumerated_symbols.size())},
                       telemetry::Field{"recode.decompiler.data_symbol_count",
                                        static_cast<std::int64_t>(provider_data_symbol_count)},
                       telemetry::Field{"recode.decompiler.function_symbol_count",
                                        static_cast<std::int64_t>(provider_function_symbol_count)}});
    }
    const auto find_enumerated_symbol = [&](std::uint64_t address, SymbolKind kind) -> const SymbolDescription* {
        const auto found =
            std::find_if(enumerated_symbols.begin(), enumerated_symbols.end(), [&](const SymbolDescription& candidate) {
                return candidate.address == address && candidate.kind == kind;
            });
        return found == enumerated_symbols.end() ? nullptr : &*found;
    };
    std::uint64_t data_symbol_installed_count{};
    std::uint64_t data_symbol_aliased_count{};
    std::uint64_t data_symbol_collision_renamed_count{};
    std::uint64_t data_symbol_rejected_count{};
    std::uint64_t function_symbol_installed_count{};
    std::uint64_t function_symbol_reused_count{};
    std::uint64_t function_symbol_synthesized_external_count{};
    std::uint64_t function_symbol_collision_renamed_count{};
    std::uint64_t function_symbol_rejected_count{};
    std::map<std::pair<std::string, std::uint64_t>, std::uint32_t> observed_data_access_sizes;
    const auto record_data_access_size = [&](std::string_view space, std::uint64_t address, std::uint32_t size) {
        if (size == 0U)
            return;
        auto& observed = observed_data_access_sizes[{std::string{space}, address}];
        observed = std::max(observed, size);
    };
    for (const auto& [body_entry, body] : decoded_bodies) {
        static_cast<void>(body_entry);
        for (const Instruction& instruction : body) {
            for (const PcodeOperation& operation : instruction.pcode) {
                // Persisted simplified P-code can expose exact RAM varnodes directly, unlike raw LOAD/STORE.
                if (operation.output)
                    record_data_access_size(operation.output->space.name(), operation.output->offset,
                                            operation.output->size);
                for (const Storage& input : operation.inputs)
                    record_data_access_size(input.space.name(), input.offset, input.size);

                // Raw fixed-address memory operations carry a constant pointer and a separate space selector.
                if (!operation.memory_space || operation.inputs.empty() ||
                    operation.inputs.front().space.name() != "const")
                    continue;
                if (operation.opcode == PcodeOpcode::load && operation.output) {
                    record_data_access_size(operation.memory_space->name(), operation.inputs.front().offset,
                                            operation.output->size);
                } else if (operation.opcode == PcodeOpcode::store && operation.inputs.size() >= 2U) {
                    record_data_access_size(operation.memory_space->name(), operation.inputs.front().offset,
                                            operation.inputs.back().size);
                }
            }
        }
    }
    auto add_function_symbol = [&](std::uint64_t address, const std::string& name, const std::string& namespace_name) {
        if (ghidra::Funcdata* existing = state_->architecture->symboltab->getGlobalScope()->queryFunction(
                ghidra::Address(code_space, address))) {
            // Native flow may create a fallback function shell before the
            // provider symbol inventory is applied.  Preserve the shell's
            // analysis state but replace its generated name with the
            // provider-owned symbol, matching the original external-symbol
            // resolution contract used by the decompiler datatests.
            if (!name.empty() && existing->getSymbol()->getName() != name) {
                existing->getSymbol()->setProviderInfo(name, existing->getSymbol()->getType());
            }
            ++function_symbol_reused_count;
            return existing->getSymbol();
        }
        ghidra::Scope* scope = state_->architecture->symboltab->getGlobalScope();
        std::string basename = name;
        if (!namespace_name.empty()) {
            scope = state_->architecture->symboltab->findCreateScopeFromSymbolName(namespace_name + "::" + name,
                                                                                   basename, scope);
        }
        ghidra::FunctionSymbol* created = scope->addFunction(ghidra::Address(code_space, address), basename);
        if (created == nullptr) {
            ++function_symbol_rejected_count;
            metadata_span.attribute("recode.decompiler.metadata.function_symbol_rejected_count",
                                    static_cast<std::int64_t>(function_symbol_rejected_count));
            metadata_span.fail("Native symbol database rejected a provider function symbol");
            throw std::runtime_error("Native symbol database rejected provider function symbol: " + name);
        }
        ++function_symbol_installed_count;
        if (created->getName() != basename)
            ++function_symbol_collision_renamed_count;
        if (!name.empty() && created->getName() != name) {
            // Native symbols normalize names containing C++ scopes; retain the
            // provider spelling so direct and indirect calls print identically.
            created->setProviderInfo(name, created->getType());
        }
        if (!namespace_name.empty()) {
            // Match `database_ghidra.cc`, `ScopeGhidraNamespace::addMapInternal`:
            // namespace-owned function mappings participate in address lookup.
            state_->architecture->symboltab->addRange(scope, code_space, address, address);
        }
        return created;
    };
    std::map<std::uint64_t, ghidra::Symbol*> provider_data_symbols;
    const auto add_data_symbol = [&](const SymbolDescription& symbol) {
        if (symbol.kind != SymbolKind::data) {
            return;
        }
        if (symbol.name.empty()) {
            throw std::invalid_argument("Provider data symbol has an empty name");
        }
        // Scope::addSymbol maps the object in the scope that owns its name.
        // Use the provider-selected space, falling back to the resolved native
        // data space when older metadata omitted a name.
        // Original namespace and mapping behavior: `database.cc`,
        // `Database::findCreateScopeFromSymbolName` and `Scope::addSymbol`.
        ghidra::AddrSpace* data_space = symbol.space.empty() ? state_->architecture->getDefaultDataSpace()
                                                             : state_->architecture->getSpaceByName(symbol.space);
        if (data_space == nullptr) {
            throw std::runtime_error("Provider data symbol references an unknown space: " + symbol.space);
        }
        ghidra::Datatype* type = nullptr;
        if (!symbol.type_name.empty()) {
            type = detail::resolve_provider_type(state_->context, state_->architecture->types, symbol.type_name,
                                                 state_->type_cache, state_->description.pointer_size,
                                                 &state_->type_declarations);
        } else {
            if (symbol.size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
                throw std::invalid_argument("Provider data symbol has an invalid size: " + symbol.name);
            }
            const ghidra::int4 size = static_cast<ghidra::int4>(symbol.size == 0 ? 1 : symbol.size);
            type = state_->architecture->types->getBase(size, ghidra::TYPE_UNKNOWN);
        }
        if (type == nullptr || type->getSize() <= 0 ||
            (symbol.size != 0 && type->getSize() != static_cast<ghidra::int4>(symbol.size))) {
            throw std::invalid_argument("Provider data symbol size does not match its type: " + symbol.name);
        }
        if (symbol.address > data_space->getHighest() ||
            static_cast<std::uint64_t>(type->getSize()) - 1U > data_space->getHighest() - symbol.address) {
            throw std::invalid_argument("Provider data symbol exceeds its address space: " + symbol.name);
        }
        ghidra::Scope* scope = state_->architecture->symboltab->getGlobalScope();
        std::string basename = symbol.name;
        if (!symbol.namespace_name.empty()) {
            scope = state_->architecture->symboltab->findCreateScopeFromSymbolName(
                symbol.namespace_name + "::" + symbol.name, basename, scope);
        }
        const std::uint64_t identity = symbol.alias_identity != 0 ? symbol.alias_identity : symbol.identity;
        ghidra::MapEntry* mapping = nullptr;
        const auto existing_identity = provider_data_symbols.find(identity);
        if (identity != 0 && existing_identity != provider_data_symbols.end()) {
            ++data_symbol_aliased_count;
            mapping = scope->addMapPoint(existing_identity->second, ghidra::Address(data_space, symbol.address),
                                         ghidra::Address());
        } else {
            mapping = scope->addSymbol(basename, type, ghidra::Address(data_space, symbol.address), ghidra::Address());
            if (mapping != nullptr)
                ++data_symbol_installed_count;
            if (mapping != nullptr && identity != 0) {
                provider_data_symbols.emplace(identity, mapping->getSymbol());
            }
        }
        if (mapping == nullptr) {
            throw std::runtime_error("Native symbol database rejected provider data symbol: " + symbol.name);
        }
        if (!symbol.namespace_name.empty()) {
            // Native Ghidra's `ScopeGhidraNamespace::addMapInternal` adds the
            // mapped range to a namespace so address-based symbol resolution
            // can discover it without flattening the qualified name.
            state_->architecture->symboltab->addRange(
                scope, data_space, symbol.address, symbol.address + static_cast<std::uint64_t>(type->getSize()) - 1U);
        }
        ghidra::Symbol* native_symbol = mapping->getSymbol();
        if (native_symbol->getName() != basename)
            ++data_symbol_collision_renamed_count;
        // Read-only float data needs a locked scalar type so constant propagation can turn its bytes into an
        // IEEE value; other identity-free symbols must remain unlocked to preserve native union and volatile-load
        // analysis. Stable provider identities continue to lock their declared type as before.
        if (identity != 0 || (symbol.read_only && type->getMetatype() == ghidra::TYPE_FLOAT))
            native_symbol->setProviderInfo(native_symbol->getName(), type, identity);
        else
            // Provider names are authoritative even when their types are intentionally unknown; lock only the
            // spelling so later global recovery cannot replace a PDB or user name with a generated DAT label.
            scope->setAttribute(native_symbol, ghidra::Varnode::namelock);
        if (symbol.read_only) {
            scope->setAttribute(native_symbol, ghidra::Varnode::readonly);
        }
        if (symbol.display_format != DisplayFormat::none) {
            scope->setDisplayFormat(native_symbol, detail::native_display_format(symbol.display_format));
        }
    };
    for (const SymbolDescription& symbol : enumerated_symbols) {
        try {
            SymbolDescription materialized = symbol;
            if (materialized.kind == SymbolKind::data && materialized.size == 0U) {
                const ghidra::AddrSpace* default_data_space = state_->architecture->getDefaultDataSpace();
                const std::string symbol_space =
                    materialized.space.empty() ? default_data_space->getName() : materialized.space;
                const auto inferred_size = observed_data_access_sizes.find({symbol_space, materialized.address});
                if (inferred_size != observed_data_access_sizes.end()) {
                    // Untyped exports need the accessed width so native global mapping does not create overlapping
                    // underscore-prefixed symbols; explicit provider extents remain untouched.
                    materialized.size = inferred_size->second;
                }
            }
            add_data_symbol(materialized);
        } catch (...) {
            ++data_symbol_rejected_count;
            metadata_span.attribute("recode.decompiler.metadata.data_symbol_rejected_count",
                                    static_cast<std::int64_t>(data_symbol_rejected_count));
            metadata_span.fail("Provider data symbol could not be installed into the native symbol database");
            throw;
        }
    }
    std::map<std::uint64_t, ghidra::FunctionSymbol*> native_functions;
    // The original Architecture symbol-loading path installs every function
    // returned by LoadImage::getNextSymbol before flow recovery. Do the same
    // for the provider inventory, including functions not reached by the root
    // body; see `architecture.cc`, `Architecture::readLoaderSymbols` and
    // `database.cc`, `Scope::addFunction`.
    for (const SymbolDescription& symbol : enumerated_symbols) {
        if (symbol.kind != SymbolKind::function) {
            continue;
        }
        const std::uint64_t address = symbol.address;
        const std::string function_name = symbol.name.empty() ? "FUN_" + std::to_string(address) : symbol.name;
        native_functions[address] = add_function_symbol(address, function_name, symbol.namespace_name);
    }
    auto install_external_function = [&](std::uint64_t address, const std::string& fallback_name) {
        std::string external_name = fallback_name;
        std::string external_namespace;
        const SymbolDescription* enumerated = find_enumerated_symbol(address, SymbolKind::function);
        if (enumerated != nullptr && !enumerated->name.empty()) {
            external_name = enumerated->name;
            external_namespace = enumerated->namespace_name;
        } else if (const std::optional<SymbolDescription> symbol = lookup_symbol(address);
                   symbol && symbol->kind == SymbolKind::function && !symbol->name.empty()) {
            external_name = symbol->name;
            external_namespace = symbol->namespace_name;
        } else {
            ++function_symbol_synthesized_external_count;
        }
        ghidra::FunctionSymbol* external_symbol = add_function_symbol(address, external_name, external_namespace);
        native_functions[address] = external_symbol;
        return external_symbol;
    };
    for (const auto& [address, body] : decoded_bodies) {
        const FunctionDescription* supplied = nullptr;
        for (const FunctionDescription& candidate : bodies) {
            if (candidate.entry == address) {
                supplied = &candidate;
                break;
            }
        }
        std::string name = supplied == nullptr ? "FUN_" + std::to_string(address) : supplied->name;
        std::string namespace_name;
        if (const SymbolDescription* enumerated = find_enumerated_symbol(address, SymbolKind::function);
            enumerated != nullptr) {
            name = enumerated->name.empty() ? name : enumerated->name;
            namespace_name = enumerated->namespace_name;
        } else if (const std::optional<SymbolDescription> symbol = lookup_symbol(address);
                   symbol && symbol->kind == SymbolKind::function) {
            name = symbol->name.empty() ? name : symbol->name;
            namespace_name = symbol->namespace_name;
        }
        native_functions[address] = add_function_symbol(address, name, namespace_name);
    }
    for (const auto& [address, body] : decoded_bodies) {
        for (const Instruction& instruction : body) {
            for (const PcodeOperation& operation : instruction.pcode) {
                if ((detail::opcode_value(operation.opcode) != static_cast<std::uint32_t>(ghidra::CPUI_CALL) &&
                     detail::opcode_value(operation.opcode) != static_cast<std::uint32_t>(ghidra::CPUI_CALLIND)) ||
                    operation.inputs.empty()) {
                    continue;
                }
                if (detail::opcode_value(operation.opcode) == static_cast<std::uint32_t>(ghidra::CPUI_CALLIND) &&
                    operation.inputs.front().space.name() != "const" &&
                    operation.inputs.front().space.name() != state_->description.code_space) {
                    continue;
                }
                const std::uint64_t target = operation.inputs.front().offset;
                if (native_functions.find(target) == native_functions.end()) {
                    install_external_function(target, "FUN_" + std::to_string(target));
                }
            }
        }
    }
    for (const FunctionDescription& body : bodies) {
        if (!state_->context.flow) {
            continue;
        }
        const std::optional<FlowDescription> flow = state_->context.flow->flow_at(body.entry);
        if (!flow) {
            continue;
        }
        for (const IndirectCallTargetDescription& target : flow->indirect_call_targets) {
            if (native_functions.find(target.target_address) == native_functions.end()) {
                install_external_function(target.target_address, "FUN_" + std::to_string(target.target_address));
            }
        }
    }
    std::size_t applied_prototype_count{};
    std::size_t applied_flow_count{};
    detail::ProviderFlowOverrideCounts applied_flow_overrides;
    std::optional<PrototypeDescription> root_provider_prototype;
    for (const auto& [address, symbol] : native_functions) {
        ghidra::Funcdata* native_data = symbol->getFunction();
        std::string native_name = symbol->getName();
        if (state_->context.prototypes) {
            const std::optional<PrototypeDescription> prototype = state_->context.prototypes->prototype_at(address);
            if (prototype) {
                // Cache refresh is rooted in the analyzed function's own ABI; callee prototypes cannot define its token.
                if (address == function.entry)
                    root_provider_prototype = *prototype;
                detail::apply_provider_prototype(state_->architecture.get(), native_data, native_name, *prototype,
                                                 state_->context, state_->description.pointer_size, state_->type_cache,
                                                 &state_->type_declarations);
                ++applied_prototype_count;
            }
        }
        if (state_->context.flow) {
            const std::optional<FlowDescription> flow = state_->context.flow->flow_at(address);
            if (flow) {
                const detail::ProviderFlowOverrideCounts counts =
                    detail::apply_flow_description(state_->architecture.get(), native_data, *flow);
                applied_flow_overrides.indirect_call_target_count += counts.indirect_call_target_count;
                applied_flow_overrides.jump_table_count += counts.jump_table_count;
                applied_flow_overrides.jump_table_case_count += counts.jump_table_case_count;
                applied_flow_overrides.flow_override_count += counts.flow_override_count;
                applied_flow_overrides.destination_override_count += counts.destination_override_count;
                applied_flow_overrides.force_goto_count += counts.force_goto_count;
                ++applied_flow_count;
            }
        }
    }
    metadata_span.attribute("recode.decompiler.metadata.symbol_count",
                            static_cast<std::int64_t>(enumerated_symbols.size()));
    metadata_span.attribute("recode.decompiler.metadata.data_symbol_count",
                            static_cast<std::int64_t>(provider_data_symbol_count));
    metadata_span.attribute("recode.decompiler.metadata.function_symbol_count",
                            static_cast<std::int64_t>(provider_function_symbol_count));
    metadata_span.attribute("recode.decompiler.metadata.native_data_symbol_count",
                            static_cast<std::int64_t>(provider_data_symbols.size()));
    metadata_span.attribute("recode.decompiler.metadata.data_symbol_installed_count",
                            static_cast<std::int64_t>(data_symbol_installed_count));
    metadata_span.attribute("recode.decompiler.metadata.data_symbol_aliased_count",
                            static_cast<std::int64_t>(data_symbol_aliased_count));
    metadata_span.attribute("recode.decompiler.metadata.data_symbol_collision_renamed_count",
                            static_cast<std::int64_t>(data_symbol_collision_renamed_count));
    metadata_span.attribute("recode.decompiler.metadata.data_symbol_rejected_count",
                            static_cast<std::int64_t>(data_symbol_rejected_count));
    metadata_span.attribute("recode.decompiler.metadata.native_function_count",
                            static_cast<std::int64_t>(native_functions.size()));
    metadata_span.attribute("recode.decompiler.metadata.function_symbol_installed_count",
                            static_cast<std::int64_t>(function_symbol_installed_count));
    metadata_span.attribute("recode.decompiler.metadata.function_symbol_reused_count",
                            static_cast<std::int64_t>(function_symbol_reused_count));
    metadata_span.attribute("recode.decompiler.metadata.function_symbol_synthesized_external_count",
                            static_cast<std::int64_t>(function_symbol_synthesized_external_count));
    metadata_span.attribute("recode.decompiler.metadata.function_symbol_collision_renamed_count",
                            static_cast<std::int64_t>(function_symbol_collision_renamed_count));
    metadata_span.attribute("recode.decompiler.metadata.function_symbol_rejected_count",
                            static_cast<std::int64_t>(function_symbol_rejected_count));
    metadata_span.attribute("recode.decompiler.metadata.provider_prototype_count",
                            static_cast<std::int64_t>(applied_prototype_count));
    metadata_span.attribute("recode.decompiler.metadata.flow_metadata_function_count",
                            static_cast<std::int64_t>(applied_flow_count));
    metadata_span.attribute("recode.decompiler.metadata.type_cache_count",
                            static_cast<std::int64_t>(state_->type_cache.size()));
    metadata_span.attribute("recode.decompiler.metadata.type_declaration_count",
                            static_cast<std::int64_t>(state_->type_declarations.size()));
    metadata_span.attribute("recode.decompiler.metadata.indirect_call_target_override_count",
                            static_cast<std::int64_t>(applied_flow_overrides.indirect_call_target_count));
    metadata_span.attribute("recode.decompiler.metadata.jump_table_override_count",
                            static_cast<std::int64_t>(applied_flow_overrides.jump_table_count));
    metadata_span.attribute("recode.decompiler.metadata.jump_table_case_count",
                            static_cast<std::int64_t>(applied_flow_overrides.jump_table_case_count));
    metadata_span.attribute("recode.decompiler.metadata.flow_override_count",
                            static_cast<std::int64_t>(applied_flow_overrides.flow_override_count));
    metadata_span.attribute("recode.decompiler.metadata.destination_override_count",
                            static_cast<std::int64_t>(applied_flow_overrides.destination_override_count));
    metadata_span.attribute("recode.decompiler.metadata.force_goto_count",
                            static_cast<std::int64_t>(applied_flow_overrides.force_goto_count));
    metadata_span.attribute("recode.decompiler.metadata.type_accept_count",
                            static_cast<std::int64_t>(state_->type_cache.size()));
    metadata_span.result("installed");
    if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
        telemetry::log(
            telemetry::Severity::trace, "decompiler", "Provider symbols, prototypes, and flow metadata installed",
            std::array{telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                       telemetry::Field{"recode.decompiler.native_function_count",
                                        static_cast<std::int64_t>(native_functions.size())},
                       telemetry::Field{"recode.decompiler.native_data_symbol_count",
                                        static_cast<std::int64_t>(provider_data_symbols.size())},
                       telemetry::Field{"recode.decompiler.prototype_count",
                                        static_cast<std::int64_t>(applied_prototype_count)},
                       telemetry::Field{"recode.decompiler.flow_metadata_count",
                                        static_cast<std::int64_t>(applied_flow_count)}});
    }
    ghidra::FunctionSymbol* symbol = native_functions.at(function.entry);
    ghidra::Funcdata* data = symbol->getFunction();
    const std::string function_name = symbol->getName();
    /// Retains only a successfully analyzed root graph; the opaque token prevents reuse outside this Architecture.
    const auto attach_high_pcode_cache = [&] {
        if (result.high_pcode.empty() || !root_provider_prototype)
            return;
        if (state_->next_high_pcode_cache_id == 0U)
            throw std::overflow_error("High P-Code cache token space is exhausted");
        const std::uint64_t cache_id = state_->next_high_pcode_cache_id++;
        auto cache_token = std::shared_ptr<const HighPcodeCache>(
            new HighPcodeCache{state_->high_pcode_cache_owner, cache_id, function, result.high_pcode});
        state_->high_pcode_cache_entries.insert_or_assign(
            cache_id, State::CachedHighPcode{data, root_provider_prototype, cache_token});
        result.high_pcode_cache = std::move(cache_token);
    };
    const auto follow_body = [&](ghidra::Funcdata& body_data, const FunctionDescription& body) {
        if (body.body_ranges.empty()) {
            body_data.followFlow(ghidra::Address(code_space, body.entry), ghidra::Address(code_space, body.end));
            return;
        }
        // Start at the declared entry even when an auxiliary tail-dispatch block sorts before it; exact ranges still
        // permit reachable cross-region flow while preventing the lower-address block from becoming a false entry.
        ghidra::vector<ghidra::FlowRange> native_ranges;
        native_ranges.reserve(body.body_ranges.size());
        for (const auto& range : body.body_ranges)
            native_ranges.push_back(ghidra::FlowRange{ghidra::Address(code_space, range.start),
                                                       ghidra::Address(code_space, range.end_exclusive)});
        body_data.followFlow(ghidra::Address(code_space, body.entry), native_ranges.back().end_exclusive, native_ranges);
    };

    {
        native_stage = "flow_recovery";
        telemetry::Span flow_span{"decompiler.flow_recovery", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "decompiler"};
        flow_span.attribute("recode.function.name", function_name.substr(0, 256));
        flow_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        try {
            if (state_->context.comments) {
                for (const Instruction& instruction : result.raw_instructions) {
                    const std::optional<std::string> comment =
                        state_->context.comments->comment_at(instruction.address);
                    if (comment) {
                        state_->architecture->commentdb->addComment(
                            ghidra::Comment::user1, entry, ghidra::Address(code_space, instruction.address), *comment);
                    }
                }
            }
            for (const FunctionDescription& body : bodies) {
                if (body.entry == function.entry) {
                    continue;
                }
                follow_body(*native_functions.at(body.entry)->getFunction(), body);
            }
            follow_body(*data, function);
            // Keep native jump-table destinations structured so analyzer callers can repair omitted case blocks
            // without parsing rendered C or guessing targets from instruction shapes.
            for (ghidra::int4 table_index = 0; table_index < data->numJumpTables(); ++table_index) {
                ghidra::JumpTable* table = data->getJumpTable(table_index);
                if (table == nullptr || !table->isRecovered() || table->numEntries() <= 0)
                    continue;
                RecoveredJumpTableDescription recovered;
                recovered.branch_address = table->getOpAddress().getOffset();
                recovered.target_addresses.reserve(static_cast<std::size_t>(table->numEntries()));
                for (ghidra::int4 target_index = 0; target_index < table->numEntries(); ++target_index)
                    recovered.target_addresses.push_back(table->getAddressByIndex(target_index).getOffset());
                std::ranges::sort(recovered.target_addresses);
                recovered.target_addresses.erase(
                    std::unique(recovered.target_addresses.begin(), recovered.target_addresses.end()),
                    recovered.target_addresses.end());
                if (!recovered.target_addresses.empty())
                    result.recovered_jump_tables.push_back(std::move(recovered));
            }
            flow_span.attribute("recode.decompiler.body_count", static_cast<std::int64_t>(bodies.size()));
            flow_span.attribute("recode.decompiler.instruction_count",
                                static_cast<std::int64_t>(result.raw_instructions.size()));
            flow_span.result("ok");
        } catch (...) {
            flow_span.fail("Native flow recovery failed");
            throw;
        }
    }

    if (state_->context.variables) {
        for (const VariableDescription& variable : state_->context.variables->variables_at(function.entry)) {
            ghidra::AddrSpace* variable_space = state_->architecture->getSpaceByName(variable.storage.space.name());
            if (variable_space == nullptr) {
                throw std::runtime_error("Variable references an unknown storage space: " +
                                         variable.storage.space.name());
            }
            ghidra::Address variable_address(variable_space, variable.storage.offset);
            ghidra::Datatype* variable_type = detail::resolve_provider_type(
                state_->context, state_->architecture->types, variable.type_name, state_->type_cache,
                state_->description.pointer_size, &state_->type_declarations);
            data->getScopeLocal()->addTypeRecommendation(variable_address, variable_type);
            data->getScopeLocal()->addNameRecommendation(variable_address, entry, variable_type->getSize(),
                                                         variable.name);
        }
        data->getScopeLocal()->applyTypeRecommendations();
    }

    {
        native_stage = "raw_pcode_capture";
        std::ostringstream raw;
        telemetry::Span raw_pcode_span{"decompiler.raw_pcode.capture", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "decompiler"};
        annotate_function_complexity(raw_pcode_span);
        raw_pcode_span.attribute("recode.function.name", function_name.substr(0, 256));
        raw_pcode_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        raw_pcode_span.attribute("recode.decompiler.instruction_count",
                                 static_cast<std::int64_t>(result.raw_instructions.size()));
        try {
            data->printRaw(raw);
            result.raw_pcode = raw.str();
            raw_pcode_span.attribute("recode.decompiler.raw_pcode_bytes",
                                     static_cast<std::int64_t>(result.raw_pcode.size()));
            detail::trace_stage_snapshot("low_pcode", result.raw_pcode, function);
            raw_pcode_span.result("ok");
        } catch (...) {
            raw_pcode_span.fail("Low P-code snapshot generation failed");
            throw;
        }
    }

    ghidra::Action* action = state_->architecture->allacts.getCurrent();
    std::string previous_action;
    if (function.generate_signature) {
        native_stage = "signature_normalization";
        telemetry::Span signature_span{"decompiler.signature.normalize", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "decompiler"};
        annotate_function_complexity(signature_span);
        // Ported from Ghidra/Features/Decompiler/src/decompile/cpp/signature_ghidra.cc:
        // SignaturesAt runs only normalize before GraphSigManager. Capture the
        // BSim result at that boundary, then restore the caller's action and
        // finish the ordinary decompiler pipeline for the other artifacts.
        signature_span.attribute("recode.function.name", function_name.substr(0, 256));
        signature_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        signature_span.attribute("recode.decompiler.instruction_count",
                                 static_cast<std::int64_t>(result.raw_instructions.size()));
        previous_action = state_->architecture->allacts.getCurrentName();
        ghidra::Action* normalize = state_->architecture->allacts.setCurrent("normalize");
        if (normalize == nullptr) {
            signature_span.fail("Normalize action is unavailable for signature generation");
            throw ghidra::LowlevelError("Unable to select the normalize action for signature generation");
        }
        try {
            normalize->reset(*data);
            const ghidra::int4 normalize_changes = normalize->perform(*data);
            signature_span.attribute("recode.decompiler.signature_normalize_change_count",
                                     static_cast<std::int64_t>(normalize_changes));
            if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
                try {
                    std::ostringstream normalized_high_pcode;
                    data->printVarnodeTree(normalized_high_pcode);
                    detail::trace_stage_snapshot("signature_normalized_high_pcode", normalized_high_pcode.str(),
                                                 function);
                } catch (...) {
                    telemetry::log(telemetry::Severity::warning, "decompiler",
                                   "Signature-stage p-code snapshot could not be constructed");
                }
            }
            ghidra::SigManager::setSettings(function.signature_settings);
            ghidra::GraphSigManager signature_manager;
            signature_manager.setMaxIteration(function.signature_max_iterations);
            signature_manager.setMaxBlockIteration(function.signature_max_block_iterations);
            signature_manager.setMaxVarnode(static_cast<ghidra::int4>(function.signature_max_varnodes));
            signature_manager.setCurrentFunction(data);
            signature_manager.generate();
            signature_manager.getSignatureVector(result.signature_features);
            result.signature_overall_hash = signature_manager.getOverallHash();
            result.signature_has_unimplemented = data->hasUnimplemented();
            result.signature_has_bad_data = data->hasBadData();
            for (ghidra::uint4 index = 0; index < data->numCalls(); ++index) {
                const ghidra::Address& call_address = data->getCallSpecs(index)->getEntryAddress();
                if (!call_address.isInvalid())
                    result.signature_call_addresses.push_back(call_address.getOffset());
            }
            signature_span.attribute("recode.decompiler.signature_feature_count",
                                     static_cast<std::int64_t>(result.signature_features.size()));
            signature_span.attribute("recode.decompiler.signature_call_count",
                                     static_cast<std::int64_t>(result.signature_call_addresses.size()));
            signature_span.attribute("recode.decompiler.signature_has_unimplemented",
                                     result.signature_has_unimplemented);
            signature_span.attribute("recode.decompiler.signature_has_bad_data", result.signature_has_bad_data);
            if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
                telemetry::log(
                    telemetry::Severity::trace, "decompiler", "Signature features generated",
                    std::array{
                        telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                        telemetry::Field{"recode.decompiler.signature.feature_count",
                                         static_cast<std::int64_t>(result.signature_features.size())},
                        telemetry::Field{"recode.decompiler.signature.overall_hash",
                                         std::to_string(result.signature_overall_hash)},
                        telemetry::Field{"recode.decompiler.signature.call_count",
                                         static_cast<std::int64_t>(result.signature_call_addresses.size())},
                        telemetry::Field{"recode.decompiler.signature.has_unimplemented",
                                         result.signature_has_unimplemented},
                        telemetry::Field{"recode.decompiler.signature.has_bad_data", result.signature_has_bad_data}});
            }
            signature_span.result("ok");
        } catch (...) {
            signature_span.fail("Signature normalization failed");
            state_->architecture->allacts.setCurrent(previous_action);
            throw;
        }
        state_->architecture->allacts.setCurrent(previous_action);
        // Normalize marks the Funcdata as processed. Rebuild the root graph so
        // the normal decompiler action can still produce C output without
        // contaminating the already-captured signature snapshot.
        data->clear();
        follow_body(*data, function);
    }
    if (action != nullptr) {
    native_stage = "native_action_pipeline";
    telemetry::Span action_span{"decompiler.native_action_pipeline", telemetry::current_operation_id(),
                                    telemetry::SpanKind::internal, "decompiler"};
    annotate_function_complexity(action_span);
        action_span.attribute("recode.function.name", function_name.substr(0, 256));
        action_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        action_span.attribute("recode.decompiler.instruction_count",
                              static_cast<std::int64_t>(result.raw_instructions.size()));
        action_span.attribute("recode.decompiler.action.name", action->getName());
        try {
            action->reset(*data);
            const ghidra::int4 action_changes = action->perform(*data);
            action_span.attribute("recode.decompiler.action.change_count", static_cast<std::int64_t>(action_changes));
            action_span.attribute("recode.decompiler.action.apply_count",
                                  static_cast<std::int64_t>(action->getNumApply()));
            action_span.attribute("recode.decompiler.action.test_count",
                                  static_cast<std::int64_t>(action->getNumTests()));
            const auto action_applies = action->getNumApply();
            const auto action_changes_positive = std::max<ghidra::int4>(0, action_changes);
            action_span.attribute("recode.decompiler.action.test_to_change_ratio",
                                  action_changes_positive == 0
                                      ? 0.0
                                      : static_cast<double>(action->getNumTests()) /
                                            static_cast<double>(action_changes_positive));
            action_span.attribute("recode.decompiler.action.apply_amplification",
                                  action_changes_positive == 0
                                      ? 0.0
                                      : static_cast<double>(action_applies) /
                                            static_cast<double>(action_changes_positive));
            if (action_changes < 0) {
                action_span.fail("Native action pipeline stopped before completion");
            } else {
                if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
                    telemetry::log(telemetry::Severity::trace, "decompiler", "Native action pipeline completed",
                                   std::array{telemetry::Field{"recode.function.name", function_name.substr(0, 256)},
                                              telemetry::Field{"recode.function.address",
                                                               static_cast<std::int64_t>(function.entry)},
                                              telemetry::Field{"recode.decompiler.action.name", action->getName()},
                                              telemetry::Field{"recode.decompiler.action.change_count",
                                                               static_cast<std::int64_t>(action_changes)},
                                              telemetry::Field{"recode.decompiler.action.apply_count",
                                                               static_cast<std::int64_t>(action->getNumApply())},
                                              telemetry::Field{"recode.decompiler.action.test_count",
                                                               static_cast<std::int64_t>(action->getNumTests())}});
                }
                action_span.result("ok");
            }
        } catch (...) {
            action_span.fail("Native action pipeline failed");
            throw;
        }
    }
    // Preserve the prototype model and parameter decisions made by the native engine. The C printer suppresses a
    // default convention token, so rendered text alone cannot report the x86-64 Windows model chosen here.
    const ghidra::FuncProto& recovered_native_prototype = data->getFuncProto();
    result.recovered_prototype.calling_convention = recovered_native_prototype.getModelName();
    if (result.recovered_prototype.calling_convention == "default" &&
        !state_->description.default_calling_convention.empty()) {
        // The C printer and generic model retain `default`; export the architecture's ABI name for analyzers.
        result.recovered_prototype.calling_convention = state_->description.default_calling_convention;
    }
    result.recovered_prototype.variadic = recovered_native_prototype.isDotdotdot();
    const auto capture_storage = [](const ghidra::ProtoParameter* parameter) -> std::optional<Storage> {
        if (parameter == nullptr || parameter->getType() == nullptr || parameter->getSize() <= 0) {
            return std::nullopt;
        }
        const ghidra::Address address = parameter->getAddress();
        if (address.isInvalid() || address.getSpace() == nullptr ||
            address.getSpace()->getType() == ghidra::IPTR_JOIN) {
            // Joined locations cannot be encoded as one Storage record; callers can retain existing piece metadata.
            return std::nullopt;
        }
        return Storage{address.getSpace()->getName(), address.getOffset(),
                       static_cast<std::uint32_t>(parameter->getSize())};
    };
    if (const ghidra::ProtoParameter* output = recovered_native_prototype.getOutput();
        output != nullptr && output->getType() != nullptr) {
        result.recovered_prototype.return_type = output->getType()->getName();
    }
    if (const auto output_storage = capture_storage(recovered_native_prototype.getOutput())) {
        result.recovered_prototype.return_storage = output_storage;
    }
    const ghidra::int4 recovered_parameter_count = recovered_native_prototype.numParams();
    result.recovered_prototype.parameters.reserve(static_cast<std::size_t>(std::max(0, recovered_parameter_count)));
    for (ghidra::int4 index = 0; index < recovered_parameter_count; ++index) {
        const ghidra::ProtoParameter* parameter = recovered_native_prototype.getParam(index);
        if (parameter == nullptr || parameter->getType() == nullptr) {
            continue;
        }
        result.recovered_prototype.parameters.push_back({parameter->getName(), parameter->getType()->getName(),
                                                         capture_storage(parameter), parameter->isThisPointer(),
                                                         parameter->isHiddenReturn()});
    }
    // Ghidra's HighParamID commits input measurements from ParamIDAnalysis(fd, false), not only the final FuncProto.
    try {
        const ghidra::ParamIDAnalysis parameter_id_analysis(data, false);
        for (const ghidra::ParameterMeasureDescription& measure : parameter_id_analysis.input_measurements()) {
            if (measure.size == 0 || measure.type_name.empty()) {
                continue;
            }
            std::optional<Storage> measure_storage;
            if (!measure.space.empty()) {
                measure_storage = Storage{measure.space, measure.offset, measure.size};
            }
            result.parameter_id_inputs.push_back({{}, measure.type_name, std::move(measure_storage), false, false});
        }
    } catch (const std::exception&) {
        result.parameter_id_inputs.clear();
        try {
            telemetry::log(
                telemetry::Severity::warning, "decompiler",
                "Native parameter-measure capture was unavailable for a completed decompilation",
                std::array{telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                           telemetry::Field{"recode.error.category", "parameter_measure_standard_exception"}});
        } catch (...) {
            // Telemetry must not turn an optional measurement into a failed decompilation.
        }
    } catch (...) {
        result.parameter_id_inputs.clear();
        try {
            telemetry::log(
                telemetry::Severity::warning, "decompiler",
                "Native parameter-measure capture was unavailable for a completed decompilation",
                std::array{telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.entry)},
                           telemetry::Field{"recode.error.category", "parameter_measure_unknown_exception"}});
        } catch (...) {
            // Telemetry must not turn an optional measurement into a failed decompilation.
        }
    }
    // Install provider-owned dynamic constant formats after native action
    // analysis and before C printing. This is the same lifecycle point used by
    // the original `force varnode` and `map convert` interface commands: the
    // p-code use has a stable dynamic hash, while the printer has not yet
    // emitted the function.
    for (const ConstantFormatDescription& format : state_->context.constant_formats) {
        if (format.format == DisplayFormat::none) {
            throw std::invalid_argument("Provider constant format must select an integer representation");
        }
        if (format.size > static_cast<std::uint32_t>(std::numeric_limits<ghidra::int4>::max())) {
            throw std::invalid_argument("Provider constant format has an invalid encoded width");
        }
        const std::uint32_t native_format = detail::native_display_format(format.format);
        if (format.pcode_address > code_space->getHighest()) {
            throw std::invalid_argument("Provider constant format address exceeds the code space");
        }
        bool matched = false;
        for (auto variable = data->beginLoc(); variable != data->endLoc() && !matched; ++variable) {
            ghidra::Varnode* varnode = *variable;
            // A value can occur at the same p-code address with different
            // widths after Sleigh construction. Preserve the provider's
            // optional size discriminator before attaching a dynamic symbol.
            if ((format.size != 0 && varnode->getSize() != format.size) || !varnode->constantMatch(format.value)) {
                continue;
            }
            for (auto use = varnode->beginDescend(); use != varnode->endDescend(); ++use) {
                if ((*use)->getAddr() != ghidra::Address(code_space, format.pcode_address)) {
                    continue;
                }
                data->buildDynamicSymbol(varnode);
                ghidra::HighVariable* high = varnode->getHigh();
                ghidra::Symbol* symbol = high == nullptr ? nullptr : high->getSymbol();
                if (symbol == nullptr) {
                    throw std::runtime_error("Provider constant format could not create a dynamic symbol");
                }
                symbol->getScope()->setDisplayFormat(symbol, native_format);
                symbol->getScope()->setAttribute(symbol, ghidra::Varnode::typelock);
                matched = true;
                break;
            }
        }
        if (!matched) {
            if (format.hash == 0) {
                throw std::invalid_argument("Provider constant format does not identify a p-code use");
            }
            data->getScopeLocal()->addEquateSymbol("", native_format, format.value,
                                                   ghidra::Address(code_space, format.pcode_address), format.hash);
        }
    }
    if (state_->context.variables) {
        data->getScopeLocal()->applyTypeRecommendations();
        data->getScopeLocal()->recoverNameRecommendationsForSymbols();
        for (const VariableDescription& variable : state_->context.variables->variables_at(function.entry)) {
            ghidra::AddrSpace* variable_space = state_->architecture->getSpaceByName(variable.storage.space.name());
            if (variable_space == nullptr) {
                continue;
            }
            ghidra::Datatype* variable_type = detail::resolve_provider_type(
                state_->context, state_->architecture->types, variable.type_name, state_->type_cache,
                state_->description.pointer_size, &state_->type_declarations);
            if (ghidra::MapEntry* map = data->getScopeLocal()->findOverlap(
                    ghidra::Address(variable_space, variable.storage.offset), variable_type->getSize())) {
                map->getSymbol()->setProviderInfo(variable.name, variable_type, variable.identity);
                map->getSymbol()->setIsolated(variable.isolated);
            }
        }
    }
    if (state_->context.prototypes) {
        const std::optional<PrototypeDescription> prototype = state_->context.prototypes->prototype_at(function.entry);
        if (prototype) {
            ghidra::Datatype* return_type = detail::resolve_provider_type(
                state_->context, state_->architecture->types, prototype->return_type, state_->type_cache,
                state_->description.pointer_size, &state_->type_declarations);
            if (prototype->return_storage && data->getFuncProto().getOutput() != nullptr) {
                data->getFuncProto().getOutput()->overrideSizeLockType(return_type);
            }
        }
    }

    // Snapshot final type outcomes after provider recommendations and recovered prototype corrections have been
    // applied, so unknown and locked counts describe the values that feed output rendering.
    {
        telemetry::Span type_span{"decompiler.type_recovery.summary", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "decompiler"};
        annotate_function_complexity(type_span);
        type_span.attribute("recode.function.name", function_name.substr(0, 256));
        type_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        constexpr std::array<std::string_view, 18> metatype_labels{
            "partial_union", "partial_struct", "partial_enum", "union", "struct", "enum_int", "enum_uint",
            "array", "relative_pointer", "pointer", "float", "code", "bool", "unsigned_integer",
            "signed_integer", "unknown", "spacebase", "void"};
        std::array<std::uint64_t, metatype_labels.size()> metatype_counts{};
        std::array<std::uint64_t, 5> width_counts{};
        std::uint64_t locked_type_count{};
        std::uint64_t unlocked_concrete_type_count{};
        std::uint64_t null_type_count{};
        std::uint64_t cast_operation_count{};
        std::uint64_t pointer_arithmetic_operation_count{};
        for (auto varnode = data->beginLoc(); varnode != data->endLoc(); ++varnode) {
            const ghidra::Varnode* value = *varnode;
            const ghidra::Datatype* type = value->getType();
            if (type == nullptr) {
                ++null_type_count;
                continue;
            }
            const auto metatype_index = static_cast<std::size_t>(type->getMetatype());
            if (metatype_index < metatype_counts.size())
                ++metatype_counts[metatype_index];
            if (value->isTypeLock())
                ++locked_type_count;
            else if (type->getMetatype() != ghidra::TYPE_UNKNOWN)
                ++unlocked_concrete_type_count;
            const ghidra::int4 width = type->getSize();
            ++width_counts[width <= 1 ? 0U : width <= 2 ? 1U : width <= 4 ? 2U : width <= 8 ? 3U : 4U];
        }
        for (auto operation = data->beginOpAlive(); operation != data->endOpAlive(); ++operation) {
            cast_operation_count += (*operation)->code() == ghidra::CPUI_CAST ? 1U : 0U;
            pointer_arithmetic_operation_count +=
                ((*operation)->code() == ghidra::CPUI_PTRADD || (*operation)->code() == ghidra::CPUI_PTRSUB) ? 1U : 0U;
        }
        type_span.attribute("recode.decompiler.type.varnode_count", static_cast<std::int64_t>(data->numVarnodes()));
        type_span.attribute("recode.decompiler.type.type_locked_varnode_count",
                            static_cast<std::int64_t>(locked_type_count));
        type_span.attribute("recode.decompiler.type.unlocked_concrete_varnode_count",
                            static_cast<std::int64_t>(unlocked_concrete_type_count));
        type_span.attribute("recode.decompiler.type.unknown_fallback_count",
                            static_cast<std::int64_t>(metatype_counts[15]));
        type_span.attribute("recode.decompiler.type.null_type_count", static_cast<std::int64_t>(null_type_count));
        type_span.attribute("recode.decompiler.type.cast_operation_count",
                            static_cast<std::int64_t>(cast_operation_count));
        type_span.attribute("recode.decompiler.type.pointer_arithmetic_operation_count",
                            static_cast<std::int64_t>(pointer_arithmetic_operation_count));
        constexpr std::array<std::string_view, 5> width_labels{"le_1_byte", "2_bytes", "3_to_4_bytes", "5_to_8_bytes",
                                                               "gt_8_bytes"};
        for (std::size_t index = 0; index < metatype_counts.size(); ++index) {
            type_span.attribute("recode.decompiler.type.metatype." + std::string{metatype_labels[index]} + ".count",
                                static_cast<std::int64_t>(metatype_counts[index]));
        }
        for (std::size_t index = 0; index < width_counts.size(); ++index) {
            type_span.attribute("recode.decompiler.type.width." + std::string{width_labels[index]} + ".count",
                                static_cast<std::int64_t>(width_counts[index]));
        }
        type_span.result("summarized");
    }

    native_stage = "artifact_capture";
    {
        telemetry::Span artifact_span{"decompiler.graph_ast_provenance", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "decompiler"};
        annotate_function_complexity(artifact_span);
        artifact_span.attribute("recode.function.name", function_name.substr(0, 256));
        artifact_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        artifact_span.attribute("recode.decompiler.instruction_count",
                                static_cast<std::int64_t>(result.raw_instructions.size()));
        try {
            std::ostringstream high;
            data->printVarnodeTree(high);
            result.high_pcode = high.str();
            result.data_flow = result.high_pcode;
            detail::trace_stage_snapshot("high_pcode", result.high_pcode, function);
            std::ostringstream flow;
            data->printBlockTree(flow);
            result.control_flow = flow.str();
            detail::trace_stage_snapshot("control_flow", result.control_flow, function);
            std::ostringstream ast;
            data->printLocalRange(ast);
            result.ast = ast.str();
            detail::trace_stage_snapshot("ast", result.ast, function);
            detail::capture_native_provenance(*data, result);
            std::uint64_t high_cfg_back_edge_count{};
            std::uint64_t high_cfg_loop_edge_count{};
            std::uint64_t high_cfg_irreducible_edge_count{};
            std::uint64_t high_cfg_goto_edge_count{};
            std::uint64_t high_cfg_loop_exit_count{};
            std::uint64_t high_cfg_default_switch_edge_count{};
            for (const HighControlFlowEdgeProvenance& edge : result.high_control_flow_edges) {
                high_cfg_back_edge_count += edge.back_edge ? 1U : 0U;
                high_cfg_loop_edge_count += edge.loop_edge ? 1U : 0U;
                high_cfg_irreducible_edge_count += edge.irreducible ? 1U : 0U;
                high_cfg_goto_edge_count += edge.goto_edge ? 1U : 0U;
                high_cfg_loop_exit_count += edge.loop_exit ? 1U : 0U;
                high_cfg_default_switch_edge_count += edge.default_switch ? 1U : 0U;
            }
            const std::uint64_t phi_operation_count = static_cast<std::uint64_t>(std::ranges::count_if(
                result.pcode_provenance,
                [](const PcodeOpProvenance& operation) { return operation.opcode == "MULTIEQUAL"; }));
            artifact_span.attribute("recode.decompiler.graph.phase", "post_structuring");
            artifact_span.attribute("recode.decompiler.graph.block_count",
                                    static_cast<std::int64_t>(result.high_control_flow_blocks.size()));
            artifact_span.attribute("recode.decompiler.graph.edge_count",
                                    static_cast<std::int64_t>(result.high_control_flow_edges.size()));
            artifact_span.attribute("recode.decompiler.graph.back_edge_count",
                                    static_cast<std::int64_t>(high_cfg_back_edge_count));
            artifact_span.attribute("recode.decompiler.graph.loop_edge_count",
                                    static_cast<std::int64_t>(high_cfg_loop_edge_count));
            artifact_span.attribute("recode.decompiler.graph.irreducible_edge_count",
                                    static_cast<std::int64_t>(high_cfg_irreducible_edge_count));
            artifact_span.attribute("recode.decompiler.graph.goto_edge_count",
                                    static_cast<std::int64_t>(high_cfg_goto_edge_count));
            artifact_span.attribute("recode.decompiler.graph.loop_exit_count",
                                    static_cast<std::int64_t>(high_cfg_loop_exit_count));
            artifact_span.attribute("recode.decompiler.graph.default_switch_edge_count",
                                    static_cast<std::int64_t>(high_cfg_default_switch_edge_count));
            artifact_span.attribute("recode.decompiler.high_pcode.operation_count",
                                    static_cast<std::int64_t>(result.pcode_provenance.size()));
            artifact_span.attribute("recode.decompiler.high_pcode.varnode_count",
                                    static_cast<std::int64_t>(result.varnode_provenance.size()));
            artifact_span.attribute("recode.decompiler.high_pcode.phi_operation_count",
                                    static_cast<std::int64_t>(phi_operation_count));
            artifact_span.attribute("recode.decompiler.high_pcode_bytes",
                                    static_cast<std::int64_t>(result.high_pcode.size()));
            artifact_span.attribute("recode.decompiler.control_flow_bytes",
                                    static_cast<std::int64_t>(result.control_flow.size()));
            artifact_span.attribute("recode.decompiler.ast_bytes", static_cast<std::int64_t>(result.ast.size()));
            artifact_span.attribute("recode.decompiler.provenance_operation_count",
                                    static_cast<std::int64_t>(result.pcode_provenance.size()));
            artifact_span.result("ok");
        } catch (const ghidra::LowlevelError& error) {
            artifact_span.fail("High P-code, CFG, AST, or provenance capture failed");
            // Preserve Ghidra's plain-struct error detail while identifying the failed frontend stage.
            throw std::runtime_error("Native artifact capture failed: " + error.explain);
        } catch (...) {
            artifact_span.fail("High P-code, CFG, AST, or provenance capture failed");
            throw;
        }
    }
    native_stage = "c_render";
    {
        telemetry::Span rendering_span{"decompiler.c_render", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "decompiler"};
        annotate_function_complexity(rendering_span);
        rendering_span.attribute("recode.function.name", function_name.substr(0, 256));
        rendering_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
        rendering_span.attribute("recode.decompiler.instruction_count",
                                 static_cast<std::int64_t>(result.raw_instructions.size()));
        try {
            std::ostringstream c_output;
            // Provider declarations are source-level metadata rather than native
            // engine objects. Emit each supplied declaration once before the function
            // so typedefs and composite declarations are not silently discarded.
            // Recursive type resolution records aliases before their element types;
            // reverse insertion order restores dependency order for emitted C.
            for (auto declaration = state_->type_declarations.rbegin(); declaration != state_->type_declarations.rend();
                 ++declaration) {
                c_output << *declaration;
                if (declaration->empty() || declaration->back() != '\n') {
                    c_output << '\n';
                }
            }
            state_->architecture->print->setOutputStream(&c_output);
            state_->architecture->print->setMarkup(false);
            state_->architecture->print->setFlat(false);
            state_->architecture->print->docFunction(data);
            result.c_source = c_output.str();
            const detail::CRenderQuality quality = detail::count_c_render_quality(result.c_source);
            const detail::OutputDiagnosticCommentCounts diagnostics =
                detail::count_output_diagnostic_comments(result.c_source);
            rendering_span.attribute("recode.decompiler.output_bytes",
                                     static_cast<std::int64_t>(result.c_source.size()));
            rendering_span.attribute("recode.decompiler.output_line_count",
                                     static_cast<std::int64_t>(quality.line_count));
            rendering_span.attribute("recode.decompiler.output_statement_count",
                                     static_cast<std::int64_t>(quality.statement_count));
            rendering_span.attribute("recode.decompiler.output_declaration_token_count",
                                     static_cast<std::int64_t>(quality.declaration_token_count));
            rendering_span.attribute("recode.decompiler.output_label_count",
                                     static_cast<std::int64_t>(quality.label_count));
            rendering_span.attribute("recode.decompiler.output_goto_count",
                                     static_cast<std::int64_t>(quality.goto_count));
            rendering_span.attribute("recode.decompiler.output_switch_count",
                                     static_cast<std::int64_t>(quality.switch_count));
            rendering_span.attribute("recode.decompiler.output_switch_case_count",
                                     static_cast<std::int64_t>(quality.switch_case_count));
            rendering_span.attribute("recode.decompiler.output_call_like_count",
                                     static_cast<std::int64_t>(quality.call_like_count));
            rendering_span.attribute("recode.decompiler.output_undefined_type_count",
                                     static_cast<std::int64_t>(quality.undefined_type_count));
            rendering_span.attribute("recode.decompiler.output_cast_like_count",
                                     static_cast<std::int64_t>(quality.cast_like_count));
            rendering_span.attribute("recode.decompiler.output_comment_count",
                                     static_cast<std::int64_t>(quality.comment_count));
            rendering_span.attribute("recode.decompiler.output_warning_comment_count",
                                     static_cast<std::int64_t>(diagnostics.warning_count));
            rendering_span.attribute("recode.decompiler.output_error_count",
                                     static_cast<std::int64_t>(diagnostics.error_count));
            rendering_span.attribute("recode.decompiler.architecture_warning_count",
                                     static_cast<std::int64_t>(state_->architecture->warningCount()));
            detail::trace_stage_snapshot("c_source", result.c_source, function);
            rendering_span.result(diagnostics.warning_count != 0U || diagnostics.error_count != 0U
                                      ? "complete_with_warnings"
                                      : "complete");
        } catch (const ghidra::LowlevelError& error) {
            rendering_span.fail("C source rendering failed");
            // Preserve Ghidra's plain-struct error detail while identifying the failed frontend stage.
            throw std::runtime_error("Native C rendering failed: " + error.explain);
        } catch (...) {
            rendering_span.fail("C source rendering failed");
            throw;
        }
    }
    reconcile_output_warnings();
    if (!function.capture_provenance) {
        attach_high_pcode_cache();
        decompile_span.result(decompilation_outcome());
        return result;
    }

    // Emit the same function through the original Clang XML markup path after
    // plain output has been captured.  Use a fresh native printer so the
    // existing architecture-owned printer retains its established lifecycle;
    // `EmitMarkup` writes the authoritative `varref`/`opref` edges and no
    // C-text parsing is involved in this snapshot.
    native_stage = "markup_capture";
    telemetry::Span markup_span{"decompiler.markup_render", telemetry::current_operation_id(),
                                telemetry::SpanKind::internal, "decompiler"};
    annotate_function_complexity(markup_span);
    markup_span.attribute("recode.function.name", function_name.substr(0, 256));
    markup_span.attribute("recode.function.address", static_cast<std::int64_t>(function.entry));
    markup_span.attribute("recode.decompiler.instruction_count",
                          static_cast<std::int64_t>(result.raw_instructions.size()));
    try {
        std::ostringstream markup_output;
        std::unique_ptr<ghidra::PrintLanguage> markup_print(
            ghidra::PrintLanguageCapability::getDefault()->buildLanguage(state_->architecture.get()));
        markup_print->initializeFromArchitecture();
        markup_print->adjustTypeOperators();
        markup_print->setOutputStream(&markup_output);
        markup_print->setMarkup(true);
        markup_print->setPackedOutput(false);
        markup_print->setFlat(false);
        markup_print->docFunction(data);
        result.clang_markup = markup_output.str();
        detail::capture_structured_clang_provenance(result);
        detail::capture_debug_instruction_mappings(result);
        const std::size_t selectable_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.clang_nodes, [](const ClangMarkupNodeProvenance& node) { return node.selectable; }));
        const std::size_t statement_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.clang_nodes, [](const ClangMarkupNodeProvenance& node) { return node.element == "statement"; }));
        const std::size_t parented_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.clang_nodes, [](const ClangMarkupNodeProvenance& node) { return node.parent_id.has_value(); }));
        const std::size_t operation_referenced_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.clang_nodes,
            [](const ClangMarkupNodeProvenance& node) { return !node.operation_refs.empty(); }));
        const std::size_t varnode_referenced_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.clang_nodes, [](const ClangMarkupNodeProvenance& node) { return node.varnode_ref.has_value(); }));
        const std::size_t unmapped_instruction_count = static_cast<std::size_t>(std::ranges::count_if(
            result.instruction_provenance,
            [](const InstructionProvenance& instruction) { return instruction.clang_node_ids.empty(); }));
        markup_span.attribute("recode.decompiler.markup_bytes", static_cast<std::int64_t>(result.clang_markup.size()));
        markup_span.attribute("recode.decompiler.markup_node_count",
                              static_cast<std::int64_t>(result.clang_nodes.size()));
        markup_span.attribute("recode.decompiler.markup_selectable_node_count",
                              static_cast<std::int64_t>(selectable_node_count));
        markup_span.attribute("recode.decompiler.markup_statement_node_count",
                              static_cast<std::int64_t>(statement_node_count));
        markup_span.attribute("recode.decompiler.markup_parented_node_count",
                              static_cast<std::int64_t>(parented_node_count));
        markup_span.attribute("recode.decompiler.markup_operation_referenced_node_count",
                              static_cast<std::int64_t>(operation_referenced_node_count));
        markup_span.attribute("recode.decompiler.markup_varnode_referenced_node_count",
                              static_cast<std::int64_t>(varnode_referenced_node_count));
        markup_span.attribute("recode.decompiler.markup_unmapped_instruction_count",
                              static_cast<std::int64_t>(unmapped_instruction_count));
        markup_span.attribute("recode.decompiler.markup_mapped_instruction_count",
                              static_cast<std::int64_t>(result.instruction_provenance.size() - unmapped_instruction_count));
        markup_span.attribute("recode.decompiler.markup_node_operation_reference_count", static_cast<std::int64_t>(
                                  std::accumulate(result.clang_nodes.begin(), result.clang_nodes.end(), std::size_t{},
                                                  [](std::size_t total, const ClangMarkupNodeProvenance& node) {
                                                      return total + node.operation_refs.size();
                                                  })));
        markup_span.attribute("recode.decompiler.debug_instruction_mapping_count",
                              static_cast<std::int64_t>(result.debug_instruction_mappings.size()));
        detail::trace_stage_snapshot("clang_markup", result.clang_markup, function);
        markup_span.result("ok");
    } catch (const ghidra::LowlevelError& error) {
        markup_span.fail("Clang markup rendering or provenance capture failed");
        const std::array fields{
            telemetry::Field{"recode.diagnostic.code", std::string{"markup_capture_failed"}},
            telemetry::Field{"recode.diagnostic.message", std::string{error.explain}},
            telemetry::Field{"recode.diagnostic.scope", std::string{"markup"}},
            telemetry::Field{"recode.diagnostic.origin", std::string{"clang_markup_parser"}},
            telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
            telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
            telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
        };
        markup_span.event("decompiler.diagnostic", fields);
        telemetry::log_required(telemetry::Severity::error, "decompiler", error.explain, fields);
        // Preserve Ghidra's plain-struct error detail while identifying the failed frontend stage.
        throw std::runtime_error("Native Clang markup capture failed: " + error.explain);
    } catch (...) {
        markup_span.fail("Clang markup rendering or provenance capture failed");
        const std::array fields{
            telemetry::Field{"recode.diagnostic.code", std::string{"markup_capture_failed_unknown"}},
            telemetry::Field{"recode.diagnostic.scope", std::string{"markup"}},
            telemetry::Field{"recode.diagnostic.origin", std::string{"clang_markup_parser"}},
            telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
            telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
            telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
        };
        markup_span.event("decompiler.diagnostic", fields);
        telemetry::log_required(telemetry::Severity::error, "decompiler",
                                "Clang markup capture failed with an unknown exception", fields);
        throw;
    }
    attach_high_pcode_cache();
    decompile_span.result(decompilation_outcome());
    return result;
    } catch (const ghidra::DecoderError& error) {
        record_native_failure("native.decoder_error", "DecoderError", error.explain);
        throw;
    } catch (const ghidra::BadDataError& error) {
        record_native_failure("native.bad_data", "BadDataError", error.explain);
        throw;
    } catch (const ghidra::RecovError& error) {
        record_native_failure("native.recoverable_error_escaped", "RecovError", error.explain);
        throw;
    } catch (const ghidra::LowlevelError& error) {
        record_native_failure("native.lowlevel_error", "LowlevelError", error.explain);
        throw;
    } catch (const std::exception& error) {
        record_native_failure("native.standard_exception", "std::exception", error.what());
        throw;
    } catch (...) {
        record_native_failure("native.unknown_exception", "unknown", "Native decompilation threw an unknown error");
        throw;
    }
}

/// Reuses the retained native High-Pcode graph, reapplies type recovery, and renders C with a type-only prototype update.
/// @param function Function identity and body constraints that must match the cached graph.
/// @param cache Session-bound High-Pcode snapshot and native graph handle from a successful full decompilation.
/// @param prototype Updated prototype; ABI layout and widths are checked before the native FuncProto is changed.
/// @return C source rendered from the cached graph without decoding instructions or rerunning the full native pipeline.
/// @throws std::invalid_argument when the cache does not match this session/function or when prototype layout changes.
/// @throws std::runtime_error when native type application or C rendering fails.
std::string Decompiler::redecompile_from_high_pcode(const FunctionDescription& function, const HighPcodeCache& cache,
                                                    const PrototypeDescription& prototype) const {
    telemetry::Span reuse_span{"decompiler.high_pcode.reuse", telemetry::current_operation_id(),
                               telemetry::SpanKind::internal, "decompiler"};
    reuse_span.attribute("recode.function.name", function.name.substr(0, 256));
    reuse_span.attribute("recode.function.address_hex", detail::hex_offset(function.entry));
    reuse_span.attribute("recode.decompiler.ir.input_stage", "high_pcode");
    reuse_span.attribute("recode.decompiler.high_pcode.reused", true);
    reuse_span.attribute("recode.decompiler.high_pcode.cache_hit", true);
    reuse_span.attribute("recode.decompiler.provider_decode_skipped", true);

    /// Emits one bounded required diagnostic when validation, type installation, or cached rendering fails.
    /// @param message Sanitized failure detail supplied by the caught error or the cache validator.
    /// @param category Stable failure class that identifies the source of the error.
    const auto record_failure = [&](std::string_view message, std::string_view category) {
        reuse_span.attribute("recode.decompiler.failure_stage", "high_pcode_reuse_or_c_render");
        reuse_span.attribute("recode.error.category", category);
        reuse_span.fail("Cached High-Pcode re-decompilation failed");
        const std::array fields{
            telemetry::Field{"recode.diagnostic.code", std::string{"high_pcode_redecompilation_failed"}},
            telemetry::Field{"recode.diagnostic.message", std::string{message.substr(0, 1024)}},
            telemetry::Field{"recode.diagnostic.scope", std::string{"high_pcode_reuse"}},
            telemetry::Field{"recode.diagnostic.origin", std::string{"decompiler.high_pcode.reuse"}},
            telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
            telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
            telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
        };
        reuse_span.event("decompiler.diagnostic.high_pcode_reuse", fields);
        telemetry::log_required(telemetry::Severity::error, "decompiler", message.substr(0, 1024), fields);
    };

    try {
        if (!state_ || function.end <= function.entry)
            throw std::invalid_argument("High-Pcode re-decompilation requires a live decompiler and valid function range");

        // The native graph belongs to one Architecture and exact function body; reject stale or cross-session handles.
        const std::shared_ptr<const std::uint8_t> cache_owner = cache.owner_.lock();
        if (!cache_owner || cache_owner != state_->high_pcode_cache_owner)
            throw std::invalid_argument("High-Pcode cache belongs to a different or expired decompiler session");
        const auto cached = state_->high_pcode_cache_entries.find(cache.cache_id_);
        if (cached == state_->high_pcode_cache_entries.end())
            throw std::invalid_argument("High-Pcode cache is no longer available in this decompiler session");
        const State::CachedHighPcode& cached_graph = cached->second;
        // The map keeps a weak token so dropping the caller's result releases its large text snapshot immediately.
        const std::shared_ptr<const HighPcodeCache> registered_token = cached_graph.cache_token.lock();
        if (!registered_token || registered_token.get() != &cache)
            throw std::invalid_argument("High-Pcode cache token has expired or does not identify the retained graph");
        if (function.entry != cache.function_entry_ || function.end != cache.function_end_ ||
            function.name != cache.function_name_ || function.body_ranges.size() != cache.body_ranges_.size() ||
            function.instruction_starts != cache.instruction_starts_) {
            throw std::invalid_argument("High-Pcode cache does not match the requested function or body constraints");
        }
        for (std::size_t index = 0; index < function.body_ranges.size(); ++index) {
            if (function.body_ranges[index].start != cache.body_ranges_[index].start ||
                function.body_ranges[index].end_exclusive != cache.body_ranges_[index].end_exclusive) {
                throw std::invalid_argument("High-Pcode cache body ranges do not match the requested function");
            }
        }
        // Only root functions with an original provider prototype can safely accept the supported type-only update.
        if (cached_graph.function_data == nullptr || cached_graph.provider_prototype == std::nullopt ||
            cache.high_pcode_.empty())
            throw std::invalid_argument("High-Pcode cache requires a provider-supplied root prototype");

        // Only the source-level types may vary. These comparisons keep a cached graph from being paired with a new ABI.
        /// Compares address-space and extent facts that determine one logical ABI storage location.
        /// @param left First provider storage location.
        /// @param right Second provider storage location.
        /// @return True when both locations identify the same named space, byte offset, and width.
        const auto same_storage = [](const Storage& left, const Storage& right) {
            return left.space.name() == right.space.name() && left.offset == right.offset && left.size == right.size;
        };
        /// Compares optional ABI locations while treating two absent locations as equivalent.
        /// @param left First optional storage location.
        /// @param right Second optional storage location.
        /// @return True when both options have the same presence and, when present, the same location.
        const auto same_optional_storage = [&](const std::optional<Storage>& left, const std::optional<Storage>& right) {
            return left.has_value() == right.has_value() && (!left || same_storage(*left, *right));
        };
        /// Compares ordered split-storage pieces without normalizing away ABI significance.
        /// @param left First ordered storage sequence.
        /// @param right Second ordered storage sequence.
        /// @return True when each corresponding space, offset, and width is identical.
        const auto same_storage_sequence = [&](const std::vector<Storage>& left, const std::vector<Storage>& right) {
            return left.size() == right.size() &&
                   std::equal(left.begin(), left.end(), right.begin(), same_storage);
        };
        const auto& original_prototype = *cached_graph.provider_prototype;
        const bool prototype_layout_matches =
            prototype.calling_convention == original_prototype.calling_convention &&
            same_optional_storage(prototype.return_storage, original_prototype.return_storage) &&
            same_storage_sequence(prototype.return_storage_pieces, original_prototype.return_storage_pieces) &&
            same_optional_storage(prototype.hidden_return_storage, original_prototype.hidden_return_storage) &&
            prototype.no_return == original_prototype.no_return &&
            prototype.inline_function == original_prototype.inline_function &&
            prototype.variadic == original_prototype.variadic && prototype.call_fixup == original_prototype.call_fixup &&
            prototype.parameters.size() == original_prototype.parameters.size();
        if (!prototype_layout_matches)
            throw std::invalid_argument("High-Pcode re-decompilation supports only prototype type changes with stable ABI layout");
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& updated = prototype.parameters[index];
            const PrototypeParameterDescription& original = original_prototype.parameters[index];
            if (updated.name != original.name || !same_optional_storage(updated.storage, original.storage) ||
                !same_storage_sequence(updated.storage_pieces, original.storage_pieces) ||
                updated.indirect_storage != original.indirect_storage) {
                throw std::invalid_argument("High-Pcode re-decompilation cannot change parameter names or storage");
            }
        }

        // Equal byte widths are required because this path intentionally skips parameter measurement and flow analysis.
        /// Resolves one provider spelling to its native byte width for same-ABI cache validation.
        /// @param type_name Provider type identifier used by the original or updated prototype.
        /// @return Resolved native type width in bytes.
        /// @throws std::invalid_argument when the provider cannot resolve the named type.
        // The native type resolver owns string keys, so materialize each view only at this provider boundary.
        const auto native_type_size = [&](std::string_view type_name) {
            ghidra::Datatype* type = detail::resolve_provider_type(
                state_->context, state_->architecture->types, std::string{type_name}, state_->type_cache,
                state_->description.pointer_size, &state_->type_declarations);
            if (type == nullptr || type->getSize() < 0)
                throw std::invalid_argument("High-Pcode re-decompilation could not resolve a prototype type");
            return type->getSize();
        };
        if (native_type_size(prototype.return_type) != native_type_size(original_prototype.return_type))
            throw std::invalid_argument("High-Pcode re-decompilation cannot change the return type width");
        if (prototype.return_type != original_prototype.return_type && !prototype.return_storage &&
            prototype.return_storage_pieces.empty()) {
            throw std::invalid_argument("A changed return type requires explicit unchanged return storage");
        }
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& updated = prototype.parameters[index];
            const PrototypeParameterDescription& original = original_prototype.parameters[index];
            if (native_type_size(updated.type_name) != native_type_size(original.type_name))
                throw std::invalid_argument("High-Pcode re-decompilation cannot change a parameter type width");
            if (updated.type_name != original.type_name && !updated.storage && updated.storage_pieces.empty()) {
                throw std::invalid_argument("A changed parameter type requires explicit unchanged parameter storage");
            }
        }

        ghidra::FuncProto& retained_prototype = cached_graph.function_data->getFuncProto();
        const std::size_t native_parameter_offset = prototype.hidden_return_storage.has_value() ? 1U : 0U;
        // Reinstalling PrototypePieces after analysis replaces parameter symbols and disconnects them from High vars.
        // Resolve changed types into the existing backing symbols so the cached graph retains every storage identity.
        for (std::size_t index = 0; index < prototype.parameters.size(); ++index) {
            const PrototypeParameterDescription& updated = prototype.parameters[index];
            const PrototypeParameterDescription& original = original_prototype.parameters[index];
            // Unchanged types need no native mutation, which avoids needless churn in the retained graph.
            if (updated.type_name == original.type_name)
                continue;
            // The native API accepts a signed index; reject an unrepresentable provider index before casting it.
            if (index > static_cast<std::size_t>(std::numeric_limits<ghidra::int4>::max()) - native_parameter_offset)
                throw std::invalid_argument("High-Pcode re-decompilation has too many prototype parameters");
            ghidra::Datatype* updated_type = detail::resolve_provider_type(
                state_->context, state_->architecture->types, updated.type_name, state_->type_cache,
                state_->description.pointer_size, &state_->type_declarations);
            ghidra::ProtoParameter* native_parameter =
                retained_prototype.getParam(static_cast<ghidra::int4>(index + native_parameter_offset));
            // A missing slot means the cache and requested signature disagree; fail before touching native state.
            if (native_parameter == nullptr)
                throw std::runtime_error("Cached function prototype is missing a provider parameter symbol");
            ghidra::Symbol* parameter_symbol = native_parameter->getSymbol();
            // A parameter without its backing symbol cannot be retagged while preserving High-Pcode identity.
            if (parameter_symbol == nullptr)
                throw std::runtime_error("Cached function parameter has no backing symbol for its type update");
            // Updating the mapped Symbol preserves the parameter's storage, HighVariable links, name, and SSA uses.
            parameter_symbol->setProviderInfo(updated.name, updated_type);
            // Full analysis created a locked input Varnode using the old prototype type; update that same node so
            // cached type recovery can propagate the composite pointer through its existing High-Pcode uses.
            ghidra::Varnode* parameter_input = cached_graph.function_data->findVarnodeInput(
                native_parameter->getSize(), native_parameter->getAddress());
            // A missing Varnode means the native prototype no longer maps to its cached SSA input.
            if (parameter_input == nullptr)
                throw std::runtime_error("Cached function parameter has no input Varnode for its type update");
            parameter_input->updateType(updated_type, true, true);
        }
        // Return pieces can be replaced independently because they do not own the input symbols that identify High vars.
        if (prototype.return_type != original_prototype.return_type) {
            ghidra::Datatype* updated_return_type = detail::resolve_provider_type(
                state_->context, state_->architecture->types, prototype.return_type, state_->type_cache,
                state_->description.pointer_size, &state_->type_declarations);
            const std::vector<Storage> output_storage = detail::provider_storage_sequence(
                prototype.return_storage, prototype.return_storage_pieces, "Prototype return storage");
            // Return type replacement has no safe inferred ABI location, so require its unchanged storage explicitly.
            if (output_storage.empty())
                throw std::invalid_argument("A changed return type requires explicit unchanged return storage");
            const ghidra::ParameterPieces native_output = detail::make_provider_storage(
                state_->architecture.get(), updated_return_type, output_storage,
                ghidra::ParameterPieces::typelock | ghidra::ParameterPieces::sizelock,
                "Prototype return storage");
            retained_prototype.setOutput(native_output);
        }

        // The completed graph has already passed full analysis, but source-type changes must flow through pointer
        // arithmetic and memory operations again so struct offsets can become named member accesses in C output.
        // Strip only implied casts synthesized by the previous C typing pass; provider-authored operations and their
        // SSA identities remain intact, while the selected action group will rebuild casts for the updated types.
        std::vector<ghidra::PcodeOp*> synthesized_casts;
        for (auto operation = cached_graph.function_data->beginOpAlive();
             operation != cached_graph.function_data->endOpAlive(); ++operation) {
            ghidra::PcodeOp* candidate = *operation;
            if (candidate->code() == ghidra::CPUI_CAST && candidate->getOut() != nullptr &&
                candidate->getOut()->isImplied()) {
                synthesized_casts.push_back(candidate);
            }
        }
        for (ghidra::PcodeOp* synthesized_cast : synthesized_casts) {
            ghidra::Varnode* cast_output = synthesized_cast->getOut();
            if (cast_output == nullptr)
                continue;
            ghidra::Varnode* original_input = synthesized_cast->getIn(0);
            // Rewire every use before destroying the implied output; opDestroy requires it to have no descendants.
            std::vector<ghidra::PcodeOp*> consumers(cast_output->beginDescend(), cast_output->endDescend());
            for (ghidra::PcodeOp* consumer : consumers) {
                for (ghidra::int4 slot = 0; slot < consumer->numInput(); ++slot) {
                    if (consumer->getIn(slot) == cast_output)
                        cached_graph.function_data->opSetInput(consumer, original_input, slot);
                }
            }
            cached_graph.function_data->opDestroy(synthesized_cast);
        }

        ghidra::ActionDatabase& action_database = state_->architecture->allacts;
        // ActionDatabase stores its active root globally, so restore the caller's configured full-analysis action.
        const std::string previous_action = action_database.getCurrentName();
        telemetry::Span type_recovery_span{"decompiler.high_pcode.type_recovery", telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "decompiler"};
        type_recovery_span.attribute("recode.function.name", function.name.substr(0, 256));
        type_recovery_span.attribute("recode.function.address_hex", detail::hex_offset(function.entry));
        type_recovery_span.attribute("recode.decompiler.ir.input_stage", "high_pcode");
        type_recovery_span.attribute("recode.decompiler.high_pcode.reused", true);
        try {
            ghidra::Action* type_recovery = action_database.setCurrent("high_pcode_typerecovery");
            if (type_recovery == nullptr)
                throw std::runtime_error("Native High-Pcode type-recovery action is unavailable");
            type_recovery->reset(*cached_graph.function_data);
            const ghidra::int4 changes = type_recovery->perform(*cached_graph.function_data);
            action_database.setCurrent(previous_action);
            type_recovery_span.attribute("recode.decompiler.action.change_count", static_cast<std::int64_t>(changes));
            if (changes < 0)
                throw std::runtime_error("Native High-Pcode type recovery stopped before completion");
            type_recovery_span.attribute("recode.decompiler.synthesized_cast_count",
                                         static_cast<std::int64_t>(synthesized_casts.size()));
            type_recovery_span.result("ok");
        } catch (...) {
            action_database.setCurrent(previous_action);
            type_recovery_span.fail("Cached High-Pcode type recovery failed");
            throw;
        }

        std::ostringstream c_output;
        // Emit provider declarations before the cached function so new typedefs and composites remain self-contained.
        for (auto declaration = state_->type_declarations.rbegin(); declaration != state_->type_declarations.rend();
             ++declaration) {
            c_output << *declaration;
            if (declaration->empty() || declaration->back() != '\n')
                c_output << '\n';
        }
        state_->architecture->print->setOutputStream(&c_output);
        state_->architecture->print->setMarkup(false);
        state_->architecture->print->setFlat(false);
        state_->architecture->print->docFunction(cached_graph.function_data);
        std::string c_source = c_output.str();
        const detail::CRenderQuality quality = detail::count_c_render_quality(c_source);
        reuse_span.attribute("recode.decompiler.high_pcode_bytes", static_cast<std::int64_t>(cache.high_pcode_.size()));
        reuse_span.attribute("recode.decompiler.prototype_parameter_count",
                             static_cast<std::int64_t>(prototype.parameters.size()));
        reuse_span.attribute("recode.decompiler.output_bytes", static_cast<std::int64_t>(c_source.size()));
        reuse_span.attribute("recode.decompiler.output_statement_count",
                             static_cast<std::int64_t>(quality.statement_count));
        reuse_span.result("ok");
        if (telemetry::enabled(telemetry::Severity::trace, "decompiler")) {
            telemetry::log(
                telemetry::Severity::trace, "decompiler", "C source re-rendered from cached High P-Code",
                std::array{telemetry::Field{"recode.function.name", function.name.substr(0, 256)},
                           telemetry::Field{"recode.function.address_hex", detail::hex_offset(function.entry)},
                           telemetry::Field{"recode.decompiler.high_pcode_bytes",
                                            static_cast<std::int64_t>(cache.high_pcode_.size())},
                           telemetry::Field{"recode.decompiler.provider_decode_skipped", true},
                           telemetry::Field{"recode.decompiler.output_bytes",
                                            static_cast<std::int64_t>(c_source.size())}});
        }
        return c_source;
    } catch (const ghidra::LowlevelError& error) {
        record_failure(error.explain, "native_lowlevel_error");
        throw std::runtime_error("High-Pcode C rendering failed: " + error.explain);
    } catch (const std::exception& error) {
        record_failure(error.what(), "standard_exception");
        throw;
    } catch (...) {
        record_failure("Cached High-Pcode re-decompilation threw an unknown error", "unknown_exception");
        throw;
    }
}

} // namespace recode::decompiler
