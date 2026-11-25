// Module purpose: Loads and retains one bounded revision-scoped source catalog snapshot from indexed project queries.
// It owns cache limits and derived type/global indexes; RPC handlers retain request orchestration and publication.
export module recode.runtime.rpc.service.source.project_metadata;

import recode.core;
import recode.observability.telemetry;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.source.type_rendering;
import recode.services.source_materialization.text_builder;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
using recode::runtime::rpc::RpcError;

/// Address-interval index retained by one source project metadata snapshot.
struct SourceGlobalSymbolIntervalIndex final {
    /// Indices into the immutable typed-global vector, ordered by address within one address space.
    std::vector<std::size_t> symbol_indices;
    /// Inclusive maximum covered address at every prefix, allowing backwards lookup to stop when no earlier interval
    /// fits.
    std::vector<std::uint64_t> prefix_last_addresses;
};

/// Loads complete generic file records for a bounded or paged set of type identities.
/// Membership is resolved through the shared owner index, then each mixed file is hydrated once by file ID.
[[nodiscard]] core::Result<std::vector<core::GeneratedSourceFile>>
generated_source_files_for_types(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                 std::span<const std::string> type_ids) {
    if (!query)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "A project query is required to resolve generated-source owners"));
    constexpr auto batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
    std::vector<core::GeneratedSourceFileMember> members;
    members.reserve(type_ids.size());
    for (const auto& type_id : type_ids)
        members.push_back({core::GeneratedSourceEntityKind::data_type, type_id,
                           core::GeneratedSourceEntityRole::declaration});

    std::set<std::string, std::less<>> file_ids;
    for (std::size_t offset{}; offset < members.size(); offset += batch_size) {
        const auto count = std::min(batch_size, members.size() - offset);
        const auto owners = query->generated_source_member_owners(
            std::span<const core::GeneratedSourceFileMember>{members}.subspan(offset, count));
        if (!owners)
            return std::unexpected(owners.error());
        for (const auto& owner : *owners)
            file_ids.emplace(owner.file_id);
    }

    std::vector<std::string> identities(file_ids.begin(), file_ids.end());
    std::vector<core::GeneratedSourceFile> files;
    files.reserve(identities.size());
    constexpr auto file_batch_size = core::contracts::maximum_generated_source_file_identity_batch_size;
    constexpr std::string_view member_hydration_limit_message{
        "Generated-source file batch exceeds the 50000-member hydration bound"};
    const auto append_file_batch = [&](auto&& self, std::span<const std::string> batch) -> core::Result<void> {
        const auto selected = query->generated_source_files_by_identity(batch);
        if (selected) {
            files.insert(files.end(), selected->begin(), selected->end());
            return {};
        }
        const auto& error = selected.error();
        if (batch.size() <= 1U || error.code != core::DiagnosticCode::invalid_argument ||
            error.message != member_hydration_limit_message)
            return std::unexpected(error);

        // Physical files have different membership sizes. Split only an overloaded identity batch so a few large
        // headers do not make the entire metadata snapshot fail at the fixed SQLite hydration cap.
        const auto middle = batch.size() / 2U;
        if (const auto first = self(self, batch.first(middle)); !first)
            return first;
        return self(self, batch.subspan(middle));
    };
    for (std::size_t offset{}; offset < identities.size(); offset += file_batch_size) {
        const auto count = std::min(file_batch_size, identities.size() - offset);
        if (const auto loaded = append_file_batch(
                append_file_batch, std::span<const std::string>{identities}.subspan(offset, count));
            !loaded)
            return std::unexpected(loaded.error());
    }
    std::ranges::sort(files, [](const auto& left, const auto& right) {
        return std::tie(left.relative_path, left.id) < std::tie(right.relative_path, right.id);
    });
    return files;
}

/// Hashes owned project IDs and borrowed string views identically so hot metadata lookups do not allocate key copies.
struct SourceMetadataStringHash final {
    /// Enables heterogeneous lookup in the type index for string views borrowed from project descriptors.
    using is_transparent = void;

    /// Computes the same hash for a borrowed spelling and its equivalent owned string key.
    /// @param value Project identifier or source spelling whose bytes are used as the hash input.
    /// @return Stable process-local hash used only by the in-memory revision snapshot.
    [[nodiscard]] std::size_t operator()(std::string_view value) const noexcept {
        return std::hash<std::string_view>{}(value);
    }
};

