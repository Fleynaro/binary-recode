module;

#include <nlohmann/json.hpp>

export module recode.runtime.source_materialization.providers;

// Module purpose: Supplies bounded indexed project/native reads used by source materialization, outside the RPC layer.

import recode.core;
import recode.runtime.decompilation_index.index;
import recode.runtime.source_materialization.file_publisher;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::source_materialization {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Reads one generated file into a bounded request-scoped buffer in the runtime layer.
/// Callers must validate that the path belongs to the selected project before using this primitive.
class GeneratedSourceFileReader final {
public:
    /// Inspects one generated file without reading its contents, while enforcing the same file and size policy as
    /// bounded reads. A missing file is represented by an empty optional.
    [[nodiscard]] static core::Result<std::optional<std::uintmax_t>> inspect_bounded(
        const std::filesystem::path& path, std::uintmax_t maximum_bytes) {
        telemetry::Span span{"source.runtime.file.inspect", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        const auto started_at = std::chrono::steady_clock::now();
        const auto elapsed_us = [started_at] {
            return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - started_at)
                .count();
        };
        span.attribute("recode.source.runtime.file.inspect.maximum_bytes",
                       maximum_bytes <= static_cast<std::uintmax_t>(std::numeric_limits<std::int64_t>::max())
                           ? static_cast<std::int64_t>(maximum_bytes)
                           : std::numeric_limits<std::int64_t>::max());
        const auto fail = [&span, &elapsed_us](core::DiagnosticCode code, std::string message,
                                               std::string_view stage)
            -> core::Result<std::optional<std::uintmax_t>> {
            auto error = core::Error::make(code, std::move(message));
            span.attribute("recode.source.runtime.file.inspect.total_us", elapsed_us());
            span.fail(error, stage);
            return std::unexpected(std::move(error));
        };
        if (path.empty() || maximum_bytes == 0U)
            return fail(core::DiagnosticCode::invalid_argument,
                        "Generated source inspection requires a path and positive byte budget", "invalid_request");

        std::error_code filesystem_error;
        const auto status = std::filesystem::symlink_status(path, filesystem_error);
        if (filesystem_error == std::errc::no_such_file_or_directory) {
            span.attribute("recode.source.runtime.file.inspect.total_us", elapsed_us());
            span.result("missing");
            return std::optional<std::uintmax_t>{};
        }
        if (filesystem_error)
            return fail(core::DiagnosticCode::io_failure,
                        "Unable to inspect generated source: " + filesystem_error.message(), "inspect_file");
        if (!std::filesystem::is_regular_file(status))
            return fail(core::DiagnosticCode::io_failure,
                        "Generated source inspection requires a regular non-symlink file", "reject_non_regular_file");

        filesystem_error.clear();
        const auto file_size = std::filesystem::file_size(path, filesystem_error);
        if (filesystem_error)
            return fail(core::DiagnosticCode::io_failure,
                        "Unable to determine generated source size: " + filesystem_error.message(), "file_size");
        if (file_size > maximum_bytes)
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Generated source exceeds its bounded inspection budget", "size_budget");
        span.attribute("recode.source.runtime.file.inspect.bytes",
                       file_size <= static_cast<std::uintmax_t>(std::numeric_limits<std::int64_t>::max())
                           ? static_cast<std::int64_t>(file_size)
                           : std::numeric_limits<std::int64_t>::max());
        span.attribute("recode.source.runtime.file.inspect.total_us", elapsed_us());
        span.result("inspected");
        return std::optional<std::uintmax_t>{file_size};
    }

    /// Visits one regular file stream only when its exact size fits the caller's explicit byte budget.
    /// The visitor can stop early; the runtime still owns opening the file and rejecting symlink paths.
    template <typename Visitor>
    [[nodiscard]] static core::Result<bool> scan_bounded(const std::filesystem::path& path,
                                                          std::uintmax_t maximum_bytes, Visitor&& visitor) {
        telemetry::Span span{"source.runtime.file.scan", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        const auto started_at = std::chrono::steady_clock::now();
        const auto elapsed_us = [started_at] {
            return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - started_at)
                .count();
        };
        span.attribute("recode.source.runtime.file.scan.maximum_bytes",
                       maximum_bytes <= static_cast<std::uintmax_t>(std::numeric_limits<std::int64_t>::max())
                           ? static_cast<std::int64_t>(maximum_bytes)
                           : std::numeric_limits<std::int64_t>::max());
        const auto fail = [&span, &elapsed_us](core::DiagnosticCode code, std::string message,
                                               std::string_view stage) -> core::Result<bool> {
            auto error = core::Error::make(code, std::move(message));
            span.attribute("recode.source.runtime.file.scan.total_us", elapsed_us());
            span.fail(error, stage);
            return std::unexpected(std::move(error));
        };
        if (path.empty() || maximum_bytes == 0U || !std::invocable<Visitor&, std::istream&>)
            return fail(core::DiagnosticCode::invalid_argument,
                        "Generated source scan requires a path, positive byte budget, and stream visitor",
                        "invalid_request");

        std::error_code filesystem_error;
        const auto status = std::filesystem::symlink_status(path, filesystem_error);
        if (filesystem_error == std::errc::no_such_file_or_directory) {
            span.attribute("recode.source.runtime.file.scan.bytes", std::int64_t{0});
            span.attribute("recode.source.runtime.file.scan.total_us", elapsed_us());
            span.result("missing");
            return false;
        }
        if (filesystem_error)
            return fail(core::DiagnosticCode::io_failure,
                        "Unable to inspect generated source before scanning: " + filesystem_error.message(),
                        "inspect_file");
        if (!std::filesystem::is_regular_file(status))
            return fail(core::DiagnosticCode::io_failure,
                        "Generated source scan requires a regular non-symlink file", "reject_non_regular_file");

        filesystem_error.clear();
        const auto file_size = std::filesystem::file_size(path, filesystem_error);
        if (filesystem_error)
            return fail(core::DiagnosticCode::io_failure,
                        "Unable to determine generated source size: " + filesystem_error.message(), "file_size");
        if (file_size > maximum_bytes ||
            file_size > static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max()))
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Generated source exceeds its bounded scan budget", "size_budget");

        std::ifstream input{path, std::ios::binary};
        if (!input)
            return fail(core::DiagnosticCode::io_failure, "Unable to open generated source for scanning", "open_file");
        try {
            std::invoke(visitor, input);
        } catch (const std::exception& exception) {
            return fail(core::DiagnosticCode::io_failure,
                        "Generated source scan failed: " + std::string{exception.what()}, "scan_callback");
        }
        if (input.bad())
            return fail(core::DiagnosticCode::io_failure, "Generated source failed during bounded scan", "scan_file");
        span.attribute("recode.source.runtime.file.scan.bytes",
                       file_size <= static_cast<std::uintmax_t>(std::numeric_limits<std::int64_t>::max())
                           ? static_cast<std::int64_t>(file_size)
                           : std::numeric_limits<std::int64_t>::max());
        span.attribute("recode.source.runtime.file.scan.total_us", elapsed_us());
        span.result("scanned");
        return true;
    }

    /// Streams one bounded file through a typed parser while keeping file opening and symlink checks in runtime.
    /// The visitor must return the project's standard Result type so parser diagnostics cross this boundary intact.
    template <typename Visitor>
    [[nodiscard]] static auto scan_bounded_result(const std::filesystem::path& path,
                                                  std::uintmax_t maximum_bytes, Visitor&& visitor)
        -> std::invoke_result_t<Visitor&, std::istream&> {
        using ResultType = std::invoke_result_t<Visitor&, std::istream&>;
        static_assert(std::same_as<typename ResultType::error_type, core::Error>);
        std::optional<ResultType> result;
        const auto scanned = scan_bounded(path, maximum_bytes, [&](std::istream& input) {
            result.emplace(std::invoke(visitor, input));
        });
        if (!scanned)
            return std::unexpected(scanned.error());
        if (!*scanned)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                      "Selected generated source file is missing"));
        if (!result)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unknown,
                                                      "Bounded generated source parser returned no result"));
        return std::move(*result);
    }

    /// Reads a regular file only when its exact size fits the caller's explicit byte budget.
    /// A missing file is a successful empty optional; I/O and budget failures remain typed diagnostics.
    [[nodiscard]] static core::Result<std::optional<std::string>> read_bounded(
        const std::filesystem::path& path, std::uintmax_t maximum_bytes) {
        telemetry::Span span{"source.runtime.file.read", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        const auto started_at = std::chrono::steady_clock::now();
        const auto elapsed_us = [started_at] {
            return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - started_at)
                .count();
        };
        span.attribute("recode.source.runtime.file.read.maximum_bytes",
                       maximum_bytes <= static_cast<std::uintmax_t>(std::numeric_limits<std::int64_t>::max())
                           ? static_cast<std::int64_t>(maximum_bytes)
                           : std::numeric_limits<std::int64_t>::max());
        const auto fail = [&span, &elapsed_us](core::DiagnosticCode code, std::string message,
                                               std::string_view stage)
            -> core::Result<std::optional<std::string>> {
            auto error = core::Error::make(code, std::move(message));
            span.attribute("recode.source.runtime.file.read.total_us", elapsed_us());
            span.fail(error, stage);
            return std::unexpected(std::move(error));
        };
        if (path.empty() || maximum_bytes == 0U)
            return fail(core::DiagnosticCode::invalid_argument,
                        "Generated source read requires a path and positive byte budget", "invalid_request");

        std::error_code filesystem_error;
        const auto status = std::filesystem::symlink_status(path, filesystem_error);
        if (filesystem_error == std::errc::no_such_file_or_directory) {
            span.attribute("recode.source.runtime.file.read.bytes", std::int64_t{0});
            span.attribute("recode.source.runtime.file.read.total_us", elapsed_us());
            span.result("missing");
            return std::optional<std::string>{};
        }
        if (filesystem_error)
            return fail(core::DiagnosticCode::io_failure,
                        "Unable to inspect generated source before reading: " + filesystem_error.message(),
                        "inspect_file");
        if (!std::filesystem::is_regular_file(status))
            return fail(core::DiagnosticCode::io_failure,
                        "Generated source read requires a regular non-symlink file", "reject_non_regular_file");

        filesystem_error.clear();
        const auto file_size = std::filesystem::file_size(path, filesystem_error);
        if (filesystem_error)
            return fail(core::DiagnosticCode::io_failure,
                        "Unable to determine generated source size: " + filesystem_error.message(), "file_size");
        if (file_size > maximum_bytes || file_size > std::numeric_limits<std::size_t>::max() ||
            file_size > static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max()))
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Generated source exceeds its bounded read budget", "size_budget");

        std::ifstream input{path, std::ios::binary};
        if (!input)
            return fail(core::DiagnosticCode::io_failure, "Unable to open generated source for reading",
                        "open_file");
        std::string contents(static_cast<std::size_t>(file_size), '\0');
        if (!contents.empty()) {
            input.read(contents.data(), static_cast<std::streamsize>(contents.size()));
            if (input.gcount() != static_cast<std::streamsize>(contents.size()))
                return fail(core::DiagnosticCode::io_failure,
                            "Generated source changed or ended during its bounded read", "read_file");
        }
        span.attribute("recode.source.runtime.file.read.bytes", static_cast<std::int64_t>(contents.size()));
        span.attribute("recode.source.runtime.file.read.total_us", elapsed_us());
        span.result("read");
        return std::optional<std::string>{std::move(contents)};
    }
};


