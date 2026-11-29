module;

#ifdef _WIN32
#include <dia2.h>
#include <oleauto.h>
#include <windows.h>
#endif

export module analyzer_pdb_msdia;

import analyzer;
import pe_loader;
import recode.observability.telemetry;
import std;

// Ported behavior is traced to
// Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/
// PdbMsdiaAnalyzer.java, PdbAnalyzer.java, and PdbAnalyzerCommon.java.

export namespace recode::pdb::msdia {

/// Reports provider, COM, file, or DIA enumeration failures.
struct MsdiaError {
    std::string message;
};

/// Represents one symbol obtained through the DIA SDK rather than a name-only shim.
struct MsdiaSymbol {
    std::string name;
    std::string tag;
    std::uint64_t virtual_address{};
    std::uint32_t length{};
    bool function{};
};

/// Owns one real DIA data source/session and its enumerated symbols.
class MsdiaSession final {
public:
    /// Returns whether this build has a Windows DIA provider boundary.
    [[nodiscard]] static constexpr bool platform_supported() noexcept {
#ifdef _WIN32
        return true;
#else
        return false;
#endif
    }

    /// Opens a PDB through DIA only after matching its identity to the loaded PE's CodeView reference.
    /// @param path Selected PDB file to load and enumerate.
    /// @param debug_entries Parsed debug-directory records from the exact PE image being analyzed.
    /// @return A validated DIA session, or a diagnostic for missing/mismatched identity, provider failure, or bad input.
    [[nodiscard]] static std::expected<MsdiaSession, MsdiaError>
    open(const std::filesystem::path& path, std::span<const pe::DebugDirectoryEntry> debug_entries);

    /// Returns the symbols retained from the DIA enumeration.
    [[nodiscard]] const std::vector<MsdiaSymbol>& symbols() const noexcept {
        return symbols_;
    }

    /// Returns the original PDB path associated with the session.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

    /// Releases COM/DIA state before the session leaves scope.
    ~MsdiaSession();

    /// Prevents copying a COM session.
    MsdiaSession(const MsdiaSession&) = delete;

    /// Prevents copying a COM session.
    MsdiaSession& operator=(const MsdiaSession&) = delete;

    /// Transfers COM/DIA ownership to a new session.
    MsdiaSession(MsdiaSession&& other) noexcept;

    /// Transfers COM/DIA ownership to an existing session.
    MsdiaSession& operator=(MsdiaSession&& other) noexcept;

private:
    /// Stores the portable session result before platform-specific handles are attached.
    explicit MsdiaSession(std::filesystem::path path) : path_(std::move(path)) {}

    std::filesystem::path path_;
    std::vector<MsdiaSymbol> symbols_;
#ifdef _WIN32
    IDiaDataSource* data_source_{};
    IDiaSession* session_{};
    bool com_initialized_{};
#endif
};

} // namespace recode::pdb::msdia

export namespace recode::analyzer {

/// Applies symbols from the Windows DIA provider boundary.
class PdbMsdiaAnalyzer final : public Analyzer {
public:
    /// Returns the DIA analyzer scheduling contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Opens a matching DIA PDB on Windows and applies its supported function/data symbols.
    /// @param context Mutable PE analysis state carrying the selected PDB and loaded CodeView identity.
    /// @param events Trigger events; the DIA pass reads the current image-wide symbol source.
    /// @param cancellation Cooperative stop request checked before provider validation and during symbol application.
    /// @return None; a validated session updates context, while provider/identity failures are reported.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override;
};

} // namespace recode::analyzer

