export module recode.patch.hook_descriptor;

import recode.patch.target_address;
import std;

export namespace recode::patch {

using HookFunction = void (*)();

/// Holds one registered replacement, its resolved target, MinHook trampoline, and transaction state.
struct HookDescriptor final {
    TargetAddress target;
    HookFunction replacement{};
    void* resolved_target{};
    void* original_trampoline{};
    HookDescriptor* next{};
    bool enabled{};
    bool created{};
};

} // namespace recode::patch