inline constexpr std::size_t maximum_source_masm_data_object_count{131'072U};
inline constexpr std::size_t maximum_source_masm_section_reference_rows{1'048'576U};

/// Returns whether a reference describes a frame slot or register rather than addressable program memory.
/// MASM renders these locations directly in operands such as `[RSP + offset]`; they must not enter symbol lookup.
[[nodiscard]] inline bool is_stack_or_register_masm_reference(const core::Reference& reference) noexcept {
    return reference.kind == core::ReferenceKind::stack ||
           reference.location_kind == core::ReferenceLocationKind::stack ||
           reference.location_kind == core::ReferenceLocationKind::register_location;
}

/// Bounded source-address reference capture used by the runtime MASM input provider.
struct SourceMasmReferenceCapture final {
    std::map<core::Address, std::vector<core::Reference>> references_by_address;
    std::vector<std::string> target_entity_ids;
    std::size_t unique_source_address_count{};
    std::size_t page_count{};
    std::size_t reference_count{};
};

/// Work counters for the bounded callback stream returned by the MASM Listing provider.
struct SourceMasmListingCaptureStats final {
    std::size_t body_range_count{};
    std::size_t page_count{};
    std::size_t instruction_count{};
    std::size_t instruction_byte_count{};
};

/// Work counters for the bounded selected-DataObject page stream used by standalone MASM sections.
struct SourceMasmDataObjectCaptureStats final {
    std::size_t page_count{};
    std::size_t object_count{};
    std::size_t clipped_object_count{};
};

/// Work counters for the bounded keyset stream of references originating in one MASM data section.
struct SourceMasmRangeReferenceCaptureStats final {
    std::size_t page_count{};
    std::size_t reference_row_count{};
};

/// An existing imported data symbol whose address lies in one initialized MASM section.
struct SourceMasmImportedGlobal final {
    std::string entity_id;
    core::Address address;
    std::string symbol_name;
};

/// Bounded data/label symbols and import names captured from one initialized MASM section.
struct SourceMasmSectionSymbolCapture final {
    std::vector<std::pair<std::string, core::Address>> symbols_by_identity;
    std::vector<SourceMasmImportedGlobal> imported_globals;
    std::size_t page_count{};
};

/// Layout-selected function definitions for one MASM companion, in persisted file-member order.
struct SourceMasmFunctionSelection final {
    core::GeneratedSourceFile layout;
    std::vector<std::string> function_ids;
};

/// Function snapshots selected from one generated document for a bounded source-map request.
struct SourceMapFunctionSelection final {
    std::vector<core::FunctionSnapshot> functions;
    std::size_t function_batch_count{};
};

/// Runtime-captured candidate facts for one bounded structure-method selection.
struct SourceStructureMethodCandidates final {
    std::vector<core::FunctionSnapshot> functions;
    std::vector<core::DataTypeDescriptor> first_parameter_types;
    std::size_t dependency_candidate_count{};
    std::size_t dependency_page_count{};
    std::size_t function_snapshot_batch_count{};
    std::size_t type_descriptor_batch_count{};
    std::uint64_t indexed_revision{};
    core::SourceDependencyCoverage coverage{core::SourceDependencyCoverage::unknown};
};

/// Existing ownership snapshots for the bounded files affected by structure-method grouping.
struct SourceStructureMethodFileOwners final {
    std::vector<core::SourceMaterializationGeneratedSourceMemberOwner> member_owners;
    std::vector<core::GeneratedSourceFile> existing_files;
    std::size_t owner_query_batch_count{};
    std::size_t file_query_batch_count{};
};

/// Indexed generated-file owner for a requested/canonical global identity pair.
struct GeneratedGlobalFileOwnerSelection final {
    std::optional<core::GeneratedSourceFile> owner;
    std::string owner_member_id;
};

/// Runtime-owned bounded query adapter used while the RPC endpoint assembles a MASM input.
/// Query access stays here so transport code can be migrated in small slices without exposing SQLite/query shape.
class ProjectSourceMaterializationQueryProvider final {
public:
    explicit ProjectSourceMaterializationQueryProvider(
        std::shared_ptr<const core::contracts::IProjectQuery> query,
        std::shared_ptr<const core::contracts::ISourceMaterializationRuntimeAccess> runtime_access = {})
        : query_(std::move(query)), runtime_access_(std::move(runtime_access)) {}

    [[nodiscard]] core::Revision current_revision() const { return query_->current_revision(); }
    [[nodiscard]] auto generated_source_file(std::string_view id) const {
        return query_->generated_source_file(id);
    }
    [[nodiscard]] auto generated_source_file_by_path(std::string_view relative_path) const {
        return query_->generated_source_file_by_path(relative_path);
    }
    [[nodiscard]] auto generated_source_file_for_member(core::GeneratedSourceEntityKind kind,
                                                        std::string_view entity_id,
                                                        core::GeneratedSourceEntityRole role) const {
        telemetry::Span span{"source.provider.generated_source_owner", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.entity_id_bytes", static_cast<std::int64_t>(entity_id.size()));
        auto owner = query_->generated_source_file_for_member(kind, entity_id, role);
        if (!owner)
            span.fail(owner.error(), "owner_lookup_failed");
        else
            span.result(owner->has_value() ? "owner_found" : "owner_missing");
        return owner;
    }
    /// Resolves an existing owner by the requested identity, then by its current canonical alias.
    [[nodiscard]] core::Result<GeneratedGlobalFileOwnerSelection> generated_global_file_owner(
        std::string_view requested_id, std::string_view canonical_id) const {
        telemetry::Span span{"source.provider.generated_global_file_owner", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.requested_id_bytes",
                       static_cast<std::int64_t>(requested_id.size()));
        span.attribute("recode.source.provider.canonical_id_bytes",
                       static_cast<std::int64_t>(canonical_id.size()));
        if (!query_ || requested_id.empty() || requested_id.size() > 512U || canonical_id.size() > 512U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Global source owner lookup requires bounded identities");
            span.fail(error, "invalid_identity");
            return std::unexpected(std::move(error));
        }
        GeneratedGlobalFileOwnerSelection selection;
        selection.owner_member_id = std::string{requested_id};
        auto requested = query_->generated_source_file_for_member(
            core::GeneratedSourceEntityKind::global, requested_id,
            core::GeneratedSourceEntityRole::declaration);
        if (!requested) {
            span.fail(requested.error(), "requested_owner_lookup_failed");
            return std::unexpected(requested.error());
        }
        if (requested->has_value()) {
            selection.owner = requested->value();
            span.result("requested_owner_found");
            return selection;
        }
        if (canonical_id.empty() || canonical_id == requested_id) {
            span.result("owner_missing");
            return selection;
        }
        auto canonical = query_->generated_source_file_for_member(
            core::GeneratedSourceEntityKind::global, canonical_id,
            core::GeneratedSourceEntityRole::declaration);
        if (!canonical) {
            span.fail(canonical.error(), "canonical_owner_lookup_failed");
            return std::unexpected(canonical.error());
        }
        if (canonical->has_value()) {
            selection.owner = canonical->value();
            selection.owner_member_id = std::string{canonical_id};
            span.result("canonical_owner_found");
        } else {
            span.result("owner_missing");
        }
        return selection;
    }

    /// Recovers artifact-only global descriptors through the reverse-use index and current durable presentations.
    /// Candidate functions are scanned round-robin across requested globals, with a 128-artifact / 64 MiB
    /// request budget and 16-function identity pages. This keeps later global IDs from being starved by a single
    /// high-fanout dependency while bounding disk reads, JSON parsing, and transient source data.
    [[nodiscard]] core::Result<std::map<std::string, core::GeneratedGlobalSymbol>>
    recover_global_symbols_from_durable_artifacts(std::span<const std::string> symbol_ids) const {
        constexpr std::uint32_t dependency_page_size{16U};
        constexpr std::size_t maximum_owner_artifact_reads{128U};
        constexpr std::size_t maximum_artifact_bytes{64U * 1024U * 1024U};
        telemetry::Span span{"source.provider.recover_global_symbols_from_artifacts", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.requested_symbol_count", static_cast<std::int64_t>(symbol_ids.size()));
        const auto fail = [&span](core::Error error, std::string_view stage)
            -> core::Result<std::map<std::string, core::GeneratedGlobalSymbol>> {
            span.fail(error, stage);
            return std::unexpected(std::move(error));
        };
        if (!runtime_access_ || symbol_ids.size() > core::contracts::maximum_project_model_symbol_descriptor_lookup_count)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Durable global recovery requires runtime access and a bounded identity set"),
                        "invalid_request");

        const auto parse_global = [](const nlohmann::json& value)
            -> std::optional<core::GeneratedGlobalSymbol> {
            if (!value.is_object())
                return std::nullopt;
            const auto id = value.find("id");
            const auto name = value.find("name");
            const auto type_id = value.find("typeId");
            const auto space = value.find("space");
            const auto address_value = value.find("address");
            const auto size_value = value.find("size");
            if (id == value.end() || !id->is_string() || id->get_ref<const std::string&>().empty() ||
                name == value.end() || !name->is_string() || name->get_ref<const std::string&>().empty() ||
                type_id == value.end() || !type_id->is_string() || space == value.end() || !space->is_string() ||
                space->get_ref<const std::string&>().empty() || address_value == value.end() ||
                !address_value->is_string() || size_value == value.end() || !size_value->is_number_integer())
                return std::nullopt;

            std::uint64_t size{};
            if (size_value->is_number_unsigned())
                size = size_value->get<std::uint64_t>();
            else {
                const auto signed_size = size_value->get<std::int64_t>();
                if (signed_size < 0)
                    return std::nullopt;
                size = static_cast<std::uint64_t>(signed_size);
            }
            if (size > std::numeric_limits<std::uint32_t>::max())
                return std::nullopt;

            const auto& address_text = address_value->get_ref<const std::string&>();
            std::uint64_t address{};
            const auto [end, error] =
                std::from_chars(address_text.data(), address_text.data() + address_text.size(), address);
            if (error != std::errc{} || end != address_text.data() + address_text.size())
                return std::nullopt;

            std::string namespace_name;
            if (const auto namespace_value = value.find("namespaceName");
                namespace_value != value.end() && namespace_value->is_string())
                namespace_name = namespace_value->get<std::string>();
            return core::GeneratedGlobalSymbol{id->get<std::string>(), name->get<std::string>(),
                                               type_id->get<std::string>(), space->get<std::string>(), address,
                                               static_cast<std::uint32_t>(size), std::move(namespace_name)};
        };

        struct GlobalOwnerCursor {
            std::string symbol_id;
            std::optional<std::string> after_function_id;
            std::vector<std::string> function_identities;
            std::size_t next_function_index{};
        };

        std::map<std::string, core::GeneratedGlobalSymbol> recovered;
        std::unordered_set<std::string> requested_global_ids;
        requested_global_ids.reserve(symbol_ids.size());
        std::vector<GlobalOwnerCursor> cursors;
        cursors.reserve(symbol_ids.size());
        for (const auto& symbol_id : symbol_ids) {
            // Reverse dependency keys are canonical symbol identities, not necessarily synthetic addresses.
            if (symbol_id.empty() || !requested_global_ids.insert(symbol_id).second)
                continue;
            cursors.push_back(GlobalOwnerCursor{.symbol_id = symbol_id});
        }

        // Native artifacts are available before an RPC presentation is constructed. Resolve the
        // requested canonical identities to exact storage addresses once, rather than querying
        // symbols for every owner function or guessing the object width from a const-space address.
        using AddressKey = std::pair<std::string, std::uint64_t>;
        std::map<AddressKey, std::vector<core::GeneratedGlobalSymbol>> requested_storage;
        if (query_ && !symbol_ids.empty()) {
            const auto symbols = query_->symbols_by_identity_checked(symbol_ids);
            if (!symbols)
                return fail(symbols.error(), "global_identity_lookup_failed");
            for (const auto& symbol : *symbols) {
                if (!symbol.address || symbol.name.empty() || !requested_global_ids.contains(symbol.id.value()) ||
                    (symbol.kind != core::SymbolKind::data && symbol.kind != core::SymbolKind::label))
                    continue;
                const auto& address = *symbol.address;
                requested_storage[{address.space.name(), address.offset}].push_back(
                    {symbol.id.value(), symbol.name, {}, address.space.name(), address.offset, 0U,
                     symbol.namespace_name, symbol.namespace_id});
            }
        }
        for (const auto& id : requested_global_ids) {
            constexpr std::string_view prefix{"global."};
            const auto marker = id.rfind(".0x");
            if (!id.starts_with(prefix) || marker == std::string::npos || marker <= prefix.size())
                continue;
            const auto digits = std::string_view{id}.substr(marker + 3U);
            std::uint64_t address{};
            const auto parsed = std::from_chars(digits.data(), digits.data() + digits.size(), address, 16);
            if (parsed.ec != std::errc{} || parsed.ptr != digits.data() + digits.size())
                continue;
            auto space = id.substr(prefix.size(), marker - prefix.size());
            requested_storage[{space, address}].push_back({id, {}, {}, space, address, 0U, {}});
        }
        const auto merge_fact = [&](core::GeneratedGlobalSymbol global) {
            const auto existing = recovered.find(global.id);
            if (existing == recovered.end()) {
                recovered.emplace(global.id, std::move(global));
                return;
            }
            auto& current = existing->second;
            if (current.space != global.space || current.address != global.address)
                return;
            if (current.type_id.empty() && !global.type_id.empty())
                current = std::move(global);
            else if (current.type_id.empty() && global.type_id.empty())
                current.size = std::max(current.size, global.size);
            else if (current.size == 0U && current.type_id == global.type_id)
                current.size = global.size;
        };

        std::size_t dependency_page_count{};
        std::size_t owner_artifact_reads{};
        std::size_t artifact_bytes{};
        std::optional<std::uint64_t> indexed_revision;
        const auto load_next_page = [&](GlobalOwnerCursor& cursor) -> core::Result<bool> {
            const auto previous_cursor = cursor.after_function_id;
            const auto page = runtime_access_->source_dependent_functions(
                {core::SourceDependencyEntityKind::global_symbol, cursor.symbol_id,
                 {}},
                previous_cursor.value_or(std::string{}), dependency_page_size);
            if (!page)
                return std::unexpected(page.error());
            ++dependency_page_count;
            if (indexed_revision && *indexed_revision != page->indexed_revision)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Global dependency index revision changed during recovery"));
            indexed_revision = page->indexed_revision;
            if (page->function_identities.size() > dependency_page_size)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Global dependency index exceeded the requested page size"));

            std::string previous_identity = previous_cursor.value_or(std::string{});
            for (const auto& function_id : page->function_identities) {
                if (function_id.empty() || function_id.size() > 512U ||
                    (!previous_identity.empty() && function_id <= previous_identity))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "Global dependency index returned an invalid cursor page"));
                previous_identity = function_id;
            }
            if (page->next_cursor &&
                (page->next_cursor->empty() || page->next_cursor->size() > 512U ||
                 page->function_identities.empty() ||
                 (previous_cursor && *page->next_cursor <= *previous_cursor) ||
                 *page->next_cursor < page->function_identities.back()))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Global dependency index returned a non-advancing continuation"));

            cursor.function_identities = page->function_identities;
            cursor.next_function_index = 0U;
            cursor.after_function_id = page->next_cursor;
            return !cursor.function_identities.empty();
        };

        for (auto& cursor : cursors) {
            const auto first_page = load_next_page(cursor);
            if (!first_page)
                return fail(first_page.error(), "dependency_page_failed");
        }

        std::unordered_set<std::string> scanned_function_ids;
        scanned_function_ids.reserve(maximum_owner_artifact_reads);
        bool artifact_byte_budget_exhausted{};
        while (owner_artifact_reads < maximum_owner_artifact_reads && !artifact_byte_budget_exhausted) {
            bool made_progress{};
            for (auto& cursor : cursors) {
                const auto already_typed = [&] {
                    return std::ranges::all_of(requested_global_ids, [&recovered](const auto& id) {
                        const auto found = recovered.find(id);
                        return found != recovered.end() && !found->second.type_id.empty() && found->second.size != 0U;
                    });
                };
                if (already_typed())
                    break;

                if (cursor.next_function_index >= cursor.function_identities.size()) {
                    if (!cursor.after_function_id)
                        continue;
                    const auto next_page = load_next_page(cursor);
                    if (!next_page)
                        return fail(next_page.error(), "dependency_page_failed");
                    if (!*next_page)
                        continue;
                }
                if (cursor.next_function_index >= cursor.function_identities.size())
                    continue;

                const auto& function_id = cursor.function_identities[cursor.next_function_index++];
                made_progress = true;
                if (!scanned_function_ids.insert(function_id).second)
                    continue;

                ++owner_artifact_reads;
                const auto artifact = runtime_access_->source_durable_artifact_json(function_id);
                if (!artifact)
                    return fail(artifact.error(), "durable_artifact_read_failed");
                if (!artifact->has_value())
                    continue;
                artifact_bytes += artifact->value().size();
                if (artifact->value().size() > maximum_artifact_bytes || artifact_bytes > maximum_artifact_bytes) {
                    artifact_byte_budget_exhausted = true;
                    break;
                }
                nlohmann::json envelope;
                try {
                    envelope = nlohmann::json::parse(artifact->value());
                } catch (const nlohmann::json::exception&) {
                    return fail(core::Error::make(core::DiagnosticCode::io_failure,
                                                  "A durable generated-global owner artifact is malformed"),
                                "malformed_durable_artifact");
                }
                const auto presentation = envelope.find("rpcArtifact");
                if (presentation != envelope.end() && presentation->is_object()) {
                    const auto globals = presentation->find("globals");
                    if (globals != presentation->end() && globals->is_array())
                        for (const auto& value : *globals)
                            if (auto global = parse_global(value);
                                global && requested_global_ids.contains(global->id))
                                merge_fact(std::move(*global));
                }
                // A source-only worker may never have generated rpcArtifact. Native RAM varnodes
                // still prove the accessed width at an exact object address. Ignore const-space
                // addresses, unnamed temporaries, and interior addresses.
                const auto build_input = envelope.find("rpcBuildInput");
                if (build_input != envelope.end() && build_input->is_object() && !requested_storage.empty()) {
                    const auto varnodes = build_input->find("varnodes");
                    if (varnodes != build_input->end() && varnodes->is_array())
                        for (const auto& value : *varnodes) {
                            if (!value.is_object())
                                continue;
                            const auto space = value.find("space");
                            if (space == value.end() || !space->is_string() ||
                                space->get_ref<const std::string&>() != "ram")
                                continue;
                            const auto offset = value.find("offset");
                            const auto name = value.find("name");
                            const auto width = value.find("size");
                            if (offset == value.end() || !offset->is_string() ||
                                name == value.end() || !name->is_string() || name->get_ref<const std::string&>().empty() ||
                                width == value.end() || !width->is_number_integer())
                                continue;
                            const auto& digits = offset->get_ref<const std::string&>();
                            std::uint64_t address{};
                            const auto parsed = std::from_chars(digits.data(), digits.data() + digits.size(), address);
                            if (parsed.ec != std::errc{} || parsed.ptr != digits.data() + digits.size())
                                continue;
                            const auto selected = requested_storage.find({"ram", address});
                            if (selected == requested_storage.end())
                                continue;
                            const auto size = width->get<std::uint64_t>();
                            if (size == 0U || size > std::numeric_limits<std::uint32_t>::max())
                                continue;
                            for (auto global : selected->second) {
                                if (global.name.empty())
                                    global.name = name->get<std::string>();
                                global.size = static_cast<std::uint32_t>(size);
                                merge_fact(std::move(global));
                            }
                        }
                }
                if (owner_artifact_reads >= maximum_owner_artifact_reads)
                    break;
            }
            if (!made_progress)
                break;
        }
        span.attribute("recode.source.provider.dependency_pages", static_cast<std::int64_t>(dependency_page_count));
        span.attribute("recode.source.provider.owner_artifact_reads", static_cast<std::int64_t>(owner_artifact_reads));
        span.attribute("recode.source.provider.artifact_bytes", static_cast<std::int64_t>(artifact_bytes));
        span.attribute("recode.source.provider.recovered_symbol_count", static_cast<std::int64_t>(recovered.size()));
        const auto typed_symbol_count = static_cast<std::size_t>(std::ranges::count_if(
            recovered, [](const auto& entry) { return !entry.second.type_id.empty(); }));
        span.attribute("recode.source.provider.typed_symbol_count",
                       static_cast<std::int64_t>(typed_symbol_count));
        span.attribute("recode.source.provider.read_budget_exhausted",
                       owner_artifact_reads >= maximum_owner_artifact_reads || artifact_byte_budget_exhausted);
        span.result(requested_global_ids.empty()
                        ? "no_requested_globals"
                        : typed_symbol_count == requested_global_ids.size()
                              ? "all_requested_types_recovered"
                              : recovered.empty() ? "no_artifact_facts" : "partial_artifact_facts");
        return recovered;
    }

    [[nodiscard]] auto function_candidates_containing(core::Address address) const {
        telemetry::Span span{"source.provider.functions_containing", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.address_space", address.space.name());
        auto candidates = query_->function_candidates_containing(address);
        if (!candidates)
            span.fail(candidates.error(), "function_candidates_lookup_failed");
        else {
            span.attribute("recode.source.provider.function_count",
                           static_cast<std::int64_t>(candidates->size()));
            span.result("indexed_function_candidates_loaded");
        }
        return candidates;
    }
    [[nodiscard]] auto function_snapshots_by_identity(std::span<const std::string> ids) const {
        return query_->function_snapshots_by_identity(ids);
    }

    /// Resolves reverse type-use pages and their first-parameter descriptors through bounded runtime reads.
    [[nodiscard]] core::Result<SourceStructureMethodCandidates> load_structure_method_candidates(
        std::string_view structure_type_id, std::size_t maximum_candidates = 10000U) const {
        constexpr std::size_t maximum_candidate_count{10000U};
        constexpr std::uint32_t dependency_page_size{500U};
        constexpr std::size_t function_batch_size{core::contracts::maximum_function_snapshot_identity_batch_size};
        constexpr std::size_t type_batch_size{
            core::contracts::maximum_project_model_type_descriptor_lookup_count};
        telemetry::Span span{"source.provider.structure_method_candidates", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.structure_type_id", structure_type_id);
        const auto fail = [&span](core::Error error, std::string_view result)
            -> core::Result<SourceStructureMethodCandidates> {
            span.fail(error, result);
            return std::unexpected(std::move(error));
        };
        if (!query_ || !runtime_access_ || structure_type_id.empty() || structure_type_id.size() > 4096U ||
            maximum_candidates == 0U || maximum_candidates > maximum_candidate_count) {
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Structure-method capture requires a project, type identity, and a candidate budget up to 10,000"),
                        "invalid_request");
        }

        SourceStructureMethodCandidates captured;
        const auto project_revision = query_->current_revision().value;
        std::vector<std::string> function_ids;
        function_ids.reserve(std::min(maximum_candidates, static_cast<std::size_t>(dependency_page_size)));
        std::optional<std::string> after_function_id;
        std::optional<core::SourceDependencyCoverage> observed_coverage;
        do {
            const auto previous_cursor = after_function_id;
            const auto page = runtime_access_->source_dependent_functions(
                {core::SourceDependencyEntityKind::data_type, std::string{structure_type_id}, {}},
                after_function_id.value_or(std::string{}), dependency_page_size);
            if (!page)
                return fail(page.error(), "dependency_page_failed");
            if (page->indexed_revision != project_revision)
                return fail(core::Error::make(
                                core::DiagnosticCode::conflict,
                                std::format("Type-use index revision {} does not match project revision {}",
                                            page->indexed_revision, project_revision)),
                            "dependency_revision_mismatch");
            if (observed_coverage && *observed_coverage != page->coverage)
                return fail(core::Error::make(core::DiagnosticCode::conflict,
                                              "Type-use index coverage changed during candidate capture"),
                            "dependency_coverage_changed");
            observed_coverage = page->coverage;
            if (page->function_identities.size() > maximum_candidates - function_ids.size())
                return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "Structure-method collection exceeds its 10,000 type-use candidate limit"),
                            "candidate_budget_exceeded");
            const auto previous_cursor_value = previous_cursor.value_or(std::string{});
            std::string_view previous_identity{previous_cursor_value};
            for (const auto& id : page->function_identities) {
                if (id.empty() || id.size() > 512U || (!previous_identity.empty() && id <= previous_identity))
                    return fail(core::Error::make(core::DiagnosticCode::conflict,
                                                  "Type-use index returned an invalid or non-advancing function identity"),
                                "invalid_dependency_cursor");
                function_ids.push_back(id);
                previous_identity = id;
            }
            ++captured.dependency_page_count;
            after_function_id = page->next_cursor;
            if (after_function_id &&
                (after_function_id->empty() || after_function_id->size() > 512U ||
                 page->function_identities.empty() ||
                 (previous_cursor && *after_function_id <= *previous_cursor) ||
                 *after_function_id < page->function_identities.back()))
                return fail(core::Error::make(core::DiagnosticCode::conflict,
                                              "Type-use index returned a non-advancing continuation"),
                            "invalid_dependency_cursor");
        } while (after_function_id.has_value());

        captured.dependency_candidate_count = function_ids.size();
        captured.indexed_revision = project_revision;
        captured.coverage = observed_coverage.value_or(core::SourceDependencyCoverage::unknown);
        captured.functions.reserve(function_ids.size());
        std::unordered_set<std::string> loaded_function_ids;
        loaded_function_ids.reserve(function_ids.size());
        std::unordered_set<std::string> first_parameter_type_ids;
        first_parameter_type_ids.reserve(function_ids.size());
        for (std::size_t offset{}; offset < function_ids.size(); offset += function_batch_size) {
            const auto count = std::min(function_batch_size, function_ids.size() - offset);
            const auto batch = std::span<const std::string>{function_ids}.subspan(offset, count);
            auto functions = query_->function_snapshots_by_identity(batch);
            if (!functions)
                return fail(functions.error(), "function_snapshot_query_failed");
            if (functions->size() != count)
                return fail(core::Error::make(core::DiagnosticCode::conflict,
                                              "Type-use index references a function missing from the project query"),
                            "function_snapshot_missing");
            for (auto& function : *functions) {
                const auto& id = function.key.entity.value();
                if (std::ranges::find(batch, id) == batch.end() || !loaded_function_ids.emplace(id).second)
                    return fail(core::Error::make(core::DiagnosticCode::conflict,
                                                  "Function query returned a duplicate or out-of-batch identity"),
                                "function_snapshot_identity_mismatch");
                if (function.signature && !function.signature->parameters.empty()) {
                    const auto& type_id = function.signature->parameters.front().type.value();
                    if (!type_id.empty())
                        first_parameter_type_ids.emplace(type_id);
                }
                captured.functions.push_back(std::move(function));
            }
            ++captured.function_snapshot_batch_count;
        }

        std::vector<std::string> type_ids;
        type_ids.reserve(first_parameter_type_ids.size());
        for (const auto& id : first_parameter_type_ids)
            type_ids.push_back(id);
        captured.first_parameter_types.reserve(type_ids.size());
        for (std::size_t offset{}; offset < type_ids.size(); offset += type_batch_size) {
            const auto count = std::min(type_batch_size, type_ids.size() - offset);
            auto types = query_->data_types_by_identity_checked(
                std::span<const std::string>{type_ids}.subspan(offset, count));
            if (!types)
                return fail(types.error(), "parameter_type_query_failed");
            captured.first_parameter_types.insert(captured.first_parameter_types.end(),
                                                  std::make_move_iterator(types->begin()),
                                                  std::make_move_iterator(types->end()));
            ++captured.type_descriptor_batch_count;
        }

        span.attribute("recode.source.provider.project_revision", static_cast<std::int64_t>(project_revision));
        span.attribute("recode.source.provider.index_coverage", static_cast<std::int64_t>(captured.coverage));
        span.attribute("recode.source.provider.dependency_page_count",
                       static_cast<std::int64_t>(captured.dependency_page_count));
        span.attribute("recode.source.provider.candidate_count",
                       static_cast<std::int64_t>(captured.dependency_candidate_count));
        span.attribute("recode.source.provider.function_snapshot_batch_count",
                       static_cast<std::int64_t>(captured.function_snapshot_batch_count));
        span.attribute("recode.source.provider.type_descriptor_batch_count",
                       static_cast<std::int64_t>(captured.type_descriptor_batch_count));
        span.result("bounded_candidates_captured");
        return captured;
    }

    /// Captures selected-member owners and their prior physical-file layouts through bounded indexed batches.
    /// The 256-file cap matches the service's maximum synchronous ownership mutation budget.
    [[nodiscard]] core::Result<SourceStructureMethodFileOwners> capture_structure_method_file_owners(
        std::span<const core::GeneratedSourceFileMember> selected_members, std::string_view target_header_file_id,
        std::string_view target_implementation_file_id) const {
        constexpr std::size_t maximum_function_count{9000U};
        constexpr std::size_t maximum_member_count{maximum_function_count * 2U + 1U};
        constexpr std::size_t maximum_affected_files{256U};
        constexpr std::size_t owner_batch_size{
            core::contracts::maximum_generated_source_member_owner_batch_size};
        constexpr std::size_t file_batch_size{
            core::contracts::maximum_generated_source_file_identity_batch_size};
        telemetry::Span span{"source.provider.structure_method_file_owners", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.selected_member_count",
                       static_cast<std::int64_t>(selected_members.size()));
        const auto fail = [&span](core::Error error, std::string_view result)
            -> core::Result<SourceStructureMethodFileOwners> {
            span.fail(error, result);
            return std::unexpected(std::move(error));
        };
        if (!query_ || selected_members.empty() || selected_members.size() > maximum_member_count ||
            target_header_file_id.empty() || target_header_file_id.size() > 512U ||
            target_implementation_file_id.empty() || target_implementation_file_id.size() > 512U ||
            target_header_file_id == target_implementation_file_id)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Structure-method owner capture requires bounded members and distinct target files"),
                        "invalid_request");

        std::set<core::GeneratedSourceFileMember> unique_members;
        for (const auto& member : selected_members)
            if (member.entity_id.empty() || member.entity_id.size() > 512U ||
                !unique_members.emplace(member).second)
                return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                              "Structure-method owner capture contains an invalid or duplicate member"),
                            "invalid_member_set");

        SourceStructureMethodFileOwners captured;
        captured.member_owners.reserve(selected_members.size());
        std::set<core::GeneratedSourceFileMember> observed_owner_members;
        std::set<std::string, std::less<>> old_file_ids;
        for (std::size_t offset{}; offset < selected_members.size(); offset += owner_batch_size) {
            const auto count = std::min(owner_batch_size, selected_members.size() - offset);
            const auto batch = selected_members.subspan(offset, count);
            const auto owners = query_->generated_source_member_owners(batch);
            if (!owners)
                return fail(owners.error(), "owner_query_failed");
            for (const auto& owner : *owners) {
                if (std::ranges::find(batch, owner.member) == batch.end() || owner.file_id.empty() ||
                    owner.file_id.size() > 512U || !observed_owner_members.emplace(owner.member).second)
                    return fail(core::Error::make(core::DiagnosticCode::conflict,
                                                  "Generated-source owner query returned an invalid or duplicate member"),
                                "owner_identity_mismatch");
                captured.member_owners.push_back({owner.member, owner.file_id, owner.relative_path});
                if (owner.file_id != target_header_file_id && owner.file_id != target_implementation_file_id)
                    old_file_ids.emplace(owner.file_id);
            }
            ++captured.owner_query_batch_count;
            if (old_file_ids.size() > maximum_affected_files)
                return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "Structure-method collection affects more than 256 existing files"),
                            "affected_file_budget_exceeded");
        }

        captured.existing_files.reserve(old_file_ids.size());
        std::set<std::string, std::less<>> observed_file_ids;
        std::vector<std::string> ordered_file_ids(old_file_ids.begin(), old_file_ids.end());
        for (std::size_t offset{}; offset < ordered_file_ids.size(); offset += file_batch_size) {
            const auto count = std::min(file_batch_size, ordered_file_ids.size() - offset);
            const auto batch = std::span<const std::string>{ordered_file_ids}.subspan(offset, count);
            const auto files = query_->generated_source_files_by_identity(batch);
            if (!files)
                return fail(files.error(), "file_layout_query_failed");
            for (const auto& file : *files) {
                if (std::ranges::find(batch, file.id) == batch.end() || !observed_file_ids.emplace(file.id).second)
                    return fail(core::Error::make(core::DiagnosticCode::conflict,
                                                  "Generated-source file query returned an invalid or duplicate owner"),
                                "file_identity_mismatch");
                captured.existing_files.push_back(file);
            }
            ++captured.file_query_batch_count;
        }
        if (observed_file_ids.size() != old_file_ids.size())
            return fail(core::Error::make(core::DiagnosticCode::conflict,
                                          "Generated-source owner references a missing file layout"),
                        "missing_file_layout");
        span.attribute("recode.source.provider.owner_row_count",
                       static_cast<std::int64_t>(captured.member_owners.size()));
        span.attribute("recode.source.provider.owner_query_batch_count",
                       static_cast<std::int64_t>(captured.owner_query_batch_count));
        span.attribute("recode.source.provider.affected_file_count",
                       static_cast<std::int64_t>(old_file_ids.size()));
        span.attribute("recode.source.provider.file_query_batch_count",
                       static_cast<std::int64_t>(captured.file_query_batch_count));
        span.result("bounded_owner_layouts_captured");
        return captured;
    }

    /// Loads only function members of one generated document through bounded indexed identity batches.
    /// The per-document cap bounds RPC source-map work; requests over the cap need a paginated map contract.
    [[nodiscard]] core::Result<SourceMapFunctionSelection> load_source_map_functions(
        const core::GeneratedSourceFile& layout, core::GeneratedSourceEntityRole role) const {
        constexpr std::size_t maximum_functions_per_document{512U};
        constexpr std::size_t batch_size{core::contracts::maximum_function_snapshot_identity_batch_size};
        telemetry::Span span{"source.provider.source_map_function_selection", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.file_id", layout.id);
        span.attribute("recode.source.provider.relative_path", layout.relative_path);
        const auto fail = [&span](core::Error error, std::string_view result)
            -> core::Result<SourceMapFunctionSelection> {
            span.fail(error, result);
            return std::unexpected(std::move(error));
        };
        if (!query_ || layout.id.empty() || layout.relative_path.empty()) {
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Source-map function selection requires a query and generated file"),
                        "invalid_file_selection");
        }

        std::vector<std::string> function_ids;
        for (const auto& member : layout.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::function || member.role != role)
                continue;
            if (member.entity_id.empty() || member.entity_id.size() > 512U)
                return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                              "Generated source map contains an invalid function identity"),
                            "invalid_function_identity");
            function_ids.push_back(member.entity_id);
        }
        if (function_ids.size() > maximum_functions_per_document) {
            auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Generated document exceeds the source-map function budget; use a paginated source-map request");
            span.attribute("recode.source.provider.function_count", static_cast<std::int64_t>(function_ids.size()));
            span.attribute("recode.source.provider.maximum_function_count",
                           static_cast<std::int64_t>(maximum_functions_per_document));
            return fail(std::move(error), "function_budget_exceeded");
        }

        std::unordered_set<std::string> unique_function_ids;
        unique_function_ids.reserve(function_ids.size());
        for (const auto& function_id : function_ids)
            if (!unique_function_ids.insert(function_id).second)
                return fail(core::Error::make(core::DiagnosticCode::conflict,
                                              "Generated source map contains duplicate function membership"),
                            "duplicate_function_membership");

        SourceMapFunctionSelection selection;
        selection.functions.reserve(function_ids.size());
        std::unordered_map<std::string, core::FunctionSnapshot> snapshots_by_identity;
        snapshots_by_identity.reserve(function_ids.size());
        for (std::size_t offset{}; offset < function_ids.size(); offset += batch_size) {
            const auto count = std::min(batch_size, function_ids.size() - offset);
            const auto selected = query_->function_snapshots_by_identity(
                std::span<const std::string>{function_ids}.subspan(offset, count));
            if (!selected)
                return fail(selected.error(), "function_snapshot_query_failed");
            if (selected->size() != count)
                return fail(core::Error::make(core::DiagnosticCode::conflict,
                                              "A generated source-map function is no longer present"),
                            "function_snapshot_missing");
            for (auto& function : *selected) {
                const auto identity = function.key.entity.value();
                const auto batch_ids = std::span<const std::string>{function_ids}.subspan(offset, count);
                if (std::ranges::find(batch_ids, identity) == batch_ids.end())
                    return fail(core::Error::make(core::DiagnosticCode::conflict,
                                                  "Function snapshot query returned an identity outside its batch"),
                                "function_snapshot_identity_mismatch");
                if (!snapshots_by_identity.emplace(identity, std::move(function)).second)
                    return fail(core::Error::make(core::DiagnosticCode::conflict,
                                                  "Function snapshot query returned a duplicate identity"),
                                "function_snapshot_duplicate");
            }
            ++selection.function_batch_count;
        }
        for (const auto& function_id : function_ids) {
            const auto found = snapshots_by_identity.find(function_id);
            if (found == snapshots_by_identity.end())
                return fail(core::Error::make(core::DiagnosticCode::conflict,
                                              "A generated source-map function is no longer present"),
                            "function_snapshot_missing");
            selection.functions.push_back(std::move(found->second));
        }

        span.attribute("recode.source.provider.function_count",
                       static_cast<std::int64_t>(selection.functions.size()));
        span.attribute("recode.source.provider.function_batch_count",
                       static_cast<std::int64_t>(selection.function_batch_count));
        span.attribute("recode.source.provider.member_count", static_cast<std::int64_t>(layout.members.size()));
        span.result("file_member_function_snapshots_loaded");
        return selection;
    }
    [[nodiscard]] auto function_metadata_by_identity(std::span<const std::string> ids) const {
        return query_->function_metadata_by_identity(ids);
    }
    [[nodiscard]] auto project_model_enumeration_page(
        const core::contracts::ProjectModelEnumeration& enumeration, std::size_t offset, std::size_t limit) const {
        return query_->project_model_enumeration_page(enumeration, offset, limit);
    }
    [[nodiscard]] auto project_model_function_cursor_page(
        const core::contracts::ProjectModelFunctionCursorPageRequest& request) const {
        return query_->project_model_function_cursor_page(request);
    }
    [[nodiscard]] auto project_model_family_revision(core::contracts::ProjectModelFamily family) const {
        return query_->project_model_family_revision(family);
    }
    [[nodiscard]] auto project_symbol_classification_page(core::SymbolKind kind, core::SymbolSource source,
                                                           std::size_t offset, std::size_t limit) const {
        return query_->project_symbol_classification_page(kind, source, offset, limit);
    }
    [[nodiscard]] auto generated_source_member_owners(
        std::span<const core::GeneratedSourceFileMember> members) const {
        return query_->generated_source_member_owners(members);
    }
    [[nodiscard]] auto data_objects_starting_at(std::span<const core::Address> addresses,
                                                 bool include_untyped = false) const {
        return query_->data_objects_starting_at(addresses, include_untyped);
    }
    [[nodiscard]] auto function_by_identity(std::string_view entity_id) const {
        telemetry::Span span{"source.provider.function_by_identity", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.identity_bytes", static_cast<std::int64_t>(entity_id.size()));
        auto function = query_->function_by_identity(entity_id);
        if (!function)
            span.fail(function.error(), "function_lookup_failed");
        else
            span.result(function->has_value() ? "function_found" : "function_missing");
        return function;
    }
    [[nodiscard]] auto namespace_path_by_identity_checked(const core::NamespaceId& namespace_id) const {
        return query_->namespace_path_by_id_checked(namespace_id);
    }
    [[nodiscard]] auto namespace_ids_in_current_subtree_checked(std::string_view current_path,
                                                                  std::size_t limit) const {
        return query_->namespace_ids_in_current_subtree_checked(current_path, limit);
    }
    [[nodiscard]] auto namespace_id_by_current_path_checked(std::string_view current_path) const {
        return query_->namespace_id_by_current_path_checked(current_path);
    }
    [[nodiscard]] auto namespace_paths_by_identity_checked(
        std::span<const core::NamespaceId> namespace_ids) const {
        return query_->namespace_paths_by_identity_checked(namespace_ids);
    }
    [[nodiscard]] auto namespace_ids_by_current_paths_checked(
        std::span<const std::string> current_paths) const {
        return query_->namespace_ids_by_current_paths_checked(current_paths);
    }
    [[nodiscard]] auto data_type(std::string_view type_id) const {
        telemetry::Span span{"source.provider.data_type_by_identity", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.identity_bytes", static_cast<std::int64_t>(type_id.size()));
        auto descriptor = load_type_descriptor(type_id);
        span.result(descriptor ? "type_found" : "type_missing");
        return descriptor;
    }
    /// Resolves one type and its current declaration owner through bounded indexed lookups.
    [[nodiscard]] core::Result<core::SourceMaterializationTypeRefreshContext>
    data_type_refresh_context(std::string_view type_id) const {
        telemetry::Span span{"source.provider.data_type_refresh_context", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.identity_bytes", static_cast<std::int64_t>(type_id.size()));
        if (!query_ || type_id.empty() || type_id.size() > 4096U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Data-type refresh lookup requires a bounded identity");
            span.fail(error, "invalid_identity");
            return std::unexpected(std::move(error));
        }
        const auto type = query_->data_type(type_id);
        core::SourceMaterializationTypeRefreshContext context;
        context.type_exists = type.has_value();
        const auto owner = query_->generated_source_file_for_member(
            core::GeneratedSourceEntityKind::data_type, type_id,
            core::GeneratedSourceEntityRole::declaration);
        if (!owner) {
            span.fail(owner.error(), "owner_lookup_failed");
            return std::unexpected(owner.error());
        }
        if (owner->has_value())
            context.generated_header_owner = core::SourceFileIdentity{owner->value().id};
        span.attribute("recode.source.provider.type_exists", context.type_exists);
        span.result(context.generated_header_owner ? "owner_found" : "owner_missing");
        return context;
    }
    [[nodiscard]] auto data_type_name_owners_checked(
        std::span<const core::contracts::ProjectModelDataTypeNameOwnerCandidate> candidates) const {
        return query_->data_type_name_owners_checked(candidates);
    }
    [[nodiscard]] auto instructions_in(const core::AddressRangeSet& ranges) const {
        return query_->instructions_in(ranges);
    }
    [[nodiscard]] auto generated_source_file_summaries_by_path(
        std::span<const std::string> relative_paths) const {
        return query_->generated_source_file_summaries_by_path(relative_paths);
    }
    [[nodiscard]] auto generated_source_files_by_identity(std::span<const std::string> ids) const {
        return query_->generated_source_files_by_identity(ids);
    }
    /// Loads physical generated-source files that own declaration ranges for a bounded type identity set.
    /// Membership rows are read in indexed batches; each distinct owner is hydrated once and output order is stable.
    [[nodiscard]] core::Result<std::vector<core::GeneratedSourceFile>> generated_source_files_for_types(
        std::span<const std::string> type_ids) const {
        constexpr std::size_t maximum_type_ids{50'000U};
        constexpr std::size_t owner_batch_size{
            core::contracts::maximum_generated_source_member_owner_batch_size};
        constexpr std::size_t file_batch_size{
            core::contracts::maximum_generated_source_file_identity_batch_size};
        constexpr std::string_view member_limit_message{
            "Generated-source file batch exceeds the 50000-member hydration bound"};
        telemetry::Span span{"source.provider.generated_source_files_for_types",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.requested_type_count",
                       static_cast<std::int64_t>(type_ids.size()));
        if (!query_) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "A project query is required to resolve generated-source owners");
            span.fail(error, "project_query_missing");
            return std::unexpected(error);
        }
        if (type_ids.size() > maximum_type_ids) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Generated-source type owner request exceeds 50000 identities");
            span.fail(error, "type_identity_limit_exceeded");
            return std::unexpected(error);
        }

        std::vector<core::GeneratedSourceFileMember> members;
        members.reserve(type_ids.size());
        for (const auto& type_id : type_ids) {
            if (type_id.empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Generated-source type owner identity cannot be empty");
                span.fail(error, "empty_type_identity");
                return std::unexpected(error);
            }
            members.push_back({core::GeneratedSourceEntityKind::data_type, type_id,
                               core::GeneratedSourceEntityRole::declaration});
        }

        std::set<std::string, std::less<>> file_ids;
        std::size_t owner_batch_count{};
        for (std::size_t offset{}; offset < members.size(); offset += owner_batch_size) {
            const auto count = std::min(owner_batch_size, members.size() - offset);
            auto owners = query_->generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{members}.subspan(offset, count));
            if (!owners) {
                span.fail(owners.error(), "owner_membership_query_failed");
                return std::unexpected(owners.error());
            }
            ++owner_batch_count;
            for (const auto& owner : *owners)
                file_ids.emplace(owner.file_id);
        }

        std::vector<std::string> identities(file_ids.begin(), file_ids.end());
        std::vector<core::GeneratedSourceFile> files;
        files.reserve(identities.size());
        const auto append_batch = [&](auto&& self, std::span<const std::string> batch) -> core::Result<void> {
            auto selected = query_->generated_source_files_by_identity(batch);
            if (selected) {
                files.insert(files.end(), std::make_move_iterator(selected->begin()),
                             std::make_move_iterator(selected->end()));
                return {};
            }
            const auto& error = selected.error();
            if (batch.size() <= 1U || error.code != core::DiagnosticCode::invalid_argument ||
                error.message != member_limit_message)
                return std::unexpected(error);
            const auto middle = batch.size() / 2U;
            if (auto left = self(self, batch.first(middle)); !left)
                return left;
            return self(self, batch.subspan(middle));
        };
        for (std::size_t offset{}; offset < identities.size(); offset += file_batch_size) {
            const auto count = std::min(file_batch_size, identities.size() - offset);
            if (auto loaded = append_batch(append_batch,
                                           std::span<const std::string>{identities}.subspan(offset, count));
                !loaded) {
                span.fail(loaded.error(), "file_hydration_failed");
                return std::unexpected(loaded.error());
            }
        }
        std::ranges::sort(files, [](const auto& left, const auto& right) {
            return std::tie(left.relative_path, left.id) < std::tie(right.relative_path, right.id);
        });
        span.attribute("recode.source.provider.owner_batch_count", static_cast<std::int64_t>(owner_batch_count));
        span.attribute("recode.source.provider.owner_file_count", static_cast<std::int64_t>(identities.size()));
        span.attribute("recode.source.provider.returned_file_count", static_cast<std::int64_t>(files.size()));
        span.result("generated_source_type_owners_loaded");
        return files;
    }
    [[nodiscard]] auto generated_source_file_page(
        const core::contracts::GeneratedSourceFilePageRequest& request) const {
        return query_->generated_source_file_page(request);
    }
    [[nodiscard]] auto data_type_by_name(std::string_view name_space, std::string_view name) const {
        return query_->data_type_by_name(name_space, name);
    }
    [[nodiscard]] auto data_type_by_unqualified_name(std::string_view name) const {
        return query_->data_type_by_unqualified_name(name);
    }
    [[nodiscard]] auto data_type_names_checked(std::span<const std::string> ids) const {
        return query_->data_type_names_checked(ids);
    }
    [[nodiscard]] auto type_reference_owners_checked(std::string_view type_id, std::string_view owner_kind,
                                                      std::string_view after, std::size_t limit) const {
        telemetry::Span span{"source.provider.type_reference_owners", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.type_id_bytes", static_cast<std::int64_t>(type_id.size()));
        span.attribute("recode.source.provider.owner_kind", owner_kind);
        span.attribute("recode.source.provider.cursor_bytes", static_cast<std::int64_t>(after.size()));
        span.attribute("recode.source.provider.limit", static_cast<std::int64_t>(limit));
        auto owners = query_->type_reference_owners_checked(type_id, owner_kind, after, limit);
        if (!owners)
            span.fail(owners.error(), "type_reference_owner_lookup_failed");
        else {
            span.attribute("recode.source.provider.owner_count", static_cast<std::int64_t>(owners->size()));
            span.result("type_reference_owners_loaded");
        }
        return owners;
    }
    [[nodiscard]] auto last_modified_at_batch(std::span<const std::string> ids, std::string_view entity_kind) const {
        return query_->last_modified_at_batch(ids, entity_kind);
    }
    [[nodiscard]] auto symbol_names_checked(std::span<const std::string> ids) const {
        return query_->symbol_names_checked(ids);
    }
    [[nodiscard]] auto symbol_by_identity(std::string_view id) const { return query_->symbol_by_identity(id); }
    [[nodiscard]] auto lookup_listing_address(core::Address address, std::stop_token stop) const {
        telemetry::Span span{"source.provider.listing_address", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.address_space", address.space.name());
        auto lookup = query_->lookup_listing_address(address, stop);
        if (!lookup)
            span.fail(lookup.error(), "listing_address_lookup_failed");
        else
            span.result(lookup->instruction ? "instruction_found" : "address_gap_or_outside_listing");
        return lookup;
    }
    [[nodiscard]] auto references_from_page_checked(core::Address address, std::size_t offset,
                                                     std::size_t limit) const {
        telemetry::Span span{"source.provider.references_from_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.source.provider.limit", static_cast<std::int64_t>(limit));
        auto page = query_->references_from_page_checked(address, offset, limit);
        if (!page)
            span.fail(page.error(), "source_reference_page_failed");
        else {
            span.attribute("recode.source.provider.reference_count",
                           static_cast<std::int64_t>(page->references.size()));
            span.result("source_reference_page_loaded");
        }
        return page;
    }
    [[nodiscard]] auto references_to_page_checked(core::Address address, std::size_t offset,
                                                   std::size_t limit) const {
        telemetry::Span span{"source.provider.references_to_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.source.provider.limit", static_cast<std::int64_t>(limit));
        auto page = query_->references_to_page_checked(address, offset, limit);
        if (!page)
            span.fail(page.error(), "target_reference_page_failed");
        else {
            span.attribute("recode.source.provider.reference_count",
                           static_cast<std::int64_t>(page->references.size()));
            span.result("target_reference_page_loaded");
        }
        return page;
    }
    [[nodiscard]] auto references_from_pages(std::span<const core::Address> addresses, std::size_t offset,
                                              std::size_t limit) const {
        telemetry::Span span{"source.provider.references_from_pages", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.address_count", static_cast<std::int64_t>(addresses.size()));
        span.attribute("recode.source.provider.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.source.provider.limit", static_cast<std::int64_t>(limit));
        auto pages = query_->references_from_pages(addresses, offset, limit);
        if (!pages)
            span.fail(pages.error(), "source_reference_pages_failed");
        else {
            std::size_t reference_count{};
            for (const auto& page : *pages)
                reference_count += page.references.size();
            span.attribute("recode.source.provider.page_count", static_cast<std::int64_t>(pages->size()));
            span.attribute("recode.source.provider.reference_count", static_cast<std::int64_t>(reference_count));
            span.result("source_reference_pages_loaded");
        }
        return pages;
    }
    [[nodiscard]] auto control_flow_references_from_pages(std::span<const core::Address> addresses,
                                                           std::size_t offset, std::size_t limit) const {
        telemetry::Span span{"source.provider.control_flow_references_from_pages", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.address_count", static_cast<std::int64_t>(addresses.size()));
        span.attribute("recode.source.provider.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.source.provider.limit", static_cast<std::int64_t>(limit));
        auto pages = query_->control_flow_references_from_pages(addresses, offset, limit);
        if (!pages)
            span.fail(pages.error(), "control_flow_source_pages_failed");
        else {
            span.attribute("recode.source.provider.page_count", static_cast<std::int64_t>(pages->size()));
            span.result("control_flow_source_pages_loaded");
        }
        return pages;
    }
    [[nodiscard]] auto control_flow_references_to_pages(std::span<const core::Address> addresses,
                                                         std::size_t offset, std::size_t limit) const {
        telemetry::Span span{"source.provider.control_flow_references_to_pages", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.address_count", static_cast<std::int64_t>(addresses.size()));
        span.attribute("recode.source.provider.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.source.provider.limit", static_cast<std::int64_t>(limit));
        auto pages = query_->control_flow_references_to_pages(addresses, offset, limit);
        if (!pages)
            span.fail(pages.error(), "control_flow_target_pages_failed");
        else {
            span.attribute("recode.source.provider.page_count", static_cast<std::int64_t>(pages->size()));
            span.result("control_flow_target_pages_loaded");
        }
        return pages;
    }
    [[nodiscard]] auto references_to_pages(std::span<const core::Address> addresses, std::size_t offset,
                                            std::size_t limit) const {
        telemetry::Span span{"source.provider.references_to_pages", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.address_count", static_cast<std::int64_t>(addresses.size()));
        span.attribute("recode.source.provider.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.source.provider.limit", static_cast<std::int64_t>(limit));
        auto pages = query_->references_to_pages(addresses, offset, limit);
        if (!pages)
            span.fail(pages.error(), "target_reference_pages_failed");
        else {
            std::size_t reference_count{};
            for (const auto& page : *pages)
                reference_count += page.references.size();
            span.attribute("recode.source.provider.page_count", static_cast<std::int64_t>(pages->size()));
            span.attribute("recode.source.provider.reference_count", static_cast<std::int64_t>(reference_count));
            span.result("target_reference_pages_loaded");
        }
        return pages;
    }
    [[nodiscard]] auto data_type_sizes_checked(std::span<const std::string> ids) const {
        return query_->data_type_sizes_checked(ids);
    }

    /// Loads one bounded source-map type descriptor batch from the indexed project query.
    /// @param type_ids Distinct descriptor identities from one file or signature closure batch.
    /// @return Existing descriptors in query order; the closure service validates requested identities.
    [[nodiscard]] core::Result<std::vector<core::DataTypeDescriptor>> load_type_descriptor_batch(
        std::span<const std::string> type_ids) const {
        constexpr std::size_t maximum_batch_size{
            core::contracts::maximum_project_model_type_descriptor_lookup_count};
        telemetry::Span span{"source.provider.type_descriptor_batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.type_descriptor.requested_count",
                       static_cast<std::int64_t>(type_ids.size()));
        if (!query_ || type_ids.empty() || type_ids.size() > maximum_batch_size) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Source type lookup requires a query and a bounded nonempty identity batch");
            span.fail(error, "invalid_type_descriptor_batch");
            return std::unexpected(std::move(error));
        }
        if (std::ranges::any_of(type_ids, [](const auto& type_id) {
                return type_id.empty() || type_id.size() > 512U;
            })) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Source type lookup contains an invalid stable type identity");
            span.fail(error, "invalid_type_descriptor_identity");
            return std::unexpected(std::move(error));
        }
        auto selected = query_->data_types_by_identity_checked(type_ids);
        if (!selected) {
            span.fail(selected.error(), "type_descriptor_query_failed");
            return std::unexpected(selected.error());
        }
        span.attribute("recode.source.provider.type_descriptor.result_count",
                       static_cast<std::int64_t>(selected->size()));
        span.result("bounded_type_descriptors_loaded");
        return selected;
    }

    /// Reads one descriptor for the bounded compatibility fallback used when batch lookup is unavailable.
    [[nodiscard]] std::optional<core::DataTypeDescriptor>
    load_type_descriptor(std::string_view type_id) const {
        return query_ && !type_id.empty() && type_id.size() <= 512U ? query_->data_type(type_id) : std::nullopt;
    }

    /// Selects a current MASM-enabled implementation layout and its bounded function definitions.
    [[nodiscard]] core::Result<std::optional<SourceMasmFunctionSelection>> select_masm_file_layout(
        std::string_view file_id, std::string_view relative_path, std::size_t maximum_functions) const {
        telemetry::Span span{"source.provider.masm_function_selection", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.file_id_bytes", static_cast<std::int64_t>(file_id.size()));
        span.attribute("recode.source.provider.relative_path", relative_path);
        const auto fail = [&span](core::Error error, std::string_view result)
            -> core::Result<std::optional<SourceMasmFunctionSelection>> {
            span.fail(error, result);
            return std::unexpected(std::move(error));
        };
        if (!query_ || file_id.empty() || relative_path.empty() || maximum_functions == 0U) {
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "MASM function selection requires a query, file and nonzero budget"),
                        "invalid_selection_request");
        }
        const auto selected = query_->generated_source_file(file_id);
        if (!selected)
            return fail(selected.error(), "layout_query_failed");
        if (!selected->has_value() || selected->value().relative_path != relative_path ||
            !core::generated_source_file_generates_masm(selected->value())) {
            span.result("masm_companion_not_selected");
            return std::optional<SourceMasmFunctionSelection>{};
        }

        SourceMasmFunctionSelection capture;
        capture.layout = selected->value();
        std::vector<std::string> function_ids;
        function_ids.reserve(capture.layout.members.size());
        for (const auto& member : capture.layout.members)
            if (member.role == core::GeneratedSourceEntityRole::definition &&
                member.entity_kind == core::GeneratedSourceEntityKind::function)
                function_ids.push_back(member.entity_id);
        if (function_ids.size() > maximum_functions)
            return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "MASM file membership exceeds its function-definition budget"),
                        "function_budget_exceeded");

        capture.function_ids = std::move(function_ids);
        span.attribute("recode.source.provider.function_count", static_cast<std::int64_t>(capture.function_ids.size()));
        span.attribute("recode.source.provider.member_count", static_cast<std::int64_t>(capture.layout.members.size()));
        span.result("bounded_layout_functions_selected");
        return std::optional<SourceMasmFunctionSelection>{std::move(capture)};
    }

    /// Loads the snapshots selected by one layout in bounded identity batches after the caller has fenced the file.
    [[nodiscard]] core::Result<std::vector<core::FunctionSnapshot>>
    load_masm_functions(std::span<const std::string> function_ids) const {
        constexpr std::size_t batch_size{core::contracts::maximum_function_snapshot_identity_batch_size};
        constexpr std::size_t maximum_function_count{9'000U};
        if (!query_ || function_ids.size() > maximum_function_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "MASM function snapshot request exceeds its bounded identity set"));
        std::vector<core::FunctionSnapshot> functions;
        functions.reserve(function_ids.size());
        std::size_t batch_count{};
        for (std::size_t offset{}; offset < function_ids.size(); offset += batch_size) {
            const auto count = std::min(batch_size, function_ids.size() - offset);
            const auto selected_functions = query_->function_snapshots_by_identity(
                std::span<const std::string>{function_ids}.subspan(offset, count));
            if (!selected_functions)
                return std::unexpected(selected_functions.error());
            functions.insert(functions.end(), selected_functions->begin(), selected_functions->end());
            ++batch_count;
        }
        if (functions.size() != function_ids.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                      "A selected MASM function definition no longer exists"));
        telemetry::Span span{"source.provider.masm_function_snapshot_batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.function_count", static_cast<std::int64_t>(functions.size()));
        span.attribute("recode.source.provider.function_batch_count", static_cast<std::int64_t>(batch_count));
        span.result("bounded_function_snapshots_loaded");
        return functions;
    }

    /// Loads only function rows from a mixed MASM reference-target set; non-function entity IDs are expected.
    [[nodiscard]] core::Result<std::vector<core::FunctionSnapshot>>
    load_referenced_masm_functions(std::span<const std::string> entity_ids) const {
        constexpr std::size_t batch_size{core::contracts::maximum_function_snapshot_identity_batch_size};
        constexpr std::size_t maximum_entity_count{4'096U};
        if (!query_ || entity_ids.size() > maximum_entity_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "MASM reference snapshot request exceeds its bounded identity set"));
        std::vector<core::FunctionSnapshot> functions;
        functions.reserve(entity_ids.size());
        std::size_t batch_count{};
        for (std::size_t offset{}; offset < entity_ids.size(); offset += batch_size) {
            const auto count = std::min(batch_size, entity_ids.size() - offset);
            const auto selected_functions = query_->function_snapshots_by_identity(
                entity_ids.subspan(offset, count));
            if (!selected_functions)
                return std::unexpected(selected_functions.error());
            // A reference may target a global or symbol. The indexed function query intentionally omits those IDs.
            functions.insert(functions.end(), selected_functions->begin(), selected_functions->end());
            ++batch_count;
        }
        telemetry::Span span{"source.provider.masm_referenced_function_snapshots", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.entity_count", static_cast<std::int64_t>(entity_ids.size()));
        span.attribute("recode.source.provider.function_count", static_cast<std::int64_t>(functions.size()));
        span.attribute("recode.source.provider.function_batch_count", static_cast<std::int64_t>(batch_count));
        span.result("mixed_reference_entities_filtered_to_functions");
        return functions;
    }

    /// Streams one function's Listing records page by page, retaining no page or project-wide listing in runtime.
    /// The callback may copy only the bounded bytes it needs into the pending MASM input.
    [[nodiscard]] core::Result<SourceMasmListingCaptureStats> capture_function_listing(
        std::span<const core::FunctionSnapshot> functions, std::size_t maximum_instructions,
        std::size_t maximum_instruction_bytes,
        const std::function<core::Result<void>(std::size_t, const core::FunctionSnapshot&,
                                               const core::contracts::ListingQueryRecord&)>& consume,
        std::stop_token stop = {}) const {
        constexpr std::size_t instruction_bytes_limit{15U};
        telemetry::Span span{"source.provider.masm_listing_capture", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.function_count", static_cast<std::int64_t>(functions.size()));
        const auto fail = [&span](core::Error error, std::string_view result)
            -> core::Result<SourceMasmListingCaptureStats> {
            span.fail(error, result);
            return std::unexpected(std::move(error));
        };
        if (!query_ || !consume || maximum_instructions == 0U || maximum_instruction_bytes == 0U) {
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "MASM Listing capture requires a query, callback, and nonzero budgets"),
                        "invalid_capture_request");
        }

        SourceMasmListingCaptureStats stats;
        for (std::size_t function_index{}; function_index < functions.size(); ++function_index) {
            const auto& function = functions[function_index];
            for (const auto& body_range : function.body.ranges()) {
                if (stop.stop_requested())
                    return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                                  "MASM Listing capture was cancelled between body ranges"),
                                "cancelled_between_ranges");
                ++stats.body_range_count;
                std::size_t offset{};
                std::optional<std::size_t> expected_total;
                do {
                    if (stop.stop_requested())
                        return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                                      "MASM Listing capture was cancelled between pages"),
                                    "cancelled_between_pages");
                    core::contracts::ListingQueryRange range;
                    range.address_space = body_range.start.space;
                    range.start_offset = body_range.start.offset;
                    range.end_offset_inclusive = body_range.end.offset;
                    range.offset = offset;
                    range.limit = core::contracts::maximum_listing_query_page_size;
                    range.direction = core::contracts::ListingQueryDirection::forward;
                    range.include_instructions_overlapping_start = false;
                    const auto page = query_->listing_range_page(
                        range, stop, core::contracts::QueryAccessPattern::sequential_scan);
                    if (!page)
                        return fail(page.error(), "listing_page_query_failed");
                    ++stats.page_count;
                    const auto page_valid = core::contracts::validate_listing_query_page(
                        *page, offset, range.limit, expected_total);
                    if (!page_valid)
                        return fail(page_valid.error(), "invalid_listing_page");
                    expected_total = page->total_count;
                    if (page->records.size() > maximum_instructions -
                                                  std::min(maximum_instructions, stats.instruction_count))
                        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                      "MASM file exceeds its bounded instruction working set"),
                                    "instruction_budget_exceeded");
                    for (const auto& record : page->records) {
                        const auto& instruction = record.instruction;
                        if (instruction.key.address.space != body_range.start.space ||
                            instruction.key.address.offset < body_range.start.offset ||
                            instruction.key.address.offset > body_range.end.offset || instruction.bytes.empty() ||
                            instruction.bytes.size() > instruction_bytes_limit ||
                            instruction.length != instruction.bytes.size())
                            return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                          "MASM function range contains an incomplete instruction"),
                                        "incomplete_instruction");
                        if (instruction.bytes.size() > maximum_instruction_bytes -
                                                          std::min(maximum_instruction_bytes,
                                                                   stats.instruction_byte_count))
                            return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                          "MASM file exceeds its bounded instruction-byte working set"),
                                        "instruction_byte_budget_exceeded");
                        const auto consumed = consume(function_index, function, record);
                        if (!consumed)
                            return fail(consumed.error(), "listing_consumer_failed");
                        ++stats.instruction_count;
                        stats.instruction_byte_count += instruction.bytes.size();
                    }
                    offset += page->records.size();
                    if (offset < page->total_count && page->records.empty())
                        return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                      "MASM Listing pagination stopped before its function range ended"),
                                    "empty_listing_page_before_end");
                } while (expected_total && offset < *expected_total);
            }
        }
        span.attribute("recode.source.provider.body_range_count", static_cast<std::int64_t>(stats.body_range_count));
        span.attribute("recode.source.provider.page_count", static_cast<std::int64_t>(stats.page_count));
        span.attribute("recode.source.provider.instruction_count", static_cast<std::int64_t>(stats.instruction_count));
        span.attribute("recode.source.provider.instruction_bytes",
                       static_cast<std::int64_t>(stats.instruction_byte_count));
        span.result("bounded_listing_stream_captured");
        return stats;
    }

    [[nodiscard]] auto listing_range_page(const core::contracts::ListingQueryRange& range,
                                         std::stop_token stop = {},
                                         core::contracts::QueryAccessPattern access =
                                             core::contracts::QueryAccessPattern::interactive) const {
        return query_->listing_range_page(range, stop, access);
    }
    [[nodiscard]] auto memory_regions_in_range(core::AddressRange range, std::size_t limit = 512U) const {
        return query_->memory_regions_in_range(range, limit);
    }
    [[nodiscard]] auto project_model_address_cursor_page(
        const core::contracts::ProjectModelAddressCursorPageRequest& request) const {
        return query_->project_model_address_cursor_page(request);
    }
    [[nodiscard]] auto symbols_of_kind_in_address_ranges(core::SymbolKind kind,
                                                          std::span<const core::AddressRange> ranges) const {
        return query_->symbols_of_kind_in_address_ranges(kind, ranges);
    }
    [[nodiscard]] auto memory_region_at(core::Address address) const { return query_->memory_region_at(address); }
    [[nodiscard]] auto function_candidates_containing_batch(std::span<const core::Address> addresses) const {
        telemetry::Span span{"source.provider.function_candidates_containing_batch",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.address_count", static_cast<std::int64_t>(addresses.size()));
        auto candidates = query_->function_candidates_containing_batch(addresses);
        if (!candidates)
            span.fail(candidates.error(), "function_owner_batch_failed");
        else {
            span.attribute("recode.source.provider.owner_count", static_cast<std::int64_t>(candidates->size()));
            span.result("function_owner_batch_loaded");
        }
        return candidates;
    }

    /// Resolves the function owners that directly reference one bounded set of target addresses.
    /// Reads incoming-reference pages and containing-function candidates in indexed batches so callers do not
    /// need to orchestrate project-query pagination in an RPC handler.
    /// @param target_addresses Selected global/function addresses; repeated targets are collapsed.
    /// @param maximum_reference_count Maximum total incoming reference rows examined by this call.
    /// @return Stable function IDs whose bodies contain at least one matching reference.
    [[nodiscard]] core::Result<std::set<std::string, std::less<>>> function_users_from_reference_targets(
        std::span<const core::Address> target_addresses, std::size_t maximum_reference_count = 50'000U) const {
        constexpr std::size_t maximum_target_count{50'000U};
        constexpr std::size_t target_batch_size{512U};
        constexpr std::size_t reference_page_size{64U};

        telemetry::Span span{"source.provider.reference_target_function_users", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.reference_targets.target_count",
                       static_cast<std::int64_t>(target_addresses.size()));
        const auto fail = [&span](const core::Error& error, std::string_view stage)
            -> core::Result<std::set<std::string, std::less<>>> {
            span.fail(error, stage);
            return std::unexpected(error);
        };
        if (!query_)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "A pinned project query is required for reference-owner lookup"),
                        "missing_project_query");
        if (target_addresses.size() > maximum_target_count)
            return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "Reference-owner lookup exceeds the 50000-target working-set budget"),
                        "target_budget_exceeded");
        if (maximum_reference_count > 50'000U)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Reference-owner lookup cannot exceed the 50000-row reference budget"),
                        "invalid_reference_budget");
        if (target_addresses.empty()) {
            span.result("no_targets");
            return std::set<std::string, std::less<>>{};
        }

        std::vector<core::Address> unique_targets{target_addresses.begin(), target_addresses.end()};
        std::ranges::sort(unique_targets);
        unique_targets.erase(std::unique(unique_targets.begin(), unique_targets.end()), unique_targets.end());
        std::vector<core::Address> source_addresses;
        source_addresses.reserve(std::min(maximum_reference_count, unique_targets.size() * 2U));
        std::size_t reference_count{};
        std::size_t reference_page_count{};

        for (std::size_t target_offset{}; target_offset < unique_targets.size(); target_offset += target_batch_size) {
            const auto target_count = std::min(target_batch_size, unique_targets.size() - target_offset);
            const auto targets = std::span<const core::Address>{unique_targets}.subspan(target_offset, target_count);
            std::vector<std::optional<std::size_t>> expected_totals(target_count);
            for (std::size_t reference_offset{};; reference_offset += reference_page_size) {
                const auto pages = query_->references_to_pages(targets, reference_offset, reference_page_size);
                if (!pages)
                    return fail(pages.error(), "incoming_reference_page_query");
                if (pages->size() != target_count)
                    return fail(core::Error::make(core::DiagnosticCode::conflict,
                                                  "Indexed target-reference batch returned an incomplete address set"),
                                "incomplete_target_batch");

                bool has_more{};
                for (std::size_t index{}; index < pages->size(); ++index) {
                    const auto& page = (*pages)[index];
                    const auto expected_page_size = reference_offset >= page.total_count
                                                        ? 0U
                                                        : std::min(reference_page_size,
                                                                   page.total_count - reference_offset);
                    if (page.offset != reference_offset || !page.total_count_is_exact ||
                        (expected_totals[index] && *expected_totals[index] != page.total_count) ||
                        page.references.size() != expected_page_size)
                        return fail(core::Error::make(
                                        core::DiagnosticCode::conflict,
                                        "Indexed target-reference pages are incomplete or changed during lookup"),
                                    "inconsistent_reference_page");
                    expected_totals[index] = page.total_count;
                    if (page.references.size() > maximum_reference_count - reference_count)
                        return fail(core::Error::make(
                                        core::DiagnosticCode::resource_unavailable,
                                        "Affected references exceed the synchronous 50000-row lookup budget"),
                                    "reference_budget_exceeded");
                    reference_count += page.references.size();
                    for (const auto& reference : page.references)
                        source_addresses.push_back(reference.source);
                    has_more = has_more || reference_offset + page.references.size() < page.total_count;
                    ++reference_page_count;
                }
                if (!has_more)
                    break;
            }
        }

        std::ranges::sort(source_addresses);
        source_addresses.erase(std::unique(source_addresses.begin(), source_addresses.end()), source_addresses.end());
        std::set<std::string, std::less<>> function_ids;
        std::size_t owner_batch_count{};
        for (std::size_t offset{}; offset < source_addresses.size(); offset += target_batch_size) {
            const auto count = std::min(target_batch_size, source_addresses.size() - offset);
            const auto owners = query_->function_candidates_containing_batch(
                std::span<const core::Address>{source_addresses}.subspan(offset, count));
            if (!owners)
                return fail(owners.error(), "reference_source_function_owner_query");
            for (const auto& owner : *owners) {
                if (owner.address_index >= count)
                    return fail(core::Error::make(core::DiagnosticCode::conflict,
                                                  "Function-owner lookup returned an invalid source-address index"),
                                "invalid_owner_address_index");
                function_ids.emplace(owner.function.key.entity.value());
            }
            ++owner_batch_count;
        }

        span.attribute("recode.source.provider.reference_targets.unique_target_count",
                       static_cast<std::int64_t>(unique_targets.size()));
        span.attribute("recode.source.provider.reference_targets.reference_page_count",
                       static_cast<std::int64_t>(reference_page_count));
        span.attribute("recode.source.provider.reference_targets.reference_count",
                       static_cast<std::int64_t>(reference_count));
        span.attribute("recode.source.provider.reference_targets.unique_source_count",
                       static_cast<std::int64_t>(source_addresses.size()));
        span.attribute("recode.source.provider.reference_targets.owner_batch_count",
                       static_cast<std::int64_t>(owner_batch_count));
        span.attribute("recode.source.provider.reference_targets.function_count",
                       static_cast<std::int64_t>(function_ids.size()));
        span.result("function_owners_resolved");
        return function_ids;
    }
    [[nodiscard]] auto references_from_range_page_checked(
        core::AddressRange range, std::optional<core::ReferenceRangeCursor> after, std::size_t limit) const {
        return query_->references_from_range_page_checked(range, after, limit);
    }

    /// Checks one indexed reference row for callers that only need to prove an address range is unreferenced.
    [[nodiscard]] core::Result<bool> has_masm_references_in_range(const core::AddressRange& range) const {
        telemetry::Span span{"source.provider.masm_reference_range_probe", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        if (!query_ || range.start.space.empty() || range.start.space != range.end.space ||
            range.start.offset > range.end.offset) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "MASM reference probe requires one valid address range");
            span.fail(error, "validate_range");
            return std::unexpected(error);
        }
        const auto page = query_->references_from_range_page_checked(range, {}, 1U);
        if (!page) {
            span.fail(page.error(), "read_reference_probe");
            return std::unexpected(page.error());
        }
        if (page->references.size() > 1U ||
            (!page->references.empty() &&
             (page->references.front().source.space != range.start.space ||
              page->references.front().source.offset < range.start.offset ||
              page->references.front().source.offset > range.end.offset))) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "MASM reference probe returned an invalid range row");
            span.fail(error, "validate_reference_probe");
            return std::unexpected(error);
        }
        const bool found = !page->references.empty();
        span.attribute("recode.source.provider.reference_found", found);
        span.result(found ? "reference_found" : "no_references");
        return found;
    }

    /// Streams references from one inclusive address range through bounded keyset pages without retaining pages.
    /// The visitor decides which indexed references are relevant to the materialized representation.
    template <typename Visitor>
        requires std::same_as<std::invoke_result_t<Visitor&, const core::Reference&>, core::Result<void>>
    [[nodiscard]] core::Result<SourceMasmRangeReferenceCaptureStats> capture_masm_references_in_range(
        const core::AddressRange& address_range, std::stop_token stop, Visitor&& visitor,
        std::size_t requested_page_size = 8192U) const {
        telemetry::Span span{"source.provider.masm_reference_range", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        const auto fail = [&span](const core::Error& error, std::string_view stage)
            -> core::Result<SourceMasmRangeReferenceCaptureStats> {
            span.fail(error, stage);
            return std::unexpected(error);
        };
        constexpr std::size_t maximum_page_size{8192U};
        if (!query_ || address_range.start.space.empty() || address_range.start.space != address_range.end.space ||
            address_range.start.offset > address_range.end.offset || requested_page_size == 0U ||
            requested_page_size > maximum_page_size)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "MASM reference capture requires a valid address range and page size"),
                        "validate_range");

        const auto page_size = requested_page_size;
        SourceMasmRangeReferenceCaptureStats stats;
        std::optional<core::ReferenceRangeCursor> cursor;
        std::optional<core::Address> previous_source;
        for (;;) {
            if (stop.stop_requested())
                return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                              "MASM address-range reference capture was cancelled"),
                            "cancelled");
            const auto page = query_->references_from_range_page_checked(address_range, cursor, page_size);
            if (!page)
                return fail(page.error(), "read_reference_page");
            if (page->references.size() > page_size ||
                page->references.size() > maximum_source_masm_section_reference_rows - stats.reference_row_count)
                return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "MASM address-range reference scan exceeds its 1048576-row budget"),
                            "bound_reference_rows");

            for (const auto& reference : page->references) {
                if (reference.source.space != address_range.start.space ||
                    reference.source.offset < address_range.start.offset ||
                    reference.source.offset > address_range.end.offset ||
                    (previous_source && reference.source < *previous_source))
                    return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                                  "MASM reference page contains an out-of-range or unordered source"),
                                "validate_reference_order");
                const auto visited = std::invoke(visitor, reference);
                if (!visited)
                    return fail(visited.error(), "consume_reference");
                previous_source = reference.source;
            }
            stats.reference_row_count += page->references.size();
            ++stats.page_count;

            if (!page->next_cursor)
                break;
            const auto& next = *page->next_cursor;
            const bool cursor_advances = !cursor || next.source > cursor->source ||
                                         (next.source == cursor->source &&
                                          (next.order_sequence > cursor->order_sequence ||
                                           (next.order_sequence == cursor->order_sequence &&
                                            (next.order_index > cursor->order_index ||
                                             (next.order_index == cursor->order_index &&
                                              next.entity_id.value() > cursor->entity_id.value())))));
            if (page->references.empty() || !cursor_advances ||
                next.source.space != address_range.start.space ||
                next.source.offset < address_range.start.offset || next.source.offset > address_range.end.offset ||
                (previous_source && next.source < *previous_source))
                return fail(core::Error::make(core::DiagnosticCode::projection_failure,
                                              "MASM section reference cursor did not advance consistently"),
                            "validate_reference_cursor");
            cursor = next;
        }

        span.attribute("recode.source.provider.page_count", static_cast<std::int64_t>(stats.page_count));
        span.attribute("recode.source.provider.reference_row_count",
                       static_cast<std::int64_t>(stats.reference_row_count));
        span.result("captured_indexed_pages");
        return stats;
    }
    [[nodiscard]] auto data_objects_covering_addresses(std::span<const core::Address> addresses) const {
        return query_->data_objects_covering_addresses(addresses);
    }
    [[nodiscard]] auto data_objects_in_range_page(core::AddressRange range,
                                                   std::optional<core::Address> after_start,
                                                   std::size_t limit) const {
        return query_->data_objects_in_range_page(range, after_start, limit);
    }

    /// Streams selected DataObject roots by indexed address pages without retaining more than one page in memory.
    /// The callback receives the section-clamped annotation end; the original indexed snapshot remains untouched.
    template <typename Visitor>
        requires std::invocable<Visitor&, const core::DataObject&, std::uint64_t>
    [[nodiscard]] core::Result<SourceMasmDataObjectCaptureStats> capture_masm_data_objects(
        const core::AddressRange& section_range, std::stop_token stop, Visitor&& visitor) const {
        telemetry::Span span{"source.provider.masm_data_objects", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        if (!query_ || section_range.start.space.empty() ||
            section_range.start.space != section_range.end.space ||
            section_range.start.offset > section_range.end.offset) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "MASM DataObject capture requires one valid section range and visitor");
            span.fail(error, "validate_input");
            return std::unexpected(std::move(error));
        }

        constexpr std::size_t page_size{512U};
        SourceMasmDataObjectCaptureStats stats;
        std::optional<core::Address> cursor;
        for (;;) {
            if (stop.stop_requested()) {
                auto error = core::Error::make(core::DiagnosticCode::cancelled,
                                               "MASM DataObject capture was cancelled");
                span.fail(error, "cancelled");
                return std::unexpected(std::move(error));
            }
            const auto page = data_objects_in_range_page(section_range, cursor, page_size);
            if (!page) {
                span.fail(page.error(), "read_selected_data_page");
                return std::unexpected(page.error());
            }
            if (page->objects.size() > page_size ||
                page->objects.size() > maximum_source_masm_data_object_count - stats.object_count) {
                auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                               "MASM data section exceeds its 131072-DataObject capture limit");
                span.fail(error, "bound_data_objects");
                return std::unexpected(std::move(error));
            }
            for (const auto& object : page->objects) {
                if (object.selection != core::CandidateSelectionState::selected ||
                    object.range.start.space != section_range.start.space ||
                    object.range.end.space != section_range.start.space ||
                    object.range.start.offset < section_range.start.offset ||
                    object.range.start.offset > section_range.end.offset ||
                    object.range.end.offset < object.range.start.offset) {
                    auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                   "MASM DataObject page returned a root outside its section range");
                    span.fail(error, "validate_selected_data_root");
                    return std::unexpected(std::move(error));
                }
                const auto annotation_end = std::min(object.range.end.offset, section_range.end.offset);
                stats.clipped_object_count += annotation_end != object.range.end.offset;
                const auto visited = std::invoke(visitor, object, annotation_end);
                if (!visited) {
                    span.fail(visited.error(), "consume_selected_data_root");
                    return std::unexpected(visited.error());
                }
                ++stats.object_count;
            }
            ++stats.page_count;
            if (!page->has_more)
                break;
            if (!page->next_cursor || page->objects.empty() ||
                (cursor && *page->next_cursor <= *cursor)) {
                auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                               "MASM DataObject page cursor did not advance");
                span.fail(error, "validate_page_cursor");
                return std::unexpected(std::move(error));
            }
            cursor = page->next_cursor;
        }
        span.attribute("recode.source.provider.page_count", static_cast<std::int64_t>(stats.page_count));
        span.attribute("recode.source.provider.data_object_count", static_cast<std::int64_t>(stats.object_count));
        span.attribute("recode.source.provider.clipped_data_object_count",
                       static_cast<std::int64_t>(stats.clipped_object_count));
        span.result("captured_indexed_pages");
        return stats;
    }

    /// Captures address-ordered data and label symbols for one section through bounded project-model pages.
    [[nodiscard]] core::Result<SourceMasmSectionSymbolCapture> capture_masm_section_symbols(
        const core::AddressRange& section_range, std::stop_token stop) const {
        telemetry::Span span{"source.provider.masm_section_symbols", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        if (!query_ || section_range.start.space.empty() ||
            section_range.start.space != section_range.end.space ||
            section_range.start.offset > section_range.end.offset) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "MASM section symbol capture requires one valid address range");
            span.fail(error, "validate_range");
            return std::unexpected(std::move(error));
        }

        constexpr std::size_t page_size{512U};
        constexpr std::size_t maximum_symbols{131'072U};
        SourceMasmSectionSymbolCapture capture;
        std::optional<core::contracts::ProjectModelAddressCursor> cursor;
        bool first_page = true;
        for (;;) {
            if (stop.stop_requested()) {
                auto error = core::Error::make(core::DiagnosticCode::cancelled,
                                               "MASM section symbol capture was cancelled");
                span.fail(error, "cancelled");
                return std::unexpected(std::move(error));
            }
            core::contracts::ProjectModelAddressCursorPageRequest request;
            request.kind = core::contracts::ProjectModelAddressPageKind::symbols;
            request.start_address = first_page ? std::optional<core::Address>{section_range.start} : std::nullopt;
            request.cursor = first_page ? std::nullopt : cursor;
            request.limit = page_size;
            const auto page = project_model_address_cursor_page(request);
            if (!page) {
                span.fail(page.error(), "read_symbol_page");
                return std::unexpected(page.error());
            }
            const auto* symbols = std::get_if<std::vector<core::Symbol>>(&page->rows);
            if (symbols == nullptr || symbols->size() > page_size) {
                auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                               "Address cursor returned an invalid MASM symbol page");
                span.fail(error, "validate_symbol_page");
                return std::unexpected(std::move(error));
            }

            bool reached_section_end{};
            for (const auto& symbol : *symbols) {
                if (!symbol.address)
                    continue;
                if (symbol.address->space != section_range.start.space ||
                    symbol.address->offset > section_range.end.offset) {
                    reached_section_end = true;
                    break;
                }
                if (symbol.address->offset < section_range.start.offset ||
                    (symbol.kind != core::SymbolKind::data && symbol.kind != core::SymbolKind::label))
                    continue;
                capture.symbols_by_identity.emplace_back(symbol.id.value(), *symbol.address);
                if (symbol.kind == core::SymbolKind::data && symbol.source == core::SymbolSource::import &&
                    symbol.name.starts_with("__imp_") && symbol.name.size() > 6U)
                    capture.imported_globals.push_back({symbol.id.value(), *symbol.address, symbol.name});
                if (capture.symbols_by_identity.size() > maximum_symbols) {
                    auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                   "MASM data section exceeds its 131072-symbol capture limit");
                    span.fail(error, "bound_section_symbols");
                    return std::unexpected(std::move(error));
                }
            }
            ++capture.page_count;
            if (reached_section_end || !page->has_more)
                break;
            if (!page->next_cursor || symbols->empty() ||
                (!cursor && page->next_cursor->address < section_range.start) ||
                (cursor && (page->next_cursor->address < cursor->address ||
                            (page->next_cursor->address == cursor->address &&
                             page->next_cursor->entity_id <= cursor->entity_id)))) {
                auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                               "MASM section symbol cursor did not advance");
                span.fail(error, "validate_symbol_cursor");
                return std::unexpected(std::move(error));
            }
            cursor = page->next_cursor;
            first_page = false;
        }

        std::ranges::sort(capture.symbols_by_identity, {}, &std::pair<std::string, core::Address>::first);
        capture.symbols_by_identity.erase(
            std::unique(capture.symbols_by_identity.begin(), capture.symbols_by_identity.end(),
                        [](const auto& left, const auto& right) { return left.first == right.first; }),
            capture.symbols_by_identity.end());
        std::ranges::sort(capture.imported_globals, [](const auto& left, const auto& right) {
            return std::tie(left.address, left.entity_id) < std::tie(right.address, right.entity_id);
        });
        capture.imported_globals.erase(
            std::unique(capture.imported_globals.begin(), capture.imported_globals.end(),
                        [](const auto& left, const auto& right) { return left.entity_id == right.entity_id; }),
            capture.imported_globals.end());
        span.attribute("recode.source.provider.page_count", static_cast<std::int64_t>(capture.page_count));
        span.attribute("recode.source.provider.symbol_count",
                       static_cast<std::int64_t>(capture.symbols_by_identity.size()));
        span.result("captured_indexed_pages");
        return capture;
    }
    [[nodiscard]] auto nearest_generated_global_symbols_at_or_before(
        std::span<const core::Address> addresses) const {
        return query_->nearest_generated_global_symbols_at_or_before(addresses);
    }
    [[nodiscard]] auto function_prototypes_at(std::span<const core::Address> addresses) const {
        return query_->function_prototypes_at(addresses);
    }
    [[nodiscard]] auto symbols_by_identity_checked(std::span<const std::string> ids) const {
        return query_->symbols_by_identity_checked(ids);
    }
    [[nodiscard]] auto data_types_by_identity_checked(std::span<const std::string> ids) const {
        return query_->data_types_by_identity_checked(ids);
    }
    /// Loads only the transitive type graph rooted by one bounded set of stable project type identities.
    /// Primitive/transient signature spellings are intentionally left to the caller's mangler.
    [[nodiscard]] core::Result<std::vector<core::DataTypeDescriptor>> data_type_closure_checked(
        std::span<const std::string> roots, std::size_t maximum_type_count = 16'384U) const {
        constexpr std::size_t batch_size{core::contracts::maximum_project_model_type_descriptor_lookup_count};
        if (maximum_type_count == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A project type closure requires a positive type budget"));

        std::vector<std::string> pending;
        pending.reserve(std::min(roots.size(), maximum_type_count));
        std::unordered_set<std::string> requested;
        requested.reserve(std::min(roots.size() * 2U, maximum_type_count));
        const auto enqueue = [&](std::string_view id) {
            if ((!id.starts_with("type.") && !id.starts_with("ghidra.type.")) ||
                !requested.emplace(id).second)
                return true;
            if (requested.size() > maximum_type_count)
                return false;
            pending.emplace_back(id);
            return true;
        };
        for (const auto& root : roots)
            if (!enqueue(root))
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Project type closure exceeds its configured type budget"));

        std::vector<core::DataTypeDescriptor> types;
        types.reserve(std::min(pending.size(), maximum_type_count));
        for (std::size_t cursor{}; cursor < pending.size();) {
            const auto count = std::min(batch_size, pending.size() - cursor);
            const auto selected = query_->data_types_by_identity_checked(
                std::span<const std::string>{pending}.subspan(cursor, count));
            if (!selected)
                return std::unexpected(selected.error());
            cursor += count;
            for (const auto& type : *selected) {
                types.push_back(type);
                if (!type.element_type.empty() && !enqueue(type.element_type))
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Project type closure exceeds its configured type budget"));
                if (type.function_signature) {
                    const auto& signature = *type.function_signature;
                    if (!signature.return_type.empty() && !enqueue(signature.return_type))
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Project type closure exceeds its configured type budget"));
                    for (const auto& parameter : signature.parameters)
                        if (!parameter.type_id.empty() && !enqueue(parameter.type_id))
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_unavailable,
                                "Project type closure exceeds its configured type budget"));
                }
            }
        }
        std::ranges::sort(types, {}, &core::DataTypeDescriptor::id);
        types.erase(std::unique(types.begin(), types.end(), [](const auto& left, const auto& right) {
                        return left.id == right.id;
                    }),
                    types.end());
        return types;
    }
    [[nodiscard]] auto source_file_function_linkages(const core::SourceFileIdentity& identity) const {
        return runtime_access_->source_file_function_linkages(identity);
    }
    [[nodiscard]] auto source_file_source_map(const core::SourceFileIdentity& identity) const {
        return runtime_access_->source_file_source_map(identity);
    }
    [[nodiscard]] auto source_function_linkages(std::span<const std::string> ids) const {
        return runtime_access_->source_function_linkages(ids);
    }
    [[nodiscard]] auto source_global_linkages(std::span<const std::string> ids) const {
        return runtime_access_->source_global_linkages(ids);
    }
    [[nodiscard]] auto read_project_memory(core::Address address, std::size_t size) const {
        return runtime_access_->read_project_memory(std::move(address), size);
    }
    [[nodiscard]] auto decode_instruction(const core::contracts::DecodeRequest& request) const {
        return runtime_access_->decode_instruction(request);
    }

