module;
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.patch.target_address;

import std;

export namespace recode::patch {

/// Selects the module-relative base used to resolve a target address in the current process.
enum class TargetAddressKind : std::uint8_t { main_executable, named_module };

/// Represents a target address as an RVA instead of an ASLR-sensitive preferred-image address.
class TargetAddress final {
public:
    /// Creates an address relative to the current process's main executable.
    [[nodiscard]] static constexpr TargetAddress main_executable(std::uint64_t rva) noexcept {
        return TargetAddress{TargetAddressKind::main_executable, {}, rva};
    }

    /// Creates an address relative to a loaded module whose name storage outlives this value.
    [[nodiscard]] static constexpr TargetAddress named_module(std::wstring_view module_name,
                                                              std::uint64_t rva) noexcept {
        return TargetAddress{TargetAddressKind::named_module, module_name, rva};
    }

    /// Returns the address kind.
    [[nodiscard]] constexpr TargetAddressKind kind() const noexcept {
        return kind_;
    }

    /// Returns the module-relative offset.
    [[nodiscard]] constexpr std::uint64_t rva() const noexcept {
        return rva_;
    }

    /// Returns the module name, or an empty view for the main executable.
    [[nodiscard]] constexpr std::wstring_view module_name() const noexcept {
        return module_name_;
    }

    /// Compares module-relative addresses by kind, module name, and RVA.
    friend constexpr bool operator==(const TargetAddress&, const TargetAddress&) noexcept = default;

private:
    /// Stores a compact module identity that remains safe in static hook descriptors.
    constexpr TargetAddress(TargetAddressKind kind, std::wstring_view module_name, std::uint64_t rva) noexcept
        : kind_(kind), module_name_(module_name), rva_(rva) {}

    TargetAddressKind kind_;
    std::wstring_view module_name_;
    std::uint64_t rva_;
};

/// Resolves an executable or loaded-module RVA without exposing a platform handle in the public API.
[[nodiscard]] void* resolve_target_address(TargetAddress target) noexcept {
#ifdef _WIN32
    HMODULE module{};
    if (target.kind() == TargetAddressKind::main_executable) {
        module = GetModuleHandleW(nullptr);
    } else {
        if (target.module_name().empty())
            return nullptr;
        const std::wstring module_name{target.module_name()};
        module = GetModuleHandleW(module_name.c_str());
    }
    if (module == nullptr)
        return nullptr;
    const auto base = reinterpret_cast<std::uintptr_t>(module);
    if (target.rva() > (std::numeric_limits<std::uintptr_t>::max)() - base)
        return nullptr;
    return reinterpret_cast<void*>(base + static_cast<std::uintptr_t>(target.rva()));
#else
    static_cast<void>(target);
    return nullptr;
#endif
}

} // namespace recode::patch
