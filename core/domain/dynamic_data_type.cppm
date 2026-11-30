// Module purpose: This module defines bounded, address-specific datatype layouts produced from memory bytes.
// Providers model Ghidra-style dynamic datatypes while keeping their parsing rules independent from RPC and storage.
export module recode.core.dynamic_data_type;

import std;

export namespace recode::core {

/// Maximum byte sample any registered dynamic datatype provider may request for one object.
inline constexpr std::size_t maximum_dynamic_data_type_read_size{64U * 1024U};
/// Maximum component nodes accepted from one dynamic datatype resolution.
inline constexpr std::size_t maximum_dynamic_data_type_component_nodes{512U};
/// Maximum nesting depth in a resolved dynamic component tree.
inline constexpr std::size_t maximum_dynamic_data_type_component_depth{16U};

/// One memory-derived component within a dynamic datatype instance.
/// Child offsets are relative to this component, matching ordinary composite fields.
struct DynamicDataTypeComponent final {
    /// Stable identity within the canonical datatype instance.
    std::string id;
    /// User-visible field or array-element name.
    std::string name;
    /// Referenced canonical type identity, or a stable runtime-only component type identity.
    std::string type_id;
    /// Provider display name for the referenced type.
    std::string type_name;
    /// Byte offset from the containing component's first byte.
    std::uint32_t offset{};
    /// Byte extent, including zero for valid zero-length dynamic components.
    std::uint32_t length{};
    /// Least-significant-bit offset within the component's storage unit.
    std::uint32_t bit_offset{};
    /// Number of bits represented by this component; zero means an ordinary field.
    std::uint32_t bit_size{};
    /// Optional source or provider comment.
    std::string comment;
    /// Optional provider-rendered value, used for bit fields and semantic enum names.
    std::string display_value;
    /// Ordered nested components generated for this exact instance.
    std::vector<DynamicDataTypeComponent> children;
    /// True when a provider intentionally omitted nested components due to the caller's node budget.
    bool children_truncated{};
};

/// Complete per-instance component layout returned by a dynamic datatype provider.
struct DynamicDataTypeLayout final {
    /// Listing display name for this resolved instance; empty uses the canonical descriptor name.
    std::string display_name;
    /// Exact byte length occupied by the generated component list.
    std::uint32_t byte_length{};
    /// Natural alignment of a reusable static representation, when one exists.
    std::uint32_t alignment{1U};
    /// Ordered components returned by the datatype's `get_all_components` implementation.
    std::vector<DynamicDataTypeComponent> components;
    /// True when the provider omitted direct components to respect the caller's node budget.
    bool components_truncated{};
};

/// Address and resource context for resolving one dynamic datatype instance.
struct DynamicDataTypeContext final {
    /// Canonical identity of the data object or descriptor being resolved.
    std::string_view data_type_id;
    /// Address offset within the source address space; providers use this for address-sensitive alignment.
    std::uint64_t address_offset{};
    /// Architecture identifier supplied by the active project.
    std::string_view architecture;
    /// Source byte order used by the imported image.
    bool big_endian{};
    /// Maximum total component nodes the provider may return for this instance.
    std::size_t maximum_component_nodes{128U};
    /// Optional bounded reader for Ghidra providers whose component layout depends on referenced program memory.
    /// The caller must enforce `maximum_dynamic_data_type_read_size` for every request; the callback is scoped to
    /// one resolution and must not be retained by a provider.
    std::function<std::expected<std::optional<std::vector<std::uint8_t>>, std::string>(std::uint64_t,
                                                                                        std::size_t)> memory_reader;
};

/// Ghidra-style dynamic datatype: components and length are generated from one bounded memory sample.
class DynamicDataType {
public:
    /// Releases the immutable provider object when its registry is destroyed.
    virtual ~DynamicDataType() = default;

