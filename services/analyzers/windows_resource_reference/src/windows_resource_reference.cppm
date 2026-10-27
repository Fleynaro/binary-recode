// Module purpose: This module locates constant resource IDs at supported Windows API call sites and adds native
// analysis references to matching PE resource payloads. It keeps call-argument recovery and resource lookup local to
// the analyzer while documenting the remaining decompiler and non-x64 gaps.
export module analyzer_windows_resource_reference;

import analyzer;
import recode.observability.telemetry;
import std;

// Original sources:
// Ghidra/Features/MicrosoftCodeAnalyzer/src/main/java/ghidra/app/plugin/prototype/MicrosoftCodeAnalyzerPlugin/WindowsResourceReferenceAnalyzer.java
// Ghidra/Features/Decompiler/ghidra_scripts/WindowsResourceReference.java

/// Adds DATA references from constant Windows resource IDs to PE resource payloads.
export namespace recode::analyzer {
class WindowsResourceReferenceAnalyzer final : public Analyzer {
public:
    /// Returns the one-time analyzer's data-type propagation priority.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Resolves supported Windows API calls through existing constants and resource leaves.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Returns a case-insensitive copy of a symbol name.
[[nodiscard]] std::string lower_copy(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return value;
}

/// Describes the resource argument and lookup family configured for one script routine.
struct ResourceRoutine {
    /// PE resource family, or an empty family when the original script uses a wildcard.
    std::string_view family;
    /// Zero-based API argument containing the resource ID or name.
    std::size_t argument_index{};
};

/// Returns the exact resource argument and family configured by the original script.
[[nodiscard]] std::optional<ResourceRoutine> resource_routine(std::string_view name) {
    auto lower = lower_copy(std::string{name});
    for (const auto prefix : {std::string_view{"__imp_"}, std::string_view{"_imp_"}, std::string_view{"imp_"}}) {
        if (lower.starts_with(prefix)) {
            lower.erase(0, prefix.size());
            break;
        }
    }
    // Exact names and indexes mirror the original Java script. A wildcard family
    // still uses the API's own name argument, never an arbitrary earlier constant.
    static constexpr std::array<std::pair<std::string_view, ResourceRoutine>, 27> routines{{
        {"afxmessagebox", {"StringTable", 0}},
        {"createdialogparama", {"Dialog", 1}},
        {"createdialogparamw", {"Dialog", 1}},
        {"dialogboxparama", {"Dialog", 1}},
        {"dialogboxparamw", {"Dialog", 1}},
        {"findresourcea", {"", 1}},
        {"findresourcew", {"", 1}},
        {"findresourcehandle", {"", 1}},
        {"loadacceleratorsa", {"Accelerator", 1}},
        {"loadacceleratorsw", {"Accelerator", 1}},
        {"loadbitmapa", {"Bitmap", 1}},
        {"loadbitmapw", {"Bitmap", 1}},
        {"loadcursora", {"", 1}},
        {"loadcursorw", {"", 1}},
        {"loadicona", {"GroupIcon", 1}},
        {"loadiconw", {"GroupIcon", 1}},
        {"loadimagea", {"", 1}},
        {"loadimagew", {"", 1}},
        {"regloadmuistringw", {"MUI", 5}},
        {"loadmenua", {"Menu", 1}},
        {"loadmenuw", {"Menu", 1}},
        {"loadregtypelib", {"", 1}},
        {"loadstringa", {"StringTable", 1}},
        {"loadstringw", {"StringTable", 1}},
        {"loadtypelib", {"", 1}},
        {"loadtypelibex", {"", 1}},
        {"playsoundw", {"WAVE", 0}},
    }};
    const auto found =
        std::find_if(routines.begin(), routines.end(), [&](const auto& item) { return item.first == lower; });
    return found == routines.end() ? std::nullopt : std::optional{found->second};
}

/// Describes how one x64 register alias affects its 64-bit parent register.
struct X64RegisterAlias {
    /// Canonical 64-bit general-purpose register name shared by this alias.
    std::string_view parent;
    /// Whether the alias write establishes every bit of the parent register.
    bool defines_complete_value{};
    /// Whether a 32-bit alias write zero-extends into the parent register.
    bool zero_extends_to_64_bits{};
};

/// Normalizes a Windows x64 general-purpose register spelling and its write semantics.
/// @param text Printed register alias, with optional whitespace or a leading percent sign.
/// @return The canonical parent and write behavior, or no value for an unsupported register.
[[nodiscard]] std::optional<X64RegisterAlias> x64_register_parent(std::string_view text) {
    std::string value{text};
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front())) != 0) {
        value.erase(value.begin());
    }
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back())) != 0) {
        value.pop_back();
    }
    if (value.starts_with("%")) {
        value.erase(value.begin());
    }
    if (value.empty()) {
        return std::nullopt;
    }
    static constexpr std::array<std::pair<std::string_view, std::array<std::string_view, 5>>, 16> aliases{{
        {"rax", {"rax", "eax", "ax", "al", "ah"}},
        {"rbx", {"rbx", "ebx", "bx", "bl", "bh"}},
        {"rcx", {"rcx", "ecx", "cx", "cl", "ch"}},
        {"rdx", {"rdx", "edx", "dx", "dl", "dh"}},
        {"rsi", {"rsi", "esi", "si", "sil", ""}},
        {"rdi", {"rdi", "edi", "di", "dil", ""}},
        {"rbp", {"rbp", "ebp", "bp", "bpl", ""}},
        {"rsp", {"rsp", "esp", "sp", "spl", ""}},
        {"r8", {"r8", "r8d", "r8w", "r8b", ""}},
        {"r9", {"r9", "r9d", "r9w", "r9b", ""}},
        {"r10", {"r10", "r10d", "r10w", "r10b", ""}},
        {"r11", {"r11", "r11d", "r11w", "r11b", ""}},
        {"r12", {"r12", "r12d", "r12w", "r12b", ""}},
        {"r13", {"r13", "r13d", "r13w", "r13b", ""}},
        {"r14", {"r14", "r14d", "r14w", "r14b", ""}},
        {"r15", {"r15", "r15d", "r15w", "r15b", ""}},
    }};
    for (const auto& [parent, names] : aliases) {
        const auto alias = std::find(names.begin(), names.end(), value);
        if (alias != names.end()) {
            // A 32-bit alias defines the whole parent through architectural zero-extension; narrower aliases do not.
            const bool zero_extends = alias == names.begin() + 1;
            const bool defines_complete_value = alias == names.begin() || zero_extends;
            return X64RegisterAlias{parent, defines_complete_value, zero_extends};
        }
    }
    return std::nullopt;
}

