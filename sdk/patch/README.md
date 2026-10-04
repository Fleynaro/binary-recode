# ReCode Patch SDK

The ReCode Patch SDK is a small C++23 runtime for user-authored Windows patch DLLs. It is a sibling of the backend implementation and is not linked into `recode-backend`. Patch DLLs use ordinary CMake and MSVC today; their source and address model avoid DbgEng, backend RPC, and preferred-image virtual addresses.

## Navigation

- [`target_address.cppm`](target_address.cppm) defines executable-RVA and named-module-RVA targets and resolves them in the current process.
- [`hook_descriptor.cppm`](hook_descriptor.cppm) defines the type-erased hook descriptor shared by registration and installation.
- [`hook_registration.cppm`](hook_registration.cppm) provides static descriptor registration without requiring hook functions to be exported.
- [`hook_registry.cppm`](hook_registry.cppm) owns duplicate checks, MinHook installation, original trampolines, rollback, and uninstallation.
- [`patch_runtime.cppm`](patch_runtime.cppm) exposes typed function/data/original helpers and stable initializer status values.
- [`patch.cppm`](patch.cppm) is the public module aggregate imported by generated patch sources.
- [`patch_entry.cpp`](patch_entry.cpp) defines the single C ABI `ReCodePatchInitialize` entry point. No hook installation runs in `DllMain`.
- [`include/`](include/README.md) contains the small macro header included by generated C++ source.
- [`tests/`](tests/README.md) contains SDK unit tests and the runtime injection fixture support.
- [`CMakeLists.txt`](CMakeLists.txt) builds the SDK independently and discovers MinHook through vcpkg.
- [`runtime_patch_project.cmake.in`](runtime_patch_project.cmake.in) is copied as `recode/build/CMakeLists.txt` by the VS Code Edit Function command.
- [`runtime_patch_test_targets.cmake`](runtime_patch_test_targets.cmake) adds an opt-in standalone GoogleTest executable that compiles editable functions without linking the DLL entry point; its Release-profile executable keeps MSVC source symbols and adjacent PDBs for `cppvsdbg` source breakpoints.
- [`VERSION`](VERSION) identifies the managed SDK baseline used to upgrade generated projects safely.
- Generated runtime-patch projects compile replacement sources with MSVC PDB line data and write `ReCodePatch.pdb` beside the injected DLL, allowing the live DbgEng adapter to resolve source breakpoints and frame symbols.

## Hook registration

Generated patches use `RECODE_REGISTER_HOOK_OFFSET(FunctionName, rva)` immediately before the function definition. Named modules use `RECODE_REGISTER_HOOK_MODULE(FunctionName, L"module.exe", rva)`. Registration constructors only link static descriptors into an allocation-free list; they do not install hooks or call MinHook while the Windows loader lock is held.

`recode::patch::function<decltype(&FUN_...)>(target)` resolves a typed target address, and `recode::patch::data<decltype(DAT_...)>(target)` returns a typed lvalue reference. Runtime patch generation uses `function_reference<decltype(&callee)>(rva)` to create a constexpr callable alias before the edited function. Its call operator uses the argument list present in the edited expression while retaining the recovered return type, so stale or incomplete parameter lists do not prevent compilation. `data_reference<decltype(global)>(rva)` creates a lazy lvalue proxy before the function; reads, assignments, compound arithmetic/bitwise operators, increments, indexing, and pointer member access resolve the main-image RVA only when used. This avoids touching the process image from DLL static initialization while allowing the edited body to keep ordinary expressions such as `callee_()` and `global_ += 2`. The opt-in `original_reference<decltype(&replacement)>(rva)` stores the replacement RVA and resolves its MinHook trampoline only when called, so it is safe to declare before hook initialization and supports the actual call-site argument list. `original<decltype(&FUN_...)>(target)` remains available when a typed trampoline pointer is needed after initialization. The reference factories preserve ASLR by storing RVAs. Named-module callers can continue passing an explicit `TargetAddress` to the typed helpers.

