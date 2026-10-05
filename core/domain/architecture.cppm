// Module purpose: This module defines processor and language metadata required to interpret decoded machine data.
// Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to
// project lifecycle or native implementations.
export module recode.core.architecture;

import std;
import recode.core.address_space;
import recode.core.identifiers;
import recode.core.storage_location;

export namespace recode::core {

/// Names one language/compiler/architecture resource set.
struct ArchitectureDescription {
    /// Processor language identity used to select decoding rules.
    std::string language_id;
    /// Compiler specification identity used to select ABI rules.
    std::string compiler_spec_id;
    /// Stable processor architecture identifier, including its language variant.
    std::string architecture_id;
    /// Whether the processor uses big-endian byte order.
    bool big_endian{};
    /// Pointer width for this architecture, in bytes.
    std::uint32_t pointer_size{8};
    /// Named address spaces available to this processor architecture.
    std::vector<AddressSpaceDescriptor> spaces;
    /// Register values captured from the selected thread.
    std::vector<RegisterDescriptor> registers;
    /// Address space used for instruction addresses.
    AddressSpaceId code_space{"ram"};
    /// Default address space used for data references.
    AddressSpaceId data_space{"ram"};
    /// Required alignment of instruction addresses, in bytes.
    std::uint32_t instruction_alignment{1};
    /// Calling-convention names available for this architecture.
    std::vector<std::string> calling_conventions;
    /// Named processor features enabled for this architecture.
    std::vector<std::string> feature_flags;

    /// Reports whether this canonical architecture declares a named address space.
    /// @param name Name to resolve, look up, or assign.
    [[nodiscard]] bool has_space(std::string_view name) const noexcept {
        return std::ranges::any_of(spaces, [&](const auto& space) { return space.id.name() == name; });
    }
};

/// Identifies a language resource independently of native SLA objects.
using LanguageId = StrongIdentifier<struct LanguageIdTag>;
/// Identifies a compiler specification resource.
using CompilerSpecId = StrongIdentifier<struct CompilerSpecIdTag>;
/// Identifies an architecture family.
using ArchitectureId = StrongIdentifier<struct ArchitectureIdTag>;

} // namespace recode::core
