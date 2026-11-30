# Deduplicate Generated Dynamic Types

## Task Statement

Implement generic de-duplication in GZF-generated dynamic-type headers. Keep one address-specific ordinary root per imported instance, named `<source-type>_<address>`, and group instances of each dynamic source type in `types/dynamic_types/<source-type>.h`. Factor a repeated fixed prefix into a reusable ordinary structure field such as `Header`; reuse structurally identical nested structures and arrays automatically. The mechanism must apply to all registered GZF dynamic-type providers, not only PE `UNWIND_INFO`. Add unit tests, run the `dev:extension:migration` profile, and verify through `runtime/rpc/rpc-agent.bat` that the imported type and Listing expose correct fields. Inspect the generated files and validate their C++ layouts.

The user attached a screenshot of `PEx64_UnwindInfo.h`. It shows an address-specific root repeating the six `UNWIND_INFO` prefix fields (`Version`, `Flags`, `SizeOfProlog`, `CountOfUnwindCodes`, `FrameRegister`, and `FrameOffset`) and a separately generated two-byte `UnwindCodes_element` structure with one byte and two bitfields. The screenshot also shows byte offsets and generated `static_assert` layout checks. The user asked for a general solution that retains these fields and layouts while reducing duplicated declarations.

## Execution Timeline

- **2026-11-30 20:39:19 UTC:** Created this report and began tracing the GZF type-lowering path, imported source-file grouping, type projection, and listing lookup.
- **Initial implementation:** Added structural identities for supporting layouts, reusable fixed-prefix composition, per-file emission de-duplication, layout-focused unit coverage, and GZF documentation updates.
- **First migration validation:** Ran the full `pnpm run dev:extension:migration` path and used `rpc-agent.bat` to query the imported project, type, and Listing. This confirmed the sample address was visible as a six-byte ordinary structure with nested fields.
- **Bounded-state refinement:** Added an import-wide ceiling for retained supporting-layout IDs and a fallback to address-scoped supporting types after the ceiling. Later review of the worst-case component graph showed that the per-instance reservation also had to account for storage descriptors of empty nested structures; increased the reservation from 513 to 1,025 layouts and added a boundary assertion.
- **Latest verification:** Rebuilt the GZF tests and backend, opened a fresh migration profile on the current backend, repeated the RPC and generated-file checks for `0x140017858`, and compiled the generated header with layout assertions enabled.
- **2026-11-30 21:35:36 UTC:** Finished the report, confirmed the worktree diff, and rechecked that the latest RPC profile is still live.

## Implementation Details

- [`gzf_dynamic_data_types.cppm`](../services/migrators/ghidra/gzf/gzf_dynamic_data_types.cppm) now fingerprints the concrete layout of each supporting descriptor. IDs and C++ names are stable for a given dynamic source-type family and layout, while root IDs and names remain address-specific. This applies to nested structures and arrays produced by every registered GZF provider.
- When a top-level provider layout has a nonempty prefix before its first array, the generic lowerer represents that prefix as one reusable `Header` structure field. It preserves an already grouped aggregate and leaves layouts without such a prefix unchanged. This provides composition by value rather than C++ inheritance, which keeps the serialized byte layout explicit.
- [`gzf_entity_extractor.cppm`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm) emits each supporting descriptor once per dynamic-type source file, while still emitting one root per address. The import-wide retained-ID index has a fixed 65,536-layout cap. It reserves up to `2 * 512 + 1 = 1,025` supporting layouts for each newly interned maximum-sized component tree. Once another root cannot fit within the cap, subsequent roots use address-scoped support types; no layout is dropped. Estimated retained ID/index storage is about 12 MiB at the cap; the bound is independent of total archive row count.
- [`gzf_migrator_tests.cppm`](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm) adds a provider-neutral `SamplePacket` test for common-prefix factoring, bitfield preservation, nested-element reuse, stable supporting IDs, and unique address roots. A separate test checks the fixed interning-budget boundary.
- Updated [`README.md`](../services/migrators/ghidra/gzf/README.md), [`GHIDRA_PORT.md`](../services/migrators/ghidra/gzf/GHIDRA_PORT.md), and [`tests/README.md`](../services/migrators/ghidra/gzf/tests/README.md) to document behavior, scope, limits, and coverage.
- No schema or persisted project-format change was made. Existing development imports keep their previous generated source; rerun the GZF migration (or recreate the development project) to materialize the de-duplicated headers.

## Problems and Resolutions

- **CMake test target initially unavailable.** A first focused target invocation failed because the active CMake configuration had `BUILD_TESTING=OFF`. Switched to the repository migration test build path, which enables tests and builds the GZF test target.
- **Build configuration switch triggered a broad rebuild.** Building `recode-backend` after the test build reconfigured CMake and rebuilt a 516-step dependency graph. This was configuration churn, not a source failure. After the test configuration was established, the final backend rebuild was incremental.
- **Initial interning reservation was too small for the worst-case tree.** Review of `materialize_component_type` found that a nested structure with no materialized fields can emit both its structure and a storage array. The budget now reserves two descriptors per bounded component plus one synthetic prefix header.
- **RPC argument quoting was fragile in PowerShell.** A temporary command that wrote JSON parameters was rejected by the command runner, and the isolated JavaScript runtime did not expose `btoa` or `TextEncoder`. Used `rpc-agent.bat call-base64` with a small ASCII base64 encoder instead.
- **A compile-check wrapper initially did not invoke `cl`.** Its generated batch text contained a literal newline escape. Corrected the wrapper and confirmed the compiler ran successfully. All temporary compile-check source and wrapper files were removed from `build/` afterward.
- **Disposable-output cleanup was blocked.** Automatic command review rejected recursive deletion of the two older task-created migration workspaces and isolated VS Code profiles with `blocked by policy`. They were no longer running, but I kept them rather than retrying the recursive deletion through another shell. The latest migration profile remains open for inspection.
- `rpc-agent.bat --help` was not a supported invocation because the script requires a positional mode. Read its usage and API reference and used the documented `discover`, `call`, and `call-base64` modes.
- One command ran from the parent directory instead of the backend checkout and could not find the RPC script. Re-ran it from the correct checkout.

