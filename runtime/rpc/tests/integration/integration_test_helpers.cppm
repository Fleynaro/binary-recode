// Module purpose: Provides shared RPC assertions, JSON fixture helpers, runtime configuration resolution,
// framed-output parsing, and bounded test waits. These test-only collaborators keep in-process backend fixtures
// aligned with production startup settings while focused RPC scenarios share stable helpers.
module;
#include <gtest/gtest.h>

export module recode.runtime.rpc.backend_service.integration_test_helpers;

import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.json;
import recode.runtime.storage.sqlite_runtime_configuration;
import std;

export namespace recode::runtime::rpc::tests {
/// Resolves SQLite startup policy for in-process RPC services from the test process and current working directory.
/// These fixtures bypass the production executable's startup path, so environment overrides must be injected explicitly.
/// @return Validated settings that make process-scoped RECODE_SQLITE_RAM_MODE effective in integration fixtures.
[[nodiscard]] recode::runtime::storage::SqliteRuntimeConfiguration runtime_rpc_test_sqlite_configuration() {
    return recode::runtime::storage::load_sqlite_runtime_configuration({});
}

/// Resolves the checked-in TTD recording used by replay RPC integration cases.
/// @return The repository fixture path, independent of the CTest working directory.
[[nodiscard]] std::filesystem::path ttd_fixture_trace_path() {
    return std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} /
           "services/debugger/win_ttd/tests/data/debugger_debuggee.run";
}

/// Builds an owning JSON array for string parameters used in stable RPC requests.
/// @param values Ordered string views copied into the resulting JSON values.
/// @return A JSON array containing one owned string for each input value.
[[nodiscard]] JsonValue::Array strings(std::initializer_list<std::string_view> values) {
    JsonValue::Array result;
    result.reserve(values.size());
    for (const auto value : values)
        result.emplace_back(std::string(value));
    return result;
}

/// Invokes one RPC action and records a GoogleTest failure unless its error matches the expected contract.
/// @param callback Action expected to throw the backend RPC error.
/// @param code Expected serialized RPC error code.
/// @param message_fragment Required substring in the sanitized error message.
/// @return No value; assertion failures are recorded in the active test.
/// @throws No exception; callback exceptions are captured and compared with the expected RPC error.
template <typename Callback>
void expect_rpc_error(Callback&& callback, std::int64_t code, std::string_view message_fragment) {
    try {
        static_cast<void>(std::forward<Callback>(callback)());
        ADD_FAILURE() << "Expected RPC error " << code;
    } catch (const RpcError& error) {
        EXPECT_EQ(error.code(), code);
        EXPECT_NE(std::string(error.what()).find(message_fragment), std::string::npos) << error.what();
    } catch (const std::exception& error) {
        ADD_FAILURE() << "Expected RpcError " << code << ", received std::exception: " << error.what();
    } catch (...) {
        ADD_FAILURE() << "Expected RpcError " << code << ", received an unknown exception";
    }
}

/// Returns the generated type summary with the requested stable identity.
/// @param summaries Type summary array searched for the identity.
/// @param id Stable type ID to look up.
/// @return A reference into summaries; the caller must keep that JSON value alive.
/// @throws std::runtime_error If no summary contains the requested ID.
[[nodiscard]] const JsonValue& find_type_summary(const JsonValue& summaries, std::string_view id) {
    for (const auto& summary : summaries.array())
        if (summary.at("id").string() == id)
            return summary;
    throw std::runtime_error("type summary is missing: " + std::string(id));
}

/// Returns the first instruction row from a bounded listing page.
/// @param listing_page Listing page whose entries are searched.
/// @return A reference into listing_page; the caller must keep that JSON value alive.
/// @throws std::runtime_error If the page contains no instruction row.
[[nodiscard]] const JsonValue& first_instruction(const JsonValue& listing_page) {
    for (const auto& entry : listing_page.at("entries").array())
        if (entry.at("kind").string() == "instruction")
            return entry;
    throw std::runtime_error("listing page contains no instruction row");
}

