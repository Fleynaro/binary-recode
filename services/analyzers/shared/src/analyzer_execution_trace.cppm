// Module purpose: This module writes opt-in JSON Lines traces for analyzer scheduler invocations and their observable
// context mutations, candidate decisions, and bounded work checkpoints.
export module analyzer_execution_trace;

import analyzer_context;
import analyzer_types;
import std;

export namespace recode::analyzer {

/// One bounded artifact-family count at an analyzer callback boundary.
struct AnalyzerTraceArtifactCount {
    /// Stable machine-readable family name.
    std::string_view family;
    /// Current family cardinality.
    std::uint64_t count{};
};

/// Writes one shared invocation stream and a detailed JSONL file for each analyzer scheduler callback.
///
/// Tracing is opt-in through `RECODE_ANALYZER_JSONL_TRACE_DIR`. The writer streams records to disk and does not retain
/// event address arrays after the corresponding row is written.
class AnalyzerJsonlTrace final {
public:
    /// Creates a uniquely named run directory beneath the supplied root and opens its shared invocation stream.
    /// @param root Directory beneath which this analysis run receives a new `run-*` folder.
    /// @throws std::runtime_error When a directory or trace file cannot be created.
    explicit AnalyzerJsonlTrace(std::filesystem::path root) : root_(std::filesystem::absolute(root).lexically_normal()) {
        std::error_code error;
        std::filesystem::create_directories(root_, error);
        if (error) {
            throw std::runtime_error("Cannot create analyzer JSONL trace root: " + error.message());
        }

        const auto epoch_milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
                                            std::chrono::system_clock::now().time_since_epoch())
                                            .count();
        for (std::uint64_t suffix = 0U; suffix < 10000U; ++suffix) {
            const auto candidate = root_ / std::format("run-{}-{}", epoch_milliseconds, suffix);
            error.clear();
            if (std::filesystem::create_directory(candidate, error)) {
                run_directory_ = candidate;
                break;
            }
            if (error && error != std::errc::file_exists) {
                throw std::runtime_error("Cannot create analyzer JSONL run directory: " + error.message());
            }
        }
        if (run_directory_.empty()) {
            throw std::runtime_error("Cannot allocate a unique analyzer JSONL run directory.");
        }
        run_id_ = run_directory_.filename().string();
        std::filesystem::create_directory(run_directory_ / "details", error);
        if (error) {
            throw std::runtime_error("Cannot create analyzer JSONL details directory: " + error.message());
        }
        invocation_stream_.open(run_directory_ / "analyzer-invocations.jsonl", std::ios::binary | std::ios::trunc);
        if (!invocation_stream_) {
            throw std::runtime_error("Cannot open analyzer JSONL invocation stream.");
        }
    }

    AnalyzerJsonlTrace(const AnalyzerJsonlTrace&) = delete;
    AnalyzerJsonlTrace& operator=(const AnalyzerJsonlTrace&) = delete;
    AnalyzerJsonlTrace(AnalyzerJsonlTrace&&) = delete;
    AnalyzerJsonlTrace& operator=(AnalyzerJsonlTrace&&) = delete;

    /// Enables tracing only when its directory environment variable is nonempty.
    /// @return A configured writer, or null when tracing is disabled.
    /// @throws std::runtime_error When the configured directory cannot be initialized.
    [[nodiscard]] static std::unique_ptr<AnalyzerJsonlTrace> from_environment() {
        const char* const value = std::getenv("RECODE_ANALYZER_JSONL_TRACE_DIR");
        if (value == nullptr || std::string_view{value}.empty()) {
            return {};
        }
        return std::make_unique<AnalyzerJsonlTrace>(std::filesystem::path{value});
    }

