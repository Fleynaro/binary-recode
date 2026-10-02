Implement the complete Runtime Patch feature for ReCode.

This is a large cross-cutting task. Do not start coding immediately.

FIRST PHASE — RESEARCH AND PLAN
===============================

Before changing anything:

1. Read the repository architecture and relevant README files carefully.
2. Inspect the current implementation of:
   - core/contracts
   - core/domain debugger/process abstractions
   - services/debugger/win_dbg_eng
   - runtime/rpc debugger/session APIs
   - generated source support and source maps
   - VS Code CodeLens implementation
   - .vscode/settings.json read-only policy
   - .vscode/tasks.json
   - .vscode/launch.json
   - current generated `recode/functions`, `recode/types`, and build/project layout
3. Inspect how the backend and the separate VS Code frontend currently communicate.
4. Inspect the current generated function `.cpp` / `.h` format instead of assuming it.
5. Inspect existing testing conventions, fixtures, RPC test helpers, and `rpc-agent.bat`.

Then write a detailed implementation plan before touching production code.

The plan must:
- list every backend, SDK, generated-project, RPC, and frontend component that must change;
- define the public contracts/API first;
- describe DLL injection for both debugger launch and debugger attach;
- describe the editable-function transformation;
- describe the patch DLL build pipeline;
- describe initialization and hook registration;
- describe all tests;
- identify portability boundaries for future Linux support;
- identify dangerous Windows loader-lock / DllMain issues;
- identify failure and rollback behavior.

Critically review your own plan after writing it.
Look for unnecessary coupling, Windows-specific leakage into core, race conditions,
unsafe loader behavior, ABI problems, and generated-source edge cases.
Revise the plan if needed.

Only after the plan is solid, implement the entire task.

WORKTREE REQUIREMENT
====================

Do all work in a dedicated git worktree.

Do not modify the main working tree.

The VS Code frontend is a separate project/repository in the current architecture.
If backend and frontend are separate git repositories, create/use dedicated worktrees
for every repository that must be modified.

Do not leave required frontend changes in the main checkout.

GOAL
====

A reverser must be able to:

1. Open a decompiled ReCode function.
2. Click an idempotent CodeLens action such as:

       Edit Function

3. ReCode creates an editable patch copy of that function.
4. The editable copy uses a small ReCode Patch SDK and can refer to original target
   functions/data through runtime wrappers.
5. The editable function is registered as a runtime hook for its original function.
6. The user can freely edit multiple functions.
7. A normal CMake build produces a standard Windows DLL using MSVC for now.
8. The DLL is injected into the debugged target process.
9. The patch DLL installs its hooks and replaces the selected original functions.
10. Launching through the VS Code ReCode debugger can optionally build/load/apply the patch automatically.

The patch DLL must remain conceptually independent from the ReCode backend.

The user should not be forced to use LLVM, Clang, a special compiler, or a ReCode-specific
compiler pipeline.

The ReCode Patch SDK should be usable from an ordinary native project built with any
reasonable compatible C/C++ toolchain/build system in the future.

PART 1 — PORTABLE RUNTIME LIBRARY-INJECTION CONTRACT
=====================================================

Introduce a small OS-independent and architecture-independent contract under
`core/contracts` for loading a native runtime library into a debugged process.

Choose a clean name after studying existing naming conventions, for example something
conceptually similar to:

    IRuntimeLibraryLoader
    IProcessLibraryInjector
    ILibraryInjectionService

Do not blindly use those names if the repository has a better convention.

The core contract must NOT expose:
- HANDLE
- HMODULE
- DWORD
- Win32-specific structures
- DbgEng interfaces
- LoadLibrary
- Windows calling conventions

The request/result should use portable ReCode values.

It should support at least:
- target process/session identity;
- path to the native library;
- initialization policy;
- optional well-known initializer symbol when explicit initialization is required;
- structured success/failure information.

Design initialization generically enough that a future Linux implementation can map it
to dlopen/dlsym or an equivalent mechanism.

Implement the Windows version in:

    services/debugger/win_dbg_eng

The win_dbg_eng implementation may internally use DbgEng and/or Win32 process APIs,
but Windows details must remain entirely behind the service boundary.

Support BOTH:

A. launching a process under the debugger and loading the patch library at the correct
   initialization point;

B. attaching to an already-running process and loading the patch library into it.

Do not assume that system DLLs have identical virtual addresses in the debugger and
target process.

Do not hardcode kernel32 addresses.

Resolve the remote loading mechanism robustly.

Handle:
- ASLR;
- Unicode DLL paths;
- missing DLL;
- architecture mismatch;
- inaccessible process;
- duplicate load request;
- failed initialization;
- process termination during injection;
- debugger detach;
- timeout/error propagation.

