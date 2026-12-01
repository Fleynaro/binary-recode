// Module purpose: Resolves registered dynamic datatypes and adapts their bounded component trees to Listing JSON.
// Instance parsing stays in domain providers; this module owns only the generic RPC presentation shape.
export module recode.runtime.rpc.service.dynamic_data_type_listing;

import recode.core.dynamic_data_type;
import recode.runtime.rpc.json;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
using recode::runtime::rpc::JsonValue;

/// One validated instance-specific datatype layout and its Listing child rows.
struct DynamicDataTypeListing final {
    /// Provider-generated name and byte extent for this exact address.
    core::DynamicDataTypeLayout layout;
    /// Generic Listing JSON children rendered from the returned component tree.
    JsonValue::Array children;
};

/// Adapts the shared domain provider registry to the RPC Listing field contract.
class DynamicDataTypeListingService final {
public:
    /// Stores the shared registry used by the generic Listing adapter.
    /// @param registry Immutable provider catalog shared with the migration format that created the type identity.
    explicit DynamicDataTypeListingService(std::shared_ptr<const core::DynamicDataTypeRegistry> registry)
        : registry_(std::move(registry)) {}

    /// Returns the provider's declared bounded sample size, or no value for an unregistered identity.
    /// @param dynamic_type_id Persisted source provider identity from the selected descriptor.
    /// @return Maximum bytes to request for this provider, or no value when the identity is not registered.
    [[nodiscard]] std::optional<std::size_t> maximum_read_size(std::string_view dynamic_type_id) const noexcept {
        if (!registry_)
            return std::nullopt;
        const auto* provider = registry_->find(dynamic_type_id);
        return provider == nullptr ? std::nullopt : std::optional<std::size_t>{provider->maximum_read_size()};
    }

    /// Resolves and renders one datatype instance using its persisted provider identity and address context.
    /// @param dynamic_type_id Persisted source provider identity from the selected descriptor.
    /// @param context Address, architecture, and node budget for the exact memory instance.
    /// @param bytes Bounded memory sample supplied by the project facade.
    /// @return Validated layout and Listing fields, or the provider/domain diagnostic.
    [[nodiscard]] std::expected<DynamicDataTypeListing, std::string> resolve(
        std::string_view dynamic_type_id, const core::DynamicDataTypeContext& context,
        std::span<const std::uint8_t> bytes) const {
        if (!registry_)
            return std::unexpected("No dynamic datatype registry is configured");
        auto layout = registry_->get_all_components(dynamic_type_id, context, bytes);
        if (!layout)
            return std::unexpected(layout.error());
        DynamicDataTypeListing result{.layout = std::move(*layout)};
        result.children = render_components(result.layout.components, bytes);
        return result;
    }

private:
    /// Renders one bounded level and recurses only through the provider's validated child tree.
    /// @param components Sibling components whose offsets are relative to `parent_bytes`.
    /// @param parent_bytes Exact containing bytes validated by the domain registry.
    /// @return Listing JSON entries with previews clipped to the display cap.
    [[nodiscard]] static JsonValue::Array render_components(
        std::span<const core::DynamicDataTypeComponent> components, std::span<const std::uint8_t> parent_bytes) {
        constexpr std::size_t maximum_preview_bytes{16U};
        JsonValue::Array result;
        result.reserve(components.size());
        for (const auto& component : components) {
            const auto component_bytes = parent_bytes.subspan(component.offset, component.length);
            const auto preview_size = std::min(component_bytes.size(), maximum_preview_bytes);
            auto preview = bytes_string(component_bytes.first(preview_size));
            if (preview_size < component_bytes.size())
                preview.append(" ...");
            auto children = render_components(component.children, component_bytes);
            result.emplace_back(JsonValue::Object{
                {"id", component.id},
                {"name", component.name},
                {"typeId", component.type_id},
                {"typeName", component.type_name},
                {"offset", static_cast<std::int64_t>(component.offset)},
                {"bytes", std::move(preview)},
                {"value", component.display_value},
                {"childrenTruncated", component.children_truncated},
                {"children", JsonValue{std::move(children)}},
            });
        }
        return result;
    }

    /// Formats bytes as lowercase hexadecimal without retaining or copying the source object.
    /// @param bytes Validated component bytes, which may be empty for zero-length tail components.
    /// @return Space-separated hexadecimal bytes.
    [[nodiscard]] static std::string bytes_string(std::span<const std::uint8_t> bytes) {
        static constexpr char digits[]{"0123456789abcdef"};
        std::string result;
        result.reserve(bytes.size() * 3U);
        for (const auto byte : bytes) {
            if (!result.empty())
                result.push_back(' ');
            result.push_back(digits[byte >> 4U]);
            result.push_back(digits[byte & 0x0fU]);
        }
        return result;
    }

    std::shared_ptr<const core::DynamicDataTypeRegistry> registry_;
};

} // namespace recode::runtime::rpc::service