private:
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    std::shared_ptr<const core::contracts::ISourceMaterializationRuntimeAccess> runtime_access_;
};

/// Runtime adapter for the durable source-file generation index.
/// It keeps source publication state and generation fencing out of RPC code.
struct ProjectSourceMaterializationPublicationResult final {
    std::uint64_t generation{};
    std::optional<std::string> previous_relative_path;
    bool bytes_changed{};
    bool superseded{};
};

class ProjectSourceMaterializationFileIndexProvider final {
public:
    explicit ProjectSourceMaterializationFileIndexProvider(
        std::shared_ptr<recode::runtime::decompilation_index::SqliteDependencyIndex> dependency_index)
        : dependency_index_(std::move(dependency_index)) {}

    [[nodiscard]] bool available() const noexcept { return dependency_index_ != nullptr; }

    [[nodiscard]] core::Result<std::optional<recode::runtime::decompilation_index::SourceFileIndexRecord>>
    source_file_record(const core::SourceFileIdentity& identity) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Source-file index provider is unavailable"));
        return dependency_index_->source_file_record(identity);
    }

    /// Loads a bounded set of existing source-file publication records selected by stable identities.
    [[nodiscard]] auto source_file_records_if_present(
        std::span<const core::SourceFileIdentity> identities) const {
        telemetry::Span span{"source.provider.file_index.records", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.file_index.requested_count",
                       static_cast<std::int64_t>(identities.size()));
        if (!dependency_index_ || identities.empty() || identities.size() > 500U) {
            auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                           "Source-file publication lookup requires 1 to 500 identities");
            span.fail(error, "invalid_file_record_batch");
            return core::Result<std::vector<recode::runtime::decompilation_index::SourceFileIndexRecord>>{
                std::unexpected(std::move(error))};
        }
        auto records = dependency_index_->source_file_records_if_present(identities);
        if (!records) {
            span.fail(records.error(), "file_record_query_failed");
            return records;
        }
        span.attribute("recode.source.provider.file_index.result_count",
                       static_cast<std::int64_t>(records->size()));
        span.result("bounded_file_records_loaded");
        return records;
    }

    /// Loads indexed section-part records for one owner above a retained part boundary.
    [[nodiscard]] auto source_file_records_for_artifact_owner_after_part(std::string_view owner_id,
                                                                         std::uint32_t part_index) const {
        if (!dependency_index_)
            return core::Result<std::vector<recode::runtime::decompilation_index::SourceFileIndexRecord>>{
                std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                  "Source-file index provider is unavailable"))};
        return dependency_index_->source_file_records_for_artifact_owner_after_part(owner_id, part_index);
    }

    [[nodiscard]] core::Result<recode::runtime::decompilation_index::SourceFilePublicationPreparation>
    prepare_publication(const core::SourceFileIdentity& identity, std::string_view relative_path,
                        std::uint64_t requested_generation, std::uint64_t project_revision) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Source-file index provider is unavailable"));
        return dependency_index_->prepare_source_file_publication(identity, relative_path, requested_generation,
                                                                  project_revision);
    }

    [[nodiscard]] core::Result<void> commit_publication(
        const core::SourceMaterializedFile& file,
        std::optional<std::uint64_t> committed_generation = std::nullopt) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Source-file index provider is unavailable"));
        return dependency_index_->publish_source_file_snapshot(file, committed_generation);
    }

    /// Coordinates the generation fence, bounded disk write, and SQLite snapshot commit for one physical output.
    /// @param file Exact service output, including its source-map and dependency facts.
    /// @param output_root Project-owned generated-source root (normally `<project>/recode`).
    /// @return The committed generation and prior path, or `superseded` when a newer complete generation won.
    [[nodiscard]] core::Result<ProjectSourceMaterializationPublicationResult>
    publish_materialized_file(const core::SourceMaterializedFile& file,
                              const std::filesystem::path& output_root) const {
        telemetry::Span span{"source.runtime.indexed_publication", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.runtime.publication.identity", file.source_identity.id);
        span.attribute("recode.source.runtime.publication.relative_path", file.relative_path);
        span.attribute("recode.source.runtime.publication.content_bytes",
                       static_cast<std::int64_t>(file.content.size()));
        span.attribute("recode.source.runtime.publication.map_entries",
                       static_cast<std::int64_t>(file.source_map.size()));
        const auto fail = [&span](core::Error error, std::string_view stage)
            -> core::Result<ProjectSourceMaterializationPublicationResult> {
            span.fail(error, stage);
            return std::unexpected(std::move(error));
        };
        if (!dependency_index_ || output_root.empty() || file.source_identity.id.empty() ||
            file.source_identity.id.size() > 4096U || file.relative_path.empty() || file.content_digest.empty())
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Indexed source publication requires an index, output root, identity, path, and digest"),
                        "invalid_request");
        const std::filesystem::path relative_path{file.relative_path};
        if (relative_path.is_absolute() || relative_path.has_root_name() || relative_path.has_root_directory() ||
            std::ranges::any_of(relative_path, [](const auto& component) {
                return component.empty() || component == "." || component == "..";
            }) || (relative_path.extension() != ".h" && relative_path.extension() != ".cpp"))
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Indexed source publication rejected an unsafe or unsupported output path"),
                        "invalid_output_path");

        static std::array<std::mutex, 128U> path_mutexes;
        const auto lock_started = std::chrono::steady_clock::now();
        std::unique_lock path_lock{path_mutexes[std::hash<std::string_view>{}(file.relative_path) % path_mutexes.size()]};
        span.attribute("recode.source.runtime.publication.path_lock_wait_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - lock_started)
                           .count());
        const auto target = output_root / relative_path;
        const auto already_superseded = [&]() -> core::Result<bool> {
            const auto latest = source_file_record(file.source_identity);
            if (!latest)
                return std::unexpected(latest.error());
            if (!latest->has_value() || latest->value().pending ||
                latest->value().relative_path != file.relative_path ||
                latest->value().project_revision < file.project_revision ||
                latest->value().generation < file.generation ||
                (latest->value().project_revision == file.project_revision &&
                 latest->value().generation == file.generation))
                return false;
            std::error_code status_error;
            const bool target_is_regular_file = std::filesystem::is_regular_file(target, status_error);
            if (status_error == std::errc::no_such_file_or_directory)
                return false;
            if (status_error)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::io_failure,
                    "Unable to inspect the selected generated source file: " + status_error.message()));
            return target_is_regular_file;
        };
        const auto prior_generation_won = already_superseded();
        if (!prior_generation_won)
            return fail(prior_generation_won.error(), "inspect_current_generation");
        if (*prior_generation_won) {
            span.result("superseded_by_published_generation");
            return ProjectSourceMaterializationPublicationResult{.superseded = true};
        }

        const auto preparation = prepare_publication(file.source_identity, file.relative_path, file.generation,
                                                     file.project_revision);
        if (!preparation) {
            if (preparation.error().code == core::DiagnosticCode::conflict) {
                const auto retry_state = already_superseded();
                if (retry_state && *retry_state) {
                    span.result("superseded_by_published_generation");
                    return ProjectSourceMaterializationPublicationResult{.superseded = true};
                }
                if (!retry_state)
                    return fail(retry_state.error(), "recheck_current_generation");
            }
            return fail(preparation.error(), "prepare_index_generation");
        }

        const auto published = GeneratedSourceFilePublisher::publish(target, file.content);
        if (!published)
            return fail(published.error(), "write_source_bytes");
        if (const auto committed = commit_publication(file, preparation->generation); !committed)
            return fail(committed.error(), "commit_source_snapshot");

        span.attribute("recode.source.runtime.publication.generation",
                       static_cast<std::int64_t>(preparation->generation));
        span.attribute("recode.source.runtime.publication.bytes_changed", *published);
        span.result("published");
        return ProjectSourceMaterializationPublicationResult{preparation->generation,
                                                              preparation->previous_relative_path, *published, false};
    }

    [[nodiscard]] core::Result<void> remove_file(const core::SourceFileIdentity& identity) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Source-file index provider is unavailable"));
        return dependency_index_->remove_source_file(identity);
    }

    /// Removes one bounded batch of source-file index rows in a single transaction.
    [[nodiscard]] core::Result<void> remove_files(std::span<const core::SourceFileIdentity> identities) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Source-file index provider is unavailable"));
        return dependency_index_->remove_source_files(identities);
    }

    [[nodiscard]] auto source_file_index_summary() const {
        return dependency_index_->source_file_index_summary();
    }

    [[nodiscard]] auto latest_source_file_project_revision() const {
        return dependency_index_->latest_source_file_project_revision();
    }

    [[nodiscard]] auto latest_source_file_generation() const {
        return dependency_index_->latest_source_file_generation();
    }

    [[nodiscard]] auto source_map_snapshot(const core::SourceFileIdentity& identity) const {
        return dependency_index_->source_file_source_map(identity);
    }

    [[nodiscard]] auto source_map_candidates(const core::SourceFileIdentity& identity, std::uint32_t line,
                                             std::uint32_t column) const {
        return dependency_index_->source_file_source_map_candidates(identity, line, column);
    }

    [[nodiscard]] auto query_source_function_dependencies(std::span<const std::string> function_ids) const {
        return dependency_index_->query_source_function_dependencies(function_ids);
    }

    [[nodiscard]] auto query_direct_source_callee_snapshot(std::string_view function_id) const {
        return dependency_index_->query_direct_source_callee_snapshot(function_id);
    }

