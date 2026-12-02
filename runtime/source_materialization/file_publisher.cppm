module;

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#endif

// Module purpose: Publishes generated source files atomically from the runtime layer.
export module recode.runtime.source_materialization.file_publisher;

import recode.core;
import recode.observability.telemetry;
import std;

namespace recode::runtime::source_materialization::detail {

namespace core = recode::core;

/// Serializes a generated path across backend processes without creating per-artifact lock files.
class CrossProcessPublicationLock final {
public:
#if defined(_WIN32)
    explicit CrossProcessPublicationLock(HANDLE handle) noexcept : handle_{handle} {}

    CrossProcessPublicationLock(const CrossProcessPublicationLock&) = delete;
    CrossProcessPublicationLock& operator=(const CrossProcessPublicationLock&) = delete;

    CrossProcessPublicationLock(CrossProcessPublicationLock&& other) noexcept
        : handle_{std::exchange(other.handle_, nullptr)} {}

    CrossProcessPublicationLock& operator=(CrossProcessPublicationLock&& other) noexcept {
        if (this != std::addressof(other)) {
            release();
            handle_ = std::exchange(other.handle_, nullptr);
        }
        return *this;
    }

    ~CrossProcessPublicationLock() { release(); }
#endif

    /// Acquires an OS-level mutex keyed by normalized destination path.
    /// @return A held lock, or a retryable resource diagnostic after the bounded wait.
    [[nodiscard]] static core::Result<CrossProcessPublicationLock> acquire(const std::filesystem::path& path) {
#if defined(_WIN32)
        constexpr std::uint64_t fnv_offset_basis{14695981039346656037ULL};
        constexpr std::uint64_t fnv_prime{1099511628211ULL};
        std::error_code path_error;
        auto normalized_path = std::filesystem::absolute(path, path_error).lexically_normal().generic_wstring();
        if (path_error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Unable to normalize generated-source publication path: " +
                                                          path_error.message()));
        std::uint64_t hash{fnv_offset_basis};
        for (auto character : normalized_path) {
            if (character >= L'A' && character <= L'Z')
                character = static_cast<wchar_t>(character + (L'a' - L'A'));
            hash ^= static_cast<std::uint16_t>(character);
            hash *= fnv_prime;
            if constexpr (sizeof(wchar_t) > sizeof(std::uint16_t)) {
                hash ^= static_cast<std::uint16_t>(static_cast<std::uint32_t>(character) >> 16U);
                hash *= fnv_prime;
            }
        }
        auto mutex_name = std::wstring{L"Local\\ReCodeSourcePublisher_"} + std::to_wstring(hash);
        const auto handle = ::CreateMutexW(nullptr, FALSE, mutex_name.c_str());
        if (handle == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                      "Unable to create generated-source publication mutex"));
        constexpr DWORD maximum_wait_milliseconds{1000U};
        const auto wait = ::WaitForSingleObject(handle, maximum_wait_milliseconds);
        if (wait == WAIT_OBJECT_0 || wait == WAIT_ABANDONED)
            return CrossProcessPublicationLock{handle};
        const auto wait_error = wait == WAIT_TIMEOUT ? ERROR_TIMEOUT : ::GetLastError();
        ::CloseHandle(handle);
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable,
            wait == WAIT_TIMEOUT ? "Generated-source publication is busy in another backend process"
                                 : "Unable to acquire generated-source publication mutex (" +
                                       std::to_string(wait_error) + ")"));
#else
        static_cast<void>(path);
        return CrossProcessPublicationLock{};
#endif
    }

private:
#if defined(_WIN32)
    void release() noexcept {
        if (handle_ != nullptr) {
            static_cast<void>(::ReleaseMutex(handle_));
            static_cast<void>(::CloseHandle(handle_));
            handle_ = nullptr;
        }
    }

    HANDLE handle_{};
#endif
};

} // namespace recode::runtime::source_materialization::detail

export namespace recode::runtime::source_materialization {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Owns atomic, read-only publication of generated source artifacts.
/// The caller selects a project-owned output path; this class owns only bounded per-path serialization and file I/O.
class GeneratedSourceFilePublisher final {
public:
    /// Publishes complete UTF-8 bytes through a sibling temporary file and atomic rename.
    /// @param path Destination selected by the source generation workflow.
    /// @param contents Complete candidate bytes; callers keep each publication within its artifact budget.
    /// @return True when bytes changed and were replaced, false when the existing file already matched.
    [[nodiscard]] static core::Result<bool> publish(const std::filesystem::path& path,
                                                     std::string_view contents) {
        return publish_stream(path, [&contents](std::ostream& output) {
            output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
        });
    }