    /// Opens a per-invocation detail file and writes exact analyzer inputs to the shared stream.
    /// @param analyzer Stable display name from the registered descriptor.
    /// @param priority Scheduler priority; lower values run first.
    /// @param triggers Event families subscribed by this analyzer.
    /// @param callback_methods Virtual callback methods invoked for this coalesced scheduler task.
    /// @param input_events Exact point addresses and inclusive address ranges delivered by the scheduler.
    /// @param artifacts_before Context artifact counts sampled immediately before the callback.
    /// @param cache_preferred True when the scheduler selected its preferred cache phase queue.
    /// @return Monotonic invocation ID, or zero after a trace-write failure.
    std::uint64_t begin_invocation(std::string_view analyzer, std::int32_t priority,
                                   std::span<const EventKind> triggers,
                                   std::span<const std::string_view> callback_methods,
                                   std::span<const AnalysisEvent> input_events,
                                   std::span<const AnalyzerTraceArtifactCount> artifacts_before,
                                   bool cache_preferred) {
        if (failure_ || active_invocation_id_ != 0U) {
            if (!failure_) {
                fail("Nested analyzer trace invocations are not supported.");
            }
            return 0U;
        }

        active_invocation_id_ = next_invocation_id_++;
        active_analyzer_.assign(analyzer);
        detail_sequence_ = 0U;
        mutation_counts_.clear();
        active_detail_name_ = std::format("details/{:08}_{}.jsonl", active_invocation_id_, filename_slug(analyzer));
        active_detail_stream_.open(run_directory_ / active_detail_name_, std::ios::binary | std::ios::trunc);
        if (!active_detail_stream_) {
            fail("Cannot open an analyzer invocation detail file.");
            active_invocation_id_ = 0U;
            return 0U;
        }

        const std::uint64_t input_address_count = address_set_cardinality(input_events);
        write_detail_record("invocation_started", [&](std::ostream& output) {
            output << ",\"analyzer\":";
            write_string(output, analyzer);
            output << ",\"priority\":" << priority << ",\"callback_methods\":";
            write_string_array(output, callback_methods);
            output << ",\"input_event_count\":" << input_events.size()
                   << ",\"input_address_count\":" << input_address_count
                   << ",\"cache_preferred\":" << (cache_preferred ? "true" : "false")
                   << ",\"artifacts_before\":";
            write_counts(output, artifacts_before);
        });
        if (!failure_) {
            write_invocation_start(analyzer, priority, triggers, callback_methods, input_events, input_address_count,
                                   artifacts_before, cache_preferred);
        }
        if (failure_) {
            active_detail_stream_.close();
            active_invocation_id_ = 0U;
            return 0U;
        }
        ++invocation_count_;
        return active_invocation_id_;
    }

    /// Records one committed context mutation while an analyzer callback is active.
    void record_mutation(const AnalysisContext& context, const AnalysisMutation& mutation) noexcept {
        if (!is_active()) {
            return;
        }
        ++mutation_counts_[std::string{event_kind_name(mutation.kind)}];
        write_detail_record("mutation", [&](std::ostream& output) {
            output << ",\"event_kind\":";
            write_string(output, event_kind_name(mutation.kind));
            output << ",\"address\":";
            write_address(output, mutation.address);
            output << ",\"sequence\":" << mutation.sequence << ",\"removed\":"
                   << (mutation.removed ? "true" : "false");
            if (mutation.external_space_address) {
                output << ",\"address_space\":\"EXTERNAL\"";
            }
            if (mutation.kind == EventKind::function_added || mutation.kind == EventKind::function_changed) {
                if (const Function* function = context.function_at(mutation.address); function != nullptr) {
                    output << ",\"function_name\":";
                    write_string(output, function->name);
                    output << ",\"is_external\":" << (function->external ? "true" : "false");
                } else if (mutation.external_space_address && mutation.external_function_name) {
                    output << ",\"function_name\":";
                    write_string(output, *mutation.external_function_name);
                    output << ",\"is_external\":true";
                }
            }
            if (mutation.address_end) {
                output << ",\"address_end\":";
                write_address(output, *mutation.address_end);
            }
            if (mutation.reference_target) {
                output << ",\"target\":";
                write_address(output, *mutation.reference_target);
                output << ",\"reference_kind\":";
                write_string(output, reference_kind_name(*mutation.reference_kind));
                output << ",\"operand_index\":";
                if (mutation.reference_operand_index) {
                    output << *mutation.reference_operand_index;
                } else {
                    output << "null";
                }
                output << ",\"access\":";
                write_string(output, reference_access_name(*mutation.reference_access));
            }
        });
    }

    /// Records one function-candidate acceptance, rejection, or deferral decision.
    void record_candidate_decision(Address entry, std::string_view producer, std::string_view outcome,
                                   std::string_view reason, std::optional<Address> conflicting_owner) noexcept {
        if (!is_active()) {
            return;
        }
        write_detail_record("function_candidate_decision", [&](std::ostream& output) {
            output << ",\"entry\":";
            write_address(output, entry);
            output << ",\"producer\":";
            write_string(output, producer);
            output << ",\"outcome\":";
            write_string(output, outcome);
            output << ",\"reason\":";
            write_string(output, reason);
            output << ",\"conflicting_owner\":";
            if (conflicting_owner) {
                write_address(output, *conflicting_owner);
            } else {
                output << "null";
            }
        });
    }