    /// Returns the stable provider identity persisted on an imported datatype descriptor.
    /// @return Source implementation identity used for registry lookup; the returned view remains provider-owned.
    [[nodiscard]] virtual std::string_view provider_id() const noexcept = 0;
    /// Returns the largest bounded memory sample needed to resolve one instance.
    /// @return Required byte count, in the range from one byte through the domain cap.
    [[nodiscard]] virtual std::size_t maximum_read_size() const noexcept = 0;
    /// Resolves the immediate components for this exact memory instance.
    /// @param context Address, architecture, bounded memory-reader, and response-budget data for the selected instance.
    /// @param bytes Bounded source bytes whose size does not exceed `maximum_read_size()`.
    /// @return A candidate layout, or an error when the sample is incomplete or invalid.
    /// Child offsets are relative to their parent component; the layout size covers the parsed instance.
    [[nodiscard]] virtual std::expected<DynamicDataTypeLayout, std::string> get_all_components(
        const DynamicDataTypeContext& context, std::span<const std::uint8_t> bytes) const = 0;
};

/// Validates a provider layout against its sample and component budget.
[[nodiscard]] inline std::optional<std::string> validate_dynamic_data_type_layout(
    const DynamicDataTypeLayout& layout, std::size_t sample_size, std::size_t maximum_nodes);

/// Small immutable-after-setup provider catalog shared by migration and Listing.
class DynamicDataTypeRegistry final {
public:
    /// Registers a provider during composition and transfers shared ownership into the immutable-after-setup catalog.
    /// @param type Provider object with a stable unique ID and an in-domain sample limit.
    /// @return Success, or a diagnostic for null providers, invalid limits, or duplicate IDs.
    [[nodiscard]] std::expected<void, std::string> register_type(std::shared_ptr<const DynamicDataType> type) {
        if (!type)
            return std::unexpected("A dynamic datatype provider cannot be null");
        const std::string provider_id{type->provider_id()};
        if (provider_id.empty())
            return std::unexpected("A dynamic datatype provider must have a stable ID");
        if (type->maximum_read_size() == 0U || type->maximum_read_size() > maximum_dynamic_data_type_read_size)
            return std::unexpected("A dynamic datatype provider requested an invalid byte-read limit");
        if (!providers_.emplace(provider_id, std::move(type)).second)
            return std::unexpected("A dynamic datatype provider ID is already registered: " +
                                   provider_id);
        return {};
    }

    /// Finds a registered provider without allocating or mutating the registry.
    /// @param provider_id Stable source implementation identity to look up.
    /// @return A borrowed provider pointer valid while this registry remains alive, or null when absent.
    [[nodiscard]] const DynamicDataType* find(std::string_view provider_id) const noexcept {
        const auto found = providers_.find(provider_id);
        return found == providers_.end() ? nullptr : found->second.get();
    }

