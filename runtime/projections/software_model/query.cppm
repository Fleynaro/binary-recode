// Module purpose: This module implements focused immutable-copy reads over the software-model projection, separate from
// event application and persistence.
export module recode.runtime.projections.software_model.query;

import recode.core;
import recode.core.contracts.project_query;
import std;

export namespace recode::runtime::projections::software_model::query {

namespace core = recode::core;

/// Borrows canonical non-reference software-model rows while preserving the projection's shared read lock.
/// Reference reads use the SQLite projection so this context never retains reference payloads or address indexes.
struct QueryContext final {
    /// Lock protecting the associated revision and in-memory model maps.
    std::shared_mutex& mutex;
    /// Current applied-event revision, read only while `mutex` is shared-locked.
    const core::Revision& revision;
    /// Durable event timestamps indexed by aggregate identity.
    const std::map<std::string, std::uint64_t>& last_modified_at;
    /// Instructions indexed by their canonical address.
    const std::map<core::Address, core::Instruction>& instructions;
    /// Function candidates indexed by stable identity so overlapping candidates can share one entry address.
    const std::map<core::EntityId, core::FunctionSnapshot>& functions;
    /// Typed data candidates indexed by stable entity identity so overlaps remain independently queryable.
    const std::map<core::EntityId, core::DataObject>& data_objects;
    /// Mapped memory regions indexed by stable entity identity.
    const std::map<core::EntityId, core::MemoryRegion>& regions;
    /// Symbols indexed by stable entity identity.
    const std::map<core::EntityId, core::Symbol>& symbols;
    /// Immutable data descriptors shared by projection snapshots and indexed by stable type identity.
    const std::map<std::string, std::shared_ptr<const core::DataTypeDescriptor>>& types;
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

    /// Returns the first stable-identity function candidate at an entry address.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param address Entry address of the function to retrieve.
    /// @return The lowest-ID candidate at that address, or no value when there is no entry match.
    [[nodiscard]] static std::optional<core::FunctionSnapshot> function_at(const QueryContext& context,
                                                                           core::Address address) {
        const std::shared_lock lock(context.mutex);
        const auto iterator = std::ranges::find_if(context.functions, [&](const auto& row) {
            return row.second.key.entry == address;
        });
        return iterator == context.functions.end() ? std::nullopt : std::optional{iterator->second};
    }

    /// Returns a copy of one function by stable identity for non-SQLite fallback providers.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param entity_id Stable function entity identity to resolve.
    /// @return The canonical function snapshot, or no value when the identity is absent.
    [[nodiscard]] static std::optional<core::FunctionSnapshot> function_by_identity(const QueryContext& context,
                                                                                     std::string_view entity_id) {
        const std::shared_lock lock(context.mutex);
        const auto iterator = context.functions.find(core::EntityId{std::string(entity_id)});
        return iterator == context.functions.end() ? std::nullopt : std::optional{iterator->second};
    }

    /// Returns all in-memory candidates at one entry for providers that do not have a SQLite entity index.
    /// @param context Read-only project query context for the requested fallback lookup.
    /// @param address Entry address whose candidates are requested.
    /// @return Every current candidate at the requested address, ordered by stable function identity.
    [[nodiscard]] static core::Result<std::vector<core::FunctionSnapshot>>
    function_candidates_at(const QueryContext& context, core::Address address) {
        const std::shared_lock lock(context.mutex);
        std::vector<core::FunctionSnapshot> result;
        for (const auto& [unused, function] : context.functions)
            if (function.key.entry == address)
                result.push_back(function);
        return result;
    }

    /// Returns every in-memory function whose body contains the address for non-SQLite fallback providers.
    /// @param context Read-only project query context for the requested fallback lookup.
    /// @param address Address whose overlapping function bodies are requested.
    /// @return Up to 4,096 identity-ordered candidates, or a resource diagnostic for an unusually ambiguous address.
    [[nodiscard]] static core::Result<std::vector<core::FunctionSnapshot>>
    function_candidates_containing(const QueryContext& context, core::Address address) {
        constexpr std::size_t maximum_candidates{4096U};
        const std::shared_lock lock(context.mutex);
        std::vector<core::FunctionSnapshot> result;
        for (const auto& [unused, function] : context.functions) {
            if (!function.body.contains(address))
                continue;
            // A fixed ambiguity cap prevents the fallback path from turning one query into an unbounded copy.
            if (result.size() == maximum_candidates)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "In-memory function containment query exceeds its 4,096-candidate safety limit"));
            result.push_back(function);
        }
        return result;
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

    /// Returns all functions in stable identity order.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @return An owned snapshot of every current function candidate.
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

    /// Returns all current typed-data candidates in stable entity-identity order.
    /// @param context Read-only project query context for the requested data-object listing.
    /// @return Every current candidate, including overlapping and explicitly selected interpretations.
    [[nodiscard]] static std::vector<core::DataObject> data_objects(const QueryContext& context) {
        const std::shared_lock lock(context.mutex);
        std::vector<core::DataObject> result;
        result.reserve(context.data_objects.size());
        for (const auto& [unused, data] : context.data_objects)
            result.push_back(data);
        return result;
    }

    /// Returns a bounded page in the same order as the corresponding public instruction-range query.
    /// @param context Read-only project query context held under the projection's shared lock.
    /// @param partition Exact normalized instruction range selected by the analyzer.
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
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "In-memory scoped pages support instruction ranges only"));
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
            result.push_back(*type);
        return result;
    }

    /// Returns one data type by stable identity.
    /// @param context Read-only project query context for the requested software-model lookup.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] static std::optional<core::DataTypeDescriptor> data_type(const QueryContext& context,
                                                                           std::string_view id) {
        const std::shared_lock lock(context.mutex);
        const auto iterator = context.types.find(std::string{id});
        return iterator == context.types.end() ? std::nullopt : std::optional{*iterator->second};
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