/// Holds source-generation metadata copied from one pinned project revision without retaining its SQLite reader.
/// The source RPC service keeps at most one snapshot within an estimated byte budget so publishers do not replay the
/// same type and symbol pages for every function in a project-wide generation pass.
struct SourceProjectMetadata final {
    /// Project identity used to prevent a same-path project replacement from reusing stale descriptors.
    std::string project_id;
    /// Project root used to distinguish metadata loaded from separate open workspaces.
    std::string project_root;
    /// Durable model revision represented by the copied descriptors and symbols.
    std::uint64_t revision{};
    /// Symbol-family watermark whose rows contribute names and address-backed global sources.
    std::uint64_t symbol_family_revision{};
    /// Type-family watermark whose rows contribute recursive source type rendering.
    std::uint64_t type_family_revision{};
    /// Project-session epoch preventing same-ID reopen from reusing a prior session's snapshot.
    std::uint64_t project_metadata_epoch{};
    /// Canonical descriptors used by source generation, retaining nested field layouts for field-token mappings.
    std::vector<core::DataTypeDescriptor> data_types;
    /// Address-backed typed data symbols; function, import, and untyped symbol rows are discarded during paging.
    std::vector<core::Symbol> global_data_symbols;
    /// Selected string-data roots used only to suppress string-as-variable declarations in generated headers.
    std::set<std::pair<std::string, std::uint64_t>> string_global_addresses;
    /// Generic source files that contain selected data-type declarations and their include dependencies.
    std::vector<core::GeneratedSourceFile> generated_source_files;
    /// Stable data-type identity to owning generated-source-file index for cached source-only resolution.
    std::unordered_map<std::string, std::size_t, SourceMetadataStringHash, std::equal_to<>>
        generated_source_file_indices_by_type;
    /// Stable type identity to descriptor index, allowing nested field resolution without repeated linear scans.
    std::unordered_map<std::string, std::size_t, SourceMetadataStringHash, std::equal_to<>> type_indices;
    /// Sparse aliases for project-global type names reserved by the Windows/MSVC toolchain.
    std::unordered_map<std::string, std::string> host_safe_source_type_names_by_id;
    /// Sparse type-header include edges removed from the complete generated type graph to break cycles.
    std::unordered_map<std::string, std::unordered_set<std::string>> omitted_header_dependencies;
    /// Cyclic type-header components used to prefetch complete by-value declarations regardless of include order.
    std::unordered_map<std::string, std::size_t> cyclic_header_component_by_path;
    /// Per-space interval indices for resolving global p-code addresses without scanning every typed symbol.
    std::map<std::string, SourceGlobalSymbolIntervalIndex, std::less<>> global_symbol_intervals;
    /// Normalized source spelling to canonical type ID for recovering prototypes from native generated C text.
    std::map<std::string, core::DataTypeId> type_ids_by_source_spelling;
    /// Indicates which optional project-wide indices have been constructed for this snapshot.
    bool global_symbol_intervals_indexed{};
    /// Distinguishes a symbol-free function snapshot from one whose project symbol catalog was loaded.
    bool global_data_symbols_loaded{};
    /// Prevents retrying the bounded string-root lookup for a provider that reports it as unsupported.
    bool string_global_address_lookup_attempted{};
    /// Distinguishes a selected dependency closure from the complete catalog needed by type-tree generation.
    bool all_data_types_loaded{};
    bool source_type_spellings_indexed{};
    /// Approximate retained heap bytes used to enforce the process-local metadata cache budget.
    std::size_t estimated_bytes{};
};


class SourceProjectMetadataRepository final {
private:
    /// Approximate maximum process-local heap estimate retained for the reusable source metadata snapshot.
    // The GTA5 catalog is estimated at about 196 MiB; this ceiling admits that one snapshot while keeping retained
    // source metadata bounded independently from project size.
    static constexpr std::size_t source_project_metadata_cache_budget_bytes = 256U * 1024U * 1024U;
    /// Adds estimated heap usage without allowing byte-counter wraparound to make an oversized snapshot cacheable.
    /// @param current Bytes already counted for this revision's copied metadata.
    /// @param additional Bytes attributed to the next stored value.
    /// @return Saturated total suitable for the cache-budget comparison.
    [[nodiscard]] static std::size_t add_estimated_bytes(std::size_t current, std::size_t additional) {
        const auto maximum = std::numeric_limits<std::size_t>::max();
        return additional > maximum - current ? maximum : current + additional;
    }

    /// Estimates descriptor-owned heap storage, including nested fields, enum members, and function parameters.
    /// @param type Descriptor copied from one pinned project revision.
    /// @return Conservative retained-byte estimate used only to enforce the metadata cache budget.
    [[nodiscard]] static std::size_t estimate_data_type_bytes(const core::DataTypeDescriptor& type) {
        std::size_t bytes = sizeof(type);
        const auto add_string = [&bytes](const std::string& value) {
            bytes = add_estimated_bytes(bytes, value.capacity() + 1U);
        };
        add_string(type.id);
        add_string(type.path);
        add_string(type.name);
        add_string(type.source_name);
        add_string(type.namespace_name);
        add_string(type.element_type);
        add_string(type.declaration);
        add_string(type.comment);
        bytes = add_estimated_bytes(bytes, type.fields.capacity() * sizeof(core::DataTypeField));
        for (const auto& field : type.fields) {
            add_string(field.id);
            add_string(field.name);
            add_string(field.type_id);
            add_string(field.comment);
        }
        bytes = add_estimated_bytes(bytes, type.enum_values.capacity() * sizeof(core::DataTypeEnumValue));
        for (const auto& value : type.enum_values) {
            add_string(value.id);
            add_string(value.name);
            add_string(value.comment);
        }
        if (type.function_signature) {
            const auto& signature = *type.function_signature;
            bytes = add_estimated_bytes(bytes, sizeof(signature));
            add_string(signature.return_type);
            add_string(signature.calling_convention);
            add_string(signature.return_storage);
            bytes = add_estimated_bytes(bytes, signature.parameters.capacity() * sizeof(core::DataTypeParameter));
            for (const auto& parameter : signature.parameters) {
                add_string(parameter.id);
                add_string(parameter.name);
                add_string(parameter.type_id);
                add_string(parameter.storage);
                add_string(parameter.comment);
            }
        }
        if (type.source_archive)
            add_string(*type.source_archive);
        return bytes;
    }

    /// Estimates the small set of strings and optional IDs retained for one typed global data symbol.
    /// @param symbol Address-backed typed data symbol selected from a bounded SQLite enumeration page.
    /// @return Conservative heap estimate for this cached symbol value.
    [[nodiscard]] static std::size_t estimate_symbol_bytes(const core::Symbol& symbol) {
        std::size_t bytes = sizeof(symbol);
        bytes = add_estimated_bytes(bytes, symbol.id.value().capacity() + 1U);
        bytes = add_estimated_bytes(bytes, symbol.external_identity.capacity() + 1U);
        bytes = add_estimated_bytes(bytes, symbol.name.capacity() + 1U);
        bytes = add_estimated_bytes(bytes, symbol.namespace_name.capacity() + 1U);
        if (symbol.data_type)
            bytes = add_estimated_bytes(bytes, symbol.data_type->value().capacity() + 1U);
        return bytes;
    }