    /// Resolves one provider and validates its candidate tree before it can cross the domain boundary.
    /// @param provider_id Stable source implementation identity selected from the imported descriptor.
    /// @param context Instance address and bounded component budget supplied by the caller.
    /// @param bytes Memory sample bounded by the selected provider's declared maximum.
    /// @return A validated instance layout, or a diagnostic for lookup, parse, or bounds failures.
    [[nodiscard]] std::expected<DynamicDataTypeLayout, std::string> get_all_components(
        std::string_view provider_id, const DynamicDataTypeContext& context,
        std::span<const std::uint8_t> bytes) const {
        const auto* provider = find(provider_id);
        if (provider == nullptr)
            return std::unexpected("No dynamic datatype provider is registered for: " + std::string{provider_id});
        if (context.maximum_component_nodes == 0U ||
            context.maximum_component_nodes > maximum_dynamic_data_type_component_nodes)
            return std::unexpected("The dynamic datatype component budget is outside the supported range");
        if (bytes.size() > provider->maximum_read_size())
            return std::unexpected("The dynamic datatype byte sample exceeds the provider's declared limit");
        auto layout = provider->get_all_components(context, bytes);
        if (!layout)
            return std::unexpected(layout.error());
        if (const auto error = validate_dynamic_data_type_layout(*layout, bytes.size(),
                                                                 context.maximum_component_nodes))
            return std::unexpected(*error);
        return std::move(*layout);
    }

private:
    /// Providers are few, immutable after startup, and keyed by stable string identities.
    std::map<std::string, std::shared_ptr<const DynamicDataType>, std::less<>> providers_;
};

/// Counts a component tree while stopping as soon as either explicit budget is exceeded.
/// @param components Root components whose descendants are included in the count.
/// @param maximum_nodes Maximum total number of nodes that may be visited.
/// @param maximum_depth Maximum root-to-leaf depth, defaulting to the domain invariant.
/// @return Total nodes when within budget, or no value when either bound is exceeded.
[[nodiscard]] inline std::optional<std::size_t> dynamic_data_type_component_count(
    std::span<const DynamicDataTypeComponent> components, std::size_t maximum_nodes,
    std::size_t maximum_depth = maximum_dynamic_data_type_component_depth) {
    std::size_t count{};
    const auto visit = [&](const auto& self, std::span<const DynamicDataTypeComponent> siblings,
                           std::size_t depth) -> bool {
        if (depth > maximum_depth)
            return false;
        for (const auto& component : siblings) {
            if (++count > maximum_nodes || !self(self, component.children, depth + 1U))
                return false;
        }
        return true;
    };
    if (!visit(visit, components, 1U))
        return std::nullopt;
    return count;
}

/// Validates a provider layout against the exact sample and bounded tree contract.
/// @param layout Candidate component tree returned by a dynamic datatype implementation.
/// @param sample_size Number of bytes available to the provider for this instance.
/// @param maximum_nodes Maximum response tree size supplied by the caller.
/// @return A diagnostic when the layout violates extent, identity, bit-range, depth, or size constraints.
[[nodiscard]] inline std::optional<std::string> validate_dynamic_data_type_layout(
    const DynamicDataTypeLayout& layout, std::size_t sample_size, std::size_t maximum_nodes) {
    if (layout.display_name.empty())
        return "A dynamic datatype layout must have a display name";
    if (layout.byte_length == 0U || layout.byte_length > sample_size)
        return "A dynamic datatype layout must fit inside its bounded memory sample";
    if (!std::has_single_bit(layout.alignment))
        return "A dynamic datatype layout alignment must be a power of two";
    if (!dynamic_data_type_component_count(layout.components, maximum_nodes))
        return "A dynamic datatype component tree exceeded its node or depth budget";

    std::set<std::string, std::less<>> identities;
    const auto validate_components = [&](const auto& self,
                                         std::span<const DynamicDataTypeComponent> components,
                                         std::size_t parent_size) -> std::optional<std::string> {
        for (const auto& component : components) {
            if (component.id.empty() || !identities.emplace(component.id).second)
                return "Dynamic datatype component identities must be nonempty and unique";
            if (component.name.empty() || component.type_id.empty() || component.type_name.empty())
                return "Dynamic datatype components must have a name and type identity";
            if (component.offset > parent_size || component.length > parent_size - component.offset)
                return "A dynamic datatype component extends beyond its containing instance";
            if (component.bit_size != 0U &&
                static_cast<std::uint64_t>(component.bit_offset) + component.bit_size >
                    static_cast<std::uint64_t>(component.length) * 8U)
                return "A dynamic datatype bit field exceeds its storage component";
            if (component.bit_size == 0U && component.bit_offset != 0U)
                return "A regular dynamic datatype component cannot have a bit offset";
            if (const auto error = self(self, component.children, component.length))
                return error;
        }
        return std::nullopt;
    };
    return validate_components(validate_components, layout.components, layout.byte_length);
}

} // namespace recode::core