/// Removes surrounding whitespace from one assembly operand fragment.
/// @param text Operand text whose leading and trailing whitespace should be ignored.
/// @return A view into `text` without surrounding whitespace; the caller retains ownership.
[[nodiscard]] std::string_view trim_operand_view(std::string_view text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0) {
        text.remove_prefix(1U);
    }
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())) != 0) {
        text.remove_suffix(1U);
    }
    return text;
}

/// Parses the conservative x64 LEA form used for resource IDs: one 64-bit base plus a signed literal.
/// @param operand Printed source operand, including square brackets.
/// @return The canonical base register and signed displacement, or no value for indexed or malformed forms.
[[nodiscard]] std::optional<std::pair<std::string_view, std::int64_t>>
x64_lea_base_displacement(std::string_view operand) {
    operand = trim_operand_view(operand);
    if (operand.size() < 3U || operand.front() != '[' || operand.back() != ']') {
        return std::nullopt;
    }

    const auto expression = trim_operand_view(operand.substr(1U, operand.size() - 2U));
    std::size_t base_end = 0U;
    while (base_end < expression.size()) {
        const auto character = static_cast<unsigned char>(expression[base_end]);
        if (std::isalnum(character) == 0 && expression[base_end] != '%') {
            break;
        }
        ++base_end;
    }
    if (base_end == 0U) {
        return std::nullopt;
    }
    const auto base = x64_register_parent(expression.substr(0U, base_end));
    // Address-size overrides and scaled indexes need distinct arithmetic; reject them until modeled explicitly.
    if (!base || !base->defines_complete_value || base->zero_extends_to_64_bits) {
        return std::nullopt;
    }

    auto displacement_text = trim_operand_view(expression.substr(base_end));
    std::int64_t sign = 1;
    if (!displacement_text.empty()) {
        if (displacement_text.front() == '+') {
            displacement_text.remove_prefix(1U);
        } else if (displacement_text.front() == '-') {
            sign = -1;
            displacement_text.remove_prefix(1U);
        } else {
            return std::nullopt;
        }
        displacement_text = trim_operand_view(displacement_text);

        // Some Intel printers render a negative immediate as `+ -0xNN`; compose both signs without guessing.
        if (!displacement_text.empty() && (displacement_text.front() == '+' || displacement_text.front() == '-')) {
            if (displacement_text.front() == '-') {
                sign = -sign;
            }
            displacement_text.remove_prefix(1U);
            displacement_text = trim_operand_view(displacement_text);
        }
    } else {
        return std::pair{base->parent, std::int64_t{0}};
    }

    std::uint64_t magnitude = 0U;
    int radix = 10;
    if (displacement_text.starts_with("0x") || displacement_text.starts_with("0X")) {
        radix = 16;
        displacement_text.remove_prefix(2U);
    }
    const auto parsed = std::from_chars(displacement_text.data(), displacement_text.data() + displacement_text.size(),
                                        magnitude, radix);
    if (displacement_text.empty() || parsed.ec != std::errc{} ||
        parsed.ptr != displacement_text.data() + displacement_text.size() ||
        magnitude > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
        return std::nullopt;
    }
    const auto signed_displacement = static_cast<std::int64_t>(magnitude) * sign;
    return std::pair{base->parent, signed_displacement};
}