If possible, make repeated injection requests idempotent or at least detect/report
that the same DLL is already loaded.

PART 2 — RECODE PATCH SDK FOR USER DLLs
=======================================

Create a separate native C++23 component intended for USER PATCH DLLs, not for the
ReCode backend itself.

Choose the final directory after inspecting the repository architecture.

A likely location is something conceptually like:

    sdk/patch/

or another clearly user-facing SDK location.

Do NOT place it under core/services/runtime if that would imply the backend depends on it.

Call it something clear such as:

    ReCode Patch SDK

The public layer must be small and understandable.

It should provide at minimum:

1. Original function resolver/wrapper, conceptually:

       FUN(...)

2. Original data resolver/wrapper, conceptually:

       DAT(...)

3. A convenient hook-registration API/macros.

4. Runtime target address abstraction.

Target addresses must support at least:

    main executable RVA/offset

and:

    named module + RVA

For example, equivalent concepts to:

    main_exe + 0x123456

and:

    "GTA5.exe" + 0x123456

Do NOT store raw preferred-image virtual addresses when an RVA/module-relative form is
more robust under ASLR.

Design a pleasant API.

The desired source ergonomics are approximately:

    RECODE_HOOK_OFFSET(...)
    void some_function(...)
    {
        ...
    }

or another similarly concise syntax.

However, do not implement a fake annotation that cannot actually register the function.

If standard C++ preprocessing cannot robustly support the exact decorator-like syntax,
choose the closest clean and reliable syntax, document the reason, and keep the markup
adjacent to the function.

Hook functions must NOT need to be exported merely to be discovered.

Prefer static registration / descriptors inside the patch DLL.

A reasonable conceptual model is:

    HookDescriptor {
        target;
        replacement_function;
        original_trampoline_storage;
    }

and automatic registration of descriptors before patch initialization.

Use MinHook for Windows hook installation unless repository research finds a strong
technical reason not to.

Keep MinHook and patch-specific hooking code out of the ReCode backend.

The user DLL should own its own hooking runtime.

Also provide a clean way for a replacement function to call the original/trampoline.
For example, an API conceptually similar to:

    recode::original<&some_function>()(...)

or an equally clean design.

Do not require every hook to manually maintain raw `void* original` globals unless that
is genuinely the cleanest implementation.

FUN / DAT
---------

The wrappers must resolve addresses at runtime with ASLR support.

They should support current generated decompiler output as naturally as possible.

FUN should produce a correctly typed callable based on the prototype information already
present in generated headers where practical.

DAT should provide typed access to the original target process memory, ideally with
normal C++ lvalue-like behavior where safe.

Do not introduce unnecessary RPC calls from the patch DLL.
Once inside the process, address resolution should normally be local.

DLL INITIALIZATION
------------------

The preferred UX is:

    loader loads DLL
    DLL initializes itself
    DLL installs its registered hooks

Try to keep initialization as automatic as safely possible.

However:

DO NOT perform complex hook installation while holding the Windows loader lock merely
for cosmetic simplicity.

Study the real DllMain restrictions.

A minimal DllMain that schedules/delegates initialization after loader initialization
is acceptable if it is reliable.

If safe self-initialization cannot be made robust, expose exactly one well-known patch
initializer entry point, for example conceptually:

    ReCodePatchInitialize

and make the library loader from Part 1 call it after loading.

This initializer is allowed to be exported.

Hook functions themselves must not require exports.

Correctness and reliability are more important than avoiding one initializer export.

Also design clean shutdown/unhook infrastructure internally, even if the initial UI does
not yet expose hot unload/reload.

PART 3 — EDITABLE FUNCTION CODELENS
===================================

The currently generated decompiled source is intentionally read-only.

Keep it read-only.

Add an idempotent CodeLens action at the function header, near the existing actions shown
in the current editor UI:

    Edit Function

Use existing CodeLens architecture and styling.

When clicked:

1. Determine the generated function directory, for example:

       recode/functions/FUN_xxx/

2. Create an editable build/patch subdirectory for that function.

Use a consistent layout, for example:

       recode/functions/FUN_xxx/build/

containing editable equivalents of the current:

       FUN_xxx.cpp
       FUN_xxx.h

Use the actual project layout after inspection.

3. Do not overwrite existing edits.

The command MUST be idempotent.

If the editable copy already exists:
- simply open/navigate to the editable copy;
- never regenerate it over user changes.

4. The editable copy must NOT be covered by the current read-only VS Code file policy.

Update `.vscode/settings.json` generation/policy accordingly without making canonical
decompiler output writable.

5. Add the ReCode Patch SDK include(s).

6. Add hook registration for the edited function, targeting the original function RVA.

7. Transform references to original decompiled functions and data into FUN/DAT-style
runtime references so the patch DLL links independently from the original binary.

