export module recode.patch.hook_registration;

import recode.patch.hook_descriptor;
import recode.patch.hook_registry;
import recode.patch.target_address;
import std;

export namespace recode::patch {

/// Registers a private replacement function without installing hooks during DLL static initialization.
class HookRegistration final {
public:
    /// Stores one target/replacement descriptor and links it into the allocation-free registry.
    template <class Function>
    HookRegistration(TargetAddress target, Function replacement) noexcept
        : descriptor_{target, reinterpret_cast<HookFunction>(replacement)} {
        register_hook_descriptor(&descriptor_);
    }

    /// Prevents copying one static hook descriptor and registering it twice.
    HookRegistration(const HookRegistration&) = delete;

    /// Prevents assigning one static hook descriptor into another registration.
    HookRegistration& operator=(const HookRegistration&) = delete;

private:
    HookDescriptor descriptor_;
};

} // namespace recode::patch
