// Module purpose: Resolves a bounded type-declaration dependency closure through caller-supplied indexed lookups.
// It owns dependency traversal and batch-result validation without depending on project storage or RPC telemetry.
export module recode.services.source_materialization.type_dependency_closure;

import recode.core;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Work performed while resolving one selected file's type descriptor dependencies.
struct TypeDependencyClosureStats final {
    /// Number of bounded batch requests, including compatibility fallback batches.
    std::size_t batch_count{};
    /// Number of descriptor identities requested from the supplied provider.
    std::size_t requested_count{};
    /// Number of descriptors returned by the provider before identity validation.
    std::size_t result_count{};
    /// Number of compatibility single-record lookups used for unsupported batch providers.
    std::size_t fallback_lookup_count{};
};

/// Bounded traversal policy for a materialization's selected type dependency closure.
struct TypeDependencyClosureOptions final {
    std::size_t maximum_type_count{50'000U};
    bool expand_all_aggregate_fields{};
    std::stop_token stop_token;
    core::DiagnosticCode limit_error_code{core::DiagnosticCode::invalid_argument};
};

/// Resolves the declaration dependencies needed by one generated source file.
class TypeDependencyClosure final {
public:
    using BatchLookup =
        std::function<core::Result<std::vector<core::DataTypeDescriptor>>(std::span<const std::string>)>;
    using SingleLookup = std::function<std::optional<core::DataTypeDescriptor>(std::string_view)>;

    /// Loads owner declarations and their referenced descriptors into a caller-owned request cache.
    ///
    /// Owner declarations follow element, field, and function-signature types. Any referenced function-signature
    /// descriptor follows its return and parameter types because its declarator is rendered inline. Non-owner
    /// pointer, array, and typedef wrappers otherwise follow only their element type.
    /// The caller supplies indexed lookup functions and owns project-query selection, telemetry, and error conversion.
    [[nodiscard]] static core::Result<TypeDependencyClosureStats>
    resolve(const std::unordered_set<std::string>& owner_type_ids, std::vector<std::string> pending_type_ids,
            std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>>& cache,
            const BatchLookup& batch_lookup, const SingleLookup& single_lookup,
            const std::unordered_set<std::string>& expand_aggregate_field_type_ids = {},
            const TypeDependencyClosureOptions& options = {}) {
        constexpr std::size_t batch_size{core::contracts::maximum_project_model_type_descriptor_lookup_count};
        if (!batch_lookup || options.maximum_type_count == 0U)
            return invalid("Selected source type dependency closure has invalid inputs or exceeds the 50,000-type limit.");
        const auto limit_exceeded = [&]() -> core::Result<TypeDependencyClosureStats> {
            return std::unexpected(core::Error::make(
                options.limit_error_code,
                "Selected source type dependency closure exceeds its configured type-count limit."));
        };

        TypeDependencyClosureStats stats;
        if (pending_type_ids.empty())
            return stats;

        std::unordered_set<std::string> scheduled_type_ids;
        scheduled_type_ids.reserve(std::min(options.maximum_type_count,
                                            pending_type_ids.size() + owner_type_ids.size() + 32U));
        for (const auto& type_id : pending_type_ids)
            if (!type_id.empty() && scheduled_type_ids.emplace(type_id).second &&
                scheduled_type_ids.size() > options.maximum_type_count)
                return limit_exceeded();

        const auto enqueue_type = [&](std::string_view type_id) -> bool {
            if (type_id.empty() || !scheduled_type_ids.emplace(type_id).second)
                return true;
            if (scheduled_type_ids.size() > options.maximum_type_count)
                return false;
            pending_type_ids.emplace_back(type_id);
            return true;
        };
        cache.reserve(cache.size() + std::min(options.maximum_type_count, pending_type_ids.size()) + 32U);

        const auto enqueue_declarations = [&](std::string_view type_id,
                                              const core::DataTypeDescriptor& descriptor) -> bool {
            // A referenced union's member types are needed for layout-aware source repairs (for example, selecting
            // the unique scalar member when native C text casts an integer into a recovered union). Structure
            // bodies remain owner-only to avoid recursively loading unrelated aggregate layouts.
            if (options.expand_all_aggregate_fields || owner_type_ids.contains(std::string{type_id}) ||
                expand_aggregate_field_type_ids.contains(std::string{type_id}) ||
                descriptor.kind == core::DataTypeKind::union_type) {
                if (!enqueue_type(descriptor.element_type))
                    return false;
                for (const auto& field : descriptor.fields)
                    if (!enqueue_type(field.type_id))
                        return false;
            } else if ((descriptor.kind == core::DataTypeKind::pointer ||
                        descriptor.kind == core::DataTypeKind::array ||
                        descriptor.kind == core::DataTypeKind::typedef_type) &&
                       !enqueue_type(descriptor.element_type)) {
                return false;
            }
            if (descriptor.function_signature) {
                if (!enqueue_type(descriptor.function_signature->return_type))
                    return false;
                for (const auto& parameter : descriptor.function_signature->parameters)
                    if (!enqueue_type(parameter.type_id))
                        return false;
            }
            return true;
        };

        while (!pending_type_ids.empty()) {
            if (options.stop_token.stop_requested())
                return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                         "Selected source type dependency closure was cancelled"));
            std::vector<std::string> batch;
            batch.reserve(batch_size);
            while (!pending_type_ids.empty() && batch.size() < batch_size) {
                auto type_id = std::move(pending_type_ids.back());
                pending_type_ids.pop_back();
                if (const auto cached = cache.find(type_id); cached != cache.end()) {
                    if (cached->second && !enqueue_declarations(type_id, *cached->second))
                        return limit_exceeded();
                    continue;
                }
                batch.push_back(std::move(type_id));
            }
            if (batch.empty())
                continue;