    /// Streams a candidate into a temporary file without retaining a second complete artifact copy.
    /// A failing producer leaves the current destination untouched and removes its temporary file.
    /// @param path Destination selected by the source generation workflow.
    /// @param produce Bounded writer for one candidate artifact.
    /// @param publication_gate Optional currentness check run after staging and before atomic replacement.
    /// @return True when bytes changed and were replaced; false when identical or rejected by the currentness gate.
    [[nodiscard]] static core::Result<bool>
    publish_stream(const std::filesystem::path& path, const std::function<void(std::ostream&)>& produce,
                   const std::function<core::Result<bool>()>& publication_gate = {}) {
        telemetry::Span span{"source.runtime.file.publish", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        const auto started_at = std::chrono::steady_clock::now();
        const auto elapsed_us = [started_at] {
            return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - started_at)
                .count();
        };
        if (path.empty() || !produce) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Generated source publication requires a destination and writer");
            span.fail(error, "invalid_publication_request");
            return std::unexpected(std::move(error));
        }

        const std::scoped_lock publication_lock{publication_mutex(path)};
        const auto cross_process_lock_started_at = std::chrono::steady_clock::now();
        const auto cross_process_lock = detail::CrossProcessPublicationLock::acquire(path);
        span.attribute("recode.source.runtime.file.cross_process_lock_wait_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - cross_process_lock_started_at)
                           .count());
        if (!cross_process_lock)
            return fail(span, "cross_process_lock", cross_process_lock.error().message, elapsed_us());
        const auto temporary = std::filesystem::path{path.string() + ".tmp"};
        std::error_code filesystem_error;
        std::filesystem::create_directories(path.parent_path(), filesystem_error);
        if (filesystem_error)
            return fail(span, "create_directory", "Unable to create generated source directory: " +
                                                       filesystem_error.message(), elapsed_us());

        bool owns_temporary{};
        const auto cleanup_temporary = [&] {
            if (!owns_temporary)
                return;
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
            owns_temporary = false;
        };
        const auto fail_and_cleanup = [&](std::string stage, std::string message)
            -> core::Result<bool> {
            cleanup_temporary();
            return fail(span, std::move(stage), std::move(message), elapsed_us());
        };

        try {
            {
                std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
                if (!output)
                    return fail_and_cleanup("open_temporary", "Unable to write generated source: " + path.string());
                owns_temporary = true;
                produce(output);
                output.flush();
                output.close();
                if (!output)
                    return fail_and_cleanup("write_temporary", "Unable to write generated source: " + path.string());
            }
        } catch (const std::exception& exception) {
            return fail_and_cleanup("produce_temporary", "Generated source producer failed: " +
                                                              std::string{exception.what()});
        } catch (...) {
            return fail_and_cleanup("produce_temporary", "Generated source producer failed with an unknown error");
        }

        if (publication_gate) {
            const auto allowed = publication_gate();
            if (!allowed)
                return fail_and_cleanup("publication_gate", allowed.error().message);
            if (!*allowed) {
                cleanup_temporary();
                span.attribute("recode.source.runtime.file.changed", false);
                span.result("superseded_before_replace");
                return false;
            }
        }

        const bool destination_exists = std::filesystem::exists(path, filesystem_error);
        if (filesystem_error)
            return fail_and_cleanup("inspect_destination", "Unable to inspect generated source: " + path.string());
        if (destination_exists) {
            const auto same = files_match(path, temporary);
            if (!same)
                return fail_and_cleanup("compare_destination", same.error().message);
            if (*same) {
                cleanup_temporary();
                const auto readonly = set_readonly(path);
                if (!readonly)
                    return fail(span, "set_readonly", readonly.error().message, elapsed_us());
                span.attribute("recode.source.runtime.file.changed", false);
                span.attribute("recode.source.runtime.file.total_us", elapsed_us());
                span.result("unchanged");
                return false;
            }
            const auto writable = set_writable(path);
            if (!writable)
                return fail_and_cleanup("set_writable", writable.error().message);
        }

        filesystem_error.clear();
        std::filesystem::rename(temporary, path, filesystem_error);
        std::int64_t retry_count{};
        if (filesystem_error) {
            constexpr std::array retry_delays{std::chrono::milliseconds{25}, std::chrono::milliseconds{75},
                                              std::chrono::milliseconds{175}};
            for (const auto delay : retry_delays) {
                ++retry_count;
                std::error_code remove_error;
                static_cast<void>(std::filesystem::remove(path, remove_error));
                if (remove_error && remove_error != std::errc::no_such_file_or_directory) {
                    filesystem_error = remove_error;
                    if (remove_error != std::errc::permission_denied &&
                        remove_error != std::errc::device_or_resource_busy &&
                        remove_error != std::errc::resource_unavailable_try_again)
                        break;
                    std::this_thread::sleep_for(delay);
                    continue;
                }
                std::filesystem::rename(temporary, path, filesystem_error);
                if (!filesystem_error)
                    break;
                std::this_thread::sleep_for(delay);
            }
        }
        span.attribute("recode.source.runtime.file.rename_retry_count", retry_count);
        if (filesystem_error)
            return fail_and_cleanup("rename", "Unable to publish generated source: " + path.string() + " (" +
                                                   filesystem_error.message() + ")");
        owns_temporary = false;

