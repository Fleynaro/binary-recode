// Module purpose: Resolves selected generated-global identities into canonical source declarations.
// The caller supplies indexed lookup callbacks; this module owns deterministic batching and identity selection.
export module recode.services.source_materialization.global_symbol_resolver;

import recode.core;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Resolves only the requested global identities and the exact synthetic addresses they encode.
class GlobalSymbolResolver final {
public:
    /// Copies only missing type facts from a matching durable artifact into a current project symbol.
    /// @param current Canonical project symbol whose current name, address, and namespace must remain authoritative.
    /// @param recovered Exact-identity artifact fact that may carry a more useful type and object width.
    /// @return True when a type or compatible width was recovered.
    [[nodiscard]] static bool merge_missing_type_evidence(core::GeneratedGlobalSymbol& current,
                                                          const core::GeneratedGlobalSymbol& recovered) {
        if (current.id != recovered.id || current.space != recovered.space || current.address != recovered.address)
            return false;
        if (current.type_id.empty() && !recovered.type_id.empty()) {
            current.type_id = recovered.type_id;
            if (recovered.size != 0U)
                current.size = recovered.size;
            return true;
        }
        // Untyped native RAM accesses still establish a storage extent. Do not require a type ID
        // to retain that evidence, and never replace an explicit incompatible type's width.
        if (current.size == 0U && recovered.size != 0U &&
            (current.type_id.empty() || current.type_id == recovered.type_id)) {
            current.size = recovered.size;
            return true;
        }
        return false;
    }

    /// Copies a selected DataObject's declared type onto the generated global at its exact root address.
    /// The project symbol remains authoritative for identity and display; data objects supply missing type/width only.
    [[nodiscard]] static bool merge_data_object_type_evidence(core::GeneratedGlobalSymbol& current,
                                                              const core::DataObject& object,
                                                              std::uint32_t declared_size = 0U) {
        if (object.selection != core::CandidateSelectionState::selected ||
            object.type_state != core::FactState::present || !object.type ||
            current.space != object.range.start.space.name() || current.address != object.range.start.offset ||
            object.range.end.space != object.range.start.space ||
            object.range.end.offset < object.range.start.offset)
            return false;
        if (declared_size == 0U) {
            const auto extent = object.range.end.offset - object.range.start.offset + 1U;
            if (extent <= std::numeric_limits<std::uint32_t>::max())
                declared_size = static_cast<std::uint32_t>(extent);
        }
        const core::GeneratedGlobalSymbol recovered{current.id, current.name, object.type.value(), current.space,
                                                    current.address, declared_size, current.namespace_name,
                                                    current.namespace_id};
        return merge_missing_type_evidence(current, recovered);
    }

    /// Resolves direct identities, synthetic address identities, and bounded selected type sizes.
    [[nodiscard]] static core::Result<core::SourceMaterializationGlobalSymbolIdentityResolution>
    resolve(const core::SourceMaterializationGlobalSymbolIdentityResolutionRequest& request) {
        constexpr std::size_t maximum_requested_ids = 4096U;
        constexpr std::size_t maximum_address_ranges_per_batch = 128U;
        constexpr std::size_t maximum_type_ids_per_batch = 4096U;
        if (!request.lookup_by_identity || !request.lookup_by_address || !request.lookup_type_sizes ||
            request.maximum_requested_ids == 0U || request.maximum_address_ranges_per_batch == 0U ||
            request.maximum_type_ids_per_batch == 0U || request.maximum_requested_ids > maximum_requested_ids ||
            request.maximum_address_ranges_per_batch > maximum_address_ranges_per_batch ||
            request.maximum_type_ids_per_batch > maximum_type_ids_per_batch ||
            request.requested_ids.size() > request.maximum_requested_ids)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Generated-global identity resolution requires callbacks and a nonzero bounded input."));

        std::map<std::string, core::Symbol, std::less<>> selected_symbols;
        if (!request.requested_ids.empty()) {
            const auto direct = request.lookup_by_identity(request.requested_ids);
            if (!direct)
                return std::unexpected(direct.error());
            for (const auto& symbol : *direct)
                if ((symbol.kind == core::SymbolKind::data || symbol.kind == core::SymbolKind::label) &&
                    symbol.address && !symbol.name.empty())
                    selected_symbols.insert_or_assign(symbol.id.value(), symbol);
        }

        using AddressKey = std::pair<std::string, std::uint64_t>;
        std::map<AddressKey, std::vector<std::string>> synthetic_ids_by_address;
        for (const auto& symbol_id : request.requested_ids) {
            if (selected_symbols.contains(symbol_id) || !symbol_id.starts_with("global."))
                continue;
            const auto address_marker = symbol_id.rfind(".0x");
            if (address_marker == std::string::npos || address_marker <= std::string_view{"global."}.size() ||
                address_marker + 3U >= symbol_id.size())
                continue;
            const auto address_text = std::string_view{symbol_id}.substr(address_marker + 3U);
            std::uint64_t address{};
            const auto [end, error] =
                std::from_chars(address_text.data(), address_text.data() + address_text.size(), address, 16);
            if (error != std::errc{} || end != address_text.data() + address_text.size())
                continue;
            auto space = symbol_id.substr(std::string_view{"global."}.size(),
                                          address_marker - std::string_view{"global."}.size());
            if (!space.empty())
                synthetic_ids_by_address[{std::move(space), address}].push_back(symbol_id);
        }

        if (!synthetic_ids_by_address.empty()) {
            std::vector<core::AddressRange> ranges;
            ranges.reserve(synthetic_ids_by_address.size());
            for (const auto& [key, ids] : synthetic_ids_by_address) {
                static_cast<void>(ids);
                const core::Address address{core::AddressSpaceId{key.first}, key.second};
                ranges.emplace_back(address, address);
            }
            for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
                for (std::size_t offset{}; offset < ranges.size();
                     offset += request.maximum_address_ranges_per_batch) {
                    const auto count = std::min(request.maximum_address_ranges_per_batch, ranges.size() - offset);
                    const auto by_address = request.lookup_by_address(
                        kind, std::span<const core::AddressRange>{ranges}.subspan(offset, count));
                    if (!by_address)
                        return std::unexpected(by_address.error());
                    for (const auto& symbol : *by_address) {
                        if ((symbol.kind != core::SymbolKind::data && symbol.kind != core::SymbolKind::label) ||
                            !symbol.address || symbol.name.empty())
                            continue;
                        const auto ids = synthetic_ids_by_address.find(
                            {symbol.address->space.name(), symbol.address->offset});
                        if (ids == synthetic_ids_by_address.end())
                            continue;
                        for (const auto& synthetic_id : ids->second) {
                            auto [current, inserted] = selected_symbols.try_emplace(synthetic_id, symbol);
                            const bool prefer_data =
                                symbol.kind == core::SymbolKind::data && current->second.kind != core::SymbolKind::data;
                            const bool prefer_primary_same_kind =
                                symbol.kind == current->second.kind && symbol.primary && !current->second.primary;
                            if (!inserted && (prefer_data || prefer_primary_same_kind))
                                current->second = symbol;
                        }
                    }
                }
            }
        }

