#pragma once

#define RECODE_PATCH_DETAIL_JOIN_INNER(left, right) left##right
#define RECODE_PATCH_DETAIL_JOIN(left, right) RECODE_PATCH_DETAIL_JOIN_INNER(left, right)

/// Registers one replacement function against an RVA in the target's main executable.
#define RECODE_REGISTER_HOOK_OFFSET(function_name, rva_value)                                                          \
    namespace {                                                                                                        \
    const ::recode::patch::HookRegistration RECODE_PATCH_DETAIL_JOIN(recode_patch_hook_, __COUNTER__){                 \
        ::recode::patch::TargetAddress::main_executable(static_cast<std::uint64_t>(rva_value)), &function_name};       \
    }

/// Registers one replacement function against an RVA in a named target module.
#define RECODE_REGISTER_HOOK_MODULE(function_name, module_name, rva_value)                                             \
    namespace {                                                                                                        \
    const ::recode::patch::HookRegistration RECODE_PATCH_DETAIL_JOIN(recode_patch_hook_, __COUNTER__){                 \
        ::recode::patch::TargetAddress::named_module(module_name, static_cast<std::uint64_t>(rva_value)),              \
        &function_name};                                                                                               \
    }