        const auto readonly = set_readonly(path);
        if (!readonly)
            return fail(span, "set_readonly", readonly.error().message, elapsed_us());
        const auto size = std::filesystem::file_size(path, filesystem_error);
        if (!filesystem_error)
            span.attribute("recode.source.runtime.file.output_bytes",
                           static_cast<std::int64_t>(std::min<std::uintmax_t>(
                               size, static_cast<std::uintmax_t>(std::numeric_limits<std::int64_t>::max()))));
        span.attribute("recode.source.runtime.file.changed", true);
        span.attribute("recode.source.runtime.file.total_us", elapsed_us());
        span.result("published");
        if (elapsed_us() >= 250'000)
            telemetry::log(telemetry::Severity::warning, "source",
                           "Generated source publication exceeded the slow-path threshold",
                           std::array{telemetry::Field{"recode.source.runtime.file.total_us", elapsed_us()},
                                      telemetry::Field{"recode.source.runtime.file.path", path.filename().string()}});
        return true;
    }

    /// Makes one generated file writable for an atomic replacement.
    [[nodiscard]] static core::Result<void> set_writable(const std::filesystem::path& path) {
        std::error_code error;
        std::filesystem::permissions(path, std::filesystem::perms::owner_write,
                                     std::filesystem::perm_options::add, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Unable to make generated source writable: " + path.string() +
                                                          " (" + error.message() + ")"));
        return {};
    }

    /// Removes write permissions from one fully published generated file.
    [[nodiscard]] static core::Result<void> set_readonly(const std::filesystem::path& path) {
        constexpr auto writable = std::filesystem::perms::owner_write | std::filesystem::perms::group_write |
                                  std::filesystem::perms::others_write;
        std::error_code error;
        std::filesystem::permissions(path, writable, std::filesystem::perm_options::remove, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Unable to set generated source read-only: " + path.string() +
                                                          " (" + error.message() + ")"));
        return {};
    }

    /// Removes one generated file after restoring write permission if needed.
    /// @return True when an existing file was removed, false when it was already absent.
    [[nodiscard]] static core::Result<bool> remove(const std::filesystem::path& path) {
        if (path.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                      "Generated source removal requires a path"));
        const std::scoped_lock publication_lock{publication_mutex(path)};
        const auto cross_process_lock = detail::CrossProcessPublicationLock::acquire(path);
        if (!cross_process_lock)
            return std::unexpected(cross_process_lock.error());
        std::error_code error;
        if (!std::filesystem::exists(path, error)) {
            if (error)
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                          "Unable to inspect generated source: " + path.string() +
                                                              " (" + error.message() + ")"));
            return false;
        }
        const auto writable = set_writable(path);
        if (!writable)
            return std::unexpected(writable.error());
        const bool removed = std::filesystem::remove(path, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Unable to remove generated source: " + path.string() + " (" +
                                                          error.message() + ")"));
        return removed;
    }

    /// Removes inactive generated files below one generated-source directory.
    /// Symlinks are skipped so a stale generated path cannot make reconciliation delete outside the project tree.
    /// @param generated_root Root used to produce stable relative paths.
    /// @param scan_root Directory whose owned generated files are reconciled.
    /// @param extensions File extensions eligible for removal.
    /// @param active_paths Relative files retained by the selected source generation.
    /// @param recursive Whether nested directories are eligible for scanning.
    /// @param excluded_directories Directory names whose contents are user-owned and must survive.
    /// @return Removed relative paths, or the first traversal/removal error.
    [[nodiscard]] static core::Result<std::vector<std::string>> remove_stale_files(
        const std::filesystem::path& generated_root, const std::filesystem::path& scan_root,
        std::span<const std::string_view> extensions, const std::set<std::string>& active_paths, bool recursive,
        std::span<const std::string_view> excluded_directories = {},
        std::function<bool(std::string_view)> candidate_filter = {}) {
        const auto relative_scan = scan_root.lexically_normal().lexically_relative(generated_root.lexically_normal());
        if (relative_scan.empty() || relative_scan.is_absolute() ||
            std::ranges::any_of(relative_scan, [](const auto& component) {
                return component == "..";
            }))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                      "Generated-source cleanup path is outside its root"));

        std::error_code error;
        if (!std::filesystem::exists(scan_root, error)) {
            if (error)
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                          "Unable to inspect generated source directory: " +
                                                              error.message()));
            return std::vector<std::string>{};
        }
        std::filesystem::recursive_directory_iterator iterator(scan_root, error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Unable to scan generated source directory: " + error.message()));

        std::vector<std::string> removed_paths;
        const std::filesystem::recursive_directory_iterator end;
        while (iterator != end) {
            const auto path = iterator->path();
            const auto symlink_status = iterator->symlink_status(error);
            if (error)
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                          "Unable to inspect generated source entry: " + error.message()));
            const bool is_symlink = std::filesystem::is_symlink(symlink_status);
            const bool is_directory = !is_symlink && std::filesystem::is_directory(symlink_status);
            if (is_symlink || (is_directory &&
                               std::ranges::find(excluded_directories, path.filename().string()) !=
                                   excluded_directories.end()) || (!recursive && is_directory)) {
                iterator.disable_recursion_pending();
            }

            if (!is_symlink && std::filesystem::is_regular_file(symlink_status) &&
                (recursive || path.parent_path() == scan_root) &&
                std::ranges::find(extensions, path.extension().string()) != extensions.end()) {
                const auto relative = path.lexically_relative(generated_root).generic_string();
                if (relative.empty() || relative.starts_with("../"))
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                              "Generated-source entry escaped its root"));
                bool active = active_paths.contains(relative);
                if (!active && path.extension() == ".asm") {
                    auto companion_source = std::filesystem::path{relative};
                    companion_source.replace_extension(".cpp");
                    active = active_paths.contains(companion_source.generic_string());
                }
                if (!active && (!candidate_filter || candidate_filter(relative))) {
                    const auto removed = remove(path);
                    if (!removed)
                        return std::unexpected(removed.error());
                    if (*removed)
                        removed_paths.push_back(relative);
                }
            }
            iterator.increment(error);
            if (error)
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                          "Unable to scan generated source directory: " +
                                                              error.message()));
        }
        return removed_paths;
    }