/// Resolves one register value from a bounded, straight-line x64 definition chain.
/// @param context Analysis state containing decoded instructions and their printed operands.
/// @param before Address of the call or definition before which the register value is requested.
/// @param target_register Canonical x64 general-purpose register whose value is required.
/// @param depth Number of register-to-register definitions followed so far.
/// @return A known immediate-derived value, or no value at a clobber, join, unsupported operation, or bound.
[[nodiscard]] std::optional<std::uint64_t> x64_register_value_before(const AnalysisContext& context, Address before,
                                                                     std::string_view target_register,
                                                                     std::size_t depth = 0U) {
    if (depth >= 8U) {
        return std::nullopt;
    }
    const auto& instructions = context.instructions();
    auto instruction = instructions.lower_bound(before);
    std::size_t visited = 0;
    while (instruction != instructions.begin() && visited++ < 256U) {
        --instruction;
        const auto& decoded = instruction->second.instruction;
        if (decoded.flow.kind == sleigh_runtime::FlowKind::call ||
            decoded.flow.kind == sleigh_runtime::FlowKind::conditional_call ||
            decoded.flow.kind == sleigh_runtime::FlowKind::indirect_call ||
            decoded.flow.kind == sleigh_runtime::FlowKind::branch ||
            decoded.flow.kind == sleigh_runtime::FlowKind::conditional_branch ||
            decoded.flow.kind == sleigh_runtime::FlowKind::return_op) {
            // The original follows merged HighFunction definitions; this direct path
            // fails closed at control-flow joins or calls whose clobbers are unknown.
            break;
        }
        if (decoded.operands.empty()) {
            continue;
        }
        const auto destination = x64_register_parent(decoded.operands.front().text);
        if (!destination || destination->parent != target_register) {
            continue;
        }
        const auto mnemonic = lower_copy(decoded.mnemonic);
        if (mnemonic == "cmp" || mnemonic == "test") {
            continue;
        }
        if (!destination->defines_complete_value || decoded.operands.size() < 2U) {
            return std::nullopt;
        }
        const auto& source_operand = decoded.operands[1];
        if (mnemonic.starts_with("mov")) {
            if (source_operand.kind == sleigh_runtime::OperandKind::immediate && source_operand.value) {
                return destination->zero_extends_to_64_bits ? *source_operand.value & 0xffff'ffffULL
                                                            : *source_operand.value;
            }
            const auto source_register = x64_register_parent(source_operand.text);
            if (source_register && source_register->defines_complete_value) {
                // Follow only full-width or zero-extending 32-bit copies; partial source writes leave unknown bits.
                const auto source_value =
                    x64_register_value_before(context, decoded.address, source_register->parent, depth + 1U);
                if (!source_value) {
                    return std::nullopt;
                }
                // Reading or writing a 32-bit alias observes only the low dword before architectural zero-extension.
                return source_register->zero_extends_to_64_bits || destination->zero_extends_to_64_bits
                           ? *source_value & 0xffff'ffffULL
                           : *source_value;
            }
            return std::nullopt;
        }
        if (mnemonic == "xor") {
            const auto source_register = x64_register_parent(source_operand.text);
            if (source_register && source_register->parent == target_register &&
                source_register->defines_complete_value) {
                return 0U;
            }
        }
        if (mnemonic == "lea") {
            const auto expression = x64_lea_base_displacement(source_operand.text);
            if (!expression) {
                return std::nullopt;
            }
            const auto base = x64_register_value_before(context, decoded.address, expression->first, depth + 1U);
            if (!base) {
                return std::nullopt;
            }
            // LEA computes an address value without reading memory; 32-bit destinations then zero-extend it.
            const auto displacement = expression->second;
            const std::uint64_t value = displacement < 0 ? *base - static_cast<std::uint64_t>(-displacement)
                                                         : *base + static_cast<std::uint64_t>(displacement);
            return destination->zero_extends_to_64_bits ? value & 0xffff'ffffULL : value;
        }
        if ((mnemonic == "add" || mnemonic == "sub") && source_operand.kind == sleigh_runtime::OperandKind::immediate &&
            source_operand.value) {
            const auto previous = x64_register_value_before(context, decoded.address, target_register, depth + 1U);
            if (!previous) {
                return std::nullopt;
            }
            // x86 arithmetic wraps at the destination width; 32-bit writes then zero-extend into the x64 register.
            const std::uint64_t value =
                mnemonic == "add" ? *previous + *source_operand.value : *previous - *source_operand.value;
            return destination->zero_extends_to_64_bits ? value & 0xffff'ffffULL : value;
        }
        // Memory loads and other computed definitions remain unknown until a sound transfer is added.
        return std::nullopt;
    }
    return std::nullopt;
}