The generated DLL exports only `ReCodePatchInitialize`. The loader calls it after the DLL load operation returns, outside `DllMain` and the Windows loader lock. It validates and installs descriptors as one transaction; any failed target resolution, duplicate, MinHook initialization, hook creation, or enable operation removes every hook installed by that transaction. `uninitialize_registered_hooks()` provides explicit in-process shutdown for a future safe unload workflow.

The first generated edit supports address-backed `FUN_<hex>` and `DAT_<hex>` identifiers from the analyzed main image, plus renamed functions whose canonical address-backed headers are directly included by the edited function source. Restricting renamed-function lookup to those includes prevents unrelated duplicate names elsewhere in a large generated tree from making Edit Function ambiguous. It preserves declarations from canonical generated headers, adds a trailing underscore to function/global references in the edited body, and hoists lazy aliases before the replacement definition. Every RVA is computed by subtracting the analyzed PE's actual preferred image base. The transformer skips comments, literals, and preprocessor lines. Unsupported identifiers and address underflow fail before the editable source is created. The first patch uses the generated function's own prototype and registers that replacement against the computed RVA.

Open a generated function source and choose **Edit Function** to create `functions/<FUN>/build/<FUN>.cpp` and `.h`. Repeating the command opens that copy without replacing it. The canonical source remains read-only. Edit any number of copies, then run **ReCode: Build Runtime Patch** or use the supplied `ReCode: Launch Project with Runtime Patch` / `ReCode: Attach with Runtime Patch` configurations. The generated Visual Studio x64 preset uses the installed MSVC toolchain and the static x64 vcpkg triplet, and emits `recode/build/bin/ReCodePatch.dll`; those debugger profiles load the DLL and call its initializer before returning control to the target.

## Standalone build

The generated project copies this SDK to `recode/sdk/patch`, discovers only `functions/*/build/*.cpp`, and links `minhook::minhook`. With CMake, Visual Studio 2026 C++23 modules, and vcpkg installed, run the same preset used by the VS Code task:

```powershell
Set-Location recode/build
cmake --workflow --preset recode-runtime-patch
```

The artifact is written to `recode/build/bin/ReCodePatch.dll`; CMake state remains under `.cmake`. The preset matches the static MSVC runtime to the `x64-windows-static` vcpkg triplet. `minhook` is a vcpkg dependency. The first implementation supports Windows x64 and MSVC; the core loader contract is platform-neutral so another debugger service can implement a later native-library loader.

## Snapshot test build

The generated project offers a separate `recode-runtime-patch-tests` workflow. It enables the `snapshot-tests` vcpkg feature (GoogleTest and `nlohmann-json`), builds only `ReCodePatchSnapshotTests`, and runs its registered CTest entry. The ordinary DLL preset does not enable that feature, so snapshot-test dependencies do not enter the injected DLL workflow. The shared [runtime_patch_test_targets.cmake](runtime_patch_test_targets.cmake) intentionally excludes `patch_entry.cpp` from the standalone test executable. Although the test preset uses the Release configuration to reuse its existing vcpkg setup, the executable itself is compiled without optimization with MSVC debug information and linked with a full PDB placed beside the executable; its compiler PDB is colocated there as well. This lets VS Code's `cppvsdbg` bind source breakpoints in generated `.cppm` tests without changing DLL build settings.

## Limitations

Generated function copies use a deliberately narrow lexical transformation. It maps current `FUN_<hex VA>` and `DAT_<hex VA>` identifiers and renamed function symbols whose address-backed headers are included by that function source, skips comments, string/character literals and preprocessor lines, and reports ambiguous included names or unsupported address relationships rather than guessing. The first version does not discover renamed globals, rewrite arbitrary indirect calls, or resolve symbols outside the analyzed main image. The call alias relies on the target's x64 platform ABI when recovered argument counts differ; custom calling conventions with different register rules remain outside this Windows x64 workflow. The frontend supplies the PE's actual preferred image base for VA-to-RVA conversion.