            auto selected_types = batch_lookup(batch);
            std::vector<core::DataTypeDescriptor> descriptors;
            if (!selected_types) {
                if (selected_types.error().code != core::DiagnosticCode::unsupported)
                    return std::unexpected(selected_types.error());
                if (!single_lookup)
                    return std::unexpected(selected_types.error());
                descriptors.reserve(batch.size());
                for (const auto& type_id : batch) {
                    ++stats.fallback_lookup_count;
                    if (auto descriptor = single_lookup(type_id))
                        descriptors.push_back(std::move(*descriptor));
                }
            } else {
                descriptors = std::move(*selected_types);
            }
            ++stats.batch_count;
            stats.requested_count += batch.size();
            stats.result_count += descriptors.size();

            std::unordered_set<std::string> requested_ids(batch.begin(), batch.end());
            std::unordered_map<std::string, core::DataTypeDescriptor> descriptors_by_id;
            descriptors_by_id.reserve(descriptors.size());
            for (auto& descriptor : descriptors)
                if (!requested_ids.contains(descriptor.id) ||
                    !descriptors_by_id.emplace(descriptor.id, std::move(descriptor)).second)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Batched source-map type lookup returned an unexpected or duplicate identity"));

            for (const auto& type_id : batch) {
                const auto selected = descriptors_by_id.find(type_id);
                if (selected == descriptors_by_id.end()) {
                    cache.try_emplace(type_id, std::nullopt);
                    continue;
                }
                const auto [cached, inserted] =
                    cache.try_emplace(type_id, std::optional<core::DataTypeDescriptor>{std::move(selected->second)});
                static_cast<void>(inserted);
                if (cached->second && !enqueue_declarations(type_id, *cached->second))
                    return limit_exceeded();
            }
        }
        return stats;
    }

private:
    /// Returns the stable diagnostic used when caller input would exceed the bounded closure contract.
    [[nodiscard]] static core::Result<TypeDependencyClosureStats> invalid(std::string message) {
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, std::move(message)));
    }
};

} // namespace recode::services::source_materialization