    /// Estimates the copied path, file settings, and member identities retained for one generated source file.
    /// @param file Revision-pinned physical file record copied from the project projection.
    /// @return Conservative heap charge used to keep the reusable source snapshot within its byte budget.
    [[nodiscard]] static std::size_t estimate_generated_source_file_bytes(const core::GeneratedSourceFile& file) {
        std::size_t bytes = sizeof(file);
        bytes = add_estimated_bytes(bytes, file.id.capacity() + 1U);
        bytes = add_estimated_bytes(bytes, file.relative_path.capacity() + 1U);
        bytes = add_estimated_bytes(bytes, file.sort_key.capacity() + 1U);
        bytes = add_estimated_bytes(bytes, file.namespace_order.capacity() * sizeof(std::string));
        for (const auto& name_space : file.namespace_order)
            bytes = add_estimated_bytes(bytes, name_space.capacity() + 1U);
        bytes = add_estimated_bytes(bytes, file.members.capacity() * sizeof(core::GeneratedSourceFileMember));
        for (const auto& member : file.members)
            bytes = add_estimated_bytes(bytes, member.entity_id.capacity() + 1U);
        return bytes;
    }

    /// Removes whitespace from a source type spelling so native declarators match canonical project names.
    /// @param spelling C or C++ type spelling emitted by generated source.
    /// @return Compact spelling used as the prototype-recovery lookup key.
    [[nodiscard]] static std::string normalize_source_type_spelling(std::string_view spelling) {
        std::string normalized;
        normalized.reserve(spelling.size());
        for (const auto character : spelling)
            if (!std::isspace(static_cast<unsigned char>(character)))
                normalized.push_back(character);
        return normalized;
    }

public:
    /// Returns source-generation descriptors only when the current revision is already retained in the bounded cache.
    /// @param query Pinned project query whose revision is compared to the cached snapshot.
    /// @return Matching immutable source metadata, or no value without triggering a catalog read.
    [[nodiscard]] std::shared_ptr<const SourceProjectMetadata>
    cached(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
           std::string_view project_id_view, std::string_view project_root_view,
           std::uint64_t project_metadata_epoch_input) const {
        if (!query)
            return {};
        const auto project_id = std::string{project_id_view};
        const auto project_root = std::string{project_root_view};
        const auto symbol_family_revision =
            query->project_model_family_revision(core::contracts::ProjectModelFamily::symbols);
        const auto type_family_revision =
            query->project_model_family_revision(core::contracts::ProjectModelFamily::types);
        if (!symbol_family_revision || !type_family_revision)
            return {};
        const auto project_metadata_epoch = project_metadata_epoch_input;
        const std::scoped_lock cache_lock{source_project_metadata_mutex_};
        if (source_project_metadata_cache_ && source_project_metadata_cache_->project_id == project_id &&
            source_project_metadata_cache_->project_root == project_root &&
            source_project_metadata_cache_->symbol_family_revision == *symbol_family_revision &&
            source_project_metadata_cache_->type_family_revision == *type_family_revision &&
            source_project_metadata_cache_->project_metadata_epoch == project_metadata_epoch)
            return source_project_metadata_cache_;
        return {};
    }

