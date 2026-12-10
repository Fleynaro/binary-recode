export module recode.runtime.program_analysis.source_provider;

// Module purpose: Adapts the indexed project model's persisted Low P-code and function inventory to Global DFG input.
// It deliberately does not invoke High P-code generation or retain a project-wide instruction collection.

import std;
import recode.core;
import recode.core.contracts.global_dfg;
import recode.core.contracts.pcode_decoder;
import recode.core.contracts.project_query;
import recode.observability.telemetry;

export namespace recode::runtime::program_analysis {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace telemetry = recode::observability::telemetry;

/// Bounds one function input before it is handed to the local graph builder.
struct GlobalDfgFunctionSourcePolicy final {
    /// Rejects a function whose address ranges span more bytes than this limit before querying its instructions.
    std::uint64_t maximum_body_span_bytes{64ULL * 1024ULL * 1024ULL};
    /// Rejects an oversized decoded function after the project provider returns its address-bounded rows.
    std::size_t maximum_instructions{250'000U};
    /// Rejects a decoded function whose Low P-code operation count would exceed the reviewed builder working set.
    std::size_t maximum_pcode_operations{2'000'000U};
};

/// Decodes one persisted machine instruction when its snapshot does not yet contain Low P-code.
using GlobalDfgInstructionDecoder =
    std::function<core::Result<core::DecodedInstruction>(const core::Instruction& instruction,
                                                         const core::ProcessorContext& context)>;

/// Reads function metadata and Low P-code snapshots from the current indexed project query.
class GlobalDfgProjectSourceProvider final {
public:
    /// Binds to one immutable project-query view; callers must keep that view alive for each provider operation.
    /// @param query Project query snapshot used for bounded inventory and address-range reads.
    /// @param decode_missing_pcode Decoder callback used only when a persisted instruction has no Low P-code.
    /// @param default_processor_context Architecture defaults used when a Listing row has no local context override.
    explicit GlobalDfgProjectSourceProvider(const contracts::IProjectQuery& query,
                                            GlobalDfgInstructionDecoder decode_missing_pcode = {},
                                            core::ProcessorContext default_processor_context = {})
        : query_{&query}, decode_missing_pcode_{std::move(decode_missing_pcode)},
          default_processor_context_{std::move(default_processor_context)} {}

    /// Returns a keyset-paged project function inventory without loading the full registry.
    /// @param request Stable global function cursor and bounded page size.
    /// @return One validated function page with its persisted row sequences.
    [[nodiscard]] core::Result<contracts::ProjectModelFunctionCursorPage>
    function_page(const contracts::ProjectModelFunctionCursorPageRequest& request) const {
        telemetry::Span span{"program_analysis.source.function_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.analysis.source.page_limit", static_cast<std::int64_t>(request.limit));
        auto page = query_->project_model_function_cursor_page(request);
        if (!page) {
            span.fail(page.error(), "read_function_inventory");
            return std::unexpected(page.error());
        }
        if (const auto valid = contracts::validate_project_model_function_cursor_page(*page, request); !valid) {
            span.fail(valid.error(), "validate_function_inventory_page");
            return std::unexpected(valid.error());
        }
        span.attribute("recode.analysis.source.function_count", static_cast<std::int64_t>(page->functions.size()));
        span.attribute("recode.analysis.source.has_more", page->has_more);
        span.result(page->functions.empty() ? "empty" : page->has_more ? "page_more" : "page_end");
        return page;
    }

