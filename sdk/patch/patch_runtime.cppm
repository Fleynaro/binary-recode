/// @file
/// Provides the public typed function, data, and trampoline helpers for generated patch code.
/// Callers may identify a target with an explicit address descriptor or pass a main-executable
/// RVA directly; both forms resolve through the same loader-aware address path and preserve ASLR.
export module recode.patch.runtime;

import recode.patch.hook_registry;
import recode.patch.target_address;
import std;

export namespace recode::patch {

/// Resolves a target descriptor and reports an actionable error if its module cannot be found.
/// @param target Executable or named-module RVA to resolve in the current process.
/// @return The mapped address corresponding to target.
/// @throws std::runtime_error When the target's executable or named module is unavailable.
[[nodiscard]] void* require_target_address(TargetAddress target) {
    // Returning null would let callers mistake an unresolved image RVA for a valid typed pointer.
    if (auto* address = resolve_target_address(target); address != nullptr)
        return address;
    const auto rva = std::format("0x{:x}", target.rva());
    // Keep the diagnostic specific because patch-load failures are surfaced to the debugger user.
    if (target.kind() == TargetAddressKind::main_executable)
        throw std::runtime_error{"ReCode Patch could not resolve main executable RVA " + rva};
    throw std::runtime_error{"ReCode Patch could not resolve a named-module target at RVA " + rva};
}

/// Returns a typed callable pointer resolved from an explicit target descriptor.
/// @tparam FunctionPointer Pointer-to-function type that matches the generated declaration.
/// @param target Executable or named-module RVA whose address should be resolved.
/// @return A callable pointer of type FunctionPointer.
/// @throws std::runtime_error When target cannot be resolved in the current process.
template <class FunctionPointer> [[nodiscard]] FunctionPointer function(TargetAddress target) {
    static_assert(std::is_pointer_v<FunctionPointer> && std::is_function_v<std::remove_pointer_t<FunctionPointer>>,
                  "function requires a pointer-to-function type");
    // Resolve through the shared descriptor helper so named modules and the main image use one error contract.
    return reinterpret_cast<FunctionPointer>(require_target_address(target));
}

/// Returns a typed callable pointer resolved relative to the current main executable.
/// @tparam FunctionPointer Pointer-to-function type that matches the generated declaration.
/// @param main_executable_rva RVA from the main image's mapped base, not its preferred virtual address.
/// @return A callable pointer of type FunctionPointer at main_executable_rva.
/// @throws std::runtime_error When the main executable or requested RVA cannot be resolved.
template <class FunctionPointer> [[nodiscard]] FunctionPointer function(std::uint64_t main_executable_rva) {
    return function<FunctionPointer>(TargetAddress::main_executable(main_executable_rva));
}

/// Returns a typed lvalue reference to data at an explicit executable or named-module target.
/// @tparam DataType Object type declared for the generated global.
/// @param target Executable or named-module RVA whose object should be referenced.
/// @return A mutable lvalue reference to the object at target.
/// @throws std::runtime_error When target cannot be resolved in the current process.
template <class DataType> [[nodiscard]] DataType& data(TargetAddress target) {
    static_assert(!std::is_function_v<DataType>, "data requires an object type");
    // The reference is intentionally an lvalue so generated assignments update target storage directly.
    return *reinterpret_cast<DataType*>(require_target_address(target));
}

/// Returns a typed lvalue reference to a generated global in the current main executable.
/// @tparam DataType Object type declared for the generated global.
/// @param main_executable_rva RVA from the main image's mapped base, not its preferred virtual address.
/// @return A mutable lvalue reference to the object at main_executable_rva.
/// @throws std::runtime_error When the main executable or requested RVA cannot be resolved.
template <class DataType> [[nodiscard]] DataType& data(std::uint64_t main_executable_rva) {
    return data<DataType>(TargetAddress::main_executable(main_executable_rva));
}

/// Returns the typed trampoline installed for an explicit hook target.
/// @tparam FunctionPointer Pointer-to-function type that matches the original generated declaration.
/// @param target Executable or named-module RVA whose installed trampoline is requested.
/// @return A callable pointer to the original function implementation.
/// @throws std::runtime_error When no original trampoline is registered for target.
template <class FunctionPointer> [[nodiscard]] FunctionPointer original(TargetAddress target) {
    static_assert(std::is_pointer_v<FunctionPointer> && std::is_function_v<std::remove_pointer_t<FunctionPointer>>,
                  "original requires a pointer-to-function type");
    auto* trampoline = original_trampoline(target);
    // A missing trampoline means the hook has not been installed, so exposing the target as original is unsafe.
    if (trampoline == nullptr)
        throw std::runtime_error{"ReCode Patch has no installed original trampoline for the requested target"};
    return reinterpret_cast<FunctionPointer>(trampoline);
}

} // namespace recode::patch