private:
    std::shared_ptr<recode::runtime::decompilation_index::SqliteDependencyIndex> dependency_index_;
};

/// Runtime provider for bounded native dependency and exact-address symbol inputs consumed by source rendering.
/// The pinned query and dependency index belong to one project generation and are never retained past this request.
class ProjectSourceMaterializationInputProvider final : public core::contracts::ISourceMaterializationInputProvider {
public:
    ProjectSourceMaterializationInputProvider(
        std::shared_ptr<const core::contracts::IProjectQuery> query,
        std::shared_ptr<recode::runtime::decompilation_index::SqliteDependencyIndex> dependency_index)
        : query_(std::move(query)), dependency_index_(std::move(dependency_index)) {}

    [[nodiscard]] core::Result<void> populate(core::SourceMaterializationInput& input,
                                              std::stop_token stop) const override {
        telemetry::Span span{"source.provider.function_dependencies", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.file_id_bytes", static_cast<std::int64_t>(input.file.id.size()));
        span.attribute("recode.source.provider.function_count", static_cast<std::int64_t>(input.functions.size()));
        if (stop.stop_requested())
            return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                          "Source input capture was cancelled before dependency reads"),
                        "cancelled_before_read");
        // Headers consume declarations and include plans only; implementation references and local types are not
        // relevant to their bytes and would only add SQLite contention.
        if (input.file.kind != core::GeneratedSourceFileKind::implementation || input.functions.empty()) {
            input.function_dependencies.clear();
            span.result("function_dependencies_not_required");
            return {};
        }
        if (!query_ || !dependency_index_)
            return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "Function source dependencies require a pinned project query and index"),
                        "provider_unavailable");
        if (query_->current_revision().value != input.project_revision)
            return fail(core::Error::make(core::DiagnosticCode::conflict,
                                          "Source input and runtime provider do not share the same project revision"),
                        "revision_mismatch");

        // Some imported signatures retain a readable C++ type spelling instead of a stable descriptor ID. Resolve
        // only those roots from this bounded file input, and only when the spelling names one unique project type.
        // This lets the materializer map members using current snapshot metadata even when a cached native artifact
        // has an older scalar signature; no generated source text is parsed here.
        // Preserve the first slot for each identity, but refresh it whenever an indexed query returns the
        // authoritative project descriptor. Source inputs can carry a cached descriptor with the same stable ID
        // but an older kind/alias target; mangling must follow the pinned SQLite snapshot, not that stale copy.
        std::unordered_map<std::string, std::size_t> signature_type_indices;
        signature_type_indices.reserve(input.types.size() + 64U);
        for (std::size_t index{}; index < input.types.size(); ++index)
            signature_type_indices.try_emplace(input.types[index].id, index);
        std::size_t signature_type_closure_conflict_count{};
        const auto descriptor_is_loaded = [&signature_type_indices](std::string_view id) {
            return signature_type_indices.contains(std::string{id});
        };
        const auto upsert_signature_type = [&input, &signature_type_indices,
                                            &signature_type_closure_conflict_count](const auto& descriptor) {
            const auto loaded = signature_type_indices.find(descriptor.id);
            if (loaded == signature_type_indices.end()) {
                const auto index = input.types.size();
                input.types.push_back(descriptor);
                signature_type_indices.emplace(descriptor.id, index);
                return index;
            }
            auto& current = input.types[loaded->second];
            if (current.kind != descriptor.kind || current.name != descriptor.name ||
                current.namespace_name != descriptor.namespace_name || current.element_type != descriptor.element_type ||
                current.size != descriptor.size)
                ++signature_type_closure_conflict_count;
            current = descriptor;
            return loaded->second;
        };
        const auto signature_type_name = [](std::string_view spelling)
            -> std::optional<std::pair<std::string, std::string>> {
            while (spelling.starts_with("::"))
                spelling.remove_prefix(2U);
            const auto trim = [](std::string_view text) {
                const auto first = text.find_first_not_of(" \t\r\n");
                return first == std::string_view::npos ? std::string_view{}
                    : text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1U);
            };
            spelling = trim(spelling);
            while (!spelling.empty() && (spelling.back() == '*' || spelling.back() == '&')) {
                spelling.remove_suffix(1U);
                spelling = trim(spelling);
            }
            for (const auto qualifier : {std::string_view{"const "}, std::string_view{"volatile "},
                                         std::string_view{"struct "}, std::string_view{"class "},
                                         std::string_view{"union "}, std::string_view{"enum "}})
                if (spelling.starts_with(qualifier)) {
                    spelling.remove_prefix(qualifier.size());
                    spelling = trim(spelling);
                }
            if (spelling.empty() || !std::ranges::all_of(spelling, [](unsigned char character) {
                    return std::isalnum(character) != 0 || character == '_' || character == ':';
                }))
                return std::nullopt;
            const auto separator = spelling.rfind("::");
            const auto name = separator == std::string_view::npos ? spelling : spelling.substr(separator + 2U);
            const auto name_space = separator == std::string_view::npos ? std::string_view{}
                                                                        : spelling.substr(0U, separator);
            if (name.empty() || !std::ranges::all_of(name, [](unsigned char character) {
                    return std::isalnum(character) != 0 || character == '_';
                }))
                return std::nullopt;
            return std::pair{std::string{name_space}, std::string{name}};
        };
        std::set<std::pair<std::string, std::string>> unresolved_signature_type_names;
        std::vector<std::string> resolved_signature_type_roots;
        const auto collect_signature_type_name = [&](std::string_view spelling) {
            if (descriptor_is_loaded(spelling))
                return;
            if (const auto name = signature_type_name(spelling))
                unresolved_signature_type_names.emplace(*name);
        };
        for (const auto& function : input.functions)
            if (function.signature) {
                collect_signature_type_name(function.signature->return_type.value());
                for (const auto& parameter : function.signature->parameters)
                    collect_signature_type_name(parameter.type.value());
            }
        for (const auto& artifact : input.function_artifacts)
            if (artifact.signature) {
                collect_signature_type_name(artifact.signature->return_type.value());
                for (const auto& parameter : artifact.signature->parameters)
                    collect_signature_type_name(parameter.type.value());
            }
        constexpr std::size_t maximum_signature_name_resolutions{128U};
        if (unresolved_signature_type_names.size() > maximum_signature_name_resolutions)
            return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                          "Unresolved source signature names exceed the bounded runtime lookup budget"),
                        "signature_name_budget_exceeded");
        std::size_t signature_name_lookup_count{};
        std::size_t signature_name_alias_lookup_count{};
        std::size_t signature_name_resolved_count{};
        for (const auto& [name_space, name] : unresolved_signature_type_names) {
            if (stop.stop_requested())
                return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                              "Source signature type resolution was cancelled between names"),
                            "signature_name_resolution_cancelled");
            const auto lookup = [&](std::string_view candidate_namespace, std::string_view candidate_name,
                                    bool alias) -> core::Result<bool> {
                const auto selected = candidate_namespace.empty()
                                          ? query_->data_type_by_unqualified_name(candidate_name)
                                          : query_->data_type_by_name(candidate_namespace, candidate_name);
                if (!selected)
                    return std::unexpected(selected.error());
                ++signature_name_lookup_count;
                if (alias)
                    ++signature_name_alias_lookup_count;
                if (!selected->has_value())
                    return false;
                resolved_signature_type_roots.push_back(selected->value().id);
                const bool was_loaded = descriptor_is_loaded(selected->value().id);
                (void)upsert_signature_type(**selected);
                if (!was_loaded)
                    ++signature_name_resolved_count;
                return true;
            };
            auto resolved = lookup(name_space, name, false);
            if (!resolved)
                return fail(resolved.error(), "signature_name_lookup_failed");
            if (*resolved)
                continue;

            // Native/recovered signatures can retain a source spelling from an import namespace that is not part of
            // the current type descriptor, and some emitters add a trailing underscore before pointer markers
            // (for example, `engine::Ped_*`). Keep the exact qualified lookup authoritative, then use the persisted
            // unique-name index as a bounded fallback. That index returns no value for ambiguous leaf names, so this
            // cannot silently select one of several same-named project types.
            auto leaf_name = std::string_view{name};
            if (leaf_name.size() > 1U && leaf_name.back() == '_')
                leaf_name.remove_suffix(1U);
            else
                continue;
            resolved = lookup(name_space, leaf_name, true);
            if (!resolved)
                return fail(resolved.error(), "signature_name_alias_lookup_failed");
            if (*resolved || name_space.empty())
                continue;
            resolved = lookup({}, leaf_name, true);
            if (!resolved)
                return fail(resolved.error(), "signature_name_unqualified_alias_lookup_failed");
        }
        span.attribute("recode.source.provider.signature_name_lookup_count",
                       static_cast<std::int64_t>(signature_name_lookup_count));
        span.attribute("recode.source.provider.signature_name_alias_lookup_count",
                       static_cast<std::int64_t>(signature_name_alias_lookup_count));
        span.attribute("recode.source.provider.signature_name_resolved_count",
                       static_cast<std::int64_t>(signature_name_resolved_count));

        // Linkage mangling consumes the same canonical aliases as source rendering. Load their bounded pointer,
        // array, typedef, and nested function-type closure here, in indexed batches, so the pure materializer never
        // guesses that an imported typedef is a user-defined aggregate from a transient source spelling.
        constexpr std::size_t maximum_signature_type_closure{4096U};
        constexpr std::size_t signature_type_batch_size{400U};
        std::vector<std::string> pending_signature_type_ids;
        std::unordered_set<std::string> requested_signature_type_ids;
        const auto enqueue_signature_type = [&](std::string_view type_id) {
            if (!type_id.starts_with("type.") && !type_id.starts_with("ghidra.type."))
                return true;
            if (!requested_signature_type_ids.emplace(type_id).second)
                return true;
            if (requested_signature_type_ids.size() > maximum_signature_type_closure)
                return false;
            pending_signature_type_ids.emplace_back(type_id);
            return true;
        };
        for (const auto& type_id : resolved_signature_type_roots)
            if (!enqueue_signature_type(type_id))
                return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "Function signature type closure exceeds its 4096-type budget"),
                            "signature_type_budget_exceeded");
        const auto collect_signature_type_roots = [&](const core::FunctionSignature& signature) {
            if (!enqueue_signature_type(signature.return_type.value()))
                return false;
            for (const auto& parameter : signature.parameters)
                if (!enqueue_signature_type(parameter.type.value()))
                    return false;
            return true;
        };
        for (const auto& function : input.functions)
            if (function.signature && !collect_signature_type_roots(*function.signature))
                return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "Function signature type closure exceeds its 4096-type budget"),
                            "signature_type_budget_exceeded");
        for (const auto& artifact : input.function_artifacts)
            if (artifact.signature && !collect_signature_type_roots(*artifact.signature))
                return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "Function signature type closure exceeds its 4096-type budget"),
                            "signature_type_budget_exceeded");

        std::size_t signature_type_closure_batch_count{};
        for (std::size_t cursor{}; cursor < pending_signature_type_ids.size();) {
            if (stop.stop_requested())
                return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                              "Signature type loading was cancelled between indexed batches"),
                            "signature_type_closure_cancelled");
            const auto count = std::min(signature_type_batch_size, pending_signature_type_ids.size() - cursor);
            const auto selected = query_->data_types_by_identity_checked(
                std::span<const std::string>{pending_signature_type_ids}.subspan(cursor, count));
            if (!selected)
                return fail(selected.error(), "signature_type_batch_query_failed");
            for (const auto& type : *selected) {
                const auto descriptor_index = upsert_signature_type(type);
                const auto& descriptor = input.types[descriptor_index];
                if ((descriptor.kind == core::DataTypeKind::pointer || descriptor.kind == core::DataTypeKind::array ||
                     descriptor.kind == core::DataTypeKind::typedef_type) &&
                    !descriptor.element_type.empty() && !enqueue_signature_type(descriptor.element_type))
                    return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                  "Function signature type closure exceeds its 4096-type budget"),
                                "signature_type_budget_exceeded");
                if (descriptor.kind == core::DataTypeKind::function_definition && descriptor.function_signature) {
                    if (!enqueue_signature_type(descriptor.function_signature->return_type) ||
                        !std::ranges::all_of(descriptor.function_signature->parameters,
                                             [&](const auto& parameter) {
                                                 return enqueue_signature_type(parameter.type_id);
                                             }))
                        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                      "Function signature type closure exceeds its 4096-type budget"),
                                    "signature_type_budget_exceeded");
                }
            }
            cursor += count;
            ++signature_type_closure_batch_count;
        }
        span.attribute("recode.source.provider.signature_type_closure_count",
                       static_cast<std::int64_t>(requested_signature_type_ids.size()));
        span.attribute("recode.source.provider.signature_type_closure_batch_count",
                       static_cast<std::int64_t>(signature_type_closure_batch_count));
        span.attribute("recode.source.provider.signature_type_closure_conflict_count",
                       static_cast<std::int64_t>(signature_type_closure_conflict_count));

        std::vector<std::string> function_ids;
        function_ids.reserve(input.functions.size());
        for (const auto& function : input.functions)
            function_ids.push_back(function.key.entity.value());
        constexpr std::size_t function_batch_size{500U};
        input.function_dependencies.clear();
        input.function_dependencies.reserve(function_ids.size());
        std::size_t dependency_batches{};
        for (std::size_t offset{}; offset < function_ids.size(); offset += function_batch_size) {
            if (stop.stop_requested())
                return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                              "Source dependency capture was cancelled between identity batches"),
                            "cancelled_between_batches");
            const auto count = std::min(function_batch_size, function_ids.size() - offset);
            const auto snapshots = dependency_index_->query_source_function_dependencies(
                std::span<const std::string>{function_ids}.subspan(offset, count));
            if (!snapshots)
                return fail(snapshots.error(), "dependency_index_read_failed");
            input.function_dependencies.insert(input.function_dependencies.end(), snapshots->begin(),
                                               snapshots->end());
            ++dependency_batches;
        }

        // Resolve only exact data/label addresses recorded as memory-region dependencies. This preserves the
        // materializer's current global-name behavior without enumerating the project symbol catalog.
        struct FunctionAddressUse final {
            std::size_t function_index{};
            core::Address address;
        };
        constexpr std::size_t maximum_address_resolutions{16384U};
        std::vector<FunctionAddressUse> uses;
        std::map<std::pair<std::string, std::uint64_t>, core::Address> unique_addresses;
        bool address_budget_exceeded{};
        for (std::size_t function_index{}; function_index < input.function_dependencies.size(); ++function_index) {
            auto& snapshot = input.function_dependencies[function_index];
            for (const auto& dependency : snapshot.dependencies) {
                if (dependency.entity_kind != core::SourceDependencyEntityKind::memory_region)
                    continue;
                const auto separator = dependency.entity_id.find(':');
                if (separator == std::string::npos || separator == 0U || separator + 1U >= dependency.entity_id.size())
                    continue;
                const auto space = std::string_view{dependency.entity_id}.substr(0U, separator);
                auto number = std::string_view{dependency.entity_id}.substr(separator + 1U);
                if (number.starts_with("0x") || number.starts_with("0X"))
                    number.remove_prefix(2U);
                if (number.empty())
                    continue;
                std::uint64_t offset{};
                const auto [parsed_end, parse_error] =
                    std::from_chars(number.data(), number.data() + number.size(), offset, 16);
                if (parse_error != std::errc{} || parsed_end != number.data() + number.size())
                    continue;
                const auto key = std::pair{std::string{space}, offset};
                auto found = unique_addresses.find(key);
                if (found == unique_addresses.end()) {
                    if (unique_addresses.size() >= maximum_address_resolutions) {
                        address_budget_exceeded = true;
                        snapshot.coverage = core::SourceDependencyCoverage::partial;
                        break;
                    }
                    found = unique_addresses.emplace(
                        key, core::Address{core::AddressSpaceId{std::string{space}}, offset}).first;
                }
                uses.push_back({function_index, found->second});
            }
            if (address_budget_exceeded)
                break;
        }

        std::size_t resolved_symbol_count{};
        if (!uses.empty()) {
            if (stop.stop_requested())
                return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                              "Source dependency capture was cancelled before address lookup"),
                            "cancelled_before_symbol_lookup");
            std::vector<core::AddressRange> ranges;
            ranges.reserve(unique_addresses.size());
            for (const auto& [key, address] : unique_addresses) {
                static_cast<void>(key);
                ranges.emplace_back(address, address);
            }
            std::map<std::pair<std::string, std::uint64_t>, std::set<std::string, std::less<>>> symbol_ids_by_address;
            for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
                const auto symbols = query_->symbols_of_kind_in_address_ranges(kind, ranges);
                if (!symbols)
                    return fail(symbols.error(), "address_symbol_lookup_failed");
                for (const auto& symbol : *symbols)
                    if (symbol.address && !symbol.id.value().empty()) {
                        symbol_ids_by_address[{symbol.address->space.name(), symbol.address->offset}].emplace(
                            symbol.id.value());
                        ++resolved_symbol_count;
                    }
            }
            for (const auto& use : uses) {
                const auto found = symbol_ids_by_address.find({use.address.space.name(), use.address.offset});
                if (found == symbol_ids_by_address.end())
                    continue;
                auto& dependencies = input.function_dependencies[use.function_index].dependencies;
                for (const auto& symbol_id : found->second)
                    if (std::ranges::none_of(dependencies, [&](const core::SourceEntityDependency& dependency) {
                            return dependency.entity_kind == core::SourceDependencyEntityKind::global_symbol &&
                                   dependency.entity_id == symbol_id;
                        }))
                        dependencies.push_back({.entity_kind = core::SourceDependencyEntityKind::global_symbol,
                                                .entity_id = symbol_id});
            }
        }
        span.attribute("recode.source.provider.dependency_batches", static_cast<std::int64_t>(dependency_batches));
        span.attribute("recode.source.provider.address_count", static_cast<std::int64_t>(unique_addresses.size()));
        span.attribute("recode.source.provider.resolved_symbol_count", static_cast<std::int64_t>(resolved_symbol_count));
        span.attribute("recode.source.provider.address_budget_exceeded", address_budget_exceeded);
        span.result("bounded_inputs_populated");
        return {};
    }