    /// Computes the exact event-sequence source revision used by `load_function_input` without decoding P-code.
    /// This is the cheap reuse gate for a prior immutable local graph: the function row and every instruction row
    /// contribute, so a context, byte, instruction, or Low P-code edit invalidates the previous body revision.
    [[nodiscard]] core::Result<std::uint64_t> source_body_revision(const core::FunctionSnapshot& function,
                                                                   std::uint64_t function_row_sequence,
                                                                   GlobalDfgFunctionSourcePolicy policy = {}) const {
        telemetry::Span span{"program_analysis.source.read_body_revision", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.analysis.function_id", function.key.entity.value());
        span.attribute("recode.analysis.function_row_sequence", static_cast<std::int64_t>(function_row_sequence));
        if (!query_ || function.key.entity.empty() || function.external || function.body.empty() ||
            function_row_sequence == 0U || policy.maximum_instructions == 0U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Global DFG reuse revision requires a bounded internal function");
            span.fail(error, "validate_function_revision_request");
            return std::unexpected(std::move(error));
        }
        auto revision = function_row_sequence;
        std::uint64_t instruction_count{};
        std::optional<contracts::ProjectModelAddressCursor> cursor;
        do {
            const contracts::ProjectModelInstructionRangeCursorPageRequest request{
                function.body, cursor, contracts::maximum_project_model_enumeration_page_size};
            const auto page = query_->instructions_in_cursor_page(request);
            if (!page) {
                span.fail(page.error(), "read_function_instruction_revision_page");
                return std::unexpected(page.error());
            }
            if (const auto valid = contracts::validate_project_model_instruction_range_cursor_page(*page, request);
                !valid) {
                span.fail(valid.error(), "validate_instruction_revision_page");
                return std::unexpected(valid.error());
            }
            if (page->instructions.size() >
                policy.maximum_instructions - std::min<std::uint64_t>(instruction_count, policy.maximum_instructions)) {
                auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                               "Function exceeds the configured instruction limit during reuse lookup");
                span.fail(error, "instruction_limit");
                return std::unexpected(error);
            }
            instruction_count += static_cast<std::uint64_t>(page->instructions.size());
            for (const auto row_sequence : page->row_sequences)
                revision = std::max(revision, row_sequence);
            if (!page->has_more)
                break;
            if (!page->next_cursor || (cursor && *page->next_cursor == *cursor)) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Instruction revision page did not advance its address cursor");
                span.fail(error, "validate_instruction_cursor_progress");
                return std::unexpected(error);
            }
            cursor = page->next_cursor;
        } while (true);
        if (instruction_count == 0U) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Function has no persisted instructions for DFG reuse validation");
            span.fail(error, "empty_function_instruction_revision");
            return std::unexpected(error);
        }
        span.attribute("recode.analysis.source.instruction_count", static_cast<std::int64_t>(instruction_count));
        span.attribute("recode.analysis.source.body_revision", static_cast<std::int64_t>(revision));
        span.result("ok");
        return revision;
    }

