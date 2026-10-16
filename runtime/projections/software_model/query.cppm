// Module purpose: This module implements focused immutable-copy reads over the software-model projection, separate from
// event application and persistence.
export module recode.runtime.projections.software_model.query;

import recode.core;
import recode.core.contracts.project_query;
import recode.runtime.projections.reference_index;
import std;

export namespace recode::runtime::projections::software_model::query {

namespace core = recode::core;

/// Borrows the canonical software-model rows while preserving the projection's shared read lock.
/// Every reference remains valid for the complete query call; mutations stay owned by the projection reducer.
struct QueryContext final {
    /// Lock protecting the associated revision, maps, and reference sequence.
    std::shared_mutex& mutex;
    /// Current applied-event revision, read only while `mutex` is shared-locked.
    const core::Revision& revision;
    /// Durable event timestamps indexed by aggregate identity.
    const std::map<std::string, std::uint64_t>& last_modified_at;
    /// Instructions indexed by their canonical address.
    const std::map<core::Address, core::Instruction>& instructions;
    /// Functions indexed by their canonical entry address.
    const std::map<core::Address, core::FunctionSnapshot>& functions;
    /// Mapped memory regions indexed by stable entity identity.
    const std::map<core::EntityId, core::MemoryRegion>& regions;
    /// Symbols indexed by stable entity identity.
    const std::map<core::EntityId, core::Symbol>& symbols;
    /// Current reference collection and its bidirectional address indexes.
    const ReferenceIndex& references;
    /// Data types indexed by stable type identity.
    const std::map<std::string, core::DataTypeDescriptor>& types;
    /// Data-type file bindings indexed by stable binding identity.
    const std::map<std::string, core::DataTypeFileBinding>& type_files;
};

/// Implements immutable-copy project queries over the reducer-owned canonical rows.
class SoftwareModelQuery final {
public:
    /// Returns the revision represented by the locked model state.
    /// @param context Read-only project query context for the requested software-model lookup.
    [[nodiscard]] static core::Revision checkpoint(const QueryContext& context) {
        const std::shared_lock lock(context.mutex);
        return context.revision;
    }

    /// Returns the most recent event timestamp for one aggregate identity.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    [[nodiscard]] static std::optional<std::uint64_t> last_modified_at(const QueryContext& context,
                                                                       std::string_view entity_id) {
        const std::shared_lock lock(context.mutex);
        const auto iterator = context.last_modified_at.find(std::string{entity_id});
        return iterator == context.last_modified_at.end() ? std::nullopt : std::optional{iterator->second};
    }

    /// Returns a copy of one instruction at its exact address.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param address Exact address of the instruction to retrieve.
    [[nodiscard]] static std::optional<core::Instruction> instruction_at(const QueryContext& context,
                                                                         core::Address address) {
        const std::shared_lock lock(context.mutex);
        const auto iterator = context.instructions.find(address);
        return iterator == context.instructions.end() ? std::nullopt : std::optional{iterator->second};
    }

    /// Returns a copy of one function at its entry address.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param address Entry address of the function to retrieve.
    [[nodiscard]] static std::optional<core::FunctionSnapshot> function_at(const QueryContext& context,
                                                                           core::Address address) {
        const std::shared_lock lock(context.mutex);
        const auto iterator = context.functions.find(address);
        return iterator == context.functions.end() ? std::nullopt : std::optional{iterator->second};
    }

    /// Returns a copy of the function whose body contains the requested address.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param address Address to locate inside a function body.
    [[nodiscard]] static std::optional<core::FunctionSnapshot> function_containing(const QueryContext& context,
                                                                                   core::Address address) {
        const std::shared_lock lock(context.mutex);
        for (const auto& [unused, function] : context.functions)
            if (function.body.contains(address))
                return function;
        return std::nullopt;
    }

    /// Returns all functions in canonical entry-address order.
    /// @param context Read-only project query context for the requested software-model lookup.
    [[nodiscard]] static std::vector<core::FunctionSnapshot> functions(const QueryContext& context) {
        const std::shared_lock lock(context.mutex);
        std::vector<core::FunctionSnapshot> result;
        result.reserve(context.functions.size());
        for (const auto& [unused, function] : context.functions)
            result.push_back(function);
        return result;
    }

    /// Returns all instructions in canonical address order.
    /// @param context Read-only project query context for the requested software-model lookup.
    [[nodiscard]] static std::vector<core::Instruction> instructions(const QueryContext& context) {
        const std::shared_lock lock(context.mutex);
        std::vector<core::Instruction> result;
        result.reserve(context.instructions.size());
        for (const auto& [unused, instruction] : context.instructions)
            result.push_back(instruction);
        return result;
    }