        // A label at an exact function entry is a code alias, not a global object. Keeping it in the generated
        // global header can declare a variable with the same C++ identifier as the function definition. Resolve
        // only the selected labels, in bounded batches, and leave data symbols untouched.
        if (request.lookup_function_entries) {
            std::vector<core::Address> label_addresses;
            for (const auto& [id, symbol] : selected_symbols) {
                static_cast<void>(id);
                if (symbol.kind != core::SymbolKind::label || !symbol.address)
                    continue;
                if (std::ranges::find(label_addresses, *symbol.address) == label_addresses.end())
                    label_addresses.push_back(*symbol.address);
            }
            std::set<std::pair<std::string, std::uint64_t>> function_entries;
            constexpr std::size_t function_lookup_batch_size{64U};
            for (std::size_t offset{}; offset < label_addresses.size(); offset += function_lookup_batch_size) {
                const auto count = std::min(function_lookup_batch_size, label_addresses.size() - offset);
                const auto functions = request.lookup_function_entries(
                    std::span<const core::Address>{label_addresses}.subspan(offset, count));
                if (!functions)
                    return std::unexpected(functions.error());
                for (const auto& function : *functions)
                    function_entries.emplace(function.space.name(), function.offset);
            }
            std::erase_if(selected_symbols, [&](const auto& entry) {
                const auto& symbol = entry.second;
                return symbol.kind == core::SymbolKind::label && symbol.address &&
                       function_entries.contains({symbol.address->space.name(), symbol.address->offset});
            });
        }

        std::vector<std::string> type_ids;
        std::unordered_set<std::string> unique_type_ids;
        for (const auto& [id, symbol] : selected_symbols) {
            static_cast<void>(id);
            if (symbol.data_type && unique_type_ids.emplace(symbol.data_type->value()).second)
                type_ids.push_back(symbol.data_type->value());
        }
        std::unordered_map<std::string, std::uint64_t> type_sizes;
        for (std::size_t offset{}; offset < type_ids.size(); offset += request.maximum_type_ids_per_batch) {
            const auto count = std::min(request.maximum_type_ids_per_batch, type_ids.size() - offset);
            const auto sizes = request.lookup_type_sizes(std::span<const std::string>{type_ids}.subspan(offset, count));
            if (!sizes)
                return std::unexpected(sizes.error());
            for (const auto& [type_id, size] : *sizes)
                type_sizes.insert_or_assign(type_id, size);
        }

        core::SourceMaterializationGlobalSymbolIdentityResolution result;
        for (const auto& [requested_id, symbol] : selected_symbols) {
            std::string type_id;
            std::uint32_t size{};
            if (symbol.data_type) {
                type_id = symbol.data_type->value();
                if (const auto found = type_sizes.find(type_id); found != type_sizes.end())
                    size = static_cast<std::uint32_t>(
                        std::min<std::uint64_t>(found->second, std::numeric_limits<std::uint32_t>::max()));
            }
            result.symbols.emplace(requested_id,
                                   core::GeneratedGlobalSymbol{requested_id, symbol.name, std::move(type_id),
                                                               symbol.address->space.name(), symbol.address->offset,
                                                               size, symbol.namespace_name, symbol.namespace_id});
        }
        return result;
    }
};

} // namespace recode::services::source_materialization