    /// Loads source-generation descriptors once per pinned revision and reuses them within an estimated heap budget.
    /// @param query Pinned project query whose revision and event snapshot stay stable for this read.
    /// @param build_global_symbol_intervals Build the project-wide address interval index used by source maps.
    /// @param build_source_type_spellings Build the type-name index used by native prototype fallback.
    /// @return Immutable copied metadata, shared across builds only when its estimated heap fits the budget.
    /// @throws RpcError when any metadata page is incomplete, has the wrong row family, or cannot be read.
    [[nodiscard]] std::shared_ptr<const SourceProjectMetadata>
    load(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
         std::string_view project_id_view, std::string_view project_root_view,
         std::uint64_t project_metadata_epoch_input, bool build_global_symbol_intervals = true,
         bool build_source_type_spellings = true, std::string_view project_id_override = {},
         std::string_view project_root_override = {}, bool load_global_data_symbols = true,
         bool load_all_data_types = true) const {
        telemetry::Span span{"source.project_metadata.snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        if (!query) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Project source metadata requires a pinned project query");
            span.fail(error, "missing_query");
            throw RpcError{-32001, error.message};
        }
        const auto project_id =
            project_id_override.empty() ? std::string{project_id_view} : std::string{project_id_override};
        const auto project_root = project_root_override.empty() ? std::string{project_root_view}
                                                                : std::string{project_root_override};
        const bool include_global_data_symbols = load_global_data_symbols || build_global_symbol_intervals;
        const auto revision = query->current_revision().value;
        const auto project_metadata_epoch =
            project_metadata_epoch_input;
        const auto symbol_family_revision =
            query->project_model_family_revision(core::contracts::ProjectModelFamily::symbols);
        const auto type_family_revision =
            query->project_model_family_revision(core::contracts::ProjectModelFamily::types);
        if (!symbol_family_revision || !type_family_revision) {
            const auto& error = !symbol_family_revision ? symbol_family_revision.error() : type_family_revision.error();
            span.fail(error, "read_metadata_family_revision");
            throw RpcError{-32001, "Unable to read source metadata family watermarks: " + error.message};
        }
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision));
        span.attribute("recode.source.metadata.build_global_symbol_intervals", build_global_symbol_intervals);
        span.attribute("recode.source.metadata.build_source_type_spellings", build_source_type_spellings);
        span.attribute("recode.source.metadata.load_global_data_symbols", include_global_data_symbols);
        // A single construction lock prevents the two source workers from replaying identical SQLite pages on a cold
        // cache. The pinned query itself is short-lived and is never stored in the process-local cache.
        const auto cache_lock_started = std::chrono::steady_clock::now();
        std::unique_lock cache_lock{source_project_metadata_mutex_};
        span.attribute(
            "recode.source.metadata.cache_lock_wait_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - cache_lock_started)
                .count());
        if (source_project_metadata_cache_ && source_project_metadata_cache_->project_id == project_id &&
            source_project_metadata_cache_->project_root == project_root &&
            source_project_metadata_cache_->symbol_family_revision == *symbol_family_revision &&
            source_project_metadata_cache_->type_family_revision == *type_family_revision &&
            source_project_metadata_cache_->project_metadata_epoch == project_metadata_epoch &&
            (!build_global_symbol_intervals || source_project_metadata_cache_->global_symbol_intervals_indexed) &&
            (!include_global_data_symbols || source_project_metadata_cache_->global_data_symbols_loaded) &&
            (!include_global_data_symbols || source_project_metadata_cache_->string_global_address_lookup_attempted) &&
            (!load_all_data_types || source_project_metadata_cache_->all_data_types_loaded) &&
            (!build_source_type_spellings || source_project_metadata_cache_->source_type_spellings_indexed)) {
            span.attribute("recode.source.metadata.cache_hit", true);
            span.attribute("recode.source.metadata.type_count",
                           static_cast<std::int64_t>(source_project_metadata_cache_->data_types.size()));
            span.attribute("recode.source.metadata.global_data_count",
                           static_cast<std::int64_t>(source_project_metadata_cache_->global_data_symbols.size()));
            span.attribute("recode.source.metadata.generated_source_file_count",
                           static_cast<std::int64_t>(source_project_metadata_cache_->generated_source_files.size()));
            span.attribute("recode.source.metadata.string_global_address_count",
                           static_cast<std::int64_t>(source_project_metadata_cache_->string_global_addresses.size()));
            span.result("cache_hit");
            return source_project_metadata_cache_;
        }

        source_project_metadata_cache_.reset();
        auto metadata = std::make_shared<SourceProjectMetadata>();
        metadata->project_id = project_id;
        metadata->project_root = project_root;
        metadata->revision = revision;
        metadata->symbol_family_revision = *symbol_family_revision;
        metadata->type_family_revision = *type_family_revision;
        metadata->project_metadata_epoch = project_metadata_epoch;
        metadata->estimated_bytes = sizeof(SourceProjectMetadata) + project_id.capacity() + project_root.capacity();
        metadata->global_symbol_intervals_indexed = build_global_symbol_intervals && include_global_data_symbols;
        metadata->global_data_symbols_loaded = include_global_data_symbols;
        metadata->all_data_types_loaded = load_all_data_types;
        metadata->source_type_spellings_indexed = build_source_type_spellings;
        using EnumerationKind = core::contracts::ProjectModelEnumerationKind;
        constexpr auto page_size = core::contracts::maximum_project_model_enumeration_page_size;
        const auto append_pages = [&]<typename Row>(EnumerationKind kind, std::vector<Row>& destination,
                                                    auto&& include_row, auto&& estimate_row) -> core::Result<void> {
            std::size_t offset{};
            std::optional<std::size_t> expected_total;
            while (!expected_total || offset < *expected_total) {
                auto page = query->project_model_enumeration_page({kind}, offset, page_size);
                if (!page)
                    return std::unexpected(page.error());
                if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                        *page, kind, offset, page_size, expected_total);
                    !valid)
                    return std::unexpected(valid.error());
                auto* rows = std::get_if<std::vector<Row>>(&page->rows);
                if (rows == nullptr)
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::event_corrupt,
                                          "Source metadata page returned a different project-model row family"));
                expected_total = page->total_count;
                // Filter each short page before moving it into the snapshot so the complete symbol catalog is never
                // accumulated in memory by this cache loader.
                for (auto& row : *rows) {
                    if (!include_row(row))
                        continue;
                    metadata->estimated_bytes = add_estimated_bytes(metadata->estimated_bytes, estimate_row(row));
                    destination.push_back(std::move(row));
                }
                offset += rows->size();
            }
            return {};
        };
        const auto no_filter = [](const auto&) { return true; };
        const auto type_estimate = [](const auto& type) { return estimate_data_type_bytes(type); };
        auto stage_started = std::chrono::steady_clock::now();
        if (load_all_data_types) {
            if (const auto loaded =
                    append_pages(EnumerationKind::data_types, metadata->data_types, no_filter, type_estimate);
                !loaded) {
                span.fail(loaded.error(), "read_data_types");
                throw RpcError{-32001, "Unable to read source data types: " + loaded.error().message};
            }
        }
        span.attribute(
            "recode.source.metadata.types_load_elapsed_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                .count());
        const auto global_data_symbol = [](const core::Symbol& symbol) {
            // Keep address-backed data symbols even when analysis could not infer a type. They still need a stable
            // generated-file owner so Global Search, source navigation, and the global editor work for every global.
            return symbol.kind == core::SymbolKind::data && symbol.address.has_value() && !symbol.name.empty();
        };
        const auto symbol_estimate = [](const auto& symbol) { return estimate_symbol_bytes(symbol); };
        stage_started = std::chrono::steady_clock::now();
        constexpr auto classification_page_size =
            core::contracts::maximum_project_model_symbol_classification_page_size;
        std::size_t global_data_symbols_examined{};
        std::size_t global_data_symbol_pages{};
        bool classification_pages_supported = true;
        if (include_global_data_symbols) {
            // Read only the indexed `data` classifications. Enumerating the complete symbol catalog here would
            // also hydrate hundreds of thousands of function/import/label rows just to build default.h.
            constexpr std::array data_symbol_sources{core::SymbolSource::default_name, core::SymbolSource::import,
                                                     core::SymbolSource::pdb,          core::SymbolSource::analysis,
                                                     core::SymbolSource::user,         core::SymbolSource::fid};
            for (const auto source : data_symbol_sources) {
                std::size_t offset{};
                std::optional<std::size_t> expected_total;
                while (!expected_total || offset < *expected_total) {
                    auto page = query->project_symbol_classification_page(core::SymbolKind::data, source, offset,
                                                                          classification_page_size);
                    if (!page) {
                        if (page.error().code == core::DiagnosticCode::unsupported) {
                            classification_pages_supported = false;
                            break;
                        }
                        span.fail(page.error(), "read_global_data_symbol_classification_page");
                        throw RpcError{-32001, "Unable to read global data symbols: " + page.error().message};
                    }
                    if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                            *page, EnumerationKind::symbols, offset, classification_page_size, expected_total,
                            classification_page_size);
                        !valid) {
                        span.fail(valid.error(), "validate_global_data_symbol_classification_page");
                        throw RpcError{-32001, "Invalid global data symbol page: " + valid.error().message};
                    }
                    auto* rows = std::get_if<std::vector<core::Symbol>>(&page->rows);
                    if (rows == nullptr) {
                        const auto error =
                            core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Global data symbol page returned a different project-model row family");
                        span.fail(error, "validate_global_data_symbol_row_family");
                        throw RpcError{-32001, error.message};
                    }
                    expected_total = page->total_count;
                    ++global_data_symbol_pages;
                    global_data_symbols_examined += rows->size();
                    for (auto& symbol : *rows) {
                        if (!global_data_symbol(symbol))
                            continue;
                        metadata->estimated_bytes =
                            add_estimated_bytes(metadata->estimated_bytes, symbol_estimate(symbol));
                        metadata->global_data_symbols.push_back(std::move(symbol));
                    }
                    offset += rows->size();
                }
                if (!classification_pages_supported)
                    break;
            }
            if (!classification_pages_supported) {
                // Preserve compatibility for non-SQLite query providers that have not implemented classification
                // paging. The production SQLite projection implements it and never takes this full-catalog path.
                metadata->global_data_symbols.clear();
                global_data_symbols_examined = 0U;
                global_data_symbol_pages = 0U;
                if (const auto loaded = append_pages(EnumerationKind::symbols, metadata->global_data_symbols,
                                                     global_data_symbol, symbol_estimate);
                    !loaded) {
                    span.fail(loaded.error(), "read_global_data_symbols");
                    throw RpcError{-32001, "Unable to read global data symbols: " + loaded.error().message};
                }
            }
        }
        span.attribute("recode.source.metadata.global_data_symbols_examined",
                       static_cast<std::int64_t>(global_data_symbols_examined));
        span.attribute("recode.source.metadata.global_data_symbol_page_count",
                       static_cast<std::int64_t>(global_data_symbol_pages));
        span.attribute("recode.source.metadata.global_data_symbol_query_mode",
                       !include_global_data_symbols     ? "skipped"
                       : classification_pages_supported ? "indexed_data_classification"
                                                        : "compatibility_full_symbol_enumeration");
        span.attribute(
            "recode.source.metadata.global_data_load_elapsed_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                .count());
        stage_started = std::chrono::steady_clock::now();
        std::size_t string_address_query_batches{};
        bool string_address_lookup_supported = true;
        if (include_global_data_symbols) {
            constexpr auto address_batch_size = core::contracts::maximum_listing_query_page_size;
            for (std::size_t offset{}; offset < metadata->global_data_symbols.size(); offset += address_batch_size) {
                std::vector<core::Address> addresses;
                addresses.reserve(std::min(address_batch_size, metadata->global_data_symbols.size() - offset));
                const auto page_end = std::min(metadata->global_data_symbols.size(), offset + address_batch_size);
                for (std::size_t index = offset; index < page_end; ++index)
                    if (metadata->global_data_symbols[index].address)
                        addresses.push_back(*metadata->global_data_symbols[index].address);
                if (addresses.empty())
                    continue;

                auto roots = query->data_objects_starting_at(addresses, true);
                if (!roots) {
                    if (roots.error().code == core::DiagnosticCode::unsupported) {
                        // Do not guess from a synthesized symbol name when a provider cannot expose string facts.
                        string_address_lookup_supported = false;
                        break;
                    }
                    span.fail(roots.error(), "read_string_global_data_roots");
                    throw RpcError{-32001, "Unable to read string global data objects: " + roots.error().message};
                }
                ++string_address_query_batches;
                for (const auto& data_object : *roots)
                    if (data_object.string_value)
                        metadata->string_global_addresses.emplace(data_object.range.start.space.name(),
                                                                  data_object.range.start.offset);
            }
        }
        metadata->string_global_address_lookup_attempted = include_global_data_symbols;
        span.attribute("recode.source.metadata.string_global_address_count",
                       static_cast<std::int64_t>(metadata->string_global_addresses.size()));
        span.attribute("recode.source.metadata.string_global_address_query_batches",
                       static_cast<std::int64_t>(string_address_query_batches));
        span.attribute("recode.source.metadata.string_global_address_query_mode",
                       !include_global_data_symbols      ? "skipped"
                       : string_address_lookup_supported ? "indexed_address_batches"
                                                         : "unsupported_unfiltered_fallback");
        span.attribute(
            "recode.source.metadata.string_global_address_lookup_elapsed_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                .count());
        stage_started = std::chrono::steady_clock::now();
        if (load_all_data_types) {
            std::vector<std::string> type_ids;
            type_ids.reserve(metadata->data_types.size());
            for (const auto& type : metadata->data_types)
                type_ids.push_back(type.id);
            auto source_files = generated_source_files_for_types(query, type_ids);
            if (!source_files) {
                span.fail(source_files.error(), "read_generated_source_file_owners");
                throw RpcError{-32001, "Unable to read generated source files: " + source_files.error().message};
            }
            metadata->generated_source_files = std::move(*source_files);
            for (std::size_t file_index{}; file_index < metadata->generated_source_files.size(); ++file_index) {
                const auto& file = metadata->generated_source_files[file_index];
                metadata->estimated_bytes = add_estimated_bytes(
                    metadata->estimated_bytes, estimate_generated_source_file_bytes(file));
                for (const auto& member : file.members) {
                    if (member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                        member.role == core::GeneratedSourceEntityRole::declaration)
                        metadata->generated_source_file_indices_by_type.try_emplace(member.entity_id, file_index);
                }
            }
            metadata->estimated_bytes = add_estimated_bytes(
                metadata->estimated_bytes,
                metadata->generated_source_file_indices_by_type.bucket_count() * sizeof(void*) +
                    metadata->generated_source_file_indices_by_type.size() *
                        (sizeof(std::pair<const std::string, std::size_t>) + 48U));
            for (const auto& [type_id, unused_index] : metadata->generated_source_file_indices_by_type) {
                static_cast<void>(unused_index);
                metadata->estimated_bytes =
                    add_estimated_bytes(metadata->estimated_bytes, type_id.capacity());
            }
        } else {
            telemetry::Span closure_span{"source.project_metadata.global_type_dependencies",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal, "source"};
            std::vector<std::string> pending_type_ids;
            pending_type_ids.reserve(metadata->global_data_symbols.size());
            for (const auto& symbol : metadata->global_data_symbols)
                if (symbol.data_type)
                    pending_type_ids.push_back(symbol.data_type->value());

            std::unordered_set<std::string> visited_type_ids;
            visited_type_ids.reserve(std::min<std::size_t>(pending_type_ids.size() * 2U, 131072U));
            std::size_t descriptor_query_count{};
            constexpr std::size_t descriptor_batch_size{256U};
            while (!pending_type_ids.empty()) {
                std::vector<std::string> batch;
                batch.reserve(descriptor_batch_size);
                while (!pending_type_ids.empty() && batch.size() < descriptor_batch_size) {
                    auto type_id = std::move(pending_type_ids.back());
                    pending_type_ids.pop_back();
                    if (!type_id.empty() && visited_type_ids.emplace(type_id).second)
                        batch.push_back(std::move(type_id));
                }
                if (batch.empty())
                    continue;

                auto selected_types = query->data_types_by_identity_checked(batch);
                std::vector<core::DataTypeDescriptor> compatibility_types;
                if (!selected_types && selected_types.error().code == core::DiagnosticCode::unsupported) {
                    compatibility_types.reserve(batch.size());
                    for (const auto& type_id : batch)
                        if (auto type = query->data_type(type_id))
                            compatibility_types.push_back(std::move(*type));
                } else if (!selected_types) {
                    closure_span.fail(selected_types.error(), "read_global_dependency_types");
                    throw RpcError{-32001, "Unable to read global dependency types: " + selected_types.error().message};
                }
                ++descriptor_query_count;
                auto& descriptors = selected_types ? *selected_types : compatibility_types;
                std::unordered_set<std::string> requested_ids(batch.begin(), batch.end());
                for (auto& type : descriptors) {
                    if (!requested_ids.contains(type.id) ||
                        !metadata->type_indices.try_emplace(type.id, metadata->data_types.size()).second) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "Batched global type lookup returned an unexpected or duplicate identity");
                        closure_span.fail(error, "validate_global_dependency_type_identity");
                        throw RpcError{-32001, error.message};
                    }
                    metadata->estimated_bytes = add_estimated_bytes(metadata->estimated_bytes, type_estimate(type));
                    metadata->estimated_bytes =
                        add_estimated_bytes(metadata->estimated_bytes, type.id.capacity() + 64U);
                    if (!type.element_type.empty())
                        pending_type_ids.push_back(type.element_type);
                    for (const auto& field : type.fields)
                        pending_type_ids.push_back(field.type_id);
                    if (type.function_signature) {
                        if (!type.function_signature->return_type.empty())
                            pending_type_ids.push_back(type.function_signature->return_type);
                        for (const auto& parameter : type.function_signature->parameters)
                            pending_type_ids.push_back(parameter.type_id);
                    }
                    metadata->data_types.push_back(std::move(type));
                }
            }

            std::vector<std::string> emitted_dependency_ids;
            std::vector<std::string> dependency_stack;
            dependency_stack.reserve(metadata->global_data_symbols.size());
            for (const auto& symbol : metadata->global_data_symbols)
                if (symbol.data_type)
                    dependency_stack.push_back(symbol.data_type->value());
            std::unordered_set<std::string> emitted_type_ids;
            emitted_type_ids.reserve(metadata->type_indices.size());
            while (!dependency_stack.empty()) {
                auto type_id = std::move(dependency_stack.back());
                dependency_stack.pop_back();
                if (type_id.empty() || !emitted_type_ids.emplace(type_id).second)
                    continue;
                const auto found = metadata->type_indices.find(type_id);
                if (found == metadata->type_indices.end())
                    continue;
                const auto& type = metadata->data_types[found->second];
                if (type.kind == core::DataTypeKind::pointer || type.kind == core::DataTypeKind::array) {
                    if (!type.element_type.empty())
                        dependency_stack.push_back(type.element_type);
                    continue;
                }
                emitted_dependency_ids.push_back(type.id);
                if (!type.element_type.empty())
                    dependency_stack.push_back(type.element_type);
                for (const auto& field : type.fields)
                    dependency_stack.push_back(field.type_id);
                if (type.function_signature) {
                    if (!type.function_signature->return_type.empty())
                        dependency_stack.push_back(type.function_signature->return_type);
                    for (const auto& parameter : type.function_signature->parameters)
                        dependency_stack.push_back(parameter.type_id);
                }
            }

            auto source_files = generated_source_files_for_types(query, emitted_dependency_ids);
            if (!source_files) {
                closure_span.fail(source_files.error(), "read_global_dependency_files");
                throw RpcError{-32001, "Unable to resolve global generated source files: " + source_files.error().message};
            }
            auto primitive_file = query->generated_source_file("generated-source:types/builtins.h");
            if (!primitive_file) {
                closure_span.fail(primitive_file.error(), "read_primitive_generated_source_file");
                throw RpcError{-32001, "Unable to read the primitive generated source file: " +
                                           primitive_file.error().message};
            }
            if (primitive_file->has_value() &&
                std::ranges::none_of(*source_files, [&](const auto& file) {
                    return file.id == primitive_file->value().id;
                }))
                source_files->push_back(std::move(**primitive_file));
            std::ranges::sort(*source_files, [](const auto& left, const auto& right) {
                return std::tie(left.relative_path, left.id) < std::tie(right.relative_path, right.id);
            });
            metadata->generated_source_files = std::move(*source_files);
            for (const auto& file : metadata->generated_source_files)
                metadata->estimated_bytes = add_estimated_bytes(
                    metadata->estimated_bytes, estimate_generated_source_file_bytes(file));
            closure_span.attribute("recode.source.metadata.global_type_descriptor_count",
                                   static_cast<std::int64_t>(metadata->data_types.size()));
            closure_span.attribute("recode.source.metadata.global_type_descriptor_query_count",
                                   static_cast<std::int64_t>(descriptor_query_count));
            closure_span.attribute("recode.source.metadata.global_generated_file_count",
                                   static_cast<std::int64_t>(metadata->generated_source_files.size()));
            closure_span.attribute("recode.source.metadata.global_type_dependency_count",
                                   static_cast<std::int64_t>(emitted_dependency_ids.size()));
            closure_span.result("selected_global_type_closure_loaded");
        }
        span.attribute(
            "recode.source.metadata.generated_file_load_elapsed_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                .count());
        stage_started = std::chrono::steady_clock::now();
        metadata->type_indices.reserve(metadata->data_types.size());
        for (std::size_t index = 0; index < metadata->data_types.size(); ++index)
            if (metadata->type_indices.try_emplace(metadata->data_types[index].id, index).second)
                metadata->estimated_bytes =
                    add_estimated_bytes(metadata->estimated_bytes, metadata->data_types[index].id.capacity() + 64U);
        metadata->host_safe_source_type_names_by_id = TypeRendering::index_source_type_names(metadata->data_types);
        const auto dependency_plan =
            recode::services::source_materialization::GeneratedSourceTextBuilder::index_cyclic_type_dependencies(
                metadata->generated_source_files, metadata->data_types);
        metadata->omitted_header_dependencies = dependency_plan.omitted_dependencies;
        metadata->cyclic_header_component_by_path = dependency_plan.cyclic_header_component_by_path;
        metadata->estimated_bytes = add_estimated_bytes(
            metadata->estimated_bytes,
            metadata->cyclic_header_component_by_path.bucket_count() * sizeof(void*) +
                metadata->cyclic_header_component_by_path.size() *
                    (sizeof(std::pair<const std::string, std::size_t>) + 48U));
        for (const auto& [path, unused_component] : metadata->cyclic_header_component_by_path) {
            static_cast<void>(unused_component);
            metadata->estimated_bytes = add_estimated_bytes(metadata->estimated_bytes, path.capacity());
        }
        for (const auto& [type_id, source_name] : metadata->host_safe_source_type_names_by_id)
            metadata->estimated_bytes =
                add_estimated_bytes(metadata->estimated_bytes, type_id.capacity() + source_name.capacity() + 64U);
        span.attribute(
            "recode.source.metadata.type_index_build_elapsed_us",
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                .count());
        if (build_global_symbol_intervals) {
            stage_started = std::chrono::steady_clock::now();
            for (std::size_t symbol_index = 0; symbol_index < metadata->global_data_symbols.size(); ++symbol_index) {
                const auto& symbol = metadata->global_data_symbols[symbol_index];
                if (!symbol.address || !symbol.data_type)
                    continue;
                const auto type = metadata->type_indices.find(symbol.data_type->value());
                if (type == metadata->type_indices.end() || metadata->data_types[type->second].size == 0U)
                    continue;
                auto& intervals = metadata->global_symbol_intervals[symbol.address->space.name()];
                intervals.symbol_indices.push_back(symbol_index);
            }
            for (auto& [space, intervals] : metadata->global_symbol_intervals) {
                std::ranges::sort(intervals.symbol_indices, [&](std::size_t left, std::size_t right) {
                    const auto& left_symbol = metadata->global_data_symbols[left];
                    const auto& right_symbol = metadata->global_data_symbols[right];
                    return std::tie(left_symbol.address->offset, left_symbol.name, left_symbol.id.value()) <
                           std::tie(right_symbol.address->offset, right_symbol.name, right_symbol.id.value());
                });
                std::uint64_t prefix_maximum{};
                intervals.prefix_last_addresses.reserve(intervals.symbol_indices.size());
                for (const auto symbol_index : intervals.symbol_indices) {
                    const auto& symbol = metadata->global_data_symbols[symbol_index];
                    const auto type = metadata->type_indices.find(symbol.data_type->value());
                    const auto size = metadata->data_types[type->second].size;
                    const auto start = symbol.address->offset;
                    const auto delta = static_cast<std::uint64_t>(size) - 1U;
                    const auto last = delta > std::numeric_limits<std::uint64_t>::max() - start
                                          ? std::numeric_limits<std::uint64_t>::max()
                                          : start + delta;
                    prefix_maximum = std::max(prefix_maximum, last);
                    intervals.prefix_last_addresses.push_back(prefix_maximum);
                }
                metadata->estimated_bytes =
                    add_estimated_bytes(metadata->estimated_bytes,
                                        space.capacity() + intervals.symbol_indices.capacity() * sizeof(std::size_t) +
                                            intervals.prefix_last_addresses.capacity() * sizeof(std::uint64_t) + 96U);
            }
            span.attribute(
                "recode.source.metadata.global_intervals_build_elapsed_us",
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                    .count());
        }
        metadata->estimated_bytes = add_estimated_bytes(
            metadata->estimated_bytes,
            (metadata->data_types.capacity() - metadata->data_types.size()) * sizeof(core::DataTypeDescriptor) +
                (metadata->global_data_symbols.capacity() - metadata->global_data_symbols.size()) *
                    sizeof(core::Symbol) +
                (metadata->generated_source_files.capacity() - metadata->generated_source_files.size()) *
                    sizeof(core::GeneratedSourceFile) +
                metadata->global_symbol_intervals.size() * 96U);
        for (const auto& [space, address] : metadata->string_global_addresses) {
            static_cast<void>(address);
            metadata->estimated_bytes =
                add_estimated_bytes(metadata->estimated_bytes, space.capacity() + sizeof(std::uint64_t) + 96U);
        }
        // Prototype fallback runs only when analysis has no signature. Precompute its canonical spelling map once
        // per revision so it does not enumerate all type pages for every signature-less function.
        const auto resolve_descriptor = [metadata](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
            const auto found = metadata->type_indices.find(id);
            if (found == metadata->type_indices.end())
                return std::nullopt;
            return metadata->data_types[found->second];
        };
        if (build_source_type_spellings) {
            stage_started = std::chrono::steady_clock::now();
            std::map<std::string, std::string, std::less<>> resolved_spellings;
            for (const auto& type : metadata->data_types) {
                const auto spelling = TypeRendering::source_spelling(type.id, resolve_descriptor, resolved_spellings);
                const auto key = normalize_source_type_spelling(spelling);
                metadata->type_ids_by_source_spelling.try_emplace(key, core::DataTypeId{type.id});
                if (const auto alias = TypeRendering::project_source_type_alias("type.pdb.primitive.void_pointer");
                    alias && type.namespace_name == alias->name_space && type.name == alias->name &&
                    type.kind == core::DataTypeKind::typedef_type)
                    metadata->type_ids_by_source_spelling.try_emplace("type.pdb.primitive.void_pointer",
                                                                      core::DataTypeId{type.id});
                metadata->estimated_bytes =
                    add_estimated_bytes(metadata->estimated_bytes, key.capacity() + type.id.capacity() + 96U);
            }
            span.attribute(
                "recode.source.metadata.source_spellings_build_elapsed_us",
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - stage_started)
                    .count());
            span.attribute("recode.source.metadata.source_spelling_cache_entries",
                           static_cast<std::int64_t>(resolved_spellings.size()));
        }
        metadata->estimated_bytes =
            add_estimated_bytes(metadata->estimated_bytes, metadata->type_indices.bucket_count() * sizeof(void*) +
                                                               metadata->type_indices.size() * 96U +
                                                               metadata->type_ids_by_source_spelling.size() * 96U);
        const bool retained = metadata->estimated_bytes <= source_project_metadata_cache_budget_bytes;
        span.attribute("recode.source.metadata.cache_hit", false);
        span.attribute("recode.source.metadata.type_count", static_cast<std::int64_t>(metadata->data_types.size()));
        span.attribute("recode.source.metadata.global_data_count",
                       static_cast<std::int64_t>(metadata->global_data_symbols.size()));
        span.attribute("recode.source.metadata.generated_file_count",
                       static_cast<std::int64_t>(metadata->generated_source_files.size()));
        span.attribute("recode.source.metadata.global_symbol_intervals_indexed",
                       metadata->global_symbol_intervals_indexed);
        span.attribute("recode.source.metadata.source_type_spellings_indexed", metadata->source_type_spellings_indexed);
        span.attribute(
            "recode.source.metadata.estimated_bytes",
            static_cast<std::int64_t>(std::min<std::size_t>(
                metadata->estimated_bytes, static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))));
        span.attribute("recode.source.metadata.retained", retained);
        if (retained)
            source_project_metadata_cache_ = metadata;
        span.result(retained ? "revision_snapshot_cached" : "request_scoped_budget_exceeded");
        return metadata;
    }

private:
    /// Protects replacement and construction of the one revision-keyed source metadata snapshot.
    mutable std::mutex source_project_metadata_mutex_;
    /// Reuses immutable source metadata while its approximate heap estimate stays within the cache budget.
    mutable std::shared_ptr<const SourceProjectMetadata> source_project_metadata_cache_;
};

} // namespace recode::runtime::rpc::service::source