/// Extracts a backend-provided half-open source range from generated text.
/// @param source UTF-8 generated source whose line and character offsets are interpreted as byte positions.
/// @param range JSON range containing startLine/startCharacter and endLine/endCharacter.
/// @return The selected source substring.
/// @throws std::runtime_error If a range lies outside the source or ends before it starts.
[[nodiscard]] std::string source_text_for_range(std::string_view source, const JsonValue& range) {
    std::vector<std::size_t> line_starts{0};
    for (std::size_t offset = 0; offset < source.size(); ++offset)
        if (source[offset] == '\n')
            line_starts.push_back(offset + 1U);
    const auto offset_for = [&](std::string_view line_key, std::string_view character_key) {
        const auto line = static_cast<std::size_t>(range.at(line_key).integer());
        const auto character = static_cast<std::size_t>(range.at(character_key).integer());
        if (line >= line_starts.size() || line_starts[line] + character > source.size())
            throw std::runtime_error("source-map range is outside generated source text");
        return line_starts[line] + character;
    };
    const auto start = offset_for("startLine", "startCharacter");
    const auto end = offset_for("endLine", "endCharacter");
    if (end < start)
        throw std::runtime_error("source-map range ends before it starts");
    return std::string(source.substr(start, end - start));
}

/// Makes generated files writable so temporary test-project cleanup can remove them on Windows.
/// @param root Filesystem root whose descendants are updated when accessible.
/// @return No value; filesystem errors are treated as best-effort cleanup conditions.
void make_tree_writable(const std::filesystem::path& root) {
    std::error_code error;
    if (!std::filesystem::exists(root))
        return;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(root, error)) {
        if (error)
            break;
        if (!entry.is_regular_file(error))
            continue;
        const auto status = std::filesystem::status(entry.path(), error);
        if (!error)
            std::filesystem::permissions(entry.path(), status.permissions() | std::filesystem::perms::owner_write,
                                         error);
        error.clear();
    }
}

/// Parses every Content-Length frame emitted by a child backend and validates the complete byte stream.
/// @param output Captured stdout expected to contain only Content-Length framed JSON documents.
/// @return Parsed JSON messages in their original wire order.
/// @throws std::runtime_error If a prefix, header, or body is malformed or truncated.
[[nodiscard]] std::vector<JsonValue> parse_framed_output(std::string_view output) {
    std::vector<JsonValue> messages;
    std::size_t cursor = 0;
    while (cursor < output.size()) {
        constexpr std::string_view prefix = "Content-Length: ";
        if (!output.substr(cursor).starts_with(prefix))
            throw std::runtime_error("RPC process emitted a non-framed stdout prefix");
        const auto header_end = output.find("\r\n\r\n", cursor);
        if (header_end == std::string_view::npos)
            throw std::runtime_error("RPC process emitted an incomplete frame header");
        const auto length_text = output.substr(cursor + prefix.size(), header_end - cursor - prefix.size());
        const auto length = std::stoull(std::string(length_text));
        const auto body_start = header_end + 4U;
        if (body_start + length > output.size())
            throw std::runtime_error("RPC process emitted a truncated frame body");
        messages.push_back(JsonValue::parse(output.substr(body_start, length)));
        cursor = body_start + length;
    }
    return messages;
}

/// Quotes one filesystem path for a Windows command line assembled by the process integration test.
/// @param path Filesystem path of the executable or redirected stream.
/// @return The path surrounded by the quoting characters required by the test command.
[[nodiscard]] std::string shell_path(const std::filesystem::path& path) {
    return "\"" + path.string() + "\"";
}

#ifdef _WIN32
/// Polls retained debugger events until the target process reports its actual exit code or the deadline expires.
/// @param backend Backend service that owns the launched runtime-patch session.
/// @param session_id Debug session whose process-exit event is awaited.
/// @param timeout Maximum wait before returning an empty result.
/// @return The matching process-exit event, or no value when the deadline expires.
[[nodiscard]] std::optional<JsonValue> wait_for_runtime_patch_exit(BackendService& backend, std::string_view session_id,
                                                                   std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto events = backend.handle("debug/session/events", object({{"sessionId", std::string{session_id}}}));
        for (const auto& event : events.array())
            if (event.at("kind").string() == "processExited")
                return event;
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    return std::nullopt;
}