private:
    [[nodiscard]] core::Result<void> fail(core::Error error, std::string_view result) const {
        telemetry::Span span{"source.provider.function_dependencies.failure", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.provider.error_code", static_cast<std::int64_t>(error.code));
        span.fail(error, result);
        return std::unexpected(std::move(error));
    }

    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    std::shared_ptr<recode::runtime::decompilation_index::SqliteDependencyIndex> dependency_index_;
};

/// Reads indexed reference pages for one bounded MASM file from the runtime project query.
/// The maximum working set is 25,000 source addresses, 8,192 references total, and 256 per source address.
[[nodiscard]] core::Result<SourceMasmReferenceCapture>
capture_masm_references(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                        std::span<const core::Address> source_addresses, std::string_view relative_path,
                        std::stop_token stop = {}) {
    constexpr std::size_t maximum_source_addresses{25'000U};
    constexpr std::size_t maximum_references{8'192U};
    constexpr std::size_t maximum_references_per_address{256U};
    constexpr std::size_t source_batch_size{64U};
    constexpr std::size_t reference_page_size{64U};

    telemetry::Span span{"source.provider.masm_reference_capture", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    span.attribute("recode.source.provider.relative_path", relative_path);
    span.attribute("recode.source.provider.requested_address_count",
                   static_cast<std::int64_t>(source_addresses.size()));
    const auto fail = [&span](core::Error error, std::string_view result)
        -> core::Result<SourceMasmReferenceCapture> {
        span.fail(error, result);
        return std::unexpected(std::move(error));
    };
    if (!query)
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "MASM reference capture requires a pinned project query"),
                    "missing_project_query");
    if (source_addresses.size() > maximum_source_addresses)
        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                      "MASM reference capture exceeds its 25000-address file bound"),
                    "source_address_budget_exceeded");
    if (stop.stop_requested())
        return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                      "MASM reference capture was cancelled before indexed reads"),
                    "cancelled_before_read");

    std::vector<core::Address> addresses(source_addresses.begin(), source_addresses.end());
    std::ranges::sort(addresses);
    addresses.erase(std::unique(addresses.begin(), addresses.end()), addresses.end());
    SourceMasmReferenceCapture capture;
    capture.unique_source_address_count = addresses.size();
    for (std::size_t batch_offset{}; batch_offset < addresses.size(); batch_offset += source_batch_size) {
        if (stop.stop_requested())
            return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                          "MASM reference capture was cancelled between address batches"),
                        "cancelled_between_batches");
        const auto batch_count = std::min(source_batch_size, addresses.size() - batch_offset);
        const auto batch = std::span<const core::Address>{addresses}.subspan(batch_offset, batch_count);
        for (std::size_t page_offset{};; page_offset += reference_page_size) {
            if (stop.stop_requested())
                return fail(core::Error::make(core::DiagnosticCode::cancelled,
                                              "MASM reference capture was cancelled between reference pages"),
                            "cancelled_between_pages");
            const auto pages = query->references_from_pages(batch, page_offset, reference_page_size);
            if (!pages)
                return fail(pages.error(), "reference_page_query_failed");
            ++capture.page_count;
            if (pages->size() != batch_count)
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "MASM reference batch returned an inconsistent page count"),
                            "inconsistent_page_count");
            bool has_more{};
            for (std::size_t index{}; index < batch_count; ++index) {
                const auto& page = (*pages)[index];
                if (page.offset != page_offset || page.references.size() > reference_page_size)
                    return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                  "MASM reference page violates its bounded query contract"),
                                "invalid_reference_page");
                if (page.total_count > page_offset + page.references.size())
                    has_more = true;
                for (const auto& reference : page.references) {
                    // Stack-analysis edges describe frame-relative operands, not addressable program symbols. Drop
                    // them before target identities and addresses enter the MASM resolver's working set. Some
                    // producers use ReferenceKind::stack; imported references can instead use location_kind=stack.
                    if (reference.source != batch[index] || reference.source_reference ||
                        is_stack_or_register_masm_reference(reference))
                        continue;
                    if (capture.reference_count >= maximum_references)
                        return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                      "MASM file exceeds its 8192-reference working-set bound"),
                                    "reference_budget_exceeded");
                    ++capture.reference_count;
                    capture.references_by_address[reference.source].push_back(reference);
                    if (reference.target_entity)
                        capture.target_entity_ids.push_back(reference.target_entity->value());
                }
            }
            if (!has_more)
                break;
            if (page_offset + reference_page_size >= maximum_references_per_address)
                return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "One MASM instruction has more than 256 indexed references"),
                            "per_address_reference_budget_exceeded");
        }
    }

    std::ranges::sort(capture.target_entity_ids);
    capture.target_entity_ids.erase(std::unique(capture.target_entity_ids.begin(), capture.target_entity_ids.end()),
                                    capture.target_entity_ids.end());
    span.attribute("recode.source.provider.unique_address_count",
                   static_cast<std::int64_t>(capture.unique_source_address_count));
    span.attribute("recode.source.provider.reference_page_count", static_cast<std::int64_t>(capture.page_count));
    span.attribute("recode.source.provider.reference_count", static_cast<std::int64_t>(capture.reference_count));
    span.attribute("recode.source.provider.target_entity_count",
                   static_cast<std::int64_t>(capture.target_entity_ids.size()));
    span.result("bounded_reference_pages_captured");
    return capture;
}