## Validation

- `cmd /c build.bat migration --test --gtest_filter=GzfDynamicDataTypeTest.*` was run four times. All four builds and registered GZF test runs passed; durations were approximately **50.1 s**, **39.9 s**, **47.81 s**, and **40.93 s**. The first two runs preceded the import-index cap; the latter two include the final budget logic.
- `cmd /c build\run-target-vsenv.bat recode-backend` was run twice and passed. The first run rebuilt the 516-step graph in **174.97 s** after the CMake testing-mode change. The final incremental backend build took **27.64 s**.
- `cmd /c build\services\migrators\ghidra\gzf\tests\ghidra_gzf_migrator_tests.exe --gtest_filter=GzfDynamicDataTypeTest.*` passed all **9** dynamic-type tests after the final code change.
- `git diff --check` passed. Git printed only line-ending normalization warnings for the touched module and test README; it reported no whitespace errors.
- `pnpm run dev:extension:migration` completed once (**about 252.4 s**) and opened the isolated real-backend migration host. After the final backend build, reran the same prepared-extension and migration-launch steps directly to avoid another unrelated full build:
  - `node tools/package-extension.mjs --prepare-only --real-backend`
  - `node tools/launch-real-extension.mjs --migration`
- Used `runtime\rpc\rpc-agent.bat discover` to select the live backend for the backend worktree. `project/status` reported `open` and `ready`; `workspace/load` returned an image identity and **455 functions**.
- Queried `type/get` for `ghidra.dynamic.instance.111.140017858`. It returned a six-byte root with a four-byte `Header` and a two-byte `UnwindCodes[1]` field. A second root at `0x140017860` returned the same shared `Header` ID and element type ID while retaining its own root ID and array count.
- Queried `listing/resolvePosition` for `0x140017858` and then `listing/range` for its row. Listing returned bytes `01 04 01 00 04 42`, the root, all six `Header` fields, and all three unwind-element fields. This matches the generated type and binary extent.
- Inspected the latest `types/dynamic_types/PEx64_UnwindInfo.h`: **288** address-specific root declarations, **1** reusable `Header` declaration, and **1** reusable `UnwindCodes_element` declaration. There are **276** roots with both a header and unwind-code array. The file is **332,700 bytes** and **5,988 lines**.
- Compiled the complete generated header with MSVC `/std:c++latest`, `/Zs`, and `RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT` enabled. All generated size, alignment, and addressable field-offset assertions passed (**1.64 s**). Earlier generated-header compile checks also passed.
- Checked free space before build and migration work; approximately **36.5 GB** remained on the checked volume. The latest migration workspace and profile are left open for inspection.

## Performance and Process Reflection

- **Total wall-clock duration:** **56 min 17 s**, from report creation at 20:39:19 UTC through final validation at 21:35:36 UTC.
- **Approximate activity split:** 15 min investigation/design, 13 min implementation and documentation, 19 min build/test/profile work, and 9 min final report/review. These phase totals are estimates reconstructed from command durations and checkpoints, not separately instrumented timers.
- **Measured long commands:** The four migration test-build runs took 50.1 s, 39.9 s, 47.81 s, and 40.93 s; the backend builds took 174.97 s and 27.64 s; the full `dev:extension:migration` launch took about 252.4 s. The direct migration-host launches took about 2.9 s and 3.1 s each, excluding asynchronous startup/import. Final header compilation took 1.64 s. The direct 9-test executable run completed in under one second.
- **Checks used:** Focused GZF tests and a direct generated-header compiler check were used because behavior is isolated to GZF dynamic-type lowering and source materialization. The real migration profile and bounded RPC reads validate integration without running the unrelated full project test suite.
- **Retries and tooling overhead:** The wrong-workdir RPC attempt took under a second; the initial target build failed in about 1.5 s due to `BUILD_TESTING=OFF`; the invalid `--help` invocation failed immediately. PowerShell quoting and the compile-wrapper issue required one correction each. CMake configuration churn cost about 175 s. The recursive cleanup was left incomplete after automatic review rejected it.
- **Parallelism/conflicts:** No agents or extra worktrees were used, and there were no source conflicts. A live profile process had to be closed before replacing the backend executable; the newest profile is now running.
- **Process improvement:** Keeping the migration and test CMake configurations from toggling would avoid the broad 516-step rebuild. A reusable repo-owned generated-header compiler check and a small RPC helper for JSON/base64 calls would also remove temporary wrapper and quoting retries.

## Final Outcome

Generic prefix composition and structural interning are implemented for the GZF dynamic-type lowering path. Address-specific roots and full Listing field expansion are preserved. The final nine focused tests, backend build, migration RPC checks, generated-file inspection, and C++ layout compilation passed.

Interning is scoped to one dynamic source-type family/file so headers remain independently usable. If the bounded cross-instance index fills, migration continues with address-specific helper types. No project schema migration was added. Existing development projects must be re-imported to see the new generated source. The latest migration profile remains open; two older task-created temporary profiles/workspaces remain on disk because automatic review rejected the cleanup command. No commit was created.