IMPORTANT:
For this first implementation, DO NOT modify the decompiler code-generation pipeline.

Use a deliberately limited post-processing transformation over the generated C/C++
source.

Regex/text transformation is explicitly acceptable for this first version.

However:
- keep it isolated in a dedicated transformation component;
- make the rules deterministic;
- unit-test them heavily;
- do not silently corrupt unknown syntax;
- do not replace inside comments/string literals if that can reasonably be avoided;
- use current generated symbol naming patterns rather than broad dangerous regexes.

Inspect the actual generated function headers and global/data representation first.

For function references such as:

    FUN_1400019F0(...)

preserve/use the prototype already known in generated headers if possible, so the patch
remains type-correct.

For DAT_xxx references, reuse existing generated type knowledge where available.

If a symbol cannot be transformed safely, return a clear diagnostic rather than emitting
source that looks valid but cannot possibly work.

All VA -> RVA conversion must come from actual project image-base/address-space data.
Do not hardcode assumptions such as 0x140000000.

PART 4 — GENERATED PATCH DLL CMAKE PROJECT
==========================================

Create/maintain:

    recode/build/CMakeLists.txt

for the generated ReCode project.

This is a USER PATCH build project.

For now target Windows + MSVC.

Do not make the architecture unnecessarily dependent on MSVC internally; MSVC is simply
the first supported toolchain.