    /// Copies instructions contained in normalized inclusive address ranges under one shared lock.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param ranges Address ranges that bound the operation.
    [[nodiscard]] static std::vector<core::Instruction> instructions_in(const QueryContext& context,
                                                                        const core::AddressRangeSet& ranges) {
        const std::shared_lock lock(context.mutex);
        std::vector<core::Instruction> result;
        for (const auto& range : ranges.ranges()) {
            auto iterator = context.instructions.lower_bound(range.start);
            while (iterator != context.instructions.end() && iterator->first.space == range.start.space &&
                   iterator->first.offset <= range.end.offset) {
                result.push_back(iterator->second);
                ++iterator;
            }
        }
        return result;
    }

    /// Returns current data objects; this model has no persisted data-object event family yet.
    [[nodiscard]] static std::vector<core::DataObject> data_objects(
        const QueryContext& /* Query context accepted for API consistency; no data-object projection exists yet. */) {
        return {};
    }

    /// Returns copies of references originating at one address in deterministic insertion order.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param address Source address whose outgoing references are requested.
    /// @return Owned source-indexed rows in projection insertion order.
    [[nodiscard]] static std::vector<core::Reference> references_from(const QueryContext& context,
                                                                      core::Address address) {
        const std::shared_lock lock(context.mutex);
        return context.references.references_from(address);
    }

    /// Returns copies of references targeting one address in deterministic insertion order.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param address Destination address whose incoming references are requested.
    /// @return Owned target-indexed rows in projection insertion order.
    [[nodiscard]] static std::vector<core::Reference> references_to(const QueryContext& context,
                                                                     core::Address address) {
        const std::shared_lock lock(context.mutex);
        return context.references.references_to(address);
    }

    /// Returns the number of outgoing references without copying their payloads.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param address Source address whose outgoing reference count is requested.
    /// @return Number of rows indexed for the source address.
    [[nodiscard]] static std::size_t reference_count_from(const QueryContext& context, core::Address address) {
        const std::shared_lock lock(context.mutex);
        return context.references.reference_count_from(address);
    }

    /// Returns the number of incoming references without copying their payloads.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param address Destination address whose incoming reference count is requested.
    /// @return Number of rows indexed for the target address.
    [[nodiscard]] static std::size_t reference_count_to(const QueryContext& context, core::Address address) {
        const std::shared_lock lock(context.mutex);
        return context.references.reference_count_to(address);
    }

    /// Returns one bounded page of outgoing references from the source index.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param address Source address whose outgoing references are requested.
    /// @param offset Zero-based insertion-order page offset.
    /// @param limit Maximum number of rows copied into the page.
    /// @return Stable total row count and a bounded page of source-indexed copies.
    [[nodiscard]] static core::ReferencePage references_from_page(const QueryContext& context,
                                                                  core::Address address, std::size_t offset,
                                                                  std::size_t limit) {
        const std::shared_lock lock(context.mutex);
        return context.references.page_from(address, offset, limit);
    }

    /// Returns one bounded page of incoming references from the target index.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param address Destination address whose incoming references are requested.
    /// @param offset Zero-based insertion-order page offset.
    /// @param limit Maximum number of rows copied into the page.
    /// @return Stable total row count and a bounded page of target-indexed copies.
    [[nodiscard]] static core::ReferencePage references_to_page(const QueryContext& context,
                                                                 core::Address address, std::size_t offset,
                                                                 std::size_t limit) {
        const std::shared_lock lock(context.mutex);
        return context.references.page_to(address, offset, limit);
    }

