export module recode.patch.runtime;

import recode.patch.hook_registry;
import recode.patch.target_address;
import std;

export namespace recode::patch {

/// Resolves a target address or throws a descriptive error that the debugged process can report as an exception.
[[nodiscard]] void* require_target_address(TargetAddress target) {
    if (auto* address = resolve_target_address(target); address != nullptr)
        return address;
    const auto rva = std::format("0x{:x}", target.rva());
    if (target.kind() == TargetAddressKind::main_executable)
        throw std::runtime_error{"ReCode Patch could not resolve main executable RVA " + rva};
    throw std::runtime_error{"ReCode Patch could not resolve a named-module target at RVA " + rva};
}

/// Returns a typed callable pointer resolved from an executable or named-module RVA.
template <class FunctionPointer> [[nodiscard]] FunctionPointer function(TargetAddress target) {
    static_assert(std::is_pointer_v<FunctionPointer> && std::is_function_v<std::remove_pointer_t<FunctionPointer>>,
                  "function requires a pointer-to-function type");
    return reinterpret_cast<FunctionPointer>(require_target_address(target));
}

/// Returns a typed lvalue reference to data at an executable or named-module RVA.
template <class DataType> [[nodiscard]] DataType& data(TargetAddress target) {
    static_assert(!std::is_function_v<DataType>, "data requires an object type");
    return *reinterpret_cast<DataType*>(require_target_address(target));
}

/// Returns the typed trampoline installed for the supplied hook target.
template <class FunctionPointer> [[nodiscard]] FunctionPointer original(TargetAddress target) {
    static_assert(std::is_pointer_v<FunctionPointer> && std::is_function_v<std::remove_pointer_t<FunctionPointer>>,
                  "original requires a pointer-to-function type");
    auto* trampoline = original_trampoline(target);
    if (trampoline == nullptr)
        throw std::runtime_error{"ReCode Patch has no installed original trampoline for the requested target"};
    return reinterpret_cast<FunctionPointer>(trampoline);
}

} // namespace recode::patch
