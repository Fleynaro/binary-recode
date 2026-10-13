export module analyzer_apply_data_archives;

import analyzer;
import recode.observability.telemetry;
import std;

// Original source:
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ApplyDataArchiveAnalyzer.java

/// Selects and validates user datatype archives through the native archive state boundary.
export namespace recode::analyzer {
class ApplyDataArchivesAnalyzer final : public Analyzer {
public:
    /// Returns the Function ID analysis successor priority and memory event contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Records explicit archive selections and clear validation/application diagnostics.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {

namespace telemetry = recode::observability::telemetry;

namespace {

/// Validates one archive path without reading an unsupported private Ghidra GDT format.
[[nodiscard]] DataArchiveRecord validate_archive(const std::filesystem::path& path, std::string_view source_language) {
    DataArchiveRecord record;
    record.path = path;
    record.name = path.filename().string();
    record.source_language = std::string(source_language);
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error)) {
        record.error = "Archive path is not a readable regular file";
        return record;
    }
    if (path.extension() != ".gdt") {
        record.error = "Archive is not a Ghidra .gdt file";
        return record;
    }
    const auto size = std::filesystem::file_size(path, error);
    if (error || size == 0U) {
        record.error = "Archive is empty or its size could not be read";
        return record;
    }
    record.error = "Native DataTypeManagerService is unavailable; archive selection was recorded but not applied";
    return record;
}

} // namespace

/// Returns ApplyDataArchiveAnalyzer's `FUNCTION_ID_ANALYSIS.after()` priority and default-disabled contract.
AnalyzerDescriptor ApplyDataArchivesAnalyzer::descriptor() const {
    return {"Apply Data Archives", 801, {EventKind::memory_added}, {}};
}

/// Performs path validation and records each unique archive through the existing public method.
void ApplyDataArchivesAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                        CancellationToken& cancellation) {
    telemetry::Span span{"analyzer.apply_data_archives", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().apply_data_archives);
    span.attribute("recode.analyzer.configured_archive_count",
                   static_cast<std::int64_t>(context.options().data_archive_paths.size()));
    const std::string_view source_language{context.options().source_language};
    span.attribute("recode.analyzer.source_language", source_language.substr(0U, 128U));
    span.attribute("recode.analyzer.source_language_truncated", source_language.size() > 128U);
    span.attribute("recode.analyzer.configuration_empty", context.options().data_archive_paths.empty());
    if (!context.options().apply_data_archives) {
        span.result("disabled");
        telemetry::log(telemetry::Severity::debug, "analyzer", "Data archive application is disabled",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{"disabled"}}});
        return;
    }
    std::size_t accepted_files = 0;
    std::size_t rejected_files = 0;
    std::size_t missing_files = 0;
    std::size_t unsupported_files = 0;
    std::size_t duplicate_archives = 0;
    std::size_t added_archives = 0;
    std::size_t recorded_archives = 0;
    bool cancelled = false;
    for (const auto& path : context.options().data_archive_paths) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        auto archive = validate_archive(path, context.options().source_language);
        if (archive.error == "Archive path is not a readable regular file") {
            ++rejected_files;
            std::error_code existence_error;
            missing_files += std::filesystem::exists(path, existence_error) ? 0U : 1U;
        } else if (archive.error == "Archive is not a Ghidra .gdt file" ||
                   archive.error == "Archive is empty or its size could not be read") {
            ++rejected_files;
        } else {
            ++accepted_files;
            if (!archive.error.empty()) {
                ++unsupported_files;
            }
        }
        if (context.add_data_archive(std::move(archive))) {
            ++added_archives;
            ++recorded_archives;
        } else {
            ++duplicate_archives;
        }
    }
    span.attribute("recode.analyzer.accepted_file_count", static_cast<std::int64_t>(accepted_files));
    span.attribute("recode.analyzer.rejected_file_count", static_cast<std::int64_t>(rejected_files));
    span.attribute("recode.analyzer.missing_file_count", static_cast<std::int64_t>(missing_files));
    span.attribute("recode.analyzer.native_archive_reader_unavailable_count",
                   static_cast<std::int64_t>(unsupported_files));
    span.attribute("recode.analyzer.archive_records_added", static_cast<std::int64_t>(added_archives));
    span.attribute("recode.analyzer.duplicate_archive_noops", static_cast<std::int64_t>(duplicate_archives));
    span.attribute("recode.analyzer.cancellation_stage", cancelled ? "archive_validation" : "complete");
    const auto outcome = cancelled ? "cancelled" : context.options().data_archive_paths.empty()
                                                       ? "no_configured_archives"
                                                       : rejected_files != 0U || unsupported_files != 0U ? "partial"
                                                                                                         : "validated";
    span.result(outcome);
    if (cancelled) {
        telemetry::log(telemetry::Severity::warning, "analyzer", "Data archive validation was cancelled",
                       std::array{telemetry::Field{"recode.analyzer.archive_records_added",
                                                   static_cast<std::int64_t>(recorded_archives)}});
    } else if (accepted_files != 0U || rejected_files != 0U) {
        telemetry::log(rejected_files != 0U || unsupported_files != 0U ? telemetry::Severity::warning
                                                                       : telemetry::Severity::info,
                       "analyzer", "Data archive selection was inspected",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                                  telemetry::Field{"recode.analyzer.accepted_file_count",
                                                   static_cast<std::int64_t>(accepted_files)},
                                  telemetry::Field{"recode.analyzer.rejected_file_count",
                                                   static_cast<std::int64_t>(rejected_files)},
                                  telemetry::Field{"recode.analyzer.native_archive_reader_unavailable_count",
                                                   static_cast<std::int64_t>(unsupported_files)}});
    } else {
        telemetry::log(telemetry::Severity::debug, "analyzer", "No data archives were configured",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}}});
    }
}

} // namespace recode::analyzer