/// Loads only the indexed type closure required by one function declaration source map.
/// The endpoint passes an already-selected signature; this provider owns SQLite batching and closure expansion.
[[nodiscard]] core::Result<std::vector<core::DataTypeDescriptor>>
source_map_signature_type_closure(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                  const core::FunctionSignature& signature, std::size_t maximum_types,
                                  std::stop_token stop = {}) {
    telemetry::Span span{"source.provider.signature_type_closure", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "source"};
    if (!query || maximum_types == 0U || maximum_types > 4096U) {
        const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                             "Signature source-map types require a query and a limit up to 4096");
        span.fail(error, "invalid_provider_request");
        return std::unexpected(error);
    }

    constexpr std::size_t query_batch_size{400U};
    std::vector<std::string> pending_type_ids;
    std::unordered_set<std::string> requested_type_ids;
    const auto enqueue_type = [&](std::string_view type_id) -> bool {
        if (type_id.empty() || !requested_type_ids.emplace(type_id).second)
            return true;
        if (requested_type_ids.size() > maximum_types)
            return false;
        pending_type_ids.emplace_back(type_id);
        return true;
    };
    if (!enqueue_type(signature.return_type.value())) {
        const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                             "Function signature type closure exceeds its source-map budget");
        span.fail(error, "type_budget_exceeded");
        return std::unexpected(error);
    }
    for (const auto& parameter : signature.parameters)
        if (!enqueue_type(parameter.type.value())) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Function signature type closure exceeds its source-map budget");
            span.fail(error, "type_budget_exceeded");
            return std::unexpected(error);
        }

    std::vector<core::DataTypeDescriptor> result;
    result.reserve(std::min(maximum_types, pending_type_ids.size() * 2U));
    std::size_t batch_count{};
    for (std::size_t cursor{}; cursor < pending_type_ids.size();) {
        if (stop.stop_requested()) {
            const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                                                 "Signature source-map type loading was cancelled between batches");
            span.fail(error, "cancelled_between_batches");
            return std::unexpected(error);
        }
        const auto count = std::min(query_batch_size, pending_type_ids.size() - cursor);
        const auto selected = query->data_types_by_identity_checked(
            std::span<const std::string>{pending_type_ids}.subspan(cursor, count));
        if (!selected) {
            span.fail(selected.error(), "type_batch_query_failed");
            return std::unexpected(selected.error());
        }
        for (const auto& type : *selected) {
            if ((type.kind == core::DataTypeKind::pointer || type.kind == core::DataTypeKind::array) &&
                !type.element_type.empty() && !enqueue_type(type.element_type)) {
                const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Function signature type closure exceeds its source-map budget");
                span.fail(error, "type_budget_exceeded");
                return std::unexpected(error);
            }
            result.push_back(type);
        }
        cursor += count;
        ++batch_count;
    }

    // Imported signatures can retain a source-spelling identity such as `engine::Ped_*` instead of the canonical
    // pointer descriptor ID. Resolve that bounded spelling to the unique project type and add an ephemeral pointer
    // wrapper so the shared mapper can map the emitted type token back to the canonical pointee.
    const auto descriptor_is_loaded = [&result](std::string_view id) {
        return std::ranges::any_of(result, [id](const auto& type) { return type.id == id; });
    };
    std::vector<std::string> signature_roots;
    signature_roots.reserve(1U + signature.parameters.size());
    signature_roots.push_back(signature.return_type.value());
    for (const auto& parameter : signature.parameters)
        signature_roots.push_back(parameter.type.value());
    std::size_t signature_name_lookup_count{};
    std::size_t signature_name_alias_lookup_count{};
    std::size_t synthesized_pointer_count{};
    std::size_t unresolved_name_count{};
    for (const auto& root : signature_roots) {
        if (root.empty() || descriptor_is_loaded(root))
            continue;
        auto spelling = std::string_view{root};
        while (spelling.starts_with("::"))
            spelling.remove_prefix(2U);
        bool indirect{};
        while (!spelling.empty() && (spelling.back() == '*' || spelling.back() == '&')) {
            indirect = true;
            spelling.remove_suffix(1U);
        }
        if (!indirect || !std::ranges::all_of(spelling, [](unsigned char character) {
                return std::isalnum(character) != 0 || character == '_' || character == ':';
            }))
            continue;
        const auto separator = spelling.rfind("::");
        if (separator == std::string_view::npos || separator + 2U >= spelling.size())
            continue;
        const auto name_space = spelling.substr(0U, separator);
        const auto name = spelling.substr(separator + 2U);
        ++unresolved_name_count;
        if (unresolved_name_count > 128U) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Signature source-map aliases exceed the bounded lookup budget");
            span.fail(error, "signature_name_budget_exceeded");
            return std::unexpected(error);
        }
        auto selected = query->data_type_by_name(name_space, name);
        ++signature_name_lookup_count;
        if (!selected) {
            span.fail(selected.error(), "signature_type_name_lookup_failed");
            return std::unexpected(selected.error());
        }
        if (!selected->has_value() && name.size() > 1U && name.back() == '_') {
            const auto alias_name = name.substr(0U, name.size() - 1U);
            selected = query->data_type_by_name(name_space, alias_name);
            ++signature_name_lookup_count;
            ++signature_name_alias_lookup_count;
            if (!selected) {
                span.fail(selected.error(), "signature_type_alias_lookup_failed");
                return std::unexpected(selected.error());
            }
            if (!selected->has_value()) {
                selected = query->data_type_by_unqualified_name(alias_name);
                ++signature_name_lookup_count;
                ++signature_name_alias_lookup_count;
                if (!selected) {
                    span.fail(selected.error(), "signature_type_unqualified_alias_lookup_failed");
                    return std::unexpected(selected.error());
                }
            }
        }
        if (!selected->has_value())
            continue;
        const auto pointee_id = selected->value().id;
        if (!descriptor_is_loaded(pointee_id)) {
            if (result.size() >= maximum_types) {
                const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Function signature type closure exceeds its source-map budget");
                span.fail(error, "type_budget_exceeded");
                return std::unexpected(error);
            }
            result.push_back(std::move(**selected));
        }
        if (!descriptor_is_loaded(root)) {
            if (result.size() >= maximum_types) {
                const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Function signature type closure exceeds its source-map budget");
                span.fail(error, "type_budget_exceeded");
                return std::unexpected(error);
            }
            core::DataTypeDescriptor pointer_alias;
            pointer_alias.id = root;
            pointer_alias.name = std::string{name};
            pointer_alias.namespace_name = std::string{name_space};
            pointer_alias.kind = core::DataTypeKind::pointer;
            pointer_alias.element_type = pointee_id;
            result.push_back(std::move(pointer_alias));
            ++synthesized_pointer_count;
        }
    }
    span.attribute("recode.source.provider.requested_type_count",
                   static_cast<std::int64_t>(requested_type_ids.size()));
    span.attribute("recode.source.provider.resolved_type_count", static_cast<std::int64_t>(result.size()));
    span.attribute("recode.source.provider.query_batch_count", static_cast<std::int64_t>(batch_count));
    span.attribute("recode.source.provider.signature_name_lookup_count",
                   static_cast<std::int64_t>(signature_name_lookup_count));
    span.attribute("recode.source.provider.signature_name_alias_lookup_count",
                   static_cast<std::int64_t>(signature_name_alias_lookup_count));
    span.attribute("recode.source.provider.synthesized_pointer_count",
                   static_cast<std::int64_t>(synthesized_pointer_count));
    span.result("bounded_type_closure_loaded");
    return result;
}