/// Resolves a Windows x64 API argument from its ABI register and nearby definitions.
/// @param context Analysis state containing decoded instructions before the call.
/// @param source Address of the API call instruction.
/// @param argument_index Zero-based Windows x64 integer/pointer argument position.
/// @return A known argument value, or no value for unsupported positions or ambiguous definitions.
[[nodiscard]] std::optional<std::uint64_t> x64_call_argument(const AnalysisContext& context, Address source,
                                                             std::size_t argument_index) {
    static constexpr std::array<std::string_view, 4> argument_registers{"rcx", "rdx", "r8", "r9"};
    if (argument_index >= argument_registers.size()) {
        return std::nullopt;
    }
    return x64_register_value_before(context, source, argument_registers[argument_index]);
}

/// Resolves a resource argument only when the current PE ABI value is directly known.
[[nodiscard]] std::optional<std::uint64_t> call_argument_constant(const AnalysisContext& context, Address source,
                                                                  std::size_t argument_index) {
    if (context.image().coff_header().machine != pe::Machine::amd64 || !context.image().optional_header().pe32_plus) {
        // Ghidra's script supports every P-code language; the native adapter has a
        // verified direct-constant path for Windows x64 and skips other ABIs for safety.
        return std::nullopt;
    }
    return x64_call_argument(context, source, argument_index);
}

/// Returns the resource leaf's preferred virtual address.
[[nodiscard]] std::optional<Address> resource_address(const AnalysisContext& context, const pe::ResourceLeaf& leaf) {
    const auto address = context.image().rva_to_va(leaf.data_rva);
    return address && context.image().find_memory_region(*address, leaf.size) ? std::optional{*address} : std::nullopt;
}

/// Returns the decoded UTF-16 string-table item address for one resource ID.
[[nodiscard]] std::optional<Address> string_table_address(const AnalysisContext& context, const pe::ResourceLeaf& leaf,
                                                          std::uint64_t resource_id) {
    if (resource_id == 0U || leaf.type.named || leaf.type.id != 6U || leaf.name.named ||
        leaf.name.id != resource_id / 16U + 1U) {
        return std::nullopt;
    }
    const auto base = resource_address(context, leaf);
    const auto payload = context.image().read_resource_payload(leaf);
    if (!base || !payload) {
        return std::nullopt;
    }
    std::size_t offset = 0;
    const auto wanted = resource_id % 16U;
    for (std::uint64_t index = 0; index <= wanted; ++index) {
        if (offset + 2U > payload->size()) {
            return std::nullopt;
        }
        const auto length =
            static_cast<std::size_t>((*payload)[offset]) | (static_cast<std::size_t>((*payload)[offset + 1U]) << 8U);
        if (index == wanted) {
            // Loader-created Ghidra Data uses the string-table slot's length word
            // as the referenceable item address, matching Ghidra's data walk.
            return *base + offset;
        }
        if (length > (payload->size() - offset - 2U) / 2U) {
            return std::nullopt;
        }
        offset += 2U + length * 2U;
    }
    return std::nullopt;
}