## Isolated Snapshot-Test Routing

snapshot_test_context.cppm defines the thread-scoped test dispatch contract and fail-closed guard used by generated snapshot tests. The same generated function_reference and data_reference aliases support injected runtime mode and snapshot-test mode. Outside a scoped snapshot context they retain the existing lazy RVA resolution. During a test, function calls dispatch through the current thread's SnapshotTestContext, and globals resolve to its arena backing storage. TargetAddress overloads preserve named-module identity as well as the existing main-executable RVA factory.

`snapshot_test_runtime.cppm` is built as the optional `ReCode::PatchTestRuntime` target. Its generated runner calls the compiled edited function pointer from the editable `build/<function>.cpp` source directly; it does not resolve or load the original executable. A separate `SnapshotFunctionIdentity` value carries only the original module basename and image-relative entry used to reject snapshots copied from another target. That identity is metadata, never a callable `TargetAddress`. Within the edited function, ordinary `function_reference` and `data_reference` values still use `TargetAddress` so the scoped test context can route recorded callees and globals into the isolated arena. The runtime reads one schema-v1 JSON invocation, reconstructs exact scalar bytes (including `float` and `double`), allocates bounded aligned objects, fixes nested pointer edges while preserving aliases and nulls, resolves module-global aliases, dispatches recorded mocks in order, and compares actual return/output values including normalized arena-pointer returns. If a signed or unsigned integer parameter is explicitly represented as an object reference by the p-code proof, the runtime supplies the arena address as integer bits so the generated editable signature remains unchanged. It never copies expected function outputs into the arena. The target is enabled by `RECODE_PATCH_BUILD_TEST_RUNTIME`, which defaults with the SDK test option; DLL-only generated builds keep this target and its `nlohmann-json` dependency disabled.

The runtime's schema vocabulary is intentionally broader than the current TTD writer. TTD extracts straight-line scalar accesses through pointer arguments, integer-typed address roots proven by fixed-offset p-code, nested pointer fields, direct module-global roots, and bounded affine array indexes derived from captured integer arguments. It can attach caller-observed bytes to a same-image mock boundary even when the target wrote those bytes earlier; a later target write takes precedence and is never repaired from the oracle. The extractor rejects arbitrary dynamic paths, dynamically indexed pointer tables, branches in memory targets, TLS, stack roots, recursive memory effects, and unmodeled callees rather than publishing a misleading hermetic record. The SDK tests cover nested pointer fixups, shared aliases, pointer returns, pointer mock effects, global resolution, p-code-proven integer address materialization, schema/prototype rejection, floating-point values, and deliberately incorrect return/output values.

ScopedSnapshotTestContext uses thread-local ownership and restores nested contexts in LIFO order. A synchronized process-wide scope count is only a fail-closed signal: a reference reached from an unbound worker thread must throw instead of falling through to the original executable. Native function-pointer conversion, direct target resolution, original_reference trampoline calls, and original() access are rejected while any snapshot test is active. Asynchronous code is unsupported unless the generated harness explicitly propagates a compatible context. Existing runtime fallback remains available after the scope ends.

The virtual dispatch interface is intentionally independent of backend core and trace formats. A generated test context supplies expected call matching, JSON loading, typed value reconstruction, and arena-backed global lookup; the test executable does not link the DLL patch entry point or install hooks.

- snapshot_test_context.cppm: scoped context, reference routing, and cross-thread fail-closed behavior.
- snapshot_test_runtime.cppm: schema-checked invocation loading, arena reconstruction, ordered mocks, output comparison, and deterministic JSON discovery; symbolic-link JSON entries are rejected so generated tests cannot follow snapshot files outside their owned directory.
- tests/patch_sdk_tests.cppm: runtime reference checks and isolated routing tests.
- tests/patch_sdk_runtime_tests.cppm: injected-hook regression coverage.