    /// Records an analyzer-internal traversal or bounded work checkpoint.
    void record_work_progress(const AnalyzerWorkProgressSnapshot& progress) noexcept {
        if (!is_active()) {
            return;
        }
        write_detail_record("work_progress", [&](std::ostream& output) {
            output << ",\"analyzer\":";
            write_string(output, progress.analyzer);
            output << ",\"phase\":";
            write_string(output, progress.phase);
            output << ",\"completed\":" << progress.completed << ",\"total\":" << progress.total
                   << ",\"instructions_examined\":" << progress.instructions_examined
                   << ",\"references_examined\":" << progress.references_examined
                   << ",\"functions_examined\":" << progress.functions_examined
                   << ",\"is_final\":" << (progress.is_final ? "true" : "false");
        });
    }

    /// Completes the detail file and publishes exact outputs to the shared invocation stream.
    /// @param output_events Events queued by this callback before the next manager dispatch.
    /// @param artifacts_after Context artifact counts sampled after the callback.
    /// @param elapsed_microseconds Callback wall duration, excluding scheduler accounting.
    /// @param outcome Stable result label such as `completed`, `cancelled`, or `failed`.
    /// @param error Optional callback error detail; empty on a successful return.
    void finish_invocation(std::span<const AnalysisEvent> output_events,
                           std::span<const AnalyzerTraceArtifactCount> artifacts_after,
                           std::uint64_t elapsed_microseconds, std::string_view outcome,
                           std::string_view error = {}) noexcept {
        if (!is_active()) {
            return;
        }
        const std::string_view detail_name = active_detail_name_;
        write_detail_record("invocation_finished", [&](std::ostream& output) {
            output << ",\"outcome\":";
            write_string(output, outcome);
            output << ",\"elapsed_microseconds\":" << elapsed_microseconds << ",\"output_event_count\":"
                   << output_events.size() << ",\"artifacts_after\":";
            write_counts(output, artifacts_after);
            if (!error.empty()) {
                output << ",\"error\":";
                write_string(output, error);
            }
        });
        active_detail_stream_.close();
        if (active_detail_stream_.fail() && !failure_) {
            fail("Failed to close an analyzer invocation detail file.");
        }
        if (!failure_) {
            write_invocation_finish(detail_name, output_events, artifacts_after,
                                    elapsed_microseconds, outcome, error);
            invocation_stream_.flush();
            if (!invocation_stream_ && !failure_) {
                fail("Failed while flushing the analyzer invocation stream.");
            }
        }
        active_invocation_id_ = 0U;
        active_analyzer_.clear();
        active_detail_name_.clear();
        mutation_counts_.clear();
    }

    /// Returns the absolute directory containing this run's shared and detail files.
    [[nodiscard]] const std::filesystem::path& run_directory() const noexcept {
        return run_directory_;
    }

    /// Returns the number of invocations whose start records were successfully opened.
    [[nodiscard]] std::size_t invocation_count() const noexcept {
        return invocation_count_;
    }

