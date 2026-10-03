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

## Limitations

Generated function copies use a deliberately narrow lexical transformation. It maps current `FUN_<hex VA>` and `DAT_<hex VA>` identifiers and renamed function symbols whose address-backed headers are included by that function source, skips comments, string/character literals and preprocessor lines, and reports ambiguous included names or unsupported address relationships rather than guessing. The first version does not discover renamed globals, rewrite arbitrary indirect calls, or resolve symbols outside the analyzed main image. The call alias relies on the target's x64 platform ABI when recovered argument counts differ; custom calling conventions with different register rules remain outside this Windows x64 workflow. The frontend supplies the PE's actual preferred image base for VA-to-RVA conversion.
