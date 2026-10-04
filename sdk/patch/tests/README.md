# Patch SDK Tests

This directory contains Windows SDK unit and runtime-hook integration tests. The unit target covers RVA resolution, typed function/data access, mismatched recovered call prototypes, lazy global proxy reads/writes and compound operators, static hook descriptor registration, duplicate target handling, original trampoline lookup, and unresolved targets. The runtime target installs a real MinHook hook, calls its original trampoline, checks idempotent initialization, and verifies that shutdown restores the original target.

- [`CMakeLists.txt`](CMakeLists.txt) registers the SDK GoogleTest targets.
- [`patch_sdk_tests.cppm`](patch_sdk_tests.cppm) covers address/value APIs and registry validation.
- [`patch_sdk_runtime_tests.cppm`](patch_sdk_runtime_tests.cppm) covers a real hook/trampoline/unhook cycle.
- Parent component: [`../README.md`](../README.md).
- SDK module sources: [`../target_address.cppm`](../target_address.cppm), [`../hook_registration.cppm`](../hook_registration.cppm), [`../hook_registry.cppm`](../hook_registry.cppm), and [`../patch_runtime.cppm`](../patch_runtime.cppm).
- Root build/test registration: [`../../../CMakeLists.txt`](../../../CMakeLists.txt).

## Snapshot Reference Routing Coverage

The existing patch_sdk_tests.cppm target now verifies direct function-reference mock dispatch, arena-backed data_reference access, native function-pointer escape rejection, original-trampoline rejection, and fail-closed behavior when a worker thread has no propagated test context. The same file retains runtime-mode tests proving the legacy RVA resolver still serves ordinary injected-code references outside a scoped test.