    /// Returns a bounded page in the same order as the corresponding public range/source query.
    /// @param context Read-only project query context held under the projection's shared lock.
    /// @param partition Exact normalized instruction range or reference source selected by the analyzer.
    /// @param offset Zero-based result position requested from the provider.
    /// @param limit Maximum number of rows to copy, from one through the shared page-size cap.
    /// @return Stable total and one exact page, or a diagnostic for invalid or over-budget scope.
    [[nodiscard]] static core::Result<core::contracts::ProjectModelPartitionPage>
    partition_page(const QueryContext& context, const core::contracts::ProjectModelPartition& partition,
                   std::size_t offset, std::size_t limit) {
        using Kind = core::contracts::ProjectModelPartitionKind;
        using Page = core::contracts::ProjectModelPartitionPage;
        using core::contracts::maximum_project_model_enumeration_page_size;
        using core::contracts::maximum_project_model_partition_rows;
        if (limit == 0U || limit > maximum_project_model_enumeration_page_size ||
            offset > maximum_project_model_partition_rows)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Scoped project-model page is outside its supported bounds"));
        if (const auto key = core::contracts::encode_project_model_partition_key(partition); !key)
            return std::unexpected(key.error());

        const std::shared_lock lock(context.mutex);
        if (partition.kind == Kind::instruction_range) {
            // Count before copying so a scope that exceeds its reviewed ceiling never returns a partial read as
            // complete.
            std::size_t total{};
            for (const auto& range : partition.ranges) {
                auto iterator = context.instructions.lower_bound(range.start);
                while (iterator != context.instructions.end() && iterator->first.space == range.start.space &&
                       iterator->first.offset <= range.end.offset) {
                    if (++total > maximum_project_model_partition_rows)
                        return std::unexpected(
                            core::Error::make(core::DiagnosticCode::resource_unavailable,
                                              "Instruction-range currentness exceeds its 4,096-row limit"));
                    ++iterator;
                }
            }
            if (offset > total)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Instruction-range page offset exceeds its stable total"));
            Page page{Kind::instruction_range, offset, total, std::vector<core::Instruction>{}};
            auto& rows = std::get<std::vector<core::Instruction>>(page.rows);
            rows.reserve(std::min(limit, total - offset));
            std::size_t position{};
            for (const auto& range : partition.ranges) {
                auto iterator = context.instructions.lower_bound(range.start);
                while (iterator != context.instructions.end() && iterator->first.space == range.start.space &&
                       iterator->first.offset <= range.end.offset) {
                    if (position >= offset && rows.size() < limit)
                        rows.push_back(iterator->second);
                    ++position;
                    ++iterator;
                }
            }
            return page;
        }
        if (partition.kind == Kind::references_from) {
            const auto indexed = context.references.page_from(partition.address, 0U,
                                                              maximum_project_model_partition_rows + 1U);
            const auto total = indexed.total_count;
            if (total > maximum_project_model_partition_rows)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Reference-source currentness exceeds its 4,096-row limit"));
            if (offset > total)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Reference-source page offset exceeds its stable total"));
            Page page{Kind::references_from, offset, total, std::vector<core::Reference>{}};
            auto& rows = std::get<std::vector<core::Reference>>(page.rows);
            rows.reserve(std::min(limit, total - offset));
            auto indexed_page = context.references.page_from(partition.address, offset, limit);
            rows = std::move(indexed_page.references);
            return page;
        }
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "Scoped pages support instruction ranges and reference sources only"));
    }

    /// Returns symbols in stable entity identity order.
    /// @param context Read-only project query context for the requested software-model lookup.
    [[nodiscard]] static std::vector<core::Symbol> symbols(const QueryContext& context) {
        const std::shared_lock lock(context.mutex);
        std::vector<core::Symbol> result;
        result.reserve(context.symbols.size());
        for (const auto& [unused, symbol] : context.symbols)
            result.push_back(symbol);
        return result;
    }

    /// Returns mapped regions in stable entity identity order.
    /// @param context Read-only project query context for the requested software-model lookup.
    [[nodiscard]] static std::vector<core::MemoryRegion> memory_regions(const QueryContext& context) {
        const std::shared_lock lock(context.mutex);
        std::vector<core::MemoryRegion> result;
        result.reserve(context.regions.size());
        for (const auto& [unused, region] : context.regions)
            result.push_back(region);
        return result;
    }

    /// Returns data types in stable type identity order.
    /// @param context Read-only project query context for the requested software-model lookup.
    [[nodiscard]] static std::vector<core::DataTypeDescriptor> data_types(const QueryContext& context) {
        const std::shared_lock lock(context.mutex);
        std::vector<core::DataTypeDescriptor> result;
        result.reserve(context.types.size());
        for (const auto& [unused, type] : context.types)
            result.push_back(type);
        return result;
    }

    /// Returns one data type by stable identity.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] static std::optional<core::DataTypeDescriptor> data_type(const QueryContext& context,
                                                                           std::string_view id) {
        const std::shared_lock lock(context.mutex);
        const auto iterator = context.types.find(std::string{id});
        return iterator == context.types.end() ? std::nullopt : std::optional{iterator->second};
    }

    /// Returns data-type bindings in deterministic path order rather than map identity order.
    /// @param context Read-only project query context for the requested software-model lookup.
    [[nodiscard]] static std::vector<core::DataTypeFileBinding> data_type_files(const QueryContext& context) {
        const std::shared_lock lock(context.mutex);
        std::vector<core::DataTypeFileBinding> result;
        result.reserve(context.type_files.size());
        for (const auto& [unused, file] : context.type_files)
            result.push_back(file);
        std::ranges::sort(result,
                          [](const auto& left, const auto& right) { return left.relative_path < right.relative_path; });
        return result;
    }
};

} // namespace recode::runtime::projections::software_model::query