private:
    [[nodiscard]] static std::mutex& publication_mutex(const std::filesystem::path& path) {
        static std::array<std::mutex, 128U> stripes;
        return stripes[std::hash<std::filesystem::path>{}(path) % stripes.size()];
    }

    [[nodiscard]] static core::Result<bool> files_match(const std::filesystem::path& left,
                                                         const std::filesystem::path& right) {
        std::error_code left_error;
        std::error_code right_error;
        const auto left_size = std::filesystem::file_size(left, left_error);
        const auto right_size = std::filesystem::file_size(right, right_error);
        if (left_error || right_error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Unable to inspect generated source while comparing files"));
        if (left_size != right_size)
            return false;
        std::ifstream left_input(left, std::ios::binary);
        std::ifstream right_input(right, std::ios::binary);
        if (!left_input || !right_input)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Unable to open generated source while comparing files"));
        std::array<char, 64U * 1024U> left_buffer{};
        std::array<char, 64U * 1024U> right_buffer{};
        while (left_input && right_input) {
            left_input.read(left_buffer.data(), static_cast<std::streamsize>(left_buffer.size()));
            right_input.read(right_buffer.data(), static_cast<std::streamsize>(right_buffer.size()));
            if (left_input.gcount() != right_input.gcount() ||
                !std::equal(left_buffer.begin(), left_buffer.begin() + left_input.gcount(), right_buffer.begin()))
                return false;
        }
        if (left_input.bad() || right_input.bad())
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Unable to read generated source while comparing files"));
        return true;
    }

    [[nodiscard]] static core::Result<bool> fail(telemetry::Span& span, std::string stage, std::string message,
                                                  std::int64_t elapsed_microseconds) {
        auto error = core::Error::make(core::DiagnosticCode::io_failure, std::move(message));
        span.attribute("recode.source.runtime.file.failure_stage", stage);
        span.attribute("recode.source.runtime.file.total_us", elapsed_microseconds);
        span.fail(error, stage);
        telemetry::log_required(
            telemetry::Severity::error, "source", "Generated source file publication failed",
            std::array{telemetry::Field{"recode.error.code", std::string{core::diagnostic_code_name(error.code)}},
                       telemetry::Field{"recode.error.stage", stage},
                       telemetry::Field{"recode.error.message", error.message},
                       telemetry::Field{"recode.source.runtime.file.total_us", elapsed_microseconds}});
        return std::unexpected(std::move(error));
    }
};

} // namespace recode::runtime::source_materialization