/// Provides project-scoped publication for generated artifacts below the managed `recode` directory.
/// Callers pass relative paths only; path validation and filesystem containment remain runtime-owned.
struct ProjectGeneratedArtifactMetadata final {
    std::uintmax_t size{};
    std::filesystem::file_time_type modified{};
};

class ProjectGeneratedArtifactProvider final {
public:
    explicit ProjectGeneratedArtifactProvider(std::filesystem::path project_root)
        : project_root_{std::move(project_root)} {}

    /// Inspects one project-relative generated file under the same byte and symlink policy as bounded reads.
    [[nodiscard]] core::Result<std::optional<ProjectGeneratedArtifactMetadata>> inspect(
        std::string_view relative_path, std::uintmax_t maximum_bytes) const {
        telemetry::Span span{"source.runtime.artifact.inspect", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        const auto started_at = std::chrono::steady_clock::now();
        span.attribute("recode.source.runtime.artifact.path", relative_path);
        span.attribute("recode.source.runtime.artifact.maximum_bytes",
                       maximum_bytes <= static_cast<std::uintmax_t>(std::numeric_limits<std::int64_t>::max())
                           ? static_cast<std::int64_t>(maximum_bytes)
                           : std::numeric_limits<std::int64_t>::max());
        const auto finish = [&span, started_at](std::string_view result) {
            span.attribute("recode.source.runtime.artifact.total_us",
                           std::chrono::duration_cast<std::chrono::microseconds>(
                               std::chrono::steady_clock::now() - started_at)
                               .count());
            span.result(result);
        };
        const auto target = resolve_target(relative_path, false);
        if (!target) {
            log_artifact_failure("Generated artifact inspection was rejected", target.error());
            span.fail(target.error(), "resolve_path");
            finish("invalid_path");
            return std::unexpected(target.error());
        }
        const auto inspected = GeneratedSourceFileReader::inspect_bounded(*target, maximum_bytes);
        if (!inspected) {
            log_artifact_failure("Generated artifact inspection failed", inspected.error());
            span.fail(inspected.error(), "inspect_file");
            finish("inspect_failed");
            return std::unexpected(inspected.error());
        }
        if (!inspected->has_value()) {
            finish("missing");
            return std::optional<ProjectGeneratedArtifactMetadata>{};
        }
        std::error_code error;
        const auto modified = std::filesystem::last_write_time(*target, error);
        if (error) {
            const auto diagnostic = filesystem_failure("Unable to inspect generated artifact modification time: " +
                                                       error.message());
            log_artifact_failure("Unable to inspect generated artifact modification time", diagnostic);
            span.fail(diagnostic, "modification_time");
            finish("inspect_failed");
            return std::unexpected(diagnostic);
        }
        span.attribute("recode.source.runtime.artifact.bytes", static_cast<std::int64_t>(
                            std::min<std::uintmax_t>(inspected->value(),
                                                     static_cast<std::uintmax_t>(
                                                         std::numeric_limits<std::int64_t>::max()))));
        finish("inspected");
        return std::optional<ProjectGeneratedArtifactMetadata>{
            ProjectGeneratedArtifactMetadata{inspected->value(), modified}};
    }

    /// Inspects one project-relative generated file under the same byte and symlink policy as bounded reads.
    [[nodiscard]] core::Result<std::optional<std::uintmax_t>> inspect_bounded(
        std::string_view relative_path, std::uintmax_t maximum_bytes) const {
        const auto inspected = inspect(relative_path, maximum_bytes);
        if (!inspected)
            return std::unexpected(inspected.error());
        if (!inspected->has_value())
            return std::optional<std::uintmax_t>{};
        return std::optional<std::uintmax_t>{inspected->value().size};
    }

    /// Reads one project-relative generated file without exposing an absolute project path to callers.
    [[nodiscard]] core::Result<std::optional<std::string>> read_bounded(
        std::string_view relative_path, std::uintmax_t maximum_bytes) const {
        telemetry::Span span{"source.runtime.artifact.read", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        const auto started_at = std::chrono::steady_clock::now();
        span.attribute("recode.source.runtime.artifact.path", relative_path);
        span.attribute("recode.source.runtime.artifact.maximum_bytes",
                       maximum_bytes <= static_cast<std::uintmax_t>(std::numeric_limits<std::int64_t>::max())
                           ? static_cast<std::int64_t>(maximum_bytes)
                           : std::numeric_limits<std::int64_t>::max());
        const auto target = resolve_target(relative_path, false);
        const auto finish = [&span, started_at](std::string_view result) {
            span.attribute("recode.source.runtime.artifact.total_us",
                           std::chrono::duration_cast<std::chrono::microseconds>(
                               std::chrono::steady_clock::now() - started_at)
                               .count());
            span.result(result);
        };
        if (!target) {
            log_artifact_failure("Generated artifact read was rejected", target.error());
            span.fail(target.error(), "resolve_path");
            finish("invalid_path");
            return std::unexpected(target.error());
        }
        auto contents = GeneratedSourceFileReader::read_bounded(*target, maximum_bytes);
        if (!contents) {
            log_artifact_failure("Generated artifact read failed", contents.error());
            span.fail(contents.error(), "read_file");
            finish("read_failed");
            return std::unexpected(contents.error());
        }
        span.attribute("recode.source.runtime.artifact.bytes",
                       static_cast<std::int64_t>(contents->has_value()
                                                     ? std::min<std::size_t>(contents->value().size(),
                                                           static_cast<std::size_t>(
                                                               std::numeric_limits<std::int64_t>::max()))
                                                     : 0U));
        finish(contents->has_value() ? "read" : "missing");
        return contents;
    }

    /// Validates a project-relative artifact path and reports whether a regular generated file currently exists.
    /// This check is advisory; publication revalidates the path immediately before writing.
    [[nodiscard]] core::Result<bool> regular_file_exists(std::string_view relative_path) const {
        const auto target = resolve_target(relative_path, false);
        if (!target)
            return std::unexpected(target.error());
        std::error_code error;
        const auto status = std::filesystem::symlink_status(*target, error);
        if (error == std::errc::no_such_file_or_directory)
            return false;
        if (error)
            return std::unexpected(filesystem_failure("Unable to inspect generated artifact leaf"));
        if (std::filesystem::is_symlink(status) ||
            (std::filesystem::exists(status) && !std::filesystem::is_regular_file(status)))
            return std::unexpected(invalid_path("Generated artifact leaf must be a regular file"));
        return std::filesystem::is_regular_file(status);
    }

    /// Creates a directory below `<project>/recode` after validating its ancestors and rejecting symlinks.
    [[nodiscard]] core::Result<void> ensure_directory(std::string_view relative_path) const {
        if (relative_path.empty())
            return std::unexpected(invalid_path("Generated artifact directory path cannot be empty"));
        std::filesystem::path probe_path{relative_path};
        probe_path /= ".recode-artifact-provider-directory-probe";
        const auto resolved_probe = resolve_target(probe_path.generic_string(), true);
        if (!resolved_probe)
            return std::unexpected(resolved_probe.error());
        std::error_code error;
        if (!std::filesystem::is_directory(resolved_probe->parent_path(), error) || error)
            return std::unexpected(filesystem_failure("Unable to prepare generated artifact directory"));
        return {};
    }

    /// Publishes a complete artifact under `<project>/recode`.
    [[nodiscard]] core::Result<bool> publish(std::string_view relative_path, std::string_view contents) const {
        const auto target = resolve_target(relative_path, true);
        if (!target)
            return std::unexpected(target.error());
        return GeneratedSourceFilePublisher::publish(*target, contents);
    }

    /// Streams an artifact under `<project>/recode` without retaining a second complete output copy.
    [[nodiscard]] core::Result<bool>
    publish_stream(std::string_view relative_path, const std::function<void(std::ostream&)>& produce,
                   const std::function<core::Result<bool>()>& publication_gate = {}) const {
        if (!produce)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                      "Generated artifact publication requires a writer"));
        const auto target = resolve_target(relative_path, true);
        if (!target)
            return std::unexpected(target.error());
        return GeneratedSourceFilePublisher::publish_stream(*target, produce, publication_gate);
    }

