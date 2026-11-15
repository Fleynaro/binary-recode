# Typed Library Import Calls: Implementation Plan

## Desired result

Replace generated calls such as

    ::recode_materialized_import_detail::function(__imp_WriteFile)(...)

with a readable direct call such as

    WriteFile(local_70, local_48, uVar11, local_c0, (LPOVERLAPPED)0x0);

Every imported API used by a migrated binary should have its Ghidra prototype applied to the call, and its stub should live in a library-specific header under the generated project’s recode/types directory. The initial inline stub throws a clear “implementation unavailable” exception so the recovered project compiles without pretending that the API has a working implementation. A stable per-library adapter should later be able to select the real platform SDK header and implementation.

The initial scope is every import present in the migrated program, across every imported DLL. It is not a copy of every export from every installed system library. Unreferenced library exports can be added later if there is a concrete need for a complete API catalog.

## What the investigation found

### Ghidra and GZF

- Ghidra keeps the callable signature on the function: return type, ordered parameters, and calling convention are available through FunctionDB. The external location separately carries its library name and links to its external Function when that symbol is a function. Relevant Ghidra source, relative to GHIDRA_SOURCE_DIR: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/function/FunctionDB.java, FunctionAdapter.java, Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/external/ExternalLocationDB.java, and ExternalManagerDB.java.
- Ghidra’s GzfExporter packs a ProgramDB database. The archive therefore can carry the program’s saved external functions, applied data types, and function parameter records. The ReCode GZF importer already reads Function Data, Function Parameters, Function Definitions, Calling Conventions, Symbols, and the datatype tables. Its tests already validate imported function signatures, ordinals, callback signatures, and parameter types in gzf_migrator_tests.cppm.
- A GZF is not a wholesale export of every type archive installed in Ghidra. The inspected Ghidra installation contains windows_vs12_32.gdt and windows_vs12_64.gdt under Ghidra/Features/Base/data/typeinfo/win32. The inspected Win32 typeinfo directory does not contain a ready-to-include winapi.h. A GDT is a Ghidra datatype archive, not a C++ header; the function-definition coverage of these particular GDTs was not exhaustively inventoried and must be checked before treating one as a complete API catalog. ReCode should use data already copied into the ProgramDB/GZF first, then use a verified GDT catalog or target SDK as a supplemental prototype/type source only when a saved import lacks a usable signature.

### Current migrated WriteFile

The migration-profile project was inspected through runtime/rpc/rpc-agent.bat. Its indexed function search returns both an import symbol, Symbols:3565, and a separate WriteFile function record, FUN_5000000000000035. function/get on the function record returns the complete five-argument signature:

    WinDef_h::BOOL WriteFile(
        winnt_h::HANDLE hFile,
        WinDef_h::LPCVOID lpBuffer,
        WinDef_h::DWORD nNumberOfBytesToWrite,
        WinDef_h::LPDWORD lpNumberOfBytesWritten,
        winbase_h::LPOVERLAPPED lpOverlapped)

The convention is __stdcall. This confirms the GZF migration already has the data needed for this import; signature extraction is not the main missing feature.

The IAT slot is a separate global, Symbols:1621, named __imp_WriteFile. global/get reports it as a pointer to void in globals/default.h with an empty namespace. The import result Symbols:3565 is not accepted by function/get or global/get. In Ghidra’s current program, the import list identifies WriteFile at EXTERNAL:00000035, and the external-location list associates it with KERNEL32.DLL. Ghidra’s decompiler emits direct WriteFile calls in the supplied example.

The remaining gap is the binding from the IAT symbol at the call site to the external function record and its library. SourceTextRewriter currently rewrites __imp_Name() into the generic function-pointer adapter, TextBuilder emits that adapter into the shared generated header, and source_text_rewriter_tests.cppm asserts the generic behavior. The native decompiler also has a small imported_windows_api_prototype table that includes WriteFile, but that table is an incomplete fallback for decompiler ABI recovery; it does not create per-library headers and is not the migrated prototype catalog.

## Implementation plan

### 1. Use ordinary imported function entities as the source of truth

Do not create a second prototype catalog, a special import-function source model, or a separate stub-rendering pipeline. GZF-imported external functions are ordinary `FunctionSnapshot` entities already: keep their ordinary identity, signature, namespace/library, type references, generated-file ownership, declaration, dependency, and navigation paths. That is the canonical source for every imported API prototype.

The one import-specific operation that remains is resolving a decompiler IAT spelling such as `__imp_WriteFile` to the already-existing external `FunctionSnapshot`. Resolve that name from the Ghidra import/external-location relationship and retain the selected function identity and library. Do not infer the library from a bare name when multiple libraries export the same name. Preserve the Ghidra library identity in the ordinary function namespace; do not add a parallel per-import prototype database. The current GZF change allows `Library` namespace components through the existing namespace field. If exact slot-to-external identity is missing from the archive projection, extend that current migration contract with the minimum identity edge needed. Existing ReCode development projects may be recreated from GZF; do not add a legacy schema migration for them.

The ordinary imported function signature comes from GZF Function Data and parameter rows. Keep the established type-header dependency logic for its parameter/return types. A GDT or platform SDK is only a supplemental source if the ordinary imported function has no usable saved prototype; the existing Windows API table remains a narrow fallback. Preserve calling convention, variadic/no-return flags, parameter names/order, and target pointer width. An unresolved or ordinal-only import must not be assigned an invented signature.

### 2. Give each DLL one aggregate include over ordinary function headers