    /// Returns the first writer failure, if any.
    [[nodiscard]] const std::optional<std::string>& failure_message() const noexcept {
        return failure_;
    }

private:
    /// Computes the unique address-set cardinality without expanding ranges into individual addresses.
    /// External ranges remain separate from PE memory ranges because their numeric offsets may overlap RAM VAs.
    [[nodiscard]] static std::uint64_t address_set_cardinality(std::span<const AnalysisEvent> events) {
        const auto merge_ranges = [](std::vector<AddressRange> ranges) {
            std::ranges::sort(ranges, [](const AddressRange& left, const AddressRange& right) {
                return std::tie(left.start, left.end) < std::tie(right.start, right.end);
            });
            std::vector<AddressRange> merged;
            merged.reserve(ranges.size());
            for (const AddressRange& range : ranges) {
                if (range.start > range.end) {
                    continue;
                }
                if (merged.empty()) {
                    merged.push_back(range);
                    continue;
                }
                AddressRange& last = merged.back();
                const bool touches = range.start <= last.end ||
                                     (last.end != std::numeric_limits<Address>::max() &&
                                      range.start == last.end + 1U);
                if (touches) {
                    last.end = std::max(last.end, range.end);
                } else {
                    merged.push_back(range);
                }
            }
            return merged;
        };
        const auto ranges_cardinality = [](std::span<const AddressRange> ranges) {
            std::uint64_t cardinality{};
            for (const AddressRange& range : ranges) {
                const Address width = range.end - range.start;
                const std::uint64_t length = width == std::numeric_limits<Address>::max()
                                                 ? std::numeric_limits<std::uint64_t>::max()
                                                 : static_cast<std::uint64_t>(width) + 1U;
                if (length > std::numeric_limits<std::uint64_t>::max() - cardinality) {
                    return std::numeric_limits<std::uint64_t>::max();
                }
                cardinality += length;
            }
            return cardinality;
        };
        const auto contains = [](std::span<const AddressRange> ranges, Address address) {
            const auto after = std::upper_bound(ranges.begin(), ranges.end(), address,
                                                [](Address value, const AddressRange& range) {
                                                    return value < range.start;
                                                });
            if (after == ranges.begin()) {
                return false;
            }
            const AddressRange& candidate = *std::prev(after);
            return address <= candidate.end;
        };

        std::vector<AddressRange> memory_ranges;
        std::vector<AddressRange> external_ranges;
        std::vector<Address> point_addresses;
        for (const AnalysisEvent& event : events) {
            memory_ranges.insert(memory_ranges.end(), event.memory_ranges.begin(), event.memory_ranges.end());
            external_ranges.insert(external_ranges.end(), event.external_memory_ranges.begin(),
                                   event.external_memory_ranges.end());
            point_addresses.insert(point_addresses.end(), event.addresses.begin(), event.addresses.end());
        }
        const auto merged_memory_ranges = merge_ranges(std::move(memory_ranges));
        const auto merged_external_ranges = merge_ranges(std::move(external_ranges));
        std::ranges::sort(point_addresses);
        point_addresses.erase(std::unique(point_addresses.begin(), point_addresses.end()), point_addresses.end());

        std::uint64_t cardinality = ranges_cardinality(merged_memory_ranges);
        const std::uint64_t external_cardinality = ranges_cardinality(merged_external_ranges);
        if (external_cardinality > std::numeric_limits<std::uint64_t>::max() - cardinality) {
            return std::numeric_limits<std::uint64_t>::max();
        }
        cardinality += external_cardinality;
        for (const Address address : point_addresses) {
            if (contains(merged_memory_ranges, address) || contains(merged_external_ranges, address)) {
                continue;
            }
            if (cardinality == std::numeric_limits<std::uint64_t>::max()) {
                return cardinality;
            }
            ++cardinality;
        }
        return cardinality;
    }

    [[nodiscard]] bool is_active() const noexcept {
        return active_invocation_id_ != 0U && active_detail_stream_.is_open() && !failure_;
    }

    static void write_string(std::ostream& output, std::string_view value) {
        constexpr char hex[] = "0123456789ABCDEF";
        output.put('"');
        for (const unsigned char byte : value) {
            switch (byte) {
                case '"': output << "\\\""; break;
                case '\\': output << "\\\\"; break;
                case '\b': output << "\\b"; break;
                case '\f': output << "\\f"; break;
                case '\n': output << "\\n"; break;
                case '\r': output << "\\r"; break;
                case '\t': output << "\\t"; break;
                default:
                    if (byte < 0x20U) {
                        output << "\\u00" << hex[(byte >> 4U) & 0x0fU] << hex[byte & 0x0fU];
                    } else {
                        output.put(static_cast<char>(byte));
                    }
                    break;
            }
        }
        output.put('"');
    }

    static void write_address(std::ostream& output, Address address) {
        std::format_to(std::ostreambuf_iterator<char>{output}, "\"0x{:X}\"", address);
    }

    template <typename Range>
    static void write_string_array(std::ostream& output, const Range& values) {
        output.put('[');
        bool first = true;
        for (const auto& value : values) {
            if (!first) {
                output.put(',');
            }
            first = false;
            write_string(output, value);
        }
        output.put(']');
    }

    template <typename Range>
    static void write_counts(std::ostream& output, const Range& counts) {
        output.put('{');
        bool first = true;
        for (const auto& count : counts) {
            if (!first) {
                output.put(',');
            }
            first = false;
            write_string(output, count.family);
            output.put(':');
            output << count.count;
        }
        output.put('}');
    }

