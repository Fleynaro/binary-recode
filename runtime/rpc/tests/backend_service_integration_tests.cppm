// Module purpose: Exercises production backend RPC across project state, generated source, search, debugger sessions,
// and runtime-patch injection. Stable analyzer/debuggee fixtures and scoped cleanup keep shared project state, live
// processes, and generated files from making integration cases order-dependent.
module;

#include <gtest/gtest.h>
#include <openssl/evp.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.integration_tests;

import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.rpc.tests.pdb_symbol_resolver;
import recode.core;
import recode.core.debugger;
import recode.core.pcode_opcode;
import recode.patch;
import recode.patch.snapshot_test_runtime;
import std;

namespace recode::runtime::rpc::tests {
namespace {

namespace debugger_model = recode::core::debugger;

/// Resolves the checked-in TTD recording used by replay RPC integration cases.
/// @return The repository fixture path, independent of the CTest working directory.
[[nodiscard]] std::filesystem::path ttd_fixture_trace_path() {
    return std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} /
           "services/debugger/win_ttd/tests/data/debugger_debuggee.run";
}

/// Decodes one Base64 page using OpenSSL so the integration assertion checks the RPC encoder independently.
/// @param encoded Standard padded Base64 payload returned by `hypothesis/get`.
/// @return Exact opaque source bytes after removing only the encoder's required padding.
[[nodiscard]] std::string decode_base64_page(std::string_view encoded) {
    if (encoded.empty())
        return {};
    if (encoded.size() % 4U != 0U)
        throw std::runtime_error("Hypothesis payload page is not padded Base64");
    std::string decoded((encoded.size() / 4U) * 3U, '\0');
    const auto decoded_size =
        EVP_DecodeBlock(reinterpret_cast<unsigned char*>(decoded.data()),
                        reinterpret_cast<const unsigned char*>(encoded.data()), static_cast<int>(encoded.size()));
    if (decoded_size < 0)
        throw std::runtime_error("Hypothesis payload page contains invalid Base64");
    auto exact_size = static_cast<std::size_t>(decoded_size);
    if (encoded.ends_with("=="))
        exact_size -= 2U;
    else if (encoded.ends_with('='))
        --exact_size;
    decoded.resize(exact_size);
    return decoded;
}

/// Decodes one hexadecimal field used by the RPC's opaque hypothesis cursor envelope.
/// @param encoded Even-length hexadecimal bytes copied from a returned cursor.
/// @return The exact decoded bytes; malformed test input throws before a cursor is rewritten.
[[nodiscard]] std::string decode_cursor_hex(std::string_view encoded) {
    if (encoded.size() % 2U != 0U)
        throw std::runtime_error("Hypothesis cursor envelope contains an odd-length hexadecimal field");
    // Validate each character independently so a typo in the test envelope cannot turn into a false cursor case.
    const auto nibble = [](char value) -> unsigned char {
        if (value >= '0' && value <= '9')
            return static_cast<unsigned char>(value - '0');
        if (value >= 'a' && value <= 'f')
            return static_cast<unsigned char>(value - 'a' + 10);
        if (value >= 'A' && value <= 'F')
            return static_cast<unsigned char>(value - 'A' + 10);
        throw std::runtime_error("Hypothesis cursor envelope contains a non-hexadecimal field");
    };
    std::string decoded;
    decoded.reserve(encoded.size() / 2U);
    for (std::size_t offset = 0U; offset < encoded.size(); offset += 2U)
        decoded.push_back(static_cast<char>((nibble(encoded[offset]) << 4U) | nibble(encoded[offset + 1U])));
    return decoded;
}

/// Hex-frames one cursor field so a test can modify the inner cursor without changing its lease token.
/// @param value Arbitrary snapshot ID or endpoint cursor bytes.
/// @return Lowercase hexadecimal text accepted by the production cursor-envelope parser.
[[nodiscard]] std::string encode_cursor_hex(std::string_view value) {
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string encoded;
    encoded.reserve(value.size() * 2U);
    for (const unsigned char byte : value) {
        encoded.push_back(digits[byte >> 4U]);
        encoded.push_back(digits[byte & 0x0fU]);
    }
    return encoded;
}

/// Reads the lease and versioned cursor bodies from a returned hypothesis continuation.
/// @param encoded Complete `hys1` cursor emitted by a paginated read endpoint.
/// @return Snapshot lease ID and endpoint-specific inner cursor in that order.
[[nodiscard]] std::pair<std::string, std::string> decode_hypothesis_cursor(std::string_view encoded) {
    constexpr std::string_view prefix{"hys1."};
    if (!encoded.starts_with(prefix))
        throw std::runtime_error("Hypothesis continuation does not contain a snapshot envelope");
    const auto separator = encoded.find('.', prefix.size());
    if (separator == std::string_view::npos || separator + 1U == encoded.size())
        throw std::runtime_error("Hypothesis continuation envelope is incomplete");
    return {decode_cursor_hex(encoded.substr(prefix.size(), separator - prefix.size())),
            decode_cursor_hex(encoded.substr(separator + 1U))};
}

/// Rebuilds a versioned envelope after a test intentionally alters its endpoint-specific cursor body.
/// @param snapshot_id Existing lease token that must remain bound to this test continuation.
/// @param inner_cursor Modified endpoint-specific cursor body.
/// @return Well-framed opaque cursor with the original lease and altered body.
[[nodiscard]] std::string encode_hypothesis_cursor(std::string_view snapshot_id, std::string_view inner_cursor) {
    return "hys1." + encode_cursor_hex(snapshot_id) + "." + encode_cursor_hex(inner_cursor);
}

/// Builds a JSON array containing owned strings for RPC request parameters.
/// @param values Ordered values supplied to the encoder or query.
[[nodiscard]] JsonValue::Array strings(std::initializer_list<std::string_view> values) {
    JsonValue::Array result;
    result.reserve(values.size());
    for (const auto value : values)
        result.emplace_back(std::string(value));
    return result;
}

/// Verifies that an RPC callback fails with the documented code and message fragment.
/// @param callback Callback invoked when the matching event or result is available.
/// @param code Error or diagnostic code to include in the response.
/// @param message_fragment Expected message text used to verify the RPC error response.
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

/// Writes one generated semantic scenario report and compares its complete text with the reviewed RPC golden after
/// normalizing platform line endings.
/// @param report_name Stable report filename stem without a directory or extension.
/// @param report Complete deterministic English Markdown generated from the production endpoint result.
void expect_hypothesis_rpc_report(std::string_view report_name, const std::string& report) {
    const auto generated_directory = std::filesystem::path{RECODE_RUNTIME_RPC_TEST_OUTPUT_DIR};
    std::error_code filesystem_error;
    std::filesystem::create_directories(generated_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    const auto generated_path = generated_directory / (std::string{report_name} + ".md");
    std::ofstream generated(generated_path, std::ios::binary | std::ios::trunc);
    ASSERT_TRUE(generated) << "Could not write generated RPC report " << generated_path.string();
    generated.write(report.data(), static_cast<std::streamsize>(report.size()));
    generated.close();
    ASSERT_TRUE(generated) << "Could not finish generated RPC report " << generated_path.string();

    const auto golden_path =
        std::filesystem::path{RECODE_RUNTIME_RPC_TEST_SOURCE_DIR} / "reports" / (std::string{report_name} + ".md");
    std::ifstream golden(golden_path, std::ios::binary);
    ASSERT_TRUE(golden) << "Reviewed hypothesis RPC report is missing: " << golden_path.string();
    const std::string expected{std::istreambuf_iterator<char>{golden}, std::istreambuf_iterator<char>{}};
    /// Converts CRLF and lone CR delimiters to LF while preserving every Markdown content character.
    /// @param text Complete generated or reviewed Markdown text to compare.
    /// @return The same full text with platform-dependent line delimiters normalized to LF.
    const auto normalize_line_endings = [](std::string_view text) {
        std::string normalized;
        normalized.reserve(text.size());
        for (std::size_t index = 0; index < text.size(); ++index) {
            if (text[index] == '\r') {
                if (index + 1U < text.size() && text[index + 1U] == '\n')
                    ++index;
                normalized.push_back('\n');
            } else {
                normalized.push_back(text[index]);
            }
        }
        return normalized;
    };
    EXPECT_EQ(normalize_line_endings(report), normalize_line_endings(expected))
        << "Complete hypothesis RPC report differs from its reviewed baseline. Generated: " << generated_path.string();
}

/// Returns the first generated type summary with the requested stable ID.
/// @param summaries Type summary values searched for the requested identity.
/// @param id Stable identity of the item to look up or change.
[[nodiscard]] const JsonValue& find_type_summary(const JsonValue& summaries, std::string_view id) {
    for (const auto& summary : summaries.array())
        if (summary.at("id").string() == id)
            return summary;
    throw std::runtime_error("type summary is missing: " + std::string(id));
}

/// Returns the first instruction row from a bounded listing page.
/// @param listing_page Listing page whose first instruction is being inspected.
[[nodiscard]] const JsonValue& first_instruction(const JsonValue& listing_page) {
    for (const auto& entry : listing_page.at("entries").array())
        if (entry.at("kind").string() == "instruction")
            return entry;
    throw std::runtime_error("listing page contains no instruction row");
}

/// Extracts one backend-provided half-open source range from generated text.
/// @param source Source text to inspect or transform.
/// @param range Address range to inspect or update.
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

/// Makes a generated source tree writable before temporary test-project cleanup.
/// @param root Filesystem root whose permissions or generated files are being updated.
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

/// Parses every Content-Length framed JSON document and rejects truncated or extra bytes.
/// @param output Rendered output text to write or compare.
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

/// Quotes a filesystem path for the Windows command interpreter used by the process test.
/// @param path Filesystem path of the selected artifact or resource.
[[nodiscard]] std::string shell_path(const std::filesystem::path& path) {
    return "\"" + path.string() + "\"";
}

/// Owns live sessions created by an integration test and terminates any session left open on early exit.
class DebugSessionCleanup final {
public:
    /// Retains the shared backend service until the tracked sessions have been closed.
    /// @param service Service instance whose lifecycle or state is being observed.
    explicit DebugSessionCleanup(BackendService& service) : service_{service} {}

    /// Clears the event publisher and closes or terminates every tracked debugger session.
    ~DebugSessionCleanup() {
        service_.set_debug_event_publisher({});
        for (const auto& [session_id, action] : session_ids_) {
            try {
                static_cast<void>(
                    service_.handle("debug/session/close", object({{"sessionId", session_id}, {"action", action}})));
            } catch (...) {
            }
        }
    }

    /// Adds one session ID and its required lifecycle action after successful session creation.
    /// @param session_id Debugger session identity to look up or update.
    /// @param action Cleanup action to run when the debugger session closes.
    void track(std::string session_id, std::string action = "terminate") {
        session_ids_.emplace_back(std::move(session_id), std::move(action));
    }

private:
    /// Backend service used to close debugger sessions created by test cases.
    BackendService& service_;
    /// Backend and frontend session identity pairs to close during cleanup.
    std::vector<std::pair<std::string, std::string>> session_ids_;
};

#if defined(_WIN32)
/// Owns one Windows kernel handle used by the runtime-patch process synchronization tests.
class ScopedRuntimePatchHandle final {
public:
    /// Takes exclusive ownership of a valid or null Win32 handle.
    explicit ScopedRuntimePatchHandle(HANDLE handle = nullptr) noexcept : handle_{handle} {}

    /// Closes the owned handle once while leaving the underlying process or named event unchanged.
    ~ScopedRuntimePatchHandle() {
        if (handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE)
            CloseHandle(handle_);
    }

    /// Prevents accidental duplication of one owned kernel handle.
    ScopedRuntimePatchHandle(const ScopedRuntimePatchHandle&) = delete;

    /// Prevents assigning over one owned kernel handle.
    ScopedRuntimePatchHandle& operator=(const ScopedRuntimePatchHandle&) = delete;

    /// Returns the non-owning handle value expected by Win32 wait and process APIs.
    [[nodiscard]] HANDLE get() const noexcept {
        return handle_;
    }

private:
    HANDLE handle_{};
};

/// Owns process and initial-thread handles returned by CreateProcessW during attach injection coverage.
class ScopedRuntimePatchProcess final {
public:
    /// Provides stable zero-initialized storage for CreateProcessW output.
    ScopedRuntimePatchProcess() = default;

    /// Closes the target process and initial-thread handles after assertions and backend cleanup complete.
    ~ScopedRuntimePatchProcess() {
        if (information_.hThread != nullptr)
            CloseHandle(information_.hThread);
        if (information_.hProcess != nullptr)
            CloseHandle(information_.hProcess);
    }

    /// Prevents copying native process ownership into another test helper.
    ScopedRuntimePatchProcess(const ScopedRuntimePatchProcess&) = delete;

    /// Prevents assigning over handles owned by this process helper.
    ScopedRuntimePatchProcess& operator=(const ScopedRuntimePatchProcess&) = delete;

    /// Returns writable PROCESS_INFORMATION storage for CreateProcessW.
    [[nodiscard]] PROCESS_INFORMATION* put() noexcept {
        return &information_;
    }

    /// Returns a read-only process snapshot for waits and exit-code assertions.
    [[nodiscard]] const PROCESS_INFORMATION& get() const noexcept {
        return information_;
    }

private:
    PROCESS_INFORMATION information_{};
};

/// Creates and removes a private target working directory for generated runtime-patch output.
class ScopedRuntimePatchDirectory final {
public:
    /// Creates the supplied directory or throws a diagnostic that identifies the failed fixture setup.
    /// @param path Unique target working directory owned by this helper until destruction.
    explicit ScopedRuntimePatchDirectory(std::filesystem::path path) : path_{std::move(path)} {
        std::error_code error;
        std::filesystem::create_directories(path_, error);
        if (error)
            throw std::runtime_error("Unable to create runtime-patch output directory: " + error.message());
    }

    /// Removes the private output tree after debugger cleanup while suppressing destructor-time errors.
    ~ScopedRuntimePatchDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    /// Prevents two fixture owners from deleting one another's target output directory.
    ScopedRuntimePatchDirectory(const ScopedRuntimePatchDirectory&) = delete;

    /// Prevents assigning over the directory owned by this fixture helper.
    ScopedRuntimePatchDirectory& operator=(const ScopedRuntimePatchDirectory&) = delete;

    /// Returns the created directory used as the target process working directory.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Retains the unique filesystem tree whose lifetime is scoped to one integration test.
    std::filesystem::path path_;
};

/// Polls retained debugger events until the target process reports its actual exit code or the deadline expires.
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

/// Waits for the replacement's durable marker without assuming the launched target exits on its own.
/// @param marker_path The file the runtime-patch hook appends after it begins executing.
/// @param timeout The maximum time to wait for the hook to create the marker.
/// @return True once the marker exists as a regular file; false if the deadline expires first.
[[nodiscard]] bool wait_for_runtime_patch_marker(const std::filesystem::path& marker_path,
                                                 std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    std::error_code error;
    while (std::chrono::steady_clock::now() < deadline) {
        if (std::filesystem::is_regular_file(marker_path, error) && !error)
            return true;
        error.clear();
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    return std::filesystem::is_regular_file(marker_path, error) && !error;
}
#endif

/// Owns a temporary project directory for one isolated real-backend RPC integration scenario.
class ScopedRpcProjectDirectory final {
public:
    /// Creates the path that a local BackendService project will own until cleanup.
    /// @param path Unique project root retained for this test's service lifetime.
    explicit ScopedRpcProjectDirectory(std::filesystem::path path) : path_{std::move(path)} {
        std::error_code error;
        std::filesystem::create_directories(path_, error);
        if (error)
            throw std::runtime_error("Unable to create RPC hypothesis project directory: " + error.message());
    }

    /// Makes retained files writable and removes the temporary project after its service has been destroyed.
    ~ScopedRpcProjectDirectory() {
        make_tree_writable(path_);
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    /// Prevents two cleanup owners from deleting the same project tree.
    ScopedRpcProjectDirectory(const ScopedRpcProjectDirectory&) = delete;

    /// Prevents assignment from replacing an owned project path.
    ScopedRpcProjectDirectory& operator=(const ScopedRpcProjectDirectory&) = delete;

private:
    /// Retains the one temporary project root owned by this test.
    std::filesystem::path path_;
};

/// Removes one persisted listing marker when a live mapping integration test exits early.
class ListingBreakpointCleanup final {
public:
    /// Retains the service and static breakpoint identity that must be disabled during cleanup.
    /// @param service Service instance whose lifecycle or state is being observed.
    /// @param entry_id Stable listing entry identity associated with the breakpoint.
    /// @param address Target address text used to create and later remove the breakpoint.
    ListingBreakpointCleanup(BackendService& service, std::string entry_id, std::string address)
        : service_{service}, entry_id_{std::move(entry_id)}, address_{std::move(address)} {}

    /// Disables the retained listing marker without masking the test's original failure.
    ~ListingBreakpointCleanup() {
        try {
            static_cast<void>(service_.handle(
                "listing/breakpoint/set", object({{"entryId", entry_id_}, {"address", address_}, {"enabled", false}})));
        } catch (...) {
        }
    }

private:
    /// Backend service used to disable the test breakpoint during cleanup.
    BackendService& service_;
    /// Text representing the entry ID in this listing breakpoint cleanup.
    std::string entry_id_;
    /// Program address associated with this value.
    std::string address_;
};

#ifdef _WIN32
/// Starts and owns an independent long-running process so the RPC attach path can be tested safely.
class AttachTarget final {
public:
    /// Creates the requested target without inheriting handles from the test runner.
    /// @param executable The executable input used by attach target.
    explicit AttachTarget(const std::filesystem::path& executable) {
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        const auto executable_text = executable.wstring();
        std::wstring command_line{L"\""};
        command_line.append(executable_text);
        command_line.push_back(L'\"');
        std::vector<wchar_t> mutable_command{command_line.begin(), command_line.end()};
        mutable_command.push_back(L'\0');
        if (!CreateProcessW(executable.c_str(), mutable_command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                            nullptr, executable.parent_path().c_str(), &startup, &process_))
            throw std::runtime_error("Unable to start attach fixture; Win32 error " + std::to_string(GetLastError()));
    }

    /// Terminates the fixture if needed and closes the process/thread handles.
    ~AttachTarget() {
        if (process_.hProcess != nullptr) {
            if (WaitForSingleObject(process_.hProcess, 0U) == WAIT_TIMEOUT) {
                static_cast<void>(TerminateProcess(process_.hProcess, 0U));
                static_cast<void>(WaitForSingleObject(process_.hProcess, 5'000U));
            }
            CloseHandle(process_.hProcess);
        }
        if (process_.hThread != nullptr)
            CloseHandle(process_.hThread);
    }

    /// Returns the process ID in the opaque decimal representation accepted by the debugger RPC API.
    [[nodiscard]] std::string process_id() const {
        return std::to_string(process_.dwProcessId);
    }

    /// Reports whether the independent attach fixture remains alive after a debugger detach.
    [[nodiscard]] bool is_running() const noexcept {
        return process_.hProcess != nullptr && WaitForSingleObject(process_.hProcess, 0U) == WAIT_TIMEOUT;
    }

private:
    /// Windows process and primary-thread handles retained for attach-target test cleanup.
    PROCESS_INFORMATION process_{};
};

/// Waits briefly for at least the requested number of asynchronous debugger events.
/// @param count Atomic count of debugger notifications observed so far.
/// @param expected Minimum number of notifications required before returning.
/// @param timeout Maximum time allowed for the operation.
[[nodiscard]] bool wait_for_debug_notifications(const std::atomic_size_t& count, std::size_t expected,
                                                std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (count.load(std::memory_order_acquire) < expected && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
    return count.load(std::memory_order_acquire) >= expected;
}
#endif

/// Sends debugger integration calls through the JSON-RPC processor using its HTTP transport path.
class HttpRpcTestClient final {
public:
    /// Binds one test client to the shared stdio/HTTP request dispatcher.
    /// @param server RPC server instance being configured.
    explicit HttpRpcTestClient(Server& server) : server_{server} {}

    /// Dispatches one metadata-bearing JSON-RPC request with the production HTTP transport label.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue handle(std::string_view method, const JsonValue& params) {
        auto request_params = params;
        const auto current_id = request_id_.fetch_add(1U, std::memory_order_relaxed) + 1U;
        request_params.object().insert_or_assign(
            "__recode", object({{"operation_id", "op_debugger_http_" + std::to_string(current_id)},
                                {"traceparent", "00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01"}}));
        const auto response = server_.process(object({{"jsonrpc", "2.0"},
                                                      {"id", static_cast<std::int64_t>(current_id)},
                                                      {"method", std::string{method}},
                                                      {"params", std::move(request_params)}}),
                                              "http");
        if (!response)
            throw RpcError{-32001, "HTTP-style debugger request returned no response"};
        if (const auto* error = response->find("error")) {
            const auto* code = error->find("code");
            const auto* message = error->find("message");
            const auto* data = error->find("data");
            if (code == nullptr || message == nullptr)
                throw RpcError{-32001, "HTTP-style debugger request returned a malformed JSON-RPC error"};
            throw RpcError{code->integer(), message->string(),
                           data == nullptr ? std::nullopt : std::optional<JsonValue>{*data}};
        }
        return response->at("result");
    }

private:
    /// HTTP test server that dispatches this clientвЂ™s JSON-RPC requests.
    Server& server_;
    /// Gives concurrent test requests unique JSON-RPC IDs without coupling their dispatch order.
    std::atomic_uint64_t request_id_{};
};

/// Continues one session until the requested native breakpoint fires and its asynchronous operation completes.
/// The backend uses HTTP-mode RPC dispatch and consumes queued events rather than reading DbgEng state directly.
/// @param backend HTTP-style test client bound to the production RPC dispatcher.
/// @param session_id Owning debug session whose continuation and events are observed.
/// @param runtime_address Exact absolute address expected in the native breakpoint-hit event.
/// @param timeout Maximum total duration for all loader stops and continuation events.
/// @return True when the requested breakpoint hit is observed before the timeout; false otherwise.
/// @throws std::runtime_error If continuation fails or does not enter the running state.
[[nodiscard]] bool continue_until_breakpoint_hit(HttpRpcTestClient& backend, std::string_view session_id,
                                                 std::string_view runtime_address, std::chrono::seconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto continued =
            backend.handle("debug/session/continue", object({{"sessionId", std::string{session_id}}}));
        if (!continued.at("running").boolean())
            throw std::runtime_error("debug/session/continue did not start the selected session");

        bool continuation_completed = false;
        bool requested_breakpoint_hit = false;
        while (!continuation_completed && std::chrono::steady_clock::now() < deadline) {
            const auto events =
                backend.handle("debug/session/events", object({{"sessionId", std::string{session_id}}}));
            for (const auto& event : events.array()) {
                if (event.at("kind").string() == "breakpointHit" && event.at("address").string() == runtime_address)
                    requested_breakpoint_hit = true;
                if (event.at("kind").string() != "operationCompleted")
                    continue;
                const auto& result = event.at("result");
                if (result.at("operation").string() != "continue")
                    continue;
                if (!result.at("success").boolean())
                    throw std::runtime_error("debug/session/continue failed before the listing breakpoint hit");
                continuation_completed = true;
            }
            if (!continuation_completed)
                std::this_thread::sleep_for(std::chrono::milliseconds{10});
        }
        if (requested_breakpoint_hit && continuation_completed)
            return true;
        if (!continuation_completed)
            return false;
    }
    return false;
}

} // namespace

/// Provides one real PE-backed BackendService to every RPC integration test.
export class BackendServiceIntegrationTest : public ::testing::Test {
protected:
    /// Creates the native service and loads the real executable once per suite.
    static void SetUpTestSuite() {
        fixture_path_for_general_tests_ = std::filesystem::path(RECODE_RUNTIME_RPC_FIXTURE_PATH);
        fixture_path_ = fixture_path_for_general_tests_;
        snapshot_fixture_path_ = std::filesystem::path(RECODE_RUNTIME_RPC_SNAPSHOT_FIXTURE_PATH);
        suite_token_ = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        // Nested MSVC build logs exceed legacy Windows path limits unless the shared integration root stays short.
        project_root_ = std::filesystem::temp_directory_path() / ("rrpc-" + suite_token_);
        std::error_code error;
        make_tree_writable(project_root_);
        std::filesystem::remove_all(project_root_, error);
        std::filesystem::create_directories(project_root_, error);
        if (error) {
            setup_error_ = "Unable to create integration project root: " + error.message();
            return;
        }
        project_roots_.push_back(project_root_);
        if (!std::filesystem::is_regular_file(fixture_path_) || !std::filesystem::is_regular_file(snapshot_fixture_path_)) {
            setup_error_ = "A real RPC fixture is missing: compact='" + fixture_path_.string() + "', snapshot='" +
                           snapshot_fixture_path_.string() + "'";
            return;
        }
        service_ = std::make_unique<BackendService>();
        try {
            const auto response =
                service_->handle("project/create", object({{"project", object({{"id", "rpc-real-project"},
                                                                               {"name", "RPC real integration project"},
                                                                               {"rootPath", project_root_.string()},
                                                                               {"binaryPath", fixture_path_.string()},
                                                                               {"architecture", "x86-64"},
                                                                               {"compiler", "windows-msvc"},
                                                                               {"fixtureProfile", "test-analyzers-integration"},
                                                                               {"analysisComplete", false}})}}));
            if (response.at("state").string() != "open")
                setup_error_ = "project/create did not return an open project";
        } catch (const std::exception& error_exception) {
            setup_error_ = "project/create failed: " + std::string(error_exception.what());
        } catch (...) {
            setup_error_ = "project/create failed with an unknown exception";
        }
    }

    /// Closes the service and removes generated readonly files after the suite, naming any leftover tree on failure.
    static void TearDownTestSuite() {
        service_.reset();
        std::error_code error;
        std::filesystem::path failed_root;
        for (const auto& root : project_roots_) {
            constexpr std::size_t cleanup_attempt_count = 20U;
            for (std::size_t attempt = 0U; attempt < cleanup_attempt_count; ++attempt) {
                error.clear();
                make_tree_writable(root);
                std::filesystem::remove_all(root, error);
                if (!error)
                    break;
                // A generated MSVC test executable can briefly keep its PDB open after CTest observes process exit.
                // Retry the same bounded cleanup so that this transient Windows handle does not fail the RPC suite.
                if (attempt + 1U < cleanup_attempt_count)
                    std::this_thread::sleep_for(std::chrono::milliseconds{100});
            }
            if (error) {
                failed_root = root;
                break;
            }
        }
        if (error) {
            std::string remaining_entries;
            std::error_code scan_error;
            std::size_t listed_entries{};
            for (const auto& entry : std::filesystem::recursive_directory_iterator(failed_root, scan_error)) {
                if (scan_error || listed_entries == 24U)
                    break;
                remaining_entries += (remaining_entries.empty() ? "" : ", ") +
                                     entry.path().lexically_relative(failed_root).generic_string();
                ++listed_entries;
            }
            ADD_FAILURE() << "Unable to clean integration project root '" << failed_root.string() << "': "
                          << error.message() << "; remaining entries: " << remaining_entries;
        }
    }

    /// Fails each scenario clearly when the one-time fixture setup did not complete.
    void SetUp() override {
        if (setup_error_.empty()) {
            select_fixture_for_current_test();
            if (setup_error_.empty())
                reopen_after_close();
        }
        ASSERT_TRUE(setup_error_.empty()) << setup_error_;
    }

    /// Uses the expanded static-CRT image for snapshot, PDB-name, function-report, source-map, and local-type regressions.
    /// @return No value; the shared project is closed and reopened against the selected fixture as needed.
    /// Failures are retained in `setup_error_` and reported by the fixture's normal setup assertion.
    static void select_fixture_for_current_test() {
        const auto* current_test = ::testing::UnitTest::GetInstance()->current_test_info();
        const std::string_view test_name = current_test == nullptr ? std::string_view{} : current_test->name();
        // The pointer-local RPC regression uses the same PDB-backed image that supplied the user's operation.
        const bool needs_expanded_fixture =
            test_name.starts_with("SnapshotCreation") || test_name.starts_with("SnapshotLocalTypeAssignment") ||
            test_name.starts_with("GeneratedLocalArray") ||
            test_name.starts_with("FunctionReportGeneration") || test_name.starts_with("GeneratedSourceMaps") ||
            test_name.starts_with("SourceBreakpointMapping") || test_name.starts_with("PdbUniversal");
        const auto& desired_fixture = needs_expanded_fixture ? snapshot_fixture_path_ : fixture_path_for_general_tests_;
        if (fixture_path_ == desired_fixture)
            return;

        try {
            const auto status = service().handle("project/status", object({}));
            if (status.at("state").string() == "open") {
                const auto closed = service().handle("project/close", object({}));
                if (closed.at("state").string() != "closed")
                    throw std::runtime_error("project/close did not close the current fixture");
            }
            fixture_path_ = desired_fixture;
            // Analysis state belongs to the selected input image, so fixture changes must invalidate the suite cache.
            analyzed_ = false;
            analysis_error_.clear();
        } catch (const std::exception& error) {
            setup_error_ = "Unable to select the integration fixture for the current test: " + std::string(error.what());
        } catch (...) {
            setup_error_ = "Unable to select the integration fixture for the current test: unknown RPC failure";
        }
    }

    /// Reopens the persisted real project only when a shuffled test follows the close scenario.
    static void reopen_after_close() {
        if (service().handle("project/status", object({})).at("state").string() == "open")
            return;
        try {
            std::error_code error;
            project_root_ = std::filesystem::temp_directory_path() /
                            ("rrpc-open-" + suite_token_ + "-" + std::to_string(++reopen_count_));
            std::filesystem::create_directories(project_root_, error);
            if (error)
                throw std::runtime_error("Unable to create reopened project root: " + error.message());
            project_roots_.push_back(project_root_);
            static_cast<void>(
                service().handle("project/create", object({{"project", object({{"id", "rpc-real-project"},
                                                                               {"name", "RPC real integration project"},
                                                                               {"rootPath", project_root_.string()},
                                                                               {"binaryPath", fixture_path_.string()},
                                                                               {"architecture", "x86-64"},
                                                                               {"compiler", "windows-msvc"},
                                                                               {"fixtureProfile", "test-analyzers-integration"},
                                                                               {"analysisComplete", false}})}})));
            analyzed_ = false;
            analysis_error_.clear();
            analysis_result_ = JsonValue{};
        } catch (const std::exception& error) {
            setup_error_ = "Unable to reopen project after close: " + std::string(error.what());
        }
    }

    /// Returns the shared service after suite setup has loaded the fixture.
    [[nodiscard]] static BackendService& service() {
        if (!service_)
            throw std::runtime_error("shared RPC service is not initialized");
        return *service_;
    }

    /// Starts a profile only after an already queued native delta releases the project's single-run lifecycle slot.
    /// @param params Validated analysis/start request whose analyzer selection remains unchanged across retries.
    /// @return The completed RPC analysis response.
    /// @throws std::exception If the backend reports another error or automatic analysis does not quiesce in 30 seconds.
    [[nodiscard]] static JsonValue start_analysis_when_idle(JsonValue params) {
        return start_analysis_when_idle(service(), std::move(params));
    }

    /// Starts analysis on an explicit service while respecting its single-run lifecycle slot.
    /// @param backend Independent backend instance whose analysis run may still be draining after project creation.
    /// @param params Validated analysis/start request whose analyzer selection remains unchanged across retries.
    /// @return The completed RPC analysis response.
    /// @throws std::exception If the backend reports another error or automatic analysis does not quiesce in 30 seconds.
    [[nodiscard]] static JsonValue start_analysis_when_idle(BackendService& backend, JsonValue params) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{30};
        while (true) {
            try {
                return backend.handle("analysis/start", params);
            } catch (const std::exception& error) {
                // Project load and hypothesis publication can enqueue a native-only delta; the RPC contract asks
                // callers to wait, so retry only this transient lifecycle conflict and preserve all other failures.
                if (std::string_view{error.what()}.find("Another project analysis run is still active") ==
                    std::string_view::npos)
                    throw;
                if (std::chrono::steady_clock::now() >= deadline)
                    throw std::runtime_error("Timed out waiting for automatic project analysis to finish: " +
                                             std::string{error.what()});
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
            }
        }
    }

    /// Waits for the asynchronous source worker before tests read paths returned in its pending manifest.
    /// @return A refreshed generated-source tree whose function artifacts have been materialized.
    /// @throws std::runtime_error If generation reports errors or remains active past the bounded test wait.
    [[nodiscard]] static JsonValue wait_for_generated_source_tree() {
        const auto initial_tree = service().handle("source/tree", object({{"backgroundGeneration", true}}));
        // A completed or unanalyzed project has no queued worker to wait for, so preserve its current manifest.
        if (!initial_tree.at("generationPending").boolean())
            return initial_tree;

        auto status = service().handle("source/tree/status", object({}));
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
        // Poll only this asynchronous boundary; source-tree queries are intentionally nonblocking.
        while ((status.at("state").string() == "queued" || status.at("state").string() == "running") &&
               std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
            status = service().handle("source/tree/status", object({}));
        }
        if (status.at("state").string() != "complete" || !status.at("errors").array().empty())
            throw std::runtime_error("Generated source worker did not complete successfully: " + status.stringify());
        return service().handle("source/tree", object({{"backgroundGeneration", true}}));
    }

    /// Runs the shared native-facts profile once without coupling general RPC queries to DIA COM registration.
    /// @return True when the available integration analyzers complete without an error; failures are reported by the
    /// current call and a later test may retry.
    [[nodiscard]] static bool ensure_analyzed() {
        if (analyzed_)
            return analysis_error_.empty();
        analysis_error_.clear();
        try {
            const auto catalog = service().handle("analysis/catalog", object({}));
            JsonValue::Array analyzer_ids;
            for (const auto& analyzer : catalog.array()) {
                const auto& analyzer_id = analyzer.at("id").string();
                // DIA depends on a machine-registered COM server and has dedicated provider tests; other graph queries
                // must still run on Windows hosts where that optional integration is unavailable.
                if (analyzer_id == "pdb-msdia")
                    continue;
                analyzer_ids.emplace_back(analyzer_id);
            }
            analysis_result_ =
                start_analysis_when_idle(object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}}}));
            analyzed_ = true;
        } catch (const std::exception& error) {
            analysis_error_ = error.what();
        } catch (...) {
            analysis_error_ = "unknown native analysis failure";
        }
        return analysis_error_.empty();
    }

    /// Runs PDB analysis for only the named snapshot targets when a focused test has no full shared analysis yet.
    /// @param source_names Exact demangled procedure names whose PE-relative entries should be imported.
    /// @return True when the requested function entries were analyzed, or when the shared full profile already ran.
    /// @throws std::exception If PDB lookup, RPC analysis, or project access fails.
    [[nodiscard]] static bool ensure_snapshot_functions_analyzed(std::span<const std::string_view> source_names) {
        if (analyzed_)
            return analysis_error_.empty();
        analysis_error_.clear();
        if (source_names.empty()) {
            analysis_error_ = "Focused snapshot analysis requires at least one PDB procedure name";
            return false;
        }
        try {
            const PdbSymbolResolver symbols{fixture_path_};
            std::string function_rvas;
            for (const auto source_name : source_names) {
                if (!function_rvas.empty())
                    function_rvas.push_back(';');
                function_rvas += std::format("0x{:X}", symbols.function_rva(source_name));
            }
            auto pdb_path = fixture_path_;
            pdb_path.replace_extension(".pdb");
            analysis_result_ = start_analysis_when_idle(
                object({{"analyzerIds", JsonValue{strings({"pdb-universal"})}},
                        {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()},
                                                                          {"functionRvas", function_rvas}})}})}}));
        } catch (const std::exception& error) {
            analysis_error_ = error.what();
        } catch (...) {
            analysis_error_ = "unknown focused snapshot analysis failure";
        }
        return analysis_error_.empty();
    }

    /// Returns the active image identifier used by listing and instruction requests.
    [[nodiscard]] static std::string image_id() {
        return service().handle("workspace/load", object({})).at("image").at("imageId").string();
    }

    /// Returns a stable function ID from the post-analysis workspace snapshot.
    [[nodiscard]] static std::string first_function_id() {
        const auto functions = service().handle("workspace/load", object({})).at("functions").array();
        if (functions.empty())
            throw std::runtime_error("real PE produced no projected functions");
        for (const auto& function : functions)
            if (function.at("blockCount").integer() > 0)
                return function.at("id").string();
        return functions.front().at("id").string();
    }

    /// Returns the stable projected function ID for an exact native entry address.
    /// @param entry Function entry address to decode.
    [[nodiscard]] static std::string function_id_at_entry(std::string_view entry) {
        const auto functions = service().handle("workspace/load", object({})).at("functions").array();
        for (const auto& function : functions)
            if (function.at("entry").string() == entry)
                return function.at("id").string();
        throw std::runtime_error("real PE is missing function entry: " + std::string(entry));
    }

    /// Resolves one function's generated test folder from the stable entry-based source naming contract.
    /// @param function_id Stable function identity returned by the active workspace.
    /// @return `build/tests` beneath the function's generated source directory.
    /// @note Generated function basenames use `FUN_<uppercase absolute entry>`. Creating only this folder keeps
    /// snapshot tests from materializing every function's generated source file merely to prepare one test target.
    /// @throws std::exception If function lookup fails or its entry address is missing or malformed.
    [[nodiscard]] static std::filesystem::path test_directory_for_function(std::string_view function_id) {
        const auto function = service().handle("function/get", object({{"functionId", std::string{function_id}}}));
        const auto entry = std::stoull(function.at("entry").string(), nullptr, 0);
        return project_root_ / "recode" / "functions" / std::format("FUN_{:X}", entry) / "build" / "tests";
    }

    /// Returns the cached PDB index for the fixture currently selected by this test case.
    /// @return Resolver whose maps match the active fixture PE and PDB and remain cached until fixture selection changes.
    /// @throws std::runtime_error If the active fixture PDB or PE cannot be loaded.
    [[nodiscard]] static const PdbSymbolResolver& fixture_symbols() {
        static std::filesystem::path cached_fixture_path;
        static std::unique_ptr<PdbSymbolResolver> cached_symbols;
        if (!cached_symbols || cached_fixture_path != fixture_path_) {
            auto replacement = std::make_unique<PdbSymbolResolver>(fixture_path_);
            cached_fixture_path = fixture_path_;
            cached_symbols = std::move(replacement);
        }
        return *cached_symbols;
    }

    /// Returns the preferred load base reported for the currently open fixture image.
    /// @return Preferred virtual base used by project navigation addresses.
    /// @throws std::runtime_error If workspace metadata does not contain a valid image base.
    [[nodiscard]] static std::uint64_t preferred_image_base() {
        const auto image = service().handle("workspace/load", object({})).at("image");
        return std::stoull(image.at("preferredImageBase").string(), nullptr, 0);
    }

    /// Converts one source-level PDB function name into the preferred entry address used by project RPCs.
    /// @param source_name Exact source-level or qualified function name in the fixture PDB.
    /// @return Uppercase hexadecimal virtual address accepted by `function_id_at_entry`.
    /// @throws std::runtime_error If the PDB record is absent, ambiguous, or cannot be added to the image base.
    [[nodiscard]] static std::string fixture_function_entry(std::string_view source_name) {
        return std::format("0x{:X}", fixture_symbols().function_address(source_name, preferred_image_base()));
    }

    /// Resolves one source-level PDB function name to the loaded workspace's stable function identity.
    /// @param source_name Exact source-level or qualified function name in the fixture PDB.
    /// @return Stable analyzed function ID at the PDB-selected entry address.
    /// @throws std::runtime_error If the function is not projected at its PDB entry address.
    [[nodiscard]] static std::string function_id_for_pdb_name(std::string_view source_name) {
        return function_id_at_entry(fixture_function_entry(source_name));
    }

    /// Resolves a fixture export to its RVA so tests remain stable when adding fixture functions changes code layout.
    /// @param name Exact case-sensitive function or data export name from the fixture PE.
    /// @return Image-relative address of the export.
    /// @throws std::runtime_error When the export cannot be mapped or is not a valid PE address.
    [[nodiscard]] static std::uint64_t export_relative_address(std::string_view name) {
#if defined(_WIN32)
        // Map the PE without running its entry point; the analyzer fixture is a standalone executable, not a test DLL.
        const auto module = LoadLibraryExW(fixture_path_.wstring().c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
        if (module == nullptr)
            throw std::runtime_error("Unable to map analyzer fixture exports; Win32 error " +
                                     std::to_string(GetLastError()));
        const auto symbol = reinterpret_cast<std::uintptr_t>(GetProcAddress(module, std::string{name}.c_str()));
        const auto image_base = reinterpret_cast<std::uintptr_t>(module);
        const auto export_rva = symbol == 0U || symbol < image_base ? 0U : symbol - image_base;
        FreeLibrary(module);
        if (export_rva == 0U)
            throw std::runtime_error("Analyzer fixture export is missing: " + std::string{name});

        return static_cast<std::uint64_t>(export_rva);
#else
        static_cast<void>(name);
        throw std::runtime_error("Export-based fixture lookup requires Windows PE support");
#endif
    }

    /// Converts an exported function's RVA to the stable function ID used by the loaded project.
    /// @param name Exact case-sensitive function name from the fixture PE export table.
    /// @return Stable analyzed function identity at the preferred image base plus the export RVA.
    /// @throws std::runtime_error When the export does not correspond to an analyzed function.
    [[nodiscard]] static std::string function_id_for_export(std::string_view name) {
        const auto image = service().handle("workspace/load", object({})).at("image");
        const auto preferred_base = std::stoull(image.at("preferredImageBase").string(), nullptr, 0);
        const auto relative_address = export_relative_address(name);
        if (relative_address > (std::numeric_limits<std::uint64_t>::max)() - preferred_base)
            throw std::runtime_error("Analyzer fixture export address overflows the preferred image base");
        const auto exported_entry = std::format("0x{:X}", preferred_base + relative_address);
        const auto functions = service().handle("workspace/load", object({})).at("functions").array();
        const auto named_export = std::ranges::find_if(
            functions, [name](const auto& function) { return function.at("name").string() == name; });
        if (named_export != functions.end())
            return named_export->at("id").string();
        try {
            return function_id_at_entry(exported_entry);
        } catch (const std::exception&) {
            throw std::runtime_error("Analyzer fixture export '" + std::string{name} + "' at " + exported_entry +
                                     " is not represented by a named or address-resolved function");
        }
    }

    /// Builds the project symbol identity for one exported global without hard-coding compiler-dependent RVAs.
    /// @param name Exact case-sensitive data name from the fixture PE export table.
    /// @return Module-qualified RAM symbol ID at the export's preferred image address.
    /// @throws std::runtime_error When the export address overflows the preferred image base.
    [[nodiscard]] static std::string global_id_for_export(std::string_view name) {
        const auto image = service().handle("workspace/load", object({})).at("image");
        const auto preferred_base = std::stoull(image.at("preferredImageBase").string(), nullptr, 0);
        const auto relative_address = export_relative_address(name);
        if (relative_address > (std::numeric_limits<std::uint64_t>::max)() - preferred_base)
            throw std::runtime_error("Analyzer fixture export address overflows the preferred image base");
        return std::format("global.ram.0x{:X}", preferred_base + relative_address);
    }

    /// Returns a valid instruction listing entry for marker and navigation tests.
    [[nodiscard]] static JsonValue first_instruction_entry() {
        const auto page = service().handle(
            "listing/range",
            object({{"imageId", image_id()}, {"startPosition", std::int64_t{0}}, {"count", std::int64_t{32}}}));
        return first_instruction(page);
    }

    /// Creates a complete structure descriptor used by type mutation tests.
    /// @param id Stable identity of the item to look up or change.
    /// @param name Name to resolve, look up, or assign.
    /// @param file_id Stable identity of the generated file to update or remove.
    [[nodiscard]] static JsonValue structure_descriptor(std::string id, std::string name, std::string file_id) {
        return object({{"id", std::move(id)},
                       {"name", std::move(name)},
                       {"kind", "struct"},
                       {"size", std::int64_t{8}},
                       {"alignment", std::int64_t{4}},
                       {"fileId", std::move(file_id)},
                       {"comment", "RPC integration structure"},
                       {"fields", JsonValue{JsonValue::Array{
                                      object({{"id", "field.rpc.first"},
                                              {"name", "first"},
                                              {"typeId", "type.uint32"},
                                              {"offset", std::int64_t{0}},
                                              {"length", std::int64_t{4}},
                                              {"ordinal", std::int64_t{0}},
                                              {"comment", "First value"}}),
                                      object({{"id", "field.rpc.second"},
                                              {"name", "second"},
                                              {"typeId", "type.uint32"},
                                              {"offset", std::int64_t{4}},
                                              {"length", std::int64_t{4}},
                                              {"ordinal", std::int64_t{1}},
                                              {"comment", "Second value"}}),
                                  }}}});
    }

    /// Creates an enum descriptor with signed values and duplicate-safe member IDs.
    /// @param id Stable identity of the item to look up or change.
    /// @param name Name to resolve, look up, or assign.
    /// @param file_id Stable identity of the generated file to update or remove.
    [[nodiscard]] static JsonValue enum_descriptor(std::string id, std::string name, std::string file_id) {
        return object(
            {{"id", std::move(id)},
             {"name", std::move(name)},
             {"kind", "enum"},
             {"size", std::int64_t{4}},
             {"alignment", std::int64_t{4}},
             {"signed", true},
             {"fileId", std::move(file_id)},
             {"enumValues",
              JsonValue{JsonValue::Array{
                  object({{"id", "enum.rpc.zero"}, {"name", "Zero"}, {"value", "-1"}, {"ordinal", std::int64_t{0}}}),
                  object({{"id", "enum.rpc.one"}, {"name", "One"}, {"value", "7"}, {"ordinal", std::int64_t{1}}}),
              }}}});
    }

    /// Creates a function-signature descriptor with a parameter and calling-convention metadata.
    /// @param id Stable identity of the item to look up or change.
    /// @param name Name to resolve, look up, or assign.
    /// @param file_id Stable identity of the generated file to update or remove.
    [[nodiscard]] static JsonValue signature_descriptor(std::string id, std::string name, std::string file_id) {
        const auto parameter = object({{"id", "parameter.rpc.value"},
                                       {"name", "value"},
                                       {"typeId", "type.uint32"},
                                       {"ordinal", std::int64_t{0}},
                                       {"storage", "rcx"},
                                       {"comment", "Input value"}});
        const auto signature = object({{"returnTypeId", "type.uint32"},
                                       {"callingConvention", "cdecl"},
                                       {"varargs", true},
                                       {"noReturn", false},
                                       {"inline", true},
                                       {"thisCall", false},
                                       {"parameters", JsonValue{JsonValue::Array{parameter}}}});
        return object({{"id", std::move(id)},
                       {"name", std::move(name)},
                       {"kind", "function-signature"},
                       {"size", std::int64_t{8}},
                       {"alignment", std::int64_t{8}},
                       {"fileId", std::move(file_id)},
                       {"functionSignature", signature}});
    }

    /// Backend service shared by integration-test cases in this fixture.
    inline static std::unique_ptr<BackendService> service_;
    /// Path to the binary fixture used by the integration-test suite.
    /// Current PE selected for the shared integration project and its PDB lookup helpers.
    inline static std::filesystem::path fixture_path_;
    /// Compact image used by broad project, analyzer, and RPC integration queries.
    inline static std::filesystem::path fixture_path_for_general_tests_;
    /// Expanded static-CRT image paired with the snapshot universality TTD recording.
    inline static std::filesystem::path snapshot_fixture_path_;
    /// Temporary project directory currently used by the shared fixture.
    inline static std::filesystem::path project_root_;
    /// Temporary project directories that fixture cleanup must remove.
    inline static std::vector<std::filesystem::path> project_roots_;
    /// Authentication token supplied to RPC requests made by this test suite.
    inline static std::string suite_token_;
    /// Diagnostic captured when shared fixture setup fails.
    inline static std::string setup_error_;
    /// Diagnostic captured when shared fixture analysis fails.
    inline static std::string analysis_error_;
    /// Cached JSON result returned by the shared fixture analysis.
    inline static JsonValue analysis_result_;
    /// Indicates that shared fixture analysis completed successfully.
    inline static bool analyzed_{};
    /// Number of project reopen operations recorded by the fixture.
    inline static std::uint32_t reopen_count_{};
};


/// Verifies the pre-project readiness snapshot and lifecycle errors without loading a second fixture.
namespace {

/// Opens a temporary project with the integration PE but without fixture opt-in to prove filenames never enable test data.
/// The type-file list and source manifest assertions protect ordinary onboarding from test headers and function files.
TEST_F(BackendServiceIntegrationTest, OrdinaryProjectInitializationDoesNotSeedFixtureTypesOrFunctions) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-ordinary-project-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService ordinary_service;
    const auto created = ordinary_service.handle(
        "project/create", object({{"project", object({{"id", "rpc-ordinary-project"},
                                                      {"name", "Ordinary user project"},
                                                      {"rootPath", project_root.string()},
                                                      {"binaryPath", fixture_path_.string()},
                                                      {"architecture", "x86-64"},
                                                      {"compiler", "windows-msvc"},
                                                      {"analysisComplete", false}})}}));
    ASSERT_EQ(created.at("state").string(), "open");

    const auto type_files = ordinary_service.handle("type/file/list", object({}));
    ASSERT_EQ(type_files.array().size(), 1U) << type_files.stringify();
    EXPECT_EQ(type_files.array().front().at("relativePath").string(), "types/primitives.h");

    const auto generated = ordinary_service.handle("source/tree", object({}));
    for (const auto& file : generated.at("files").array()) {
        const auto& relative_path = file.at("relativePath").string();
        EXPECT_NE(relative_path, "types/player.h") << generated.stringify();
        EXPECT_NE(relative_path, "types/test_analyzers_integration.h") << generated.stringify();
        EXPECT_NE(file.at("kind").string(), "function-source") << generated.stringify();
    }
}

/// Supplies an unknown fixture profile to a temporary project and verifies validation rejects it before opening state.
/// The invalid-parameter assertion prevents typoed profile values from silently selecting fixture behavior.
TEST_F(BackendServiceIntegrationTest, ProjectCreateRejectsUnknownFixtureProfile) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-invalid-fixture-profile-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService invalid_service;
    expect_rpc_error(
        [&] {
            return invalid_service.handle(
                "project/create", object({{"project", object({{"id", "rpc-invalid-fixture-profile"},
                                                              {"name", "Invalid fixture profile"},
                                                              {"rootPath", project_root.string()},
                                                              {"binaryPath", fixture_path_.string()},
                                                              {"architecture", "x86-64"},
                                                              {"compiler", "windows-msvc"},
                                                              {"fixtureProfile", "unknown-fixture"}})}}));
        },
        -32602, "fixtureProfile");
}

TEST_F(BackendServiceIntegrationTest, ReadinessAndInvalidLifecycleRequests) {
    BackendService empty_service;
    const auto ready = empty_service.handle("workspace/load", object({}));
    EXPECT_EQ(ready.at("image").at("imageId").string(), "no-image");
    EXPECT_TRUE(ready.at("functions").array().empty());
    EXPECT_EQ(empty_service.handle("project/status", object({})).at("state").string(), "closed");
    EXPECT_TRUE(empty_service.handle("types/get", object({})).array().empty());

    expect_rpc_error(
        [&] {
            return empty_service.handle("analysis/start",
                                        object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}}}));
        },
        -32001, "No project");
    expect_rpc_error([&] { return empty_service.handle("missing/method", object({})); }, -32601, "Unknown method");
    expect_rpc_error([&] { return empty_service.handle("project/create", object({})); }, -32602, "project");
    expect_rpc_error([&] { return empty_service.handle("workspace/initialize", object({{"project", "invalid"}})); },
                     -32602, "project must be an object");
}

/// Verifies complete-history facets, backend search, snapshot cursors, and selected-event inspection.
/// The one-row page forces a continuation so pagination stays ordered and pinned to its first high-water mark.
TEST_F(BackendServiceIntegrationTest, ProjectEventHistorySearchesAndPagesTheFullSnapshot) {
    const auto first = service().handle("events/list", object({{"pageSize", std::int64_t{1}}}));
    ASSERT_EQ(first.at("items").array().size(), 1U);
    ASSERT_FALSE(first.at("nextSequence").is_null());
    const auto& selected = first.at("items").array().front();
    EXPECT_FALSE(selected.at("title").string().empty());
    EXPECT_FALSE(selected.at("eventId").string().empty());

    const auto detail =
        service().handle("events/get", object({{"eventId", selected.at("eventId").string()},
                                               {"snapshotSequence", first.at("snapshotSequence").string()}}));
    ASSERT_FALSE(detail.is_null());
    EXPECT_EQ(detail.at("eventId").string(), selected.at("eventId").string());
    EXPECT_EQ(detail.at("eventType").string(), selected.at("kind").string());
    EXPECT_EQ(detail.at("summary").at("title").string(), selected.at("title").string());
    EXPECT_EQ(detail.at("payloadEncoding").string(), "recode-fields-v1");
    EXPECT_EQ(detail.at("payloadTransferEncoding").string(), "utf8");
    EXPECT_EQ(detail.at("detailsAvailability").string(), "available");
    EXPECT_TRUE(detail.at("payloadComplete").boolean());

    const auto older =
        service().handle("events/list", object({{"snapshotSequence", first.at("snapshotSequence").string()},
                                                {"beforeSequence", first.at("nextSequence").string()},
                                                {"pageSize", std::int64_t{1}}}));
    ASSERT_EQ(older.at("items").array().size(), 1U);
    EXPECT_NE(older.at("items").array().front().at("eventId").string(), selected.at("eventId").string());
    EXPECT_LT(std::stoull(older.at("items").array().front().at("sequence").string()),
              std::stoull(selected.at("sequence").string()));
    EXPECT_EQ(older.at("snapshotSequence").string(), first.at("snapshotSequence").string());

    const auto searched = service().handle("events/list", object({{"kind", selected.at("kind").string()},
                                                                  {"query", selected.at("kind").string()},
                                                                  {"pageSize", std::int64_t{5}}}));
    ASSERT_FALSE(searched.at("items").array().empty());
    EXPECT_EQ(searched.at("items").array().front().at("kind").string(), selected.at("kind").string());

    // Searching a suffix must find imported symbol names even when the query is not a prefix of the stored token.
    const auto substring_search = service().handle(
        "events/list", object({{"kind", "SymbolStateChanged"}, {"query", "count"}, {"pageSize", std::int64_t{100}}}));
    EXPECT_NE(std::ranges::find_if(substring_search.at("items").array(),
                                   [](const JsonValue& item) {
                                       return item.at("summary").string().find("GetTickCount") != std::string::npos;
                                   }),
              substring_search.at("items").array().end());

    const auto facets = service().handle("events/facets", object({}));
    EXPECT_NE(std::ranges::find_if(facets.at("kinds").array(),
                                   [&](const auto& kind) { return kind.string() == selected.at("kind").string(); }),
              facets.at("kinds").array().end());
    expect_rpc_error([&] { return service().handle("events/list", object({{"query", "***"}})); }, -32602,
                     "search must contain");
}

/// Verifies generated functions are deferred until analysis completes and materialized afterward.
/// Workspace initialization and direct source-tree reads must keep the function directory empty before analysis, while
/// accepted analysis must start deferred publication without delaying its RPC response on decompilation.
TEST_F(BackendServiceIntegrationTest, ProjectLifecycleAndWorkspaceInitialization) {
    const auto status = service().handle("project/status", object({}));
    ASSERT_EQ(status.at("state").string(), "open");
    ASSERT_EQ(status.at("analysisStatus").string(), "not-analyzed");
    EXPECT_EQ(status.at("project").at("id").string(), "rpc-real-project");
    EXPECT_TRUE(std::filesystem::path(status.at("project").at("rootPath").string()).is_absolute());
    EXPECT_TRUE(std::filesystem::path(status.at("project").at("binaryPath").string()).is_absolute());

    const auto initialization_started = std::chrono::steady_clock::now();
    const auto initialized = service().handle("workspace/initialize", object({}));
    EXPECT_LT(std::chrono::steady_clock::now() - initialization_started, std::chrono::seconds{2})
        << "Workspace initialization must return without starting pre-analysis function generation";
    EXPECT_EQ(initialized.at("rootRelativePath").string(), "recode");
    EXPECT_FALSE(initialized.at("generationPending").boolean());
    EXPECT_EQ(initialized.at("generation").at("state").string(), "idle");
    EXPECT_GT(initialized.at("files").array().size(), 0U);
    const auto generated_functions_root = project_root_ / "recode" / "functions";
    ASSERT_TRUE(std::filesystem::is_directory(generated_functions_root));
    EXPECT_TRUE(std::filesystem::is_empty(generated_functions_root))
        << "Project open must not create source files below recode/functions";
    EXPECT_TRUE(std::ranges::none_of(initialized.at("files").array(), [](const auto& file) {
        const auto kind = file.at("kind").string();
        return kind == "function-source" || kind == "function-header";
    }));

    // A direct synchronous source-tree query shares the same analysis gate and cannot bypass deferred generation.
    const auto explicitly_queried_tree = service().handle("source/tree", object({}));
    EXPECT_TRUE(std::filesystem::is_empty(generated_functions_root));
    EXPECT_TRUE(std::ranges::none_of(explicitly_queried_tree.at("files").array(), [](const auto& file) {
        const auto kind = file.at("kind").string();
        return kind == "function-source" || kind == "function-header";
    }));

    EXPECT_TRUE(std::filesystem::is_regular_file(project_root_ / ".recode" / "project.json"));
    const auto generated_file =
        std::filesystem::path(initialized.at("files").array().front().at("absolutePath").string());
    ASSERT_TRUE(std::filesystem::is_regular_file(generated_file));
    const auto writable_bits = std::filesystem::perms::owner_write | std::filesystem::perms::group_write |
                               std::filesystem::perms::others_write;
    EXPECT_EQ(std::filesystem::status(generated_file).permissions() & writable_bits, std::filesystem::perms::none);
    EXPECT_TRUE(service().handle("type/file/list", object({})).array().size() >= 2U);

    const auto analysis = service().handle(
        "analysis/start", object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}}}));
    ASSERT_EQ(analysis.at("status").string(), "completed");
    ASSERT_EQ(service().handle("project/status", object({})).at("analysisStatus").string(), "ready");
    const auto generation_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{45};
    auto generation = service().handle("source/tree/status", object({}));
    while ((generation.at("state").string() == "queued" || generation.at("state").string() == "running") &&
           std::chrono::steady_clock::now() < generation_deadline) {
        // Function decompilation runs on its worker so analysis/start does not wait for every generated file.
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
        generation = service().handle("source/tree/status", object({}));
    }
    ASSERT_EQ(generation.at("state").string(), "complete") << generation.stringify();
    const auto analyzed_tree = service().handle("source/tree", object({}));
    EXPECT_FALSE(std::filesystem::is_empty(generated_functions_root));
    EXPECT_TRUE(std::ranges::any_of(analyzed_tree.at("files").array(), [](const auto& file) {
        return file.at("kind").string() == "function-source";
    }));

    const auto snapshot = service().handle("workspace/load", object({}));
    EXPECT_EQ(snapshot.at("backendVersion").string(), "recode-cpp23/1.0");
    EXPECT_FALSE(snapshot.at("backendBuildTimestamp").string().empty());
    EXPECT_EQ(snapshot.at("project").at("state").string(), "open");
    EXPECT_FALSE(snapshot.at("image").at("imageId").string().empty());
    EXPECT_EQ(service().handle("project/close", object({})).at("state").string(), "closed");
}

/// Verifies the real analyzer catalog, selection validation, lifecycle events, and projected revision.
TEST_F(BackendServiceIntegrationTest, NativeAnalysisCatalogAndExecution) {
    const auto catalog = service().handle("analysis/catalog", object({}));
    ASSERT_EQ(catalog.array().size(), 29U);
    EXPECT_TRUE(std::ranges::none_of(catalog.array(), [](const auto& analyzer) {
        return analyzer.at("id").string() == "pe-load" || analyzer.at("id").string() == "native-analysis";
    }));
    const auto ascii_strings = std::ranges::find_if(
        catalog.array(), [](const auto& analyzer) { return analyzer.at("id").string() == "ascii-strings"; });
    ASSERT_NE(ascii_strings, catalog.array().end());
    EXPECT_TRUE(std::ranges::any_of(ascii_strings->at("settings").array(), [](const auto& setting) {
        return setting.at("id").string() == "minimumLength" && setting.at("kind").string() == "number";
    }));
    const auto pdb_universal = std::ranges::find_if(
        catalog.array(), [](const auto& analyzer) { return analyzer.at("id").string() == "pdb-universal"; });
    ASSERT_NE(pdb_universal, catalog.array().end());
    EXPECT_TRUE(std::ranges::any_of(pdb_universal->at("settings").array(), [](const auto& setting) {
        return setting.at("id").string() == "functionRvas" && setting.at("kind").string() == "text";
    }));

    expect_rpc_error([&] { return service().handle("analysis/start", object({})); }, -32602, "at least one");
    expect_rpc_error(
        [&] { return service().handle("analysis/start", object({{"analyzerIds", JsonValue{strings({"unknown"})}}})); },
        -32602, "Unsupported analyzer ID");
    expect_rpc_error(
        [&] {
            return service().handle("analysis/start",
                                    object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}},
                                            {"settings", object({{"ascii-strings", object({{"missing", true}})}})}}));
        },
        -32602, "Unsupported setting");
    expect_rpc_error(
        [&] {
            return service().handle(
                "analysis/start",
                object({{"analyzerIds", JsonValue{strings({"pdb-msdia", "pdb-universal"})}},
                        {"settings", object({{"pdb-msdia", object({{"pdbPath", "msdia.pdb"}})},
                                             {"pdb-universal", object({{"pdbPath", "universal.pdb"}})}})}}));
        },
        -32602, "same PDB path");
    expect_rpc_error(
        [&] {
            return service().handle(
                "analysis/start",
                object({{"analyzerIds", JsonValue{strings({"pdb-universal"})}},
                        {"settings", object({{"pdb-universal", object({{"functionRvas", "0x1000;invalid"}})}})}}));
        },
        -32602, "valid PE-relative integers");
    // Project-load deltas may still be draining after fixture setup, so wait for that single-run slot before testing
    // the explicit analyzer profile instead of letting background scheduling make this integration check flaky.
    const auto selected_analysis = start_analysis_when_idle(
        object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}},
                {"settings", object({{"ascii-strings", object({{"minimumLength", std::int64_t{8}}})}})}}));
    ASSERT_EQ(selected_analysis.at("status").string(), "completed");
    ASSERT_FALSE(selected_analysis.at("events").array().empty());
    EXPECT_TRUE(std::ranges::any_of(selected_analysis.at("events").array(), [](const JsonValue& event) {
        return event.at("analyzerId").string() == "ASCII Strings" &&
               event.at("phase").string() == "completed";
    }));
    EXPECT_TRUE(std::ranges::all_of(selected_analysis.at("events").array(), [](const JsonValue& event) {
        const auto phase = event.at("phase").string();
        return phase == "completed" || phase == "skipped" || phase == "disabled" || phase == "failed";
    }));
    EXPECT_EQ(service().handle("project/status", object({})).at("analysisStatus").string(), "ready");

    // Do not let this intentionally partial analyzer profile contaminate the shared full-analysis fixture.
    const auto closed = service().handle("project/close", object({}));
    EXPECT_EQ(closed.at("state").string(), "closed");
}

/// Verifies a PDB-enabled project imports namespaced aggregate fields and uses them in decompiled function reports.
TEST_F(BackendServiceIntegrationTest, PdbUniversalResolvesFixtureFunctionAndGlobalNames) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-pdb-name-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService pdb_service;
    const auto created =
        pdb_service.handle("project/create", object({{"project", object({{"id", "rpc-pdb-name-project"},
                                                                         {"name", "RPC PDB name integration"},
                                                                         {"rootPath", project_root.string()},
                                                                         {"binaryPath", fixture_path_.string()},
                                                                         {"architecture", "x86-64"},
                                                                         {"compiler", "windows-msvc"},
                                                                         {"fixtureProfile", "test-analyzers-integration"},
                                                                         {"analysisComplete", false}})}}));
    ASSERT_EQ(created.at("state").string(), "open");

    // The ready-on-open path runs native analysis without a configured PDB input, so explicitly run the profile that
    // imports the adjacent sidecar before asserting on PDB-only symbols.
    const auto catalog = pdb_service.handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    for (const auto& analyzer : catalog.array()) {
        // This fixture is covered by the portable PDB reader; registered DIA COM is intentionally optional.
        if (analyzer.at("id").string() != "pdb-msdia")
            analyzer_ids.emplace_back(analyzer.at("id").string());
    }
    ASSERT_FALSE(analyzer_ids.empty());
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    // Project creation can enqueue native analysis before the explicit PDB profile starts.
    const auto analysis = start_analysis_when_idle(
        pdb_service,
        object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()}})}})}}));
    ASSERT_EQ(analysis.at("status").string(), "completed") << analysis.stringify();

    const auto type_summaries = pdb_service.handle("types/get", object({}));
    // Every source-compatible global PDB declaration must own a real header instead of a search fallback path.
    const auto is_cpp_identifier = [](std::string_view name) {
        if (name.empty())
            return false;
        const auto is_initial = [](unsigned char character) {
            return std::isalpha(character) != 0 || character == '_';
        };
        if (!is_initial(static_cast<unsigned char>(name.front())))
            return false;
        return std::ranges::all_of(name.substr(1U), [](unsigned char character) {
            return std::isalnum(character) != 0 || character == '_';
        });
    };
    std::vector<std::string> unbound_global_pdb_types;
    for (const auto& type : type_summaries.array()) {
        const auto kind = type.at("kind").string();
        const bool declaration = kind == "struct" || kind == "union" || kind == "enum" || kind == "typedef";
        if (type.at("id").string().starts_with("type.pdb.named.") &&
            type.at("namespaceName").string().empty() && declaration &&
            is_cpp_identifier(type.at("name").string()) && type.at("fileId").string().empty())
            unbound_global_pdb_types.push_back(type.at("name").string());
    }
    std::ranges::sort(unbound_global_pdb_types);
    std::string unbound_global_pdb_type_names;
    for (const auto& name : unbound_global_pdb_types)
        unbound_global_pdb_type_names += (unbound_global_pdb_type_names.empty() ? "" : ", ") + name;
    EXPECT_TRUE(unbound_global_pdb_types.empty())
        << "Global named PDB declarations without generated type files: " << unbound_global_pdb_type_names;

    const auto ped_type = std::ranges::find_if(type_summaries.array(), [](const JsonValue& type) {
        return type.at("name").string() == "Ped" && type.at("namespaceName").string() == "engine";
    });
    ASSERT_NE(ped_type, type_summaries.array().end()) << type_summaries.stringify();
    EXPECT_TRUE(ped_type->at("fileId").string().starts_with("type-file.pdb.")) << ped_type->stringify();
    const auto type_files = pdb_service.handle("type/file/list", object({}));
    EXPECT_FALSE(std::ranges::any_of(type_files.array(), [](const JsonValue& file) {
        return file.at("relativePath").string() == "types/pdb_imported.h";
    })) << type_files.stringify();
    const auto ped_file = std::ranges::find_if(type_files.array(), [&](const JsonValue& file) {
        return file.at("fileId").string() == ped_type->at("fileId").string();
    });
    ASSERT_NE(ped_file, type_files.array().end()) << type_files.stringify();
    EXPECT_TRUE(ped_file->at("relativePath").string().starts_with("types/pdb/engine/Ped_"))
        << ped_file->stringify();
    const auto type_source_map =
        pdb_service.handle("source/map", object({{"documentPath", ped_file->at("absolutePath").string()}}));
    EXPECT_TRUE(std::ranges::any_of(type_source_map.at("entries").array(), [&](const JsonValue& entry) {
        return entry.at("entityId").string() == ped_type->at("id").string();
    })) << type_source_map.stringify();
    const auto ped_detail = pdb_service.handle("type/get", object({{"typeId", ped_type->at("id")}}));
    const auto health_field = std::ranges::find_if(ped_detail.at("fields").array(), [](const JsonValue& field) {
        return field.at("name").string() == "health";
    });
    ASSERT_NE(health_field, ped_detail.at("fields").array().end()) << ped_detail.stringify();
    EXPECT_EQ(health_field->at("offset").integer(), 24);

    // The CRT host type uses a reserved-looking global spelling, but its complete PDB layout must remain navigable.
    const auto crt_type = std::ranges::find_if(type_summaries.array(), [](const JsonValue& type) {
        return type.at("name").string() == "__crt_cached_ptd_host" && type.at("namespaceName").string().empty();
    });
    ASSERT_NE(crt_type, type_summaries.array().end()) << type_summaries.stringify();
    EXPECT_TRUE(crt_type->at("fileId").string().starts_with("type-file.pdb.")) << crt_type->stringify();
    const auto crt_type_files = pdb_service.handle("type/file/list", object({}));
    const auto crt_type_file = std::ranges::find_if(crt_type_files.array(), [&](const JsonValue& file) {
        return file.at("fileId").string() == crt_type->at("fileId").string();
    });
    ASSERT_NE(crt_type_file, crt_type_files.array().end()) << crt_type_files.stringify();
    EXPECT_TRUE(crt_type_file->at("relativePath").string().starts_with("types/pdb/__crt_cached_ptd_host_"))
        << crt_type_file->stringify();
    const auto crt_detail = pdb_service.handle("type/get", object({{"typeId", crt_type->at("id")}}));
    ASSERT_EQ(crt_detail.at("fields").array().size(), 7U) << crt_detail.stringify();
    const auto current_errno = std::ranges::find_if(crt_detail.at("fields").array(), [](const JsonValue& field) {
        return field.at("name").string() == "_current_errno";
    });
    ASSERT_NE(current_errno, crt_detail.at("fields").array().end()) << crt_detail.stringify();
    EXPECT_EQ(current_errno->at("offset").integer(), 44);
    const auto current_doserrno = std::ranges::find_if(crt_detail.at("fields").array(), [](const JsonValue& field) {
        return field.at("name").string() == "_current_doserrno";
    });
    ASSERT_NE(current_doserrno, crt_detail.at("fields").array().end()) << crt_detail.stringify();
    EXPECT_EQ(current_doserrno->at("offset").integer(), 52);

    // These global CRT/exception records previously appeared in search without owning generated definition files.
    const auto find_global_pdb_type = [&](std::string_view name) {
        return std::ranges::find_if(type_summaries.array(), [&](const JsonValue& type) {
            return type.at("id").string().starts_with("type.pdb.named.") && type.at("name").string() == name &&
                   type.at("namespaceName").string().empty();
        });
    };
    const auto iobuf_type = find_global_pdb_type("_iobuf");
    ASSERT_NE(iobuf_type, type_summaries.array().end()) << type_summaries.stringify();
    EXPECT_TRUE(iobuf_type->at("fileId").string().starts_with("type-file.pdb.")) << iobuf_type->stringify();
    const auto iobuf_file = std::ranges::find_if(type_files.array(), [&](const JsonValue& file) {
        return file.at("fileId").string() == iobuf_type->at("fileId").string();
    });
    ASSERT_NE(iobuf_file, type_files.array().end()) << type_files.stringify();
    EXPECT_TRUE(iobuf_file->at("relativePath").string().starts_with("types/pdb/_iobuf_")) << iobuf_file->stringify();
    const auto iobuf_detail = pdb_service.handle("type/get", object({{"typeId", iobuf_type->at("id")}}));
    EXPECT_TRUE(std::ranges::any_of(iobuf_detail.at("fields").array(), [](const JsonValue& field) {
        return field.at("name").string() == "_Placeholder";
    })) << iobuf_detail.stringify();

    const auto exception_list_type = find_global_pdb_type("_s_ESTypeList");
    ASSERT_NE(exception_list_type, type_summaries.array().end()) << type_summaries.stringify();
    EXPECT_TRUE(exception_list_type->at("fileId").string().starts_with("type-file.pdb."))
        << exception_list_type->stringify();
    const auto exception_list_file = std::ranges::find_if(type_files.array(), [&](const JsonValue& file) {
        return file.at("fileId").string() == exception_list_type->at("fileId").string();
    });
    ASSERT_NE(exception_list_file, type_files.array().end()) << type_files.stringify();
    EXPECT_TRUE(exception_list_file->at("relativePath").string().starts_with("types/pdb/_s_ESTypeList_"))
        << exception_list_file->stringify();
    const auto exception_list_detail =
        pdb_service.handle("type/get", object({{"typeId", exception_list_type->at("id")}}));
    for (const auto expected_field : {"nCount", "dispTypeArray"}) {
        EXPECT_TRUE(std::ranges::any_of(exception_list_detail.at("fields").array(), [&](const JsonValue& field) {
            return field.at("name").string() == expected_field;
        })) << exception_list_detail.stringify();
    }

    // Nested CodeView template aggregates keep their inner names so the recovered field accesses remain meaningful.
    const auto errno_cache = pdb_service.handle("type/get", object({{"typeId", current_errno->at("typeId")}}));
    const auto errno_value = std::ranges::find_if(errno_cache.at("fields").array(), [](const JsonValue& field) {
        return field.at("name").string() == "_value";
    });
    const auto errno_valid = std::ranges::find_if(errno_cache.at("fields").array(), [](const JsonValue& field) {
        return field.at("name").string() == "_valid";
    });
    ASSERT_NE(errno_value, errno_cache.at("fields").array().end()) << errno_cache.stringify();
    ASSERT_NE(errno_valid, errno_cache.at("fields").array().end()) << errno_cache.stringify();

    const auto fclose_workspace = pdb_service.handle("workspace/load", object({}));
    const auto fclose_function = std::ranges::find_if(
        fclose_workspace.at("functions").array(), [](const JsonValue& function) {
            return function.at("name").string() == "_fclose_internal";
        });
    ASSERT_NE(fclose_function, fclose_workspace.at("functions").array().end()) << fclose_workspace.stringify();
    // Prime the selected artifact so the later source-tree pass renders its declaration from the PDB-backed signature.
    const auto fclose_decompiled =
        pdb_service.handle("decompiler/get", object({{"functionId", fclose_function->at("id")}}));
    EXPECT_NE(fclose_decompiled.at("source").string().find("_current_errno"), std::string::npos)
        << fclose_decompiled.at("source").string();

    const auto fclose_reports = pdb_service.handle(
        "function/reports/generate", object({{"functionIds", JsonValue::Array{fclose_function->at("id")}}}));
    ASSERT_EQ(fclose_reports.at("generatedFunctionCount").integer(), 1) << fclose_reports.stringify();
    const auto& fclose_markdown = fclose_reports.at("reports").array().front().at("markdown").string();
    EXPECT_NE(fclose_markdown.find("param_2->_current_errno"), std::string::npos) << fclose_markdown;
    EXPECT_NE(fclose_markdown.find("._valid"), std::string::npos) << fclose_markdown;
    EXPECT_NE(fclose_markdown.find("._value"), std::string::npos) << fclose_markdown;

    const auto damage_results = pdb_service.handle(
        "search/global", object({{"query", "snapshot_damage"}, {"filter", "functions"},
                                 {"requestId", "pdb-snapshot-damage-type"}}));
    const auto damage_function = std::ranges::find_if(damage_results.at("results").array(), [](const JsonValue& row) {
        return row.at("name").string() == "snapshot_damage";
    });
    ASSERT_NE(damage_function, damage_results.at("results").array().end()) << damage_results.stringify();
    const auto damage_reports = pdb_service.handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{damage_function->at("id")}}}));
    ASSERT_EQ(damage_reports.at("generatedFunctionCount").integer(), 1) << damage_reports.stringify();
    const auto& damage_markdown = damage_reports.at("reports").array().front().at("markdown").string();
    EXPECT_NE(damage_markdown.find("engine::Ped* param_1"), std::string::npos) << damage_markdown;
    EXPECT_NE(damage_markdown.find("param_1->health"), std::string::npos) << damage_markdown;
    const auto exception_spec_function = std::ranges::find_if(
        fclose_workspace.at("functions").array(), [](const JsonValue& function) {
            return function.at("name").string() == "IsInExceptionSpec";
        });
    ASSERT_NE(exception_spec_function, fclose_workspace.at("functions").array().end())
        << fclose_workspace.stringify();
    // Prime this function too, because the source tree only materializes cached function artifacts synchronously.
    const auto exception_spec_decompiled =
        pdb_service.handle("decompiler/get", object({{"functionId", exception_spec_function->at("id")}}));
    EXPECT_NE(exception_spec_decompiled.at("source").string().find("_s_ESTypeList"), std::string::npos)
        << exception_spec_decompiled.at("source").string();

    // Imported PDB fields need stable source-map IDs so F2 and Change Type target the real declaration from body uses.
    const auto pdb_source_tree = pdb_service.handle("source/tree", object({}));
    std::set<std::string> sourceable_global_pdb_file_ids;
    for (const auto& type : type_summaries.array()) {
        const auto kind = type.at("kind").string();
        const bool declaration = kind == "struct" || kind == "union" || kind == "enum" || kind == "typedef";
        if (type.at("id").string().starts_with("type.pdb.named.") &&
            type.at("namespaceName").string().empty() && declaration &&
            is_cpp_identifier(type.at("name").string()))
            sourceable_global_pdb_file_ids.insert(type.at("fileId").string());
    }
    for (const auto& file_id : sourceable_global_pdb_file_ids) {
        const auto binding = std::ranges::find_if(type_files.array(), [&](const JsonValue& file) {
            return file.at("fileId").string() == file_id;
        });
        ASSERT_NE(binding, type_files.array().end()) << "Missing PDB type/file binding: " << file_id;
        const auto generated_header = std::ranges::find_if(
            pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
                return file.at("kind").string() == "type-header" && file.at("fileId").string() == file_id;
            });
        ASSERT_NE(generated_header, pdb_source_tree.at("files").array().end())
            << "Missing generated PDB header for " << file_id;
        EXPECT_TRUE(generated_header->at("materialized").boolean()) << generated_header->stringify();
        EXPECT_TRUE(std::filesystem::is_regular_file(generated_header->at("absolutePath").string()))
            << generated_header->stringify();
    }

    const auto fclose_header = std::ranges::find_if(
        pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
            return file.at("kind").string() == "function-header" &&
                   file.at("entityId").string() == fclose_function->at("id").string();
        });
    ASSERT_NE(fclose_header, pdb_source_tree.at("files").array().end()) << pdb_source_tree.stringify();
    std::ifstream fclose_header_file(fclose_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(fclose_header_file) << fclose_header->stringify();
    const std::string fclose_header_source((std::istreambuf_iterator<char>(fclose_header_file)),
                                           std::istreambuf_iterator<char>());
    fclose_header_file.close();
    EXPECT_NE(fclose_header_source.find("#include \"types/pdb/__crt_cached_ptd_host_"), std::string::npos)
        << fclose_header_source;
    EXPECT_NE(fclose_header_source.find("#include \"types/pdb/_iobuf_"), std::string::npos) << fclose_header_source;

    // Read each generated PDB header to ensure its file binding points at a materialized definition for F12.
    const auto iobuf_header = std::ranges::find_if(pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
        return file.at("kind").string() == "type-header" &&
               file.at("fileId").string() == iobuf_type->at("fileId").string();
    });
    ASSERT_NE(iobuf_header, pdb_source_tree.at("files").array().end()) << pdb_source_tree.stringify();
    std::ifstream iobuf_header_file(iobuf_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(iobuf_header_file) << iobuf_header->stringify();
    const std::string iobuf_header_source((std::istreambuf_iterator<char>(iobuf_header_file)),
                                          std::istreambuf_iterator<char>());
    iobuf_header_file.close();
    EXPECT_NE(iobuf_header_source.find("struct alignas(8) _iobuf"), std::string::npos) << iobuf_header_source;
    EXPECT_NE(iobuf_header_source.find("_Placeholder"), std::string::npos) << iobuf_header_source;

    const auto crt_header = std::ranges::find_if(pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
        return file.at("kind").string() == "type-header" &&
               file.at("fileId").string() == crt_type->at("fileId").string();
    });
    ASSERT_NE(crt_header, pdb_source_tree.at("files").array().end()) << pdb_source_tree.stringify();
    std::ifstream crt_header_file(crt_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(crt_header_file) << crt_header->stringify();
    const std::string crt_header_source((std::istreambuf_iterator<char>(crt_header_file)),
                                        std::istreambuf_iterator<char>());
    crt_header_file.close();
    EXPECT_NE(crt_header_source.find("_current_errno"), std::string::npos) << crt_header_source;
    EXPECT_NE(crt_header_source.find("_current_doserrno"), std::string::npos) << crt_header_source;

    const auto exception_list_header =
        std::ranges::find_if(pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
            return file.at("kind").string() == "type-header" &&
                   file.at("fileId").string() == exception_list_type->at("fileId").string();
        });
    ASSERT_NE(exception_list_header, pdb_source_tree.at("files").array().end()) << pdb_source_tree.stringify();
    std::ifstream exception_list_header_file(exception_list_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(exception_list_header_file) << exception_list_header->stringify();
    const std::string exception_list_header_source((std::istreambuf_iterator<char>(exception_list_header_file)),
                                                   std::istreambuf_iterator<char>());
    exception_list_header_file.close();
    EXPECT_NE(exception_list_header_source.find("struct alignas(4) _s_ESTypeList"), std::string::npos)
        << exception_list_header_source;
    EXPECT_NE(exception_list_header_source.find("nCount"), std::string::npos) << exception_list_header_source;
    EXPECT_NE(exception_list_header_source.find("dispTypeArray"), std::string::npos) << exception_list_header_source;

    const auto exception_spec_header =
        std::ranges::find_if(pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
            return file.at("kind").string() == "function-header" &&
                   file.at("entityId").string() == exception_spec_function->at("id").string();
        });
    ASSERT_NE(exception_spec_header, pdb_source_tree.at("files").array().end()) << pdb_source_tree.stringify();
    std::ifstream exception_spec_header_file(exception_spec_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(exception_spec_header_file) << exception_spec_header->stringify();
    const std::string exception_spec_header_source((std::istreambuf_iterator<char>(exception_spec_header_file)),
                                                   std::istreambuf_iterator<char>());
    exception_spec_header_file.close();
    EXPECT_NE(exception_spec_header_source.find("#include \"types/pdb/_s_ESTypeList_"), std::string::npos)
        << exception_spec_header_source;

    // Search navigation must use the owned generated paths, never the legacy synthetic `types/<name>.h` fallback.
    const auto iobuf_search = pdb_service.handle(
        "search/global", object({{"query", "_iobuf"}, {"filter", "types"}, {"requestId", "pdb-type-iobuf"}}));
    const auto iobuf_search_result = std::ranges::find_if(
        iobuf_search.at("results").array(), [](const JsonValue& result) {
            return result.at("kind").string() == "types" && result.at("name").string() == "_iobuf";
        });
    ASSERT_NE(iobuf_search_result, iobuf_search.at("results").array().end()) << iobuf_search.stringify();
    EXPECT_EQ(iobuf_search_result->at("navigation").at("file").string(), iobuf_file->at("absolutePath").string());

    const auto exception_list_search = pdb_service.handle(
        "search/global", object({{"query", "_s_ESTypeList"}, {"filter", "types"},
                                 {"requestId", "pdb-type-exception-list"}}));
    const auto exception_list_search_result = std::ranges::find_if(
        exception_list_search.at("results").array(), [](const JsonValue& result) {
            return result.at("kind").string() == "types" && result.at("name").string() == "_s_ESTypeList";
        });
    ASSERT_NE(exception_list_search_result, exception_list_search.at("results").array().end())
        << exception_list_search.stringify();
    EXPECT_EQ(exception_list_search_result->at("navigation").at("file").string(),
              exception_list_file->at("absolutePath").string());

    const auto damage_source = std::ranges::find_if(
        pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
            return file.at("kind").string() == "function-source" &&
                   file.at("entityId").string() == damage_function->at("id").string();
        });
    ASSERT_NE(damage_source, pdb_source_tree.at("files").array().end()) << pdb_source_tree.stringify();
    const auto damage_source_map =
        pdb_service.handle("source/map", object({{"documentPath", damage_source->at("absolutePath")}}));
    const auto health_use = std::ranges::find_if(
        damage_source_map.at("entries").array(), [](const JsonValue& entry) {
            return entry.at("entityType").string() == "field" && entry.at("name").string() == "health";
        });
    ASSERT_NE(health_use, damage_source_map.at("entries").array().end()) << damage_source_map.stringify();
    EXPECT_EQ(health_use->at("entityId").string(), health_field->at("id").string());
    const auto resolved_health_use = pdb_service.handle(
        "source/resolveSymbol",
        object({{"documentPath", damage_source->at("absolutePath")},
                {"line", health_use->at("range").at("startLine")},
                {"character", health_use->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_health_use.is_null()) << damage_source_map.stringify();
    EXPECT_EQ(resolved_health_use.at("entityType").string(), "field");
    EXPECT_EQ(resolved_health_use.at("fieldId").string(), health_field->at("id").string());

    const auto status = pdb_service.handle("project/status", object({}));
    ASSERT_EQ(status.at("analysisStatus").string(), "ready") << status.stringify();
    ASSERT_TRUE(status.at("project").at("analysisComplete").boolean()) << status.stringify();
    const auto image = pdb_service.handle("workspace/load", object({})).at("image");
    const auto preferred_base = std::stoull(image.at("preferredImageBase").string(), nullptr, 0);

    // These first names map to the generated labels from the user report; the additional PDB-only records ensure the
    // complete profile actually loads the sidecar rather than passing solely because of PE export metadata.
    const auto function_results = pdb_service.handle(
        "search/global",
        object({{"query", "update_entity"}, {"filter", "functions"}, {"requestId", "pdb-function-name-address"}}));
    // Require the exact source name so a generated FUN_ label cannot satisfy this address lookup.
    const auto function = std::ranges::find_if(function_results.at("results").array(), [](const auto& result) {
        return result.at("name").string() == "update_entity";
    });
    ASSERT_NE(function, function_results.at("results").array().end()) << function_results.stringify();
    EXPECT_EQ(function->at("navigation").at("address").string(),
              std::format("0x{:X}", fixture_symbols().function_address("update_entity", preferred_base)))
        << function->stringify();

    const auto global_results = pdb_service.handle(
        "search/global",
        object({{"query", "engine_state"}, {"filter", "all"}, {"requestId", "pdb-global-name-address"}}));
    // Require the exact source name so a generated DAT_ label cannot satisfy this address lookup.
    const auto global = std::ranges::find_if(global_results.at("results").array(), [](const auto& result) {
        return result.at("name").string() == "engine_state" && result.at("kind").string() == "globals";
    });
    ASSERT_NE(global, global_results.at("results").array().end()) << global_results.stringify();
    EXPECT_EQ(global->at("navigation").at("address").string(),
              std::format("0x{:X}", fixture_symbols().global_address("engine_state", preferred_base)))
        << global->stringify();

    const auto filtered_global_results = pdb_service.handle(
        "search/global",
        object({{"query", "engine_state"}, {"filter", "globals"}, {"requestId", "pdb-global-filter"}}));
    const auto filtered_global =
        std::ranges::find_if(filtered_global_results.at("results").array(), [](const auto& result) {
            return result.at("name").string() == "engine_state" && result.at("kind").string() == "globals";
        });
    ASSERT_NE(filtered_global, filtered_global_results.at("results").array().end())
        << filtered_global_results.stringify();
    EXPECT_EQ(filtered_global->at("navigation").at("address").string(),
              std::format("0x{:X}", fixture_symbols().global_address("engine_state", preferred_base)));

    const auto pdb_only_function_results =
        pdb_service.handle("search/global", object({{"query", "engine::Entity::update"},
                                                    {"filter", "functions"},
                                                    {"requestId", "pdb-only-function-name-address"}}));
    // Search accepts the qualified PDB spelling while the result keeps the canonical basename for display.
    const auto pdb_only_function_address =
        std::format("0x{:X}", fixture_symbols().function_address("engine::Entity::update", preferred_base));
    const auto pdb_only_function =
        std::ranges::find_if(pdb_only_function_results.at("results").array(),
                             [&](const auto& result) {
                                 return result.at("navigation").at("address").string() == pdb_only_function_address;
                             });
    ASSERT_NE(pdb_only_function, pdb_only_function_results.at("results").array().end())
        << pdb_only_function_results.stringify();
    EXPECT_EQ(pdb_only_function->at("name").string(), "update") << pdb_only_function->stringify();

    const auto pdb_only_global_results = pdb_service.handle(
        "search/global",
        object({{"query", "engine_static_cache"}, {"filter", "all"}, {"requestId", "pdb-only-global-name-address"}}));
    // This non-exported static name proves PDB global data records entered the project search index.
    const auto pdb_only_global =
        std::ranges::find_if(pdb_only_global_results.at("results").array(),
                             [](const auto& result) { return result.at("name").string() == "engine_static_cache"; });
    ASSERT_NE(pdb_only_global, pdb_only_global_results.at("results").array().end())
        << pdb_only_global_results.stringify();
    EXPECT_EQ(pdb_only_global->at("navigation").at("address").string(),
              std::format("0x{:X}", fixture_symbols().data_address("engine_static_cache", preferred_base)))
        << pdb_only_global->stringify();

    EXPECT_EQ(pdb_service.handle("project/close", object({})).at("state").string(), "closed");
}

/// Verifies named PDB arrays and language-declared Sleigh operations survive native function-report generation.
TEST_F(BackendServiceIntegrationTest, PdbUniversalResolvesDynamicGlobalArraysAndLockUserOperations) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-pdb-lock-userops-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService pdb_service;
    const auto created = pdb_service.handle(
        "project/create",
        object({{"project", object({{"id", "rpc-pdb-lock-userops-project"},
                                    {"name", "RPC PDB lock user-operation integration"},
                                    {"rootPath", project_root.string()},
                                    {"binaryPath", fixture_path_.string()},
                                    {"architecture", "x86-64"},
                                    {"compiler", "windows-msvc"},
                                    {"analysisComplete", false}})}}));
    ASSERT_EQ(created.at("state").string(), "open");

    // Select the portable PDB analyzer so the test exercises the CodeView type index from the adjacent sidecar.
    const auto catalog = pdb_service.handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    for (const auto& analyzer : catalog.array())
        if (analyzer.at("id").string() != "pdb-msdia")
            analyzer_ids.emplace_back(analyzer.at("id").string());
    ASSERT_FALSE(analyzer_ids.empty());
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    const auto analysis = start_analysis_when_idle(
        pdb_service,
        object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()}})}})}}));
    ASSERT_EQ(analysis.at("status").string(), "completed") << analysis.stringify();

    // Confirm the portable PDB installed each array at the oracle's preferred-image address before testing decompilation.
    const std::array expected_arrays{
        std::pair<std::string_view, std::string_view>{"function_pointers", "0x14001A000"},
        std::pair<std::string_view, std::string_view>{"module_handles", "0x140017D80"},
        std::pair<std::string_view, std::string_view>{"module_names", "0x14000CC90"},
        std::pair<std::string_view, std::string_view>{"function_pointers", "0x140017F48"},
        std::pair<std::string_view, std::string_view>{"module_handles", "0x140017F30"},
        std::pair<std::string_view, std::string_view>{"module_names", "0x140010EB0"},
    };
    for (const auto& [name, address] : expected_arrays) {
        const auto global_results = pdb_service.handle(
            "search/global", object({{"query", std::string{name}}, {"filter", "globals"},
                                     {"requestId", "pdb-global-" + std::string{name}}}));
        const auto global = std::ranges::find_if(global_results.at("results").array(), [&](const JsonValue& row) {
            return row.at("name").string() == name && row.at("navigation").at("address").string() == address;
        });
        ASSERT_NE(global, global_results.at("results").array().end()) << global_results.stringify();
    }

    const auto image = pdb_service.handle("workspace/load", object({}));
    const auto preferred_base = std::stoull(image.at("image").at("preferredImageBase").string(), nullptr, 0);

    // Select by preferred-image RVA and return only the C section so low-p-code diagnostics cannot satisfy source
    // assertions for native CALLOTHER names.
    const auto generated_c_at_rva = [&](std::uint32_t rva) {
        const auto entry = std::format("0x{:X}", preferred_base + rva);
        const auto selected = std::ranges::find_if(image.at("functions").array(), [&](const JsonValue& row) {
            return row.at("entry").string() == entry;
        });
        EXPECT_NE(selected, image.at("functions").array().end()) << image.stringify();
        if (selected == image.at("functions").array().end())
            return std::string{};
        const auto generated = pdb_service.handle(
            "function/reports/generate",
            object({{"functionIds", JsonValue::Array{selected->at("id")}}}));
        EXPECT_EQ(generated.at("generatedFunctionCount").integer(), 1) << generated.stringify();
        if (generated.at("reports").array().empty())
            return std::string{};
        const std::string& function_markdown = generated.at("reports").array().front().at("markdown").string();
        const auto c_section = function_markdown.find("## Decompiled C");
        EXPECT_NE(c_section, std::string::npos) << function_markdown;
        return c_section == std::string::npos ? std::string{} : function_markdown.substr(c_section);
    };

    const std::string cached_export_c = generated_c_at_rva(0x3A7CU);
    EXPECT_NE(cached_export_c.find("function_pointers["), std::string::npos) << cached_export_c;
    EXPECT_NE(cached_export_c.find("module_handles["), std::string::npos) << cached_export_c;
    EXPECT_NE(cached_export_c.find("module_names["), std::string::npos) << cached_export_c;
    EXPECT_EQ(cached_export_c.find("0x14001a000"), std::string::npos) << cached_export_c;
    EXPECT_EQ(cached_export_c.find("0x140017d80"), std::string::npos) << cached_export_c;
    EXPECT_EQ(cached_export_c.find("0x14000cc90"), std::string::npos) << cached_export_c;
    EXPECT_NE(cached_export_c.find("LOCK();"), std::string::npos) << cached_export_c;
    EXPECT_NE(cached_export_c.find("UNLOCK();"), std::string::npos) << cached_export_c;
    EXPECT_EQ(cached_export_c.find("userop_17"), std::string::npos) << cached_export_c;
    EXPECT_EQ(cached_export_c.find("userop_18"), std::string::npos) << cached_export_c;

    const std::string function_lookup_c = generated_c_at_rva(0x88CCU);
    EXPECT_NE(function_lookup_c.find("function_pointers["), std::string::npos) << function_lookup_c;
    EXPECT_NE(function_lookup_c.find("module_handles["), std::string::npos) << function_lookup_c;
    EXPECT_NE(function_lookup_c.find("module_names["), std::string::npos) << function_lookup_c;
    EXPECT_EQ(function_lookup_c.find("0x140017f48"), std::string::npos) << function_lookup_c;
    EXPECT_EQ(function_lookup_c.find("0x140017f30"), std::string::npos) << function_lookup_c;
    EXPECT_EQ(function_lookup_c.find("0x140010eb0"), std::string::npos) << function_lookup_c;
    EXPECT_NE(function_lookup_c.find("LOCK();"), std::string::npos) << function_lookup_c;
    EXPECT_NE(function_lookup_c.find("UNLOCK();"), std::string::npos) << function_lookup_c;
    EXPECT_EQ(function_lookup_c.find("userop_17"), std::string::npos) << function_lookup_c;
    EXPECT_EQ(function_lookup_c.find("userop_18"), std::string::npos) << function_lookup_c;
    EXPECT_EQ(pdb_service.handle("project/close", object({})).at("state").string(), "closed");
}

/// Verifies PDB-backed reports preserve imported IAT and CRT wrapper argument and return contracts.
TEST_F(BackendServiceIntegrationTest, FunctionReportGenerationPreservesImportedTailWrapperCalls) {
    // The report scenario selects the expanded PDB fixture; this guard leaves shared tests with a clean event store.
    const auto close_shared_project = [this](void*) noexcept {
        try {
            if (service().handle("project/status", object({})).at("state").string() == "open")
                static_cast<void>(service().handle("project/close", object({})));
        } catch (...) {
            // Cleanup must not hide an assertion or RPC failure from the imported-tail regression.
        }
    };
    // The custom deleter only closes the shared service; the non-null fixture pointer is a borrowed lifetime token.
    const std::unique_ptr<void, decltype(close_shared_project)> close_shared_project_on_exit{this,
                                                                                           close_shared_project};

    const auto catalog = service().handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    for (const auto& analyzer : catalog.array()) {
        const auto& analyzer_id = analyzer.at("id").string();
        // The report fixture's supported PDB path avoids making this regression depend on registered DIA COM.
        if (analyzer_id != "pdb-msdia")
            analyzer_ids.emplace_back(analyzer_id);
    }
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    const auto analysis = start_analysis_when_idle(
        object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()}})}})}}));
    ASSERT_EQ(analysis.at("status").string(), "completed") << analysis.stringify();

    // The matching project symbol and BRANCHIND input are the two canonical facts the decompiler adapter combines.
    const auto import_results = service().handle(
        "search/global", object({{"query", "FlsGetValue"}, {"filter", "functions"}, {"requestId", "h6-import"}}));
    const auto import_symbol = std::ranges::find_if(import_results.at("results").array(), [](const JsonValue& row) {
        return row.at("name").string() == "FlsGetValue" && row.at("category").string() == "import";
    });
    ASSERT_NE(import_symbol, import_results.at("results").array().end()) << import_results.stringify();
    EXPECT_EQ(import_symbol->at("navigation").at("address").string(), "0x14000C0D8");
    const auto image = service().handle("workspace/load", object({})).at("image").at("imageId").string();
    const auto wrapper_instruction = service().handle(
        "instructions/get", object({{"imageId", image}, {"startAddress", "0x140003C8C"},
                                    {"endAddress", "0x140003C8C"}}));
    ASSERT_EQ(wrapper_instruction.at("instructions").array().size(), 1U) << wrapper_instruction.stringify();
    const auto& wrapper_pcode = wrapper_instruction.at("instructions").array().front().at("pcode").array();
    ASSERT_EQ(wrapper_pcode.size(), 1U) << wrapper_instruction.stringify();
    EXPECT_NE(wrapper_pcode.front().at("text").string().find("BRANCHIND ram[0x14000c0d8]"), std::string::npos)
        << wrapper_instruction.stringify();

    constexpr std::array<std::tuple<std::string_view, std::string_view, std::string_view>, 3> expectations{{
        {"0x140003C8C", "FlsGetValue(param_1)", "void_t* __cdecl __acrt_FlsGetValue(uint4 param_1)"},
        {"0x140003CA0", "FlsSetValue(param_1,param_2)",
         "int4 __cdecl __acrt_FlsSetValue(uint4 param_1, void_t* param_2)"},
        {"0x140003CA8", "InitializeCriticalSectionEx(param_1,param_2,param_3)",
         "int4 __cdecl __acrt_InitializeCriticalSectionEx(_RTL_CRITICAL_SECTION* param_1, uint4 param_2, "
         "uint4 param_3)"},
    }};
    JsonValue::Array function_ids;
    for (const auto& expectation : expectations)
        function_ids.emplace_back(function_id_at_entry(std::get<0>(expectation)));

    // Selecting only these functions guarantees fresh decompilation requests and keeps the test independent of the
    // much larger whole-corpus report-generation batch.
    const auto generated =
        service().handle("function/reports/generate", object({{"functionIds", JsonValue{std::move(function_ids)}}}));
    ASSERT_EQ(generated.at("generatedFunctionCount").integer(), 3) << generated.stringify();
    for (const auto& [address, expected_call, expected_signature] : expectations) {
        const auto report = std::ranges::find_if(generated.at("reports").array(), [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, generated.at("reports").array().end()) << address;
        const auto& markdown = report->at("markdown").string();
        EXPECT_NE(markdown.find(std::string{"- **Signature:** `"} + std::string{expected_signature} + "`"),
                  std::string::npos)
            << address << "\n" << markdown;
        const auto call_offset = markdown.find(expected_call);
        ASSERT_NE(call_offset, std::string::npos) << address << "\n" << markdown;
        EXPECT_NE(markdown.find("return", call_offset + expected_call.size()), std::string::npos)
            << "The imported call result must remain connected to the wrapper's return value: " << address << "\n"
            << markdown;
        EXPECT_EQ(markdown.find("WARNING: Treating indirect jump as call"), std::string::npos)
            << address << "\n" << markdown;
    }

    // The same RPC path must replace a native FUN_<address> declaration when the project knows the real function name.
    const auto named_function = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{function_id_at_entry("0x140002AB4")}}}));
    ASSERT_EQ(named_function.at("generatedFunctionCount").integer(), 1) << named_function.stringify();
    const auto& named_markdown = named_function.at("reports").array().front().at("markdown").string();
    const auto c_fence_start = named_markdown.find("```c", named_markdown.find("## Decompiled C"));
    ASSERT_NE(c_fence_start, std::string::npos) << named_markdown;
    const auto c_source_start = c_fence_start + std::string_view{"```c"}.size();
    const auto c_source_end = named_markdown.find("```", c_source_start);
    ASSERT_NE(c_source_end, std::string::npos) << named_markdown;
    const auto named_c_source = std::string_view{named_markdown}.substr(c_source_start, c_source_end - c_source_start);
    EXPECT_NE(named_c_source.find("__acrt_errno_map_os_error_ptd("), std::string_view::npos) << named_markdown;
    EXPECT_EQ(named_c_source.find("FUN_140002AB4("), std::string_view::npos) << named_markdown;

    // The eight-argument fixture wraps its native declaration, so this RPC check protects name propagation across lines.
    const auto multiline_named_function = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{function_id_at_entry("0x140001BF0")}}}));
    ASSERT_EQ(multiline_named_function.at("generatedFunctionCount").integer(), 1)
        << multiline_named_function.stringify();
    const auto& multiline_named_markdown = multiline_named_function.at("reports").array().front().at("markdown").string();
    EXPECT_EQ(multiline_named_function.at("reports").array().front().at("name").string(),
              "snapshot_eight_argument_caller")
        << multiline_named_markdown;
    const auto multiline_c_fence_start =
        multiline_named_markdown.find("```c", multiline_named_markdown.find("## Decompiled C"));
    ASSERT_NE(multiline_c_fence_start, std::string::npos) << multiline_named_markdown;
    const auto multiline_c_source_start = multiline_c_fence_start + std::string_view{"```c"}.size();
    const auto multiline_c_source_end = multiline_named_markdown.find("```", multiline_c_source_start);
    ASSERT_NE(multiline_c_source_end, std::string::npos) << multiline_named_markdown;
    const auto multiline_named_c_source = std::string_view{multiline_named_markdown}.substr(
        multiline_c_source_start, multiline_c_source_end - multiline_c_source_start);
    EXPECT_NE(multiline_named_c_source.find("snapshot_eight_argument_caller("), std::string_view::npos)
        << multiline_named_markdown;
    EXPECT_EQ(multiline_named_c_source.find("FUN_140001BF0("), std::string_view::npos) << multiline_named_markdown;

    // This larger function ends in an imported tail branch, but its own zero-parameter ABI is not TerminateProcess's
    // ABI. Its two values must remain sourced from the caller body until an imported prototype is available.
    const auto watson = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{function_id_at_entry("0x14000299C")}}}));
    ASSERT_EQ(watson.at("generatedFunctionCount").integer(), 1) << watson.stringify();
    ASSERT_EQ(watson.at("reports").array().size(), 1U);
    const auto& watson_markdown = watson.at("reports").array().front().at("markdown").string();
    EXPECT_NE(watson_markdown.find("TerminateProcess(xVar3,0xc0000417)"), std::string::npos) << watson_markdown;
    EXPECT_EQ(watson_markdown.find("DAT_14000c080"), std::string::npos) << watson_markdown;

    // These internal CRT procedures have PDB prototypes even though the default analyzer profile leaves them
    // untyped. Their stack arguments and live return values must survive the PDB-to-project-to-report pipeline.
    constexpr std::array<std::tuple<std::string_view, std::size_t, bool>, 9> crt_signatures{{
        {"0x140002828", 5U, false},
        {"0x140004ED4", 6U, true},
        {"0x1400053A0", 1U, true},
        {"0x140005A98", 8U, true},
        {"0x1400069E8", 4U, true},
        {"0x140007618", 12U, false},
        {"0x140007F20", 8U, true},
        {"0x140008158", 8U, true},
        {"0x1400094E0", 5U, true},
    }};
    JsonValue::Array crt_function_ids;
    for (const auto& [address, expected_parameter_count, expected_non_void_return] : crt_signatures) {
        static_cast<void>(expected_parameter_count);
        static_cast<void>(expected_non_void_return);
        crt_function_ids.emplace_back(function_id_at_entry(address));
    }
    const auto crt_reports = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue{std::move(crt_function_ids)}}}));
    ASSERT_EQ(crt_reports.at("generatedFunctionCount").integer(),
              static_cast<std::int64_t>(crt_signatures.size()))
        << crt_reports.stringify();
    // The C printer wraps long calls across lines; compare the rendered operand sequence independently of formatting.
    const auto compact_source = [](std::string_view source) {
        std::string compact;
        compact.reserve(source.size());
        for (const unsigned char character : source) {
            if (!std::isspace(character))
                compact.push_back(static_cast<char>(character));
        }
        return compact;
    };
    for (const auto& [address, expected_parameter_count, expected_non_void_return] : crt_signatures) {
        const auto function_id = function_id_at_entry(address);
        const auto metadata = service().handle("function/get", object({{"functionId", function_id}}));
        EXPECT_EQ(metadata.at("parameterCount").integer(),
                  static_cast<std::int64_t>(expected_parameter_count))
            << address << "\n" << metadata.stringify();
        if (expected_non_void_return)
            EXPECT_NE(metadata.at("returnType").string(), "void_t") << address << "\n" << metadata.stringify();
        else
            EXPECT_EQ(metadata.at("returnType").string(), "void_t") << address << "\n" << metadata.stringify();

        const auto report = std::ranges::find_if(crt_reports.at("reports").array(), [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, crt_reports.at("reports").array().end()) << address;
        const auto& markdown = report->at("markdown").string();
        EXPECT_NE(markdown.find("- **Signature:** `"), std::string::npos) << address << "\n" << markdown;
        if (expected_non_void_return) {
            const auto code_start = markdown.find("## Decompiled C");
            ASSERT_NE(code_start, std::string::npos) << address << "\n" << markdown;
            EXPECT_NE(markdown.find("return", code_start), std::string::npos) << address << "\n" << markdown;
        }
        if (address == "0x140004ED4") {
            const auto compact = compact_source(markdown);
            EXPECT_NE(compact.find("MultiByteToWideChar(param_1,param_2,param_3,param_4,param_5,param_6)"),
                      std::string::npos)
                << markdown;
            EXPECT_EQ(compact.find("DAT_14000c130"), std::string::npos) << markdown;
        }
        if (address == "0x140005A98") {
            const auto compact = compact_source(markdown);
            EXPECT_NE(compact.find("WideCharToMultiByte(param_1,param_2,param_3,param_4,param_5,param_6,param_7,lpUsedDefaultChar)"),
                      std::string::npos)
                << markdown;
            EXPECT_EQ(compact.find("DAT_14000c140"), std::string::npos) << markdown;
        }
    }

    // The wrapper's five inputs are forwarded into its internal helper, including the two stack-passed values.
    const auto invalid_parameter_report = std::ranges::find_if(
        crt_reports.at("reports").array(), [](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == "0x140002828";
        });
    ASSERT_NE(invalid_parameter_report, crt_reports.at("reports").array().end());
    const auto& invalid_parameter_markdown = invalid_parameter_report->at("markdown").string();
    EXPECT_NE(invalid_parameter_markdown.find("_invalid_parameter_internal(param_1,param_2,param_3,param_4,param_5"),
              std::string::npos)
        << invalid_parameter_markdown;
}

/// Verifies PDB-backed C++ methods retain namespace paths while function declarations use their short basenames.
TEST_F(BackendServiceIntegrationTest, FunctionReportGenerationPreservesPdbMethodNamespaces) {
    const auto close_shared_project = [this](void*) noexcept {
        try {
            if (service().handle("project/status", object({})).at("state").string() == "open")
                static_cast<void>(service().handle("project/close", object({})));
        } catch (...) {
            // Cleanup must not hide a namespace or report assertion from the isolated method-label scenario.
        }
    };
    const std::unique_ptr<void, decltype(close_shared_project)> close_shared_project_on_exit{this,
                                                                                           close_shared_project};

    const auto catalog = service().handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    for (const auto& analyzer : catalog.array()) {
        const auto& analyzer_id = analyzer.at("id").string();
        // The raw PDB provider is sufficient for this scope test and does not depend on registered DIA COM.
        if (analyzer_id != "pdb-msdia")
            analyzer_ids.emplace_back(analyzer_id);
    }
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    const auto analysis = start_analysis_when_idle(
        object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()}})}})}}));
    ASSERT_EQ(analysis.at("status").string(), "completed") << analysis.stringify();

    constexpr std::array<std::tuple<std::string_view, std::string_view, std::string_view>, 3> member_namespaces{{
        {"0x140001070", "add", "demangle_fixture::Calculator"},
        {"0x140001E90", "Asset", "engine::Asset"},
        {"0x140002090", "kind", "engine::Entity"},
    }};
    JsonValue::Array member_function_ids;
    for (const auto& member : member_namespaces)
        member_function_ids.emplace_back(function_id_at_entry(std::get<0>(member)));
    const auto member_reports = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue{std::move(member_function_ids)}}}));
    ASSERT_EQ(member_reports.at("generatedFunctionCount").integer(), 3) << member_reports.stringify();
    for (const auto& [address, expected_name, expected_namespace] : member_namespaces) {
        const auto report = std::ranges::find_if(
            member_reports.at("reports").array(), [&](const JsonValue& candidate) {
                return candidate.at("entryAddress").string() == address;
            });
        ASSERT_NE(report, member_reports.at("reports").array().end()) << address;
        EXPECT_EQ(report->at("name").string(), expected_name) << address;
        const auto& markdown = report->at("markdown").string();
        EXPECT_NE(markdown.find(std::string{"# Function `"} + std::string{expected_name} + "` at `" +
                                std::string{address} + "`"),
                  std::string::npos)
            << markdown;
        EXPECT_NE(markdown.find(std::string{"- **Namespace:** `"} + std::string{expected_namespace} + "`"),
                  std::string::npos)
            << markdown;
        if (address == "0x140001E90")
            EXPECT_NE(markdown.find("- **Signature:** `engine::Asset* __thiscall Asset("), std::string::npos)
                << markdown;
        const auto c_fence_start = markdown.find("```c", markdown.find("## Decompiled C"));
        ASSERT_NE(c_fence_start, std::string::npos) << markdown;
        const auto c_source_start = c_fence_start + std::string_view{"```c"}.size();
        const auto c_source_end = markdown.find("```", c_source_start);
        ASSERT_NE(c_source_end, std::string::npos) << markdown;
        const auto c_source = std::string_view{markdown}.substr(c_source_start, c_source_end - c_source_start);
        EXPECT_NE(c_source.find(std::string{expected_name} + "("), std::string_view::npos) << markdown;
    }
}

/// Verifies that named PE exports reach the native symbol table used by single-function report generation.
TEST_F(BackendServiceIntegrationTest, FunctionReportGenerationPreservesNamedExportGlobalNames) {
    // The project loader materializes PE exports before analyzers run; use that stable state to keep this name check
    // focused on the symbol-to-decompiler boundary instead of spending minutes rebuilding unrelated PDB analysis.
    const auto close_shared_project = [this](void*) noexcept {
        try {
            if (service().handle("project/status", object({})).at("state").string() == "open")
                static_cast<void>(service().handle("project/close", object({})));
        } catch (...) {
            // Cleanup must not hide the analyzer or report assertion that ended this focused scenario.
        }
    };
    const std::unique_ptr<void, decltype(close_shared_project)> close_shared_project_on_exit{this,
                                                                                           close_shared_project};
    const auto globals = service().handle(
        "search/global", object({{"query", "engine_state"}, {"filter", "globals"}, {"requestId", "snapshot-engine-state"}}));
    const auto engine_state = std::ranges::find_if(globals.at("results").array(), [](const JsonValue& result) {
        return result.at("name").string() == "engine_state";
    });
    ASSERT_NE(engine_state, globals.at("results").array().end()) << globals.stringify();
    ASSERT_EQ(engine_state->at("navigation").at("address").string(), "0x140017AB4") << engine_state->stringify();
    ASSERT_TRUE(engine_state->at("id").string().starts_with("export-")) << engine_state->stringify();

    const auto report = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{function_id_at_entry("0x140001000")}}}));
    ASSERT_EQ(report.at("generatedFunctionCount").integer(), 1) << report.stringify();
    ASSERT_EQ(report.at("reports").array().size(), 1U);
    const auto& markdown = report.at("reports").array().front().at("markdown").string();
    EXPECT_NE(markdown.find("engine_state = engine_state + 0x11"), std::string::npos) << markdown;
    EXPECT_EQ(markdown.find("DAT_140017ab4"), std::string::npos) << markdown;
}

/// Verifies PDB-aligned reports, exact flow ownership, imported tail-call names and arguments, and event-store isolation.
TEST_F(BackendServiceIntegrationTest, FunctionReportGenerationWritesAllOracleStyleFiles) {
    // The report test selects the PDB-backed snapshot fixture; closing the shared service on every exit gives later
    // focused snapshot analyses a fresh event store instead of reusing this all-analyzer run's listing identities.
    const auto close_shared_project = [this](void*) noexcept {
        try {
            if (service().handle("project/status", object({})).at("state").string() == "open")
                static_cast<void>(service().handle("project/close", object({})));
        } catch (...) {
            // Cleanup must not hide the assertion or RPC error that ended the report-generation test.
        }
    };
    // The custom deleter only closes the shared service; the non-null fixture pointer is a borrowed lifetime token.
    const std::unique_ptr<void, decltype(close_shared_project)> close_shared_project_on_exit{this,
                                                                                           close_shared_project};
    const auto catalog = service().handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    std::vector<const JsonValue*> selected_analyzers;
    for (const auto& analyzer : catalog.array()) {
        const auto& analyzer_id = analyzer.at("id").string();
        // Match the shared RPC fixture policy: DIA requires a machine-registered COM server and has separate tests.
        if (analyzer_id == "pdb-msdia")
            continue;
        analyzer_ids.emplace_back(analyzer_id);
        selected_analyzers.push_back(std::addressof(analyzer));
    }
    ASSERT_FALSE(analyzer_ids.empty()) << "The native analyzer catalog returned no selectable analyzers";

    // Ghidra searches for the matching PDB beside the PE; pass that same sidecar to the selected native profile so
    // missing function entries and names measure analyzer behavior instead of different input configuration.
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    const auto analysis = start_analysis_when_idle(
        object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()}})}})}}));
    ASSERT_EQ(analysis.at("status").string(), "completed") << analysis.stringify();

    const auto reports = service().handle("function/reports/generate", object({}));
    ASSERT_GT(reports.at("totalLocalFunctionCount").integer(), 0) << reports.stringify();
    ASSERT_EQ(reports.at("generatedFunctionCount").integer(), reports.at("totalLocalFunctionCount").integer())
        << reports.stringify();
    ASSERT_EQ(reports.at("functionOrder").string(), "entryAddressAscending");
    ASSERT_EQ(reports.at("reports").array().size(),
              static_cast<std::size_t>(reports.at("totalLocalFunctionCount").integer()));

    // The root ABI is reused for a resolved import only by one-instruction wrappers; a larger root retains the
    // independently recovered inputs to its indirect TerminateProcess call.
    const auto watson = std::ranges::find_if(reports.at("reports").array(), [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x14000299C";
    });
    ASSERT_NE(watson, reports.at("reports").array().end());
    const auto& watson_markdown = watson->at("markdown").string();
    EXPECT_NE(watson_markdown.find("TerminateProcess(xVar3,0xc0000417)"), std::string::npos) << watson_markdown;
    EXPECT_EQ(watson_markdown.find("DAT_14000c080"), std::string::npos) << watson_markdown;

    // The PE fixture stores qsort's cold body and cookie epilogue as chained unwind rows; the native report must
    // preserve them as one function, retain its separate branch-reachable regions, and avoid fragment functions.
    const auto& qsort_report = reports.at("reports").array();
    // This report depends on carrying the named PE data export into native global-symbol setup.
    const auto filler_engine_a = std::ranges::find_if(qsort_report, [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x140001000";
    });
    ASSERT_NE(filler_engine_a, qsort_report.end());
    const auto filler_engine_a_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue::Array{filler_engine_a->at("functionId")}}}));
    ASSERT_EQ(filler_engine_a_selected.at("generatedFunctionCount").integer(), 1)
        << filler_engine_a_selected.stringify();
    ASSERT_EQ(filler_engine_a_selected.at("reports").array().size(), 1U);
    const auto& filler_engine_a_markdown =
        filler_engine_a_selected.at("reports").array().front().at("markdown").string();
    EXPECT_NE(filler_engine_a_markdown.find("engine_state = engine_state + 0x11"), std::string::npos)
        << filler_engine_a_markdown;
    EXPECT_EQ(filler_engine_a_markdown.find("DAT_140017ab4"), std::string::npos) << filler_engine_a_markdown;

    const auto qsort = std::find_if(qsort_report.begin(), qsort_report.end(), [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x140002200";
    });
    ASSERT_NE(qsort, qsort_report.end());
    EXPECT_EQ(qsort->at("originalInstructionCount").integer(), 263);
    EXPECT_NE(qsort->at("markdown").string().find("- **Body address count:** `916`"), std::string::npos);
    EXPECT_NE(qsort->at("markdown").string().find(
                  "- **Body ranges:** `0x140002200-0x14000244B, 0x140002450-0x140002597`"),
              std::string::npos)
        << qsort->at("markdown").string();
    EXPECT_EQ(qsort->at("markdown").string().find("Function flows out of bounds"), std::string::npos)
        << qsort->at("markdown").string();
    EXPECT_EQ(qsort->at("markdown").string().find("halt_missing()"), std::string::npos)
        << qsort->at("markdown").string();
    const auto qsort_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue::Array{qsort->at("functionId")}}}));
    ASSERT_EQ(qsort_selected.at("generatedFunctionCount").integer(), 1) << qsort_selected.stringify();
    ASSERT_EQ(qsort_selected.at("reports").array().size(), 1U);
    const auto& qsort_selected_markdown = qsort_selected.at("reports").array().front().at("markdown").string();
    EXPECT_EQ(qsort_selected_markdown.find("Function flows out of bounds"), std::string::npos)
        << qsort_selected_markdown;
    EXPECT_EQ(qsort_selected_markdown.find("halt_missing()"), std::string::npos) << qsort_selected_markdown;
    const auto qsort_candidates =
        service().handle("function/candidates", object({{"functionId", qsort->at("functionId")}}));
    const auto exact_qsort_candidate = std::ranges::find_if(
        qsort_candidates.at("candidates").array(), [](const JsonValue& candidate) {
            const auto& ranges = candidate.at("bodyRanges").array();
            return ranges.size() == 2U && ranges[0].at("start").string() == "0x140002200" &&
                   ranges[0].at("endExclusive").string() == "0x14000244C" &&
                   ranges[1].at("start").string() == "0x140002450" &&
                   ranges[1].at("endExclusive").string() == "0x140002598";
        });
    EXPECT_NE(exact_qsort_candidate, qsort_candidates.at("candidates").array().end())
        << qsort_candidates.stringify();
    EXPECT_TRUE(exact_qsort_candidate != qsort_candidates.at("candidates").array().end() &&
                exact_qsort_candidate->at("eligible").boolean())
        << qsort_candidates.stringify();
    EXPECT_EQ(std::ranges::count_if(qsort_candidates.at("candidates").array(), [](const JsonValue& candidate) {
                  return candidate.at("eligible").boolean();
              }),
              1U)
        << qsort_candidates.stringify();
    EXPECT_TRUE(std::none_of(qsort_report.begin(), qsort_report.end(), [](const JsonValue& report) {
        const auto& address = report.at("entryAddress").string();
        return address == "0x140002292" || address == "0x140002578";
    }));

    // Low p-code proves this bounded mask-indexed table even though its callback entries are outside the root body.
    // A second pass must include only complete, type-compatible target bodies and preserve their return expressions.
    const auto invoke_callback = std::ranges::find_if(qsort_report, [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x140001290";
    });
    ASSERT_NE(invoke_callback, qsort_report.end());
    const auto invoke_callback_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue::Array{invoke_callback->at("functionId")}}}));
    ASSERT_EQ(invoke_callback_selected.at("generatedFunctionCount").integer(), 1)
        << invoke_callback_selected.stringify();
    ASSERT_EQ(invoke_callback_selected.at("reports").array().size(), 1U);
    const auto& invoke_callback_markdown = invoke_callback_selected.at("reports").array().front().at("markdown").string();
    EXPECT_EQ(invoke_callback_markdown.find("Function flows out of bounds"), std::string::npos)
        << invoke_callback_markdown;
    EXPECT_EQ(invoke_callback_markdown.find("halt_missing()"), std::string::npos) << invoke_callback_markdown;
    EXPECT_NE(invoke_callback_markdown.find("param_2 + 0x11"), std::string::npos) << invoke_callback_markdown;
    EXPECT_NE(invoke_callback_markdown.find("param_2 << 3"), std::string::npos) << invoke_callback_markdown;
    EXPECT_NE(invoke_callback_markdown.find("0xffa5a5a5"), std::string::npos) << invoke_callback_markdown;
    EXPECT_NE(invoke_callback_markdown.find("param_2"), std::string::npos) << invoke_callback_markdown;
    EXPECT_NE(invoke_callback_markdown.find("return"), std::string::npos) << invoke_callback_markdown;

    // The IAT value at this helper's first tail jump can resemble a one-entry switch table; it must not extend the
    // helper body to another function and create a synthetic out-of-bounds halt absent from the Ghidra report.
    const auto fls_get_value = std::ranges::find_if(qsort_report, [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x140008A1C";
    });
    ASSERT_NE(fls_get_value, qsort_report.end());
    const auto& fls_get_value_markdown = fls_get_value->at("markdown").string();
    EXPECT_EQ(fls_get_value_markdown.find("Function flows out of bounds"), std::string::npos)
        << fls_get_value_markdown;
    EXPECT_EQ(fls_get_value_markdown.find("halt_missing()"), std::string::npos) << fls_get_value_markdown;
    const auto fls_get_value_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue::Array{fls_get_value->at("functionId")}}}));
    ASSERT_EQ(fls_get_value_selected.at("generatedFunctionCount").integer(), 1)
        << fls_get_value_selected.stringify();
    ASSERT_EQ(fls_get_value_selected.at("reports").array().size(), 1U);
    const auto& fls_get_value_selected_markdown =
        fls_get_value_selected.at("reports").array().front().at("markdown").string();
    EXPECT_EQ(fls_get_value_selected_markdown.find("halt_missing()"), std::string::npos)
        << fls_get_value_selected_markdown;

    // A read-only PE constant used as a float operand must fold to its numeric value before C rendering.
    const auto combine = std::ranges::find_if(qsort_report, [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x1400010C0";
    });
    ASSERT_NE(combine, qsort_report.end());
    const auto& combine_markdown = combine->at("markdown").string();
    EXPECT_NE(combine_markdown.find("0.25"), std::string::npos) << combine_markdown;
    EXPECT_EQ(combine_markdown.find("DAT_14000c390"), std::string::npos) << combine_markdown;
    EXPECT_EQ(combine_markdown.find("(float)"), std::string::npos) << combine_markdown;
    EXPECT_EQ(combine_markdown.find("(float4)"), std::string::npos) << combine_markdown;
    EXPECT_EQ(combine_markdown.find("in_XMM4"), std::string::npos) << combine_markdown;

    // Re-request the previously false-positive CRT helper through the explicit selector so this RPC path verifies
    // the corrected no-return flag and its returning instruction body against the oracle-backed function entry.
    const auto getptd = std::ranges::find_if(qsort_report, [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x1400070E8";
    });
    ASSERT_NE(getptd, qsort_report.end());
    const auto getptd_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue::Array{getptd->at("functionId")}}}));
    ASSERT_EQ(getptd_selected.at("generatedFunctionCount").integer(), 1) << getptd_selected.stringify();
    ASSERT_EQ(getptd_selected.at("reports").array().size(), 1U);
    const auto& getptd_markdown = getptd_selected.at("reports").array().front().at("markdown").string();
    EXPECT_NE(getptd_markdown.find("- **Body ranges:** `0x1400070E8-0x1400070FF`"), std::string::npos);
    EXPECT_NE(getptd_markdown.find("- **No return:** `false`"), std::string::npos);

    // Select every oracle-disputed PDB procedure together so the RPC path verifies imported CodeView flags in its
    // serialized function reports, not only in the analyzer's in-memory context. The two ExitProcess callers also
    // prove that an exact imported terminal CALLIND retains its observed argument and no-return status without
    // borrowing the caller ABI.
    const std::array<std::string_view, 7> pdb_no_return_addresses{
        "0x140001890", "0x14000299C", "0x1400031E8", "0x14000327C", "0x140006138", "0x140008CA8", "0x140008D50"};
    JsonValue::Array pdb_no_return_function_ids;
    for (const std::string_view address : pdb_no_return_addresses) {
        const auto report = std::ranges::find_if(qsort_report, [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, qsort_report.end()) << address;
        pdb_no_return_function_ids.emplace_back(report->at("functionId"));
    }
    const auto pdb_no_return_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue{std::move(pdb_no_return_function_ids)}}}));
    ASSERT_EQ(pdb_no_return_selected.at("generatedFunctionCount").integer(),
              static_cast<std::int64_t>(pdb_no_return_addresses.size()))
        << pdb_no_return_selected.stringify();
    for (const std::string_view address : {std::string_view{"0x140001890"}, std::string_view{"0x1400031E8"}}) {
        const auto report = std::ranges::find_if(pdb_no_return_selected.at("reports").array(), [&](const JsonValue& row) {
            return row.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, pdb_no_return_selected.at("reports").array().end()) << address;
        const auto& markdown = report->at("markdown").string();
        EXPECT_EQ(markdown.find("Function flows out of bounds"), std::string::npos) << markdown;
        EXPECT_EQ(markdown.find("halt_missing()"), std::string::npos) << markdown;
        EXPECT_NE(markdown.find("ExitProcess("), std::string::npos) << markdown;
        EXPECT_EQ(markdown.find("ExitProcess()"), std::string::npos) << markdown;
        EXPECT_EQ(markdown.find("ExitProcess((uint8)"), std::string::npos) << markdown;
    }
    for (const std::string_view address : pdb_no_return_addresses) {
        const auto report = std::ranges::find_if(
            pdb_no_return_selected.at("reports").array(), [&](const JsonValue& candidate) {
                return candidate.at("entryAddress").string() == address;
            });
        ASSERT_NE(report, pdb_no_return_selected.at("reports").array().end()) << address;
        EXPECT_NE(report->at("markdown").string().find("- **No return:** `true`"), std::string::npos) << address;
    }

    // Select the three IAT jump wrappers so reports verify the PDB ABI and the imported call's name and arguments.
    constexpr std::array<std::tuple<std::string_view, std::string_view, std::string_view, std::string_view>, 3>
        import_stub_expectations{{
            {"0x140003C8C", "__acrt_FlsGetValue", "void_t* __cdecl __acrt_FlsGetValue(uint4 param_1)",
             "FlsGetValue(param_1)"},
            {"0x140003CA0", "__acrt_FlsSetValue", "int4 __cdecl __acrt_FlsSetValue(uint4 param_1, void_t* param_2)",
             "FlsSetValue(param_1,param_2)"},
            {"0x140003CA8", "__acrt_InitializeCriticalSectionEx",
             "int4 __cdecl __acrt_InitializeCriticalSectionEx(_RTL_CRITICAL_SECTION* param_1, uint4 param_2, "
             "uint4 param_3)", "InitializeCriticalSectionEx(param_1,param_2,param_3)"},
    }};
    JsonValue::Array import_stub_function_ids;
    for (const auto& [address, expected_name, expected_signature, expected_call] : import_stub_expectations) {
        const auto report = std::ranges::find_if(qsort_report, [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, qsort_report.end()) << address;
        EXPECT_EQ(report->at("name").string(), expected_name);
        EXPECT_NE(report->at("markdown").string().find(std::string{"- **Signature:** `"} +
                                                        std::string{expected_signature} + "`"),
                  std::string::npos)
            << address;
        import_stub_function_ids.emplace_back(report->at("functionId"));
    }
    const auto import_stub_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue{std::move(import_stub_function_ids)}}}));
    ASSERT_EQ(import_stub_selected.at("generatedFunctionCount").integer(),
              static_cast<std::int64_t>(import_stub_expectations.size()))
        << import_stub_selected.stringify();
    for (const auto& [address, expected_name, expected_signature, expected_call] : import_stub_expectations) {
        const auto report = std::ranges::find_if(
            import_stub_selected.at("reports").array(), [&](const JsonValue& candidate) {
                return candidate.at("entryAddress").string() == address;
            });
        ASSERT_NE(report, import_stub_selected.at("reports").array().end()) << address;
        const auto& markdown = report->at("markdown").string();
        EXPECT_NE(markdown.find(std::string{"- **Signature:** `"} + std::string{expected_signature} + "`"),
                  std::string::npos)
            << address << "\n" << markdown;
        EXPECT_NE(markdown.find(expected_call), std::string::npos) << address << "\n" << markdown;
        EXPECT_EQ(markdown.find("WARNING: Treating indirect jump as call"), std::string::npos)
            << address << "\n" << markdown;
        EXPECT_NE(markdown.find("- **Calling convention:** `__cdecl`"), std::string::npos) << address;
        EXPECT_NE(markdown.find(std::string{"# Function `"} + std::string{expected_name} + "` at `" +
                                std::string{address} + "`"),
                  std::string::npos)
            << address;
        EXPECT_NE(markdown.find("- **Function kind:** `ordinary`"), std::string::npos) << address;
        EXPECT_NE(markdown.find("- **Thunk:** `false`"), std::string::npos) << address;
        EXPECT_NE(markdown.find(std::string{"- **Body ranges:** `"} + std::string{address} + "-" +
                                (address == "0x140003C8C" ? "0x140003C92" :
                                 address == "0x140003CA0" ? "0x140003CA6" : "0x140003CAE") + "`"),
                  std::string::npos)
            << address;
    }

    // Re-generate the representative member reports through the public RPC selector so tests compare persisted,
    // canonical prototypes rather than only the temporary analyzer context. Function identifiers stay unqualified;
    // PDB namespaces remain explicit in report metadata and receiver types.
    constexpr std::array<std::tuple<std::string_view, std::string_view, std::string_view, std::string_view>, 3>
        member_signature_expectations{{
            {"0x140001070", "add", "Calculator",
             "int4 __thiscall add(demangle_fixture::Calculator* this, int4 param_1, int4 param_2)"},
            {"0x140001E90", "Asset", "Asset", "engine::Asset* __thiscall Asset(engine::Asset* this, uint4 param_1)"},
            {"0x140002090", "kind", "Entity", "int1* __thiscall kind(engine::Entity* this)"},
        }};
    JsonValue::Array member_function_ids;
    for (const auto& [address, expected_name, receiver_type, expected_signature] : member_signature_expectations) {
        static_cast<void>(receiver_type);
        const auto report = std::ranges::find_if(qsort_report, [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, qsort_report.end()) << address;
        EXPECT_NE(report->at("name").string().find(expected_name), std::string::npos) << address;
        EXPECT_NE(report->at("markdown").string().find(std::string{"- **Signature:** `"} +
                                                        std::string{expected_signature} + "`"),
                  std::string::npos)
            << address;
        member_function_ids.emplace_back(report->at("functionId"));
    }
    const auto member_reports = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue{std::move(member_function_ids)}}}));
    ASSERT_EQ(member_reports.at("generatedFunctionCount").integer(),
              static_cast<std::int64_t>(member_signature_expectations.size()))
        << member_reports.stringify();
    for (const auto& [address, expected_name, receiver_type, expected_signature] : member_signature_expectations) {
        const auto report = std::ranges::find_if(
            member_reports.at("reports").array(), [&](const JsonValue& candidate) {
                return candidate.at("entryAddress").string() == address;
            });
        ASSERT_NE(report, member_reports.at("reports").array().end()) << address;
        const auto& markdown = report->at("markdown").string();
        EXPECT_NE(markdown.find(std::string{"# Function `"} + std::string{expected_name}), std::string::npos)
            << address << "\n" << markdown;
        EXPECT_NE(markdown.find(std::string{"- **Signature:** `"} + std::string{expected_signature} + "`"),
                  std::string::npos)
            << address << "\n" << markdown;
        EXPECT_NE(markdown.find("- **Calling convention:** `__thiscall`"), std::string::npos)
            << address << "\n" << markdown;
        EXPECT_NE(markdown.find(std::string{receiver_type} + "* this"), std::string::npos)
            << address << "\n" << markdown;
        const auto decompiled = markdown.find("## Decompiled C");
        ASSERT_NE(decompiled, std::string::npos) << address;
        const auto c_body = std::string_view{markdown}.substr(decompiled);
        if (address == "0x140001070")
            EXPECT_NE(c_body.find("param_1 + param_2"), std::string_view::npos) << markdown;
        else if (address == "0x140001E90")
            EXPECT_NE(c_body.find("return this;"), std::string_view::npos) << markdown;
        else
            // The literal-string recovery should render the entity name directly instead of an integer pointer cast.
            EXPECT_NE(c_body.find("return \"Entity\";"), std::string_view::npos) << markdown;
    }

    // The imported PDB prototype now identifies update_entity's second parameter, allowing the indirect virtual
    // damage call to retain both the object receiver and its value while the later kind call retains its receiver.
    const auto update_entity_seed = std::ranges::find_if(qsort_report, [](const JsonValue& candidate) {
        return candidate.at("entryAddress").string() == "0x1400012B0";
    });
    ASSERT_NE(update_entity_seed, qsort_report.end());
    const auto update_entity_selected = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue{JsonValue::Array{update_entity_seed->at("functionId")}}}}));
    ASSERT_EQ(update_entity_selected.at("generatedFunctionCount").integer(), 1);
    ASSERT_EQ(update_entity_selected.at("reports").array().size(), 1U);
    const auto& update_entity_markdown = update_entity_selected.at("reports").array().front().at("markdown").string();
    EXPECT_NE(update_entity_markdown.find(
                  "- **Signature:** `int4 __cdecl update_entity(engine::Entity* param_1, int4 param_2)`"),
              std::string::npos)
        << update_entity_markdown;
    const auto update_entity_c_start = update_entity_markdown.find("## Decompiled C");
    ASSERT_NE(update_entity_c_start, std::string::npos) << update_entity_markdown;
    const auto update_entity_c = std::string_view{update_entity_markdown}.substr(update_entity_c_start);
    const auto damage_call_start = update_entity_c.find("iVar1 = ");
    ASSERT_NE(damage_call_start, std::string_view::npos) << update_entity_c;
    const auto damage_call_end = update_entity_c.find(';', damage_call_start);
    ASSERT_NE(damage_call_end, std::string_view::npos) << update_entity_c;
    const auto damage_call = update_entity_c.substr(damage_call_start, damage_call_end - damage_call_start);
    EXPECT_NE(damage_call.find(")(param_1,"), std::string_view::npos) << damage_call;
    EXPECT_NE(damage_call.find("CONCAT44("), std::string_view::npos) << damage_call;
    EXPECT_NE(damage_call.find(",param_2))"), std::string_view::npos) << damage_call;
    const auto kind_call_start = update_entity_c.find("pcVar2 = ", damage_call_end);
    ASSERT_NE(kind_call_start, std::string_view::npos) << update_entity_c;
    const auto kind_call_end = update_entity_c.find(';', kind_call_start);
    ASSERT_NE(kind_call_end, std::string_view::npos) << update_entity_c;
    const auto kind_call = update_entity_c.substr(kind_call_start, kind_call_end - kind_call_start);
    EXPECT_NE(kind_call.find("(param_1)"), std::string_view::npos) << kind_call;

    // Re-request only abort's affected call chain so the regression checks the RPC selector path and its oracle-visible
    // boundaries after no-return analysis has repaired previously truncated callers.
    const std::array<std::string_view, 4> abort_chain_addresses{
        "0x140002B38", "0x140003288", "0x1400032D0", "0x140003A60"};
    JsonValue::Array abort_chain_function_ids;
    for (const std::string_view address : abort_chain_addresses) {
        const auto report = std::ranges::find_if(qsort_report, [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, qsort_report.end()) << address;
        abort_chain_function_ids.emplace_back(report->at("functionId"));
    }
    const auto abort_chain = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue{std::move(abort_chain_function_ids)}}}));
    ASSERT_EQ(abort_chain.at("generatedFunctionCount").integer(),
              static_cast<std::int64_t>(abort_chain_addresses.size()))
        << abort_chain.stringify();
    const auto& abort_chain_reports = abort_chain.at("reports").array();
    // The selected response is ordered by address, making each exact body assertion independent of request order.
    const auto selected_report_at = [&](std::string_view address) -> const JsonValue* {
        const auto report = std::ranges::find_if(abort_chain_reports, [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        return report == abort_chain_reports.end() ? nullptr : std::addressof(*report);
    };
    const auto abort_report = selected_report_at("0x140002B38");
    ASSERT_NE(abort_report, nullptr);
    const auto& abort_markdown = abort_report->at("markdown").string();
    EXPECT_GE(abort_report->at("originalInstructionCount").integer(), 20);
    const bool oracle_abort_range = abort_markdown.find("0x140002B38-0x140002B8C") != std::string::npos;
    const bool includes_exit_trap_padding = abort_markdown.find("0x140002B38-0x140002B8D") != std::string::npos;
    EXPECT_TRUE(oracle_abort_range || includes_exit_trap_padding) << abort_markdown;
    // Require every oracle instruction; the only currently accepted extension is one INT3 byte after the unresolved _exit wrapper.
    const std::array<std::string_view, 20> oracle_abort_instruction_addresses{
        "0x140002B38", "0x140002B3C", "0x140002B41", "0x140002B44", "0x140002B46", "0x140002B4B",
        "0x140002B50", "0x140002B57", "0x140002B59", "0x140002B5E", "0x140002B64", "0x140002B66",
        "0x140002B68", "0x140002B6D", "0x140002B6F", "0x140002B75", "0x140002B7A", "0x140002B7E",
        "0x140002B83", "0x140002B88"};
    for (const std::string_view address : oracle_abort_instruction_addresses) {
        const auto heading = std::string{"### `"} + std::string{address} + "` ";
        EXPECT_NE(abort_markdown.find(heading), std::string::npos) << address;
    }
    const auto guarded_call_report = selected_report_at("0x140003288");
    ASSERT_NE(guarded_call_report, nullptr);
    EXPECT_EQ(guarded_call_report->at("originalInstructionCount").integer(), 21);
    EXPECT_NE(guarded_call_report->at("markdown").string().find(
                  "- **Body ranges:** `0x140003288-0x1400032CF`"),
              std::string::npos);
    EXPECT_NE(guarded_call_report->at("markdown").string().find("- **No return:** `false`"), std::string::npos);
    const auto handler_report = selected_report_at("0x1400032D0");
    ASSERT_NE(handler_report, nullptr);
    EXPECT_EQ(handler_report->at("originalInstructionCount").integer(), 12);
    EXPECT_NE(handler_report->at("markdown").string().find(
                  "- **Body ranges:** `0x1400032D0-0x1400032FD`"),
              std::string::npos);
    EXPECT_NE(handler_report->at("markdown").string().find("- **No return:** `false`"), std::string::npos);
    const auto unlock_report = selected_report_at("0x140003A60");
    ASSERT_NE(unlock_report, nullptr);
    EXPECT_EQ(unlock_report->at("originalInstructionCount").integer(), 5);
    EXPECT_NE(unlock_report->at("markdown").string().find("- **No return:** `false`"), std::string::npos);

    // Explicit selectors are ordered by function entry, not by caller array order, before applying the limit.
    const auto& first_page = reports.at("reports").array();
    const auto selected = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{first_page[1].at("functionId"), first_page[0].at("functionId")}},
                {"limit", std::int64_t{1}}}));
    ASSERT_EQ(selected.at("generatedFunctionCount").integer(), 1);
    EXPECT_EQ(selected.at("reports").array().front().at("functionId").string(),
              first_page[0].at("functionId").string());

    const auto report_directory = std::filesystem::path{RECODE_RUNTIME_RPC_TEST_SOURCE_DIR} / "reports" /
                                  "native-function-report-generation";
    std::error_code filesystem_error;
    std::filesystem::create_directories(report_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << "Could not create report directory: " << filesystem_error.message();

    // Remove only prior function documents owned by this test so stale addresses cannot look like current output.
    for (std::filesystem::directory_iterator entry{report_directory, filesystem_error}, end;
         !filesystem_error && entry != end; entry.increment(filesystem_error)) {
        if (!entry->is_regular_file(filesystem_error) || filesystem_error)
            break;
        const auto filename = entry->path().filename().string();
        if (filename.starts_with("FUN_") && entry->path().extension() == ".md") {
            std::filesystem::remove(entry->path(), filesystem_error);
            if (filesystem_error)
                break;
        }
    }
    ASSERT_FALSE(filesystem_error) << "Could not prepare report directory: " << filesystem_error.message();

    const auto workspace = service().handle("workspace/load", object({}));
    const auto& image = workspace.at("image");
    std::size_t instruction_total{};
    std::size_t pcode_total{};
    std::ostringstream summary;
    summary << "# Native function report generation\n\n"
            << "## Input and analysis\n\n"
            << "- Executable: `services/analyzers/tests/data/test_analyzers_integration.exe`\n"
            << "- Architecture: `" << image.at("architecture").string() << "`\n"
            << "- Image base: `" << image.at("imageBase").string() << "`\n"
            << "- Image end: `" << image.at("imageEnd").string() << "`\n"
            << "- Backend version: `" << workspace.at("backendVersion").string() << "`\n"
            << "- Analysis status: `" << analysis.at("status").string() << "`\n"
            << "- Local functions in project: `" << reports.at("totalLocalFunctionCount").integer() << "`\n"
            << "- Reports generated: `" << reports.at("generatedFunctionCount").integer() << "`\n"
            << "- Function order: entry address ascending\n"
            << "- Explicit per-analyzer settings: `pdb-universal.pdbPath` uses the adjacent fixture PDB; other analyzer "
               "catalog defaults apply\n"
            << "- `pdb-msdia` was omitted because it requires machine-registered DIA COM and has dedicated tests.\n\n"
            << "## Selected analyzers\n\n";
    for (const auto* analyzer : selected_analyzers) {
        summary << "- `" << analyzer->at("id").string() << "` - " << analyzer->at("name").string() << "\n";
        for (const auto& setting : analyzer->at("settings").array())
            summary << "  - `" << setting.at("id").string() << "` default: `"
                    << setting.at("defaultValue").stringify() << "`\n";
    }

    summary << "\n## Generated functions\n\n"
            << "| # | Name | Entry address | Original instructions | P-code operations | Report |\n"
            << "| ---: | --- | --- | ---: | ---: | --- |\n";
    std::uint64_t previous_entry{};
    bool first_report = true;
    for (std::size_t index = 0; index < reports.at("reports").array().size(); ++index) {
        const auto& report = reports.at("reports").array()[index];
        const auto address = report.at("entryAddress").string();
        const auto numeric_entry = std::stoull(address, nullptr, 0);
        ASSERT_TRUE(first_report || previous_entry < numeric_entry)
            << "Function report order does not match PyGhidra address ordering: " << address;
        first_report = false;
        previous_entry = numeric_entry;

        const auto filename = std::format("FUN_{:X}.md", numeric_entry);
        const auto markdown = report.at("markdown").string();
        EXPECT_NE(markdown.find("# Function "), std::string::npos) << filename;
        EXPECT_NE(markdown.find("## Function information"), std::string::npos) << filename;
        EXPECT_NE(markdown.find("## Call relationships"), std::string::npos) << filename;
        EXPECT_NE(markdown.find("<summary>Show called and calling functions</summary>"), std::string::npos) << filename;
        EXPECT_NE(markdown.find("### Functions called"), std::string::npos) << filename;
        EXPECT_NE(markdown.find("### Calling functions"), std::string::npos) << filename;
        EXPECT_NE(markdown.find("<details>"), std::string::npos) << filename;
        EXPECT_NE(markdown.find("## Decompiled C"), std::string::npos) << filename;
        EXPECT_EQ(markdown.find("**Comment:**"), std::string::npos) << filename;
        // The fixture's first address-ordered function is called by a later local function with a separate report path.
        if (address == "0x140001000")
            EXPECT_NE(markdown.find("[FUN_140001C30.md](FUN_140001C30.md)"), std::string::npos) << filename;

        const auto report_path = report_directory / filename;
        std::ofstream output{report_path, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(output) << "Could not open report file: " << report_path.string();
        output.write(markdown.data(), static_cast<std::streamsize>(markdown.size()));
        output.close();
        ASSERT_TRUE(output) << "Could not finish report file: " << report_path.string();

        instruction_total += static_cast<std::size_t>(report.at("originalInstructionCount").integer());
        pcode_total += static_cast<std::size_t>(report.at("pcodeOperationCount").integer());
        summary << "| " << index + 1U << " | `" << report.at("name").string() << "` | `" << address << "` | "
                << report.at("originalInstructionCount").integer() << " | "
                << report.at("pcodeOperationCount").integer() << " | [`" << filename << "`](" << filename << ") |\n";
    }
    summary << "\n- Original instructions across these reports: `" << instruction_total << "`\n"
            << "- P-code operations across these reports: `" << pcode_total << "`\n"
            << "- Call-relationship links to functions outside this generated report set are marked as not included.\n"
            << "- Native call rows include resolved local direct calls; unresolved indirect calls are omitted.\n"
            << "- The function Markdown is generated by the native backend and is intended for direct comparison with "
               "the corresponding PyGhidra oracle files.\n";

    const auto summary_path = report_directory / "SUMMARY.md";
    const auto summary_text = summary.str();
    std::ofstream summary_output{summary_path, std::ios::binary | std::ios::trunc};
    ASSERT_TRUE(summary_output) << "Could not open summary file: " << summary_path.string();
    summary_output.write(summary_text.data(), static_cast<std::streamsize>(summary_text.size()));
    summary_output.close();
    ASSERT_TRUE(summary_output) << "Could not finish summary file: " << summary_path.string();
}

/// Verifies function summaries, address ownership, CFG edges, bounded instructions, dependencies, and decompilation.
TEST_F(BackendServiceIntegrationTest, FunctionAndDecompilerQueriesExposeNativeFacts) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = first_function_id();
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(function.at("id").string(), function_id);
    EXPECT_FALSE(function.at("entry").string().empty());
    EXPECT_TRUE(function.find("parameters") != nullptr);
    EXPECT_TRUE(function.find("locals") != nullptr);

    const auto image = image_id();
    const auto resolved =
        service().handle("function/resolveAddress", object({{"imageId", image}, {"address", function.at("entry")}}));
    EXPECT_EQ(resolved.at("id").string(), function_id);
    expect_rpc_error(
        [&] {
            return service().handle("function/resolveAddress",
                                    object({{"imageId", "wrong-image"}, {"address", "0x0"}}));
        },
        -32602, "Unknown image ID");
    expect_rpc_error([&] { return service().handle("function/get", object({{"functionId", "missing"}})); }, -32602,
                     "Unknown function");

    const auto cfg = service().handle("cfg/get", object({{"functionId", function_id}}));
    EXPECT_EQ(cfg.at("functionId").string(), function_id);
    EXPECT_EQ(cfg.at("blocks").array().size(), static_cast<std::size_t>(function.at("blockCount").integer()));
    EXPECT_TRUE(cfg.find("edges") != nullptr);

    const auto instructions = service().handle("instructions/get", object({{"imageId", image},
                                                                           {"startAddress", function.at("entry")},
                                                                           {"endAddress", function.at("end")},
                                                                           {"maxInstructions", std::int64_t{8}}}));
    EXPECT_FALSE(instructions.at("instructions").array().empty());
    EXPECT_LE(instructions.at("instructions").array().size(), 8U);
    EXPECT_FALSE(instructions.at("instructions").array().front().at("bytes").string().empty());
    EXPECT_FALSE(instructions.at("instructions").array().front().at("mnemonic").string().empty());
    EXPECT_TRUE(instructions.at("instructions").array().front().find("pcode") != nullptr);
    expect_rpc_error(
        [&] {
            return service().handle("instructions/get", object({{"imageId", image},
                                                                {"startAddress", function.at("end")},
                                                                {"endAddress", function.at("entry")}}));
        },
        -32602, "must not exceed");
    expect_rpc_error(
        [&] {
            return service().handle("instructions/get", object({{"imageId", image},
                                                                {"startAddress", function.at("entry")},
                                                                {"endAddress", function.at("end")},
                                                                {"maxInstructions", std::int64_t{0}}}));
        },
        -32602, "must be positive");

    const auto decompiler = service().handle("decompiler/get", object({{"functionId", function_id}}));
    EXPECT_EQ(decompiler.at("functionId").string(), function_id);
    EXPECT_FALSE(decompiler.at("source").string().empty());
    EXPECT_EQ(decompiler.at("language").string(), "c");

    // Candidate RPCs preserve an immutable body identity through decompilation and optimistic selection.
    const auto candidates = service().handle("function/candidates", object({{"functionId", function_id}}));
    EXPECT_EQ(candidates.at("functionId").string(), function_id);
    EXPECT_EQ(candidates.at("entry").string(), function.at("entry").string());
    ASSERT_FALSE(candidates.at("candidates").array().empty());
    // Select the existing compatibility extent so the RPC write verifies routing without changing fixture analysis.
    const auto function_end = std::stoull(function.at("end").string(), nullptr, 0);
    const auto candidate = std::ranges::find_if(candidates.at("candidates").array(), [&](const auto& item) {
        const auto& ranges = item.at("bodyRanges").array();
        return item.at("eligible").boolean() && ranges.size() == 1U &&
               ranges.front().at("start").string() == function.at("entry").string() &&
               std::stoull(ranges.front().at("endExclusive").string(), nullptr, 0) == function_end + 1U;
    });
    ASSERT_NE(candidate, candidates.at("candidates").array().end())
        << "the compatibility extent must remain represented by an eligible body hypothesis";
    const auto candidate_id = candidate->at("candidateId").string();
    EXPECT_FALSE(candidate->at("bodyRanges").array().empty());
    EXPECT_FALSE(candidate->at("instructionStarts").array().empty());
    const auto candidate_decompiler =
        service().handle("decompiler/candidateGet", object({{"candidateId", candidate_id}}));
    EXPECT_EQ(candidate_decompiler.at("candidateId").string(), candidate_id);
    EXPECT_EQ(candidate_decompiler.at("functionId").string(), function_id);
    EXPECT_EQ(candidate_decompiler.at("entry").string(), function.at("entry").string());
    EXPECT_EQ(candidate_decompiler.at("language").string(), "c");
    EXPECT_EQ(candidate_decompiler.at("status").string(), "complete");
    EXPECT_FALSE(candidate_decompiler.at("source").string().empty());
    EXPECT_FALSE(candidate_decompiler.at("highPcode").string().empty());
}

/// Verifies runtime RPC preserves the unknown eight-byte first argument even though its recovered prototype has no
/// Verifies a conditional branch produces distinct CFG blocks, edges, and instruction ownership over RPC.
TEST_F(BackendServiceIntegrationTest, CfgQuerySplitsConditionalBranchAndMapsOwnedInstructions) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("abort_path_one");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto entry = function.at("entry").string();
    const auto end = function.at("end").string();
    const auto cfg = service().handle("cfg/get", object({{"functionId", function_id}}));
    const auto& blocks = cfg.at("blocks").array();
    ASSERT_EQ(blocks.size(), 3U);

    // Resolve server-owned block ids so the test stays independent of linker-chosen addresses.
    const auto find_block = [&](std::string_view id) -> const JsonValue* {
        for (const auto& block : blocks)
            if (block.at("id").string() == id)
                return &block;
        return nullptr;
    };
    const auto condition =
        std::ranges::find_if(blocks, [&](const JsonValue& block) { return block.at("start").string() == entry; });
    ASSERT_NE(condition, blocks.end()) << cfg.stringify();
    const auto condition_id = condition->at("id").string();
    std::string fallthrough_id;
    std::string taken_id;
    // Keep the two conditional outcomes distinct because the viewer relies on taken/fallthrough semantics.
    for (const auto& edge : cfg.at("edges").array()) {
        if (edge.at("from").string() != condition_id)
            continue;
        if (edge.at("kind").string() == "conditional-false")
            fallthrough_id = edge.at("to").string();
        else if (edge.at("kind").string() == "conditional-true")
            taken_id = edge.at("to").string();
    }
    ASSERT_FALSE(fallthrough_id.empty()) << cfg.stringify();
    ASSERT_FALSE(taken_id.empty()) << cfg.stringify();
    const auto* fallthrough = find_block(fallthrough_id);
    const auto* taken = find_block(taken_id);
    ASSERT_NE(fallthrough, nullptr);
    ASSERT_NE(taken, nullptr);

    // Branch-taken and fallthrough edges must remain distinguishable for highlighting and analysis.
    const auto instructions = service().handle(
        "instructions/get", object({{"imageId", image_id()}, {"startAddress", entry}, {"endAddress", end}}));
    const auto& rows = instructions.at("instructions").array();
    // Resolve each leader address through the listing RPC so its reported block ownership can be asserted.
    const auto find_instruction = [&](std::string_view address) -> const JsonValue* {
        for (const auto& instruction : rows)
            if (instruction.at("address").string() == address)
                return &instruction;
        return nullptr;
    };
    const auto* fallthrough_instruction = find_instruction(fallthrough->at("start").string());
    const auto* target_instruction = find_instruction(taken->at("start").string());
    ASSERT_NE(fallthrough_instruction, nullptr);
    ASSERT_NE(target_instruction, nullptr);
    EXPECT_EQ(fallthrough_instruction->at("blockId").string(), fallthrough_id);
    EXPECT_EQ(target_instruction->at("blockId").string(), taken_id);
    EXPECT_TRUE(fallthrough_instruction->at("isBlockEntry").boolean());
    EXPECT_TRUE(target_instruction->at("isBlockEntry").boolean());
}

/// Verifies that the real decompiler exposes semantic SSA operations and values
/// through highPcode/get for the recursive fixture function selected by its PDB name.
TEST_F(BackendServiceIntegrationTest, HighPcodeQueryExposesStructuredSsaForKnownFunction) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("recursive_score");
    const auto response = service().handle("highPcode/get", object({{"functionId", function_id}}));

    ASSERT_EQ(response.at("functionId").string(), function_id);
    EXPECT_EQ(response.at("mode").string(), "full");
    EXPECT_GE(response.at("version").integer(), 0);
    EXPECT_FALSE(response.at("text").string().empty());
    const auto& operations = response.at("operations").array();
    const auto& values = response.at("values").array();
    const auto& instructions = response.at("instructions").array();
    const auto& high_blocks = response.at("highControlFlowBlocks").array();
    const auto& high_edges = response.at("highControlFlowEdges").array();
    ASSERT_FALSE(operations.empty());
    ASSERT_FALSE(values.empty());
    EXPECT_FALSE(instructions.empty());
    ASSERT_FALSE(high_blocks.empty());
    ASSERT_FALSE(high_edges.empty());

    // High CFG identities and endpoint ordinals remain graph-local and reciprocal across the RPC projection.
    std::set<std::int64_t> high_block_ids;
    for (const auto& block : high_blocks)
        EXPECT_TRUE(high_block_ids.insert(block.at("id").integer()).second);
    std::set<std::tuple<std::int64_t, std::int64_t>> outgoing_slots;
    std::set<std::tuple<std::int64_t, std::int64_t>> incoming_slots;
    std::set<std::tuple<std::int64_t, std::int64_t, std::int64_t, std::int64_t>> high_edge_identities;
    std::vector<std::int64_t> branch_condition_value_ids;
    std::size_t captured_branch_condition_edges = 0U;
    for (const auto& edge : high_edges) {
        EXPECT_TRUE(high_block_ids.contains(edge.at("sourceBlock").integer()));
        EXPECT_TRUE(high_block_ids.contains(edge.at("targetBlock").integer()));
        EXPECT_TRUE(
            outgoing_slots.emplace(edge.at("sourceBlock").integer(), edge.at("outgoingOrdinal").integer()).second);
        EXPECT_TRUE(
            incoming_slots.emplace(edge.at("targetBlock").integer(), edge.at("incomingOrdinal").integer()).second);
        high_edge_identities.emplace(edge.at("sourceBlock").integer(), edge.at("targetBlock").integer(),
                                     edge.at("outgoingOrdinal").integer(), edge.at("incomingOrdinal").integer());
        const auto& condition_state = edge.at("conditionState");
        ASSERT_FALSE(condition_state.is_null());
        if (condition_state.string() == "cbranch") {
            ++captured_branch_condition_edges;
            ASSERT_FALSE(edge.at("branchConditionValue").is_null());
            ASSERT_FALSE(edge.at("conditionBooleanFlip").is_null());
            ASSERT_FALSE(edge.at("fallthroughWhenTrue").is_null());
            EXPECT_TRUE(edge.at("nativeTrueEdge").is_null() || edge.at("nativeTrueEdge").is_boolean());
            branch_condition_value_ids.push_back(edge.at("branchConditionValue").integer());
        } else if (condition_state.string() == "noCondition" || condition_state.string() == "unknown") {
            EXPECT_TRUE(edge.at("branchConditionValue").is_null());
            EXPECT_TRUE(edge.at("nativeTrueEdge").is_null());
            EXPECT_TRUE(edge.at("conditionBooleanFlip").is_null());
            EXPECT_TRUE(edge.at("fallthroughWhenTrue").is_null());
        } else {
            ADD_FAILURE() << "unsupported High CFG condition state: " << condition_state.string();
        }
    }

    std::set<std::string> operation_ids;
    std::set<std::string> value_ids;
    for (const auto& value : values) {
        ASSERT_TRUE(value.find("id") != nullptr);
        ASSERT_TRUE(value.find("label") != nullptr);
        ASSERT_TRUE(value.find("kind") != nullptr);
        ASSERT_TRUE(value.find("space") != nullptr);
        ASSERT_TRUE(value.find("offset") != nullptr);
        ASSERT_TRUE(value.find("uses") != nullptr);
        EXPECT_TRUE(value_ids.insert(value.at("id").string()).second);
    }
    for (const auto& operation : operations) {
        ASSERT_TRUE(operation.find("id") != nullptr);
        ASSERT_TRUE(operation.find("opcode") != nullptr);
        ASSERT_TRUE(operation.find("category") != nullptr);
        ASSERT_TRUE(operation.find("address") != nullptr);
        ASSERT_TRUE(operation.find("inputs") != nullptr);
        ASSERT_TRUE(operation.find("output") != nullptr);
        ASSERT_TRUE(operation.find("display") != nullptr);
        ASSERT_TRUE(operation.find("parentBlock") != nullptr);
        ASSERT_TRUE(operation.find("phiInputs") != nullptr);
        EXPECT_TRUE(operation_ids.insert(operation.at("id").string()).second);
        EXPECT_FALSE(operation.at("opcode").string().empty());
        EXPECT_FALSE(operation.at("display").string().empty());
        for (const auto& input : operation.at("inputs").array())
            EXPECT_TRUE(value_ids.contains(input.string()));
        if (!operation.at("output").is_null())
            EXPECT_TRUE(value_ids.contains(operation.at("output").string()));
        if (!operation.at("parentBlock").is_null())
            EXPECT_TRUE(high_block_ids.contains(operation.at("parentBlock").integer()));
        if (operation.at("opcode").string() == "MULTIEQUAL") {
            ASSERT_EQ(operation.at("phiInputs").array().size(), operation.at("inputs").array().size());
            ASSERT_FALSE(operation.at("parentBlock").is_null());
            for (std::size_t operand = 0; operand < operation.at("phiInputs").array().size(); ++operand) {
                const auto& phi_input = operation.at("phiInputs").array()[operand];
                EXPECT_EQ(phi_input.at("operandOrdinal").integer(), static_cast<std::int64_t>(operand));
                const auto& predecessor = phi_input.at("predecessorBlock");
                const auto& outgoing = phi_input.at("predecessorOutgoingOrdinal");
                const auto& incoming = phi_input.at("incomingOrdinal");
                if (predecessor.is_null() || outgoing.is_null() || incoming.is_null()) {
                    EXPECT_TRUE(predecessor.is_null());
                    EXPECT_TRUE(outgoing.is_null());
                    EXPECT_TRUE(incoming.is_null());
                    continue;
                }
                EXPECT_TRUE(high_edge_identities.contains({predecessor.integer(), operation.at("parentBlock").integer(),
                                                           outgoing.integer(), incoming.integer()}));
            }
        } else {
            EXPECT_TRUE(operation.at("phiInputs").array().empty());
        }
    }
    EXPECT_GT(captured_branch_condition_edges, 0U)
        << "the recursive fixture must expose at least one native CBRANCH edge";
    for (const auto condition_value : branch_condition_value_ids) {
        const std::string value_id = "vn." + std::to_string(condition_value);
        EXPECT_TRUE(value_ids.contains(value_id));
    }
    for (const auto& value : values)
        for (const auto& use : value.at("uses").array())
            EXPECT_TRUE(operation_ids.contains(use.string()));
    for (const auto& instruction : instructions) {
        ASSERT_TRUE(instruction.find("address") != nullptr);
        ASSERT_TRUE(instruction.find("length") != nullptr);
        ASSERT_TRUE(instruction.find("operations") != nullptr);
        for (const auto& operation : instruction.at("operations").array())
            EXPECT_TRUE(operation_ids.contains(operation.string()));
    }

    const auto simplified =
        service().handle("highPcode/get", object({{"functionId", function_id}, {"mode", "simplified"}}));
    EXPECT_EQ(simplified.at("mode").string(), "simplified");
    EXPECT_EQ(simplified.at("highControlFlowBlocks").array().size(), high_blocks.size());
    EXPECT_EQ(simplified.at("highControlFlowEdges").array().size(), high_edges.size());
    std::set<std::string> simplified_operation_ids;
    std::set<std::string> simplified_value_ids;
    for (const auto& value : simplified.at("values").array())
        simplified_value_ids.insert(value.at("id").string());
    for (const auto& operation : simplified.at("operations").array()) {
        const auto& operation_id = operation.at("id").string();
        ASSERT_TRUE(operation_ids.contains(operation_id));
        simplified_operation_ids.insert(operation_id);
        ASSERT_NE(operation.find("provenance"), nullptr);
        ASSERT_NE(operation.find("inputProvenance"), nullptr);
        EXPECT_EQ(operation.at("provenance").at("originalOperationIds").array().front().string(), operation_id);
        EXPECT_EQ(operation.at("inputProvenance").array().size(), operation.at("inputs").array().size());
        for (const auto& input : operation.at("inputs").array())
            EXPECT_TRUE(simplified_value_ids.contains(input.string()));
    }
    for (const auto& value : simplified.at("values").array()) {
        ASSERT_NE(value.find("provenance"), nullptr);
        for (const auto& use : value.at("uses").array())
            EXPECT_TRUE(simplified_operation_ids.contains(use.string()));
    }
    for (const auto& instruction : simplified.at("instructions").array())
        for (const auto& operation : instruction.at("operations").array())
            EXPECT_TRUE(simplified_operation_ids.contains(operation.string()));
    for (const auto& operation : operations)
        if (operation.at("category").string() == "merge")
            EXPECT_TRUE(simplified_operation_ids.contains(operation.at("id").string()));

    const auto edge_label_function_id = function_id_for_export("update_entity_pointer");
    const auto edge_label_graph =
        service().handle("highPcode/get", object({{"functionId", edge_label_function_id}, {"mode", "simplified"}}));
    ASSERT_NE(edge_label_graph.find("edgeOnlyValueIds"), nullptr);
    ASSERT_FALSE(edge_label_graph.at("edgeOnlyValueIds").array().empty());
    std::unordered_map<std::string, const JsonValue*> edge_label_values;
    for (const auto& value : edge_label_graph.at("values").array())
        edge_label_values.emplace(value.at("id").string(), &value);
    std::unordered_map<std::string, const JsonValue*> edge_label_operations;
    for (const auto& operation : edge_label_graph.at("operations").array())
        edge_label_operations.emplace(operation.at("id").string(), &operation);
    for (const auto& edge_value_id : edge_label_graph.at("edgeOnlyValueIds").array()) {
        const auto& edge_value = *edge_label_values.at(edge_value_id.string());
        const auto& kind = edge_value.at("kind").string();
        const auto& space = edge_value.at("space").string();
        EXPECT_TRUE((kind == "temporary" && space == "unique") || (kind == "register" && space == "register"));
        EXPECT_FALSE(edge_value.at("uses").array().empty());
        const auto& definition = *edge_label_operations.at(edge_value.at("definingOperationId").string());
        EXPECT_EQ(definition.at("output").string(), edge_value_id.string());
    }

    expect_rpc_error([&] { return service().handle("highPcode/get", object({})); }, -32602, "functionId");
    expect_rpc_error([&] { return service().handle("highPcode/get", object({{"functionId", "missing"}})); }, -32602,
                     "Unknown function");
    expect_rpc_error(
        [&] { return service().handle("highPcode/get", object({{"functionId", function_id}, {"mode", "invalid"}})); },
        -32602, "mode must be either full or simplified");
}

/// Verifies that decompiler symbols retain their storage address and current source name for debugger evaluation.
TEST_F(BackendServiceIntegrationTest, HighPcodeValuesExposeDebuggerSymbolStorage) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("filler_engine_a");
    const auto response = service().handle("highPcode/get", object({{"functionId", function_id}}));
    const auto& values = response.at("values").array();
    const auto engine_state_symbol_id = global_id_for_export("engine_state");
    const auto global = std::ranges::find_if(values, [&engine_state_symbol_id](const auto& value) {
        return value.find("symbolId") != nullptr && value.at("space").string() == "ram" &&
               value.at("symbolId").string() == engine_state_symbol_id;
    });

    ASSERT_NE(global, values.end()) << "the decompiler did not retain the referenced global's RAM storage";
    EXPECT_EQ(global->at("symbolId").string(), engine_state_symbol_id);
    EXPECT_EQ(global->at("size").integer(), 4);
    EXPECT_FALSE(global->at("symbolName").string().empty());
    EXPECT_FALSE(global->at("displayType").string().empty());
}

/// Verifies bounded listing pages, random address resolution, control-flow edges, and malformed ranges.
TEST_F(BackendServiceIntegrationTest, ListingQueriesPreserveRowsAndEdges) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto image = image_id();
    const auto info = service().handle("listing/info", object({{"imageId", image}}));
    ASSERT_GT(info.at("entryCount").integer(), 0);
    EXPECT_FALSE(info.at("firstAddress").string().empty());
    EXPECT_FALSE(info.at("lastAddress").string().empty());
    EXPECT_TRUE(info.at("settings").is_object());

    const auto first_page = service().handle(
        "listing/range", object({{"imageId", image}, {"startPosition", std::int64_t{0}}, {"count", std::int64_t{4}}}));
    EXPECT_EQ(first_page.at("startPosition").integer(), 0);
    EXPECT_LE(first_page.at("entries").array().size(), 4U);
    const auto large_page = service().handle(
        "listing/range",
        object({{"imageId", image}, {"startPosition", std::int64_t{0}}, {"count", std::int64_t{4096}}}));
    EXPECT_LE(large_page.at("entries").array().size(), 512U);
    const auto first = first_instruction(first_page);
    const auto resolved =
        service().handle("listing/resolvePosition", object({{"imageId", image}, {"address", first.at("address")}}));
    EXPECT_EQ(resolved.at("entryId").string(), first.at("id").string());
    EXPECT_EQ(resolved.at("address").string(), first.at("address").string());
    const auto edges = service().handle(
        "listing/edges",
        object({{"imageId", image}, {"startPosition", std::int64_t{0}}, {"endPosition", info.at("entryCount")}}));
    EXPECT_TRUE(edges.at("edges").array().size() <= 512U);

    const auto empty_page = service().handle(
        "listing/range",
        object({{"imageId", image}, {"startPosition", std::int64_t{9999999}}, {"count", std::int64_t{4}}}));
    EXPECT_TRUE(empty_page.at("entries").array().empty());
    expect_rpc_error([&] { return service().handle("listing/info", object({{"imageId", "wrong"}})); }, -32602,
                     "Unknown image ID");
    expect_rpc_error(
        [&] {
            return service().handle(
                "listing/range",
                object({{"imageId", image}, {"startPosition", std::int64_t{-1}}, {"count", std::int64_t{1}}}));
        },
        -32602, "non-negative");
    expect_rpc_error(
        [&] { return service().handle("listing/resolvePosition", object({{"imageId", image}, {"address", "0x1"}})); },
        -32602, "does not identify");
    expect_rpc_error([&] { return service().handle("listing/edges", object({{"imageId", image}})); }, -32602,
                     "require");
}

/// Verifies that the real listing projects stored instruction p-code into readable, hoverable operands.
TEST_F(BackendServiceIntegrationTest, ListingRangeFormatsStoredPcodeWithInteractiveStorageMetadata) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("recursive_score");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto position = service().handle(
        "listing/resolvePosition", object({{"imageId", image_id()}, {"address", function.at("entry").string()}}));
    const auto listing = service().handle("listing/range", object({{"imageId", image_id()},
                                                                   {"startPosition", position.at("position").integer()},
                                                                   {"count", std::int64_t{1}}}));

    ASSERT_EQ(listing.at("entries").array().size(), 1U);
    const auto& entry = listing.at("entries").array().front();
    ASSERT_EQ(entry.at("kind").string(), "instruction");
    const auto& operations = entry.at("pcode").array();
    ASSERT_FALSE(operations.empty());
    bool found_named_register = false;
    for (const auto& operation : operations) {
        const auto& text = operation.at("text").string();
        EXPECT_EQ(text.find("UNKNOWN"), std::string::npos);
        ASSERT_TRUE(operation.at("varnodes").is_array());
        for (const auto& varnode : operation.at("varnodes").array()) {
            const auto& token = varnode.at("token").string();
            const auto& kind = varnode.at("kind").string();
            EXPECT_FALSE(token.empty());
            EXPECT_FALSE(kind.empty());
            EXPECT_FALSE(varnode.at("space").string().empty());
            EXPECT_FALSE(varnode.at("offset").string().empty());
            EXPECT_GT(varnode.at("size").integer(), 0);
            EXPECT_NE(text.find(token), std::string::npos);
            if (kind == "register") {
                EXPECT_FALSE(token.starts_with("register["));
                found_named_register = true;
            } else if (kind == "unique") {
                EXPECT_TRUE(token.starts_with("$U"));
            } else if (kind == "constant") {
                EXPECT_TRUE(token.starts_with("0x") || std::isdigit(static_cast<unsigned char>(token.front())));
            } else if (kind == "memory") {
                EXPECT_TRUE(token.starts_with("ram["));
            }
        }
    }
    EXPECT_TRUE(found_named_register);
}

/// Verifies that the canonical opcode formatter covers integer and floating-point operators beyond basic control flow.
TEST(PcodeOpcodeNameTest, FormatsArithmeticAndFloatingPointOpcodes) {
    EXPECT_EQ(core::pcode_opcode_name(core::PcodeOpcode::int_sub), "INT_SUB");
    EXPECT_EQ(core::pcode_opcode_name(core::PcodeOpcode::float_nan), "FLOAT_NAN");
    EXPECT_EQ(core::pcode_opcode_name(static_cast<core::PcodeOpcode>(0xFFFF)), "UNKNOWN");
}

/// Verifies bookmark and breakpoint identity, updates, removal, validation, and listing settings round trips.
TEST_F(BackendServiceIntegrationTest, MarkersAndSettingsRoundTripThroughRpc) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto image = image_id();
    const auto entry = first_instruction_entry();
    const auto entry_id = entry.at("id").string();
    const auto address = entry.at("address").string();
    EXPECT_TRUE(service().handle("listing/bookmarks", object({})).array().empty());
    const auto bookmark = service().handle(
        "listing/bookmark/create",
        object({{"entryId", entry_id}, {"address", address}, {"color", "blue"}, {"comment", "Initial"}}));
    ASSERT_FALSE(bookmark.at("id").string().empty());
    EXPECT_EQ(service().handle("listing/bookmarks", object({})).array().size(), 1U);
    const auto updated =
        service().handle("listing/bookmark/update",
                         object({{"bookmarkId", bookmark.at("id")}, {"color", "purple"}, {"comment", "Updated"}}));
    EXPECT_EQ(updated.at("comment").string(), "Updated");
    EXPECT_EQ(service()
                  .handle("listing/bookmark/delete", object({{"bookmarkId", bookmark.at("id")}}))
                  .at("bookmarkId")
                  .string(),
              bookmark.at("id").string());
    expect_rpc_error(
        [&] {
            return service().handle(
                "listing/bookmark/create",
                object({{"entryId", entry_id}, {"address", address}, {"color", "orange"}, {"comment", "bad"}}));
        },
        -32602, "Invalid bookmark color");
    expect_rpc_error([&] { return service().handle("listing/bookmark/delete", object({{"bookmarkId", "missing"}})); },
                     -32602, "Unknown bookmark");

    EXPECT_TRUE(service().handle("listing/breakpoints", object({})).array().empty());
    const auto breakpoint = service().handle("listing/breakpoint/set", object({{"entryId", entry_id},
                                                                               {"address", address},
                                                                               {"enabled", true},
                                                                               {"name", "Global counter update"},
                                                                               {"oneShot", true}}));
    ASSERT_FALSE(breakpoint.at("id").string().empty());
    EXPECT_EQ(breakpoint.at("name").string(), "Global counter update");
    EXPECT_TRUE(breakpoint.at("oneShot").boolean());
    EXPECT_EQ(service().handle("listing/breakpoints", object({})).array().size(), 1U);
    const auto breakpoint_search = service().handle(
        "search/global", object({{"query", "Global counter"}, {"filter", "breakpoints"}, {"requestId", "marker"}}));
    ASSERT_EQ(breakpoint_search.at("results").array().size(), 1U);
    EXPECT_EQ(breakpoint_search.at("results").array().front().at("name").string(), "Global counter update");
    EXPECT_GT(breakpoint_search.at("results").array().front().at("lastModified").integer(), 0);
    EXPECT_EQ(service()
                  .handle("search/delete", object({{"id", breakpoint.at("id")}, {"kind", "breakpoints"}}))
                  .at("deletedId")
                  .string(),
              breakpoint.at("id").string());
    const auto changed_breakpoint = service().handle(
        "listing/breakpoint/set", object({{"entryId", entry_id}, {"address", address}, {"enabled", false}}));
    EXPECT_TRUE(changed_breakpoint.is_null());
    EXPECT_TRUE(service().handle("listing/breakpoints", object({})).array().empty());
    expect_rpc_error(
        [&] {
            return service().handle("listing/breakpoint/set", object({{"entryId", entry_id}, {"address", address}}));
        },
        -32602, "enabled must be boolean");

    const auto defaults = service().handle("listing/settings/get", object({}));
    EXPECT_FALSE(defaults.at("showPCode").boolean());
    auto custom = defaults;
    custom.object()["showPCode"] = false;
    custom.object()["maxPCodeLines"] = std::int64_t{5000};
    custom.object()["columnWidths"].object()["address"] = std::int64_t{1};
    custom.object()["columnWidths"].object()["bytes"] = std::int64_t{999};
    custom.object()["columnWidths"].object()["code"] = std::int64_t{1};
    const auto effective = service().handle("listing/settings/set", custom);
    EXPECT_EQ(effective.at("maxPCodeLines").integer(), 1000);
    EXPECT_EQ(effective.at("columnWidths").at("address").integer(), 80);
    EXPECT_EQ(effective.at("columnWidths").at("bytes").integer(), 240);
    EXPECT_EQ(effective.at("columnWidths").at("code").integer(), 64);
    EXPECT_FALSE(service().handle("listing/settings/get", object({})).at("showPCode").boolean());
    expect_rpc_error([&] { return service().handle("listing/settings/set", object({{"showPCode", false}})); }, -32602,
                     "must be boolean");
    expect_rpc_error([&] { return service().handle("listing/settings/set", JsonValue{nullptr}); }, -32602,
                     "must be an object");
}

/// Verifies source-tree returns promptly, concurrent RPCs remain available, function files materialize in the
/// background, manifests avoid repeat decompilation, and generated source maps/cursor resolution remain correct.
TEST_F(BackendServiceIntegrationTest, GeneratedSourceMapsResolveFunctionsAndTypes) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto start = std::chrono::steady_clock::now();
    const auto initial_tree = service().handle("source/tree", object({{"backgroundGeneration", true}}));
    const auto initial_response_time = std::chrono::steady_clock::now() - start;
    EXPECT_LT(initial_response_time, std::chrono::seconds{2})
        << "Project-open source metadata must not wait for the native decompiler batch";
    ASSERT_TRUE(initial_tree.at("generationPending").boolean());
    EXPECT_EQ(initial_tree.at("generation").at("state").string(), "running");
    EXPECT_GT(std::ranges::count_if(initial_tree.at("files").array(),
                                    [](const auto& file) {
                                        return (file.at("kind").string() == "function-source" ||
                                                file.at("kind").string() == "function-header") &&
                                               !file.at("materialized").boolean();
                                    }),
              0U);
    const auto initial_status = service().handle("source/tree/status", object({}));
    EXPECT_EQ(initial_status.at("state").string(), "running");
    const auto generated_functions_root = std::filesystem::path(initial_tree.at("rootPath").string()) / "functions";
    ASSERT_TRUE(std::filesystem::is_directory(generated_functions_root))
        << "source/tree must create recode/functions before background decompilation starts";

    // A user opening one listing function must receive its two files without waiting for the project-wide source pass.
    const auto pending_function_source = std::ranges::find_if(initial_tree.at("files").array(), [](const auto& file) {
        return file.at("kind").string() == "function-source";
    });
    ASSERT_NE(pending_function_source, initial_tree.at("files").array().end());
    const auto selected_function_id = pending_function_source->at("entityId").string();
    const auto selected_function_source_path = pending_function_source->at("absolutePath").string();
    const auto selected_function_refresh_started = std::chrono::steady_clock::now();
    const auto selected_function_refresh =
        service().handle("source/refreshEntity", object({{"entityId", selected_function_id}}));
    EXPECT_LT(std::chrono::steady_clock::now() - selected_function_refresh_started, std::chrono::seconds{10})
        << "One selected function must not wait for every generated source artifact";
    EXPECT_EQ(selected_function_refresh.at("entityId").string(), selected_function_id);
    EXPECT_EQ(selected_function_refresh.at("changedFiles").array().size(), 2U);
    EXPECT_TRUE(std::filesystem::is_regular_file(selected_function_source_path));
    const auto selected_function_map =
        service().handle("source/map", object({{"documentPath", selected_function_source_path}}));
    EXPECT_FALSE(selected_function_map.at("instructionMappings").array().empty());

    const auto concurrent_request_started = std::chrono::steady_clock::now();
    EXPECT_NO_THROW(static_cast<void>(service().handle("workspace/load", object({}))));
    EXPECT_LT(std::chrono::steady_clock::now() - concurrent_request_started, std::chrono::seconds{2})
        << "A concurrent workspace request must not wait for background native decompilation";

    auto status = initial_status;
    const auto generation_deadline = std::chrono::steady_clock::now() + std::chrono::minutes{8};
    while (status.at("state").string() == "running" && std::chrono::steady_clock::now() < generation_deadline) {
        std::this_thread::sleep_for(std::chrono::seconds{1});
        status = service().handle("source/tree/status", object({}));
    }
    ASSERT_EQ(status.at("state").string(), "complete") << status.stringify();
    EXPECT_TRUE(status.at("errors").array().empty()) << status.stringify();

    const auto reused_tree_started = std::chrono::steady_clock::now();
    const auto tree = service().handle("source/tree", object({{"backgroundGeneration", true}}));
    EXPECT_LT(std::chrono::steady_clock::now() - reused_tree_started, std::chrono::seconds{2})
        << "A matching generated-source manifest must avoid repeating native decompilation";
    EXPECT_FALSE(tree.at("generationPending").boolean());
    const auto& files = tree.at("files").array();
    const auto generated_sources =
        std::ranges::count_if(files, [](const auto& file) { return file.at("kind").string() == "function-source"; });
    const auto generated_headers =
        std::ranges::count_if(files, [](const auto& file) { return file.at("kind").string() == "function-header"; });
    EXPECT_GT(generated_sources, 0);
    EXPECT_EQ(generated_sources, generated_headers);
    for (const auto& file : files)
        if (file.at("kind").string() == "function-source" || file.at("kind").string() == "function-header") {
            EXPECT_TRUE(file.at("materialized").boolean());
            EXPECT_TRUE(std::filesystem::is_regular_file(file.at("absolutePath").string()))
                << file.at("absolutePath").string();
        }
    const auto type_file = std::ranges::find_if(files, [](const auto& file) {
        return file.at("kind").string() == "type-header" && !file.at("typeIds").array().empty();
    });
    ASSERT_NE(type_file, files.end());
    const auto type_map = service().handle("source/map", object({{"documentPath", type_file->at("absolutePath")}}));
    EXPECT_FALSE(type_map.at("entries").array().empty());
    bool resolved_type_symbol = false;
    for (const auto& entry : type_map.at("entries").array()) {
        const auto& range = entry.at("range");
        const auto symbol =
            service().handle("source/resolveSymbol", object({{"documentPath", type_file->at("absolutePath")},
                                                             {"line", range.at("startLine")},
                                                             {"character", range.at("startCharacter")}}));
        if (!symbol.is_null()) {
            resolved_type_symbol = true;
            EXPECT_FALSE(symbol.at("entityId").string().empty());
            break;
        }
    }
    EXPECT_TRUE(resolved_type_symbol);

    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "function-source" && file.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_file, files.end());
    const auto function_map =
        service().handle("source/map", object({{"documentPath", function_file->at("absolutePath")}}));
    EXPECT_FALSE(function_map.at("instructionMappings").array().empty());
    EXPECT_FALSE(function_map.at("entries").array().empty());
    ASSERT_NE(function_map.find("instructionCoverageMappings"), nullptr);
    ASSERT_TRUE(function_map.at("instructionCoverageMappings").is_array());
    if (!function_map.at("instructionCoverageMappings").array().empty()) {
        const auto& coverage_mapping = function_map.at("instructionCoverageMappings").array().front();
        const auto resolved_coverage =
            service().handle("source/resolveAddress", object({{"address", coverage_mapping.at("address")}}));
        ASSERT_FALSE(resolved_coverage.is_null());
        EXPECT_EQ(resolved_coverage.at("documentPath").string(), function_file->at("absolutePath").string());
        EXPECT_EQ(resolved_coverage.at("line").integer(), coverage_mapping.at("range").at("startLine").integer());
    }
    const auto workspace = service().handle("workspace/load", object({}));
    EXPECT_FALSE(workspace.at("image").at("preferredImageBase").string().empty());
    const auto& first_instruction_mapping = function_map.at("instructionMappings").array().front();
    ASSERT_FALSE(first_instruction_mapping.at("addresses").array().empty());
    const auto resolved_instruction = service().handle(
        "source/resolveAddress", object({{"address", first_instruction_mapping.at("addresses").array().front()}}));
    ASSERT_FALSE(resolved_instruction.is_null());
    EXPECT_EQ(resolved_instruction.at("documentPath").string(), function_file->at("absolutePath").string());
    EXPECT_EQ(resolved_instruction.at("line").integer(),
              first_instruction_mapping.at("range").at("startLine").integer());
    EXPECT_EQ(resolved_instruction.at("range").stringify(), first_instruction_mapping.at("range").stringify());
    const auto& function_entry = function_map.at("entries").array().front();
    const auto resolved_function = service().handle(
        "source/resolveSymbol", object({{"documentPath", function_file->at("absolutePath")},
                                        {"line", function_entry.at("range").at("startLine")},
                                        {"character", function_entry.at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_function.is_null());
    EXPECT_EQ(resolved_function.at("entityType").string(), "function");
    EXPECT_EQ(resolved_function.at("editTarget").string(), "prototype");

    const auto function_header = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "function-header" && file.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_header, files.end());
    for (const auto* document : {&*function_file, &*function_header}) {
        const auto source_map =
            service().handle("source/map", object({{"documentPath", document->at("absolutePath")}}));
        const auto parameter = std::ranges::find_if(source_map.at("entries").array(), [](const auto& entry) {
            return entry.at("entityType").string() == "parameter";
        });
        ASSERT_NE(parameter, source_map.at("entries").array().end()) << document->at("relativePath").string();
        const auto parameter_name = service().handle(
            "source/resolveSymbol", object({{"documentPath", document->at("absolutePath")},
                                            {"line", parameter->at("range").at("startLine")},
                                            {"character", parameter->at("range").at("startCharacter")}}));
        ASSERT_FALSE(parameter_name.is_null()) << document->at("relativePath").string();
        EXPECT_EQ(parameter_name.at("entityType").string(), "parameter");

        const auto parameter_type = std::ranges::find_if(source_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityType").string() == "type" && entry.find("fieldId") != nullptr &&
                   entry.at("ownerTypeId").string() == function_id;
        });
        ASSERT_NE(parameter_type, source_map.at("entries").array().end()) << document->at("relativePath").string();
        const auto resolved_parameter_type = service().handle(
            "source/resolveSymbol", object({{"documentPath", document->at("absolutePath")},
                                            {"line", parameter_type->at("range").at("startLine")},
                                            {"character", parameter_type->at("range").at("startCharacter")}}));
        ASSERT_FALSE(resolved_parameter_type.is_null()) << document->at("relativePath").string();
        EXPECT_EQ(resolved_parameter_type.at("entityType").string(), "type");
        EXPECT_EQ(resolved_parameter_type.at("editTarget").string(), "type");

        const auto return_type = std::ranges::find_if(source_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityType").string() == "type" && entry.find("fieldId") == nullptr &&
                   entry.at("ownerTypeId").string() == function_id;
        });
        ASSERT_NE(return_type, source_map.at("entries").array().end()) << document->at("relativePath").string();
        const auto resolved_return_type = service().handle(
            "source/resolveSymbol", object({{"documentPath", document->at("absolutePath")},
                                            {"line", return_type->at("range").at("startLine")},
                                            {"character", return_type->at("range").at("startCharacter")}}));
        ASSERT_FALSE(resolved_return_type.is_null()) << document->at("relativePath").string();
        EXPECT_EQ(resolved_return_type.at("entityType").string(), "type");
        EXPECT_EQ(resolved_return_type.at("editTarget").string(), "type");
    }
    expect_rpc_error(
        [&] {
            return service().handle(
                "source/resolveSymbol",
                object({{"documentPath", "missing.cpp"}, {"line", std::int64_t{0}}, {"character", std::int64_t{0}}}));
        },
        -32602, "Unknown source document");
    expect_rpc_error(
        [&] {
            return service().handle("source/resolveSymbol", object({{"documentPath", function_file->at("absolutePath")},
                                                                    {"line", std::int64_t{-1}},
                                                                    {"character", std::int64_t{0}}}));
        },
        -32602, "non-negative");
}

/// Verifies exact operation markup keeps CMP on the condition and CMOVNZ on sparse_mode's assignment statement.
TEST_F(BackendServiceIntegrationTest, SparseModeInstructionMappingsUseExactOperationStatementOwners) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_at_entry("0x140001260");
    const auto source_tree = wait_for_generated_source_tree();
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end());
    // The default tree request is synchronous, so source-map assertions require the selected function's published file.
    ASSERT_TRUE(source_file->at("materialized").boolean()) << source_tree.at("generation").stringify();

    const auto source_path = source_file->at("absolutePath").string();
    std::ifstream generated_file(source_path, std::ios::binary);
    ASSERT_TRUE(generated_file) << "Unable to read generated sparse_mode source " << source_path;
    const std::string source((std::istreambuf_iterator<char>(generated_file)), std::istreambuf_iterator<char>());
    const auto source_map = service().handle(
        "source/map", object({{"documentPath", source_path}, {"includeHighPcodeSourceNodes", true}}));
    const auto& mappings = source_map.at("instructionMappings").array();
    const auto high_pcode = service().handle("highPcode/get", object({{"functionId", function_id}}));

    /// Finds one zero-based source line so assertions remain stable if generated declarations above the function move.
    /// @param marker Unique source fragment whose owning line is expected.
    /// @return Zero-based line containing the marker, or nullopt when the fixture source changed unexpectedly.
    const auto line_containing = [&source](std::string_view marker) -> std::optional<std::int64_t> {
        const auto offset = source.find(marker);
        if (offset == std::string::npos)
            return std::nullopt;
        return static_cast<std::int64_t>(std::ranges::count(std::string_view{source}.substr(0U, offset), '\n'));
    };
    /// Finds the semantic mapping that contains one exact preferred-image instruction address.
    /// @param address Canonical address spelling returned by source/map for the analyzer fixture.
    /// @return The first source mapping containing that instruction address.
    const auto mapping_for_address = [&mappings](std::string_view address) {
        return std::ranges::find_if(mappings, [&](const auto& mapping) {
            return std::ranges::any_of(mapping.at("addresses").array(), [&](const auto& candidate) {
                return candidate.string() == address;
            });
        });
    };
    /// Counts instruction-map entries that claim one address so a duplicated source owner cannot pass by order.
    /// @param address Canonical address spelling returned by source/map for the analyzer fixture.
    /// @return Number of instruction mappings that include the selected address.
    const auto mapping_count_for_address = [&mappings](std::string_view address) {
        return std::ranges::count_if(mappings, [&](const auto& mapping) {
            return std::ranges::any_of(mapping.at("addresses").array(), [&](const auto& candidate) {
                return candidate.string() == address;
            });
        });
    };

    const auto condition_line = line_containing("if (param_1 != 1000)");
    const auto assignment_line = line_containing("xVar1 = 0;");
    ASSERT_TRUE(condition_line.has_value()) << source;
    ASSERT_TRUE(assignment_line.has_value()) << source;
    const auto comparison_mapping = mapping_for_address("0x140001271");
    const auto conditional_move_mapping = mapping_for_address("0x140001277");
    ASSERT_NE(comparison_mapping, mappings.end()) << "CMP has no semantic source mapping";
    ASSERT_NE(conditional_move_mapping, mappings.end()) << "CMOVNZ has no semantic source mapping";

    EXPECT_EQ(comparison_mapping->at("range").at("startLine").integer(), *condition_line)
        << comparison_mapping->stringify();
    EXPECT_EQ(conditional_move_mapping->at("range").at("startLine").integer(), *assignment_line)
        << conditional_move_mapping->stringify() << "\nSource:\n" << source << "\nHigh P-code:\n"
        << high_pcode.at("operations").stringify() << "\nMarkup nodes:\n"
        << source_map.at("highPcodeSourceNodes").stringify();
    EXPECT_EQ(mapping_count_for_address("0x140001277"), 1);

    const auto resolved_comparison =
        service().handle("source/resolveAddress", object({{"address", "0x140001271"}}));
    const auto resolved_conditional_move =
        service().handle("source/resolveAddress", object({{"address", "0x140001277"}}));
    ASSERT_FALSE(resolved_comparison.is_null());
    ASSERT_FALSE(resolved_conditional_move.is_null());
    EXPECT_EQ(resolved_comparison.at("line").integer(), *condition_line);
    EXPECT_EQ(resolved_conditional_move.at("line").integer(), *assignment_line);

    // The equal-operation tie-break must still keep the first expression occurrence used by the preceding LEA case.
    const auto add_function_id = function_id_at_entry("0x140001070");
    const auto add_source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == add_function_id;
    });
    ASSERT_NE(add_source_file, source_tree.at("files").array().end());
    const auto add_source_path = add_source_file->at("absolutePath").string();
    std::ifstream add_generated_file(add_source_path, std::ios::binary);
    ASSERT_TRUE(add_generated_file) << "Unable to read generated add source " << add_source_path;
    const std::string add_source((std::istreambuf_iterator<char>(add_generated_file)),
                                 std::istreambuf_iterator<char>());
    const auto add_assignment = add_source.find("engine_state = param_2 + param_3;");
    const auto add_return = add_source.find("return param_2 + param_3;");
    ASSERT_NE(add_assignment, std::string::npos) << add_source;
    ASSERT_NE(add_return, std::string::npos) << add_source;
    const auto add_assignment_line = static_cast<std::int64_t>(
        std::ranges::count(std::string_view{add_source}.substr(0U, add_assignment), '\n'));
    const auto add_return_line =
        static_cast<std::int64_t>(std::ranges::count(std::string_view{add_source}.substr(0U, add_return), '\n'));
    const auto add_source_map = service().handle("source/map", object({{"documentPath", add_source_path}}));
    const auto& add_mappings = add_source_map.at("instructionMappings").array();
    const auto lea_mapping = std::ranges::find_if(add_mappings, [](const auto& mapping) {
        return std::ranges::any_of(mapping.at("addresses").array(), [](const auto& address) {
            return address.string() == "0x140001070";
        });
    });
    ASSERT_NE(lea_mapping, add_mappings.end()) << "LEA has no source mapping";
    EXPECT_EQ(lea_mapping->at("range").at("startLine").integer(), add_assignment_line);
    EXPECT_NE(lea_mapping->at("range").at("startLine").integer(), add_return_line);
}

/// Verifies condition and body instructions keep distinct source owners in the expanded analyzer fixture.
TEST_F(BackendServiceIntegrationTest, SourceBreakpointMappingSeparatesConditionAndBodyCommands) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    // Main's report oracle confirms 0x140002292 is inside qsort, not a separate function entry in this fixture.
    const auto function_id = function_id_at_entry("0x140002200");
    ASSERT_FALSE(function_id.empty()) << "The breakpoint regression function is missing from the expanded fixture";
    // Project-open source generation is intentionally asynchronous, so materialize only qsort before testing its map.
    const auto refreshed_source = service().handle("source/refreshEntity", object({{"entityId", function_id}}));
    ASSERT_EQ(refreshed_source.at("entityId").string(), function_id);
    EXPECT_EQ(refreshed_source.at("changedFiles").array().size(), 2U);
    const auto source_tree = service().handle("source/tree", object({}));
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end());
    // The targeted refresh must leave the selected source visible in the returned tree inventory.
    ASSERT_TRUE(source_file->at("materialized").boolean()) << source_tree.at("generation").stringify();

    const auto source_path = source_file->at("absolutePath").string();
    std::ifstream generated_file(source_path, std::ios::binary);
    ASSERT_TRUE(generated_file) << "Unable to read generated breakpoint regression source " << source_path;
    const std::string source((std::istreambuf_iterator<char>(generated_file)), std::istreambuf_iterator<char>());
    const auto source_map = service().handle("source/map", object({{"documentPath", source_path}}));
    const auto& mappings = source_map.at("instructionMappings").array();

    /// Converts a generated-source byte offset into its zero-based line number for stable text-based assertions.
    /// @param offset Byte offset within the generated UTF-8 source.
    /// @return The zero-based source line containing the offset.
    const auto line_at = [&source](std::size_t offset) {
        return static_cast<std::int64_t>(std::ranges::count(std::string_view{source}.substr(0U, offset), '\n'));
    };
    /// Checks whether one source-map record assigns an exact machine address to a source line.
    /// @param address Preferred-image instruction address emitted by the fixture.
    /// @param line Expected zero-based source line from the generated C++ text.
    /// @return True when any semantic instruction mapping contains both the address and source line.
    const auto has_mapping = [&mappings](std::string_view address, std::int64_t line) {
        return std::ranges::any_of(mappings, [&](const auto& mapping) {
            return mapping.at("range").at("startLine").integer() == line &&
                   std::ranges::any_of(mapping.at("addresses").array(), [&](const auto& candidate) {
                       return candidate.string() == address;
                   });
        });
    };

    // The merged qsort source has a similar predicate in each arm; the address sequence under test belongs to the else arm.
    constexpr std::string_view condition_marker = "if (param_1 < pxVar6)";
    constexpr std::string_view body_marker = "auStack_438[iStack_448] = (uint8)param_1;";
    const auto body_offset = source.find(body_marker);
    ASSERT_NE(body_offset, std::string::npos) << source;
    // The decompiler can repeat an identical condition elsewhere; bind this test to the nearest one before its body.
    const auto condition_offset = source.rfind(condition_marker, body_offset);
    ASSERT_NE(condition_offset, std::string::npos) << source;
    const auto condition_line = line_at(condition_offset);
    const auto body_line = line_at(body_offset);
    ASSERT_NE(condition_line, body_line) << source;

    EXPECT_TRUE(has_mapping("0x140002502", condition_line)) << source_map.stringify();
    EXPECT_FALSE(has_mapping("0x140002502", body_line)) << source_map.stringify();
    EXPECT_TRUE(has_mapping("0x140002505", condition_line)) << source_map.stringify();
    EXPECT_TRUE(has_mapping("0x140002507", body_line)) << source_map.stringify();
    EXPECT_FALSE(has_mapping("0x140002507", condition_line)) << source_map.stringify();

    const auto resolved_compare = service().handle("source/resolveAddress", object({{"address", "0x140002502"}}));
    const auto resolved_body_command =
        service().handle("source/resolveAddress", object({{"address", "0x140002507"}}));
    ASSERT_FALSE(resolved_compare.is_null());
    ASSERT_FALSE(resolved_body_command.is_null());
    EXPECT_EQ(resolved_compare.at("line").integer(), condition_line);
    EXPECT_EQ(resolved_body_command.at("line").integer(), body_line);
}

/// Verifies generated declarations and uses map to stable ordinal parameter IDs before and after a prototype edit.
/// The fixture locates the analyzed test function, edits its prototype, then checks that the declared parameter token
/// and later references resolve to the same ID that the F2 rename RPC consumes; it restores the shared prototype.
TEST_F(BackendServiceIntegrationTest, GeneratedFunctionParameterRenameUsesStableSourceMapIdentity) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end());
    const auto original = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(original.find("prototype"), nullptr);
    const auto original_prototype = original.at("prototype");
    const auto source_tree = wait_for_generated_source_tree();
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end());

    const JsonValue::Array parameters{
        object({{"id", "parameter.0"}, {"name", "objectArg"}, {"typeId", "type.int8"}, {"ordinal", std::int64_t{0}}}),
        object({{"id", "parameter.1"}, {"name", "countArg"}, {"typeId", "type.int4"}, {"ordinal", std::int64_t{1}}}),
    };
    const auto prototype = object({{"returnTypeId", "type.void"},
                                   {"callingConvention", "unknown"},
                                   {"compilerSpecId", ""},
                                   {"varargs", false},
                                   {"noReturn", false},
                                   {"inline", false},
                                   {"thisCall", false},
                                   {"parameters", JsonValue{parameters}}});
    static_cast<void>(
        service().handle("function/prototype/set", object({{"functionId", function_id}, {"prototype", prototype}})));
    const auto updated_tree = service().handle("source/tree", object({}));
    const auto updated_source_file = std::ranges::find_if(updated_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(updated_source_file, updated_tree.at("files").array().end());
    const auto source_map =
        service().handle("source/map", object({{"documentPath", updated_source_file->at("absolutePath")}}));
    const auto first_parameter_id = function_id + ".parameter.0";
    const auto declaration = std::ranges::find_if(source_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.at("entityId").string() == first_parameter_id &&
               entry.at("name").string() == "objectArg";
    });
    ASSERT_NE(declaration, source_map.at("entries").array().end())
        << "The generated signature must map its parameter name, not only the enclosing prototype";
    const auto resolved_declaration = service().handle(
        "source/resolveSymbol", object({{"documentPath", updated_source_file->at("absolutePath")},
                                        {"line", declaration->at("range").at("startLine")},
                                        {"character", declaration->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_declaration.is_null());
    EXPECT_EQ(resolved_declaration.at("entityType").string(), "parameter");
    EXPECT_EQ(resolved_declaration.at("entityId").string(), first_parameter_id);

    const auto renamed = service().handle("source/renameSymbol",
                                          object({{"symbolId", first_parameter_id}, {"newName", "renamedObject"}}));
    EXPECT_EQ(renamed.at("entityId").string(), first_parameter_id);
    const auto decompiled = service().handle("decompiler/get", object({{"functionId", function_id}}));
    EXPECT_NE(decompiled.at("source").string().find("renamedObject"), std::string::npos)
        << decompiled.at("source").string();
    const auto renamed_map =
        service().handle("source/map", object({{"documentPath", updated_source_file->at("absolutePath")}}));
    const auto body_parameter = std::ranges::find_if(renamed_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.at("entityId").string() == first_parameter_id &&
               entry.at("name").string() == "renamedObject";
    });
    ASSERT_NE(body_parameter, renamed_map.at("entries").array().end())
        << "Every generated occurrence must retain the parameter's stable ordinal identity";
    const auto restored = service().handle("function/prototype/set",
                                           object({{"functionId", function_id}, {"prototype", original_prototype}}));
    EXPECT_EQ(restored.at("entityId").string(), function_id);
}

/// Verifies `param_1` can be renamed to `lol` and then `obj` through RPC using the same stable parameter ID.
/// The test uses the analyzed exported entity-pointer fixture, checks text, metadata, source maps, and the narrow
/// changed-file set after each mutation, then restores the original prototype to isolate the shared RPC fixture.
TEST_F(BackendServiceIntegrationTest, RepeatedImplicitParameterRenamePreservesCanonicalName) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end());
    const auto first_parameter_id = function_id + ".parameter.0";
    const auto original = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(original.find("prototype"), nullptr);
    const auto original_prototype = original.at("prototype");
    const auto initial_tree = service().handle("source/tree", object({}));
    const auto source_file = std::ranges::find_if(initial_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, initial_tree.at("files").array().end());
    const auto initial_map =
        service().handle("source/map", object({{"documentPath", source_file->at("absolutePath")}}));
    const auto initial_parameter = std::ranges::find_if(initial_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.at("entityId").string() == first_parameter_id &&
               entry.at("name").string() == "param_1";
    });
    ASSERT_NE(initial_parameter, initial_map.at("entries").array().end())
        << "The generated first parameter must resolve to its stable ordinal before it can be renamed";

    const auto renamed_to_lol =
        service().handle("source/renameSymbol", object({{"symbolId", first_parameter_id}, {"newName", "lol"}}));
    EXPECT_EQ(renamed_to_lol.at("entityId").string(), first_parameter_id);
    ASSERT_EQ(renamed_to_lol.at("changedFiles").array().size(), 2U)
        << "A parameter rename should publish only the owning function source and header";
    const auto lol_source =
        service().handle("decompiler/get", object({{"functionId", function_id}})).at("source").string();
    EXPECT_NE(lol_source.find("lol"), std::string::npos) << lol_source;
    EXPECT_EQ(lol_source.find("param_1"), std::string::npos) << lol_source;
    const auto lol_metadata = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(lol_metadata.at("parameters").array().size(), 2U);
    EXPECT_EQ(lol_metadata.at("parameters").array()[0].at("name").string(), "lol");
    EXPECT_EQ(lol_metadata.at("prototype").at("parameters").array()[0].at("name").string(), "lol");

    const auto renamed_to_obj =
        service().handle("source/renameSymbol", object({{"symbolId", first_parameter_id}, {"newName", "obj"}}));
    EXPECT_EQ(renamed_to_obj.at("entityId").string(), first_parameter_id);
    ASSERT_EQ(renamed_to_obj.at("changedFiles").array().size(), 2U)
        << "Repeated parameter renames must retain the same narrow source invalidation";
    const auto obj_source =
        service().handle("decompiler/get", object({{"functionId", function_id}})).at("source").string();
    EXPECT_NE(obj_source.find("obj"), std::string::npos) << obj_source;
    EXPECT_EQ(obj_source.find("lol"), std::string::npos) << obj_source;
    EXPECT_EQ(obj_source.find("param_1"), std::string::npos) << obj_source;
    const auto obj_metadata = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(obj_metadata.at("parameters").array().size(), 2U);
    EXPECT_EQ(obj_metadata.at("parameters").array()[0].at("name").string(), "obj");
    EXPECT_EQ(obj_metadata.at("prototype").at("parameters").array()[0].at("name").string(), "obj");

    const auto final_map = service().handle("source/map", object({{"documentPath", source_file->at("absolutePath")}}));
    const auto final_parameter = std::ranges::find_if(final_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.at("entityId").string() == first_parameter_id &&
               entry.at("name").string() == "obj";
    });
    EXPECT_NE(final_parameter, final_map.at("entries").array().end())
        << "The final generated declaration and body mappings must keep the second rename";
    const auto restored = service().handle("function/prototype/set",
                                           object({{"functionId", function_id}, {"prototype", original_prototype}}));
    EXPECT_EQ(restored.at("entityId").string(), function_id);
}

/// Verifies a decompiled local keeps one storage-based RPC identity across rename, type assignment, and source rebuild.
/// The real analyzer fixture owns update_entity_pointer, whose selected local is absent from the function signature;
/// its type lock must preserve the prior ABI, emit a narrowing cast, and leave later symbol renames usable.
TEST_F(BackendServiceIntegrationTest, GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto original_function = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(original_function.find("prototype"), nullptr);
    const auto original_prototype = original_function.at("prototype");
    auto int4_prototype = original_prototype;
    int4_prototype.object()["returnTypeId"] = "type.int4";
    const auto source_tree = wait_for_generated_source_tree();
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" &&
               candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end());
    const auto source_path = source_file->at("absolutePath").string();
    const auto initial_map = service().handle("source/map", object({{"documentPath", source_path}}));
    const auto initial_local = std::ranges::find_if(initial_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "local";
    });
    ASSERT_NE(initial_local, initial_map.at("entries").array().end()) << initial_map.stringify();
    const auto local_id = initial_local->at("entityId").string();
    const auto original_local_name = initial_local->at("name").string();
    EXPECT_NE(local_id.find(function_id + ".local."), std::string::npos)
        << "Local IDs must be function-scoped and must not depend on a Clang line or Varnode create index";
    EXPECT_TRUE(local_id.find(".mapped.") != std::string::npos || local_id.find(".dynamic.") != std::string::npos)
        << "Local IDs must carry HighSymbol storage or dynamic-hash identity: " << local_id;

    const auto initial_source = service().handle("decompiler/get", object({{"functionId", function_id}}));
    const auto declaration_marker = original_local_name + ";";
    const auto declaration_name_offset = initial_source.at("source").string().find(declaration_marker);
    ASSERT_NE(declaration_name_offset, std::string::npos) << initial_source.at("source").string();
    const std::string_view source_text{initial_source.at("source").string()};
    const auto declaration_line = static_cast<std::int64_t>(
        std::ranges::count(source_text.substr(0, declaration_name_offset), '\n'));
    const auto previous_newline = source_text.rfind('\n', declaration_name_offset);
    const auto declaration_column = declaration_name_offset -
                                    (previous_newline == std::string_view::npos ? 0U : previous_newline + 1U);
    const auto declaration_mapping = std::ranges::find_if(initial_map.at("entries").array(), [&](const auto& entry) {
        const auto& range = entry.at("range");
        return entry.at("entityType").string() == "local" && entry.at("entityId").string() == local_id &&
               range.at("startLine").integer() == declaration_line &&
               range.at("startCharacter").integer() <= static_cast<std::int64_t>(declaration_column) &&
               range.at("endCharacter").integer() > static_cast<std::int64_t>(declaration_column);
    });
    EXPECT_NE(declaration_mapping, initial_map.at("entries").array().end())
        << "The declaration token must resolve to the same stable local symbol ID";

    const auto renamed =
        service().handle("source/renameSymbol", object({{"symbolId", local_id}, {"newName", "resultCode"}}));
    EXPECT_EQ(renamed.at("entityId").string(), local_id);
    const auto rename_source = service().handle("decompiler/get", object({{"functionId", function_id}}));
    EXPECT_NE(rename_source.at("source").string().find("resultCode"), std::string::npos);
    EXPECT_EQ(rename_source.at("source").string().find(original_local_name), std::string::npos);

    const auto retyped = service().handle(
        "source/setSymbolType",
        object({{"symbolId", local_id}, {"newTypeId", "type.uint64"}, {"targetKind", "local"}}));
    EXPECT_EQ(retyped.at("entityId").string(), local_id);
    EXPECT_TRUE(std::ranges::any_of(retyped.at("changedFiles").array(), [&](const auto& path) {
        return path.string() == source_file->at("relativePath").string();
    })) << retyped.stringify();
    // A fresh rename forces source-tree regeneration while the local type lock is active, exercising the failure path
    // that previously made every subsequent symbol rename return a generated-source error.
    const auto first_parameter_id = function_id + ".parameter.0";
    const auto renamed_parameter = service().handle(
        "source/renameSymbol", object({{"symbolId", first_parameter_id}, {"newName", "entity"}}));
    EXPECT_EQ(renamed_parameter.at("entityId").string(), first_parameter_id);
    const auto preserved_abi_source = service().handle("decompiler/get", object({{"functionId", function_id}}));
    EXPECT_NE(preserved_abi_source.at("source").string().find("undefined8 update_entity_pointer(int8 entity"),
              std::string::npos)
        << "A local uint64_t annotation must not replace the fixture's original inferred undefined8 return:\n"
        << preserved_abi_source.at("source").string();
    const auto prototype_assigned = service().handle(
        "function/prototype/set", object({{"functionId", function_id}, {"prototype", int4_prototype}}));
    EXPECT_EQ(prototype_assigned.at("entityId").string(), function_id);
    // Prototype edits reconcile parameter spelling, so repeat the user rename against the new canonical declaration.
    const auto renamed_parameter_with_int4_prototype = service().handle(
        "source/renameSymbol", object({{"symbolId", first_parameter_id}, {"newName", "entity"}}));
    EXPECT_EQ(renamed_parameter_with_int4_prototype.at("entityId").string(), first_parameter_id);
    const auto final_source = service().handle("decompiler/get", object({{"functionId", function_id}}));
    EXPECT_NE(final_source.at("source").string().find("uint64_t resultCode;"), std::string::npos)
        << final_source.at("source").string();
    EXPECT_NE(final_source.at("source").string().find("update_entity_pointer(int8 entity"), std::string::npos)
        << "The inferred function prototype must survive the local type lock and later parameter rename:\n"
        << final_source.at("source").string();
    EXPECT_NE(final_source.at("source").string().find("(int4)resultCode"), std::string::npos)
        << "The selected uint64 local must be narrowed explicitly at the function's int4 return:\n"
        << final_source.at("source").string();
    const auto final_map = service().handle("source/map", object({{"documentPath", source_path}}));
    const auto resolved_local = std::ranges::find_if(final_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "local" && entry.at("entityId").string() == local_id &&
               entry.at("name").string() == "resultCode";
    });
    EXPECT_NE(resolved_local, final_map.at("entries").array().end()) << final_map.stringify();
    const auto local_type_token = std::ranges::find_if(final_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "local" && entry.at("entityId").string() == local_id &&
               entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(local_type_token, final_map.at("entries").array().end()) << final_map.stringify();
    const auto resolved_type_token = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", source_path},
                {"line", local_type_token->at("range").at("startLine").integer()},
                {"character", local_type_token->at("range").at("startCharacter").integer()}}));
    ASSERT_FALSE(resolved_type_token.is_null());
    EXPECT_EQ(resolved_type_token.at("entityId").string(), local_id);
    EXPECT_EQ(resolved_type_token.at("editTarget").string(), "type");
    const auto restored = service().handle("function/prototype/set",
                                           object({{"functionId", function_id}, {"prototype", original_prototype}}));
    EXPECT_EQ(restored.at("entityId").string(), function_id);
}

/// Verifies array declarators resolve as type-edit targets, update indexed-store signedness, and accept a
/// multidimensional pointer-array replacement while retaining the local's original stack extent.
TEST_F(BackendServiceIntegrationTest, GeneratedLocalArrayMapsDimensionsAndAcceptsMultidimensionalPointerType) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_at_entry("0x140002200");
    const auto refreshed =
        service().handle("source/refreshEntity", object({{"entityId", function_id}}));
    EXPECT_EQ(refreshed.at("entityId").string(), function_id);
    const auto source_tree = service().handle("source/tree", object({{"backgroundGeneration", true}}));
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "function-source" && file.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end()) << source_tree.stringify();
    const auto source_path = source_file->at("absolutePath").string();
    const auto source = service().handle("decompiler/get", object({{"functionId", function_id}})).at("source").string();
    ASSERT_NE(source.find("auStack_438"), std::string::npos) << source;
    ASSERT_NE(source.find("[62]"), std::string::npos) << source;
    const auto initial_map = service().handle("source/map", object({{"documentPath", source_path}}));
    const auto local_name_entry = std::ranges::find_if(initial_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "local" && entry.at("name").string() == "auStack_438" &&
               entry.find("editTarget") == nullptr;
    });
    ASSERT_NE(local_name_entry, initial_map.at("entries").array().end())
        << "The array declaration needs a source-map rename target: " << initial_map.stringify();
    const auto name_range = local_name_entry->at("range");
    const auto local = service().handle(
        "source/resolveSymbol", object({{"documentPath", source_path},
                                        {"line", name_range.at("startLine")},
                                        {"character", name_range.at("startCharacter")}}));
    ASSERT_FALSE(local.is_null()) << "The stack array's mapped rename target must resolve";
    ASSERT_EQ(local.at("entityType").string(), "local") << local.stringify();
    const auto local_id = local.at("entityId").string();
    EXPECT_TRUE(local_id.starts_with(function_id + ".local.")) << local_id;

    const auto mapped_extent = std::ranges::find_if(initial_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "local" && entry.at("entityId").string() == local_id &&
               entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(mapped_extent, initial_map.at("entries").array().end())
        << "Every array dimension must have a local type-edit range: " << initial_map.stringify();
    const auto extent_range = mapped_extent->at("range");
    const auto extent = service().handle("source/resolveSymbol",
                                         object({{"documentPath", source_path},
                                                 {"line", extent_range.at("startLine")},
                                                 {"character", extent_range.at("startCharacter")}}));
    ASSERT_FALSE(extent.is_null()) << "Every array dimension must expose a local type-edit range";
    EXPECT_EQ(extent.at("entityType").string(), "local") << extent.stringify();
    EXPECT_EQ(extent.at("entityId").string(), local_id);
    EXPECT_EQ(extent.at("editTarget").string(), "type") << extent.stringify();

    const auto renamed = service().handle(
        "source/renameSymbol", object({{"symbolId", local_id}, {"newName", "arrayScratch"}}));
    EXPECT_EQ(renamed.at("entityId").string(), local_id);

    // Matching the original whole-array extent keeps the storage identity stable while testing operation-level typing.
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.local_array.signed_words"},
                                                 {"name", "LocalSignedWords62"},
                                                 {"kind", "array"},
                                                 {"size", std::int64_t{496}},
                                                 {"alignment", std::int64_t{8}},
                                                 {"elementTypeId", "type.int8"},
                                                 {"elementCount", std::int64_t{62}},
                                                 {"fileId", "type-file.rpc.local-array"}})},
                                {"relativePath", "types/rpc-local-array.h"}})));
    const auto signed_array_type = service().handle(
        "source/setSymbolType",
        object({{"symbolId", local_id}, {"newTypeId", "type.rpc.local_array.signed_words"},
                {"targetKind", "local"}}));
    EXPECT_EQ(signed_array_type.at("entityId").string(), local_id);
    const auto signed_array_source =
        service().handle("decompiler/get", object({{"functionId", function_id}})).at("source").string();
    EXPECT_NE(signed_array_source.find("int8 arrayScratch[62];"), std::string::npos) << signed_array_source;
    EXPECT_NE(signed_array_source.find("arrayScratch[iStack_448] = (int8)param_1;"), std::string::npos)
        << "Changing only the declaration while retaining the old unsigned STORE cast is a regression:\n"
        << signed_array_source;

    // The user-facing type grammar must retain pointer binding and all array dimensions in the backend model.
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.local_array.byte_pointer"},
                                                 {"name", "LocalArrayBytePointer"},
                                                 {"kind", "pointer"},
                                                 {"size", std::int64_t{8}},
                                                 {"alignment", std::int64_t{8}},
                                                 {"targetTypeId", "type.uint1"},
                                                 {"fileId", "type-file.rpc.local-array"}})},
                                {"relativePath", "types/rpc-local-array.h"}})));
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.local_array.pointer_row"},
                                                 {"name", "LocalArrayPointerRow"},
                                                 {"kind", "array"},
                                                 {"size", std::int64_t{8}},
                                                 {"alignment", std::int64_t{8}},
                                                 {"elementTypeId", "type.rpc.local_array.byte_pointer"},
                                                 {"elementCount", std::int64_t{1}},
                                                 {"fileId", "type-file.rpc.local-array"}})},
                                {"relativePath", "types/rpc-local-array.h"}})));
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.local_array.pointer_plane"},
                                                 {"name", "LocalArrayPointerPlane"},
                                                 {"kind", "array"},
                                                 {"size", std::int64_t{16}},
                                                 {"alignment", std::int64_t{8}},
                                                 {"elementTypeId", "type.rpc.local_array.pointer_row"},
                                                 {"elementCount", std::int64_t{2}},
                                                 {"fileId", "type-file.rpc.local-array"}})},
                                {"relativePath", "types/rpc-local-array.h"}})));
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.local_array.pointer_grid"},
                                                 {"name", "LocalArrayPointerGrid"},
                                                 {"kind", "array"},
                                                 {"size", std::int64_t{496}},
                                                 {"alignment", std::int64_t{8}},
                                                 {"elementTypeId", "type.rpc.local_array.pointer_plane"},
                                                 {"elementCount", std::int64_t{31}},
                                                 {"fileId", "type-file.rpc.local-array"}})},
                                {"relativePath", "types/rpc-local-array.h"}})));
    const auto retyped = service().handle(
        "source/setSymbolType",
        object({{"symbolId", local_id}, {"newTypeId", "type.rpc.local_array.pointer_grid"}, {"targetKind", "local"}}));
    EXPECT_EQ(retyped.at("entityId").string(), local_id);

    const auto typed_source =
        service().handle("decompiler/get", object({{"functionId", function_id}})).at("source").string();
    EXPECT_NE(typed_source.find("uint1 *arrayScratch[31][2][1];"), std::string::npos) << typed_source;
    // The mutation response must publish the changed declaration to disk immediately, even while project-wide
    // background source generation is pending; otherwise the open VS Code editor continues to show the old extent.
    std::ifstream published_source_file{source_path, std::ios::binary};
    ASSERT_TRUE(published_source_file.is_open()) << source_path;
    const std::string published_source{std::istreambuf_iterator<char>{published_source_file},
                                       std::istreambuf_iterator<char>{}};
    EXPECT_NE(published_source.find("uint1 *arrayScratch[31][2][1];"), std::string::npos) << published_source;
    const auto final_map = service().handle("source/map", object({{"documentPath", source_path}}));
    const auto final_type_range = std::ranges::find_if(final_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "local" && entry.at("entityId").string() == local_id &&
               entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(final_type_range, final_map.at("entries").array().end()) << final_map.stringify();
    const auto grid_range = final_type_range->at("range");
    const auto resolved_grid_type = service().handle("source/resolveSymbol",
                                                     object({{"documentPath", source_path},
                                                             {"line", grid_range.at("startLine")},
                                                             {"character", grid_range.at("startCharacter")}}));
    ASSERT_FALSE(resolved_grid_type.is_null()) << final_map.stringify();
    EXPECT_EQ(resolved_grid_type.at("entityId").string(), local_id);
    EXPECT_EQ(resolved_grid_type.at("editTarget").string(), "type") << resolved_grid_type.stringify();
}

/// Verifies a widened mapped type does not leak into another local that reuses part of its stack range.
/// The synthetic artifact changes the selected HighSymbol's storage size while retaining its first-use address;
/// the overlapping local has a distinct first-use scope and must keep its original scalar declaration.
TEST(GeneratedFunctionArtifactBuilderTests, MappedLocalTypeOverrideRespectsFirstUseScope) {
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function.typed_stack_locals"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x1000U}};
    function.name = "typed_stack_locals";

    core::Decompilation decompilation;
    decompilation.c_source = "int4 typed_stack_locals() {\n  int4 ped;\n  int4 other;\n  return other;\n}\n";
    decompilation.varnode_provenance = {
        core::DecompilationVarnodeProvenance{.create_index = 1U,
                                             .space = "stack",
                                             .offset = 0x10U,
                                             .size = 8U,
                                             .high_variable_name = "ped",
                                             .stable_symbol_identity = "mapped.stack.16.8.ram.4096",
                                             .symbol_first_use_address = 0x1000U},
        core::DecompilationVarnodeProvenance{.create_index = 2U,
                                             .space = "stack",
                                             .offset = 0x14U,
                                             .size = 4U,
                                             .high_variable_name = "other",
                                             .stable_symbol_identity = "mapped.stack.20.4.ram.4112",
                                             .symbol_first_use_address = 0x1010U},
    };

    std::vector<core::DataTypeDescriptor> data_types{
        core::DataTypeDescriptor{.id = "type.Ped",
                                 .name = "Ped",
                                 .kind = core::DataTypeKind::structure,
                                 .size = 8U,
                                 .alignment = 4U},
    };
    std::vector<core::DataObject> data_objects;
    std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    std::map<std::string, std::pair<std::string, std::string>> global_renames;
    std::map<std::string, std::pair<std::string, std::string>> function_renames;
    std::map<std::string, std::string> global_type_overrides;
    const auto selected_id = function.key.entity.value() + ".local.mapped.stack.16.4.ram.4096";
    std::map<std::string, std::string> local_type_overrides{{selected_id, "type.Ped"}};
    core::VariableDescription selected_binding;
    selected_binding.id = core::EntityId{selected_id};
    selected_binding.name = "ped";
    selected_binding.type = core::DataTypeId{"type.Ped"};
    selected_binding.storage.pieces.emplace_back("stack", 0x10U, 8U);
    selected_binding.first_use_address = 0x1000U;
    std::map<std::string, core::VariableDescription> local_variable_type_bindings{{selected_id, selected_binding}};
    std::map<std::string, std::string> global_symbol_names;
    std::map<std::string, std::string> parameter_symbol_names;
    std::map<std::string, std::string> local_symbol_names{{selected_id, "ped"}};

    const recode::runtime::rpc::service::source::GeneratedFunctionArtifactBuildContext context{
        .data_types = data_types,
        .data_objects = data_objects,
        .variable_renames = variable_renames,
        .global_renames = global_renames,
        .function_renames = function_renames,
        .global_type_overrides = global_type_overrides,
        .local_type_overrides = local_type_overrides,
        .local_variable_type_bindings = local_variable_type_bindings,
        .global_symbol_names = global_symbol_names,
        .parameter_symbol_names = parameter_symbol_names,
        .local_symbol_names = local_symbol_names,
        .signature_for_source = [](const auto&, std::string_view) -> std::optional<core::FunctionSignature> {
            return std::nullopt;
        },
        .render_function_declaration = {},
        .type_name = [](std::string_view type_id) { return std::string{type_id}; },
        .called_functions = [](const auto&) { return std::vector<const core::FunctionSnapshot*>{}; },
        .function_source_relative_path = [](const auto& target, std::string_view extension) {
            return std::filesystem::path{target.name + std::string{extension}};
        },
        .function_source_name = [](const auto& target) { return target.name; },
        .preceding_branch_condition_address = [](const auto&, std::uint64_t) -> std::optional<std::string> {
            return std::nullopt;
        },
        .append_declaration_entries = [](auto&, const auto&, const auto&, std::string_view, std::size_t) {},
    };
    const auto artifact =
        recode::runtime::rpc::service::source::GeneratedFunctionArtifactBuilder::build(function, decompilation,
                                                                                       context);

    EXPECT_NE(artifact.source.find("Ped ped;"), std::string::npos) << artifact.source;
    EXPECT_NE(artifact.source.find("int4 other;"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("Ped other;"), std::string::npos)
        << "A widened type's byte range must not claim a local from another first-use scope:\n"
        << artifact.source;
}

/// Verifies prototype search finds signature types and functions while bounding the returned page.
TEST_F(BackendServiceIntegrationTest, FunctionPrototypeSearchIsBackendFilteredAndBounded) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto created = service().handle(
        "type/create",
        object({{"type", signature_descriptor("type.rpc.search", "RpcSearchCallback", "type-file.rpc.search")},
                {"relativePath", "types/rpc-search.h"}}));
    ASSERT_EQ(created.at("entityId").string(), "type.rpc.search");

    const auto initial_options =
        service().handle("function/prototype/search", object({{"query", ""}, {"limit", std::int64_t{2}}}));
    ASSERT_EQ(initial_options.at("results").array().size(), 2U);
    EXPECT_TRUE(initial_options.at("hasMore").boolean());

    const auto type_matches =
        service().handle("function/prototype/search", object({{"query", "rpcsearch"}, {"limit", std::int64_t{25}}}));
    ASSERT_EQ(type_matches.at("results").array().size(), 1U);
    EXPECT_EQ(type_matches.at("results").array().front().at("kind").string(), "type");
    EXPECT_EQ(type_matches.at("results").array().front().at("id").string(), "type.rpc.search");

    const auto function_matches =
        service().handle("function/prototype/search", object({{"query", "fun_"}, {"limit", std::int64_t{1}}}));
    ASSERT_EQ(function_matches.at("results").array().size(), 1U);
    EXPECT_EQ(function_matches.at("results").array().front().at("kind").string(), "function");
    EXPECT_TRUE(function_matches.at("hasMore").boolean());

    const auto short_query = service().handle("function/prototype/search", object({{"query", "r"}}));
    EXPECT_TRUE(short_query.at("results").array().empty());
    EXPECT_FALSE(short_query.at("hasMore").boolean());
    expect_rpc_error(
        [&] {
            return service().handle("function/prototype/search",
                                    object({{"query", "function"}, {"limit", std::int64_t{0}}}));
        },
        -32602, "positive integer");
}

/// Verifies that a direct CALL instruction maps to its rendered call expression, not the caller declaration.
TEST_F(BackendServiceIntegrationTest, GeneratedCallInstructionMapsToCallExpression) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto target_entry = fixture_function_entry("mutual_alpha");
    const auto function_id = function_id_for_pdb_name("mutual_beta");
    const auto source_tree = wait_for_generated_source_tree();
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end());

    std::ifstream generated_file(source_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(generated_file) << "Unable to read generated caller source";
    const std::string source((std::istreambuf_iterator<char>(generated_file)), std::istreambuf_iterator<char>());
    const auto source_map = service().handle("source/map", object({{"documentPath", source_file->at("absolutePath")}}));
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto& functions = snapshot.at("functions").array();
    const auto function = std::ranges::find_if(
        functions, [&](const auto& candidate) { return candidate.at("id").string() == function_id; });
    ASSERT_NE(function, functions.end());
    const auto instructions = service().handle("instructions/get", object({{"imageId", image_id()},
                                                                           {"startAddress", function->at("entry")},
                                                                           {"endAddress", function->at("end")},
                                                                           {"maxInstructions", std::int64_t{512}}}));

    const auto call_instruction = std::ranges::find_if(instructions.at("instructions").array(), [&](const auto& entry) {
        return entry.at("mnemonic").string() == "CALL" &&
               entry.at("operands").string().find(target_entry) != std::string::npos;
    });
    ASSERT_NE(call_instruction, instructions.at("instructions").array().end())
        << "fixture caller no longer contains the expected direct CALL";
    const auto instruction_mapping =
        std::ranges::find_if(source_map.at("instructionMappings").array(), [&](const auto& mapping) {
            return std::ranges::any_of(mapping.at("addresses").array(), [&](const auto& address) {
                return address.string() == call_instruction->at("address").string();
            });
        });
    ASSERT_NE(instruction_mapping, source_map.at("instructionMappings").array().end())
        << "direct CALL instruction has no generated source range";

    const auto mapped_source = source_text_for_range(source, instruction_mapping->at("range"));
    const auto target_function =
        service().handle("function/get", object({{"functionId", function_id_for_pdb_name("mutual_alpha")}}));
    EXPECT_NE(mapped_source.find(target_function.at("name").string() + "("), std::string::npos) << mapped_source;
    EXPECT_EQ(mapped_source.find("#include"), std::string::npos) << mapped_source;
}

/// Verifies the generated eight-argument fixture function and header omit the unknown ABI marker.
TEST_F(BackendServiceIntegrationTest, GeneratedRuntimePatchFunctionHasNoDefaultConventionToken) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("snapshot_eight_argument_caller");
    const auto source_tree = wait_for_generated_source_tree();
    const auto& files = source_tree.at("files").array();
    const auto source_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "function-source" && file.at("entityId").string() == function_id;
    });
    const auto header_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "function-header" && file.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, files.end());
    ASSERT_NE(header_file, files.end());

    /// Reads one generated artifact so the assertion covers the persisted source consumed by Edit Function.
    const auto read_artifact = [](const std::string& path) {
        std::ifstream generated_file(path, std::ios::binary);
        if (!generated_file)
            throw std::runtime_error("Unable to read generated runtime-patch artifact: " + path);
        return std::string{std::istreambuf_iterator<char>(generated_file), std::istreambuf_iterator<char>()};
    };
    const auto source = read_artifact(source_file->at("absolutePath").string());
    const auto header = read_artifact(header_file->at("absolutePath").string());
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto function_name = function.at("name").string();
    const auto source_signature_position = source.find(function_name + "(");
    const auto header_signature_position = header.find(function_name + "(");
    ASSERT_NE(source_signature_position, std::string::npos) << source;
    ASSERT_NE(header_signature_position, std::string::npos) << header;
    const auto source_signature_start = source.rfind('\n', source_signature_position);
    const auto source_signature_end = source.find('\n', source_signature_position);
    const auto header_signature_start = header.rfind('\n', header_signature_position);
    const auto header_signature_end = header.find('\n', header_signature_position);
    const auto source_signature = source.substr(
        source_signature_start == std::string::npos ? 0U : source_signature_start + 1U,
        source_signature_end == std::string::npos ? std::string::npos : source_signature_end - source_signature_start);
    const auto header_signature = header.substr(
        header_signature_start == std::string::npos ? 0U : header_signature_start + 1U,
        header_signature_end == std::string::npos ? std::string::npos : header_signature_end - header_signature_start);

    EXPECT_EQ(source_signature.find("default"), std::string::npos) << source_signature;
    EXPECT_EQ(header_signature.find("default"), std::string::npos) << header_signature;
    EXPECT_NE(source.find("snapshot_eight_argument_callee("), std::string::npos) << source;
}



/// Verifies global declarations, per-function imports, and rename propagation across every use.
TEST_F(BackendServiceIntegrationTest, GeneratedGlobalRenamePropagatesAcrossFunctions) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto source_tree = service().handle("source/tree", object({}));
    const auto& files = source_tree.at("files").array();
    const auto function_id = function_id_for_export("filler_engine_a");
    const auto engine_state_symbol_id = global_id_for_export("engine_state");
    const auto function_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "function-source" && file.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_file, files.end());
    const auto source_map =
        service().handle("source/map", object({{"documentPath", function_file->at("absolutePath")}}));
    const auto global_symbol =
        std::ranges::find_if(source_map.at("entries").array(), [&engine_state_symbol_id](const auto& entry) {
            return entry.at("entityType").string() == "global" &&
                   entry.at("entityId").string() == engine_state_symbol_id;
        });
    ASSERT_NE(global_symbol, source_map.at("entries").array().end());
    const auto global_id = global_symbol->at("entityId").string();
    const auto original_name = global_symbol->at("name").string();
    EXPECT_FALSE(original_name.empty());
    EXPECT_EQ(global_id, engine_state_symbol_id);
    const auto symbol_references = service().handle("symbol/references", object({{"symbolId", global_id}}));
    bool has_global_declaration = false;
    bool has_function_use = false;
    for (const auto& reference : symbol_references.array()) {
        ASSERT_TRUE(reference.find("isDeclaration"));
        if (reference.at("documentPath").string().ends_with("globals/default.h"))
            has_global_declaration = reference.at("isDeclaration").boolean();
        if (reference.at("documentPath").string().ends_with(".cpp") && !reference.at("isDeclaration").boolean())
            has_function_use = true;
    }
    EXPECT_TRUE(has_global_declaration);
    EXPECT_TRUE(has_function_use);
    /// Selects the canonical shared header so this regression can inspect its declaration and rename update.
    const auto global_file = std::ranges::find_if(files, [](const auto& file) {
        return file.at("kind").string() == "global-header" && file.at("relativePath").string() == "globals/default.h";
    });
    ASSERT_NE(global_file, files.end());
    std::ifstream initial_global_header(global_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(initial_global_header);
    const std::string initial_global_contents((std::istreambuf_iterator<char>(initial_global_header)),
                                              std::istreambuf_iterator<char>());
    EXPECT_NE(initial_global_contents.find("#include \"types/primitives.h\""), std::string::npos)
        << initial_global_contents;
    EXPECT_NE(initial_global_contents.find(original_name), std::string::npos) << initial_global_contents;
    initial_global_header.close();

    const auto global_header_path = global_file->at("absolutePath").string();
    const auto global_header_map = service().handle("source/map", object({{"documentPath", global_header_path}}));
    const auto& global_entries = global_header_map.at("entries").array();
    /// Finds the editable global identifier range that should activate rename/F2.
    const auto global_name_entry = std::ranges::find_if(global_entries, [&](const auto& entry) {
        return entry.at("entityId").string() == global_id && entry.at("editTarget").string() == "name";
    });
    /// Finds the editable declared-type range that should activate type assignment/context actions.
    const auto global_type_entry = std::ranges::find_if(global_entries, [&](const auto& entry) {
        return entry.at("entityId").string() == global_id && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(global_name_entry, global_entries.end());
    ASSERT_NE(global_type_entry, global_entries.end());
    EXPECT_EQ(global_type_entry->at("typeId").string(), "type.uint4");
    const auto name_range = global_name_entry->at("range");
    const auto resolved_global_name =
        service().handle("source/resolveSymbol", object({{"documentPath", global_header_path},
                                                         {"line", name_range.at("startLine")},
                                                         {"character", name_range.at("startCharacter")}}));
    ASSERT_FALSE(resolved_global_name.is_null());
    EXPECT_EQ(resolved_global_name.at("editTarget").string(), "name");
    const auto type_range = global_type_entry->at("range");
    const auto resolved_global_type =
        service().handle("source/resolveSymbol", object({{"documentPath", global_header_path},
                                                         {"line", type_range.at("startLine")},
                                                         {"character", type_range.at("startCharacter")}}));
    ASSERT_FALSE(resolved_global_type.is_null());
    EXPECT_EQ(resolved_global_type.at("editTarget").string(), "type");
    EXPECT_EQ(resolved_global_type.at("entityType").string(), "global");

    const auto type_changed = service().handle(
        "source/setSymbolType", object({{"symbolId", global_id}, {"typeId", "type.uint8"}, {"targetKind", "global"}}));
    EXPECT_EQ(type_changed.at("entityId").string(), global_id);
    EXPECT_TRUE(std::ranges::any_of(type_changed.at("changedFiles").array(),
                                    [](const auto& path) { return path.string() == "globals/default.h"; }));
    std::ifstream typed_global_header(global_header_path, std::ios::binary);
    ASSERT_TRUE(typed_global_header);
    const std::string typed_global_contents((std::istreambuf_iterator<char>(typed_global_header)),
                                            std::istreambuf_iterator<char>());
    EXPECT_NE(typed_global_contents.find("extern uint8 " + original_name + ";"), std::string::npos)
        << typed_global_contents;
    typed_global_header.close();

    const auto renamed = service().handle("source/renameSymbol", object({{"symbolId", global_id}, {"newName", "lol"}}));
    EXPECT_EQ(renamed.at("entityId").string(), global_id);
    EXPECT_GE(renamed.at("changedFiles").array().size(), 3U);
    /// Confirms clients are told to refresh the shared header after a global rename.
    EXPECT_TRUE(std::ranges::any_of(renamed.at("changedFiles").array(),
                                    [](const auto& path) { return path.string() == "globals/default.h"; }));
    std::ifstream renamed_global_header(global_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(renamed_global_header);
    const std::string renamed_global_contents((std::istreambuf_iterator<char>(renamed_global_header)),
                                              std::istreambuf_iterator<char>());
    EXPECT_NE(renamed_global_contents.find("lol"), std::string::npos) << renamed_global_contents;
    EXPECT_EQ(renamed_global_contents.find(original_name), std::string::npos) << renamed_global_contents;
    renamed_global_header.close();

    for (const auto* function_name : {"filler_engine_a", "filler_engine_c", "filler_engine_d"}) {
        const auto referenced_function = function_id_for_export(function_name);
        const auto referenced_file = std::ranges::find_if(files, [&](const auto& file) {
            return file.at("kind").string() == "function-source" && file.at("entityId").string() == referenced_function;
        });
        ASSERT_NE(referenced_file, files.end()) << function_name;
        std::ifstream generated_source(referenced_file->at("absolutePath").string(), std::ios::binary);
        ASSERT_TRUE(generated_source) << "Unable to read generated source for " << function_name;
        const std::string source((std::istreambuf_iterator<char>(generated_source)), std::istreambuf_iterator<char>());
        EXPECT_NE(source.find("#include \"globals/default.h\""), std::string::npos) << source;
        EXPECT_NE(source.find("lol"), std::string::npos) << source;
        EXPECT_EQ(source.find(original_name), std::string::npos) << source;
        const auto updated_map =
            service().handle("source/map", object({{"documentPath", referenced_file->at("absolutePath")}}));
        EXPECT_TRUE(std::ranges::any_of(updated_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityType").string() == "global" && entry.at("entityId").string() == global_id &&
                   entry.at("name").string() == "lol";
        }));
    }

    // This suite shares one analyzed project, so restore the deliberately edited symbol before later source tests run.
    const auto restored_name =
        service().handle("source/renameSymbol", object({{"symbolId", global_id}, {"newName", original_name}}));
    EXPECT_EQ(restored_name.at("entityId").string(), global_id);
    const auto restored_type = service().handle(
        "source/setSymbolType", object({{"symbolId", global_id}, {"typeId", "type.uint4"}, {"targetKind", "global"}}));
    EXPECT_EQ(restored_type.at("entityId").string(), global_id);
}

/// Verifies generated type and bit-field width tokens resolve to exact editable identities.
TEST_F(BackendServiceIntegrationTest, GeneratedTypeCursorResolutionUsesIdentifierBoundaries) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto tree = service().handle("source/tree", object({}));
    const auto player_file = std::ranges::find_if(tree.at("files").array(), [](const auto& file) {
        return file.at("relativePath").string() == "types/player.h";
    });
    ASSERT_NE(player_file, tree.at("files").array().end());
    const auto path = player_file->at("absolutePath").string();
    std::ifstream source_file(path);
    ASSERT_TRUE(source_file) << "Unable to read generated player header: " << path;
    std::ostringstream source;
    source << source_file.rdbuf();
    const auto source_text = source.str();
    const auto field_marker = source_text.find("uint32_t id;");
    ASSERT_NE(field_marker, std::string::npos);
    const auto line_start = source_text.rfind('\n', field_marker);
    const auto line_end = source_text.find('\n', field_marker);
    ASSERT_NE(line_end, std::string::npos);
    const auto line_number = static_cast<std::int64_t>(
        std::count(source_text.begin(), source_text.begin() + static_cast<std::ptrdiff_t>(field_marker), '\n'));
    const auto line_text = source_text.substr(line_start == std::string::npos ? 0U : line_start + 1U,
                                              line_end - (line_start == std::string::npos ? 0U : line_start + 1U));
    const auto type_position = line_text.find("uint32_t");
    const auto field_position = line_text.find("id", type_position + std::string_view{"uint32_t"}.size());
    ASSERT_NE(type_position, std::string::npos);
    ASSERT_NE(field_position, std::string::npos);

    const auto type_symbol =
        service().handle("source/resolveSymbol", object({{"documentPath", path},
                                                         {"line", line_number},
                                                         {"character", static_cast<std::int64_t>(type_position)}}));
    ASSERT_FALSE(type_symbol.is_null());
    EXPECT_EQ(type_symbol.at("entityType").string(), "field");
    EXPECT_EQ(type_symbol.at("entityId").string(), "type.player.field.id");
    EXPECT_EQ(type_symbol.at("editTarget").string(), "type");
    EXPECT_EQ(type_symbol.at("fieldId").string(), "type.player.field.id");
    const auto field_type_references =
        service().handle("symbol/references", object({{"symbolId", type_symbol.at("typeId")}}));
    EXPECT_TRUE(std::ranges::any_of(field_type_references.array(), [&](const auto& reference) {
        return reference.at("documentPath").string() == path &&
               reference.at("range").at("startLine").integer() == line_number &&
               !reference.at("isDeclaration").boolean();
    }));

    const auto field_symbol =
        service().handle("source/resolveSymbol", object({{"documentPath", path},
                                                         {"line", line_number},
                                                         {"character", static_cast<std::int64_t>(field_position)}}));
    ASSERT_FALSE(field_symbol.is_null());
    EXPECT_EQ(field_symbol.at("entityId").string(), "type.player.field.id");
    EXPECT_EQ(field_symbol.at("editTarget").string(), "name");

    // The analyzer's bit-field fixture has its own generated header; reading it here protects both file binding and
    // cursor-to-width mapping without coupling it to the unrelated built-in Player declaration.
    const auto integration_file = std::ranges::find_if(tree.at("files").array(), [](const auto& file) {
        return file.at("relativePath").string() == "types/test_analyzers_integration.h";
    });
    ASSERT_NE(integration_file, tree.at("files").array().end());
    const auto integration_path = integration_file->at("absolutePath").string();
    std::ifstream integration_file_stream(integration_path);
    ASSERT_TRUE(integration_file_stream) << "Unable to read analyzer integration header: " << integration_path;
    std::ostringstream integration_source;
    integration_source << integration_file_stream.rdbuf();
    const auto integration_source_text = integration_source.str();
    const auto bitfield_width_marker = integration_source_text.find("uint4 mode : 3;");
    ASSERT_NE(bitfield_width_marker, std::string::npos) << integration_source_text;
    const auto bitfield_line_number = static_cast<std::int64_t>(
        std::count(integration_source_text.begin(),
                   integration_source_text.begin() + static_cast<std::ptrdiff_t>(bitfield_width_marker), '\n'));
    const auto bitfield_line_start = integration_source_text.rfind('\n', bitfield_width_marker);
    const auto bitfield_line_end = integration_source_text.find('\n', bitfield_width_marker);
    ASSERT_NE(bitfield_line_end, std::string::npos);
    const auto bitfield_line = integration_source_text.substr(
        bitfield_line_start == std::string::npos ? 0U : bitfield_line_start + 1U,
        bitfield_line_end - (bitfield_line_start == std::string::npos ? 0U : bitfield_line_start + 1U));
    const auto bitfield_width_position = bitfield_line.find("3", bitfield_line.find(':'));
    ASSERT_NE(bitfield_width_position, std::string::npos);
    const auto type_source_map = service().handle("source/map", object({{"documentPath", integration_path}}));
    const auto mapped_width = std::ranges::find_if(type_source_map.at("entries").array(), [](const auto& entry) {
        const auto* edit_target = entry.find("editTarget");
        return edit_target != nullptr && edit_target->string() == "bit-size" &&
               entry.at("entityId").string() == "type.packet_control_flags.field.mode";
    });
    ASSERT_NE(mapped_width, type_source_map.at("entries").array().end());
    EXPECT_EQ(mapped_width->at("entityId").string(), "type.packet_control_flags.field.mode");
    EXPECT_EQ(mapped_width->at("bitSize").integer(), 3);
    EXPECT_EQ(mapped_width->at("range").at("startLine").integer(), bitfield_line_number);
    EXPECT_EQ(mapped_width->at("range").at("startCharacter").integer(),
              static_cast<std::int64_t>(bitfield_width_position));
    const auto bitfield_symbol = service().handle(
        "source/resolveSymbol", object({{"documentPath", integration_path},
                                        {"line", bitfield_line_number},
                                        {"character", static_cast<std::int64_t>(bitfield_width_position)}}));
    ASSERT_FALSE(bitfield_symbol.is_null());
    EXPECT_EQ(bitfield_symbol.at("entityType").string(), "field");
    EXPECT_EQ(bitfield_symbol.at("entityId").string(), "type.packet_control_flags.field.mode");
    EXPECT_EQ(bitfield_symbol.at("editTarget").string(), "bit-size");
    EXPECT_EQ(bitfield_symbol.at("bitSize").integer(), 3);

    const auto typedef_marker = source_text.find("using PlayerId =");
    ASSERT_NE(typedef_marker, std::string::npos);
    const auto typedef_line_start = source_text.rfind('\n', typedef_marker);
    const auto typedef_line_end = source_text.find('\n', typedef_marker);
    ASSERT_NE(typedef_line_end, std::string::npos);
    const auto typedef_line_number = static_cast<std::int64_t>(
        std::count(source_text.begin(), source_text.begin() + static_cast<std::ptrdiff_t>(typedef_marker), '\n'));
    const auto typedef_line =
        source_text.substr(typedef_line_start == std::string::npos ? 0U : typedef_line_start + 1U,
                           typedef_line_end - (typedef_line_start == std::string::npos ? 0U : typedef_line_start + 1U));
    const auto typedef_name_position = typedef_line.find("PlayerId");
    ASSERT_NE(typedef_name_position, std::string::npos);
    const auto typedef_symbol = service().handle(
        "source/resolveSymbol", object({{"documentPath", path},
                                        {"line", typedef_line_number},
                                        {"character", static_cast<std::int64_t>(typedef_name_position)}}));
    ASSERT_FALSE(typedef_symbol.is_null());
    EXPECT_EQ(typedef_symbol.at("entityType").string(), "type");
    EXPECT_EQ(typedef_symbol.at("entityId").string(), "type.player_id");
    EXPECT_EQ(typedef_symbol.at("editTarget").string(), "name");
    EXPECT_EQ(typedef_symbol.at("typeKind").string(), "typedef");
    EXPECT_EQ(typedef_symbol.at("ownerTypeId").string(), "type.player_id");

    const auto typedef_target_position = typedef_line.find("uint32_t", typedef_name_position + 1U);
    ASSERT_NE(typedef_target_position, std::string::npos);
    const auto typedef_target_symbol = service().handle(
        "source/resolveSymbol", object({{"documentPath", path},
                                        {"line", typedef_line_number},
                                        {"character", static_cast<std::int64_t>(typedef_target_position)}}));
    ASSERT_FALSE(typedef_target_symbol.is_null());
    EXPECT_EQ(typedef_target_symbol.at("entityType").string(), "type");
    EXPECT_EQ(typedef_target_symbol.at("entityId").string(), "type.player_id");
    EXPECT_EQ(typedef_target_symbol.at("editTarget").string(), "type");
    EXPECT_EQ(typedef_target_symbol.at("typeId").string(), "type.uint32");
    EXPECT_EQ(typedef_target_symbol.at("typeKind").string(), "typedef");
    EXPECT_EQ(typedef_target_symbol.at("ownerTypeId").string(), "type.player_id");
}

/// Verifies all editable type families, complete details, stale revisions, impact, and deletion dependencies.
TEST_F(BackendServiceIntegrationTest, DataTypeFamiliesCrudAndImpact) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto struct_create = service().handle(
        "type/create", object({{"type", structure_descriptor("type.rpc.struct", "RpcStruct", "type-file.rpc.struct")},
                               {"relativePath", "types/rpc-struct.h"}}));
    EXPECT_EQ(struct_create.at("entityId").string(), "type.rpc.struct");
    const auto struct_detail = service().handle("type/get", object({{"typeId", "type.rpc.struct"}}));
    EXPECT_EQ(struct_detail.at("fields").array().size(), 2U);
    EXPECT_EQ(struct_detail.at("fields").array().front().at("typeName").string(), "uint32_t");

    const auto enum_create = service().handle(
        "type/create", object({{"type", enum_descriptor("type.rpc.enum", "RpcMode", "type-file.rpc.enum")},
                               {"relativePath", "types/rpc-enum.h"}}));
    EXPECT_EQ(enum_create.at("type").at("enumValues").array().size(), 2U);
    const auto typedef_create =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.typedef"},
                                                                 {"name", "RpcAlias"},
                                                                 {"kind", "typedef"},
                                                                 {"size", std::int64_t{4}},
                                                                 {"alignment", std::int64_t{4}},
                                                                 {"targetTypeId", "type.uint32"},
                                                                 {"fileId", "type-file.rpc.typedef"}})},
                                                {"relativePath", "types/rpc-typedef.h"}}));
    EXPECT_EQ(typedef_create.at("type").at("targetTypeId").string(), "type.uint32");
    const auto signature_create = service().handle(
        "type/create", object({{"type", signature_descriptor("type.rpc.signature", "RpcCallback", "type-file.rpc.sig")},
                               {"relativePath", "types/rpc-signature.h"}}));
    EXPECT_EQ(signature_create.at("type").at("functionSignature").at("parameters").array().size(), 1U);

    const auto pointer_create =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.pointer"},
                                                                 {"name", "RpcStructPtr"},
                                                                 {"kind", "pointer"},
                                                                 {"size", std::int64_t{8}},
                                                                 {"alignment", std::int64_t{8}},
                                                                 {"targetTypeId", "type.rpc.struct"},
                                                                 {"fileId", "type-file.rpc.pointer"}})}}));
    EXPECT_EQ(pointer_create.at("type").at("targetTypeId").string(), "type.rpc.struct");
    const auto array_create =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.array"},
                                                                 {"name", "RpcStructArray"},
                                                                 {"kind", "array"},
                                                                 {"size", std::int64_t{16}},
                                                                 {"alignment", std::int64_t{4}},
                                                                 {"elementTypeId", "type.uint32"},
                                                                 {"elementCount", std::int64_t{4}},
                                                                 {"fileId", "type-file.rpc.array"}})}}));
    EXPECT_EQ(array_create.at("type").at("elementCount").integer(), 4);
    const auto union_field = object({{"id", "field.rpc.union"},
                                     {"name", "value"},
                                     {"typeId", "type.uint32"},
                                     {"offset", std::int64_t{0}},
                                     {"length", std::int64_t{4}}});
    const auto union_create =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.union"},
                                                                 {"name", "RpcUnion"},
                                                                 {"kind", "union"},
                                                                 {"size", std::int64_t{4}},
                                                                 {"alignment", std::int64_t{4}},
                                                                 {"fields", JsonValue{JsonValue::Array{union_field}}},
                                                                 {"fileId", "type-file.rpc.union"}})}}));
    EXPECT_EQ(union_create.at("type").at("kind").string(), "union");

    const auto old_revision = struct_detail.at("revision").integer();
    expect_rpc_error(
        [&] {
            return service().handle("type/update",
                                    object({{"typeId", "type.rpc.struct"}, {"expectedRevision", old_revision + 1}}));
        },
        -32602, "Stale data type revision");
    const auto updated = service().handle(
        "type/update", object({{"typeId", "type.rpc.struct"},
                               {"expectedRevision", old_revision},
                               {"type", object({{"name", "RpcStructRenamed"}, {"comment", "Updated structure"}})}}));
    EXPECT_EQ(updated.at("type").at("name").string(), "RpcStructRenamed");
    const auto impact = service().handle("type/impact", object({{"typeId", "type.rpc.struct"}}));
    EXPECT_NE(std::ranges::find(impact.at("affectedTypeIds").array(), "type.rpc.pointer",
                                [](const auto& value) { return value.string(); }),
              impact.at("affectedTypeIds").array().end());

    const auto types = service().handle("types/get", object({}));
    EXPECT_FALSE(types.array().empty());
    EXPECT_EQ(find_type_summary(types, "type.rpc.struct").at("name").string(), "RpcStructRenamed");
    expect_rpc_error([&] { return service().handle("type/delete", object({{"typeId", "type.rpc.struct"}})); }, -32602,
                     "dependents");
    const auto orphan = service().handle("type/create", object({{"type", object({{"id", "type.rpc.orphan"},
                                                                                 {"name", "RpcOrphan"},
                                                                                 {"kind", "struct"},
                                                                                 {"size", std::int64_t{1}},
                                                                                 {"alignment", std::int64_t{1}}})},
                                                                {"relativePath", "types/rpc-orphan.h"}}));
    EXPECT_EQ(service().handle("type/delete", object({{"typeId", orphan.at("entityId")}})).at("entityId").string(),
              orphan.at("entityId").string());
    expect_rpc_error([&] { return service().handle("type/get", object({{"typeId", "type.rpc.orphan"}})); }, -32602,
                     "Unknown data type");
}

/// Verifies contradictory field storage, enum representations, and union layouts are rejected at the RPC boundary.
TEST_F(BackendServiceIntegrationTest, TypeMutationRejectsContradictoryLayoutsAndDerivesFieldStorage) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    /// Creates a uniquely identified test type through the same descriptor path used by the editor.
    const auto create_type = [this](JsonValue type, std::string path) {
        return service().handle("type/create", object({{"type", std::move(type)}, {"relativePath", std::move(path)}}));
    };
    const auto normalized =
        create_type(object({{"id", "type.rpc.layout-normalized"},
                            {"name", "RpcLayoutNormalized"},
                            {"kind", "struct"},
                            {"size", std::int64_t{8}},
                            {"alignment", std::int64_t{4}},
                            {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.layout-normalized.value"},
                                                                          {"name", "value"},
                                                                          {"typeId", "type.uint32"},
                                                                          {"offset", std::int64_t{4}},
                                                                          {"length", std::int64_t{1}}})}}}}),
                    "types/rpc-layout-normalized.h");
    const auto normalized_detail = service().handle("type/get", object({{"typeId", normalized.at("entityId")}}));
    EXPECT_EQ(normalized_detail.at("computedSize").integer(), 8);
    ASSERT_EQ(normalized_detail.at("fields").array().size(), 1U);
    EXPECT_EQ(normalized_detail.at("fields").array().front().at("length").integer(), 4);

    expect_rpc_error(
        [&] {
            return create_type(
                object({{"id", "type.rpc.self-by-value"},
                        {"name", "RpcSelfByValue"},
                        {"kind", "struct"},
                        {"size", std::int64_t{4}},
                        {"alignment", std::int64_t{4}},
                        {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.self-by-value"},
                                                                      {"name", "self"},
                                                                      {"typeId", "type.rpc.self-by-value"},
                                                                      {"offset", std::int64_t{0}}})}}}}),
                "types/rpc-self-by-value.h");
        },
        -32602, "cannot contain itself by value");

    expect_rpc_error(
        [&] {
            return create_type(object({{"id", "type.rpc.nonzero-union"},
                                       {"name", "RpcNonzeroUnion"},
                                       {"kind", "union"},
                                       {"size", std::int64_t{8}},
                                       {"alignment", std::int64_t{4}},
                                       {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.nonzero-union"},
                                                                                     {"name", "value"},
                                                                                     {"typeId", "type.uint32"},
                                                                                     {"offset", std::int64_t{4}}})}}}}),
                               "types/rpc-nonzero-union.h");
        },
        -32602, "must start at byte offset zero");

    expect_rpc_error(
        [&] {
            return create_type(object({{"id", "type.rpc.bad-enum-width"},
                                       {"name", "RpcBadEnumWidth"},
                                       {"kind", "enum"},
                                       {"size", std::int64_t{3}},
                                       {"alignment", std::int64_t{1}}}),
                               "types/rpc-bad-enum-width.h");
        },
        -32602, "size must be 1, 2, 4, or 8");
    expect_rpc_error(
        [&] {
            return create_type(
                object({{"id", "type.rpc.duplicate-enum-names"},
                        {"name", "RpcDuplicateEnumNames"},
                        {"kind", "enum"},
                        {"size", std::int64_t{1}},
                        {"alignment", std::int64_t{1}},
                        {"enumValues",
                         JsonValue{JsonValue::Array{
                             object({{"id", "enum.rpc.duplicate.first"}, {"name", "Same"}, {"value", "0"}}),
                             object({{"id", "enum.rpc.duplicate.second"}, {"name", "Same"}, {"value", "1"}})}}}}),
                "types/rpc-duplicate-enum-names.h");
        },
        -32602, "duplicated");
    expect_rpc_error(
        [&] {
            return create_type(
                object({{"id", "type.rpc.unsigned-enum-overflow"},
                        {"name", "RpcUnsignedEnumOverflow"},
                        {"kind", "enum"},
                        {"size", std::int64_t{1}},
                        {"alignment", std::int64_t{1}},
                        {"enumValues", JsonValue{JsonValue::Array{object(
                                           {{"id", "enum.rpc.overflow"}, {"name", "TooLarge"}, {"value", "256"}})}}}}),
                "types/rpc-unsigned-enum-overflow.h");
        },
        -32602, "unsigned underlying type range");
}

/// Verifies RPC bit-field creation, width/layout edits, persistence, generated C++ syntax, and invalid-layout
/// diagnostics.
TEST_F(BackendServiceIntegrationTest, BitFieldTypesRoundTripAndRegenerateHeaders) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    /// Builds one stable, explicit field record for the RPC create/update requests below.
    const auto bitfield = [](std::string id, std::string name, std::int64_t bit_offset, std::int64_t bit_size,
                             std::string comment) {
        return object({{"id", std::move(id)},
                       {"name", std::move(name)},
                       {"typeId", "type.uint32"},
                       {"offset", std::int64_t{0}},
                       {"length", std::int64_t{4}},
                       {"bitOffset", bit_offset},
                       {"bitSize", bit_size},
                       {"comment", std::move(comment)}});
    };
    const auto initial_fields = JsonValue::Array{
        bitfield("field.rpc.flags.ready", "ready", 0, 1, "Ready flag"),
        bitfield("field.rpc.flags.mode", "mode", 1, 3, "Mode bits"),
    };
    const auto created =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.flags"},
                                                                 {"name", "RpcFlags"},
                                                                 {"kind", "struct"},
                                                                 {"size", std::int64_t{4}},
                                                                 {"alignment", std::int64_t{4}},
                                                                 {"fileId", "type-file.rpc.flags"},
                                                                 {"fields", JsonValue{initial_fields}}})},
                                                {"relativePath", "types/rpc-flags.h"}}));
    ASSERT_FALSE(created.at("type").is_null());
    const auto detail = service().handle("type/get", object({{"typeId", "type.rpc.flags"}}));
    ASSERT_EQ(detail.at("fields").array().size(), 2U);
    EXPECT_EQ(detail.at("fields").array()[1].at("bitOffset").integer(), 1);
    EXPECT_EQ(detail.at("fields").array()[1].at("bitSize").integer(), 3);

    const auto source_tree = service().handle("source/tree", object({}));
    const auto header_path = std::filesystem::path(source_tree.at("rootPath").string()) / "types" / "rpc-flags.h";
    /// Reads the regenerated type header so each mutation is checked against persisted source output.
    const auto read_header = [&header_path]() {
        std::ifstream file(header_path, std::ios::binary);
        if (!file)
            throw std::runtime_error("Unable to read generated bit-field header: " + header_path.string());
        std::ostringstream content;
        content << file.rdbuf();
        return content.str();
    };
    const auto initial_header = read_header();
    EXPECT_NE(initial_header.find("uint32_t ready : 1;"), std::string::npos) << initial_header;
    EXPECT_NE(initial_header.find("uint32_t mode : 3;"), std::string::npos) << initial_header;
    EXPECT_NE(initial_header.find("bit offset 1 | Mode bits"), std::string::npos) << initial_header;

    expect_rpc_error(
        [&] {
            return service().handle("source/setBitFieldSize",
                                    object({{"symbolId", "field.rpc.flags.ready"}, {"bitSize", std::int64_t{2}}}));
        },
        -32602, "overlap");

    const auto width_edit = service().handle(
        "source/setBitFieldSize", object({{"symbolId", "field.rpc.flags.mode"}, {"bitSize", std::int64_t{2}}}));
    EXPECT_EQ(width_edit.at("entityId").string(), "field.rpc.flags.mode");
    EXPECT_FALSE(width_edit.at("changedFiles").array().empty());
    const auto width_edited_detail = service().handle("type/get", object({{"typeId", "type.rpc.flags"}}));
    EXPECT_EQ(width_edited_detail.at("fields").array()[1].at("bitSize").integer(), 2);
    const auto width_edited_header = read_header();
    EXPECT_NE(width_edited_header.find("uint32_t mode : 2;"), std::string::npos) << width_edited_header;
    EXPECT_EQ(width_edited_header.find("uint32_t mode : 3;"), std::string::npos) << width_edited_header;

    expect_rpc_error(
        [&] {
            return service().handle("source/setBitFieldSize",
                                    object({{"symbolId", "field.rpc.flags.ready"}, {"bitSize", std::int64_t{0}}}));
        },
        -32602, "positive");
    expect_rpc_error(
        [&] {
            return service().handle("source/setBitFieldSize",
                                    object({{"symbolId", "field.rpc.flags.ready"}, {"bitSize", std::int64_t{33}}}));
        },
        -32602, "exceeds its integer storage range");
    expect_rpc_error(
        [&] {
            return service().handle("source/setBitFieldSize",
                                    object({{"symbolId", "type.player.field.id"}, {"bitSize", std::int64_t{2}}}));
        },
        -32602, "not a bit-field");

    auto edited_fields = initial_fields;
    edited_fields[1] = bitfield("field.rpc.flags.mode", "mode", 4, 5, "Mode bits");
    const auto updated =
        service().handle("type/update", object({{"typeId", "type.rpc.flags"},
                                                {"expectedRevision", width_edited_detail.at("revision").integer()},
                                                {"type", object({{"fields", JsonValue{edited_fields}}})}}));
    EXPECT_EQ(updated.at("type").at("fields").array()[1].at("bitOffset").integer(), 4);
    EXPECT_EQ(updated.at("type").at("fields").array()[1].at("bitSize").integer(), 5);
    const auto edited_header = read_header();
    EXPECT_NE(edited_header.find("uint32_t mode : 5;"), std::string::npos) << edited_header;
    EXPECT_NE(edited_header.find("bit offset 4 | Mode bits"), std::string::npos) << edited_header;

    const auto overlapping_fields = JsonValue::Array{
        bitfield("field.rpc.flags.bad.first", "first", 0, 3, ""),
        bitfield("field.rpc.flags.bad.second", "second", 2, 2, ""),
    };
    expect_rpc_error(
        [&] {
            return service().handle("type/create",
                                    object({{"type", object({{"id", "type.rpc.flags.overlap"},
                                                             {"name", "OverlappingFlags"},
                                                             {"kind", "struct"},
                                                             {"size", std::int64_t{4}},
                                                             {"alignment", std::int64_t{4}},
                                                             {"fields", JsonValue{overlapping_fields}}})},
                                            {"relativePath", "types/rpc-flags-overlap.h"}}));
        },
        -32602, "Bit-fields");

    const auto out_of_storage_range = JsonValue::Array{bitfield("field.rpc.flags.bad.range", "range", 31, 2, "")};
    expect_rpc_error(
        [&] {
            return service().handle("type/create",
                                    object({{"type", object({{"id", "type.rpc.flags.bad-storage-range"},
                                                             {"name", "OutOfStorageRangeFlags"},
                                                             {"kind", "struct"},
                                                             {"size", std::int64_t{4}},
                                                             {"alignment", std::int64_t{4}},
                                                             {"fields", JsonValue{out_of_storage_range}}})},
                                            {"relativePath", "types/rpc-flags-out-of-storage-range.h"}}));
        },
        -32602, "exceeds its storage length");
}

/// Compiles backend-generated aggregate headers and verifies exact native sizes, alignments, offsets, and bit values.
TEST_F(BackendServiceIntegrationTest, GeneratedAggregateLayoutsCompileAndMatchTheSupportedMsvcAbi) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    /// Creates one uniquely bound generated type through the production RPC validation and projection path.
    const auto create_type = [this](JsonValue type, std::string path) {
        return service().handle("type/create", object({{"type", std::move(type)}, {"relativePath", std::move(path)}}));
    };
    /// Builds ordinary and bit-field records while omitting bit metadata for non-bit-field members.
    const auto make_field = [](std::string id, std::string name, std::string type_id, std::int64_t offset,
                               std::int64_t bit_offset = 0, std::int64_t bit_size = 0) {
        auto field =
            object(
                {{"id", std::move(id)}, {"name", std::move(name)}, {"typeId", std::move(type_id)}, {"offset", offset}})
                .object();
        if (bit_size != 0) {
            field.emplace("bitOffset", bit_offset);
            field.emplace("bitSize", bit_size);
        }
        return JsonValue{std::move(field)};
    };
    const auto inner =
        object({{"id", "type.rpc.layout.inner"},
                {"name", "RpcLayoutInner"},
                {"kind", "struct"},
                {"size", std::int64_t{4}},
                {"alignment", std::int64_t{4}},
                {"fileId", "type-file.rpc.layout.inner"},
                {"fields",
                 JsonValue{JsonValue::Array{make_field("field.rpc.layout.inner.value", "value", "type.uint4", 0)}}}});
    static_cast<void>(create_type(inner, "types/rpc-layout-inner.h"));
    const auto words = object({{"id", "type.rpc.layout.words"},
                               {"name", "RpcLayoutWords"},
                               {"kind", "array"},
                               {"size", std::int64_t{8}},
                               {"alignment", std::int64_t{4}},
                               {"elementTypeId", "type.uint4"},
                               {"elementCount", std::int64_t{2}},
                               {"fileId", "type-file.rpc.layout.words"}});
    static_cast<void>(create_type(words, "types/rpc-layout-words.h"));
    const auto outer = object(
        {{"id", "type.rpc.layout.outer"},
         {"name", "RpcLayoutOuter"},
         {"kind", "struct"},
         {"size", std::int64_t{28}},
         {"alignment", std::int64_t{4}},
         {"fileId", "type-file.rpc.layout.outer"},
         {"fields",
          JsonValue{JsonValue::Array{make_field("field.rpc.layout.outer.inner", "inner", "type.rpc.layout.inner", 0),
                                     make_field("field.rpc.layout.outer.words", "words", "type.rpc.layout.words", 8),
                                     make_field("field.rpc.layout.outer.tail", "tail", "type.uint4", 20)}}}});
    static_cast<void>(create_type(outer, "types/rpc-layout-outer.h"));
    const auto union_type =
        object({{"id", "type.rpc.layout.union"},
                {"name", "RpcLayoutUnion"},
                {"kind", "union"},
                {"size", std::int64_t{8}},
                {"alignment", std::int64_t{4}},
                {"fileId", "type-file.rpc.layout.union"},
                {"fields",
                 JsonValue{JsonValue::Array{make_field("field.rpc.layout.union.wide", "wide", "type.uint4", 0),
                                            make_field("field.rpc.layout.union.narrow", "narrow", "type.uint2", 0)}}}});
    static_cast<void>(create_type(union_type, "types/rpc-layout-union.h"));
    const auto flags = object(
        {{"id", "type.rpc.layout.flags"},
         {"name", "RpcLayoutFlags"},
         {"kind", "struct"},
         {"size", std::int64_t{4}},
         {"alignment", std::int64_t{4}},
         {"fileId", "type-file.rpc.layout.flags"},
         {"fields",
          JsonValue{JsonValue::Array{make_field("field.rpc.layout.flags.ready", "ready", "type.uint4", 0, 0, 1),
                                     make_field("field.rpc.layout.flags.mode", "mode", "type.uint4", 0, 1, 3)}}}});
    static_cast<void>(create_type(flags, "types/rpc-layout-flags.h"));
    const auto enum_type = object(
        {{"id", "type.rpc.layout.mode"},
         {"name", "RpcLayoutMode"},
         {"kind", "enum"},
         {"size", std::int64_t{4}},
         {"alignment", std::int64_t{4}},
         {"signed", true},
         {"fileId", "type-file.rpc.layout.mode"},
         {"enumValues", JsonValue{JsonValue::Array{
                            object({{"id", "enum.rpc.layout.mode.negative"}, {"name", "Negative"}, {"value", "-1"}}),
                            object({{"id", "enum.rpc.layout.mode.active"}, {"name", "Active"}, {"value", "7"}})}}}});
    static_cast<void>(create_type(enum_type, "types/rpc-layout-mode.h"));

    const auto source_tree = service().handle("source/tree", object({}));
    const auto root = std::filesystem::path(source_tree.at("rootPath").string());
    const auto source_path = root / "verify-generated-type-layouts.cpp";
    const auto executable_path = root / "verify-generated-type-layouts.exe";
    const auto object_path = root / "verify-generated-type-layouts.obj";
    /// Writes compiler assertions and a runtime bit test beside the generated headers under test.
    {
        std::ofstream source(source_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(source) << "Unable to write generated-layout compiler fixture: " << source_path;
        source << R"cpp(#include <cstddef>
#include <cstdint>
#include "types/rpc-layout-outer.h"
#include "types/rpc-layout-union.h"
#include "types/rpc-layout-flags.h"
#include "types/rpc-layout-mode.h"

static_assert(sizeof(RpcLayoutInner) == 4);
static_assert(alignof(RpcLayoutInner) == 4);
static_assert(sizeof(RpcLayoutOuter) == 28);
static_assert(alignof(RpcLayoutOuter) == 4);
static_assert(offsetof(RpcLayoutOuter, inner) == 0);
static_assert(offsetof(RpcLayoutOuter, words) == 8);
static_assert(offsetof(RpcLayoutOuter, tail) == 20);
static_assert(sizeof(RpcLayoutUnion) == 8);
static_assert(alignof(RpcLayoutUnion) == 4);
static_assert(offsetof(RpcLayoutUnion, wide) == 0);
static_assert(offsetof(RpcLayoutUnion, narrow) == 0);
static_assert(sizeof(RpcLayoutFlags) == 4);
static_assert(alignof(RpcLayoutFlags) == 4);
static_assert(sizeof(RpcLayoutMode) == 4);
static_assert(alignof(RpcLayoutMode) == 4);
static_assert(static_cast<std::int32_t>(RpcLayoutMode::Negative) == -1);
static_assert(static_cast<std::int32_t>(RpcLayoutMode::Active) == 7);

int main() {
    RpcLayoutFlags flags{};
    flags.ready = 1;
    flags.mode = 5;
    return reinterpret_cast<const std::uint8_t*>(&flags)[0] == 0x0b ? 0 : 1;
}
)cpp";
        ASSERT_TRUE(source.good()) << "Unable to finish generated-layout compiler fixture: " << source_path;
    }
    const auto compiler_command = shell_path(std::filesystem::path(RECODE_RUNTIME_RPC_CXX_COMPILER)) +
                                  " /nologo /std:c++latest /EHsc /I" + shell_path(root) + " " +
                                  shell_path(source_path) + " /Fo" + shell_path(object_path) + " /Fe" +
                                  shell_path(executable_path);
    const auto compile_command = "cmd.exe /d /s /c " + shell_path(compiler_command);
    ASSERT_EQ(std::system(compile_command.c_str()), 0)
        << "MSVC failed to compile generated type layouts: " << compile_command;
    const auto execution_command = "cmd.exe /d /s /c " + shell_path(shell_path(executable_path));
    ASSERT_EQ(std::system(execution_command.c_str()), 0)
        << "Generated native bit-fields did not occupy the expected low-order bits: " << execution_command;
}

/// Verifies type-file creation, ordering, reassignment on deletion, and strict path/member validation.
TEST_F(BackendServiceIntegrationTest, TypeFileBindingsAreOrderedAndSafe) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto first_file = service().handle(
        "type/file/create",
        object({{"file", object({{"fileId", "type-file.rpc.group"},
                                 {"relativePath", "types/rpc-group.h"},
                                 {"typeIds", JsonValue{strings({"type.player_kind", "type.player_id"})}}})}}));
    EXPECT_EQ(first_file.at("fileBinding").at("fileId").string(), "type-file.rpc.group");
    const auto filtered = service().handle("type/file/list", object({{"fileId", "type-file.rpc.group"}}));
    ASSERT_EQ(filtered.array().size(), 1U);
    ASSERT_EQ(filtered.array().front().at("typeIds").array().size(), 2U);
    EXPECT_EQ(filtered.array().front().at("typeIds").array()[0].string(), "type.player_kind");
    const auto all_files_after_move = service().handle("type/file/list", object({}));
    for (const auto moved_id : {std::string_view{"type.player_kind"}, std::string_view{"type.player_id"}}) {
        std::size_t ownership_count = 0;
        for (const auto& file : all_files_after_move.array())
            ownership_count += static_cast<std::size_t>(std::ranges::count(
                file.at("typeIds").array(), moved_id, [](const auto& value) { return value.string(); }));
        EXPECT_EQ(ownership_count, 1U);
    }

    const auto file_revision = filtered.array().front().at("revision").integer();
    const auto reordered = service().handle(
        "type/file/update", object({{"fileId", "type-file.rpc.group"},
                                    {"expectedRevision", file_revision},
                                    {"relativePath", "types/rpc-group-renamed.h"},
                                    {"typeIds", JsonValue{strings({"type.player_id", "type.player_kind"})}}}));
    EXPECT_EQ(reordered.at("fileBinding").at("relativePath").string(), "types/rpc-group-renamed.h");
    expect_rpc_error(
        [&] {
            return service().handle("type/file/update",
                                    object({{"fileId", "type-file.rpc.group"}, {"expectedRevision", file_revision}}));
        },
        -32602, "Stale type file revision");
    expect_rpc_error(
        [&] {
            return service().handle("type/file/create",
                                    object({{"fileId", "type-file.bad"}, {"relativePath", "../escape.h"}}));
        },
        -32602, "normalized .h path");
    expect_rpc_error(
        [&] {
            return service().handle("type/file/create", object({{"fileId", "type-file.bad"},
                                                                {"relativePath", "types/bad.h"},
                                                                {"typeIds", JsonValue{strings({"missing"})}}}));
        },
        -32602, "unknown type");

    const auto empty = service().handle(
        "type/file/create", object({{"fileId", "type-file.rpc.empty"}, {"relativePath", "types/rpc-empty.h"}}));
    ASSERT_EQ(empty.at("fileBinding").at("fileId").string(), "type-file.rpc.empty");
    const auto non_empty_delete = service().handle(
        "type/file/delete", object({{"fileId", "type-file.rpc.group"}, {"reassignFileId", "type-file.rpc.empty"}}));
    EXPECT_EQ(non_empty_delete.at("entityId").string(), "type-file.rpc.group");
    EXPECT_FALSE(non_empty_delete.at("removedFiles").array().empty());
    EXPECT_TRUE(non_empty_delete.at("invalidatedFiles").is_array());
    EXPECT_TRUE(service().handle("type/file/list", object({{"fileId", "type-file.rpc.group"}})).array().empty());
    EXPECT_EQ(service()
                  .handle("type/file/delete",
                          object({{"fileId", "type-file.rpc.empty"}, {"reassignFileId", "type-file.primitives"}}))
                  .at("entityId")
                  .string(),
              "type-file.rpc.empty");
    expect_rpc_error([&] { return service().handle("type/file/delete", object({{"fileId", "missing"}})); }, -32602,
                     "Unknown type file");
}

/// Verifies path-based type moves reuse existing headers and remove each emptied generated header.
TEST_F(BackendServiceIntegrationTest, TypeUpdateCreatesOrReusesHeaderAndRemovesEmptyOldHeader) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto created = service().handle(
        "type/create",
        object({{"type", structure_descriptor("type.rpc.header.move", "RpcHeaderMove", "type-file.rpc.header.move")},
                {"relativePath", "types/rpc-header-move-old.h"}}));
    const auto initial_revision = created.at("type").at("revision").integer();

    // A custom path creates the destination binding in the same type update, without a separate file-create
    // request.
    const auto custom_move =
        service().handle("type/update", object({{"typeId", "type.rpc.header.move"},
                                                {"expectedRevision", initial_revision},
                                                {"relativePath", "types/rpc-header-move-custom.h"}}));
    EXPECT_EQ(custom_move.at("type").at("fileBinding").at("relativePath").string(), "types/rpc-header-move-custom.h");
    EXPECT_NE(std::ranges::find(custom_move.at("removedFiles").array(), "types/rpc-header-move-old.h",
                                [](const auto& value) { return value.string(); }),
              custom_move.at("removedFiles").array().end());
    EXPECT_TRUE(service().handle("type/file/list", object({{"fileId", "type-file.rpc.header.move"}})).array().empty());

    // Matching an existing path joins its binding and removes the newly empty custom header.
    static_cast<void>(service().handle("type/file/create", object({{"fileId", "type-file.rpc.header.target"},
                                                                   {"relativePath", "types/rpc-header-target.h"}})));
    const auto target_revision = custom_move.at("type").at("revision").integer();
    const auto existing_move = service().handle("type/update", object({{"typeId", "type.rpc.header.move"},
                                                                       {"expectedRevision", target_revision},
                                                                       {"relativePath", "types/rpc-header-target.h"}}));
    EXPECT_EQ(existing_move.at("type").at("fileBinding").at("fileId").string(), "type-file.rpc.header.target");
    EXPECT_NE(std::ranges::find(existing_move.at("removedFiles").array(), "types/rpc-header-move-custom.h",
                                [](const auto& value) { return value.string(); }),
              existing_move.at("removedFiles").array().end());
    const auto target_files = service().handle("type/file/list", object({{"fileId", "type-file.rpc.header.target"}}));
    ASSERT_EQ(target_files.array().size(), 1U);
    EXPECT_NE(std::ranges::find(target_files.array().front().at("typeIds").array(), "type.rpc.header.move",
                                [](const auto& value) { return value.string(); }),
              target_files.array().front().at("typeIds").array().end());
}

/// Verifies rename, type assignment, enum-value, comment, refresh, and optimistic source mutations.
TEST_F(BackendServiceIntegrationTest, GeneratedSourceMutationsUpdateCanonicalTypes) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto has_type = [](std::string_view id) {
        const auto types = service().handle("types/get", object({}));
        return std::ranges::any_of(types.array(), [&](const auto& type) { return type.at("id").string() == id; });
    };
    if (!has_type("type.rpc.mutation.struct")) {
        auto mutation_struct =
            structure_descriptor("type.rpc.mutation.struct", "RpcMutationStruct", "type-file.rpc.mutation.struct");
        mutation_struct.object()["fields"].array()[0].object()["id"] = "field.rpc.mutation.first";
        mutation_struct.object()["fields"].array()[1].object()["id"] = "field.rpc.mutation.second";
        static_cast<void>(service().handle(
            "type/create", object({{"type", mutation_struct}, {"relativePath", "types/rpc-mutation.h"}})));
        auto mutation_enum =
            enum_descriptor("type.rpc.mutation.enum", "RpcMutationMode", "type-file.rpc.mutation.enum");
        mutation_enum.object()["enumValues"].array()[0].object()["id"] = "enum.rpc.mutation.zero";
        mutation_enum.object()["enumValues"].array()[1].object()["id"] = "enum.rpc.mutation.one";
        static_cast<void>(service().handle(
            "type/create", object({{"type", mutation_enum}, {"relativePath", "types/rpc-mutation-enum.h"}})));
        auto mutation_signature = signature_descriptor("type.rpc.mutation.signature", "RpcMutationCallback",
                                                       "type-file.rpc.mutation.signature");
        mutation_signature.object()["functionSignature"].object()["parameters"].array()[0].object()["id"] =
            "parameter.rpc.mutation.value";
        static_cast<void>(service().handle(
            "type/create", object({{"type", mutation_signature}, {"relativePath", "types/rpc-mutation-signature.h"}})));
        static_cast<void>(service().handle("type/create",
                                           object({{"type", object({{"id", "type.rpc.mutation.typedef"},
                                                                    {"name", "RpcMutationAlias"},
                                                                    {"kind", "typedef"},
                                                                    {"size", std::int64_t{4}},
                                                                    {"alignment", std::int64_t{4}},
                                                                    {"targetTypeId", "type.uint32"},
                                                                    {"fileId", "type-file.rpc.mutation.typedef"}})}})));
        static_cast<void>(service().handle("type/create",
                                           object({{"type", object({{"id", "type.rpc.mutation.pointer"},
                                                                    {"name", "RpcMutationStructPtr"},
                                                                    {"kind", "pointer"},
                                                                    {"size", std::int64_t{8}},
                                                                    {"alignment", std::int64_t{8}},
                                                                    {"targetTypeId", "type.rpc.mutation.struct"},
                                                                    {"fileId", "type-file.rpc.mutation.pointer"}})}})));
        static_cast<void>(
            service().handle("type/create", object({{"type", object({{"id", "type.rpc.mutation.array"},
                                                                     {"name", "RpcMutationArray"},
                                                                     {"kind", "array"},
                                                                     {"size", std::int64_t{16}},
                                                                     {"alignment", std::int64_t{4}},
                                                                     {"elementTypeId", "type.uint32"},
                                                                     {"elementCount", std::int64_t{4}},
                                                                     {"fileId", "type-file.rpc.mutation.array"}})}})));
    }
    const auto rename = service().handle(
        "source/renameSymbol", object({{"symbolId", "type.rpc.mutation.struct"}, {"newName", "RpcMutationStruct"}}));
    EXPECT_EQ(rename.at("entityId").string(), "type.rpc.mutation.struct");
    EXPECT_FALSE(rename.at("changedFiles").array().empty());
    expect_rpc_error(
        [&] {
            return service().handle("source/renameSymbol",
                                    object({{"symbolId", "type.rpc.mutation.struct"}, {"newName", "not-valid!"}}));
        },
        -32602, "valid C++ identifier");

    const auto type_comment = service().handle(
        "source/setComment", object({{"symbolId", "type.rpc.mutation.struct"}, {"comment", "Mutation test comment"}}));
    EXPECT_EQ(type_comment.at("entityId").string(), "type.rpc.mutation.struct");
    const auto field_type = service().handle(
        "source/setSymbolType", object({{"symbolId", "field.rpc.mutation.first"}, {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(field_type.at("entityId").string(), "field.rpc.mutation.first");
    const auto field_comment = service().handle(
        "source/setComment", object({{"symbolId", "field.rpc.mutation.first"}, {"comment", "Updated field comment"}}));
    EXPECT_EQ(field_comment.at("entityId").string(), "field.rpc.mutation.first");
    const auto field_rename = service().handle(
        "source/renameSymbol", object({{"symbolId", "field.rpc.mutation.first"}, {"newName", "primary"}}));
    EXPECT_EQ(field_rename.at("entityId").string(), "field.rpc.mutation.first");
    const auto pointer_field = service().handle(
        "source/setSymbolType",
        object({{"symbolId", "field.rpc.mutation.first"}, {"newTypeId", "type.rpc.mutation.pointer"}}));
    EXPECT_EQ(pointer_field.at("entityId").string(), "field.rpc.mutation.first");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}))
                  .at("fields")
                  .array()
                  .front()
                  .at("typeId")
                  .string(),
              "type.rpc.mutation.pointer");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}))
                  .at("fields")
                  .array()
                  .front()
                  .at("typeName")
                  .string(),
              "RpcMutationStruct*");
    const auto array_field =
        service().handle("source/setSymbolType",
                         object({{"symbolId", "field.rpc.mutation.first"}, {"newTypeId", "type.rpc.mutation.array"}}));
    EXPECT_EQ(array_field.at("entityId").string(), "field.rpc.mutation.first");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}))
                  .at("fields")
                  .array()
                  .front()
                  .at("typeId")
                  .string(),
              "type.rpc.mutation.array");
    const auto final_field_type = service().handle(
        "source/setSymbolType", object({{"symbolId", "field.rpc.mutation.first"}, {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(final_field_type.at("entityId").string(), "field.rpc.mutation.first");

    const auto typedef_type =
        service().handle("source/setSymbolType", object({{"symbolId", "type.rpc.mutation.typedef"},
                                                         {"targetKind", "typedef"},
                                                         {"ownerTypeId", "type.rpc.mutation.typedef"},
                                                         {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(typedef_type.at("entityId").string(), "type.rpc.mutation.typedef");
    EXPECT_EQ(
        service().handle("type/get", object({{"typeId", "type.rpc.mutation.typedef"}})).at("targetTypeId").string(),
        "type.uint64");

    expect_rpc_error(
        [&] {
            return service().handle("source/setEnumValue",
                                    object({{"symbolId", "enum.rpc.mutation.zero"}, {"value", "7"}}));
        },
        -32602, "already exists");
    const auto enum_value =
        service().handle("source/setEnumValue", object({{"symbolId", "enum.rpc.mutation.zero"}, {"value", "9"}}));
    EXPECT_EQ(enum_value.at("entityId").string(), "enum.rpc.mutation.zero");
    const auto enum_comment = service().handle(
        "source/setComment", object({{"symbolId", "enum.rpc.mutation.zero"}, {"comment", "Updated enum comment"}}));
    EXPECT_EQ(enum_comment.at("entityId").string(), "enum.rpc.mutation.zero");
    const auto enum_rename = service().handle(
        "source/renameSymbol", object({{"symbolId", "enum.rpc.mutation.zero"}, {"newName", "ZeroValue"}}));
    EXPECT_EQ(enum_rename.at("entityId").string(), "enum.rpc.mutation.zero");

    const auto parameter_type = service().handle(
        "source/setSymbolType", object({{"symbolId", "parameter.rpc.mutation.value"}, {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(parameter_type.at("entityId").string(), "parameter.rpc.mutation.value");
    const auto parameter_comment = service().handle(
        "source/setComment", object({{"symbolId", "parameter.rpc.mutation.value"}, {"comment", "Updated parameter"}}));
    EXPECT_EQ(parameter_comment.at("entityId").string(), "parameter.rpc.mutation.value");
    const auto parameter_rename = service().handle(
        "source/renameSymbol", object({{"symbolId", "parameter.rpc.mutation.value"}, {"newName", "inputValue"}}));
    EXPECT_EQ(parameter_rename.at("entityId").string(), "parameter.rpc.mutation.value");
    const auto return_type =
        service().handle("source/setSymbolType", object({{"symbolId", "type.rpc.mutation.signature"},
                                                         {"targetKind", "return-type"},
                                                         {"ownerTypeId", "type.rpc.mutation.signature"},
                                                         {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(return_type.at("entityId").string(), "type.rpc.mutation.signature");

    const auto refreshed = service().handle("source/refreshEntity", object({{"entityId", "type.rpc.mutation.struct"}}));
    EXPECT_EQ(refreshed.at("entityId").string(), "type.rpc.mutation.struct");
    const auto detail = service().handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}));
    EXPECT_EQ(detail.at("name").string(), "RpcMutationStruct");
    EXPECT_EQ(detail.at("comment").string(), "Mutation test comment");
    EXPECT_EQ(detail.at("fields").array().front().at("typeId").string(), "type.uint64");
    EXPECT_EQ(detail.at("fields").array().front().at("name").string(), "primary");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.signature"}}))
                  .at("functionSignature")
                  .at("returnTypeId")
                  .string(),
              "type.uint64");
}

/// Verifies real caller/callee artifacts keep root-relative includes and emit a compilable unknown-convention header.
TEST_F(BackendServiceIntegrationTest, GeneratedCallerAndCalleeHeadersOmitUnknownCallingConvention) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto caller_entry = fixture_function_entry("mutual_beta");
    const auto callee_entry = fixture_function_entry("mutual_alpha");
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("entry").string() == caller_entry;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end()) << "PDB-named caller is not projected";
    const auto source_tree = service().handle("source/tree", object({}));
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" &&
               candidate.at("entityId").string() == function->at("id").string();
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end()) << "generated caller source is missing";
    std::ifstream file(source_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(file) << "Unable to read generated caller source";
    const std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const auto caller_header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-header" &&
               candidate.at("entityId").string() == function->at("id").string();
    });
    ASSERT_NE(caller_header, source_tree.at("files").array().end()) << "generated caller header is missing";
    EXPECT_NE(source.find(std::format("#include \"{}\"", caller_header->at("relativePath").string())),
              std::string::npos)
        << source;
    EXPECT_EQ(source.find("../"), std::string::npos) << source;

    const auto callee = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("entry").string() == callee_entry;
    });
    ASSERT_NE(callee, snapshot.at("functions").array().end()) << "PDB-named callee is not projected";
    const auto callee_header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-header" &&
               candidate.at("entityId").string() == callee->at("id").string();
    });
    ASSERT_NE(callee_header, source_tree.at("files").array().end()) << "generated callee header is missing";
    EXPECT_NE(source.find(std::format("#include \"{}\"", callee_header->at("relativePath").string())),
              std::string::npos)
        << source;
    std::ifstream header_file(callee_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(header_file) << "Unable to read generated callee header";
    const std::string header((std::istreambuf_iterator<char>(header_file)), std::istreambuf_iterator<char>());
    EXPECT_NE(header.find(callee->at("name").string() + "("), std::string::npos) << header;
    EXPECT_EQ(header.find(" default "), std::string::npos) << header;
}

/// Verifies Edit Function and Create Tests are backend-owned, use this checkout's SDK, and preserve callback/global
/// behavior.
TEST_F(BackendServiceIntegrationTest, RuntimePatchArtifactRpcCreatesCallbackSourceAndSnapshotAdapter) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("update_entity");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto function_name = function.at("name").string();
    const auto function_test_directory = test_directory_for_function(function_id);
    const auto function_directory = function_test_directory.parent_path().parent_path();
    const auto build_directory = function_directory / "build";

    const auto selection = service().handle("runtimePatch/editFunction", object({{"functionId", function_id}}));
    const auto selection_status = selection.at("status").string();
    ASSERT_TRUE(selection_status == "implementation-required" || selection_status == "existing")
        << selection.stringify();
    EXPECT_FALSE(selection.at("createdSource").boolean());

    const auto edit = service().handle("runtimePatch/editFunction",
                                       object({{"functionId", function_id}, {"implementation", "replacement"}}));
    const auto edit_status = edit.at("status").string();
    ASSERT_TRUE(edit_status == "created" || edit_status == "existing") << edit.stringify();
    EXPECT_EQ(edit.at("createdSource").boolean(), edit_status == "created");
    const auto editable_path = std::filesystem::path{edit.at("sourcePath").string()};
    EXPECT_EQ(editable_path, build_directory / (function_name + ".cpp"));
    std::ifstream editable_file{editable_path, std::ios::binary};
    ASSERT_TRUE(editable_file) << editable_path.string();
    const std::string editable_source{std::istreambuf_iterator<char>{editable_file}, std::istreambuf_iterator<char>{}};
    EXPECT_NE(editable_source.find("(**(code **)*param_1)();"), std::string::npos) << editable_source;
    EXPECT_NE(editable_source.find("pcVar2 = (char *)(**(code **)(*param_1 + 8))(param_1);"), std::string::npos)
        << editable_source;
    EXPECT_EQ(editable_source.find("invoke_indirect_call"), std::string::npos) << editable_source;
    EXPECT_EQ(editable_source.find("recode_snapshot_call_args"), std::string::npos) << editable_source;
    // The fixture's PE export supplies a semantic name, so the transformed global write must keep that name instead
    // of falling back to an address label or a synthetic data-reference expression.
    EXPECT_NE(editable_source.find("engine_state = engine_state ^ (int4)*pcVar2;"), std::string::npos)
        << editable_source;
    EXPECT_EQ(editable_source.find("DAT_"), std::string::npos) << editable_source;

    const auto user_marker = std::string{"// preserved user edit"};
    {
        std::ofstream user_edit{editable_path, std::ios::binary | std::ios::app};
        ASSERT_TRUE(user_edit);
        user_edit << "\n" << user_marker << "\n";
    }
    const auto reused = service().handle("runtimePatch/editFunction",
                                         object({{"functionId", function_id}, {"implementation", "hook-only"}}));
    EXPECT_EQ(reused.at("status").string(), "existing") << reused.stringify();
    EXPECT_FALSE(reused.at("createdSource").boolean());
    {
        std::ifstream preserved_file{editable_path, std::ios::binary};
        ASSERT_TRUE(preserved_file);
        const std::string preserved{std::istreambuf_iterator<char>{preserved_file}, std::istreambuf_iterator<char>{}};
        EXPECT_NE(preserved.find(user_marker), std::string::npos);
    }

    const auto tests = service().handle("runtimePatch/createTests", object({{"functionId", function_id}}));
    ASSERT_TRUE(tests.at("adapterPath").is_string()) << tests.stringify();
    EXPECT_FALSE(tests.at("createdSource").boolean());
    EXPECT_TRUE(tests.at("createdAdapter").boolean() ||
                std::filesystem::is_regular_file(tests.at("adapterPath").string()))
        << tests.stringify();
    const auto adapter_path = std::filesystem::path{tests.at("adapterPath").string()};
    EXPECT_EQ(adapter_path, build_directory / "tests" / (function_name + "_snapshot_tests.cppm"));
    EXPECT_TRUE(std::filesystem::is_directory(build_directory / "tests" / "snapshots"));
    std::ifstream adapter_file{adapter_path, std::ios::binary};
    ASSERT_TRUE(adapter_file) << adapter_path.string();
    const std::string adapter{std::istreambuf_iterator<char>{adapter_file}, std::istreambuf_iterator<char>{}};
    EXPECT_NE(adapter.find("import recode.patch.snapshot_test_runtime;"), std::string::npos);
    EXPECT_NE(adapter.find("run_all_snapshots<&" + function_name + ">"), std::string::npos);

    // Rebuilding generated siblings must leave nested developer-owned sources and test adapters intact.
    static_cast<void>(service().handle("source/tree", object({})));
    EXPECT_TRUE(std::filesystem::is_regular_file(editable_path))
        << "Publishing generated siblings must preserve the editable function implementation.";
    EXPECT_TRUE(std::filesystem::is_regular_file(adapter_path))
        << "Publishing generated siblings must preserve the snapshot test adapter.";

    const auto expected_sdk = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "sdk" / "patch" / "VERSION";
    const auto copied_sdk = project_root_ / "recode" / "sdk" / "patch" / "VERSION";
    std::ifstream expected_version_file{expected_sdk, std::ios::binary};
    std::ifstream copied_version_file{copied_sdk, std::ios::binary};
    ASSERT_TRUE(expected_version_file) << expected_sdk.string();
    ASSERT_TRUE(copied_version_file) << copied_sdk.string();
    const std::string expected_version{std::istreambuf_iterator<char>{expected_version_file},
                                       std::istreambuf_iterator<char>{}};
    const std::string copied_version{std::istreambuf_iterator<char>{copied_version_file},
                                     std::istreambuf_iterator<char>{}};
    EXPECT_EQ(copied_version, expected_version);
}

/// Verifies the artifact service leaves a stable stage label when a missing SDK source stops first-use generation.
TEST_F(BackendServiceIntegrationTest, RuntimePatchArtifactFailureReportsSdkValidationStage) {
    const auto isolated_project = project_root_ / "runtime-patch-stage-diagnostic";
    std::error_code filesystem_error;
    std::filesystem::create_directories(isolated_project, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    const RuntimePatchFunctionSource function{
        .function_name = "stage_diagnostic_target",
        .function_stem = "FUN_FFEE0100",
        .canonical_header_relative_path = "functions/FUN_FFEE0100/FUN_FFEE0100.h",
        .canonical_source = "void stage_diagnostic_target() {}\n",
        .entry_address = 0x140001000ULL,
        .preferred_image_base = 0x140000000ULL,
        .module_name = "test.exe",
        .relative_entry = "4096",
        .prototype_fingerprint = "fnv1a64:stage-test",
        .return_type = "void",
    };
    std::string_view failure_stage{"not_started"};
    const auto missing_sdk = isolated_project / "sdk-source-does-not-exist";

    try {
        static_cast<void>(RuntimePatchArtifactService::edit_function(
            function, isolated_project, missing_sdk, RuntimePatchImplementation::replacement, &failure_stage));
        FAIL() << "Expected runtime-patch creation to reject a missing SDK source root";
    } catch (const RpcError& error) {
        EXPECT_EQ(error.code(), -32001);
        EXPECT_NE(std::string_view{error.what()}.find("Patch SDK"), std::string_view::npos) << error.what();
    }

    EXPECT_EQ(failure_stage, "validate_sdk_source");
}

/// Verifies Windows drive-letter casing does not make an in-project editable-source path appear to escape its root.
TEST_F(BackendServiceIntegrationTest, RuntimePatchArtifactAcceptsWindowsDriveLetterCaseDifference) {
#ifdef _WIN32
    auto project_root_text = project_root_.string();
    ASSERT_GT(project_root_text.size(), 2U);
    ASSERT_EQ(project_root_text[1], ':');
    // Force the alternate drive spelling so this case remains meaningful whichever form the fixture starts with.
    const auto drive_letter = project_root_text[0];
    project_root_text[0] = drive_letter >= 'a' && drive_letter <= 'z' ? static_cast<char>(drive_letter - ('a' - 'A'))
                                                                      : static_cast<char>(drive_letter + ('a' - 'A'));
    const auto case_variant_root = std::filesystem::path{project_root_text} / "runtime-patch-drive-case";
    const auto recode_root = case_variant_root / "recode";
    std::error_code filesystem_error;
    std::filesystem::create_directories(recode_root, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    const RuntimePatchFunctionSource function{
        .function_name = "drive_case_target",
        .function_stem = "FUN_FFEE0101",
        .canonical_header_relative_path = "functions/FUN_FFEE0101/FUN_FFEE0101.h",
        .entry_address = 0x140001001ULL,
        .preferred_image_base = 0x140000000ULL,
        .module_name = "test.exe",
        .relative_entry = "4097",
        .prototype_fingerprint = "fnv1a64:drive-case-test",
        .return_type = "void",
    };
    std::string_view stage{"not_started"};

    const auto result =
        RuntimePatchArtifactService::edit_function(function, case_variant_root, {}, std::nullopt, &stage);

    EXPECT_EQ(result.at("status").string(), "implementation-required");
    EXPECT_EQ(stage, "complete");
#else
    GTEST_SKIP() << "Drive-letter path comparison is Windows-specific.";
#endif
}

/// Verifies generated type and function headers share the recode-root include namespace.
TEST_F(BackendServiceIntegrationTest, GeneratedTypeDependenciesUseRootRelativePaths) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end()) << "entity pointer function is not projected";

    const auto structure = object({
        {"id", "type.rpc.rooted"},
        {"name", "RootedType"},
        {"kind", "struct"},
        {"size", std::int64_t{4}},
        {"alignment", std::int64_t{4}},
        {"fileId", "type-file.rpc.rooted"},
        {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.rooted.value"},
                                                      {"name", "value"},
                                                      {"typeId", "type.uint32"},
                                                      {"offset", std::int64_t{0}},
                                                      {"length", std::int64_t{4}},
                                                      {"ordinal", std::int64_t{0}}})}}},
    });
    static_cast<void>(
        service().handle("type/create", object({{"type", structure}, {"relativePath", "types/rpc-rooted.h"}})));
    static_cast<void>(
        service().handle("source/setSymbolType", object({{"symbolId", function->at("id").string() + ".parameter.0"},
                                                         {"targetKind", "parameter"},
                                                         {"ownerTypeId", function->at("id").string()},
                                                         {"newTypeId", "type.rpc.rooted"}})));

    const auto source_tree = service().handle("source/tree", object({}));
    const auto type_file = std::ranges::find_if(source_tree.at("files").array(), [](const auto& candidate) {
        return candidate.at("relativePath").string() == "types/rpc-rooted.h";
    });
    const auto function_header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-header" &&
               candidate.at("entityId").string() == function->at("id").string();
    });
    ASSERT_NE(type_file, source_tree.at("files").array().end()) << "generated custom type header is missing";
    ASSERT_NE(function_header, source_tree.at("files").array().end()) << "generated function header is missing";

    std::ifstream type_input(type_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(type_input) << "Unable to read generated custom type header";
    const std::string type_source((std::istreambuf_iterator<char>(type_input)), std::istreambuf_iterator<char>());
    EXPECT_NE(type_source.find("#include \"types/primitives.h\""), std::string::npos) << type_source;

    std::ifstream function_input(function_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(function_input) << "Unable to read generated function header";
    const std::string function_source((std::istreambuf_iterator<char>(function_input)),
                                      std::istreambuf_iterator<char>());
    EXPECT_NE(function_source.find("#include \"types/rpc-rooted.h\""), std::string::npos) << function_source;
    EXPECT_EQ(function_source.find("../"), std::string::npos) << function_source;
}

/// Verifies generated headers map parameter names for rename and type-change actions as well as importing primitive
/// aliases.
TEST_F(BackendServiceIntegrationTest, GeneratedFunctionHeadersImportUsedPrimitiveAliases) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end()) << "entity pointer function is not projected";
    static_cast<void>(service().handle("source/setSymbolType", object({{"symbolId", function_id + ".parameter.0"},
                                                                       {"targetKind", "parameter"},
                                                                       {"ownerTypeId", function_id},
                                                                       {"newTypeId", "type.int4"}})));

    const auto source_tree = service().handle("source/tree", object({}));
    const auto function_header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-header" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_header, source_tree.at("files").array().end()) << "generated function header is missing";
    const auto primitive_header = std::ranges::find_if(source_tree.at("files").array(), [](const auto& candidate) {
        return candidate.at("relativePath").string() == "types/primitives.h";
    });
    ASSERT_NE(primitive_header, source_tree.at("files").array().end()) << "generated primitives header is missing";

    std::ifstream file(function_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(file) << "Unable to read generated function header";
    std::string header((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    EXPECT_NE(header.find("#include \"types/primitives.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("int4 param_1"), std::string::npos) << header;

    const auto parameter_name = header.find("param_1");
    ASSERT_NE(parameter_name, std::string::npos) << header;
    const auto parameter_line = static_cast<std::int64_t>(
        std::count(header.begin(), header.begin() + static_cast<std::ptrdiff_t>(parameter_name), '\n'));
    const auto line_start = header.rfind('\n', parameter_name);
    const auto parameter_character =
        static_cast<std::int64_t>(parameter_name - (line_start == std::string::npos ? 0U : line_start + 1U));
    auto parameter_symbol =
        service().handle("source/resolveSymbol", object({{"documentPath", function_header->at("absolutePath")},
                                                         {"line", parameter_line},
                                                         {"character", parameter_character}}));
    ASSERT_FALSE(parameter_symbol.is_null()) << "Header parameter name did not resolve";
    EXPECT_EQ(parameter_symbol.at("entityType").string(), "parameter");
    EXPECT_EQ(parameter_symbol.at("entityId").string(), function_id + ".parameter.0");
    EXPECT_EQ(parameter_symbol.at("name").string(), "param_1");

    const auto renamed = service().handle(
        "source/renameSymbol", object({{"symbolId", parameter_symbol.at("entityId")}, {"newName", "decodedValue"}}));
    EXPECT_EQ(renamed.at("entityId").string(), function_id + ".parameter.0");

    std::ifstream renamed_file(function_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(renamed_file) << "Unable to read regenerated function header";
    std::string renamed_header((std::istreambuf_iterator<char>(renamed_file)), std::istreambuf_iterator<char>());
    renamed_file.close();
    EXPECT_NE(renamed_header.find("int4 decodedValue"), std::string::npos) << renamed_header;

    const auto renamed_name = renamed_header.find("decodedValue");
    ASSERT_NE(renamed_name, std::string::npos) << renamed_header;
    const auto renamed_line = static_cast<std::int64_t>(
        std::count(renamed_header.begin(), renamed_header.begin() + static_cast<std::ptrdiff_t>(renamed_name), '\n'));
    const auto renamed_line_start = renamed_header.rfind('\n', renamed_name);
    const auto renamed_character = static_cast<std::int64_t>(
        renamed_name - (renamed_line_start == std::string::npos ? 0U : renamed_line_start + 1U));
    parameter_symbol =
        service().handle("source/resolveSymbol", object({{"documentPath", function_header->at("absolutePath")},
                                                         {"line", renamed_line},
                                                         {"character", renamed_character}}));
    ASSERT_FALSE(parameter_symbol.is_null()) << "Renamed header parameter name did not resolve";
    EXPECT_EQ(parameter_symbol.at("entityId").string(), function_id + ".parameter.0");
    EXPECT_EQ(parameter_symbol.at("name").string(), "decodedValue");

    const auto retyped = service().handle("source/setSymbolType", object({{"symbolId", parameter_symbol.at("entityId")},
                                                                          {"targetKind", "parameter"},
                                                                          {"ownerTypeId", function_id},
                                                                          {"newTypeId", "type.int8"}}));
    EXPECT_EQ(retyped.at("entityId").string(), function_id + ".parameter.0");

    std::ifstream retyped_file(function_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(retyped_file) << "Unable to read regenerated function header after type change";
    const std::string retyped_header((std::istreambuf_iterator<char>(retyped_file)), std::istreambuf_iterator<char>());
    retyped_file.close();
    EXPECT_NE(retyped_header.find("int8 decodedValue"), std::string::npos) << retyped_header;

    // The RPC suite shares one project across scenarios, so restore its original parameter name and type.
    static_cast<void>(service().handle("source/setSymbolType", object({{"symbolId", function_id + ".parameter.0"},
                                                                       {"targetKind", "parameter"},
                                                                       {"ownerTypeId", function_id},
                                                                       {"newTypeId", "type.int4"}})));
    static_cast<void>(service().handle("source/renameSymbol",
                                       object({{"symbolId", function_id + ".parameter.0"}, {"newName", "param_1"}})));
}

/// Verifies the generated primitive header declares the variadic function type used by preserved indirect calls.
TEST_F(BackendServiceIntegrationTest, GeneratedPrimitiveHeaderDefinesDecompilerCodeFunctionType) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto source_tree = service().handle("source/tree", object({}));
    const auto primitive_header = std::ranges::find_if(source_tree.at("files").array(), [](const auto& candidate) {
        return candidate.at("relativePath").string() == "types/primitives.h";
    });
    ASSERT_NE(primitive_header, source_tree.at("files").array().end()) << "Generated primitive header is missing";

    std::ifstream file{primitive_header->at("absolutePath").string(), std::ios::binary};
    ASSERT_TRUE(file) << "Unable to read generated primitive header";
    const std::string source{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
    EXPECT_NE(source.find("using code = uint8(...);"), std::string::npos) << source;
    EXPECT_NE(source.find("using uint8 = std::uint64_t;"), std::string::npos) << source;
}

/// Verifies a complete edited prototype regenerates the function header and restores shared fixture state.
TEST_F(BackendServiceIntegrationTest, OrdinaryFunctionPrototypeCanBeReplacedAndRestored) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end());
    const auto original = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(original.find("prototype"), nullptr);

    const JsonValue::Array parameters{
        object({{"id", "first"},
                {"name", "param_1"},
                {"typeId", "type.uint32"},
                {"ordinal", std::int64_t{0}},
                {"comment", "Input value"}}),
        object({{"id", "second"}, {"name", "context"}, {"typeId", "type.uint32"}, {"ordinal", std::int64_t{1}}}),
        object({{"id", "third"}, {"name", "param_3"}, {"typeId", "type.uint32"}, {"ordinal", std::int64_t{2}}}),
    };
    const auto prototype = object({
        {"comment", "Combines the supplied values"},
        {"returnTypeId", "type.uint32"},
        {"returnTypeName", "uint32_t"},
        {"callingConvention", "cdecl"},
        {"compilerSpecId", "windows"},
        {"varargs", false},
        {"noReturn", false},
        {"inline", true},
        {"thisCall", false},
        {"parameters", JsonValue{parameters}},
    });
    /// Confirms an invalid duplicate name is rejected without first replacing the saved prototype.
    const JsonValue::Array duplicate_parameters{
        parameters[0],
        object({{"name", "param_1"}, {"typeId", "type.uint32"}, {"ordinal", std::int64_t{1}}}),
    };
    const auto duplicate_prototype = object({
        {"returnTypeId", "type.uint32"},
        {"callingConvention", "cdecl"},
        {"parameters", JsonValue{duplicate_parameters}},
    });
    expect_rpc_error(
        [&] {
            return service().handle("function/prototype/set",
                                    object({{"functionId", function_id}, {"prototype", duplicate_prototype}}));
        },
        -32602, "parameter names must be unique");
    const JsonValue::Array duplicate_id_parameters{
        parameters[0],
        object({{"id", "first"}, {"name", "another"}, {"typeId", "type.uint32"}}),
    };
    const auto duplicate_id_prototype = object({
        {"returnTypeId", "type.uint32"},
        {"callingConvention", "cdecl"},
        {"parameters", JsonValue{duplicate_id_parameters}},
    });
    expect_rpc_error(
        [&] {
            return service().handle("function/prototype/set",
                                    object({{"functionId", function_id}, {"prototype", duplicate_id_prototype}}));
        },
        -32602, "parameter IDs must be unique");
    const auto updated =
        service().handle("function/prototype/set", object({{"functionId", function_id}, {"prototype", prototype}}));
    EXPECT_EQ(updated.at("entityId").string(), function_id);
    EXPECT_TRUE(std::ranges::any_of(updated.at("changedFiles").array(),
                                    [](const auto& path) { return path.string().ends_with(".h"); }));

    const auto current = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(current.at("callingConvention").string(), "cdecl");
    EXPECT_EQ(current.at("parameterCount").integer(), 3);
    EXPECT_EQ(current.at("prototype").at("compilerSpecId").string(), "windows");
    EXPECT_EQ(current.at("prototype").at("comment").string(), "Combines the supplied values");
    EXPECT_TRUE(current.at("prototype").at("inline").boolean());
    ASSERT_EQ(current.at("prototype").at("parameters").array().size(), 3U);
    EXPECT_EQ(current.at("prototype").at("parameters").array()[2].at("name").string(), "param_3");
    EXPECT_EQ(current.at("prototype").at("parameters").array()[0].at("comment").string(), "Input value");
    EXPECT_EQ(current.at("prototype").at("parameters").array()[0].at("id").string(), "first");
    EXPECT_EQ(current.at("prototype").at("parameters").array()[1].at("id").string(), "second");
    EXPECT_EQ(current.at("prototype").at("parameters").array()[2].at("id").string(), "third");

    const auto source_tree = service().handle("source/tree", object({}));
    const auto header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-header" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(header, source_tree.at("files").array().end());
    std::ifstream generated_header(header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(generated_header);
    const std::string generated((std::istreambuf_iterator<char>(generated_header)), std::istreambuf_iterator<char>());
    generated_header.close();
    EXPECT_NE(generated.find("uint32_t param_3"), std::string::npos) << generated;
    EXPECT_NE(generated.find("// Function comment: Combines the supplied values"), std::string::npos) << generated;
    EXPECT_NE(generated.find("// Parameter comment (param_1): Input value"), std::string::npos) << generated;

    const auto implementation = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(implementation, source_tree.at("files").array().end());
    std::ifstream generated_source(implementation->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(generated_source);
    const std::string implementation_text((std::istreambuf_iterator<char>(generated_source)),
                                          std::istreambuf_iterator<char>());
    generated_source.close();
    EXPECT_NE(implementation_text.find("// Function comment: Combines the supplied values"), std::string::npos)
        << implementation_text;
    EXPECT_NE(implementation_text.find("// Parameter comment (param_1): Input value"), std::string::npos)
        << implementation_text;

    const auto header_map = service().handle("source/map", object({{"documentPath", header->at("absolutePath")}}));
    const auto parameter_comment = std::ranges::find_if(header_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.find("editTarget") != nullptr &&
               entry.at("editTarget").string() == "comment";
    });
    ASSERT_NE(parameter_comment, header_map.at("entries").array().end());
    const auto resolved_parameter_comment = service().handle(
        "source/resolveSymbol", object({{"documentPath", header->at("absolutePath")},
                                        {"line", parameter_comment->at("range").at("startLine")},
                                        {"character", parameter_comment->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_parameter_comment.is_null());
    EXPECT_EQ(resolved_parameter_comment.at("editTarget").string(), "comment");
    EXPECT_EQ(resolved_parameter_comment.at("comment").string(), "Input value");

    const auto implementation_map =
        service().handle("source/map", object({{"documentPath", implementation->at("absolutePath")}}));
    EXPECT_TRUE(std::ranges::any_of(implementation_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.find("editTarget") != nullptr &&
               entry.at("editTarget").string() == "comment";
    }));
    const auto parameter_comment_update = service().handle(
        "source/setComment", object({{"symbolId", parameter_comment->at("entityId")}, {"comment", "Updated input"}}));
    EXPECT_EQ(parameter_comment_update.at("entityId").string(), parameter_comment->at("entityId").string());

    const auto function_comment = std::ranges::find_if(header_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.find("editTarget") != nullptr &&
               entry.at("editTarget").string() == "comment";
    });
    ASSERT_NE(function_comment, header_map.at("entries").array().end());
    const auto function_comment_update = service().handle(
        "source/setComment", object({{"symbolId", function_comment->at("entityId")}, {"comment", "Updated function"}}));
    EXPECT_EQ(function_comment_update.at("entityId").string(), function_id);
    const auto edited = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(edited.at("prototype").at("comment").string(), "Updated function");
    EXPECT_EQ(edited.at("prototype").at("parameters").array()[0].at("comment").string(), "Updated input");

    /// Moves parameter rows while keeping each parameter's durable identity attached to its name and data.
    const JsonValue::Array reordered_parameters{parameters[1], parameters[0], parameters[2]};
    auto reordered_prototype = prototype;
    reordered_prototype.object()["parameters"] = JsonValue{reordered_parameters};
    static_cast<void>(service().handle("function/prototype/set",
                                       object({{"functionId", function_id}, {"prototype", reordered_prototype}})));
    const auto reordered = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(reordered.at("prototype").at("parameters").array().size(), 3U);
    EXPECT_EQ(reordered.at("prototype").at("parameters").array()[0].at("name").string(), "context");
    EXPECT_EQ(reordered.at("prototype").at("parameters").array()[0].at("id").string(), "second");
    EXPECT_EQ(reordered.at("prototype").at("parameters").array()[1].at("name").string(), "param_1");
    EXPECT_EQ(reordered.at("prototype").at("parameters").array()[1].at("id").string(), "first");

    const auto restored = service().handle(
        "function/prototype/set", object({{"functionId", function_id}, {"prototype", original.at("prototype")}}));
    EXPECT_EQ(restored.at("entityId").string(), function_id);
}

/// Verifies inferred native `undefinedN` parameters are returned as editable width-preserving project types.
TEST_F(BackendServiceIntegrationTest, FunctionGetRecoversUndefinedDecompilerParametersForEditing) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    std::optional<std::string> recovered_function_id;
    std::optional<std::string> recovered_placeholder;
    const std::regex undefined_parameter(R"(\b(undefined(?:1|2|4|8)?)\s+[A-Za-z_][A-Za-z0-9_]*\s*(?:,|\)))");
    /// Bounds fixture-wide native decompilation work while still sampling enough unanalyzed functions.
    constexpr std::size_t maximum_inspected_candidates = 48;
    std::size_t inspected_candidates = 0;
    std::string inspected_declarations;
    std::string inspected_summaries;
    std::size_t inspected_functions = 0;

    // Only inspect functions whose summary proves that analysis left the canonical signature unset.
    for (const auto& function : snapshot.at("functions").array()) {
        if (inspected_functions++ < 12)
            inspected_summaries += function.at("entry").string() +
                                   " convention=" + function.at("callingConvention").string() +
                                   " parameters=" + std::to_string(function.at("parameterCount").integer()) +
                                   " blocks=" + std::to_string(function.at("blockCount").integer()) + "\n";
        if (function.at("callingConvention").string() != "unknown" || function.at("parameterCount").integer() != 0)
            continue;
        if (inspected_candidates == maximum_inspected_candidates)
            break;
        ++inspected_candidates;
        const auto decompiled = service().handle("decompiler/get", object({{"functionId", function.at("id")}}));
        const auto source = decompiled.at("source").string();
        const auto body_start = source.find('{');
        const auto declaration = source.substr(0, body_start);
        if (inspected_candidates <= 8)
            inspected_declarations += function.at("entry").string() + ": " + declaration.substr(0, 180) + "\n";
        std::smatch match;
        if (std::regex_search(declaration, match, undefined_parameter)) {
            recovered_function_id = function.at("id").string();
            recovered_placeholder = match[1].str();
            break;
        }
    }

    ASSERT_TRUE(recovered_function_id.has_value()) << "The real fixture must contain an unanalyzed prototype with "
                                                      "an undefined-width parameter after inspecting "
                                                   << inspected_candidates << " candidates. First declarations:\n"
                                                   << inspected_declarations << "First function summaries:\n"
                                                   << inspected_summaries;
    const auto metadata = service().handle("function/get", object({{"functionId", *recovered_function_id}}));
    const auto recovered_source =
        service().handle("decompiler/get", object({{"functionId", *recovered_function_id}})).at("source").string();
    ASSERT_NE(metadata.find("prototype"), nullptr)
        << "The recovered prototype must be exposed to the editor. Metadata: " << metadata.stringify()
        << "\nNative declaration and body:\n" << recovered_source;
    const auto& parameters = metadata.at("prototype").at("parameters").array();
    ASSERT_FALSE(parameters.empty());
    const auto placeholder_type = service().handle("type/get", object({{"typeId", "type." + *recovered_placeholder}}));
    EXPECT_EQ(placeholder_type.at("kind").string(), "unknown");
    const auto suffix = recovered_placeholder->substr(std::string_view{"undefined"}.size());
    const auto placeholder_size = suffix.empty() ? 1LL : std::stoll(suffix);
    EXPECT_EQ(placeholder_type.at("size").integer(), placeholder_size);
    // The placeholder's stable ID must retain its spelling and storage width for subsequent user edits.
    EXPECT_TRUE(std::ranges::any_of(parameters, [&](const auto& parameter) {
        return parameter.at("displayType").string() == *recovered_placeholder &&
               parameter.at("typeId").string() == "type." + *recovered_placeholder;
    }));
    EXPECT_EQ(metadata.at("parameterCount").integer(), static_cast<std::int64_t>(parameters.size()));
}

/// Verifies custom structure-pointer headers are imported by the function header, not duplicated in its source.
TEST_F(BackendServiceIntegrationTest, DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("snapshot_damage");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end()) << "entity pointer function is not projected";
    const auto function_name = function->at("name").string();
    const auto source_tree = service().handle("source/tree", object({}));
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end()) << "damage source file is not generated";
    const auto source_path = std::filesystem::path(source_file->at("absolutePath").string());
    /// Reads the regenerated damage function for each mutation assertion.
    const auto read_source = [&source_path]() {
        std::ifstream file(source_path, std::ios::binary);
        if (!file)
            throw std::runtime_error("Unable to read generated entity source: " + source_path.string());
        std::ostringstream content;
        content << file.rdbuf();
        return content.str();
    };

    /// Extracts a parameter declaration from the generated prototype, throwing when its source mapping is
    /// malformed.
    const auto parameter_declaration = [&function_name](const std::string& source, std::string_view parameter_name) {
        const auto signature_start = source.find(function_name + "(");
        if (signature_start == std::string::npos)
            throw std::runtime_error("Generated entity source has no function signature");
        const auto open = source.find('(', signature_start);
        const auto close = source.find(')', open);
        const auto name = source.find(parameter_name, open + 1U);
        if (close == std::string::npos || name == std::string::npos || name >= close)
            throw std::runtime_error("Generated entity signature is missing parameter: " + std::string(parameter_name));
        const auto comma = source.rfind(',', name);
        auto begin = comma != std::string::npos && comma > open ? comma + 1U : open + 1U;
        while (begin < name && (source[begin] == ' ' || source[begin] == '\t'))
            ++begin;
        auto end = name;
        while (end > begin && (source[end - 1U] == ' ' || source[end - 1U] == '\t'))
            --end;
        return source.substr(begin, end - begin) + std::string(parameter_name);
    };

    const auto original_source = read_source();
    const auto original_param_1 = parameter_declaration(original_source, "param_1");
    const auto parameter_2_id = function_id + ".parameter.1";
    const auto first_parameter_2_type =
        service().handle("source/setSymbolType", object({{"symbolId", parameter_2_id},
                                                         {"targetKind", "parameter"},
                                                         {"ownerTypeId", function_id},
                                                         {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(first_parameter_2_type.at("entityId").string(), parameter_2_id);
    const auto first_typed_source = read_source();
    EXPECT_NE(first_typed_source.find("uint64_t param_2"), std::string::npos) << first_typed_source;
    EXPECT_EQ(parameter_declaration(first_typed_source, "param_1"), original_param_1) << first_typed_source;

    const auto second_parameter_2_type =
        service().handle("source/setSymbolType", object({{"symbolId", parameter_2_id},
                                                         {"targetKind", "parameter"},
                                                         {"ownerTypeId", function_id},
                                                         {"newTypeId", "type.uint32"}}));
    EXPECT_EQ(second_parameter_2_type.at("entityId").string(), parameter_2_id);
    const auto second_typed_source = read_source();
    EXPECT_NE(second_typed_source.find("uint32_t param_2"), std::string::npos) << second_typed_source;
    EXPECT_EQ(parameter_declaration(second_typed_source, "param_1"), original_param_1) << second_typed_source;

    const auto structure = object({
        {"id", "type.rpc.damage.ped"},
        {"name", "Ped"},
        {"kind", "struct"},
        {"size", std::int64_t{32}},
        {"alignment", std::int64_t{8}},
        {"fileId", "type-file.rpc.damage.ped"},
        {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.damage.ped.18"},
                                                      {"name", "field_0x18"},
                                                      {"typeId", "type.uint32"},
                                                      {"offset", std::int64_t{24}},
                                                      {"length", std::int64_t{4}},
                                                      {"ordinal", std::int64_t{0}}})}}},
    });
    static_cast<void>(
        service().handle("type/create", object({{"type", structure}, {"relativePath", "types/rpc-damage-ped.h"}})));
    static_cast<void>(
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.damage.ped.pointer"},
                                                                 {"name", "PedPtr"},
                                                                 {"kind", "pointer"},
                                                                 {"size", std::int64_t{8}},
                                                                 {"alignment", std::int64_t{8}},
                                                                 {"targetTypeId", "type.rpc.damage.ped"},
                                                                 {"fileId", "type-file.rpc.damage.ped.pointer"}})}})));

    const auto parameter_id = function_id + ".parameter.0";
    const auto assigned =
        service().handle("source/setSymbolType", object({{"symbolId", parameter_id},
                                                         {"targetKind", "parameter"},
                                                         {"ownerTypeId", function_id},
                                                         {"newTypeId", "type.rpc.damage.ped.pointer"}}));
    EXPECT_EQ(assigned.at("entityId").string(), parameter_id);
    const auto typed_source = read_source();
    EXPECT_NE(typed_source.find("field_0x18"), std::string::npos) << typed_source;
    EXPECT_NE(typed_source.find("uint32_t param_2"), std::string::npos) << typed_source;
    const std::string type_include = "#include \"types/rpc-damage-ped.h\"";
    const std::string primitives_include = "#include \"types/primitives.h\"";
    EXPECT_EQ(typed_source.find(type_include), std::string::npos) << typed_source;
    EXPECT_EQ(typed_source.find(primitives_include), std::string::npos) << typed_source;
    auto function_header_path = std::filesystem::path{source_file->at("relativePath").string()};
    function_header_path.replace_extension(".h");
    const auto function_header_include = std::format("#include \"{}\"", function_header_path.generic_string());
    EXPECT_NE(typed_source.find(function_header_include), std::string::npos) << typed_source;

    auto header_path = source_path;
    header_path.replace_extension(".h");
    std::ifstream header_file(header_path, std::ios::binary);
    ASSERT_TRUE(header_file) << "Unable to read generated damage header: " << header_path;
    std::ostringstream header_content;
    header_content << header_file.rdbuf();
    header_file.close();
    EXPECT_NE(header_content.str().find(type_include), std::string::npos) << header_content.str();
    EXPECT_NE(header_content.str().find(primitives_include), std::string::npos) << header_content.str();
    const auto type_path = std::filesystem::path(source_tree.at("rootPath").string()) / "types" / "rpc-damage-ped.h";
    std::ifstream type_file(type_path, std::ios::binary);
    ASSERT_TRUE(type_file) << "Unable to read generated custom type header: " << type_path;
    const std::string type_content((std::istreambuf_iterator<char>(type_file)), std::istreambuf_iterator<char>());
    EXPECT_NE(type_content.find(primitives_include), std::string::npos) << type_content;
    EXPECT_NE(type_content.find("uint32_t field_0x18;"), std::string::npos) << type_content;
    type_file.close();

    const auto function_map = service().handle("source/map", object({{"documentPath", source_path.string()}}));
    // Generated tokens preserve function identity plus return and parameter type owners in readonly files.
    const auto function_name_entry = std::ranges::find_if(function_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_name_entry, function_map.at("entries").array().end())
        << "generated function definition did not map its own name";
    const auto resolved_function = service().handle(
        "source/resolveSymbol", object({{"documentPath", source_path.string()},
                                        {"line", function_name_entry->at("range").at("startLine")},
                                        {"character", function_name_entry->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_function.is_null());
    EXPECT_EQ(resolved_function.at("entityType").string(), "function");
    EXPECT_EQ(resolved_function.at("entityId").string(), function_id);
    const auto return_type_entry = std::ranges::find_if(function_map.at("entries").array(), [&](const auto& entry) {
        return entry.find("ownerTypeId") != nullptr && entry.at("ownerTypeId").string() == function_id &&
               entry.find("fieldId") == nullptr && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(return_type_entry, function_map.at("entries").array().end())
        << "generated function source did not map its return type";
    const auto resolved_return_type = service().handle(
        "source/resolveSymbol", object({{"documentPath", source_path.string()},
                                        {"line", return_type_entry->at("range").at("startLine")},
                                        {"character", return_type_entry->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_return_type.is_null());
    EXPECT_EQ(resolved_return_type.at("editTarget").string(), "type");
    EXPECT_EQ(resolved_return_type.at("ownerTypeId").string(), function_id);
    const auto parameter_type_entry = std::ranges::find_if(function_map.at("entries").array(), [&](const auto& entry) {
        return entry.find("fieldId") != nullptr && entry.at("fieldId").string() == parameter_2_id &&
               entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(parameter_type_entry, function_map.at("entries").array().end())
        << "generated function source did not map its parameter type";
    EXPECT_EQ(parameter_type_entry->at("typeId").string(), "type.uint32");

    const auto header_map = service().handle("source/map", object({{"documentPath", header_path.string()}}));
    EXPECT_TRUE(std::ranges::any_of(header_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id;
    }));
    EXPECT_TRUE(std::ranges::any_of(header_map.at("entries").array(), [&](const auto& entry) {
        return entry.find("ownerTypeId") != nullptr && entry.at("ownerTypeId").string() == function_id &&
               entry.at("editTarget").string() == "type";
    }));
    const auto return_type_assigned = service().handle("source/setSymbolType", object({{"symbolId", function_id},
                                                                                       {"targetKind", "return-type"},
                                                                                       {"ownerTypeId", function_id},
                                                                                       {"newTypeId", "type.uint32"}}));
    EXPECT_EQ(return_type_assigned.at("entityId").string(), function_id);
    // The imported executable may expose either a named or unknown calling convention for this function.
    const auto expected_typed_signature = std::format("uint32_t {}(", function_name);
    EXPECT_NE(read_source().find(expected_typed_signature), std::string::npos) << read_source();
    std::ifstream changed_header_file(header_path, std::ios::binary);
    ASSERT_TRUE(changed_header_file) << "Unable to read generated damage header: " << header_path;
    const std::string changed_header((std::istreambuf_iterator<char>(changed_header_file)),
                                     std::istreambuf_iterator<char>());
    changed_header_file.close();
    EXPECT_NE(changed_header.find(expected_typed_signature), std::string::npos) << changed_header;

    const auto updated_function_map = service().handle("source/map", object({{"documentPath", source_path.string()}}));
    const auto field_entry = std::ranges::find_if(updated_function_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "field" && entry.at("entityId").string() == "field.rpc.damage.ped.18";
    });
    ASSERT_NE(field_entry, updated_function_map.at("entries").array().end())
        << "generated function source did not map its structure field occurrence";
    const auto field_symbol = service().handle("source/resolveSymbol",
                                               object({{"documentPath", source_path.string()},
                                                       {"line", field_entry->at("range").at("startLine")},
                                                       {"character", field_entry->at("range").at("startCharacter")}}));
    ASSERT_FALSE(field_symbol.is_null());
    EXPECT_EQ(field_symbol.at("entityType").string(), "field");
    EXPECT_EQ(field_symbol.at("fieldId").string(), "field.rpc.damage.ped.18");

    const auto renamed = service().handle("source/renameSymbol",
                                          object({{"symbolId", "field.rpc.damage.ped.18"}, {"newName", "index"}}));
    EXPECT_EQ(renamed.at("entityId").string(), "field.rpc.damage.ped.18");
    const auto renamed_source = read_source();
    EXPECT_NE(renamed_source.find("index"), std::string::npos) << renamed_source;
    EXPECT_EQ(renamed_source.find("field_0x18"), std::string::npos) << renamed_source;
    EXPECT_NE(renamed_source.find("uint32_t param_2"), std::string::npos) << renamed_source;
}

/// Verifies the default packet-control bitfield seed maps through RPC onto the fixture mutator and renders named
/// accesses.
TEST_F(BackendServiceIntegrationTest, BitFieldPointerTypeRendersFixtureReadsAndWrites) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto workspace = service().handle("workspace/load", object({}));
    const auto function = std::ranges::find_if(workspace.at("functions").array(), [](const auto& candidate) {
        return candidate.at("name").string() == "update_packet_control_flags";
    });
    ASSERT_NE(function, workspace.at("functions").array().end())
        << "The compiled PE is missing its packet-control bitfield mutator";
    const auto function_id = function->at("id").string();
    const auto source_tree = wait_for_generated_source_tree();
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end())
        << "The packet-control mutator source file is not generated";
    const auto source_path = std::filesystem::path(source_file->at("absolutePath").string());
    /// Reads the fixture function's regenerated C++ after its RPC prototype changes.
    const auto read_source = [&source_path]() {
        std::ifstream file(source_path, std::ios::binary);
        if (!file)
            throw std::runtime_error("Unable to read generated bitfield mutator source: " + source_path.string());
        std::ostringstream content;
        content << file.rdbuf();
        return content.str();
    };

    /// Confirms that the fresh-project seed preserves the fixture's exact storage and bit ranges over the RPC DTO.
    const auto seeded_type = service().handle("type/get", object({{"typeId", "type.packet_control_flags"}}));
    ASSERT_EQ(seeded_type.at("name").string(), "PacketControlFlags");
    ASSERT_EQ(seeded_type.at("fields").array().size(), 4U);
    for (const auto [index, bit_offset, bit_size] :
         {std::tuple<std::size_t, std::int64_t, std::int64_t>{0U, 0, 1}, {1U, 1, 3}, {2U, 4, 4}, {3U, 8, 8}}) {
        EXPECT_EQ(seeded_type.at("fields").array()[index].at("bitOffset").integer(), bit_offset);
        EXPECT_EQ(seeded_type.at("fields").array()[index].at("bitSize").integer(), bit_size);
    }
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.bitfield.packet-control-pointer"},
                                                {"name", "PacketControlFlagsPtr"},
                                                {"kind", "pointer"},
                                                {"size", std::int64_t{8}},
                                                {"alignment", std::int64_t{8}},
                                                {"targetTypeId", "type.packet_control_flags"},
                                                {"fileId", "type-file.test_analyzers_integration"}})}})));
    const JsonValue::Array parameters{
        object({{"id", "flags"},
                {"name", "flags"},
                {"typeId", "type.rpc.bitfield.packet-control-pointer"},
                {"ordinal", std::int64_t{0}}}),
        object({{"id", "mode"}, {"name", "mode"}, {"typeId", "type.uint4"}, {"ordinal", std::int64_t{1}}}),
        object(
            {{"id", "retry-count"}, {"name", "retry_count"}, {"typeId", "type.uint4"}, {"ordinal", std::int64_t{2}}}),
    };
    const auto assigned = service().handle("function/prototype/set",
                                           object({{"functionId", function_id},
                                                   {"prototype", object({{"returnTypeId", "type.uint4"},
                                                                         {"callingConvention", "unknown"},
                                                                         {"compilerSpecId", "windows"},
                                                                         {"varargs", false},
                                                                         {"noReturn", false},
                                                                         {"inline", false},
                                                                         {"thisCall", false},
                                                                         {"parameters", JsonValue{parameters}}})}}));
    EXPECT_EQ(assigned.at("entityId").string(), function_id);

    const auto decompiled_source = read_source();
    for (const auto field_name : {"flags->enabled", "flags->mode", "flags->retry_count", "flags->payload_class"})
        EXPECT_NE(decompiled_source.find(field_name), std::string::npos) << decompiled_source;
    EXPECT_EQ(decompiled_source.find("flags.payload_class"), std::string::npos) << decompiled_source;
    const auto type_path =
        std::filesystem::path(source_tree.at("rootPath").string()) / "types" / "test_analyzers_integration.h";
    std::ifstream type_file(type_path, std::ios::binary);
    ASSERT_TRUE(type_file) << "Unable to read generated bitfield type header: " << type_path;
    const std::string type_header((std::istreambuf_iterator<char>(type_file)), std::istreambuf_iterator<char>());
    EXPECT_NE(type_header.find("uint4 enabled : 1;"), std::string::npos) << type_header;
    EXPECT_NE(type_header.find("uint4 mode : 3;"), std::string::npos) << type_header;
    EXPECT_NE(type_header.find("uint4 retry_count : 4;"), std::string::npos) << type_header;
    EXPECT_NE(type_header.find("uint4 payload_class : 8;"), std::string::npos) << type_header;
}

/// Verifies the real analyzer fixture structures are available in their own generated header and can type a function
/// parameter through runtime RPC.
TEST_F(BackendServiceIntegrationTest, AnalyzerFixtureStructuresAreSeededAndAssignable) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    /// Reads the durable marker to ensure the test-only opt-in survives later folder activation.
    /// @return Complete marker text for the currently open fixture project.
    const auto read_project_marker = [] {
        std::ifstream marker(project_root_ / ".recode" / "project.json", std::ios::binary);
        if (!marker)
            throw std::runtime_error("Unable to read the explicit analyzer fixture project marker");
        return std::string{std::istreambuf_iterator<char>(marker), std::istreambuf_iterator<char>()};
    };
    EXPECT_NE(read_project_marker().find("\"fixtureProfile\":\"test-analyzers-integration\""),
              std::string::npos);

    const auto type_files = service().handle("type/file/list", object({}));
    const auto integration_file = std::ranges::find_if(type_files.array(), [](const auto& candidate) {
        return candidate.at("relativePath").string() == "types/test_analyzers_integration.h";
    });
    ASSERT_NE(integration_file, type_files.array().end())
        << "The analyzer fixture type header was not bound to the project";
    EXPECT_TRUE(std::ranges::any_of(integration_file->at("typeIds").array(), [](const auto& type_id) {
        return type_id.string() == "type.packet_control_flags";
    }));

    /// Checks a seeded type's source name, ABI size/alignment, and ordered byte offsets through the RPC descriptor.
    const auto verify_type = [&](std::string_view type_id, std::string_view name, std::int64_t size,
                                 std::int64_t alignment, std::initializer_list<std::int64_t> expected_offsets) {
        const auto detail = service().handle("type/get", object({{"typeId", std::string{type_id}}}));
        EXPECT_EQ(detail.at("name").string(), name);
        EXPECT_EQ(detail.at("size").integer(), size);
        EXPECT_EQ(detail.at("alignment").integer(), alignment);
        ASSERT_EQ(detail.at("fields").array().size(), expected_offsets.size());
        auto expected_offset = expected_offsets.begin();
        for (const auto& field : detail.at("fields").array()) {
            EXPECT_EQ(field.at("offset").integer(), *expected_offset);
            ++expected_offset;
        }
    };
    verify_type("type.integration.engine_config", "EngineConfig", 32, 8, {0, 8, 16, 24});
    verify_type("type.integration.calculator", "Calculator", 1, 1, {});
    verify_type("type.integration.entity", "Entity", 24, 8, {0, 8, 16});
    verify_type("type.integration.vehicle", "Vehicle", 32, 8, {0, 8, 16, 24});
    verify_type("type.integration.ped", "Ped", 32, 8, {0, 8, 16, 24});
    verify_type("type.integration.player", "EnginePlayer", 32, 8, {0, 8, 16, 24, 28});
    verify_type("type.integration.asset", "Asset", 16, 8, {0, 8});
    verify_type("type.integration.texture_asset", "TextureAsset", 24, 8, {0, 8, 16, 20});
    verify_type("type.integration.script_asset", "ScriptAsset", 24, 8, {0, 8, 16});

    const auto entity_pointer = service().handle("type/get", object({{"typeId", "type.integration.entity_pointer"}}));
    EXPECT_EQ(entity_pointer.at("kind").string(), "pointer");
    EXPECT_EQ(entity_pointer.at("targetTypeId").string(), "type.integration.entity");

    const auto source_tree = wait_for_generated_source_tree();
    const auto source_root = std::filesystem::path(source_tree.at("rootPath").string());
    /// Reads one generated header and returns its complete text so both moved and retained files can be checked.
    const auto read_generated_header = [](const std::filesystem::path& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file)
            throw std::runtime_error("Unable to read generated type header: " + path.string());
        return std::string{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    };
    const auto integration_header = read_generated_header(source_root / "types" / "test_analyzers_integration.h");
    for (const auto type_id :
         {"type.integration.engine_config", "type.integration.calculator", "type.integration.entity",
          "type.integration.vehicle", "type.integration.ped", "type.integration.player", "type.integration.asset",
          "type.integration.texture_asset", "type.integration.script_asset", "type.packet_control_flags"})
        EXPECT_NE(integration_header.find("// <recode-type id=\"" + std::string{type_id} + "\">"), std::string::npos)
            << integration_header;
    const auto player_header = read_generated_header(source_root / "types" / "player.h");
    EXPECT_NE(player_header.find("// <recode-type id=\"type.player\">"), std::string::npos) << player_header;
    EXPECT_EQ(player_header.find("PacketControlFlags"), std::string::npos) << player_header;

    const auto workspace = service().handle("workspace/load", object({}));
    const auto function = std::ranges::find_if(workspace.at("functions").array(), [](const auto& candidate) {
        return candidate.at("name").string() == "update_entity_pointer";
    });
    ASSERT_NE(function, workspace.at("functions").array().end())
        << "The compiled PE is missing its entity pointer fixture function";
    const auto function_id = function->at("id").string();
    const JsonValue::Array parameters{
        object({{"id", "entity"},
                {"name", "entity"},
                {"typeId", "type.integration.entity_pointer"},
                {"ordinal", std::int64_t{0}}}),
        object({{"id", "tick"}, {"name", "tick"}, {"typeId", "type.int4"}, {"ordinal", std::int64_t{1}}}),
    };
    const auto assigned = service().handle("function/prototype/set",
                                           object({{"functionId", function_id},
                                                   {"prototype", object({{"returnTypeId", "type.int4"},
                                                                         {"callingConvention", "unknown"},
                                                                         {"compilerSpecId", "windows"},
                                                                         {"varargs", false},
                                                                         {"noReturn", false},
                                                                         {"inline", false},
                                                                         {"thisCall", false},
                                                                         {"parameters", JsonValue{parameters}}})}}));
    EXPECT_EQ(assigned.at("entityId").string(), function_id);

    const auto updated_tree = service().handle("source/tree", object({}));
    const auto function_header = std::ranges::find_if(updated_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-header" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_header, updated_tree.at("files").array().end())
        << "The entity pointer function header was not regenerated";
    const auto function_source = read_generated_header(function_header->at("absolutePath").string());
    EXPECT_NE(function_source.find("#include \"types/test_analyzers_integration.h\""), std::string::npos)
        << function_source;
    EXPECT_NE(function_source.find("Entity* entity"), std::string::npos) << function_source;
}

/// Verifies bounded empty-query pages, category totals, keyset continuation, and immutable deletion errors.
TEST_F(BackendServiceIntegrationTest, GlobalSearchReturnsStableEntityCategories) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto listing_entry = first_instruction_entry();
    const auto listing_entry_id = listing_entry.at("id").string();
    const auto listing_address = listing_entry.at("address").string();
    const auto import_search = service().handle(
        "search/global", object({{"query", "GetTickCount"}, {"filter", "functions"}, {"requestId", "rpc-import"}}));
    EXPECT_EQ(import_search.at("requestId").string(), "rpc-import");
    ASSERT_FALSE(import_search.at("results").array().empty());
    EXPECT_EQ(import_search.at("results").array().front().at("category").string(), "import");
    EXPECT_EQ(import_search.at("results").array().front().at("navigation").at("kind").string(), "listing");

    const auto type_search = service().handle(
        "search/global", object({{"query", "Player"}, {"filter", "types"}, {"requestId", "rpc-type"}}));
    ASSERT_FALSE(type_search.at("results").array().empty());
    EXPECT_TRUE(std::ranges::any_of(type_search.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "types" && result.at("category").string() == "struct" &&
               result.at("name").string() == "Player";
    }));
    const auto& player_result = *std::ranges::find_if(type_search.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "types" && result.at("name").string() == "Player";
    });
    EXPECT_GT(player_result.at("navigation").at("line").integer(), 0);

    const auto field_search = service().handle(
        "search/global", object({{"query", "health"}, {"filter", "fields"}, {"requestId", "rpc-field"}}));
    ASSERT_FALSE(field_search.at("results").array().empty());
    EXPECT_EQ(field_search.at("results").array().front().at("category").string(), "field");
    // The latest analyzer-promoted `health` field belongs to EnginePlayer, so category ordering must retain its owner.
    EXPECT_EQ(field_search.at("results").array().front().at("parentName").string(), "EnginePlayer");
    EXPECT_EQ(field_search.at("results").array().front().at("navigation").at("kind").string(), "source");
    EXPECT_GT(field_search.at("results").array().front().at("navigation").at("line").integer(), 0);

    const auto bookmark = service().handle("listing/bookmark/create", object({{"entryId", listing_entry_id},
                                                                              {"address", listing_address},
                                                                              {"color", "blue"},
                                                                              {"comment", "Recent marker"}}));
    const auto breakpoint =
        service().handle("listing/breakpoint/set",
                         object({{"entryId", listing_entry_id}, {"address", listing_address}, {"enabled", true}}));
    // This persisted marker maps into later debuggee launches, so scope its cleanup to prevent order-dependent stops.
    ListingBreakpointCleanup breakpoint_cleanup{service(), listing_entry_id, listing_address};
    const auto defaults =
        service().handle("search/global", object({{"query", "   "}, {"filter", "all"}, {"requestId", "rpc-empty"}}));
    EXPECT_EQ(defaults.at("requestId").string(), "rpc-empty");
    const auto& default_results = defaults.at("results").array();
    ASSERT_FALSE(default_results.empty());
    std::set<std::string> result_kinds;
    std::map<std::string, std::size_t> default_group_counts;
    for (const auto& result : default_results) {
        result_kinds.insert(result.at("kind").string());
        ++default_group_counts[result.at("kind").string()];
        EXPECT_GE(result.at("lastModified").integer(), 0);
    }
    for (const auto& [group, count] : default_group_counts) {
        static_cast<void>(group);
        EXPECT_LE(count, 5U);
    }
    std::int64_t counted_results{};
    for (const auto& [group, count] : defaults.at("categoryCounts").object()) {
        static_cast<void>(group);
        counted_results += count.integer();
    }
    EXPECT_EQ(defaults.at("totalCount").integer(), counted_results);
    EXPECT_TRUE(result_kinds.contains("functions"));
    EXPECT_TRUE(result_kinds.contains("types"));
    EXPECT_TRUE(result_kinds.contains("fields"));
    EXPECT_TRUE(result_kinds.contains("bookmarks"));
    EXPECT_TRUE(result_kinds.contains("breakpoints"));
    EXPECT_EQ(default_results.front().at("id").string(), breakpoint.at("id").string());
    for (std::size_t index = 1; index < default_results.size(); ++index)
        EXPECT_GE(default_results[index - 1].at("lastModified").integer(),
                  default_results[index].at("lastModified").integer());
    EXPECT_GT(bookmark.at("lastModified").integer(), 0);

    const auto first_function_page = service().handle("search/global", object({{"query", ""},
                                                                               {"filter", "all"},
                                                                               {"categoryFilter", "all"},
                                                                               {"pageCategory", "functions"},
                                                                               {"limit", std::int64_t{2}},
                                                                               {"requestId", "rpc-page-1"}}));
    ASSERT_EQ(first_function_page.at("results").array().size(), 2U);
    EXPECT_GT(first_function_page.at("categoryCounts").at("functions").integer(), 2);
    const auto& first_page_results = first_function_page.at("results").array();
    const auto& page_cursor = first_page_results.back();
    const auto second_function_page = service().handle(
        "search/global",
        object({{"query", ""},
                {"filter", "all"},
                {"categoryFilter", "all"},
                {"pageCategory", "functions"},
                {"cursor", object({{"lastModified", page_cursor.at("lastModified")}, {"id", page_cursor.at("id")}})},
                {"limit", std::int64_t{2}},
                {"requestId", "rpc-page-2"}}));
    const auto& second_page_results = second_function_page.at("results").array();
    ASSERT_EQ(second_page_results.size(), 2U);
    EXPECT_EQ(second_function_page.at("categoryCounts").at("functions").integer(),
              first_function_page.at("categoryCounts").at("functions").integer());
    EXPECT_NE(second_page_results.front().at("id").string(), page_cursor.at("id").string());
    const auto next_timestamp = second_page_results.front().at("lastModified").integer();
    const auto cursor_timestamp = page_cursor.at("lastModified").integer();
    EXPECT_TRUE(next_timestamp < cursor_timestamp ||
                (next_timestamp == cursor_timestamp &&
                 second_page_results.front().at("id").string() > page_cursor.at("id").string()));
    expect_rpc_error(
        [&] {
            return service().handle(
                "search/global",
                object(
                    {{"query", ""}, {"filter", "all"}, {"limit", std::int64_t{31}}, {"requestId", "rpc-page-limit"}}));
        },
        -32602, "Search page limit must be between 1 and 30");
    expect_rpc_error(
        [&] {
            return service().handle("search/global",
                                    object({{"query", "Player"}, {"filter", "invalid"}, {"requestId", "rpc-invalid"}}));
        },
        -32602, "Unsupported search filter");
    expect_rpc_error(
        [&] { return service().handle("search/delete", object({{"id", "type.player"}, {"kind", "types"}})); }, -32001,
        "cannot be deleted");
}

/// Verifies framed dispatch, request correlation, and source-change notification publication for real mutations.
TEST_F(BackendServiceIntegrationTest, FramedServerCorrelatesMutationAndNotification) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto type_id = "type.rpc.framed";
    const auto request_body = object({{"jsonrpc", "2.0"},
                                      {"id", std::int64_t{71}},
                                      {"method", "type/create"},
                                      {"params", object({{"type", object({{"id", type_id},
                                                                          {"name", "RpcFramed"},
                                                                          {"kind", "struct"},
                                                                          {"size", std::int64_t{1}},
                                                                          {"alignment", std::int64_t{1}}})},
                                                         {"relativePath", "types/rpc-framed.h"}})}});
    const auto body = request_body.stringify();
    std::ostringstream framed;
    framed << "Content-Length: " << body.size() << "\r\n\r\n" << body;
    std::istringstream input{framed.str()};
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    Server server{transport,
                  [&](std::string_view method, const JsonValue& params) { return service().handle(method, params); }};
    server.set_write_completed_hook([&](std::string_view method, const JsonValue& result) {
        if (method == "type/create")
            server.notify("source/changed", object({{"changedFiles", result.at("changedFiles")},
                                                    {"removedFiles", result.at("removedFiles")},
                                                    {"invalidatedFiles", result.at("invalidatedFiles")},
                                                    {"sourceVersion", result.at("sourceVersion")}}));
    });
    EXPECT_EQ(server.run(), 0);
    const auto output_text = output.str();
    EXPECT_TRUE(output_text.starts_with("Content-Length: "));
    EXPECT_NE(output_text.find("\"id\":71"), std::string::npos);
    EXPECT_NE(output_text.find("\"method\":\"source/changed\""), std::string::npos);
    EXPECT_TRUE(diagnostics.str().empty());
}

/// Verifies the production backend executable, exact frame lengths, response IDs, and stderr/stdout separation.
TEST_F(BackendServiceIntegrationTest, ProductionBackendFramesRequests) {
    const auto process_root = project_root_ / "rpc-process-project";
    const auto input_path = process_root / "rpc-process-input.txt";
    const auto output_path = process_root / "rpc-process-output.txt";
    const auto diagnostics_path = process_root / "rpc-process-diagnostics.txt";
    std::error_code error;
    std::filesystem::remove_all(process_root, error);
    std::filesystem::create_directories(process_root, error);
    ASSERT_FALSE(error) << "Unable to create process project root: " << error.message();
    std::filesystem::remove(input_path, error);
    std::filesystem::remove(output_path, error);
    std::filesystem::remove(diagnostics_path, error);

    std::ostringstream input;
    const auto append_request = [&](std::int64_t id, std::string_view method, JsonValue params) {
        const auto body =
            object({{"jsonrpc", "2.0"}, {"id", id}, {"method", std::string(method)}, {"params", std::move(params)}})
                .stringify();
        input << "Content-Length: " << body.size() << "\r\n\r\n" << body;
    };
    // ProductionBackend dispatches frames concurrently, so pipelined requests must not depend on order.
    append_request(1, "workspace/load", object({}));
    append_request(2, "analysis/catalog", object({}));
    append_request(3, "missing/method", object({}));
    {
        std::ofstream input_file(input_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(input_file) << "Unable to create process input: " << input_path;
        input_file << input.str();
    }
    const auto process_command = shell_path(std::filesystem::path(RECODE_RUNTIME_RPC_BACKEND_PATH)) + " < " +
                                 shell_path(input_path) + " > " + shell_path(output_path) + " 2> " +
                                 shell_path(diagnostics_path);
    const auto command = "cmd.exe /d /s /c " + shell_path(process_command);
    ASSERT_EQ(std::system(command.c_str()), 0) << "Process command: " << command;
    std::ifstream output_file(output_path, std::ios::binary);
    ASSERT_TRUE(output_file) << "Unable to read process output: " << output_path;
    std::ostringstream output;
    output << output_file.rdbuf();
    std::ifstream diagnostics_file(diagnostics_path, std::ios::binary);
    ASSERT_TRUE(diagnostics_file) << "Unable to read process diagnostics: " << diagnostics_path;
    std::ostringstream diagnostics;
    diagnostics << diagnostics_file.rdbuf();
    const auto messages = parse_framed_output(output.str());
    ASSERT_GE(messages.size(), 3U);
    const auto response_for = [&](std::int64_t id) {
        return std::ranges::find_if(messages, [&](const auto& message) {
            const auto message_id = message.find("id");
            return message_id != nullptr && message_id->integer() == id;
        });
    };
    const auto workspace_response = response_for(1);
    const auto catalog_response = response_for(2);
    const auto error_response = response_for(3);
    ASSERT_NE(workspace_response, messages.end());
    ASSERT_NE(catalog_response, messages.end());
    ASSERT_NE(error_response, messages.end());
    ASSERT_TRUE(workspace_response->find("result") != nullptr) << workspace_response->stringify();
    EXPECT_TRUE(workspace_response->at("result").is_object());
    EXPECT_EQ(workspace_response->at("result").at("image").at("imageId").string(), "no-image");
    ASSERT_TRUE(catalog_response->find("result") != nullptr) << catalog_response->stringify();
    ASSERT_TRUE(catalog_response->at("result").is_array());
    EXPECT_GE(catalog_response->at("result").array().size(), 2U);
    ASSERT_TRUE(error_response->find("error") != nullptr) << error_response->stringify();
    EXPECT_TRUE(error_response->at("error").is_object());
    EXPECT_EQ(error_response->at("error").at("code").integer(), -32601);
    const auto diagnostic_text = diagnostics.str();
    // Telemetry owns bounded stderr summaries during process shutdown; RPC diagnostics and frames must stay separate.
    EXPECT_EQ(diagnostic_text.find("[backend]"), std::string::npos) << diagnostic_text;
    EXPECT_EQ(diagnostic_text.find("Content-Length:"), std::string::npos) << diagnostic_text;
    EXPECT_EQ(diagnostic_text.find("\"jsonrpc\""), std::string::npos) << diagnostic_text;
    std::istringstream diagnostic_lines{diagnostic_text};
    std::string diagnostic_line;
    while (std::getline(diagnostic_lines, diagnostic_line)) {
        EXPECT_TRUE(diagnostic_line.starts_with("ReCode telemetry provider phase=") ||
                    diagnostic_line.starts_with("OpenTelemetry SDK warning/error "))
            << diagnostic_line;
    }
    output_file.close();
    diagnostics_file.close();

    std::filesystem::remove(input_path, error);
    std::filesystem::remove(output_path, error);
    std::filesystem::remove(diagnostics_path, error);
    std::filesystem::remove_all(process_root, error);
    ASSERT_FALSE(error) << "Unable to clean production process fixture: " << error.message();
}

/// Verifies the runtime-patch debuggee returns its untouched baseline value before any library is injected.
TEST_F(BackendServiceIntegrationTest, RuntimePatchDebuggeeReturnsBaselineValue) {
#if !defined(_WIN32)
    GTEST_SKIP() << "The runtime-patch process fixture requires Windows";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    ScopedRuntimePatchProcess process;
    std::wstring command_line = L"\"" + executable.native() + L"\"";
    std::vector<wchar_t> mutable_command(command_line.begin(), command_line.end());
    mutable_command.push_back(L'\0');
    ASSERT_NE(CreateProcessW(executable.c_str(), mutable_command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                             &startup, process.put()),
              FALSE)
        << "CreateProcessW failed with Win32 error " << GetLastError();
    ASSERT_EQ(WaitForSingleObject(process.get().hProcess, 10'000U), WAIT_OBJECT_0);

    DWORD exit_code{};
    ASSERT_NE(GetExitCodeProcess(process.get().hProcess, &exit_code), FALSE)
        << "GetExitCodeProcess failed with Win32 error " << GetLastError();
    EXPECT_EQ(exit_code, 10U);
#endif
}

/// Verifies launched-process stdout reaches clients through the typed debugger RPC event contract.
TEST_F(BackendServiceIntegrationTest, DebuggerForwardsLaunchedProcessStdoutThroughSessionEvents) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Launched-process output capture requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_RPC_DEBUGGER_FIXTURE_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched = backend.handle(
        "debug/launch", object({{"program", executable.string()}, {"operationTimeoutMs", std::int64_t{10'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);

    const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(continued.at("running").boolean()) << continued.stringify();
    const auto output =
        wait_for_debuggee_output(backend, session_id, "stdout", "DEBUGGER_READY", std::chrono::seconds{10});
    ASSERT_TRUE(output.has_value()) << "debugger_debuggee.exe stdout did not arrive in debug/session/events";
    EXPECT_EQ(output->at("kind").string(), "processOutput");
    EXPECT_EQ(output->at("stream").string(), "stdout");
    EXPECT_NE(output->at("text").string().find("DEBUGGER_READY"), std::string::npos);
#endif
}

/// Verifies a failed RPC library load returns a structured error and the same session accepts an explicit retry.
TEST_F(BackendServiceIntegrationTest, RuntimePatchRpcFailureCanBeRetriedWithAnExplicitInitializer) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Runtime patch loading requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_DLL_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;

    const auto suffix = std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount64());
    const auto ready_name = "Local\\ReCodePatchRetryReady_" + suffix;
    const auto release_name = "Local\\ReCodePatchRetryRelease_" + suffix;
    const std::wstring wide_ready_name{ready_name.begin(), ready_name.end()};
    const std::wstring wide_release_name{release_name.begin(), release_name.end()};
    ScopedRuntimePatchHandle ready_event{CreateEventW(nullptr, TRUE, FALSE, wide_ready_name.c_str())};
    ScopedRuntimePatchHandle release_event{CreateEventW(nullptr, TRUE, FALSE, wide_release_name.c_str())};
    ASSERT_NE(ready_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();
    ASSERT_NE(release_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched =
        backend.handle("debug/launch", object({{"program", executable.string()},
                                               {"arguments", strings({"--wait", ready_name, release_name})},
                                               {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);
    const auto missing = library.parent_path() / "missing-runtime-patch.dll";
    expect_rpc_error(
        [&] {
            return backend.handle("debug/session/library/load",
                                  object({{"sessionId", session_id}, {"libraryPath", missing.string()}}));
        },
        -32001, "Runtime library file was not found");

    // A launch without an injected patch returns at the initial debugger stop, so resume it to reach the fixture
    // barrier.
    const auto resumed = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(resumed.at("running").boolean());

    ASSERT_EQ(WaitForSingleObject(ready_event.get(), 5'000U), WAIT_OBJECT_0)
        << "The retry fixture did not reach its release barrier";
    const auto paused = backend.handle("debug/session/pause", object({{"sessionId", session_id}}));
    EXPECT_TRUE(paused.is_object());
    const auto loaded =
        backend.handle("debug/session/library/load", object({{"sessionId", session_id},
                                                             {"libraryPath", library.string()},
                                                             {"initializerSymbol", "ReCodePatchInitialize"}}));
    EXPECT_EQ(loaded.at("sessionId").string(), session_id);
    EXPECT_TRUE(loaded.at("initialized").boolean());
    EXPECT_EQ(loaded.at("initializerStatus").integer(), 1);

    ASSERT_NE(SetEvent(release_event.get()), FALSE) << "SetEvent failed with Win32 error " << GetLastError();
    const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(continued.at("running").boolean());
    const auto exited = wait_for_runtime_patch_exit(backend, session_id, std::chrono::seconds{15});
    ASSERT_TRUE(exited.has_value()) << "The retried runtime-patch fixture did not report process exit";
    EXPECT_EQ(exited->at("exitCode").integer(), 42);
#endif
}

/// Holds the fixture before its patched call while launch injection initializes, then verifies idempotence and result.
TEST_F(BackendServiceIntegrationTest, RuntimePatchLoadsBeforeLaunchedTargetCallsPatchedFunction) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Runtime patch injection requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_DLL_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;

    const auto suffix = std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount64());
    const auto ready_name = "Local\\ReCodePatchLaunchReady_" + suffix;
    const auto release_name = "Local\\ReCodePatchLaunchRelease_" + suffix;
    const std::wstring wide_ready_name{ready_name.begin(), ready_name.end()};
    const std::wstring wide_release_name{release_name.begin(), release_name.end()};
    ScopedRuntimePatchHandle ready_event{CreateEventW(nullptr, TRUE, FALSE, wide_ready_name.c_str())};
    ScopedRuntimePatchHandle release_event{CreateEventW(nullptr, TRUE, FALSE, wide_release_name.c_str())};
    ASSERT_NE(ready_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();
    ASSERT_NE(release_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched =
        backend.handle("debug/launch", object({{"program", executable.string()},
                                               {"arguments", strings({"--wait", ready_name, release_name})},
                                               {"runtimePatchPath", library.string()},
                                               {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);
    const auto& load_result = launched.at("runtimeLibrary");
    EXPECT_EQ(load_result.at("sessionId").string(), session_id);
    EXPECT_EQ(load_result.at("processId").string(), launched.at("process").at("id").string());
    EXPECT_FALSE(load_result.at("alreadyLoaded").boolean());
    EXPECT_TRUE(load_result.at("initialized").boolean());
    EXPECT_EQ(load_result.at("initializerStatus").integer(), 1);
    EXPECT_FALSE(load_result.at("moduleBase").string().empty());

    // Exercise idempotent initialization while the PE entry-point thread is still held at the launch stop.
    const auto repeated = backend.handle("debug/session/library/load",
                                         object({{"sessionId", session_id}, {"libraryPath", library.string()}}));
    EXPECT_EQ(repeated.at("sessionId").string(), session_id);
    EXPECT_TRUE(repeated.at("alreadyLoaded").boolean());
    EXPECT_TRUE(repeated.at("initialized").boolean());
    EXPECT_EQ(repeated.at("initializerStatus").integer(), 2);

    // Runtime-library injection completes at an internal debugger stop; resume the target so its entry point can
    // reach the fixture barrier before the test inspects the live process.
    const auto launch_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto launch_state_name = launch_state.at("session").at("state").string();
    ASSERT_TRUE(launch_state_name == "stopped" || launch_state_name == "running") << launch_state.stringify();
    if (launch_state_name == "stopped") {
        const auto launch_continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
        ASSERT_TRUE(launch_continued.at("running").boolean());
    }
    ASSERT_EQ(WaitForSingleObject(ready_event.get(), 5'000U), WAIT_OBJECT_0)
        << "The patched launch fixture did not reach its release barrier";

    ASSERT_NE(SetEvent(release_event.get()), FALSE) << "SetEvent failed with Win32 error " << GetLastError();
    const auto exited = wait_for_runtime_patch_exit(backend, session_id, std::chrono::seconds{15});
    ASSERT_TRUE(exited.has_value()) << "The patched launch fixture did not report process exit";
    EXPECT_EQ(exited->at("exitCode").integer(), 42);
#endif
}

/// Verifies PDB source lookup, mixed EXE/DLL frames, scoped values, evaluation, and source stepping through the hook.
TEST_F(BackendServiceIntegrationTest, RuntimePatchPdbDebuggingCrossesTheInjectedModuleBoundary) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Native PDB debugger coverage requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_DLL_PATH};
    const std::filesystem::path executable_source{RECODE_RUNTIME_PATCH_DEBUGGEE_SOURCE_PATH};
    const std::filesystem::path library_source{RECODE_RUNTIME_PATCH_DLL_SOURCE_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;
    ASSERT_TRUE(std::filesystem::is_regular_file(executable_source)) << executable_source;
    ASSERT_TRUE(std::filesystem::is_regular_file(library_source)) << library_source;

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched = backend.handle("debug/launch", object({{"program", executable.string()},
                                                                 {"runtimePatchPath", library.string()},
                                                                 {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);
    ASSERT_TRUE(launched.at("runtimeLibrary").at("initialized").boolean()) << launched.stringify();

    const auto modules = backend.handle("debug/session/modules", object({{"sessionId", session_id}}));
    const auto patch_module = std::ranges::find_if(modules.array(), [](const JsonValue& module) {
        return std::filesystem::path{module.at("path").string()}.filename() == "recode_runtime_patch_test_dll.dll";
    });
    ASSERT_NE(patch_module, modules.array().end()) << modules.stringify();
    const auto startup_events = backend.handle("debug/session/events", object({{"sessionId", session_id}}));
    EXPECT_TRUE(std::ranges::any_of(startup_events.array(),
                                    [&](const JsonValue& event) {
                                        const auto* module = event.find("module");
                                        return event.at("kind").string() == "moduleLoaded" && module != nullptr &&
                                               std::filesystem::path{module->at("path").string()}.filename() ==
                                                   "recode_runtime_patch_test_dll.dll";
                                    }))
        << "The injected DLL must participate in the live module lifecycle stream: " << startup_events.stringify();
    const auto dll_line = source_line_containing(library_source, "const int original_value =");
    // The second statement is past the target prologue and aggregate initialization, making its PDB scope stable.
    const auto exe_line = source_line_containing(executable_source, "volatile int result =");
    const auto dll_locations =
        backend.handle("debug/session/source/resolve", object({{"sessionId", session_id},
                                                               {"path", library_source.string()},
                                                               {"line", static_cast<std::int64_t>(dll_line)},
                                                               {"moduleBase", patch_module->at("base")}}));
    ASSERT_FALSE(dll_locations.array().empty())
        << "The patch DLL PDB did not resolve " << library_source << ':' << dll_line;
    EXPECT_EQ(native_windows_path(dll_locations.array().front().at("modulePath").string()),
              native_windows_path(library.string()));

    const auto absent_source = backend.handle(
        "debug/session/source/resolve",
        object({{"sessionId", session_id}, {"path", "missing/recode_fixture.cpp"}, {"line", std::int64_t{1}}}));
    EXPECT_TRUE(absent_source.array().empty())
        << "Unloaded or unavailable PDB source should remain pending instead of becoming a false location";

    JsonValue::Array dll_breakpoints;
    std::vector<std::string> dll_addresses;
    for (const auto& address : dll_locations.array()) {
        const auto instruction = address.at("instruction").string();
        dll_addresses.push_back(instruction);
        dll_breakpoints.push_back(object({{"address", instruction}, {"oneShot", false}}));
    }
    const auto installed =
        backend.handle("debug/session/breakpoints/set", object({{"sessionId", session_id},
                                                                {"groupId", "native-pdb:runtime-patch-dll"},
                                                                {"breakpoints", std::move(dll_breakpoints)}}));
    ASSERT_EQ(installed.array().size(), dll_addresses.size());
    ASSERT_TRUE(std::ranges::any_of(installed.array(), [](const JsonValue& breakpoint) {
        return breakpoint.at("verified").boolean();
    })) << installed.stringify();

    const auto exe_locations =
        backend.handle("debug/session/source/resolve", object({{"sessionId", session_id},
                                                               {"path", executable_source.string()},
                                                               {"line", static_cast<std::int64_t>(exe_line)}}));
    ASSERT_FALSE(exe_locations.array().empty())
        << "The executable PDB did not resolve " << executable_source << ':' << exe_line;
    JsonValue::Array exe_breakpoints;
    std::vector<std::string> exe_addresses;
    for (const auto& address : exe_locations.array()) {
        const auto instruction = address.at("instruction").string();
        exe_addresses.push_back(instruction);
        exe_breakpoints.push_back(object({{"address", instruction}, {"oneShot", false}}));
    }
    const auto exe_installed =
        backend.handle("debug/session/breakpoints/set", object({{"sessionId", session_id},
                                                                {"groupId", "native-pdb:runtime-patch-exe"},
                                                                {"breakpoints", std::move(exe_breakpoints)}}));
    ASSERT_EQ(exe_installed.array().size(), exe_addresses.size());
    ASSERT_TRUE(std::ranges::any_of(exe_installed.array(), [](const JsonValue& breakpoint) {
        return breakpoint.at("verified").boolean();
    })) << exe_installed.stringify();
    const auto symbolized_modules = backend.handle("debug/session/modules", object({{"sessionId", session_id}}));
    EXPECT_TRUE(std::ranges::all_of(symbolized_modules.array(),
                                    [&](const JsonValue& module) {
                                        const auto image_name =
                                            std::filesystem::path{module.at("path").string()}.filename();
                                        return (image_name == "recode_runtime_patch_test_dll.dll" ||
                                                image_name == "recode_runtime_patch_debuggee.exe")
                                                   ? module.at("symbolsLoaded").boolean()
                                                   : true;
                                    }))
        << "Resolving source lines must refresh the loaded EXE and DLL PDB state: " << symbolized_modules.stringify();

    const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(continued.at("running").boolean()) << continued.stringify();
    std::optional<JsonValue> stopped;
    for (const auto& instruction : dll_addresses) {
        stopped = wait_for_debugger_instruction(backend, session_id, instruction, std::chrono::seconds{10});
        if (stopped)
            break;
    }
    ASSERT_TRUE(stopped.has_value()) << "The DbgEng source breakpoint in the injected DLL was not reached";

    const auto thread_id = stopped->at("currentThreadId").string();
    const auto frames =
        backend.handle("debug/session/stackTrace", object({{"sessionId", session_id}, {"threadId", thread_id}}));
    const auto dll_frame = std::ranges::find_if(frames.array(), [](const JsonValue& frame) {
        return frame.at("function").string().find("runtime_patch_replacement") != std::string::npos;
    });
    ASSERT_NE(dll_frame, frames.array().end()) << frames.stringify();
    EXPECT_EQ(dll_frame->at("nativeSource").at("provider").string(), "pdb");
    EXPECT_EQ(native_windows_path(dll_frame->at("nativeSource").at("path").string()),
              native_windows_path(library_source.string()));
    const auto exe_caller = std::ranges::find_if(frames.array(), [](const JsonValue& frame) {
        return frame.at("function").string().find("wmain") != std::string::npos;
    });
    ASSERT_NE(exe_caller, frames.array().end())
        << "The native stack must preserve the EXE caller below the injected DLL frame: " << frames.stringify();
    EXPECT_EQ(exe_caller->at("nativeSource").at("provider").string(), "pdb");

    const auto dll_level = static_cast<std::int64_t>(dll_frame->at("level").integer());
    const auto arguments = backend.handle(
        "debug/session/frame/variables",
        object(
            {{"sessionId", session_id}, {"threadId", thread_id}, {"frameLevel", dll_level}, {"scope", "arguments"}}));
    const auto seed_argument = std::ranges::find_if(
        arguments.array(), [](const JsonValue& variable) { return variable.at("name").string() == "seed"; });
    ASSERT_NE(seed_argument, arguments.array().end()) << arguments.stringify();
    EXPECT_EQ(seed_argument->at("value").string(), "0n1");
    const auto locals = backend.handle(
        "debug/session/frame/variables",
        object({{"sessionId", session_id}, {"threadId", thread_id}, {"frameLevel", dll_level}, {"scope", "locals"}}));
    const auto bias = std::ranges::find_if(
        locals.array(), [](const JsonValue& variable) { return variable.at("name").string() == "patch_bias"; });
    ASSERT_NE(bias, locals.array().end()) << locals.stringify();
    EXPECT_EQ(bias->at("value").string(), "0n32");
    EXPECT_EQ(bias->at("type").string(), "int");
    const auto evaluated = backend.handle("debug/session/frame/evaluate", object({{"sessionId", session_id},
                                                                                  {"threadId", thread_id},
                                                                                  {"frameLevel", dll_level},
                                                                                  {"expression", "patch_bias"}}));
    EXPECT_EQ(evaluated.at("value").string(), "0n32");

    const auto source_step = backend.handle(
        "debug/session/step", object({{"sessionId", session_id}, {"action", "into"}, {"sourceLevel", true}}));
    EXPECT_TRUE(source_step.at("kind").string() == "stepComplete" || source_step.at("kind").string() == "breakpoint")
        << source_step.stringify();
    auto stepped_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    auto stepped_frames =
        backend.handle("debug/session/stackTrace",
                       object({{"sessionId", session_id}, {"threadId", stepped_state.at("currentThreadId")}}));
    const auto find_target_frame = [&] {
        return std::ranges::find_if(stepped_frames.array(), [](const JsonValue& frame) {
            return frame.at("function").string().find("RuntimePatchTarget") != std::string::npos;
        });
    };
    const auto is_executable_source_stop = [&] {
        const auto instruction = stepped_state.at("instructionPointer").string();
        return std::ranges::find(exe_addresses, instruction) != exe_addresses.end();
    };
    auto target_frame = find_target_frame();
    // A source step can first land in MinHook's executable trampoline; keep stepping the same selected frame until
    // DbgEng reaches the original function's PDB record or the bounded transition budget is exhausted.
    for (std::size_t attempt = 0; attempt < 8U && !is_executable_source_stop(); ++attempt) {
        const auto trampoline_step = backend.handle(
            "debug/session/step", object({{"sessionId", session_id}, {"action", "into"}, {"sourceLevel", true}}));
        EXPECT_TRUE(trampoline_step.at("kind").string() == "stepComplete" ||
                    trampoline_step.at("kind").string() == "breakpoint")
            << trampoline_step.stringify();
        stepped_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
        stepped_frames =
            backend.handle("debug/session/stackTrace",
                           object({{"sessionId", session_id}, {"threadId", stepped_state.at("currentThreadId")}}));
        target_frame = find_target_frame();
    }
    ASSERT_TRUE(is_executable_source_stop())
        << "Source Step Into must reach the EXE PDB breakpoint through the MinHook trampoline: "
        << stepped_state.stringify() << "\n"
        << stepped_frames.stringify();
    ASSERT_NE(target_frame, stepped_frames.array().end())
        << "Source Step Into must cross the MinHook trampoline into the original EXE source: "
        << stepped_frames.stringify();
    EXPECT_EQ(native_windows_path(target_frame->at("nativeSource").at("path").string()),
              native_windows_path(executable_source.string()));
    const auto target_level = static_cast<std::int64_t>(target_frame->at("level").integer());
    const auto target_arguments =
        backend.handle("debug/session/frame/variables", object({{"sessionId", session_id},
                                                                {"threadId", stepped_state.at("currentThreadId")},
                                                                {"frameLevel", target_level},
                                                                {"scope", "arguments"}}));
    EXPECT_TRUE(std::ranges::any_of(target_arguments.array(), [](const JsonValue& variable) {
        return variable.at("name").string() == "seed" && variable.at("value").string() == "0n1";
    })) << target_arguments.stringify();

    const auto next_source_step = backend.handle(
        "debug/session/step", object({{"sessionId", session_id}, {"action", "over"}, {"sourceLevel", true}}));
    EXPECT_EQ(next_source_step.at("kind").string(), "stepComplete") << next_source_step.stringify();
    const auto next_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto target_locals =
        backend.handle("debug/session/frame/variables", object({{"sessionId", session_id},
                                                                {"threadId", next_state.at("currentThreadId")},
                                                                {"frameLevel", target_level},
                                                                {"scope", "locals"}}));
    const auto details = std::ranges::find_if(
        target_locals.array(), [](const JsonValue& variable) { return variable.at("name").string() == "details"; });
    ASSERT_NE(details, target_locals.array().end()) << target_locals.stringify();
    // DbgEng reports a type-derived estimate until the symbol is expanded; the child RPC below checks exact members.
    EXPECT_GE(details->at("childCount").integer(), 2);
    const auto children =
        backend.handle("debug/session/frame/variables", object({{"sessionId", session_id},
                                                                {"threadId", next_state.at("currentThreadId")},
                                                                {"frameLevel", target_level},
                                                                {"scope", "children"},
                                                                {"expression", "details"}}));
    EXPECT_TRUE(std::ranges::any_of(children.array(), [](const JsonValue& variable) {
        return variable.at("name").string().find("input") != std::string::npos &&
               variable.at("value").string() == "0n1";
    })) << children.stringify();
    EXPECT_TRUE(std::ranges::any_of(children.array(), [](const JsonValue& variable) {
        return variable.at("name").string().find("increment") != std::string::npos &&
               variable.at("value").string() == "0n9";
    })) << children.stringify();
    const auto nested_expression =
        backend.handle("debug/session/frame/evaluate", object({{"sessionId", session_id},
                                                               {"threadId", next_state.at("currentThreadId")},
                                                               {"frameLevel", target_level},
                                                               {"expression", "details.input + details.increment"}}));
    EXPECT_EQ(nested_expression.at("value").string(), "0n10");

    const auto stepped_out =
        backend.handle("debug/session/step", object({{"sessionId", session_id}, {"action", "out"}}));
    EXPECT_EQ(stepped_out.at("kind").string(), "stepComplete") << stepped_out.stringify();
    const auto returned_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto returned_frames =
        backend.handle("debug/session/stackTrace",
                       object({{"sessionId", session_id}, {"threadId", returned_state.at("currentThreadId")}}));
    EXPECT_TRUE(std::ranges::any_of(returned_frames.array(),
                                    [](const JsonValue& frame) {
                                        return frame.at("function").string().find("runtime_patch_replacement") !=
                                                   std::string::npos &&
                                               frame.find("nativeSource") != nullptr;
                                    }))
        << "Step Out from the original EXE must return to the injected DLL replacement: "
        << returned_frames.stringify();
    const auto dll_step_over = backend.handle(
        "debug/session/step", object({{"sessionId", session_id}, {"action", "over"}, {"sourceLevel", true}}));
    EXPECT_EQ(dll_step_over.at("kind").string(), "stepComplete") << dll_step_over.stringify();
    const auto after_dll_step = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto after_dll_frames =
        backend.handle("debug/session/stackTrace",
                       object({{"sessionId", session_id}, {"threadId", after_dll_step.at("currentThreadId")}}));
    const auto active_dll_frame = std::ranges::find_if(after_dll_frames.array(), [](const JsonValue& frame) {
        return frame.at("function").string().find("runtime_patch_replacement") != std::string::npos;
    });
    ASSERT_NE(active_dll_frame, after_dll_frames.array().end()) << after_dll_frames.stringify();
    EXPECT_EQ(active_dll_frame->at("nativeSource").at("provider").string(), "pdb");
    const auto dll_stepped_out =
        backend.handle("debug/session/step", object({{"sessionId", session_id}, {"action", "out"}}));
    EXPECT_EQ(dll_stepped_out.at("kind").string(), "stepComplete") << dll_stepped_out.stringify();
    const auto exe_return_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto exe_return_frames =
        backend.handle("debug/session/stackTrace",
                       object({{"sessionId", session_id}, {"threadId", exe_return_state.at("currentThreadId")}}));
    EXPECT_TRUE(std::ranges::any_of(exe_return_frames.array(),
                                    [](const JsonValue& frame) {
                                        return frame.at("function").string().find("wmain") != std::string::npos &&
                                               frame.find("nativeSource") != nullptr;
                                    }))
        << "Step Out from the injected DLL must return to the executable caller: " << exe_return_frames.stringify();
#endif
}

/// Verifies launch-time auto-injection hooks the real analyzer fixture and writes the replacement's marker file.
TEST_F(BackendServiceIntegrationTest, RuntimePatchLaunchInjectsAnalyzerHookAndWritesMarker) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Runtime patch injection requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_RPC_FIXTURE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_ANALYZER_DLL_PATH};
    // CMake supplies MinHook's configuration-specific runtime path because Debug and optimized builds use different DLL names.
    const std::filesystem::path minhook_runtime{RECODE_RUNTIME_PATCH_MINHOOK_RUNTIME_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;
    ASSERT_TRUE(std::filesystem::is_regular_file(minhook_runtime)) << minhook_runtime;

    // The PE fixture lives in a dedicated fixtures folder, so stage MinHook beside it for Windows import resolution.
    std::error_code copy_error;
    const auto fixture_minhook = executable.parent_path() / minhook_runtime.filename();
    std::filesystem::copy_file(minhook_runtime, fixture_minhook, std::filesystem::copy_options::overwrite_existing,
                               copy_error);
    ASSERT_FALSE(copy_error) << "Unable to stage the patch DLL's MinHook dependency: " << copy_error.message();

    const auto suffix = std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount64());
    ScopedRuntimePatchDirectory output_directory{std::filesystem::temp_directory_path() /
                                                 ("recode-runtime-patch-analyzer-" + suffix)};
    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched = backend.handle("debug/launch", object({{"program", executable.string()},
                                                                 {"workingDirectory", output_directory.path().string()},
                                                                 {"runtimePatchPath", library.string()},
                                                                 {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);
    ASSERT_NE(launched.find("runtimeLibrary"), nullptr);
    const auto& loaded = launched.at("runtimeLibrary");
    EXPECT_EQ(loaded.at("sessionId").string(), session_id);
    EXPECT_EQ(loaded.at("processId").string(), launched.at("process").at("id").string());
    EXPECT_FALSE(loaded.at("alreadyLoaded").boolean());
    EXPECT_TRUE(loaded.at("initialized").boolean());
    EXPECT_EQ(loaded.at("initializerStatus").integer(), 1);
    EXPECT_FALSE(loaded.at("moduleBase").string().empty());

    // Launch injection leaves the debuggee stopped after initialization, so continue only when it has not exited.
    const auto state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto state_name = state.at("session").at("state").string();
    ASSERT_TRUE(state_name == "stopped" || state_name == "running" || state_name == "exited") << state.stringify();
    if (state_name == "stopped") {
        const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
        ASSERT_TRUE(continued.at("running").boolean());
    }
    const auto marker_path = output_directory.path() / "ReCodeRuntimePatch_filler_engine_a.txt";
    if (!wait_for_runtime_patch_marker(marker_path, std::chrono::seconds{30})) {
        // Preserve the final debugger state and queued native events so suite-only launch failures are diagnosable.
        const auto final_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
        const auto final_events = backend.handle("debug/session/events", object({{"sessionId", session_id}}));
        ADD_FAILURE() << "The replacement did not create its marker file: " << marker_path
                      << "; final debugger state: " << final_state.stringify()
                      << "; retained events: " << final_events.stringify();
        return;
    }
    std::ifstream marker_file(marker_path, std::ios::binary);
    ASSERT_TRUE(marker_file) << "Unable to open the hook marker file: " << marker_path;
    std::ostringstream marker_text;
    marker_text << marker_file.rdbuf();
    EXPECT_EQ(marker_text.str(), "hello world\r\n");
#endif
}

/// Verifies attach injection lets an existing waiter release its loader lock and return through the installed hook.
TEST_F(BackendServiceIntegrationTest, RuntimePatchLoadsIntoAnAttachedTarget) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Runtime patch injection requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_DLL_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;

    const auto suffix = std::to_wstring(GetCurrentProcessId()) + L"_" + std::to_wstring(GetTickCount64());
    const auto ready_name = L"Local\\ReCodePatchReady_" + suffix;
    const auto release_name = L"Local\\ReCodePatchRelease_" + suffix;
    ScopedRuntimePatchHandle ready_event{CreateEventW(nullptr, TRUE, FALSE, ready_name.c_str())};
    ScopedRuntimePatchHandle release_event{CreateEventW(nullptr, TRUE, FALSE, release_name.c_str())};
    ASSERT_NE(ready_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();
    ASSERT_NE(release_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    ScopedRuntimePatchProcess process;
    std::wstring command_line =
        L"\"" + executable.native() + L"\" --wait \"" + ready_name + L"\" \"" + release_name + L"\"";
    std::vector<wchar_t> mutable_command(command_line.begin(), command_line.end());
    mutable_command.push_back(L'\0');
    ASSERT_NE(CreateProcessW(executable.c_str(), mutable_command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                             &startup, process.put()),
              FALSE)
        << "CreateProcessW failed with Win32 error " << GetLastError();
    ASSERT_EQ(WaitForSingleObject(ready_event.get(), 10'000U), WAIT_OBJECT_0)
        << "The attach fixture did not reach its release barrier";

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto attached =
        backend.handle("debug/attach", object({{"processId", std::to_string(process.get().dwProcessId)},
                                               {"runtimePatchPath", library.string()},
                                               {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = attached.at("session").at("sessionId").string();
    cleanup.track(session_id, "detach");
    const auto& load_result = attached.at("runtimeLibrary");
    EXPECT_EQ(load_result.at("sessionId").string(), session_id);
    EXPECT_EQ(load_result.at("processId").string(), std::to_string(process.get().dwProcessId));
    EXPECT_FALSE(load_result.at("alreadyLoaded").boolean());
    EXPECT_TRUE(load_result.at("initialized").boolean());
    EXPECT_EQ(load_result.at("initializerStatus").integer(), 1);

    ASSERT_NE(SetEvent(release_event.get()), FALSE) << "SetEvent failed with Win32 error " << GetLastError();
    const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(continued.at("running").boolean());
    const auto exited = wait_for_runtime_patch_exit(backend, session_id, std::chrono::seconds{15});
    ASSERT_TRUE(exited.has_value()) << "The patched attach fixture did not report process exit";
    EXPECT_EQ(exited->at("exitCode").integer(), 42);
    const auto closed =
        backend.handle("debug/session/close", object({{"sessionId", session_id}, {"action", "detach"}}));
    EXPECT_TRUE(closed.at("closed").boolean());
    ASSERT_EQ(WaitForSingleObject(process.get().hProcess, 5'000U), WAIT_OBJECT_0);

    DWORD exit_code{};
    ASSERT_NE(GetExitCodeProcess(process.get().hProcess, &exit_code), FALSE)
        << "GetExitCodeProcess failed with Win32 error " << GetLastError();
    EXPECT_EQ(exit_code, 42U);
#endif
}

/// Verifies process discovery, isolated launch/attach sessions, typed inspection, and asynchronous notifications.
/// It also proves a persisted PE listing breakpoint hits at its mapped runtime VA and line stepping advances beyond
/// the current instruction address, reporting the actual line transition.
/// Listing-owned one-shot changes remain authoritative when the same native breakpoint has DAP owners.
/// The HTTP-mode JSON-RPC dispatcher is used throughout so address routing and execution are exercised together.
TEST_F(BackendServiceIntegrationTest, DebuggerSupportsConcurrentLaunchAttachAndBreakpoints) {
#ifndef _WIN32
    GTEST_SKIP() << "The live debugger RPC integration uses the Windows DbgEng adapter";
#else
    auto& backend_service = service();
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto capabilities = backend_service.handle("debug/capabilities", object({}));
    if (!capabilities.at("liveAvailable").boolean())
        GTEST_SKIP() << capabilities.at("liveDiagnostic").string();

    std::istringstream http_input;
    std::ostringstream http_output;
    std::ostringstream http_diagnostics;
    Transport http_transport{http_input, http_output, http_diagnostics};
    Server http_server{http_transport, [&](std::string_view method, const JsonValue& params) {
                           return backend_service.handle(method, params);
                       }};
    HttpRpcTestClient backend{http_server};
    const auto workspace = backend.handle("workspace/load", object({}));
    const auto listing_page = backend.handle("listing/range", object({{"imageId", workspace.at("image").at("imageId")},
                                                                      {"startPosition", std::int64_t{0}},
                                                                      {"count", std::int64_t{8}}}));
    const auto& listing_instruction = first_instruction(listing_page);
    const auto listing_entry_id = listing_instruction.at("id").string();
    const auto listing_address = listing_instruction.at("address").string();
    for (const auto& existing : backend.handle("listing/breakpoints", object({})).array())
        static_cast<void>(backend.handle(
            "listing/breakpoint/set",
            object({{"entryId", existing.at("entryId")}, {"address", existing.at("address")}, {"enabled", false}})));
    static_cast<void>(
        backend.handle("listing/breakpoint/set",
                       object({{"entryId", listing_entry_id}, {"address", listing_address}, {"enabled", true}})));
    ListingBreakpointCleanup listing_cleanup{backend_service, listing_entry_id, listing_address};
    const auto local_processes = backend.handle("debug/processes", object({}));
    const auto own_process_id = std::to_string(GetCurrentProcessId());
    const auto own_process = std::ranges::find_if(
        local_processes.array(), [&](const JsonValue& process) { return process.at("id").string() == own_process_id; });
    ASSERT_NE(own_process, local_processes.array().end()) << "The native attach picker omitted its own process";
    EXPECT_FALSE(own_process->at("image").string().empty());
    EXPECT_EQ(own_process->at("state").string(), "unknown");

    const auto fixture = std::filesystem::path(RECODE_RUNTIME_RPC_DEBUGGER_FIXTURE_PATH);
    ASSERT_TRUE(std::filesystem::is_regular_file(fixture)) << fixture;
    AttachTarget attach_target{std::filesystem::path(RECODE_RUNTIME_RPC_ATTACH_FIXTURE_PATH)};
    std::atomic_size_t notifications{};
    std::mutex notification_mutex;
    std::set<std::string> notification_session_ids;
    DebugSessionCleanup cleanup{backend_service};
    backend_service.set_debug_event_publisher([&](JsonValue notification) {
        notifications.fetch_add(1U, std::memory_order_release);
        if (const auto* session_id = notification.find("sessionId"); session_id != nullptr && session_id->is_string()) {
            const std::scoped_lock lock(notification_mutex);
            notification_session_ids.insert(session_id->string());
        }
    });
    std::string stage{"checking empty debugger registry"};
    /// Emits the latest integration phase immediately so a native engine stall can be localized.
    const auto mark_stage = [&stage](std::string_view next) {
        stage = next;
        std::cerr << "[debug-rpc] " << stage << std::endl;
    };

    try {
        mark_stage("checking empty debugger registry");
        EXPECT_TRUE(backend.handle("debug/sessions", object({})).array().empty());
        mark_stage("validating launch arguments");
        expect_rpc_error([&] { return backend.handle("debug/launch", object({})); }, -32602, "program");
        EXPECT_TRUE(backend.handle("debug/sessions", object({})).array().empty());
        mark_stage("cleaning up a rejected worker launch");
        const auto missing_fixture = fixture.parent_path() / "missing-debugger-fixture.exe";
        expect_rpc_error(
            [&] {
                return backend.handle("debug/launch", object({{"program", missing_fixture.string()},
                                                              {"operationTimeoutMs", std::int64_t{10'000}}}));
            },
            -32001, "CreateProcess");
        EXPECT_TRUE(backend.handle("debug/sessions", object({})).array().empty());

        /// Launches the same stable debuggee executable as an independent backend session.
        const auto launch_target = [&] {
            return backend.handle(
                "debug/launch", object({{"program", fixture.string()}, {"operationTimeoutMs", std::int64_t{10'000}}}));
        };
        mark_stage("launching first debuggee");
        auto first_launch = std::async(std::launch::async, launch_target);
        std::size_t session_snapshots{};
        do {
            const auto sessions = backend.handle("debug/sessions", object({}));
            EXPECT_LE(sessions.array().size(), 1U);
            ++session_snapshots;
        } while (first_launch.wait_for(std::chrono::milliseconds::zero()) != std::future_status::ready);
        EXPECT_GE(session_snapshots, 1U);
        const auto first = first_launch.get();
        const auto first_id = first.at("session").at("sessionId").string();
        cleanup.track(first_id);
        mark_stage("launching second debuggee");
        const auto second = launch_target();
        const auto second_id = second.at("session").at("sessionId").string();
        cleanup.track(second_id);
        mark_stage("attaching to independent debuggee");
        const auto attached = backend.handle("debug/attach", object({{"processId", attach_target.process_id()},
                                                                     {"operationTimeoutMs", std::int64_t{10'000}}}));
        const auto attached_id = attached.at("session").at("sessionId").string();
        cleanup.track(attached_id);

        EXPECT_NE(first_id, second_id);
        EXPECT_NE(first.at("process").at("id").string(), second.at("process").at("id").string());
        EXPECT_EQ(attached.at("process").at("id").string(), attach_target.process_id());
        mark_stage("enumerating all live sessions");
        EXPECT_EQ(backend.handle("debug/sessions", object({})).array().size(), 3U);
        mark_stage("receiving initial debugger events");
        EXPECT_TRUE(wait_for_debug_notifications(notifications, 3U, std::chrono::seconds{5}));
        {
            const std::scoped_lock lock(notification_mutex);
            EXPECT_TRUE(notification_session_ids.contains(first_id));
            EXPECT_TRUE(notification_session_ids.contains(second_id));
            EXPECT_TRUE(notification_session_ids.contains(attached_id));
        }
        EXPECT_FALSE(backend.handle("debug/session/events", object({{"sessionId", first_id}})).array().empty());

        mark_stage("enumerating selected-session threads");
        const auto threads = backend.handle("debug/session/threads", object({{"sessionId", first_id}}));
        ASSERT_FALSE(threads.array().empty());
        mark_stage("stepping the first session");
        const auto stepped =
            backend.handle("debug/session/step", object({{"sessionId", first_id}, {"action", "into"}}));
        EXPECT_EQ(stepped.at("kind").string(), "stepComplete");
        mark_stage("reading the first session's registers");
        const auto registers = backend.handle("debug/session/registers", object({{"sessionId", first_id}}));
        const auto instruction_pointer_register = std::ranges::find_if(
            registers.array(), [](const JsonValue& value) { return value.at("instructionPointer").boolean(); });
        ASSERT_NE(instruction_pointer_register, registers.array().end());
        EXPECT_TRUE(instruction_pointer_register->at("hexBytes").is_string());
        EXPECT_EQ(instruction_pointer_register->at("byteOrder").string(), "little");
        mark_stage("reading the first session's instruction pointer");
        const auto state = backend.handle("debug/session/state", object({{"sessionId", first_id}}));
        ASSERT_NE(state.find("instructionPointer"), nullptr);
        const auto instruction = state.at("instructionPointer").string();
        mark_stage("installing a named read watchpoint");
        const auto watchpoint =
            backend.handle("debug/session/watchpoint/add", object({{"sessionId", first_id},
                                                                   {"address", instruction},
                                                                   {"size", std::int64_t{1}},
                                                                   {"access", "read"},
                                                                   {"name", "Read instruction memory"}}));
        EXPECT_EQ(watchpoint.at("name").string(), "Read instruction memory");
        EXPECT_EQ(watchpoint.at("size").integer(), 1);
        EXPECT_EQ(watchpoint.at("access").string(), "read");
        const auto listed_watchpoints = backend.handle("debug/session/watchpoints", object({{"sessionId", first_id}}));
        ASSERT_EQ(listed_watchpoints.array().size(), 1U);
        EXPECT_EQ(listed_watchpoints.array().front().at("name").string(), "Read instruction memory");
        const auto watchpoint_search = backend.handle(
            "search/global",
            object({{"query", "Read instruction memory"}, {"filter", "breakpoints"}, {"requestId", "watchpoint"}}));
        ASSERT_EQ(watchpoint_search.at("results").array().size(), 1U);
        EXPECT_EQ(watchpoint_search.at("results").array().front().at("name").string(), "Read instruction memory");
        static_cast<void>(backend.handle(
            "search/delete",
            object({{"id", watchpoint_search.at("results").array().front().at("id")}, {"kind", "breakpoints"}})));
        EXPECT_TRUE(backend.handle("debug/session/watchpoints", object({{"sessionId", first_id}})).array().empty());

        mark_stage("installing source-owned breakpoint");
        auto first_owner = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "dap:generated-source"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", true}})}}}));
        ASSERT_EQ(first_owner.array().size(), 1U);
        EXPECT_TRUE(first_owner.array().front().at("oneShot").boolean());
        mark_stage("reconfiguring a sole owner's one-shot setting");
        first_owner = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "dap:generated-source"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", false}})}}}));
        ASSERT_EQ(first_owner.array().size(), 1U);
        EXPECT_FALSE(first_owner.array().front().at("oneShot").boolean());
        mark_stage("deduplicating listing-owned breakpoint");
        const auto second_owner = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "listing:instruction"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", false}})}}}));
        ASSERT_EQ(second_owner.array().size(), 1U);
        EXPECT_EQ(first_owner.array().front().at("id").integer(), second_owner.array().front().at("id").integer());
        auto breakpoints = backend.handle("debug/session/breakpoints", object({{"sessionId", first_id}}));
        ASSERT_EQ(breakpoints.array().size(), 1U);
        EXPECT_EQ(breakpoints.array().front().at("owners").array().size(), 2U);
        EXPECT_FALSE(breakpoints.array().front().at("oneShot").boolean());
        expect_rpc_error(
            [&] {
                return backend.handle(
                    "debug/session/breakpoints/set",
                    object({{"sessionId", first_id},
                            {"groupId", "dap:incompatible-owner"},
                            {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", true}})}}}));
            },
            -32602, "A breakpoint at this address is already owned with a different one-shot setting");

        mark_stage("updating the one-shot option on a shared listing-owned breakpoint");
        const auto shared_reconfigured = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "listing:instruction"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", true}})}}}));
        ASSERT_EQ(shared_reconfigured.array().size(), 1U);
        EXPECT_TRUE(shared_reconfigured.array().front().at("oneShot").boolean());
        breakpoints = backend.handle("debug/session/breakpoints", object({{"sessionId", first_id}}));
        ASSERT_EQ(breakpoints.array().size(), 1U);
        EXPECT_TRUE(breakpoints.array().front().at("oneShot").boolean());
        EXPECT_EQ(breakpoints.array().front().at("owners").array().size(), 2U);
        first_owner = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "dap:generated-source"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", true}})}}}));
        ASSERT_EQ(first_owner.array().size(), 1U);
        EXPECT_TRUE(first_owner.array().front().at("oneShot").boolean());

        static_cast<void>(backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id}, {"groupId", "dap:generated-source"}, {"addresses", JsonValue::Array{}}})));
        breakpoints = backend.handle("debug/session/breakpoints", object({{"sessionId", first_id}}));
        ASSERT_EQ(breakpoints.array().size(), 1U);
        EXPECT_EQ(breakpoints.array().front().at("owners").array().size(), 1U);
        static_cast<void>(backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id}, {"groupId", "listing:instruction"}, {"addresses", JsonValue::Array{}}})));
        EXPECT_TRUE(backend.handle("debug/session/breakpoints", object({{"sessionId", first_id}})).array().empty());
        EXPECT_EQ(backend.handle("debug/session/state", object({{"sessionId", second_id}}))
                      .at("session")
                      .at("state")
                      .string(),
                  "stopped");
        EXPECT_EQ(backend.handle("debug/session/state", object({{"sessionId", attached_id}}))
                      .at("session")
                      .at("state")
                      .string(),
                  "stopped");

        mark_stage("closing only the second worker session");
        const auto closed_second =
            backend.handle("debug/session/close", object({{"sessionId", second_id}, {"action", "terminate"}}));
        EXPECT_EQ(closed_second.at("sessionId").string(), second_id);
        EXPECT_EQ(backend.handle("debug/sessions", object({})).array().size(), 2U);
        EXPECT_EQ(backend.handle("debug/session/state", object({{"sessionId", attached_id}}))
                      .at("session")
                      .at("state")
                      .string(),
                  "stopped");

        mark_stage("detaching from the attach target by default");
        const auto closed_attach = backend.handle("debug/session/close", object({{"sessionId", attached_id}}));
        EXPECT_EQ(closed_attach.at("action").string(), "detach");
        EXPECT_TRUE(attach_target.is_running());
        EXPECT_EQ(backend.handle("debug/sessions", object({})).array().size(), 1U);

        mark_stage("terminating the launched target by default");
        const auto closed_first = backend.handle("debug/session/close", object({{"sessionId", first_id}}));
        EXPECT_EQ(closed_first.at("action").string(), "terminate");
        EXPECT_TRUE(backend.handle("debug/sessions", object({})).array().empty());

        mark_stage("launching the analyzed executable with a persisted listing breakpoint");
        const auto analyzed_launch =
            backend.handle("debug/launch",
                           object({{"program", fixture_path_.string()}, {"operationTimeoutMs", std::int64_t{10'000}}}));
        const auto analyzed_session_id = analyzed_launch.at("session").at("sessionId").string();
        cleanup.track(analyzed_session_id);
        const auto analyzed_modules =
            backend.handle("debug/session/modules", object({{"sessionId", analyzed_session_id}}));
        const auto expected_binary = std::filesystem::weakly_canonical(fixture_path_);
        const auto analyzed_module = std::ranges::find_if(analyzed_modules.array(), [&](const auto& module) {
            std::error_code path_error;
            return std::filesystem::equivalent(std::filesystem::path{module.at("path").string()}, expected_binary,
                                               path_error) &&
                   !path_error;
        });
        ASSERT_NE(analyzed_module, analyzed_modules.array().end());
        const auto static_address = debugger_detail::parse_address(listing_address);
        const auto preferred_base =
            debugger_detail::parse_address(workspace.at("image").at("preferredImageBase").string());
        ASSERT_GE(static_address.offset, preferred_base.offset);
        const auto runtime_module_base = debugger_detail::parse_address(analyzed_module->at("base").string());
        const auto expected_runtime_address =
            runtime_module_base.offset + static_address.offset - preferred_base.offset;
        const auto active_breakpoints =
            backend.handle("debug/session/breakpoints", object({{"sessionId", analyzed_session_id}}));
        const auto listing_owner = "listing:" + listing_address;
        const auto active_breakpoint = std::ranges::find_if(active_breakpoints.array(), [&](const auto& breakpoint) {
            return std::ranges::any_of(breakpoint.at("owners").array(),
                                       [&](const auto& owner) { return owner.string() == listing_owner; });
        });
        ASSERT_NE(active_breakpoint, active_breakpoints.array().end())
            << "The persisted PE address was not installed in the matching runtime module";
        EXPECT_EQ(debugger_detail::parse_address(active_breakpoint->at("address").string()).offset,
                  expected_runtime_address);
        mark_stage(
            "continuing the analyzed executable to its persisted listing breakpoint through HTTP-style JSON-RPC");
        const auto expected_runtime_address_text =
            debugger_detail::address_string(core::Address{runtime_module_base.space, expected_runtime_address});
        ASSERT_TRUE(continue_until_breakpoint_hit(backend, analyzed_session_id, expected_runtime_address_text,
                                                  std::chrono::seconds{15}))
            << "The mapped listing breakpoint did not produce a native breakpoint-hit event";
        const auto stopped_at_listing_breakpoint =
            backend.handle("debug/session/state", object({{"sessionId", analyzed_session_id}}));
        ASSERT_NE(stopped_at_listing_breakpoint.find("instructionPointer"), nullptr);
        EXPECT_EQ(
            debugger_detail::parse_address(stopped_at_listing_breakpoint.at("instructionPointer").string()).offset,
            expected_runtime_address);
        mark_stage("stepping past the current line address through HTTP-style JSON-RPC");
        expect_rpc_error(
            [&] {
                return backend.handle("debug/session/stepLine",
                                      object({{"sessionId", analyzed_session_id},
                                              {"addresses", JsonValue::Array{expected_runtime_address_text}},
                                              {"maximumInstructions", std::int64_t{257}}}));
            },
            -32602, "maximumInstructions");
        const auto analyzed_step = backend.handle(
            "debug/session/stepLine", object({{"sessionId", analyzed_session_id},
                                              {"addresses", JsonValue::Array{expected_runtime_address_text}},
                                              {"maximumInstructions", std::int64_t{8}}}));
        EXPECT_EQ(analyzed_step.at("reason").at("kind").string(), "stepComplete");
        EXPECT_GT(analyzed_step.at("instructionsExecuted").integer(), 0);
        EXPECT_TRUE(analyzed_step.at("lineChanged").boolean());
        const auto stepped_state = backend.handle("debug/session/state", object({{"sessionId", analyzed_session_id}}));
        EXPECT_EQ(stepped_state.at("session").at("state").string(), "stopped");
        ASSERT_NE(stepped_state.find("instructionPointer"), nullptr);
        EXPECT_NE(debugger_detail::parse_address(stepped_state.at("instructionPointer").string()).offset,
                  expected_runtime_address);
    } catch (const std::exception& error) {
        ADD_FAILURE() << "Debug RPC integration failed while " << stage << ": " << error.what();
    } catch (...) {
        ADD_FAILURE() << "Debug RPC integration failed while " << stage << " with an unknown exception";
    }
#endif
}

/// Verifies recorded-trace RPCs expose snapshots, directional stepping, breakpoints, and read-only memory.
TEST_F(BackendServiceIntegrationTest, RecordedTraceRpcSupportsReplayInspectionAndContinue) {
#ifndef _WIN32
    GTEST_SKIP() << "Windows TTD replay integration requires the Microsoft Replay API";
#else
    const auto trace_path = ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_path)) << trace_path.string();
    const auto capabilities = service().handle("debug/capabilities", object({}));
    if (!capabilities.at("traceAvailable").boolean())
        GTEST_SKIP() << capabilities.at("traceDiagnostic").string();

    DebugSessionCleanup cleanup{service()};
    const auto opened = service().handle("debug/trace/open", object({{"tracePath", trace_path.string()}}));
    const auto session_id = opened.at("session").at("sessionId").string();
    cleanup.track(session_id, "close");
    EXPECT_EQ(opened.at("session").at("kind").string(), "trace");
    EXPECT_GT(opened.at("trace").at("threadCount").integer(), 0);

    const auto threads = service().handle("debug/session/threads", object({{"sessionId", session_id}}));
    ASSERT_FALSE(threads.array().empty());
    const auto registers = service().handle("debug/session/registers", object({{"sessionId", session_id}}));
    EXPECT_TRUE(std::ranges::any_of(registers.array(), [](const JsonValue& value) {
        return value.at("name").string() == "r8" && value.at("hexBytes").is_string();
    }));
    const auto state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
    ASSERT_NE(state.find("currentThreadId"), nullptr);
    ASSERT_NE(state.find("instructionPointer"), nullptr);
    ASSERT_EQ(
        std::ranges::count_if(threads.array(), [](const JsonValue& thread) { return thread.at("current").boolean(); }),
        1U);
    const auto current_thread =
        std::ranges::find_if(threads.array(), [](const JsonValue& thread) { return thread.at("current").boolean(); });
    ASSERT_NE(current_thread, threads.array().end());
    EXPECT_EQ(current_thread->at("id").string(), state.at("currentThreadId").string());
    const auto frames = service().handle("debug/session/stackTrace", object({{"sessionId", session_id}}));
    ASSERT_FALSE(frames.array().empty());
    EXPECT_EQ(frames.array().front().at("instruction").string(), state.at("instructionPointer").string());
    const auto modules = service().handle("debug/session/modules", object({{"sessionId", session_id}}));
    EXPECT_FALSE(modules.array().empty());
    const auto memory = service().handle(
        "debug/session/memory/read",
        object({{"sessionId", session_id}, {"address", state.at("instructionPointer")}, {"size", std::int64_t{1}}}));
    EXPECT_EQ(memory.at("transferredSize").integer(), 1);
    expect_rpc_error(
        [&] {
            return service().handle(
                "debug/session/memory/write",
                object({{"sessionId", session_id}, {"address", state.at("instructionPointer")}, {"hexBytes", "90"}}));
        },
        -32002, "read-only");

    const auto instruction = state.at("instructionPointer").string();
    const auto breakpoint =
        service().handle("debug/session/breakpoints/set", object({{"sessionId", session_id},
                                                                  {"groupId", "dap:trace-test"},
                                                                  {"addresses", JsonValue::Array{instruction}}}));
    ASSERT_EQ(breakpoint.array().size(), 1U);
    EXPECT_TRUE(breakpoint.array().front().at("verified").boolean());
    const auto continued =
        service().handle("debug/session/trace/continue", object({{"sessionId", session_id}, {"direction", "forward"}}));
    EXPECT_EQ(continued.at("reason").string(), "watchpoint");
    const auto hit_breakpoints = service().handle("debug/session/breakpoints", object({{"sessionId", session_id}}));
    ASSERT_EQ(hit_breakpoints.array().size(), 1U);
    EXPECT_EQ(hit_breakpoints.array().front().at("hitCount").integer(), 1);
    const auto reversed = service().handle("debug/session/trace/continue",
                                           object({{"sessionId", session_id}, {"direction", "backward"}}));
    EXPECT_EQ(reversed.at("reason").string(), "boundary");

    const auto closed =
        service().handle("debug/session/close", object({{"sessionId", session_id}, {"action", "close"}}));
    EXPECT_TRUE(closed.at("closed").boolean());
#endif
}

/// Verifies RPC Step Over and Step Out stay at the selected caller boundaries in the dedicated debugger trace.
TEST_F(BackendServiceIntegrationTest, RecordedTraceRpcStepOverAndOutStayAtCallerBoundaries) {
#ifndef _WIN32
    GTEST_SKIP() << "Windows TTD replay integration requires the Microsoft Replay API";
#else
    const auto trace_path = ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_path)) << trace_path.string();
    const auto capabilities = service().handle("debug/capabilities", object({}));
    if (!capabilities.at("traceAvailable").boolean())
        GTEST_SKIP() << capabilities.at("traceDiagnostic").string();

    DebugSessionCleanup cleanup{service()};
    const auto opened = service().handle("debug/trace/open", object({{"tracePath", trace_path.string()}}));
    const auto session_id = opened.at("session").at("sessionId").string();
    cleanup.track(session_id, "close");
    const auto compute = service().handle("debug/session/symbol/resolve",
                                          object({{"sessionId", session_id}, {"name", "compute_value"}}));
    const auto compute_address = compute.at("address").string();
    const auto breakpoint_group =
        service().handle("debug/session/breakpoints/set", object({{"sessionId", session_id},
                                                                  {"groupId", "rpc:ttd-step-boundaries"},
                                                                  {"addresses", JsonValue::Array{compute_address}}}));
    ASSERT_EQ(breakpoint_group.array().size(), 1U);
    EXPECT_TRUE(breakpoint_group.array().front().at("verified").boolean());

    /// Continues to the next compute_value entry and selects the thread whose DAP step behavior is under test.
    const auto enter_first_call = [&]() {
        const auto hit = service().handle("debug/session/trace/continue",
                                          object({{"sessionId", session_id}, {"direction", "forward"}}));
        EXPECT_EQ(hit.at("reason").string(), "watchpoint");
        const auto state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
        EXPECT_EQ(state.at("instructionPointer").string(), compute_address);
        const auto selected_thread =
            service().handle("debug/session/thread/select",
                             object({{"sessionId", session_id}, {"threadId", state.at("currentThreadId").string()}}));
        EXPECT_TRUE(selected_thread.at("selected").boolean());
        return state.at("instructionPointer").string();
    };

    const auto first_entry = enter_first_call();
    ASSERT_EQ(first_entry, compute_address);
    const auto stepped_out =
        service().handle("debug/session/step", object({{"sessionId", session_id}, {"action", "out"}}));
    EXPECT_EQ(stepped_out.at("reason").string(), "completed");
    auto state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
    EXPECT_NE(state.at("instructionPointer").string(), compute_address);

    const auto second_entry = enter_first_call();
    ASSERT_EQ(second_entry, compute_address);
    bool rewound_to_call = false;
    for (std::size_t attempt = 0; attempt < 1'024U; ++attempt) {
        state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
        if (state.at("instructionPointer").string() != compute_address) {
            rewound_to_call = true;
            break;
        }
        const auto backward =
            service().handle("debug/session/step", object({{"sessionId", session_id}, {"action", "back"}}));
        if (backward.at("reason").string() == "boundary")
            break;
    }
    ASSERT_TRUE(rewound_to_call) << "Reverse replay did not reach the compute_value CALL instruction";
    const auto stepped_over =
        service().handle("debug/session/step", object({{"sessionId", session_id}, {"action", "over"}}));
    EXPECT_EQ(stepped_over.at("reason").string(), "completed");
    EXPECT_GT(stepped_over.at("instructionsExecuted").integer(), 1);
    state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
    EXPECT_NE(state.at("instructionPointer").string(), compute_address);
#endif
}

/// Verifies active-project close semantics and that the process-local snapshot returns to the closed state.
TEST_F(BackendServiceIntegrationTest, ProjectCloseReturnsClosedSnapshot) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto closed = service().handle("project/close", object({}));
    EXPECT_EQ(closed.at("state").string(), "closed");
    EXPECT_EQ(closed.at("analysisStatus").string(), "not-analyzed");
    EXPECT_EQ(service().handle("workspace/load", object({})).at("image").at("imageId").string(), "no-image");
    EXPECT_TRUE(service().handle("listing/bookmarks", object({})).array().empty());
    EXPECT_TRUE(service().handle("listing/breakpoints", object({})).array().empty());
    EXPECT_TRUE(service().handle("source/tree", object({})).at("files").array().empty());
    EXPECT_FALSE(std::filesystem::exists(project_root_ / "recode"));
}

} // namespace
} // namespace recode::runtime::rpc::tests