/// Finds the payload corresponding to a resource API family and numeric ID.
[[nodiscard]] std::optional<Address> find_resource(const AnalysisContext& context, std::string_view family,
                                                   std::uint64_t resource_id) {
    if (!context.image().resources()) {
        return std::nullopt;
    }
    for (const auto& leaf : context.image().resources()->leaves) {
        if (family == "StringTable") {
            if (const auto address = string_table_address(context, leaf, resource_id)) {
                return address;
            }
            continue;
        }
        if (!leaf.type.named &&
            ((family == "" && leaf.type.id != 6U) || (family == "Dialog" && leaf.type.id == 5U) ||
             (family == "Menu" && leaf.type.id == 4U) || (family == "Accelerator" && leaf.type.id == 9U) ||
             (family == "GroupIcon" && leaf.type.id == 14U) || (family == "Bitmap" && leaf.type.id == 2U) ||
             (family == "WAVE" && leaf.type.id == 11U) || (family == "MUI" && leaf.type.id == 240U)) &&
            !leaf.name.named && leaf.name.id == resource_id) {
            if (const auto address = resource_address(context, leaf)) {
                return address;
            }
        }
    }
    return std::nullopt;
}

/// Returns the external symbol whose IAT address is the supplied call target.
[[nodiscard]] const ExternalSymbol* external_at(const AnalysisContext& context, Address target) {
    const auto symbol = std::find_if(context.external_symbols().begin(), context.external_symbols().end(),
                                     [&](const ExternalSymbol& item) { return item.iat_address == target; });
    return symbol == context.external_symbols().end() ? nullptr : &*symbol;
}

} // namespace

/// Returns the WindowsResourceReference analyzer priority and late-code triggers.
AnalyzerDescriptor WindowsResourceReferenceAnalyzer::descriptor() const {
    return {"WindowsResourceReference",
            900,
            {EventKind::code_added, EventKind::constant_added, EventKind::external_added},
            {}};
}

