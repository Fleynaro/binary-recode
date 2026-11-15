// Module purpose: This module gives C++ test suites one consistent way to persist generated Markdown artifacts and
// compare them with checked-in snapshots. The build-selected mode controls whether a missing snapshot is initialized,
// an existing snapshot is verified, or an existing snapshot is deliberately rewritten.
export module recode.test_report_snapshots;

import std;

#ifndef RECODE_TEST_SNAPSHOT_MODE_REWRITE
#error "CMake must define RECODE_TEST_SNAPSHOT_MODE_REWRITE for test report snapshots."
#endif

export namespace recode::tests::report_snapshots {

/// Optional canonicalization applied to both generated Markdown and its snapshot before comparison.
using SnapshotTextNormalizer = std::string (*)(std::string_view);

/// Describes whether a generated report matched its snapshot or a baseline was written.
struct SnapshotResult {
    /// True when comparison succeeded, the initial baseline was created, or rewrite mode updated the baseline.
    bool success{};
    /// True when the helper created or changed the checked-in snapshot during this call.
    bool snapshot_written{};
    /// Empty for an unchanged match; otherwise explains a write, mismatch, or filesystem failure.
    std::string message;
};

/// Writes canonical generated Markdown to the build output and compares or updates its checked-in snapshot.
/// @param generated_path Build-tree location for the report produced by the current test run.
/// @param snapshot_path Source-tree location of the reviewed Markdown baseline.
/// @param generated_text Complete UTF-8 Markdown artifact to persist and compare.
/// @param normalizer Optional canonicalizer for known output spellings that do not affect the compared behavior.
/// @return Success and an optional diagnostic; verify mode initializes a missing snapshot, while rewrite mode writes
///         only when the normalized contents differ or the snapshot is missing.
/// @errors Reports directory creation, file I/O, and snapshot comparison failures through the returned message.
[[nodiscard]] SnapshotResult verify_or_rewrite(const std::filesystem::path& generated_path,
                                               const std::filesystem::path& snapshot_path,
                                               std::string_view generated_text,
                                               SnapshotTextNormalizer normalizer = nullptr);

/// Keeps one generated-report directory equal to the expected direct-child Markdown filenames.
/// Rewrite builds remove obsolete Markdown snapshots; verify builds report them without deleting files.
/// @param directory Report directory whose direct child `.md` files are synchronized.
/// @param expected_filenames Safe sibling filenames represented by the reports generated in this test run.
/// @return Success and an optional diagnostic; `snapshot_written` indicates obsolete reports were removed.
[[nodiscard]] SnapshotResult synchronize_snapshot_files(const std::filesystem::path& directory,
                                                         std::span<const std::string> expected_filenames);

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

/// Normalizes generated text to the same BOM-free, LF-only representation used when reading snapshots.
[[nodiscard]] std::string normalize_text(std::string_view text) {
    std::string normalized{text};
    if (normalized.starts_with("\xef\xbb\xbf"))
        normalized.erase(0U, 3U);
    std::erase(normalized, '\r');
    return normalized;
}

/// Writes one complete report while returning filesystem failures instead of throwing through a test assertion.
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