namespace recode::pdb::msdia {
namespace telemetry = recode::observability::telemetry;
namespace {

#ifdef _WIN32
/// Carries one supported PE identity tuple through DIA's native validated-load API.
struct DiaPdbIdentity final {
    /// RSDS GUID when present; NB10 references use the separate 32-bit signature field.
    std::optional<GUID> guid;
    /// NB10 timestamp signature, or zero when the GUID is the identifying value.
    DWORD signature{};
    /// CodeView age that DIA must match before exposing any symbols.
    DWORD age{};
};

/// Decodes each valid RSDS/NB10 debug record into the identity tuple expected by DIA.
/// @param debug_entries Parsed debug-directory entries retained by the loaded PE image.
/// @return Supported identity candidates in debug-directory order, or a diagnostic when none can be checked.
[[nodiscard]] std::expected<std::vector<DiaPdbIdentity>, MsdiaError>
dia_pdb_identities(std::span<const pe::DebugDirectoryEntry> debug_entries) {
    std::vector<DiaPdbIdentity> identities;
    for (const auto& entry : debug_entries) {
        if (entry.type != pe::DebugType::code_view || !entry.code_view || !entry.code_view->valid)
            continue;
        const auto& code_view = *entry.code_view;
        if (code_view.signature == "RSDS" && code_view.identifier.size() == sizeof(GUID)) {
            GUID guid{};
            // RSDS stores GUID fields in the same little-endian byte layout used by Windows' GUID struct.
            std::memcpy(&guid, code_view.identifier.data(), sizeof(guid));
            identities.push_back(DiaPdbIdentity{guid, 0U, code_view.age});
            continue;
        }
        if (code_view.signature != "NB10" || code_view.identifier.size() != 8U)
            continue;
        const auto decode_u32 = [&](std::size_t offset) {
            return static_cast<std::uint32_t>(code_view.identifier[offset]) |
                   (static_cast<std::uint32_t>(code_view.identifier[offset + 1U]) << 8U) |
                   (static_cast<std::uint32_t>(code_view.identifier[offset + 2U]) << 16U) |
                   (static_cast<std::uint32_t>(code_view.identifier[offset + 3U]) << 24U);
        };
        const auto signature = decode_u32(0U);
        const auto embedded_age = decode_u32(4U);
        if (embedded_age == code_view.age)
            identities.push_back(DiaPdbIdentity{std::nullopt, signature, code_view.age});
    }
    if (identities.empty())
        return std::unexpected(MsdiaError{"PDB MSDIA: loaded PE has no supported valid CodeView identity"});
    return identities;
}
#endif

/// Converts a failed HRESULT to a stable diagnostic without hiding its code.
[[nodiscard]] MsdiaError hresult_error(std::string_view operation, long result) {
    std::ostringstream message;
    message << "PDB MSDIA: " << operation << " failed with HRESULT 0x" << std::hex
            << static_cast<unsigned long>(result);
    return MsdiaError{message.str()};
}

#ifdef _WIN32

/// Releases one DIA COM interface pointer.
template <typename Interface> void release(Interface*& pointer) noexcept {
    if (pointer != nullptr) {
        pointer->Release();
        pointer = nullptr;
    }
}

/// Converts a DIA BSTR into UTF-8-compatible narrow text for the native model.
[[nodiscard]] std::string narrow(BSTR value) {
    if (value == nullptr)
        return {};
    const int required =
        WideCharToMultiByte(CP_UTF8, 0, value, static_cast<int>(SysStringLen(value)), nullptr, 0, nullptr, nullptr);
    if (required <= 0)
        return {};
    std::string result(static_cast<std::size_t>(required), '\0');
    static_cast<void>(WideCharToMultiByte(CP_UTF8, 0, value, static_cast<int>(SysStringLen(value)), result.data(),
                                          required, nullptr, nullptr));
    return result;
}

/// Enumerates one DIA symbol collection into portable records.
[[nodiscard]] std::expected<void, MsdiaError> enumerate(IDiaEnumSymbols* enumeration, bool function,
                                                        std::vector<MsdiaSymbol>& output) {
    telemetry::Span span{"analyzer.pdb.msdia.enumerate", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.pdb.symbol_kind", function ? "function" : "data");
    const auto initial_count = output.size();
    if (enumeration == nullptr)
    {
        span.result("collection_unavailable");
        return {};
    }
    while (true) {
        IDiaSymbol* symbol = nullptr;
        ULONG fetched = 0;
        const HRESULT result = enumeration->Next(1, &symbol, &fetched);
        if (result == S_FALSE || fetched == 0U)
            break;
        if (FAILED(result)) {
            span.attribute("recode.pdb.enumerated_count", static_cast<std::int64_t>(output.size() - initial_count));
            span.attribute("recode.pdb.enumeration_hresult", static_cast<std::int64_t>(result));
            span.fail("DIA symbol enumeration failed");
            return std::unexpected(hresult_error("IDiaEnumSymbols::Next", result));
        }
        if (symbol == nullptr)
            continue;
        BSTR name = nullptr;
        ULONGLONG address = 0;
        ULONGLONG length = 0;
        const HRESULT name_result = symbol->get_name(&name);
        const HRESULT address_result = symbol->get_virtualAddress(&address);
        const HRESULT length_result = symbol->get_length(&length);
        if (SUCCEEDED(name_result) && SUCCEEDED(address_result) && SUCCEEDED(length_result) && name != nullptr &&
            address != 0U) {
            output.push_back({narrow(name), function ? "Function" : "Data", address,
                              static_cast<std::uint32_t>(std::min<ULONGLONG>(length, 0xffffffffULL)), function});
        }
        if (name != nullptr)
            SysFreeString(name);
        symbol->Release();
    }
    span.attribute("recode.pdb.enumerated_count", static_cast<std::int64_t>(output.size() - initial_count));
    span.result("enumerated");
    return {};
}

#endif

} // namespace

/// Opens DIA with a validated loaded-PE identity, then enumerates supported symbols.
std::expected<MsdiaSession, MsdiaError>
MsdiaSession::open(const std::filesystem::path& path, std::span<const pe::DebugDirectoryEntry> debug_entries) {
    telemetry::Span open_span{"analyzer.pdb.msdia.open", telemetry::current_operation_id(),
                              telemetry::SpanKind::internal, "analyzer"};
    open_span.attribute("recode.pdb.msdia.path_configured", !path.empty());
    open_span.attribute("recode.pdb.msdia.platform_supported", platform_supported());
#ifndef _WIN32
    static_cast<void>(path);
    static_cast<void>(debug_entries);
    open_span.result("unsupported_platform");
    return std::unexpected(
        MsdiaError{"PDB MSDIA requires Windows and the Microsoft DIA SDK; this build is non-Windows"});
#else
    if (path.empty()) {
        open_span.attribute("recode.pdb.msdia.failure_stage", "path_validation");
        open_span.result("path_missing");
        return std::unexpected(MsdiaError{"PDB MSDIA: no PDB path was supplied"});
    }
    if (!std::filesystem::exists(path)) {
        open_span.attribute("recode.pdb.msdia.failure_stage", "path_validation");
        open_span.result("path_missing");
        return std::unexpected(MsdiaError{"PDB MSDIA: PDB path does not exist: " + path.string()});
    }
    telemetry::Span identity_span{"analyzer.pdb.msdia.identity_validation", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "analyzer"};
    const auto identities = dia_pdb_identities(debug_entries);
    if (!identities) {
        identity_span.attribute("recode.pdb.msdia.identity_candidate_count", std::int64_t{0});
        identity_span.result("no_supported_identity");
        open_span.attribute("recode.pdb.msdia.failure_stage", "identity_validation");
        open_span.result("identity_unavailable");
        return std::unexpected(identities.error());
    }
    identity_span.attribute("recode.pdb.msdia.identity_candidate_count",
                            static_cast<std::int64_t>(identities->size()));
    identity_span.result("candidates_available");
    MsdiaSession result(path);
    telemetry::Span com_span{"analyzer.pdb.msdia.com_initialize", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analyzer"};
    const HRESULT initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    com_span.attribute("recode.pdb.msdia.hresult", static_cast<std::int64_t>(initialized));
    if (FAILED(initialized) && initialized != RPC_E_CHANGED_MODE) {
        com_span.fail("COM initialization failed");
        open_span.attribute("recode.pdb.msdia.failure_stage", "com_initialize");
        open_span.result("provider_error");
        return std::unexpected(hresult_error("CoInitializeEx", initialized));
    }
    result.com_initialized_ = SUCCEEDED(initialized);
    com_span.result(initialized == RPC_E_CHANGED_MODE ? "already_initialized_with_other_apartment" : "initialized");
    telemetry::Span source_span{"analyzer.pdb.msdia.source_create", telemetry::current_operation_id(),
                                telemetry::SpanKind::internal, "analyzer"};
    telemetry::Span load_span{"analyzer.pdb.msdia.load_and_validate", telemetry::current_operation_id(),
                              telemetry::SpanKind::internal, "analyzer"};
    HRESULT created{E_PDB_INVALID_SIG};
    std::size_t source_creations{};
    std::size_t identity_attempts{};
    MsdiaError identity_error{"PDB MSDIA: DIA rejected every loaded-PE CodeView identity"};
    for (const auto& identity : *identities) {
        IDiaDataSource* candidate_source{};
        created = CoCreateInstance(__uuidof(DiaSource), nullptr, CLSCTX_INPROC_SERVER, __uuidof(IDiaDataSource),
                                   reinterpret_cast<void**>(&candidate_source));
        if (FAILED(created)) {
            source_span.attribute("recode.pdb.msdia.source_creation_count",
                                  static_cast<std::int64_t>(source_creations));
            source_span.attribute("recode.pdb.msdia.hresult", static_cast<std::int64_t>(created));
            source_span.fail("DIA source creation failed");
            source_span.result("provider_error");
            open_span.attribute("recode.pdb.msdia.failure_stage", "source_create");
            open_span.result("provider_error");
            return std::unexpected(hresult_error("CoCreateInstance(DiaSource)", created));
        }
        ++source_creations;
        // DIA validates the PDB signature and age before symbol enumeration; each identity uses a fresh source because
        // a failed validation can leave provider state unsuitable for trying the next CodeView candidate.
        GUID expected_guid = identity.guid.value_or(GUID{});
        GUID* expected_guid_pointer = identity.guid ? &expected_guid : nullptr;
        created = candidate_source->loadAndValidateDataFromPdb(
            path.c_str(), expected_guid_pointer, identity.signature, identity.age);
        ++identity_attempts;
        if (SUCCEEDED(created)) {
            result.data_source_ = candidate_source;
            break;
        }
        identity_error = hresult_error("IDiaDataSource::loadAndValidateDataFromPdb", created);
        candidate_source->Release();
    }
    source_span.attribute("recode.pdb.msdia.source_creation_count", static_cast<std::int64_t>(source_creations));
    source_span.result(source_creations == 0U ? "not_created" : "created");
    load_span.attribute("recode.pdb.msdia.identity_attempt_count", static_cast<std::int64_t>(identity_attempts));
    load_span.attribute("recode.pdb.msdia.identity_candidate_count", static_cast<std::int64_t>(identities->size()));
    if (result.data_source_ == nullptr) {
        load_span.attribute("recode.pdb.msdia.identity_matched", false);
        load_span.fail("DIA rejected every supported PE CodeView identity");
        load_span.result("identity_mismatch");
        identity_span.attribute("recode.pdb.msdia.identity_matched", false);
        identity_span.attribute("recode.pdb.msdia.identity_attempt_count",
                                 static_cast<std::int64_t>(identity_attempts));
        identity_span.result("identity_mismatch");
        open_span.attribute("recode.pdb.msdia.failure_stage", "identity_validation");
        open_span.result("identity_mismatch");
        return std::unexpected(std::move(identity_error));
    }
    load_span.attribute("recode.pdb.msdia.identity_matched", true);
    load_span.result("identity_matched");
    identity_span.attribute("recode.pdb.msdia.identity_matched", true);
    identity_span.attribute("recode.pdb.msdia.identity_attempt_count",
                             static_cast<std::int64_t>(identity_attempts));
    identity_span.result("matched");
    telemetry::Span session_span{"analyzer.pdb.msdia.open_session", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "analyzer"};
    created = result.data_source_->openSession(&result.session_);
    session_span.attribute("recode.pdb.msdia.hresult", static_cast<std::int64_t>(created));
    if (FAILED(created)) {
        session_span.fail("DIA session creation failed");
        open_span.attribute("recode.pdb.msdia.failure_stage", "open_session");
        open_span.result("provider_error");
        result.data_source_->Release();
        result.data_source_ = nullptr;
        return std::unexpected(hresult_error("IDiaDataSource::openSession", created));
    }
    session_span.result("opened");
    telemetry::Span global_span{"analyzer.pdb.msdia.global_scope", telemetry::current_operation_id(),
                                telemetry::SpanKind::internal, "analyzer"};
    IDiaSymbol* global = nullptr;
    created = result.session_->get_globalScope(&global);
    global_span.attribute("recode.pdb.msdia.hresult", static_cast<std::int64_t>(created));
    if (FAILED(created) || global == nullptr) {
        global_span.fail("DIA global scope was unavailable");
        open_span.attribute("recode.pdb.msdia.failure_stage", "global_scope");
        open_span.result("provider_error");
        if (global != nullptr)
            global->Release();
        return std::unexpected(hresult_error("IDiaSession::get_globalScope", created));
    }
    global_span.result("available");
    IDiaEnumSymbols* functions = nullptr;
    created = global->findChildren(SymTagFunction, nullptr, nsNone, &functions);
    if (FAILED(created)) {
        open_span.attribute("recode.pdb.msdia.failure_stage", "function_enumeration_setup");
        open_span.result("provider_error");
        global->Release();
        return std::unexpected(hresult_error("IDiaSymbol::findChildren(function)", created));
    }
    auto function_result = enumerate(functions, true, result.symbols_);
    if (functions != nullptr)
        functions->Release();
    if (!function_result) {
        open_span.attribute("recode.pdb.msdia.failure_stage", "function_enumeration");
        open_span.result("provider_error");
        global->Release();
        return std::unexpected(function_result.error());
    }
    IDiaEnumSymbols* data = nullptr;
    created = global->findChildren(SymTagData, nullptr, nsNone, &data);
    if (SUCCEEDED(created)) {
        auto data_result = enumerate(data, false, result.symbols_);
        if (data != nullptr)
            data->Release();
        if (!data_result) {
            open_span.attribute("recode.pdb.msdia.failure_stage", "data_enumeration");
            open_span.result("provider_error");
            global->Release();
            return std::unexpected(data_result.error());
        }
    }
    global->Release();
    std::sort(result.symbols_.begin(), result.symbols_.end(), [](const MsdiaSymbol& left, const MsdiaSymbol& right) {
        return std::tie(left.virtual_address, left.name) < std::tie(right.virtual_address, right.name);
    });
    open_span.attribute("recode.pdb.msdia.symbol_count", static_cast<std::int64_t>(result.symbols_.size()));
    open_span.attribute("recode.pdb.msdia.function_symbol_count",
                        static_cast<std::int64_t>(std::count_if(result.symbols_.begin(), result.symbols_.end(),
                                                               [](const auto& symbol) { return symbol.function; })));
    open_span.attribute("recode.pdb.msdia.data_symbol_count",
                        static_cast<std::int64_t>(result.symbols_.size()) -
                            static_cast<std::int64_t>(std::count_if(
                                result.symbols_.begin(), result.symbols_.end(),
                                [](const auto& symbol) { return symbol.function; })));
    open_span.result("opened_and_enumerated");
    return result;
#endif
}

/// Releases native DIA and COM ownership.
MsdiaSession::~MsdiaSession() {
#ifdef _WIN32
    release(session_);
    release(data_source_);
    if (com_initialized_)
        CoUninitialize();
#endif
}

/// Transfers native DIA and COM ownership.
MsdiaSession::MsdiaSession(MsdiaSession&& other) noexcept
    : path_(std::move(other.path_)), symbols_(std::move(other.symbols_))
#ifdef _WIN32
      ,
      data_source_(std::exchange(other.data_source_, nullptr)), session_(std::exchange(other.session_, nullptr)),
      com_initialized_(std::exchange(other.com_initialized_, false))
#endif
{
}

/// Transfers native DIA and COM ownership to an existing object.
MsdiaSession& MsdiaSession::operator=(MsdiaSession&& other) noexcept {
    if (this == &other)
        return *this;
#ifdef _WIN32
    release(session_);
    release(data_source_);
    if (com_initialized_)
        CoUninitialize();
#endif
    path_ = std::move(other.path_);
    symbols_ = std::move(other.symbols_);
#ifdef _WIN32
    data_source_ = std::exchange(other.data_source_, nullptr);
    session_ = std::exchange(other.session_, nullptr);
    com_initialized_ = std::exchange(other.com_initialized_, false);
#endif
    return *this;
}

} // namespace recode::pdb::msdia

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;

/// Returns the Windows-only DIA analyzer scheduling contract.
AnalyzerDescriptor PdbMsdiaAnalyzer::descriptor() const {
    return {"PDB MSDIA", 899, {EventKind::memory_added}, {}};
}

/// Applies DIA symbols only after validating their PDB identity against the exact loaded PE.
/// @param context Mutable PE analysis state whose symbol tables receive validated records.
/// @param events Trigger events; this image-scoped provider intentionally examines the current complete symbol source.
/// @param cancellation Cooperative stop request checked before COM setup and during application.
/// @return None; failures are surfaced as explicit provider/identity errors and an unapplied analyzer result.
void PdbMsdiaAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                               CancellationToken& cancellation) {
    // A delta event cannot identify which symbols were invalidated, so the provider consumes one validated full PDB.
    static_cast<void>(events);
    telemetry::Span span{"analyzer.pdb.msdia", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analysis.pdb_msdia.enabled", context.options().pdb_msdia);
    span.attribute("recode.analysis.pdb_msdia.path_configured", !context.options().pdb_path.empty());
    if (!context.options().pdb_msdia) {
        span.result("disabled");
        return;
    }
    if (context.options().pdb_path.empty()) {
        span.attribute("recode.analysis.failure_stage", "path_validation");
        span.result("path_missing");
        telemetry::log(telemetry::Severity::warning, "analyzer", "PDB MSDIA has no configured PDB path",
                       std::array{telemetry::Field{"recode.analysis.result", std::string{"path_missing"}}});
        return;
    }
    if (cancellation.is_cancelled()) {
        span.attribute("recode.analysis.cancelled", true);
        span.result("cancelled_before_open");
        return;
    }
    const auto session = recode::pdb::msdia::MsdiaSession::open(context.options().pdb_path,
                                                                context.image().debug_entries());
    if (!session) {
        span.attribute("recode.analysis.pdb_msdia.identity_match", "rejected_or_unavailable");
        span.attribute("recode.analysis.failure_stage", "identity_or_provider");
        const auto category = recode::pdb::msdia::MsdiaSession::platform_supported()
                                  ? "pdb_identity_or_provider"
                                  : "unsupported_platform";
        span.attribute("recode.analysis.provider_error_category", category);
        span.fail("DIA could not validate or open the configured PDB for the loaded PE");
        span.result("provider_or_identity_error");
        telemetry::log(telemetry::Severity::error, "analyzer",
                       "DIA rejected the PDB or could not open a validated session",
                       std::array{telemetry::Field{"recode.analysis.failure_stage",
                                                   std::string{"identity_or_provider"}},
                                  telemetry::Field{"recode.error.category", std::string{category}}});
        throw std::runtime_error(session.error().message);
    }
    span.attribute("recode.analysis.pdb_msdia.identity_match", "matched");
    std::size_t mapped_symbols{};
    std::size_t unmapped_symbols{};
    std::size_t functions_materialized{};
    std::size_t persisted_function_entries{};
    std::size_t data_materialized{};
    std::size_t records_added{};
    bool cancelled = false;
    const auto& symbols = session->symbols();
    constexpr std::size_t symbol_batch_size{512U};
    for (std::size_t batch_begin{}; batch_begin < symbols.size(); batch_begin += symbol_batch_size) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        const std::size_t remaining_symbols = symbols.size() - batch_begin;
        const std::size_t batch_end = batch_begin +
                                      (remaining_symbols < symbol_batch_size ? remaining_symbols : symbol_batch_size);
        std::vector<Address> function_entries;
        function_entries.reserve(batch_end - batch_begin);
        std::vector<std::optional<std::size_t>> function_flag_index(batch_end - batch_begin);
        for (std::size_t index = batch_begin; index < batch_end; ++index) {
            const auto& symbol = symbols[index];
            if (symbol.function && context.image().find_memory_region(symbol.virtual_address)) {
                function_flag_index[index - batch_begin] = function_entries.size();
                function_entries.push_back(symbol.virtual_address);
            }
        }
        const auto existing_function_flags = context.project_function_entry_flags(function_entries);
        if (!existing_function_flags) {
            span.attribute("recode.analysis.failure_stage", "project_function_entry_lookup");
            span.fail("PDB symbol application could not query persisted function entries");
            throw std::runtime_error(existing_function_flags.error());
        }

        for (std::size_t index = batch_begin; index < batch_end; ++index) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            const auto& symbol = symbols[index];
            if (!context.image().find_memory_region(symbol.virtual_address)) {
                ++unmapped_symbols;
                continue;
            }
            ++mapped_symbols;
            const std::string kind = symbol.function ? "function" : "data";
            // The DIA projection supplies names and extents here but does not expose CodeView's procedure no-return bit.
            records_added += context.add_pdb_symbol(PdbSymbolRecord{symbol.virtual_address, symbol.name, {}, kind,
                                                                     symbol.length, symbol.function, false, false});
            static_cast<void>(context.add_symbol(
                SymbolRecord{symbol.virtual_address, {}, symbol.name, {}, kind, false, true, SymbolSource::imported}));
            if (symbol.function) {
                if (!context.instructions().contains(symbol.virtual_address))
                    static_cast<void>(context.disassemble_flow(symbol.virtual_address));
                const auto flag_index = function_flag_index[index - batch_begin];
                const bool persisted_function = flag_index && (*existing_function_flags)[*flag_index] != 0U;
                if (persisted_function)
                    ++persisted_function_entries;
                if (!context.functions().contains(symbol.virtual_address) && !persisted_function)
                    functions_materialized += context.create_function(symbol.virtual_address, symbol.name) ? 1U : 0U;
                static_cast<void>(context.set_function_name(symbol.virtual_address, symbol.name));
            } else if (symbol.length != 0U) {
                data_materialized += context.add_data(DataObject{symbol.virtual_address, symbol.length, "pdb_data"}) ? 1U : 0U;
            }
        }
        if (cancelled)
            break;
    }
    span.attribute("recode.pdb.msdia.symbol_count", static_cast<std::int64_t>(session->symbols().size()));
    span.attribute("recode.pdb.msdia.mapped_symbol_count", static_cast<std::int64_t>(mapped_symbols));
    span.attribute("recode.pdb.msdia.unmapped_symbol_count", static_cast<std::int64_t>(unmapped_symbols));
    span.attribute("recode.pdb.msdia.records_added", static_cast<std::int64_t>(records_added));
    span.attribute("recode.pdb.msdia.functions_materialized", static_cast<std::int64_t>(functions_materialized));
    span.attribute("recode.pdb.msdia.persisted_function_entries", static_cast<std::int64_t>(persisted_function_entries));
    span.attribute("recode.pdb.msdia.data_materialized", static_cast<std::int64_t>(data_materialized));
    span.attribute("recode.pdb.msdia.cancelled", cancelled);
    span.result(cancelled ? "cancelled" : "applied");
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : mapped_symbols != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", cancelled ? "PDB MSDIA application was cancelled" : "PDB MSDIA symbols were applied",
                   std::array{telemetry::Field{"recode.pdb.msdia.mapped_symbol_count",
                                               static_cast<std::int64_t>(mapped_symbols)},
                              telemetry::Field{"recode.pdb.msdia.unmapped_symbol_count",
                                               static_cast<std::int64_t>(unmapped_symbols)},
                              telemetry::Field{"recode.pdb.msdia.functions_materialized",
                                               static_cast<std::int64_t>(functions_materialized)}});
    if (!cancelled && context.options().create_analysis_bookmarks)
        static_cast<void>(context.add_bookmark(Bookmark{context.image().optional_header().image_base, "PDB MSDIA",
                                                        "DIA provider loaded: " + session->path().string()}));
}

} // namespace recode::analyzer