    static void write_event(std::ostream& output, const AnalysisEvent& event) {
        output << "{\"kind\":";
        write_string(output, event_kind_name(event.kind));
        output << ",\"removed\":" << (event.removed ? "true" : "false")
               << ",\"sequence\":" << event.sequence << ",\"last_sequence\":" << event.last_sequence
               << ",\"source_event_count\":" << event.source_event_count
               << ",\"minimum_analyzer_priority\":" << event.minimum_analyzer_priority << ",\"addresses\":[";
        for (std::size_t index = 0U; index < event.addresses.size(); ++index) {
            if (index != 0U) {
                output.put(',');
            }
            write_address(output, event.addresses[index]);
        }
        output << "],\"address_batches\":[";
        for (std::size_t index = 0U; index < event.address_batches.size(); ++index) {
            if (index != 0U) {
                output.put(',');
            }
            const auto& batch = event.address_batches[index];
            output << "{\"first_address_index\":" << batch.first_address_index
                   << ",\"address_count\":" << batch.address_count << ",\"first_sequence\":"
                   << batch.first_sequence << ",\"last_sequence\":" << batch.last_sequence << '}';
        }
        output << "],\"memory_ranges\":[";
        bool first_memory_range = true;
        const auto write_memory_range = [&output, &first_memory_range](const AddressRange& range) {
            if (!first_memory_range) {
                output.put(',');
            }
            first_memory_range = false;
            output << "{\"start\":";
            write_address(output, range.start);
            output << ",\"end\":";
            write_address(output, range.end);
            output.put('}');
        };
        // Ghidra's AddressSet orders EXTERNAL_SPACE before the PE's RAM ranges. Preserve that flattened order
        // in the shared oracle trace format while keeping external ranges separate for native analyzers.
        for (const AddressRange& range : event.external_memory_ranges) {
            write_memory_range(range);
        }
        for (const AddressRange& range : event.memory_ranges) {
            write_memory_range(range);
        }
        output << "]}";
    }

    static void write_event_array(std::ostream& output, std::span<const AnalysisEvent> events) {
        output.put('[');
        for (std::size_t index = 0U; index < events.size(); ++index) {
            if (index != 0U) {
                output.put(',');
            }
            write_event(output, events[index]);
        }
        output.put(']');
    }

    static void write_kind_count_object(std::ostream& output,
                                        const std::map<std::string, std::uint64_t, std::less<>>& counts) {
        output.put('{');
        bool first = true;
        for (const auto& [kind, count] : counts) {
            if (!first) {
                output.put(',');
            }
            first = false;
            write_string(output, kind);
            output.put(':');
            output << count;
        }
        output.put('}');
    }

    static std::string_view event_kind_name(EventKind kind) noexcept {
        switch (kind) {
            case EventKind::memory_added: return "memory_added";
            case EventKind::external_added: return "external_added";
            case EventKind::external_changed: return "external_changed";
            case EventKind::external_entry_added: return "external_entry_added";
            case EventKind::code_added: return "code_added";
            case EventKind::data_added: return "data_added";
            case EventKind::data_archive_added: return "data_archive_added";
            case EventKind::address_table_added: return "address_table_added";
            case EventKind::embedded_media_added: return "embedded_media_added";
            case EventKind::symbol_added: return "symbol_added";
            case EventKind::pdb_symbol_added: return "pdb_symbol_added";
            case EventKind::pdb_type_added: return "pdb_type_added";
            case EventKind::reference_added: return "reference_added";
            case EventKind::function_added: return "function_added";
            case EventKind::function_changed: return "function_changed";
            case EventKind::flow_changed: return "flow_changed";
            case EventKind::constant_added: return "constant_added";
            case EventKind::function_name_changed: return "function_name_changed";
            case EventKind::function_body_changed: return "function_body_changed";
            case EventKind::function_modifier_changed: return "function_modifier_changed";
        }
        return "unknown";
    }

