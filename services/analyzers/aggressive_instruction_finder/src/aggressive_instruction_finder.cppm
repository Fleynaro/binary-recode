// Module purpose: Finds new function starts in executable bytes by combining repeated instruction shapes with bounded
// flow proofs. It owns the late, opt-in candidate search while delegating decoding and listing mutations to the shared
// analyzer context, and preserves the existing one-discovery scheduling contract.
export module analyzer_aggressive_instruction_finder;

import analyzer;
import recode.runtime.telemetry;
import std;

/// Owns the Aggressive Instruction Finder analyzer declaration and implementation.
export namespace recode::analyzer {

namespace telemetry = recode::runtime::telemetry;
class AggressiveInstructionFinderAnalyzer final : public Analyzer {
public:
    /// Returns the late, opt-in aggressive finder contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Searches undefined executable bytes for repeated, valid function starts.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace {

/// Describes the bounded pseudo-flow validation result for one candidate.
struct CandidateProof {
    std::set<Address> instructions;
    std::size_t count{};
    bool adds_information{};
    bool valid{true};
};

/// Builds the masked instruction-byte key used by the original two-instruction hash.
[[nodiscard]] std::vector<std::uint8_t> masked_bytes(const sleigh_runtime::Instruction& instruction) {
    std::vector<std::uint8_t> result = instruction.bytes;
    if (instruction.instruction_mask.size() == 1U && !result.empty()) {
        result[0] &= 0xffU;
        return result;
    }
    if (instruction.instruction_mask.size() == result.size()) {
        for (std::size_t index = 0; index < result.size(); ++index) {
            result[index] &= instruction.instruction_mask[index];
        }
    }
    return result;
}

/// Appends the masked bytes of two adjacent instructions to one hash key.
[[nodiscard]] std::optional<std::vector<std::uint8_t>> start_key(AnalysisContext& context, Address entry) {
    const auto first = context.instructions().find(entry);
    const auto first_decoded =
        first == context.instructions().end()
            ? context.decode(entry)
            : std::expected<sleigh_runtime::Instruction, sleigh_runtime::DecodeError>(first->second.instruction);
    if (!first_decoded || first_decoded->length == 0U ||
        first_decoded->address > std::numeric_limits<Address>::max() - first_decoded->length) {
        return std::nullopt;
    }
    const Address second_address = first_decoded->address + first_decoded->length;
    const auto second = context.instructions().find(second_address);
    const auto second_decoded =
        second == context.instructions().end()
            ? context.decode(second_address)
            : std::expected<sleigh_runtime::Instruction, sleigh_runtime::DecodeError>(second->second.instruction);
    if (!second_decoded || second_decoded->length == 0U) {
        return std::nullopt;
    }
    auto key = masked_bytes(*first_decoded);
    const auto suffix = masked_bytes(*second_decoded);
    key.insert(key.end(), suffix.begin(), suffix.end());
    return key;
}

/// Returns a two-instruction mnemonic/length key for candidate filtering, reusing listing records for known starts.
/// @param context Analysis state providing cached instruction records and decoding for undefined candidate bytes.
/// @param entry Candidate function entry whose first two sequential instructions define its shape.
/// @return A stable mnemonic/length key, or no value when either instruction cannot be decoded safely.
[[nodiscard]] std::optional<std::vector<std::uint8_t>> instruction_shape_key(AnalysisContext& context, Address entry) {
    // Existing function starts have already been decoded by earlier analyzers. Borrow their immutable records so this
    // frequency pass does not pay for a second full Sleigh decode merely to read each mnemonic and length.
    /// Borrows a cached decoded instruction or stores a one-off decode when the address is still undefined.
    /// @param address Exact instruction address to look up or decode.
    /// @param decoded_storage Owns a fallback decode for the lifetime of the returned pointer when no record exists.
    /// @return A stable instruction pointer, or null when decoding the address fails.
    const auto cached_or_decode = [&](Address address, std::optional<sleigh_runtime::Instruction>& decoded_storage)
        -> const sleigh_runtime::Instruction* {
        if (const auto cached = context.instructions().find(address); cached != context.instructions().end()) {
            return &cached->second.instruction;
        }
        auto decoded = context.decode(address);
        if (!decoded) {
            return nullptr;
        }
        decoded_storage.emplace(std::move(*decoded));
        return &*decoded_storage;
    };
    std::optional<sleigh_runtime::Instruction> first_decoded_storage;
    const auto* first = cached_or_decode(entry, first_decoded_storage);
    if (first == nullptr || first->length == 0U ||
        first->length > std::numeric_limits<Address>::max() - first->address) {
        return std::nullopt;
    }
    std::optional<sleigh_runtime::Instruction> second_decoded_storage;
    const auto* second = cached_or_decode(first->address + first->length, second_decoded_storage);
    if (second == nullptr || second->length == 0U) {
        return std::nullopt;
    }
    std::vector<std::uint8_t> result;
    const auto append = [&](const sleigh_runtime::Instruction& instruction) {
        result.insert(result.end(), instruction.mnemonic.begin(), instruction.mnemonic.end());
        result.push_back(0U);
        result.push_back(instruction.length);
    };
    append(*first);
    append(*second);
    return result;
}

/// Resolves a Sleigh flow varnode into a mapped preferred virtual address.
[[nodiscard]] std::optional<Address> flow_target(const AnalysisContext& context,
                                                 const std::optional<sleigh_runtime::Varnode>& target) {
    if (!target) {
        return std::nullopt;
    }
    if (context.image().find_memory_region(target->offset)) {
        return target->offset;
    }
    const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(target->offset));
    if (translated && context.image().find_memory_region(*translated)) {
        return *translated;
    }
    return std::nullopt;
}

/// Reports whether an address is already owned by code or data.
[[nodiscard]] bool is_defined(const AnalysisContext& context, Address address) {
    const auto instruction = context.instructions().upper_bound(address);
    if (instruction != context.instructions().begin()) {
        const auto& [start, record] = *std::prev(instruction);
        if (address < start + record.instruction.length) {
            return true;
        }
    }
    const auto data = context.data().upper_bound(address);
    if (data != context.data().begin()) {
        const auto& [start, record] = *std::prev(data);
        if (address < start + record.size) {
            return true;
        }
    }
    return false;
}

/// Implements ArmAggressiveInstructionFinderAnalyzer's filler-instruction guard.
[[nodiscard]] bool is_arm_filler(const sleigh_runtime::Instruction& instruction) {
    std::string mnemonic = instruction.mnemonic;
    std::transform(mnemonic.begin(), mnemonic.end(), mnemonic.begin(),
                   [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
    if (mnemonic == "nop") {
        return true;
    }
    if (mnemonic != "mov" && mnemonic != "movs") {
        return false;
    }
    if (instruction.operands.size() < 2U) {
        return false;
    }
    std::string left = instruction.operands[0].text;
    std::string right = instruction.operands[1].text;
    std::transform(left.begin(), left.end(), left.begin(),
                   [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
    std::transform(right.begin(), right.end(), right.begin(),
                   [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
    return left == right;
}

/// Returns an instruction key that is stable enough to reject repeated ARM loops.
[[nodiscard]] std::string instruction_identity(const sleigh_runtime::Instruction& instruction) {
    std::ostringstream stream;
    stream << instruction.mnemonic << ':' << instruction.assembly << ':' << instruction.length;
    return stream.str();
}

/// Pseudo-disassembles a candidate with the original 4000-instruction safety bound.
[[nodiscard]] CandidateProof prove_candidate(AnalysisContext& context, Address entry) {
    CandidateProof proof;
    std::deque<Address> work{entry};
    std::set<Address> visited;
    std::map<std::string, std::size_t> duplicate_counts;
    while (!work.empty() && proof.count < 4000U) {
        const Address address = work.front();
        work.pop_front();
        if (!visited.insert(address).second) {
            continue;
        }
        const auto decoded = context.decode(address);
        if (!decoded || decoded->length == 0U) {
            proof.valid = false;
            break;
        }
        if (!decoded->is_x86 && is_arm_filler(*decoded)) {
            proof.valid = false;
            break;
        }
        const auto identity = instruction_identity(*decoded);
        if (++duplicate_counts[identity] > 4U) {
            proof.valid = false;
            break;
        }
        proof.instructions.insert(address);
        ++proof.count;
        const auto kind = decoded->flow.kind;
        if (kind == sleigh_runtime::FlowKind::call || kind == sleigh_runtime::FlowKind::conditional_call ||
            kind == sleigh_runtime::FlowKind::indirect_call) {
            proof.adds_information = true;
        }
        // Ghidra's PseudoDisassembler accepts a terminal instruction before
        // examining its synthetic return target. A RET commonly carries a
        // register/stack target that is not a mapped program address.
        if (decoded->flow.terminal) {
            continue;
        }
        if (const auto target = flow_target(context, decoded->flow.target)) {
            if (kind == sleigh_runtime::FlowKind::branch || kind == sleigh_runtime::FlowKind::conditional_branch ||
                kind == sleigh_runtime::FlowKind::indirect_branch) {
                if (context.instructions().contains(*target)) {
                    proof.adds_information = true;
                }
            }
            work.push_back(*target);
        } else if (decoded->flow.target) {
            proof.valid = false;
            break;
        }
        if (decoded->flow.has_fallthrough || kind == sleigh_runtime::FlowKind::none) {
            if (address > std::numeric_limits<Address>::max() - decoded->length) {
                proof.valid = false;
                break;
            }
            work.push_back(address + decoded->length);
        }
    }
    if (proof.count >= 4000U && !work.empty()) {
        proof.valid = false;
    }
    return proof;
}

/// Returns whether a pseudo-flow body intersects an existing defined data object.
[[nodiscard]] bool body_contains_data(AnalysisContext& context, const std::set<Address>& starts) {
    for (const Address start : starts) {
        const auto instruction = context.instructions().find(start);
        const auto decoded = instruction == context.instructions().end()
                                 ? context.decode(start)
                                 : std::expected<sleigh_runtime::Instruction, sleigh_runtime::DecodeError>(
                                       instruction->second.instruction);
        if (!decoded) {
            continue;
        }
        for (std::size_t offset = 0; offset < decoded->length; ++offset) {
            for (const auto& [data_start, data] : context.data()) {
                if (start + offset >= data_start && start + offset < data_start + data.size) {
                    return true;
                }
            }
        }
    }
    return false;
}

/// Collects repeated two-instruction start keys from already known functions.
[[nodiscard]] std::map<std::vector<std::uint8_t>, std::size_t> function_start_frequencies(AnalysisContext& context) {
    std::map<std::vector<std::uint8_t>, std::size_t> frequencies;
    for (const auto& [entry, function] : context.functions()) {
        static_cast<void>(function);
        const auto key = instruction_shape_key(context, entry);
        if (key) {
            ++frequencies[*key];
        }
    }
    return frequencies;
}

} // namespace

/// Returns the opt-in late byte-analysis contract for Aggressive Instruction Finder.
AnalyzerDescriptor AggressiveInstructionFinderAnalyzer::descriptor() const {
    return {"Aggressive Instruction Finder",
            901,
            {EventKind::memory_added, EventKind::code_added, EventKind::function_added, EventKind::data_added},
            {}};
}

/// Searches undefined executable bytes using repeated starts and conservative pseudo-flow evidence.
void AggressiveInstructionFinderAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                                  CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/prototype/analysis/AggressiveInstructionFinderAnalyzer.java
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/prototype/analysis/ArmAggressiveInstructionFinderAnalyzer.java
    // Relevant methods: added(), checkExecBlocks(), function-start hashing, checkValidARMTMode(),
    // doValidStart(), and the PseudoDisassembler flow processor.
    telemetry::Span span{"analyzer.aggressive_instruction_finder", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().aggressive_instruction_finder);
    span.attribute("recode.analyzer.function_count", static_cast<std::int64_t>(context.functions().size()));
    span.attribute("recode.analyzer.instruction_count", static_cast<std::int64_t>(context.instructions().size()));
    span.attribute("recode.analyzer.minimum_function_threshold",
                   static_cast<std::int64_t>(std::max<std::size_t>(20U, context.options().aggressive_minimum_functions)));
    span.attribute("recode.analyzer.proof_instruction_limit", std::int64_t{4000});
    std::size_t executable_regions = 0;
    std::size_t bytes_scanned = 0;
    std::size_t defined_addresses = 0;
    std::size_t shape_candidates = 0;
    std::size_t frequency_rejections = 0;
    std::size_t proofs_attempted = 0;
    std::size_t invalid_proofs = 0;
    std::size_t short_body_rejections = 0;
    std::size_t data_overlap_rejections = 0;
    std::size_t disassembly_rejections = 0;
    bool candidate_found = false;
    std::string candidate_address;
    std::string gate_result = "ready";
    if (!context.options().aggressive_instruction_finder) {
        gate_result = "disabled";
        span.attribute("recode.analyzer.gate_result", gate_result);
        span.result("disabled");
        telemetry::log(telemetry::Severity::debug, "analyzer", "Aggressive instruction discovery is disabled",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{"disabled"}}});
        return;
    }
    constexpr std::size_t java_minimum_functions = 20U;
    const std::size_t minimum_functions =
        std::max<std::size_t>(java_minimum_functions, context.options().aggressive_minimum_functions);
    span.attribute("recode.analyzer.effective_minimum_function_threshold",
                   static_cast<std::int64_t>(minimum_functions));
    if (context.functions().size() < minimum_functions || context.instructions().empty()) {
        gate_result = context.functions().size() < minimum_functions ? "too_few_functions" : "no_instructions";
        span.attribute("recode.analyzer.gate_result", gate_result);
        span.result(gate_result);
        return;
    }
    const auto frequencies = function_start_frequencies(context);
    if (frequencies.empty()) {
        gate_result = "no_shape_frequency";
        span.attribute("recode.analyzer.gate_result", gate_result);
        span.result(gate_result);
        return;
    }
    for (const auto& region : context.image().memory_regions()) {
        if (cancellation.is_cancelled()) {
            return;
        }
        if (!region.executable || region.size == 0U) {
            continue;
        }
        ++executable_regions;
        for (std::uint64_t offset = 0; offset < region.size; ++offset) {
            if (cancellation.is_cancelled()) {
                return;
            }
            ++bytes_scanned;
            const Address entry = region.start + offset;
            if (is_defined(context, entry)) {
                ++defined_addresses;
                continue;
            }
            const auto key = instruction_shape_key(context, entry);
            if (!key) {
                continue;
            }
            ++shape_candidates;
            const auto frequency = frequencies.find(*key);
            if (frequency == frequencies.end() || frequency->second < 4U) {
                ++frequency_rejections;
                continue;
            }
            ++proofs_attempted;
            const auto proof = prove_candidate(context, entry);
            if (!proof.valid) {
                ++invalid_proofs;
                continue;
            }
            if (proof.count <= 2U) {
                ++short_body_rejections;
                continue;
            }
            if (body_contains_data(context, proof.instructions)) {
                ++data_overlap_rejections;
                continue;
            }
            if (context.disassemble_flow(entry) == 0U) {
                ++disassembly_rejections;
                continue;
            }
            candidate_found = true;
            std::ostringstream address_text;
            address_text << std::hex << std::nouppercase << entry;
            candidate_address = address_text.str();
            if (context.options().create_analysis_bookmarks) {
                static_cast<void>(context.add_bookmark(Bookmark{entry, "Aggressive Instruction Finder", "Found code"}));
            }
            // The Java analyzer schedules the residual undefined set as a
            // one-time follow-up and returns after the first discovery.
            break;
        }
        if (candidate_found || cancellation.is_cancelled()) break;
    }
    span.attribute("recode.analyzer.executable_region_count", static_cast<std::int64_t>(executable_regions));
    span.attribute("recode.analyzer.bytes_considered", static_cast<std::int64_t>(bytes_scanned));
    span.attribute("recode.analyzer.defined_address_rejections", static_cast<std::int64_t>(defined_addresses));
    span.attribute("recode.analyzer.shape_candidates", static_cast<std::int64_t>(shape_candidates));
    span.attribute("recode.analyzer.frequency_rejections", static_cast<std::int64_t>(frequency_rejections));
    span.attribute("recode.analyzer.pseudo_flow_proofs_attempted", static_cast<std::int64_t>(proofs_attempted));
    span.attribute("recode.analyzer.invalid_proofs", static_cast<std::int64_t>(invalid_proofs));
    span.attribute("recode.analyzer.short_body_rejections", static_cast<std::int64_t>(short_body_rejections));
    span.attribute("recode.analyzer.data_overlap_rejections", static_cast<std::int64_t>(data_overlap_rejections));
    span.attribute("recode.analyzer.disassembly_rejections", static_cast<std::int64_t>(disassembly_rejections));
    span.attribute("recode.analyzer.cancelled", cancellation.is_cancelled());
    if (candidate_found) {
        span.attribute("recode.analyzer.candidate_address_hex", "0x" + candidate_address);
        span.attribute("recode.analyzer.gate_result", "candidate_found");
        span.result("candidate_found");
        telemetry::log(telemetry::Severity::info, "analyzer", "Aggressive instruction candidate was materialized",
                       std::array{telemetry::Field{"recode.analyzer.candidate_address_hex",
                                                   std::string{"0x" + candidate_address}},
                                  telemetry::Field{"recode.analyzer.proof_instruction_limit", std::int64_t{4000}}});
    } else {
        span.attribute("recode.analyzer.gate_result", cancellation.is_cancelled() ? "cancelled" : "no_candidate");
        span.result(cancellation.is_cancelled() ? "cancelled" : "no_candidate");
        telemetry::log(telemetry::Severity::debug, "analyzer", "Aggressive instruction scan found no candidate",
                       std::array{telemetry::Field{"recode.analyzer.bytes_considered",
                                                   static_cast<std::int64_t>(bytes_scanned)},
                                  telemetry::Field{"recode.analyzer.proofs_attempted",
                                                   static_cast<std::int64_t>(proofs_attempted)}});
    }
}

} // namespace recode::analyzer