    /// Removes one artifact under `<project>/recode`; missing files are a successful no-op.
    [[nodiscard]] core::Result<bool> remove(std::string_view relative_path) const {
        telemetry::Span span{"source.runtime.artifact.remove", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        const auto started_at = std::chrono::steady_clock::now();
        span.attribute("recode.source.runtime.artifact.path", relative_path);
        const auto target = resolve_target(relative_path, false);
        if (!target) {
            span.fail(target.error(), "resolve_path");
            return std::unexpected(target.error());
        }
        const auto removed = GeneratedSourceFilePublisher::remove(*target);
        span.attribute("recode.source.runtime.artifact.total_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - started_at)
                           .count());
        if (!removed) {
            span.fail(removed.error(), "remove_file");
            return std::unexpected(removed.error());
        }
        span.attribute("recode.source.runtime.artifact.removed", *removed);
        span.result(*removed ? "removed" : "already_absent");
        return removed;
    }

    /// Removes inactive generated files below one project-scoped directory.
    /// The scan path is relative to `<project>/recode`; symlinks are skipped by the publisher.
    [[nodiscard]] core::Result<std::vector<std::string>> remove_stale_files(
        std::string_view relative_scan_path, std::span<const std::string_view> extensions,
        const std::set<std::string>& active_paths, bool recursive,
        std::span<const std::string_view> excluded_directories = {},
        std::function<bool(std::string_view)> candidate_filter = {}) const {
        if (relative_scan_path.empty())
            return std::unexpected(invalid_path("Generated artifact cleanup requires a relative scan directory"));

        // Resolve a non-created child so the normal provider path checks validate every directory component and
        // reject symlinked or non-directory ancestors. Only its parent is scanned; the probe is never written.
        std::filesystem::path probe_path{relative_scan_path};
        probe_path /= ".recode-artifact-provider-scan-probe";
        const auto resolved_probe = resolve_target(probe_path.generic_string(), false);
        if (!resolved_probe)
            return std::unexpected(resolved_probe.error());

        std::error_code error;
        const auto canonical_project_root = std::filesystem::weakly_canonical(project_root_, error);
        if (error || canonical_project_root.empty())
            return std::unexpected(filesystem_failure("Unable to resolve the active project root"));
        const auto generated_root = canonical_project_root / "recode";
        const auto scan_root = resolved_probe->parent_path();

        telemetry::Span span{"source.runtime.artifact.remove_stale", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "runtime"};
        span.attribute("recode.source.runtime.artifact.scan_path", std::string{relative_scan_path});
        span.attribute("recode.source.runtime.artifact.recursive", recursive);
        span.attribute("recode.source.runtime.artifact.extension_count",
                       static_cast<std::int64_t>(extensions.size()));
        const auto removed = GeneratedSourceFilePublisher::remove_stale_files(
            generated_root, scan_root, extensions, active_paths, recursive, excluded_directories,
            std::move(candidate_filter));
        if (!removed) {
            span.fail(removed.error(), "stale_artifact_cleanup_failed");
            return std::unexpected(removed.error());
        }
        span.attribute("recode.source.runtime.artifact.removed_count", static_cast<std::int64_t>(removed->size()));
        span.result("success");
        return removed;
    }

private:
    static void log_artifact_failure(std::string_view message, const core::Error& error) {
        if (error.code != core::DiagnosticCode::invalid_argument)
            telemetry::log_diagnostic(telemetry::Severity::warning, "source", message, error);
    }

    [[nodiscard]] static bool contained_by(const std::filesystem::path& root,
                                           const std::filesystem::path& candidate) {
        const auto relative = candidate.lexically_relative(root);
        return !relative.empty() && !relative.is_absolute() &&
               std::ranges::none_of(relative, [](const auto& component) { return component == ".."; });
    }

    [[nodiscard]] static core::Error invalid_path(std::string message) {
        return core::Error::make(core::DiagnosticCode::invalid_argument, std::move(message));
    }

    [[nodiscard]] static core::Error filesystem_failure(std::string message) {
        return core::Error::make(core::DiagnosticCode::io_failure, std::move(message));
    }

    [[nodiscard]] core::Result<std::filesystem::path> resolve_target(std::string_view requested_path,
                                                                      bool create_parent_directories) const {
        constexpr std::size_t maximum_relative_path_bytes{4096U};
        constexpr std::size_t maximum_path_components{128U};
        if (project_root_.empty() || requested_path.empty() || requested_path.size() > maximum_relative_path_bytes ||
            requested_path.find('\0') != std::string_view::npos || requested_path.find(':') != std::string_view::npos)
            return std::unexpected(invalid_path("Generated artifact path is empty or exceeds its path bound"));

        std::string normalized{requested_path};
        std::ranges::replace(normalized, '\\', '/');
        const std::filesystem::path relative{normalized};
        std::size_t component_count{};
        if (relative.empty() || relative.is_absolute() || relative.has_root_name() || relative.has_root_directory() ||
            std::ranges::any_of(relative, [&](const auto& component) {
                ++component_count;
                return component.empty() || component == "." || component == "..";
            }) || component_count > maximum_path_components || relative.filename().empty())
            return std::unexpected(invalid_path("Generated artifact path must stay below the managed artifact root"));

        std::error_code error;
        const auto canonical_project_root = std::filesystem::weakly_canonical(project_root_, error);
        if (error || canonical_project_root.empty())
            return std::unexpected(filesystem_failure("Unable to resolve the active project root"));
        const auto managed_root = canonical_project_root / "recode";
        auto managed_status = std::filesystem::symlink_status(managed_root, error);
        if (error && error != std::errc::no_such_file_or_directory)
            return std::unexpected(filesystem_failure("Unable to inspect the generated artifact root"));
        if (std::filesystem::is_symlink(managed_status))
            return std::unexpected(invalid_path("Generated artifact root cannot be a symbolic link"));
        if (!std::filesystem::exists(managed_status)) {
            if (!create_parent_directories)
                return managed_root / relative;
            error.clear();
            std::filesystem::create_directory(managed_root, error);
            if (error && error != std::errc::file_exists)
                return std::unexpected(filesystem_failure("Unable to create the generated artifact root: " +
                                                           error.message()));
            error.clear();
            managed_status = std::filesystem::symlink_status(managed_root, error);
            if (error || std::filesystem::is_symlink(managed_status) ||
                !std::filesystem::is_directory(managed_status))
                return std::unexpected(invalid_path("Generated artifact root is not a regular directory"));
        }
        if (!std::filesystem::is_directory(managed_status))
            return std::unexpected(invalid_path("Generated artifact root is not a directory"));

        const auto canonical_managed_root = std::filesystem::weakly_canonical(managed_root, error);
        if (error || !contained_by(canonical_project_root, canonical_managed_root))
            return std::unexpected(invalid_path("Generated artifact root escapes the active project"));

        auto parent = canonical_managed_root;
        const auto parent_relative = relative.parent_path();
        for (const auto& component : parent_relative) {
            parent /= component;
            auto status = std::filesystem::symlink_status(parent, error);
            if (error == std::errc::no_such_file_or_directory) {
                error.clear();
                if (!create_parent_directories)
                    return canonical_managed_root / relative;
                std::filesystem::create_directories(parent, error);
                if (error)
                    return std::unexpected(filesystem_failure("Unable to create a generated artifact directory: " +
                                                               error.message()));
                status = std::filesystem::symlink_status(parent, error);
            }
            if (error || std::filesystem::is_symlink(status) || !std::filesystem::is_directory(status))
                return std::unexpected(invalid_path("Generated artifact directory is not a contained directory"));
        }
        const auto canonical_parent = std::filesystem::weakly_canonical(parent, error);
        if (error || !contained_by(canonical_managed_root, canonical_parent))
            return std::unexpected(invalid_path("Generated artifact directory escapes its managed root"));

        const auto target = canonical_parent / relative.filename();
        const auto reject_special_leaf = [](const std::filesystem::path& path) -> core::Result<void> {
            std::error_code leaf_error;
            const auto status = std::filesystem::symlink_status(path, leaf_error);
            if (leaf_error == std::errc::no_such_file_or_directory)
                return {};
            if (leaf_error)
                return std::unexpected(filesystem_failure("Unable to inspect generated artifact leaf"));
            if (std::filesystem::is_symlink(status) ||
                (std::filesystem::exists(status) && !std::filesystem::is_regular_file(status)))
                return std::unexpected(invalid_path("Generated artifact leaf must be a regular file"));
            return {};
        };
        const auto leaf_valid = reject_special_leaf(target);
        if (!leaf_valid)
            return std::unexpected(leaf_valid.error());
        const auto temporary_valid = reject_special_leaf(std::filesystem::path{target.string() + ".tmp"});
        if (!temporary_valid)
            return std::unexpected(temporary_valid.error());
        return target;
    }

    std::filesystem::path project_root_;
};
}