    /// Builds one canonical Global DFG input from a function's persisted Low P-code instructions.
    /// @param function Function snapshot from this provider's pinned project query view.
    /// @param function_row_sequence Durable event sequence corresponding to this exact function snapshot.
    /// @param policy Per-function resource bounds for body span and returned instruction count.
    /// @return A value-only DFG input suitable for `IGlobalDataFlowService::build_function`.
    /// @errors Returns invalid_argument for external, empty, malformed, or over-budget functions; propagates query
    ///         diagnostics. Missing P-code is retained as source data and is not replaced by High P-code.
    [[nodiscard]] core::Result<contracts::GlobalDfgFunctionInput>
    load_function_input(const core::FunctionSnapshot& function, std::uint64_t function_row_sequence,
                        GlobalDfgFunctionSourcePolicy policy = {}) const {
        telemetry::Span span{"program_analysis.source.load_function_input", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.analysis.function_id", function.key.entity.value());
        span.attribute("recode.analysis.function_row_sequence", static_cast<std::int64_t>(function_row_sequence));
        span.attribute("recode.analysis.source.maximum_instructions",
                       static_cast<std::int64_t>(policy.maximum_instructions));

        if (function.key.entity.empty() || function.key.entry.space.empty() || function.external ||
            function.body.empty() || function_row_sequence == 0U || policy.maximum_body_span_bytes == 0U ||
            policy.maximum_instructions == 0U || policy.maximum_pcode_operations == 0U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Global DFG source requires a bounded, body-backed internal function");
            span.fail(error, "validate_function");
            return std::unexpected(std::move(error));
        }

        std::uint64_t body_span_bytes{};
        for (const auto& range : function.body.ranges()) {
            if (range.start.space.empty() || range.end.space != range.start.space ||
                range.start.offset > range.end.offset) {
                auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                               "Function body contains an invalid source range");
                span.fail(error, "validate_body_range");
                return std::unexpected(std::move(error));
            }
            const auto byte_difference = range.end.offset - range.start.offset;
            if (byte_difference == std::numeric_limits<std::uint64_t>::max()) {
                auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                               "Function body range cannot be represented as a finite byte span");
                span.fail(error, "body_span_overflow");
                return std::unexpected(std::move(error));
            }
            const auto range_bytes = byte_difference + 1U;
            if (body_span_bytes > policy.maximum_body_span_bytes ||
                range_bytes > policy.maximum_body_span_bytes - body_span_bytes) {
                auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                               "Function body exceeds the configured Global DFG source span limit");
                span.fail(error, "body_span_limit");
                return std::unexpected(std::move(error));
            }
            body_span_bytes += range_bytes;
        }

        span.attribute("recode.analysis.source.body_span_bytes", static_cast<std::int64_t>(body_span_bytes));
        std::vector<core::Instruction> instructions;
        instructions.reserve(std::min<std::size_t>(policy.maximum_instructions,
                                                   contracts::maximum_project_model_enumeration_page_size));
        std::optional<contracts::ProjectModelAddressCursor> cursor;
        std::uint64_t body_revision = function_row_sequence;
        std::uint64_t source_pcode_operation_count{};
        std::uint64_t decoded_missing_pcode_count{};
        do {
            const contracts::ProjectModelInstructionRangeCursorPageRequest request{
                function.body, cursor, contracts::maximum_project_model_enumeration_page_size};
            auto page = query_->instructions_in_cursor_page(request);
            if (!page) {
                span.fail(page.error(), "read_function_instruction_page");
                return std::unexpected(page.error());
            }
            if (const auto valid = contracts::validate_project_model_instruction_range_cursor_page(*page, request);
                !valid) {
                span.fail(valid.error(), "validate_function_instruction_page");
                return std::unexpected(valid.error());
            }
            if (page->instructions.size() > policy.maximum_instructions -
                                                   std::min(instructions.size(), policy.maximum_instructions)) {
                auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                               "Function body exceeds the configured decoded instruction limit");
                span.fail(error, "instruction_limit");
                return std::unexpected(std::move(error));
            }
            for (std::size_t index{}; index < page->instructions.size(); ++index) {
                auto& instruction = page->instructions[index];
                body_revision = std::max(body_revision, page->row_sequences[index]);
                if (instruction.key.address.space.empty() || instruction.key.entity.empty() ||
                    instruction.length == 0U ||
                    (!instruction.bytes.empty() && instruction.bytes.size() != instruction.length) ||
                    (!instruction.pcode.instruction.space.empty() &&
                     instruction.pcode.instruction != instruction.key.address)) {
                    auto error = core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "Function instruction snapshot has inconsistent address, byte, or Low P-code identity");
                    span.fail(error, "validate_instruction_identity");
                    return std::unexpected(std::move(error));
                }
                if (instruction.pcode.operations.empty()) {
                    if (!decode_missing_pcode_) {
                        auto error = core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Project instruction has no persisted Low P-code and no decoder is configured");
                        span.fail(error, "missing_low_pcode_decoder");
                        return std::unexpected(std::move(error));
                    }
                    if (instruction.bytes.size() != instruction.length) {
                        auto error = core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Instruction without Low P-code has no complete persisted byte sequence to decode");
                        span.fail(error, "missing_instruction_bytes");
                        return std::unexpected(std::move(error));
                    }
                    auto effective_context = default_processor_context_;
                    for (const auto& [name, value] : page->processor_contexts[index].values) {
                        const auto existing = std::ranges::find_if(
                            effective_context.values, [&](const auto& field) { return field.first == name; });
                        if (existing == effective_context.values.end())
                            effective_context.values.emplace_back(name, value);
                        else
                            existing->second = value;
                    }
                    auto decoded = decode_missing_pcode_(instruction, effective_context);
                    if (!decoded) {
                        span.fail(decoded.error(), "decode_missing_low_pcode");
                        return std::unexpected(decoded.error());
                    }
                    if (decoded->address != instruction.key.address.offset ||
                        decoded->length != instruction.length || decoded->bytes != instruction.bytes.values()) {
                        std::string input_bytes_hex;
                        for (const auto byte : instruction.bytes.values())
                            input_bytes_hex += std::format("{:02x}", byte);
                        auto error = core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            std::format("Decoded Low P-code identity mismatch at {}: address 0x{:x} vs 0x{:x}, "
                                        "length {} vs {}, byte counts {} vs {}, mnemonic '{}' vs '{}'",
                                        core::format_address(instruction.key.address), instruction.key.address.offset,
                                        decoded->address, instruction.length, decoded->length,
                                        instruction.bytes.size(), decoded->bytes.size(), instruction.mnemonic,
                                        decoded->mnemonic) + std::format(", bytes {}, assembly '{}' vs '{}'",
                                                                         input_bytes_hex, instruction.assembly,
                                                                         decoded->assembly));
                        error.message += std::format("; processor context fields {} (default {} + local {})",
                                                     effective_context.values.size(),
                                                     default_processor_context_.values.size(),
                                                     page->processor_contexts[index].values.size());
                        span.fail(error, "validate_decoded_instruction_identity");
                        return std::unexpected(std::move(error));
                    }
                    instruction.pcode.instruction = instruction.key.address;
                    instruction.pcode.operations = std::move(decoded->pcode);
                    ++decoded_missing_pcode_count;
                } else {
                    instruction.pcode.instruction = instruction.key.address;
                }
                if (instruction.pcode.operations.size() > policy.maximum_pcode_operations -
                                                               std::min<std::size_t>(
                                                                   static_cast<std::size_t>(source_pcode_operation_count),
                                                                   policy.maximum_pcode_operations)) {
                    auto error = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Function body exceeds the configured Low P-code operation limit");
                    span.fail(error, "pcode_operation_limit");
                    return std::unexpected(std::move(error));
                }
                source_pcode_operation_count += instruction.pcode.operations.size();
                instructions.push_back(std::move(instruction));
            }
            if (!page->has_more)
                break;
            if (!page->next_cursor || (cursor && *page->next_cursor == *cursor)) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Function instruction page did not advance its exclusive cursor");
                span.fail(error, "validate_instruction_cursor_progress");
                return std::unexpected(std::move(error));
            }
            cursor = std::move(page->next_cursor);
        } while (true);
        span.attribute("recode.analysis.source.instruction_count", static_cast<std::int64_t>(instructions.size()));
        span.attribute("recode.analysis.source.decoded_missing_pcode_count",
                       static_cast<std::int64_t>(decoded_missing_pcode_count));
        if (instructions.empty()) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Function body contains no persisted decoded instructions");
            span.fail(error, "empty_function_body");
            return std::unexpected(std::move(error));
        }

        const auto owned_indices = core::instruction_indices_in_function(function, instructions);
        if (owned_indices.size() != instructions.size()) {
            auto error = core::Error::make(core::DiagnosticCode::resource_mismatch,
                                           "Project query returned an instruction outside the requested function body");
            span.fail(error, "validate_instruction_ownership");
            return std::unexpected(std::move(error));
        }

        contracts::GlobalDfgFunctionInput input;
        input.function = function;
        input.instructions = std::move(instructions);
        input.body_revision = std::max<std::uint64_t>(body_revision, 1U);
        input.cfg_successors_complete = true;

        std::uint64_t instruction_byte_count{};
        for (const auto& instruction : input.instructions) {
            instruction_byte_count += instruction.bytes.size();
        }
        span.attribute("recode.analysis.source.pcode_operation_count",
                       static_cast<std::int64_t>(source_pcode_operation_count));
        span.attribute("recode.analysis.source.instruction_byte_count",
                       static_cast<std::int64_t>(instruction_byte_count));
        span.attribute("recode.analysis.source.body_revision", static_cast<std::int64_t>(input.body_revision));
        span.result("ok");
        return input;
    }

private:
    /// Non-owning pinned query view; no project-wide model copy is retained by the provider.
    const contracts::IProjectQuery* query_{};
    /// Decoder callback captured from the project lifecycle; missing persisted P-code is decoded without mutation.
    GlobalDfgInstructionDecoder decode_missing_pcode_;
    /// Architecture defaults required for deterministic decoding when a row has no local context override.
    core::ProcessorContext default_processor_context_;
};

} // namespace recode::runtime::program_analysis
