// Module purpose: This module gives C++ test suites one consistent way to persist generated Markdown artifacts and
// compare them with checked-in snapshots. The build-selected mode controls whether a missing snapshot is initialized,
// an existing snapshot is verified, or an existing snapshot is deliberately rewritten.
export module recode.test_report_snapshots;

import std;

#ifndef RECODE_TEST_SNAPSHOT_MODE_REWRITE
#error "CMake must define RECODE_TEST_SNAPSHOT_MODE_REWRITE for test report snapshots."
#endif

export namespace recode::tests::report_snapshots {

/// Describes whether a generated report matched its snapshot or a baseline was written.
struct SnapshotResult {
    /// True when comparison succeeded, the initial baseline was created, or rewrite mode updated the baseline.
    bool success{};
    /// True when the helper created or replaced the checked-in snapshot during this call.
    bool snapshot_written{};
    /// Empty for an unchanged match; otherwise explains a write, mismatch, or filesystem failure.
    std::string message;
};

/// Writes canonical generated Markdown to the build output and compares or updates its checked-in snapshot.
/// @param generated_path Build-tree location for the report produced by the current test run.
/// @param snapshot_path Source-tree location of the reviewed Markdown baseline.
/// @param generated_text Complete UTF-8 Markdown artifact to persist and compare.
/// @return Success and an optional diagnostic; verify mode initializes a missing snapshot, while rewrite mode replaces it.
/// @errors Reports directory creation, file I/O, and snapshot comparison failures through the returned message.
[[nodiscard]] SnapshotResult verify_or_rewrite(const std::filesystem::path& generated_path,
                                               const std::filesystem::path& snapshot_path,
                                               std::string_view generated_text);

} // namespace recode::tests::report_snapshots

namespace recode::tests::report_snapshots {
namespace {

/// Reads a text file and normalizes only byte-order marks and Windows line endings for portable comparisons.
/// @param path File whose complete contents should be read.
/// @return Normalized UTF-8 text or a filesystem diagnostic.
[[nodiscard]] std::expected<std::string, std::string> read_normalized_text(const std::filesystem::path& path) {
    std::ifstream input{path, std::ios::binary};
    if (!input)
        return std::unexpected("Unable to read snapshot: " + path.string());

    std::string text{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    if (input.bad())
        return std::unexpected("I/O error while reading snapshot: " + path.string());
    if (text.starts_with("\xef\xbb\xbf"))
        text.erase(0U, 3U);
    std::erase(text, '\r');
    return text;
}

/// Writes a complete report through a sibling file and atomically replaces the destination.
/// The replacement keeps report updates working when a Markdown viewer maps the previous snapshot on Windows.
/// @param path Destination report path whose parent directory is created when needed.
/// @param contents Complete report bytes to write.
/// @return Empty optional on success, or a diagnostic describing the failed operation.
[[nodiscard]] std::optional<std::string> write_text_file(const std::filesystem::path& path,
                                                         std::string_view contents) {
    std::error_code error;
    if (!path.parent_path().empty())
        std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return "Unable to create report directory for " + path.string() + ": " + error.message();

    static std::atomic_uint64_t temporary_sequence{};
    const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
    auto temporary_path = path;
    temporary_path += ".tmp.";
    temporary_path += std::to_string(timestamp);
    temporary_path += ".";
    temporary_path += std::to_string(temporary_sequence.fetch_add(1U, std::memory_order_relaxed));

    std::ofstream output{temporary_path, std::ios::binary | std::ios::trunc};
    if (!output)
        return "Unable to open temporary report for writing: " + temporary_path.string();
    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    output.flush();
    if (!output) {
        output.close();
        std::filesystem::remove(temporary_path, error);
        return "Unable to write complete temporary report: " + temporary_path.string();
    }
    output.close();
    if (!output) {
        std::filesystem::remove(temporary_path, error);
        return "Unable to close complete temporary report: " + temporary_path.string();
    }

    std::filesystem::rename(temporary_path, path, error);
    if (error) {
        std::error_code cleanup_error;
        std::filesystem::remove(temporary_path, cleanup_error);
        return "Unable to atomically replace report " + path.string() + ": " + error.message();
    }
    return std::nullopt;
}

/// Finds the one-based line where two normalized report texts first diverge.
/// @param expected Reviewed source snapshot text.
/// @param actual Newly generated report text.
/// @return One-based line number of the first mismatch, or the line after the common text when one file is a prefix.
[[nodiscard]] std::size_t first_different_line(std::string_view expected, std::string_view actual) {
    const auto common_size = std::min(expected.size(), actual.size());
    std::size_t offset{};
    while (offset < common_size && expected[offset] == actual[offset])
        ++offset;
    return static_cast<std::size_t>(std::ranges::count(expected.substr(0U, offset), '\n')) + 1U;
}

} // namespace

/// Writes canonical generated Markdown to the build output and compares or updates its checked-in snapshot.
/// @param generated_path Build-tree location for the report produced by the current test run.
/// @param snapshot_path Source-tree location of the reviewed Markdown baseline.
/// @param generated_text Complete UTF-8 Markdown artifact to persist and compare.
/// @return Success and an optional diagnostic; verify mode initializes a missing snapshot, while rewrite mode replaces it.
/// @errors Reports directory creation, file I/O, and snapshot comparison failures through the returned message.
SnapshotResult verify_or_rewrite(const std::filesystem::path& generated_path,
                                const std::filesystem::path& snapshot_path, std::string_view generated_text) {
    if (const auto write_error = write_text_file(generated_path, generated_text); write_error.has_value())
        return SnapshotResult{false, false, *write_error};

#if RECODE_TEST_SNAPSHOT_MODE_REWRITE
    if (const auto write_error = write_text_file(snapshot_path, generated_text); write_error.has_value())
        return SnapshotResult{false, false, *write_error};
    return SnapshotResult{true, true, "Rewrote snapshot: " + snapshot_path.string()};
#else
    std::error_code exists_error;
    const bool snapshot_exists = std::filesystem::exists(snapshot_path, exists_error);
    if (exists_error)
        return SnapshotResult{false, false,
                              "Unable to inspect snapshot " + snapshot_path.string() + ": " + exists_error.message()};
    if (!snapshot_exists) {
        if (const auto write_error = write_text_file(snapshot_path, generated_text); write_error.has_value())
            return SnapshotResult{false, false, *write_error};
        return SnapshotResult{true, true, "Created initial snapshot: " + snapshot_path.string()};
    }

    const auto expected = read_normalized_text(snapshot_path);
    if (!expected)
        return SnapshotResult{false, false, expected.error()};
    std::string normalized_generated{generated_text};
    if (normalized_generated.starts_with("\xef\xbb\xbf"))
        normalized_generated.erase(0U, 3U);
    std::erase(normalized_generated, '\r');
    if (*expected == normalized_generated)
        return SnapshotResult{true, false, {}};

    return SnapshotResult{false, false,
                          "Generated report differs from snapshot at line " +
                              std::to_string(first_different_line(*expected, normalized_generated)) +
                              ". Generated: " + generated_path.string() + "; snapshot: " + snapshot_path.string()};
#endif
}

} // namespace recode::tests::report_snapshots
