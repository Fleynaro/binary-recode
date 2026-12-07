// Module purpose: Merges project and artifact global symbols into one address-based declaration inventory.
// It applies source ownership and alias-selection rules over bounded inputs, without project or RPC access.
export module recode.services.source_materialization.global_symbol_merger;

import recode.core;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Selects one deterministic source declaration for each address-backed global storage location.
class GlobalSymbolMerger final {
public:
    /// Adds authoritative project rows, keeps artifact-only identities, and reports duplicate-address aliases.
    [[nodiscard]] static core::Result<core::SourceMaterializationGlobalSymbolMerge>
    merge(core::SourceMaterializationGlobalSymbolMergeRequest request) {
        constexpr std::size_t maximum_candidates = 1000000U;
        if (request.maximum_candidates == 0U || request.maximum_candidates > maximum_candidates ||
            request.artifact_symbols.size() > request.maximum_candidates ||
            request.project_symbols.size() > request.maximum_candidates - request.artifact_symbols.size())
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Global symbol merge candidates exceed the configured budget", {}});

        for (const auto& symbol : request.project_symbols) {
            if (symbol.kind != core::SymbolKind::data || !symbol.address || symbol.name.empty())
                continue;
            std::string type_id;
            std::uint32_t size{};
            if (symbol.data_type) {
                type_id = symbol.data_type->value();
                if (request.project_type_size)
                    size = request.project_type_size(type_id);
            }
            auto canonical = core::GeneratedGlobalSymbol{symbol.id.value(),
                                                          symbol.name,
                                                          std::move(type_id),
                                                          symbol.address->space.name(),
                                                          symbol.address->offset,
                                                          size,
                                                          symbol.namespace_name,
                                                          symbol.namespace_id};
            // The current row owns the name and any explicit type, but an absent type/size is not
            // evidence that the native object has no extent. Preserve compatible artifact facts.
            if (const auto found = request.artifact_symbols.find(canonical.id);
                found != request.artifact_symbols.end() && found->second.space == canonical.space &&
                found->second.address == canonical.address) {
                if (canonical.type_id.empty())
                    canonical.type_id = found->second.type_id;
                if (canonical.size == 0U && canonical.type_id == found->second.type_id)
                    canonical.size = found->second.size;
            }
            request.artifact_symbols.insert_or_assign(canonical.id, std::move(canonical));
        }

        struct DeclarationKey final {
            std::string_view space;
            std::uint64_t address{};
            bool operator==(const DeclarationKey&) const = default;
        };
        struct DuplicateGroup final {
            DeclarationKey key;
            std::string_view fallback_id;
            std::uint32_t fallback_size{};
            const core::Symbol* preferred_project_symbol{};
            std::string_view canonical_id;
        };
        const auto key_for = [](const core::GeneratedGlobalSymbol& symbol) {
            return DeclarationKey{symbol.space, symbol.address};
        };
        const auto key_less = [](const DeclarationKey& left, const DeclarationKey& right) {
            return std::tie(left.space, left.address) < std::tie(right.space, right.address);
        };

        std::vector<const core::GeneratedGlobalSymbol*> ordered_symbols;
        ordered_symbols.reserve(request.artifact_symbols.size());
        for (const auto& [id, symbol] : request.artifact_symbols) {
            static_cast<void>(id);
            ordered_symbols.push_back(std::addressof(symbol));
        }
        std::ranges::sort(ordered_symbols, [&](const auto* left, const auto* right) {
            const auto left_key = key_for(*left);
            const auto right_key = key_for(*right);
            if (key_less(left_key, right_key))
                return true;
            if (key_less(right_key, left_key))
                return false;
            return left->id < right->id;
        });

        std::vector<DuplicateGroup> groups;
        groups.reserve(std::min(ordered_symbols.size() / 2U, std::size_t{4096U}));
        for (std::size_t begin{}; begin < ordered_symbols.size();) {
            const auto key = key_for(*ordered_symbols[begin]);
            auto end = begin + 1U;
            while (end < ordered_symbols.size() && key_for(*ordered_symbols[end]) == key)
                ++end;
            if (end - begin > 1U) {
                const auto* fallback = ordered_symbols[begin];
                for (auto index = begin + 1U; index < end; ++index)
                    if (ordered_symbols[index]->size > fallback->size ||
                        (ordered_symbols[index]->size == fallback->size && ordered_symbols[index]->id < fallback->id))
                        fallback = ordered_symbols[index];
                groups.push_back(DuplicateGroup{key, fallback->id, fallback->size, nullptr, {}});
            }
            begin = end;
        }

        for (const auto& symbol : request.project_symbols) {
            if (symbol.kind != core::SymbolKind::data || !symbol.address || symbol.name.empty())
                continue;
            const DeclarationKey key{symbol.address->space.name(), symbol.address->offset};
            const auto group = std::lower_bound(groups.begin(), groups.end(), key,
                                                [&](const auto& candidate, const auto& requested) {
                                                    return key_less(candidate.key, requested);
                                                });
            if (group == groups.end() || !(group->key == key))
                continue;
            const auto* current = group->preferred_project_symbol;
            const auto candidate_rank = std::tuple{symbol.data_type.has_value(), symbol.primary, symbol.source_priority};
            const auto current_rank = current == nullptr
                                          ? std::tuple{false, false, std::numeric_limits<std::int32_t>::min()}
                                          : std::tuple{current->data_type.has_value(), current->primary,
                                                       current->source_priority};
            if (current == nullptr || candidate_rank > current_rank ||
                (candidate_rank == current_rank && symbol.id.value() < current->id.value()))
                group->preferred_project_symbol = std::addressof(symbol);
        }
        for (auto& group : groups)
            group.canonical_id = group.preferred_project_symbol == nullptr
                                     ? group.fallback_id
                                     : std::string_view{group.preferred_project_symbol->id.value()};

        std::map<std::string, std::string> aliases;
        std::size_t group_index{};
        for (const auto* symbol : ordered_symbols) {
            const auto key = key_for(*symbol);
            while (group_index < groups.size() && key_less(groups[group_index].key, key))
                ++group_index;
            if (group_index < groups.size() && groups[group_index].key == key &&
                symbol->id != groups[group_index].canonical_id)
                aliases.emplace(symbol->id, groups[group_index].canonical_id);
        }

        return core::SourceMaterializationGlobalSymbolMerge{std::move(request.artifact_symbols), std::move(aliases)};
    }
};

} // namespace recode::services::source_materialization