    static std::string_view reference_kind_name(ReferenceKind kind) noexcept {
        switch (kind) {
            case ReferenceKind::fallthrough: return "FALL_THROUGH";
            case ReferenceKind::conditional_jump: return "CONDITIONAL_JUMP";
            case ReferenceKind::unconditional_jump: return "UNCONDITIONAL_JUMP";
            case ReferenceKind::conditional_call: return "CONDITIONAL_CALL";
            case ReferenceKind::unconditional_call: return "UNCONDITIONAL_CALL";
            case ReferenceKind::computed_jump: return "COMPUTED_JUMP";
            case ReferenceKind::computed_call: return "COMPUTED_CALL";
            case ReferenceKind::data: return "DATA";
            case ReferenceKind::scalar: return "SCALAR";
            case ReferenceKind::stack: return "STACK";
            case ReferenceKind::external: return "EXTERNAL";
            case ReferenceKind::parameter: return "PARAM";
            case ReferenceKind::indirection: return "INDIRECTION";
        }
        return "UNKNOWN";
    }

    static std::string_view reference_access_name(ReferenceAccess access) noexcept {
        switch (access) {
            case ReferenceAccess::unspecified: return "unspecified";
            case ReferenceAccess::read: return "read";
            case ReferenceAccess::write: return "write";
            case ReferenceAccess::read_write: return "read_write";
        }
        return "unspecified";
    }

    static std::string filename_slug(std::string_view value) {
        std::string slug;
        slug.reserve(std::min<std::size_t>(value.size(), 64U));
        for (const unsigned char character : value) {
            if (slug.size() == 64U) {
                break;
            }
            slug.push_back(std::isalnum(character) != 0 ? static_cast<char>(std::tolower(character)) : '_');
        }
        while (!slug.empty() && slug.back() == '_') {
            slug.pop_back();
        }
        return slug.empty() ? "analyzer" : slug;
    }

    template <typename Writer>
    void write_detail_record(std::string_view record_type, Writer&& writer) noexcept {
        if (failure_ || !active_detail_stream_.is_open()) {
            return;
        }
        try {
            auto& output = active_detail_stream_;
            output << "{\"schema_version\":1,\"run_id\":";
            write_string(output, run_id_);
            output << ",\"invocation_id\":" << active_invocation_id_ << ",\"sequence\":"
                   << ++detail_sequence_ << ",\"record_type\":";
            write_string(output, record_type);
            writer(output);
            output << "}\n";
            if (!output) {
                fail("Failed while writing an analyzer invocation detail record.");
            } else {
            }
        } catch (const std::exception& error) {
            fail(std::string{"Failed while writing an analyzer invocation detail record: "} + error.what());
        } catch (...) {
            fail("Failed while writing an analyzer invocation detail record.");
        }
    }

    void write_invocation_start(std::string_view analyzer, std::int32_t priority,
                                std::span<const EventKind> triggers,
                                std::span<const std::string_view> callback_methods,
                                std::span<const AnalysisEvent> input_events, std::uint64_t input_address_count,
                                std::span<const AnalyzerTraceArtifactCount> artifacts_before,
                                bool cache_preferred) noexcept {
        write_invocation_row([&](std::ostream& output) {
            output << ",\"record_type\":\"analyzer_invocation_started\",\"analyzer\":";
            write_string(output, analyzer);
            output << ",\"priority\":" << priority << ",\"trigger_kinds\":[";
            for (std::size_t index = 0U; index < triggers.size(); ++index) {
                if (index != 0U) {
                    output.put(',');
                }
                write_string(output, event_kind_name(triggers[index]));
            }
            output << "],\"callback_methods\":";
            write_string_array(output, callback_methods);
            output << ",\"cache_preferred\":" << (cache_preferred ? "true" : "false")
                   << ",\"detail_file\":";
            write_string(output, active_detail_name_);
            output << ",\"input_address_count\":" << input_address_count << ",\"input_events\":";
            write_event_array(output, input_events);
            output << ",\"artifacts_before\":";
            write_counts(output, artifacts_before);
        });
    }

    void write_invocation_finish(std::string_view detail_name, std::span<const AnalysisEvent> output_events,
                                 std::span<const AnalyzerTraceArtifactCount> artifacts_after,
                                 std::uint64_t elapsed_microseconds, std::string_view outcome,
                                 std::string_view error) noexcept {
        write_invocation_row([&](std::ostream& output) {
            output << ",\"record_type\":\"analyzer_invocation_finished\",\"analyzer\":";
            write_string(output, active_analyzer_);
            output << ",\"detail_file\":";
            write_string(output, detail_name);
            output << ",\"outcome\":";
            write_string(output, outcome);
            output << ",\"elapsed_microseconds\":" << elapsed_microseconds
                   << ",\"output_events\":";
            write_event_array(output, output_events);
            output << ",\"artifacts_after\":";
            write_counts(output, artifacts_after);
            output << ",\"mutation_count\":";
            std::uint64_t mutation_count{};
            for (const auto& [kind, count] : mutation_counts_) {
                static_cast<void>(kind);
                mutation_count += count;
            }
            output << mutation_count << ",\"mutation_counts_by_kind\":";
            write_kind_count_object(output, mutation_counts_);
            if (!error.empty()) {
                output << ",\"error\":";
                write_string(output, error);
            }
        });
    }

