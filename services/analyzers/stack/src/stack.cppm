export module analyzer_stack;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the stack variable analyzer declaration and implementation.
export namespace recode::analyzer {
class StackAnalyzer final : public Analyzer {
public:
    /// Returns the StackVariableAnalyzer-compatible contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Performs stack-frame discovery for newly created functions.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Parses a signed stack/frame-pointer displacement from Sleigh operand text.
[[nodiscard]] std::optional<std::pair<std::string, std::int64_t>> parse_stack_operand(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    const std::array<std::string_view, 4> registers{"rsp", "esp", "rbp", "ebp"};
    std::size_t register_position = std::string::npos;
    std::string register_name;
    for (const auto register_value : registers) {
        const auto position = text.find(register_value);
        if (position != std::string::npos && position < register_position) {
            register_position = position;
            register_name = std::string(register_value);
        }
    }
    if (register_position == std::string::npos)
        return std::nullopt;
    const auto plus = text.find('+', register_position);
    const auto minus = text.find('-', register_position);
    if (plus == std::string::npos && minus == std::string::npos) {
        // A bare register operand (PUSH RBP, SUB RSP, ...) is not a stack
        // storage reference; only [rsp]/[rbp] without displacement denotes 0.
        if (text.find('[', register_position) == std::string::npos &&
            text.find(']', register_position) == std::string::npos)
            return std::nullopt;
        return std::pair{register_name, 0LL};
    }
    const bool negative = minus != std::string::npos && (plus == std::string::npos || minus < plus);
    auto start = (negative ? minus : plus) + 1;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])) != 0)
        ++start;
    auto end = start;
    while (end < text.size() && (std::isxdigit(static_cast<unsigned char>(text[end])) != 0 || text[end] == 'x'))
        ++end;
    std::string value = text.substr(start, end - start);
    if (value.ends_with('h')) {
        value.pop_back();
        value = "0x" + value;
    }
    const bool hexadecimal = value.starts_with("0x");
    if (hexadecimal)
        value.erase(0, 2);
    std::uint64_t parsed = 0;
    const auto result = std::from_chars(value.data(), value.data() + value.size(), parsed, hexadecimal ? 16 : 10);
    if (result.ec != std::errc{} || result.ptr != value.data() + value.size())
        return std::nullopt;
    return std::pair{register_name, negative ? -static_cast<std::int64_t>(parsed) : static_cast<std::int64_t>(parsed)};
}

/// Infers storage width from an x86 operand-size qualifier.
[[nodiscard]] std::uint32_t operand_size(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    if (text.find("byte ptr") != std::string::npos)
        return 1;
    if (text.find("qword ptr") != std::string::npos)
        return 8;
    // Check dword before the substring-compatible `word ptr` case. Without
    // this ordering a 32-bit stack access is incorrectly reduced to 2 bytes.
    if (text.find("dword ptr") != std::string::npos)
        return 4;
    if (text.find("word ptr") != std::string::npos)
        return 2;
    return 4;
}

/// Returns the byte width used when a push or pop adjusts the machine stack.
/// @param operand_text Decoded operand spelling, which may name a register or qualify a memory operand.
/// @param machine PE processor family used for the instruction's default operand width.
/// @return The stack slot width in bytes, including explicit x86 operand-size overrides.
[[nodiscard]] std::uint32_t stack_transfer_size(std::string operand_text, pe::Machine machine) {
    std::transform(operand_text.begin(), operand_text.end(), operand_text.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    if (operand_text.find("qword ptr") != std::string::npos || operand_text == "rax" || operand_text == "rbx" ||
        operand_text == "rcx" || operand_text == "rdx" || operand_text == "rsi" || operand_text == "rdi" ||
        operand_text == "rbp" || operand_text == "rsp")
        return 8;
    if (operand_text.find("dword ptr") != std::string::npos || operand_text == "eax" || operand_text == "ebx" ||
        operand_text == "ecx" || operand_text == "edx" || operand_text == "esi" || operand_text == "edi" ||
        operand_text == "ebp" || operand_text == "esp")
        return 4;
    if (operand_text.find("word ptr") != std::string::npos || operand_text == "ax" || operand_text == "bx" ||
        operand_text == "cx" || operand_text == "dx" || operand_text == "si" || operand_text == "di" ||
        operand_text == "bp" || operand_text == "sp")
        return 2;
    for (unsigned int register_index = 8; register_index <= 15; ++register_index) {
        const auto register_prefix = "r" + std::to_string(register_index);
        if (operand_text == register_prefix || operand_text == register_prefix + "d")
            return operand_text == register_prefix ? 8U : 4U;
        if (operand_text == register_prefix + "w")
            return 2;
    }
    return machine == pe::Machine::amd64 ? 8U : 4U;
}

/// Parses an immediate after a stack-pointer allocation instruction.
[[nodiscard]] std::optional<std::uint32_t> frame_immediate(std::string text) {
    const auto comma = text.find(',');
    if (comma == std::string::npos)
        return std::nullopt;
    text = text.substr(comma + 1);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0)
        text.erase(text.begin());
    if (text.ends_with('h')) {
        text.pop_back();
        text = "0x" + text;
    }
    const bool hexadecimal = text.starts_with("0x");
    if (hexadecimal)
        text.erase(0, 2);
    std::uint32_t value = 0;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value, hexadecimal ? 16 : 10);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size() ? std::optional{value} : std::nullopt;
}

} // namespace