/// Polls the public RPC event queue until it contains the requested debuggee output marker.
/// @param backend Production backend service that owns the launched live session.
/// @param session_id Session identity returned by `debug/launch`.
/// @param stream Expected standard stream name serialized by the event DTO.
/// @param marker Text emitted by the debuggee that proves its inherited output handle was redirected.
/// @param timeout Maximum wait before the event is considered missing.
/// @return The matching process-output event, or empty when the marker did not arrive before the deadline.
[[nodiscard]] std::optional<JsonValue> wait_for_debuggee_output(BackendService& backend, std::string_view session_id,
                                                                std::string_view stream, std::string_view marker,
                                                                std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto events = backend.handle("debug/session/events", object({{"sessionId", std::string{session_id}}}));
        for (const auto& event : events.array()) {
            if (event.at("kind").string() == "processOutput" && event.at("stream").string() == stream &&
                event.at("text").string().find(marker) != std::string::npos)
                return event;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    return std::nullopt;
}

/// Finds a stable fixture source line by a unique code fragment rather than hard-coding line numbers.
/// @param source_path Absolute fixture path embedded in the test target's PDB.
/// @param fragment Unique source text whose one-based line is needed for native breakpoint resolution.
/// @return One-based source line containing the requested fragment.
[[nodiscard]] std::uint32_t source_line_containing(const std::filesystem::path& source_path,
                                                   std::string_view fragment) {
    std::ifstream source{source_path};
    if (!source)
        throw std::runtime_error("Unable to open PDB fixture source: " + source_path.string());
    std::string line;
    std::uint32_t line_number{};
    while (std::getline(source, line)) {
        ++line_number;
        if (line.find(fragment) != std::string::npos)
            return line_number;
    }
    throw std::runtime_error("PDB fixture source does not contain the expected fragment: " + std::string{fragment});
}

/// Normalizes path separators before comparing PDB CodeView paths with CMake-generated fixture paths.
/// @param path UTF-8 filesystem path returned by DbgEng or supplied by the test fixture.
/// @return Path with preferred Windows separators for a stable integration-test comparison.
[[nodiscard]] std::string native_windows_path(std::string path) {
    std::ranges::replace(path, '/', '\\');
    return path;
}

/// Waits until one native source breakpoint has stopped the selected runtime-patch session.
/// @param backend Production backend service that owns the live debug session.
/// @param session_id Session identity returned by `debug/launch`.
/// @param instruction Runtime virtual address expected from PDB source resolution.
/// @param timeout Maximum duration before the fixture is considered stuck or misconfigured.
/// @return The stopped session snapshot when the instruction pointer matches; otherwise no value.
[[nodiscard]] std::optional<JsonValue> wait_for_debugger_instruction(BackendService& backend,
                                                                     std::string_view session_id,
                                                                     std::string_view instruction,
                                                                     std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        try {
            const auto state = backend.handle("debug/session/state", object({{"sessionId", std::string{session_id}}}));
            if (state.at("session").at("state").string() == "stopped" && state.find("instructionPointer") != nullptr &&
                state.at("instructionPointer").string() == instruction)
                return state;
        } catch (const RpcError&) {
            // The process may exit while the caller is waiting for a breakpoint that never bound.
            return std::nullopt;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{15});
    }
    return std::nullopt;
}

/// Waits until the replacement's marker contains enough bytes to be read as a complete record.
/// @param marker_path The file the runtime-patch hook creates before writing its marker bytes.
/// @param expected_size The minimum marker length the caller must observe before reading the file.
/// @param timeout The maximum time to wait for the complete marker bytes.
/// @return True once a regular marker file reaches the expected size; false if the deadline expires first.
[[nodiscard]] bool wait_for_runtime_patch_marker(const std::filesystem::path& marker_path,
                                                 std::uintmax_t expected_size, std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    std::error_code error;
    while (std::chrono::steady_clock::now() < deadline) {
        if (std::filesystem::is_regular_file(marker_path, error) && !error) {
            const auto actual_size = std::filesystem::file_size(marker_path, error);
            if (!error && actual_size >= expected_size)
                return true;
        }
        error.clear();
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    if (!std::filesystem::is_regular_file(marker_path, error) || error)
        return false;
    const auto actual_size = std::filesystem::file_size(marker_path, error);
    return !error && actual_size >= expected_size;
}
#endif
} // namespace recode::runtime::rpc::tests