    template <typename Writer>
    void write_invocation_row(Writer&& writer) noexcept {
        if (failure_ || !invocation_stream_.is_open()) {
            return;
        }
        try {
            auto& output = invocation_stream_;
            output << "{\"schema_version\":1,\"run_id\":";
            write_string(output, run_id_);
            output << ",\"invocation_id\":" << active_invocation_id_;
            writer(output);
            output << "}\n";
            if (!output) {
                fail("Failed while writing the analyzer invocation stream.");
            }
        } catch (const std::exception& error) {
            fail(std::string{"Failed while writing the analyzer invocation stream: "} + error.what());
        } catch (...) {
            fail("Failed while writing the analyzer invocation stream.");
        }
    }

    void fail(std::string message) noexcept {
        if (!failure_) {
            failure_ = std::move(message);
        }
        if (active_detail_stream_.is_open()) {
            active_detail_stream_.close();
        }
    }

    std::filesystem::path root_;
    std::filesystem::path run_directory_;
    std::ofstream invocation_stream_;
    std::ofstream active_detail_stream_;
    std::string run_id_;
    std::string active_analyzer_;
    std::string active_detail_name_;
    std::uint64_t next_invocation_id_{1U};
    std::uint64_t active_invocation_id_{};
    std::uint64_t detail_sequence_{};
    std::size_t invocation_count_{};
    std::map<std::string, std::uint64_t, std::less<>> mutation_counts_;
    std::optional<std::string> failure_;
};

/// Temporarily composes JSONL callbacks with the context's existing oracle or CLI observers.
class AnalyzerJsonlTraceObserverScope final {
public:
    /// Installs trace observers without replacing callbacks already owned by the analysis caller.
    AnalyzerJsonlTraceObserverScope(AnalysisContext& context, AnalyzerJsonlTrace& trace)
        : context_(context), trace_(trace) {
        previous_mutation_observer_ = context_.exchange_event_observer(
            [this](const AnalysisContext&, const AnalysisMutation& mutation) {
                trace_.record_mutation(context_, mutation);
                if (previous_mutation_observer_) {
                    previous_mutation_observer_(context_, mutation);
                }
            });
        previous_candidate_handler_ = context_.exchange_function_candidate_decision_handler(
            [this](Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
                   std::optional<Address> owner) {
                trace_.record_candidate_decision(entry, producer, outcome, reason, owner);
                if (previous_candidate_handler_) {
                    previous_candidate_handler_(entry, producer, outcome, reason, owner);
                }
            });
        previous_work_progress_handler_ = context_.exchange_analyzer_work_progress_handler(
            [this](const AnalyzerWorkProgressSnapshot& progress) {
                trace_.record_work_progress(progress);
                if (previous_work_progress_handler_) {
                    previous_work_progress_handler_(progress);
                }
            });
    }

    AnalyzerJsonlTraceObserverScope(const AnalyzerJsonlTraceObserverScope&) = delete;
    AnalyzerJsonlTraceObserverScope& operator=(const AnalyzerJsonlTraceObserverScope&) = delete;

    /// Restores the context callbacks that were installed before tracing started.
    ~AnalyzerJsonlTraceObserverScope() {
        static_cast<void>(context_.exchange_event_observer(std::move(previous_mutation_observer_)));
        static_cast<void>(context_.exchange_function_candidate_decision_handler(std::move(previous_candidate_handler_)));
        static_cast<void>(context_.exchange_analyzer_work_progress_handler(std::move(previous_work_progress_handler_)));
    }

private:
    AnalysisContext& context_;
    AnalyzerJsonlTrace& trace_;
    AnalysisMutationObserver previous_mutation_observer_;
    FunctionCandidateDecisionHandler previous_candidate_handler_;
    AnalyzerWorkProgressHandler previous_work_progress_handler_;
};

} // namespace recode::analyzer