/// Returns the Stack analyzer priority and function-event contract.
AnalyzerDescriptor StackAnalyzer::descriptor() const {
    // Function bodies and CFGs are already materialized by function creation;
    // there is no separate upstream FunctionBodyAnalyzer prerequisite.
    return {"Stack", 903, {EventKind::function_added, EventKind::function_changed}, {}};
}

/// Creates stack-frame metadata, typed locals/parameters, and stack references.
void StackAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>, CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/StackVariableAnalyzer.java
    // Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/NewFunctionStackAnalysisCmd.java
    // Relevant methods: added(), analyzeLocation(), stack-frame construction, and local-variable creation.
    telemetry::Span span{"analyzer.stack", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                         "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().stack);
    span.attribute("recode.analyzer.machine", pe::machine_name(context.image().coff_header().machine));
    span.attribute("recode.analyzer.create_stack_parameters", context.options().create_stack_parameters);
    span.attribute("recode.analyzer.function_count", static_cast<std::int64_t>(context.functions().size()));
    std::size_t eligible_functions{};
    std::size_t instructions_considered{};
    std::size_t missing_instruction_records{};
    std::size_t stack_allocations{};
    std::size_t stack_deallocations{};
    std::size_t frame_pointer_setups{};
    std::size_t frame_operand_fallbacks{};
    std::size_t stack_operands_parsed{};
    std::size_t offsets_out_of_range{};
    std::size_t stack_variables_added{};
    std::size_t stack_variable_noops{};
    std::size_t stack_references_added{};
    std::size_t stack_frames_updated{};
    std::size_t stack_slots{};
    std::size_t parameter_slots{};
    std::size_t local_slots{};
    std::int64_t accumulated_stack_delta{};
    std::int64_t accumulated_frame_delta{};
    std::uint32_t maximum_frame_size{};
    bool cancelled = false;
    if (!context.options().stack) {
        span.result("disabled");
        return;
    }
    for (const auto& [entry, function] : context.functions()) {
        ++eligible_functions;
        std::uint32_t frame_size = 0;
        std::int64_t stack_pointer_delta = 0;
        std::int64_t frame_pointer_delta = 0;
        std::optional<std::string> frame_pointer;
        for (const Address address : function.instruction_starts) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            ++instructions_considered;
            const auto instruction = context.instructions().find(address);
            if (instruction == context.instructions().end()) {
                ++missing_instruction_records;
                continue;
            }
            // Sleigh stores the mnemonic and operand body separately. The
            // original NewFunctionStackAnalysisCmd consumes instruction
            // semantics, so combine both fields before recognizing prologue
            // and epilogue instructions.
            std::string assembly =
                instruction->second.instruction.mnemonic + " " + instruction->second.instruction.assembly;
            std::transform(assembly.begin(), assembly.end(), assembly.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
            if (assembly.find("sub rsp") != std::string::npos || assembly.find("sub esp") != std::string::npos) {
                if (const auto immediate = frame_immediate(assembly)) {
                    frame_size += *immediate;
                    stack_pointer_delta -= *immediate;
                    ++stack_allocations;
                }
            }
            if (assembly.find("add rsp") != std::string::npos || assembly.find("add esp") != std::string::npos) {
                if (const auto immediate = frame_immediate(assembly)) {
                    stack_pointer_delta += *immediate;
                    ++stack_deallocations;
                }
            }
            auto mnemonic = instruction->second.instruction.mnemonic;
            std::transform(mnemonic.begin(), mnemonic.end(), mnemonic.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
            const auto& operands = instruction->second.instruction.operands;
            const auto stack_transfer_width = stack_transfer_size(
                operands.empty() ? std::string{} : operands.front().text, context.image().coff_header().machine);
            if (mnemonic == "push" || mnemonic == "pushf" || mnemonic == "pushfd" || mnemonic == "pushfq") {
                stack_pointer_delta -= stack_transfer_width;
                ++stack_allocations;
            }
            if (mnemonic == "pop" || mnemonic == "popf" || mnemonic == "popfd" || mnemonic == "popfq") {
                stack_pointer_delta += stack_transfer_width;
                ++stack_deallocations;
            }
            if (assembly.find("mov rbp, rsp") != std::string::npos) {
                frame_pointer = "rbp";
                frame_pointer_delta = stack_pointer_delta;
                ++frame_pointer_setups;
            }
            bool found_stack_storage = false;
            const auto record_storage = [&](std::string_view storage_text,
                                            const std::pair<std::string, std::int64_t>& parsed) {
                const auto& [register_name, offset] = parsed;
                static_cast<void>(register_name);
                if (offset >= 2048 || offset < -65536) {
                    ++offsets_out_of_range;
                    return;
                }
                ++stack_operands_parsed;
                const bool parameter = offset >= 0 && context.options().create_stack_parameters;
                std::ostringstream name;
                if (parameter)
                    name << "param_" << std::hex << offset;
                else
                    name << "local_res" << std::hex << std::nouppercase << std::llabs(offset);
                const auto size = operand_size(std::string(storage_text));
                if (context.add_stack_variable(entry, StackVariable{offset, size, name.str(), parameter}))
                    ++stack_variables_added;
                else
                    ++stack_variable_noops;
                stack_references_added += context.add_reference(
                                              Reference{address, 0, ReferenceKind::stack, std::nullopt, std::nullopt,
                                                        FlowOverride::none, true, offset})
                                              ? 1U
                                              : 0U;
                ++stack_slots;
                parameter_slots += parameter ? 1U : 0U;
                local_slots += parameter ? 0U : 1U;
                found_stack_storage = true;
            };
            for (const auto& operand : instruction->second.instruction.operands) {
                const auto parsed = parse_stack_operand(operand.text);
                if (!parsed)
                    continue;
                auto adjusted = *parsed;
                adjusted.second += adjusted.first.starts_with("rbp") || adjusted.first.starts_with("ebp")
                                       ? frame_pointer_delta
                                       : stack_pointer_delta;
                record_storage(operand.text, adjusted);
            }
            if (!found_stack_storage) {
                ++frame_operand_fallbacks;
                if (const auto parsed = parse_stack_operand(assembly)) {
                    auto adjusted = *parsed;
                    adjusted.second += adjusted.first.starts_with("rbp") || adjusted.first.starts_with("ebp")
                                           ? frame_pointer_delta
                                           : stack_pointer_delta;
                    record_storage(assembly, adjusted);
                }
            }
        }
        if (cancelled)
            break;
        stack_frames_updated +=
            context.set_function_stack_frame(entry, frame_size, stack_pointer_delta, frame_pointer) ? 1U : 0U;
        accumulated_stack_delta += stack_pointer_delta;
        accumulated_frame_delta += frame_pointer_delta;
        maximum_frame_size = std::max(maximum_frame_size, frame_size);
    }
    span.attribute("recode.analyzer.eligible_functions", static_cast<std::int64_t>(eligible_functions));
    span.attribute("recode.analyzer.instructions_considered", static_cast<std::int64_t>(instructions_considered));
    span.attribute("recode.analyzer.missing_instruction_records",
                   static_cast<std::int64_t>(missing_instruction_records));
    span.attribute("recode.analyzer.stack_allocations", static_cast<std::int64_t>(stack_allocations));
    span.attribute("recode.analyzer.stack_deallocations", static_cast<std::int64_t>(stack_deallocations));
    span.attribute("recode.analyzer.frame_pointer_setups", static_cast<std::int64_t>(frame_pointer_setups));
    span.attribute("recode.analyzer.frame_operand_fallbacks", static_cast<std::int64_t>(frame_operand_fallbacks));
    span.attribute("recode.analyzer.stack_operands_parsed", static_cast<std::int64_t>(stack_operands_parsed));
    span.attribute("recode.analyzer.offsets_out_of_range", static_cast<std::int64_t>(offsets_out_of_range));
    span.attribute("recode.analyzer.stack_variables_added", static_cast<std::int64_t>(stack_variables_added));
    span.attribute("recode.analyzer.stack_variable_noops", static_cast<std::int64_t>(stack_variable_noops));
    span.attribute("recode.analyzer.stack_references_added", static_cast<std::int64_t>(stack_references_added));
    span.attribute("recode.analyzer.stack_frames_updated", static_cast<std::int64_t>(stack_frames_updated));
    span.attribute("recode.analyzer.stack_slots", static_cast<std::int64_t>(stack_slots));
    span.attribute("recode.analyzer.parameter_slots", static_cast<std::int64_t>(parameter_slots));
    span.attribute("recode.analyzer.local_slots", static_cast<std::int64_t>(local_slots));
    span.attribute("recode.analyzer.accumulated_stack_pointer_delta", accumulated_stack_delta);
    span.attribute("recode.analyzer.accumulated_frame_pointer_delta", accumulated_frame_delta);
    span.attribute("recode.analyzer.maximum_frame_size", static_cast<std::int64_t>(maximum_frame_size));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : stack_slots != 0U ? "stack_storage_found" : "no_stack_storage";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : stack_slots != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", "Stack frame analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.stack_slots", static_cast<std::int64_t>(stack_slots)},
                              telemetry::Field{"recode.analyzer.stack_frames_updated",
                                               static_cast<std::int64_t>(stack_frames_updated)},
                              telemetry::Field{"recode.analyzer.maximum_frame_size",
                                               static_cast<std::int64_t>(maximum_frame_size)}});
}

} // namespace recode::analyzer