/// Reproduces the script's resource-family and constant-ID lookup without a decompiler dependency.
void WindowsResourceReferenceAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                               CancellationToken& cancellation) {
    telemetry::Span span{"analyzer.windows_resource_reference", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().windows_resource_reference);
    span.attribute("recode.analyzer.resource_tree_present", context.image().resources().has_value());
    span.attribute("recode.analyzer.machine", pe::machine_name(context.image().coff_header().machine));
    span.attribute("recode.analyzer.pointer_width_bytes",
                   static_cast<std::int64_t>(context.image().optional_header().pe32_plus ? 8U : 4U));
    std::size_t references_inspected{};
    std::size_t external_calls{};
    std::size_t external_targets_unresolved{};
    std::size_t unrecognized_api_families{};
    std::size_t recognized_resource_apis{};
    std::size_t argument_recovery_attempts{};
    std::size_t arguments_unavailable{};
    std::size_t resource_lookup_attempts{};
    std::size_t resource_lookup_hits{};
    std::size_t resource_lookup_misses{};
    std::size_t data_references_added{};
    std::size_t symbols_added{};
    std::size_t bookmarks_added{};
    std::size_t sample_suppressed{};
    std::vector<std::string> samples;
    constexpr std::size_t maximum_samples = 12U;
    bool cancelled = false;
    if (!context.options().windows_resource_reference || !context.image().resources()) {
        span.result(!context.options().windows_resource_reference ? "disabled" : "resource_tree_missing");
        return;
    }
    const auto references = context.references();
    for (const auto& reference : references) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++references_inspected;
        const auto instruction = context.instructions().find(reference.source);
        const bool imported_indirect_call_read =
            reference.kind == ReferenceKind::data && instruction != context.instructions().end() &&
            instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::indirect_call;
        if (reference.kind != ReferenceKind::external && !imported_indirect_call_read) {
            continue;
        }
        ++external_calls;
        const auto* external = external_at(context, reference.target);
        if (!external) {
            ++external_targets_unresolved;
            continue;
        }
        const auto routine = resource_routine(external->name);
        if (!routine) {
            ++unrecognized_api_families;
            continue;
        }
        ++recognized_resource_apis;
        ++argument_recovery_attempts;
        const auto id = call_argument_constant(context, reference.source, routine->argument_index);
        if (!id) {
            ++arguments_unavailable;
            continue;
        }
        ++resource_lookup_attempts;
        const auto target = find_resource(context, routine->family, *id);
        if (!target) {
            ++resource_lookup_misses;
            continue;
        }
        ++resource_lookup_hits;
        data_references_added += context.add_reference(Reference{reference.source, *target, ReferenceKind::data,
                                                                 std::nullopt, std::nullopt, FlowOverride::none, true})
                                     ? 1U
                                     : 0U;
        const std::string symbol_name =
            "Rsrc_" + (routine->family.empty() ? std::string{"resource"} : std::string{routine->family});
        symbols_added += context.add_symbol(
                             SymbolRecord{*target, {}, symbol_name, {}, "windows_resource", false, true})
                             ? 1U
                             : 0U;
        if (context.options().create_analysis_bookmarks) {
            bookmarks_added += context.add_bookmark(
                                   Bookmark{reference.source, "WindowsResourceReference", "Added Resource Reference"})
                                   ? 1U
                                   : 0U;
        }
        if (telemetry::enabled(telemetry::Severity::trace, "analyzer")) {
            if (samples.size() < maximum_samples) {
                std::ostringstream sample;
                sample << "family=" << (routine->family.empty() ? "wildcard" : routine->family) << ";id=" << *id
                       << ";call=0x" << std::hex << std::nouppercase << reference.source << ";target=0x" << *target;
                samples.push_back(sample.str());
            } else {
                ++sample_suppressed;
            }
        }
    }
    span.attribute("recode.analyzer.references_inspected", static_cast<std::int64_t>(references_inspected));
    span.attribute("recode.analyzer.external_calls", static_cast<std::int64_t>(external_calls));
    span.attribute("recode.analyzer.external_targets_unresolved", static_cast<std::int64_t>(external_targets_unresolved));
    span.attribute("recode.analyzer.unrecognized_api_families", static_cast<std::int64_t>(unrecognized_api_families));
    span.attribute("recode.analyzer.recognized_resource_apis", static_cast<std::int64_t>(recognized_resource_apis));
    span.attribute("recode.analyzer.argument_recovery_attempts", static_cast<std::int64_t>(argument_recovery_attempts));
    span.attribute("recode.analyzer.arguments_unavailable", static_cast<std::int64_t>(arguments_unavailable));
    span.attribute("recode.analyzer.resource_lookup_attempts", static_cast<std::int64_t>(resource_lookup_attempts));
    span.attribute("recode.analyzer.resource_lookup_hits", static_cast<std::int64_t>(resource_lookup_hits));
    span.attribute("recode.analyzer.resource_lookup_misses", static_cast<std::int64_t>(resource_lookup_misses));
    span.attribute("recode.analyzer.data_references_added", static_cast<std::int64_t>(data_references_added));
    span.attribute("recode.analyzer.symbols_added", static_cast<std::int64_t>(symbols_added));
    span.attribute("recode.analyzer.bookmarks_added", static_cast<std::int64_t>(bookmarks_added));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : data_references_added != 0U ? "resources_linked" : "no_resource_matches";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : data_references_added != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", "Windows resource reference analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.recognized_resource_apis",
                                               static_cast<std::int64_t>(recognized_resource_apis)},
                              telemetry::Field{"recode.analyzer.arguments_unavailable",
                                               static_cast<std::int64_t>(arguments_unavailable)},
                              telemetry::Field{"recode.analyzer.data_references_added",
                                               static_cast<std::int64_t>(data_references_added)}});
    if (!samples.empty() && telemetry::enabled(telemetry::Severity::trace, "analyzer")) {
        std::string sample_list;
        for (const auto& sample : samples) {
            if (!sample_list.empty()) sample_list.push_back(',');
            sample_list.append(sample);
        }
        telemetry::log(telemetry::Severity::trace, "analyzer", "Capped Windows resource resolution samples",
                       std::array{telemetry::Field{"recode.analyzer.resource_samples", sample_list},
                                  telemetry::Field{"recode.analyzer.samples_suppressed",
                                                   static_cast<std::int64_t>(sample_suppressed)}});
    }
}

} // namespace recode::analyzer