The CMake project must discover editable function implementations under the function
build directories, e.g. conceptually:

    recode/functions/*/build/*.cpp

and build only editable/runtime-patch functions, not canonical read-only decompiler source.

Because this is a generated project where editable sources can appear dynamically,
`CONFIGURE_DEPENDS`/equivalent generated-project discovery is acceptable if appropriate.

The build must include:
- edited function .cpp/.h files;
- ReCode Patch SDK;
- MinHook/runtime hook implementation;
- generated types under `recode/types`;
- required generated headers/includes.

Avoid a dependency on the ReCode backend executable.

The resulting artifact should be a normal standalone DLL.

Choose a clean artifact layout.

For example conceptually:

    recode/build/bin/ReCodePatch.dll

and keep CMake/Ninja/MSBuild intermediate files somewhere separate, such as:

    recode/build/.cmake/

Do not pollute editable source directories with compiler artifacts.

The resulting DLL must be usable outside the IDE as a normal DLL artifact.

A user must also be able to open a terminal and build it manually using CMake.

PART 5 — VS CODE BUILD TASK
===========================

Add a VS Code task for building the runtime patch DLL.

Use a clear name such as:

    ReCode: Build Runtime Patch

The task should:
- configure CMake when needed;
- build the patch DLL;
- report compiler errors normally in VS Code;
- be safely repeatable;
- use the generated `recode/build/CMakeLists.txt`.

Do not require the user to manually find compiler commands.

PART 6 — DEBUG LAUNCH WITH PATCH DLL
====================================

Add a new launch configuration with a clear name, preferably something like:

    ReCode: Launch Project with Runtime Patch

Use a better name if existing debugger naming conventions suggest one.

It should optionally use:

    ReCode: Build Runtime Patch

as a preLaunchTask if that is appropriate.

Extend the frontend/backend debug launch request so it can say:

    launch this target
    AND load this runtime patch DLL

Do not make every normal debug launch inject a DLL.

This must be explicit/opt-in.

The backend must pass this option through the existing RPC/debugger architecture into the
library-injection contract from Part 1.

For launch:
- start target under debugger;
- wait until injection is valid/safe;
- inject/load patch DLL;
- initialize patch if required;
- verify success;
- only then continue normal execution as appropriate.

Backend attach APIs must also support applying a runtime patch DLL to an existing debug
session even if the first frontend UX only exposes the launch variant.

If the current frontend architecture naturally supports an attach-with-patch option,
adding it is welcome, but do not derail the main task.

PART 7 — FAILURE HANDLING
=========================

Treat this as production functionality, not a demo.

Important errors must surface clearly to the user:

- patch DLL does not exist;
- build failed;
- DLL architecture mismatch;
- remote LoadLibrary/load operation failed;
- initializer missing;
- initializer returned failure;
- MinHook initialization failed;
- target RVA/module cannot be resolved;
- hook creation failed;
- hook enable failed;
- duplicate/conflicting hook;
- generated editable source transformation failed.

Do not swallow these failures behind generic "debugger failed" errors.

Return structured backend errors where the RPC architecture supports them.

PART 8 — TESTING
================

This feature is not complete until it is tested.

Add all appropriate tests.

At minimum:

A. CORE CONTRACT TESTS
- portable request/result values;
- initialization policy;
- no Windows types leaking into core.

B. PATCH SDK UNIT TESTS
- target address resolution;
- main executable + RVA;
- named module + RVA;
- FUN wrapper;
- DAT wrapper;
- hook descriptor registration;
- duplicate hook handling;
- original/trampoline lookup;
- errors for unresolved modules/targets.

C. SOURCE TRANSFORMATION TESTS
Use representative real generated decompiler snippets.

Test:
- zero-argument FUN_xxx calls;
- calls with parameters;
- multiple FUN references;
- DAT references;
- pointer casts;
- repeated references;
- includes;
- comments/string literals;
- already transformed source/idempotence;
- unsupported input diagnostics.

D. CODELENS / COMMAND TESTS
Do NOT add browser/frontend E2E tests yet.

But test the command logic where the frontend architecture allows unit-level testing:
- first Edit Function creates files;
- second invocation does not overwrite them;
- second invocation opens existing files;
- canonical source remains read-only;
- editable source is writable.

E. WINDOWS DLL INJECTION INTEGRATION TEST
Create a small purpose-built Windows fixture executable and patch DLL.

The fixture should expose observable behavior such as:

    function returns 10

and after patching:

    function returns 42

or another deterministic result.

Test both:
- debug launch + DLL injection;
- attach to running process + DLL injection.

The injected DLL must install a real MinHook hook so this tests the entire mechanism,
not just LoadLibrary.

Keep the fixture deterministic and self-contained.

F. GENERATED CMAKE BUILD TEST
Generate at least one editable function patch and prove that:

    cmake configure
    cmake build

produces a valid DLL using the supported Windows toolchain.

G. RPC SMOKE / INTEGRATION
Exercise the final feature through the real backend path where possible.

Use:

    runtime/rpc/rpc-agent.bat

or the project's currently supported equivalent.

Verify the actual RPC contract, not only direct C++ service calls.

FRONTEND E2E
------------

DO NOT write or run frontend E2E tests for this task.

Frontend unit/command-level tests are fine.

Do not run existing frontend E2E suites.

PART 9 — PORTABILITY REQUIREMENTS
=================================

Windows is the only required working platform for this task.

However, design boundaries now so Linux can be implemented later without redesigning
the public model.

Specifically:
- core contract must be OS-neutral;
- target library abstraction should mean "native runtime library", not "Windows DLL"
  internally where practical;
- module+RVA target representation must not depend on PE implementation details;
- Windows DbgEng injection belongs exclusively in the Windows debugger service;
- patch SDK public API should avoid needless Win32 exposure.

Use compile guards/stubs where necessary so non-Windows builds fail gracefully or report
unsupported functionality rather than making portable core code Windows-only.

PART 10 — DOCUMENTATION
=======================

Document:

1. How Edit Function works.
2. Editable source directory layout.
3. FUN and DAT usage.
4. Hook registration syntax.
5. Calling the original function.
6. Offset vs module+offset targets.
7. How to build the patch DLL manually with CMake.
8. How to build it from VS Code.
9. How to launch with the runtime patch.
10. Current Windows-only injection limitation.
11. DllMain/initializer design and why it was chosen.
12. Current limitations of regex source transformation.

Add/update README files near the affected components instead of creating one giant unrelated
document.

NON-GOALS
=========

Do NOT:
- integrate LLVM/Clang into ReCode;
- build a custom compiler;
- modify Ghidra/decompiler source generation for FUN/DAT yet;
- make canonical decompiled source editable;
- require hook functions to be DLL exports;
- hardcode one game's module name/image base;
- hardcode one function;
- put Win32 types into core contracts;
- add frontend E2E tests;
- leave half of the feature as a TODO/prototype.

QUALITY BAR
===========

This must be a complete working vertical slice.

The final result should support the real workflow:

    decompile function
        ->
    click Edit Function
        ->
    edit generated patch source
        ->
    build runtime patch DLL
        ->
    launch target with ReCode debugger + patch enabled
        ->
    DLL loads
        ->
    patch runtime initializes
        ->
    registered MinHook hooks are installed
        ->
    target executes the edited function implementation

Do not stop after creating interfaces or scaffolding.

Do not claim completion until this entire path has been exercised with a real fixture.

At the end:

1. run all relevant native/backend tests;
2. run new patch SDK tests;
3. run generated-CMake build test;
4. run DLL injection launch test;
5. run DLL injection attach test;
6. run RPC smoke/integration through rpc-agent.bat;
7. run relevant frontend unit tests, but NOT frontend E2E;
8. report every command/test and its result;
9. provide a concise architecture summary;
10. list every important file added/changed;
11. explicitly list remaining known limitations.

If anything in my proposed design conflicts with the existing ReCode architecture,
do not blindly force it in.

Understand the existing architecture first, preserve its boundaries, and adjust the
implementation while preserving the user-facing workflow described above.