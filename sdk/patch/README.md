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

## Hook registration

Generated patches use `RECODE_REGISTER_HOOK_OFFSET(FunctionName, rva)` immediately before the function definition. Named modules use `RECODE_REGISTER_HOOK_MODULE(FunctionName, L"module.exe", rva)`. Registration constructors only link static descriptors into an allocation-free list; they do not install hooks or call MinHook while the Windows loader lock is held.

`recode::patch::function<decltype(&FUN_...)>(target)` resolves a typed original target address, and `recode::patch::data<decltype(DAT_...)>(target)` returns a typed lvalue reference. Generated sources import the short helper names and pass only a main-executable RVA, so calls look like `function<decltype(&FUN_1400019F0)>(0x19f0ULL)()` and global reads or writes look like `data<decltype(DAT_140003000)>(0x3000ULL)`. These overloads create a main-executable address descriptor internally and resolve it against the mapped image base, preserving ASLR behavior. Named-module callers can continue passing an explicit `TargetAddress`. A replacement calls its trampoline with `recode::patch::original<decltype(&FUN_...)>(target)(arguments...)`.

The generated DLL exports only `ReCodePatchInitialize`. The loader calls it after the DLL load operation returns, outside `DllMain` and the Windows loader lock. It validates and installs descriptors as one transaction; any failed target resolution, duplicate, MinHook initialization, hook creation, or enable operation removes every hook installed by that transaction. `uninitialize_registered_hooks()` provides explicit in-process shutdown for a future safe unload workflow.

The first generated edit supports address-backed `FUN_<hex>` and `DAT_<hex>` identifiers from the analyzed main image. It preserves declarations from canonical generated headers, rewrites code identifiers to typed runtime wrappers, and computes every RVA by subtracting the analyzed PE's actual preferred image base. The transformer skips comments, literals, and preprocessor lines. Unsupported identifiers and address underflow fail before the editable source is created. The first patch uses the generated function's own prototype and registers that replacement against the computed RVA.

Open a generated function source and choose **Edit Function** to create `functions/<FUN>/build/<FUN>.cpp` and `.h`. Repeating the command opens that copy without replacing it. The canonical source remains read-only. Edit any number of copies, then run **ReCode: Build Runtime Patch** or use the supplied `ReCode: Launch Project with Runtime Patch` / `ReCode: Attach with Runtime Patch` configurations. The generated Visual Studio x64 preset uses the installed MSVC toolchain and the static x64 vcpkg triplet, and emits `recode/build/bin/ReCodePatch.dll`; those debugger profiles load the DLL and call its initializer before returning control to the target.

## Standalone build

The generated project copies this SDK to `recode/sdk/patch`, discovers only `functions/*/build/*.cpp`, and links `minhook::minhook`. With CMake, Visual Studio 2026 C++23 modules, and vcpkg installed, run the same preset used by the VS Code task:

```powershell
Set-Location recode/build
cmake --workflow --preset recode-runtime-patch
```

The artifact is written to `recode/build/bin/ReCodePatch.dll`; CMake state remains under `.cmake`. The preset matches the static MSVC runtime to the `x64-windows-static` vcpkg triplet. `minhook` is a vcpkg dependency. The first implementation supports Windows x64 and MSVC; the core loader contract is platform-neutral so another debugger service can implement a later native-library loader.

## Limitations

Generated function copies use a deliberately narrow lexical transformation. It maps current `FUN_<hex VA>` and `DAT_<hex VA>` identifiers, skips comments, string/character literals and preprocessor lines, and reports unsupported syntax rather than guessing. The first version does not rewrite indirect calls, compiler-specific constructs, or symbols outside the analyzed main image. The frontend supplies the PE's actual preferred image base for VA-to-RVA conversion.