    std::ofstream output{path, std::ios::binary | std::ios::trunc};
    if (!output)
        return "Unable to open report for writing: " + path.string();
    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    output.flush();
    if (!output)
        return "Unable to write complete report: " + path.string();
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
/// @param normalizer Optional canonicalizer for known output spellings that do not affect the compared behavior.
/// @return Success and an optional diagnostic; verify mode initializes a missing snapshot, while rewrite mode writes
///         only when the normalized contents differ or the snapshot is missing.
/// @errors Reports directory creation, file I/O, and snapshot comparison failures through the returned message.
SnapshotResult verify_or_rewrite(const std::filesystem::path& generated_path,
                                const std::filesystem::path& snapshot_path, std::string_view generated_text,
                                SnapshotTextNormalizer normalizer) {
    if (const auto write_error = write_text_file(generated_path, generated_text); write_error.has_value())
        return SnapshotResult{false, false, *write_error};
    const std::string canonical_generated = normalizer == nullptr ? std::string{generated_text}
                                                                  : normalizer(generated_text);

#if RECODE_TEST_SNAPSHOT_MODE_REWRITE
    std::error_code exists_error;
    const bool snapshot_exists = std::filesystem::exists(snapshot_path, exists_error);
    if (exists_error)
        return SnapshotResult{false, false,
                              "Unable to inspect snapshot " + snapshot_path.string() + ": " + exists_error.message()};
    if (snapshot_exists) {
        const auto expected = read_normalized_text(snapshot_path);
        if (!expected)
            return SnapshotResult{false, false, expected.error()};
        const std::string normalized_expected =
            normalize_text(normalizer == nullptr ? *expected : normalizer(*expected));
        if (normalized_expected == normalize_text(canonical_generated))
            return SnapshotResult{true, false, {}};
    }
    if (const auto write_error = write_text_file(snapshot_path, canonical_generated); write_error.has_value())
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
    const std::string normalized_expected = normalize_text(normalizer == nullptr ? *expected : normalizer(*expected));
    const std::string normalized_generated = normalize_text(canonical_generated);
    if (normalized_expected == normalized_generated)
        return SnapshotResult{true, false, {}};

    return SnapshotResult{false, false,
                          "Generated report differs from snapshot at line " +
                              std::to_string(first_different_line(normalized_expected, normalized_generated)) +
                              ". Generated: " + generated_path.string() + "; snapshot: " + snapshot_path.string()};
#endif
}

/// Removes only stale direct-child Markdown files when deliberately rewriting snapshots.
/// Other file types and nested directories are preserved so a report refresh cannot sweep unrelated assets.
SnapshotResult synchronize_snapshot_files(const std::filesystem::path& directory,
                                          std::span<const std::string> expected_filenames) {
    std::unordered_set<std::string> expected;
    expected.reserve(expected_filenames.size());
    for (const auto& filename : expected_filenames) {
        const std::filesystem::path relative{filename};
        if (relative.filename().string() != filename || relative.extension() != ".md" || filename.empty())
            return SnapshotResult{false, false, "Expected report name is not a safe sibling Markdown filename: " +
                                                    filename};
        expected.emplace(filename);
    }

    std::error_code error;
    const bool directory_exists = std::filesystem::exists(directory, error);
    if (error)
        return SnapshotResult{false, false, "Unable to inspect generated report directory " + directory.string() +
                                                ": " + error.message()};
    if (!directory_exists)
        return expected.empty() ? SnapshotResult{true, false, {}}
                                : SnapshotResult{false, false, "Expected report directory is missing: " +
                                                                    directory.string()};

    std::size_t removed_count{};
    for (std::filesystem::directory_iterator iterator{directory, error}, end; iterator != end && !error;
         iterator.increment(error)) {
        if (!iterator->is_regular_file(error)) {
            if (error)
                break;
            continue;
        }
        const auto path = iterator->path();
        if (path.extension() != ".md" || expected.contains(path.filename().string()))
            continue;
#if RECODE_TEST_SNAPSHOT_MODE_REWRITE
        if (!std::filesystem::remove(path, error) || error)
            return SnapshotResult{false, removed_count != 0U,
                                  "Unable to remove stale report " + path.string() +
                                      (error ? ": " + error.message() : std::string{})};
        ++removed_count;
#else
        return SnapshotResult{false, false, "Obsolete report snapshot is present: " + path.string()};
#endif
    }
    if (error)
        return SnapshotResult{false, removed_count != 0U,
                              "Unable to enumerate generated report directory " + directory.string() + ": " +
                                  error.message()};
    return SnapshotResult{true, removed_count != 0U,
                          removed_count == 0U ? std::string{} :
                                                "Removed " + std::to_string(removed_count) + " stale Markdown reports"};
}

} // namespace recode::tests::report_snapshots