Generate one deterministic grouped generated-source header per imported library under `recode/types`, such as `kernel32.h`, `user32.h`, or `ws2_32.h`. Existing ordinary external `FunctionSnapshot` declaration memberships are grouped directly into that file: the DLL header is their shared generated declaration file, not a second prototype catalog or a wrapper around parallel per-function stubs. Normalize case and remove the `.dll` suffix for the header filename while retaining the original DLL identity in each ordinary function namespace and metadata. Sanitize path components and make punctuation-heavy or long names collision-safe.

The ordinary imported function declaration owns its typed inline fallback body. Build its declarator and type includes through the same signature/type renderer used by ordinary functions, then throw a descriptive string-literal exception identifying the DLL and export. This avoids pulling host CRT declarations into generated projects, where they can collide with recovered Ghidra global declarations. Do not return a fake BOOL or pointer value. Use the same generated-file membership, include dependency, compiler metadata, and source-map/navigation machinery as other function declarations.

For verified direct calls, carry rendered fixed-parameter type spellings alongside the canonical import binding and cast each present fixed argument to the migrated prototype type. Native decompiler operands can be expressed through generic `void*` even when the recovered import signature requires a typed pointer; casts make the direct call valid C++ while preserving the imported ABI.

The DLL header is the future provider-selection seam. In synthetic-stub mode it contains the ordinary imported function declarations and inline throwing bodies. A later platform-provider mode can select the canonical SDK header (for Windows, `Windows.h` or narrower SDK headers), suppress generated stub definitions, and extend compiler/link metadata. Do not assume that `kernel32.h` is itself supplied by the Windows SDK. Avoid building the SDK provider now beyond keeping the per-library header path stable.

Direct calls use the imported function’s resolved C++ namespace, for example `KERNEL32_DLL::WriteFile(...)`. This avoids global `using` declarations and collisions when a translation unit includes multiple DLL headers that export the same name. It remains an ordinary typed function call to the canonical imported `FunctionSnapshot`.

### 3. Reuse normal call dependency and source-navigation paths

Rewrite IAT call expressions from `__imp_WriteFile(...)` to the selected namespace-qualified ordinary function spelling, such as `KERNEL32_DLL::WriteFile(...)`; preserve the existing token-aware handling of comments, strings, and pointer-call forms. The bounded import resolver supplies the normal function identity and library header path; it must not manufacture a replacement signature. Register that DLL header as a dependency of the generated translation unit and the imported functions as ordinary declaration members of the shared header. Go to Definition and Find All References should resolve to the ordinary imported function declaration and its signature types.

Do not make the text rewriter guess a DLL or ABI from the `__imp_` spelling. Resolve the call through the GZF import relationship and ordinary external function entity before rewriting. Imports without an ordinary usable prototype are a missing-binding error; do not retain a dynamic-call fallback or pretend the call is typed. Remove the generic helper from the shared builtins header.

Compose one `recode/types/<dll>.h` include into each affected function translation unit, not into every project header. Reuse existing generated-source dependency and membership records so source maps and navigation lead to the ordinary function declaration inside the grouped DLL header and then to real generated type files.

### 4. Generate headers incrementally

Integrate aggregate-header generation into the existing generated-source header/layout task. Use bounded indexed pages for imported function entities and group only the selected/affected library members; publish deterministic membership/content. Regenerate a library aggregate and directly dependent function files only when an imported function, signature, namespace, or provider changes. Do not add a project-wide scan to project open or make a small function request hydrate all imports. Any broad initial aggregation runs in the existing background queue and processes bounded batches.

### 5. Validate behavior, compilation, and navigation

- Change the focused SourceTextRewriter regression so a known WriteFile import produces a direct typed call and no generic function(__imp_WriteFile) expression.
- Add GZF/import-binding cases for DLL association, full ordinary-function prototype preservation, same-named exports in different DLLs, ordinals, missing prototypes, type dependencies, and calling-convention spelling.
- Add a materialization integration case asserting that the migrated WriteFile has five correctly named typed parameters, its source includes recode/types/kernel32.h, and the call expression is direct.
- Compile the generated target using its declared toolchain, standard, defines, include directories, and compiler options. The throwing stub is compile-only: it does not reproduce Windows behavior. Verify that selecting the real SDK provider compiles without duplicate declarations and links with the required import library.
- Verify editor navigation from WriteFile and its parameter types reaches the actual generated declaration/type header; verify source maps and references do not point to presentation-only listing entries.
- Measure the changed generation path at representative project sizes. Keep RPC work below the project’s 1-second average and 3-second hard maximum; larger regeneration must be queued. Confirm existing project open remains bounded and does not enumerate all functions or instructions to reconstruct import metadata.

## Completion criteria

The migration output uses direct calls for every imported function with a verified prototype; each library has its own adapter header under recode/types; fallback stubs throw instead of faking API behavior; generated translation units compile with the declared target configuration; and source navigation resolves to the generated declarations. Missing or conflicting import metadata remains explicit in diagnostics. The supplied WriteFile case is the first end-to-end acceptance fixture, followed by imports from at least one additional library.

## Repository references

- [GZF entity extraction and signature normalization](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm)
- [GZF migration tests](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm)
- [Source text rewriter](../services/source_materialization/src/source_text_rewriter.cppm)
- [Generated header and call helpers](../services/source_materialization/src/text_builder.cppm)
- [Current rewrite regression](../services/source_materialization/tests/source_text_rewriter_tests.cppm)
- [Source materialization architecture](../services/source_materialization/README.md)
- [Existing Windows API prototype fallback](../services/decompiler/decompiler_service.cppm)
- [Runtime RPC API](../runtime/rpc/API.md)

