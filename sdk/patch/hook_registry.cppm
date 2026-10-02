module;
#ifdef _WIN32
#include <MinHook.h>
#endif

export module recode.patch.hook_registry;

import recode.patch.hook_descriptor;
import recode.patch.target_address;
import std;

export namespace recode::patch {

/// Reports stable results from the exported patch initializer and the SDK hook transaction.
enum class PatchInitializationStatus : std::int32_t {
    success = 1,
    already_initialized = 2,
    minhook_initialization_failed = 1001,
    target_not_resolved = 1002,
    duplicate_target = 1003,
    hook_creation_failed = 1004,
    hook_enable_failed = 1005,
    internal_failure = 1006,
};

namespace hook_registry_detail {

inline std::atomic<HookDescriptor*> registered_hooks{};
inline std::mutex initialization_mutex;
inline bool initialized{};
inline bool minhook_initialized_by_us{};

/// Removes every hook owned by the current patch module after a failed transaction or explicit shutdown.
void rollback_hooks() noexcept {
#ifdef _WIN32
    for (auto* descriptor = registered_hooks.load(std::memory_order_acquire); descriptor != nullptr;
         descriptor = descriptor->next) {
        if (descriptor->resolved_target == nullptr)
            continue;
        if (descriptor->enabled)
            static_cast<void>(MH_DisableHook(descriptor->resolved_target));
        if (descriptor->created)
            static_cast<void>(MH_RemoveHook(descriptor->resolved_target));
        descriptor->enabled = false;
        descriptor->created = false;
        descriptor->original_trampoline = nullptr;
        descriptor->resolved_target = nullptr;
    }
    if (minhook_initialized_by_us) {
        static_cast<void>(MH_Uninitialize());
        minhook_initialized_by_us = false;
    }
#endif
    initialized = false;
}

} // namespace hook_registry_detail

/// Links one descriptor into an allocation-free list used by static registration constructors.
void register_hook_descriptor(HookDescriptor* descriptor) noexcept {
    if (descriptor == nullptr)
        return;
    auto* head = hook_registry_detail::registered_hooks.load(std::memory_order_relaxed);
    do {
        descriptor->next = head;
    } while (!hook_registry_detail::registered_hooks.compare_exchange_weak(head, descriptor, std::memory_order_release,
                                                                           std::memory_order_relaxed));
}

/// Resolves every registration and detects repeated runtime addresses before MinHook is initialized.
[[nodiscard]] PatchInitializationStatus validate_registered_hook_targets() noexcept {
#ifndef _WIN32
    return PatchInitializationStatus::internal_failure;
#else
    auto* head = hook_registry_detail::registered_hooks.load(std::memory_order_acquire);
    for (auto* descriptor = head; descriptor != nullptr; descriptor = descriptor->next) {
        descriptor->resolved_target = resolve_target_address(descriptor->target);
        if (descriptor->resolved_target == nullptr)
            return PatchInitializationStatus::target_not_resolved;
        for (auto* previous = head; previous != descriptor; previous = previous->next)
            if (previous->resolved_target == descriptor->resolved_target)
                return PatchInitializationStatus::duplicate_target;
    }
    return PatchInitializationStatus::success;
#endif
}

/// Installs every registered hook as one transaction and rolls back on the first failure.
[[nodiscard]] PatchInitializationStatus initialize_registered_hooks() noexcept {
#ifndef _WIN32
    return PatchInitializationStatus::internal_failure;
#else
    const std::scoped_lock lock{hook_registry_detail::initialization_mutex};
    if (hook_registry_detail::initialized)
        return PatchInitializationStatus::already_initialized;
    const auto validation = validate_registered_hook_targets();
    if (validation != PatchInitializationStatus::success)
        return validation;
    const auto minhook_status = MH_Initialize();
    if (minhook_status == MH_OK) {
        hook_registry_detail::minhook_initialized_by_us = true;
    } else if (minhook_status != MH_ERROR_ALREADY_INITIALIZED) {
        return PatchInitializationStatus::minhook_initialization_failed;
    }

    for (auto* descriptor = hook_registry_detail::registered_hooks.load(std::memory_order_acquire);
         descriptor != nullptr; descriptor = descriptor->next) {
        if (MH_CreateHook(descriptor->resolved_target, reinterpret_cast<void*>(descriptor->replacement),
                          &descriptor->original_trampoline) != MH_OK) {
            hook_registry_detail::rollback_hooks();
            return PatchInitializationStatus::hook_creation_failed;
        }
        descriptor->created = true;
        if (MH_EnableHook(descriptor->resolved_target) != MH_OK) {
            hook_registry_detail::rollback_hooks();
            return PatchInitializationStatus::hook_enable_failed;
        }
        descriptor->enabled = true;
    }
    hook_registry_detail::initialized = true;
    return PatchInitializationStatus::success;
#endif
}

/// Returns the number of statically registered descriptors for diagnostics and deterministic unit checks.
[[nodiscard]] std::size_t registered_hook_count() noexcept {
    std::size_t count{};
    for (auto* descriptor = hook_registry_detail::registered_hooks.load(std::memory_order_acquire);
         descriptor != nullptr; descriptor = descriptor->next)
        ++count;
    return count;
}

/// Disables and removes SDK-owned hooks from a caller-controlled safe shutdown point.
void uninitialize_registered_hooks() noexcept {
    const std::scoped_lock lock{hook_registry_detail::initialization_mutex};
    if (hook_registry_detail::initialized)
        hook_registry_detail::rollback_hooks();
}

/// Finds the installed trampoline associated with one registered target descriptor.
[[nodiscard]] void* original_trampoline(TargetAddress target) noexcept {
    for (auto* descriptor = hook_registry_detail::registered_hooks.load(std::memory_order_acquire);
         descriptor != nullptr; descriptor = descriptor->next)
        if (descriptor->target == target && descriptor->enabled)
            return descriptor->original_trampoline;
    return nullptr;
}

} // namespace recode::patch
