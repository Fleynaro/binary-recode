// Module purpose: This module defines construction and parsing of addresses while preserving their address-space
// identity. Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling
// values to project lifecycle or native implementations.
export module recode.core.address_factory;

import std;
import recode.core.address;
import recode.core.address_space;
import recode.core.diagnostics;

export namespace recode::core {

/// Provides immutable lookup and parse/format rules for one project's spaces.
class AddressFactory final {
public:
    /// Constructs a factory from a stable descriptor set.
    /// @param descriptors Address-space descriptors used to configure the factory.
    explicit AddressFactory(std::vector<AddressSpaceDescriptor> descriptors = {})
        : descriptors_(std::move(descriptors)) {}

    /// Finds a descriptor by stable space name.
    /// @param name Name to resolve, look up, or assign.
    [[nodiscard]] std::optional<AddressSpaceDescriptor> descriptor(std::string_view name) const {
        const auto iterator =
            std::ranges::find_if(descriptors_, [&](const auto& value) { return value.id.name() == name; });
        return iterator == descriptors_.end() ? std::nullopt : std::optional{*iterator};
    }

    /// Parses a `space:hex-offset` address representation.
    /// @param text Text value to parse, encode, or attach to the diagnostic.
    [[nodiscard]] Result<Address> parse(std::string_view text) const {
        const auto separator = text.find(':');
        if (separator == std::string_view::npos || separator == 0 || separator + 1 >= text.size())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Address must use the space:offset form"));
        std::uint64_t offset{};
        auto number = text.substr(separator + 1);
        if (number.size() >= 2 && number[0] == '0' && (number[1] == 'x' || number[1] == 'X'))
            number.remove_prefix(2);
        if (number.empty())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument, "Address offset is not hexadecimal"));
        const auto* first = number.data();
        const auto* last = first + number.size();
        const auto [end, error] = std::from_chars(first, last, offset, 16);
        if (error != std::errc{} || end != last)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument, "Address offset is not hexadecimal"));
        if (!descriptor(text.substr(0, separator)))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument, "Unknown address space"));
        return Address{AddressSpaceId{std::string(text.substr(0, separator))}, offset};
    }

    /// Returns all descriptors in their stable construction order.
    [[nodiscard]] const std::vector<AddressSpaceDescriptor>& descriptors() const noexcept {
        return descriptors_;
    }

private:
    /// Address-space descriptors used to validate and construct named addresses.
    std::vector<AddressSpaceDescriptor> descriptors_;
};

} // namespace recode::core
