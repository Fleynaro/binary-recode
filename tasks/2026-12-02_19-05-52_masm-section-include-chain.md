# MASM Section Include Chain

## Task Statement

Change MASM data-section output into a linear chain in which the first artifact is `asm/<section>.asm` and contains the shared `CHECK_OFFSET MACRO base_label, expected_offset` definition plus the first chunk. When a section needs more than the default 4 KiB chunk, the `.asm` includes the next same-level `.inc`; each later `.inc` includes the next one until the final chunk. Remove the root-only aggregator while keeping each part independently generated through the task queue. Keep each artifact self-contained with its own `EXTERN` declarations. Avoid gaps and duplicate bytes, and never split an entity such as a global or structure. Index every entity-bearing part (including part one `.asm`) through the existing unified SQLite source-index tables so entity dependents can find section files. Regenerate only affected parts when an entity changes; when a changed size or boundary shifts a neighbor, regenerate that following part too. Validate with `dev:extension:test_analyzers_integration_no_pdb` in a new output directory for each run, and inspect the generated chain and boundaries.

## Execution Timeline
- 2026-12-02 19:05 UTC - Started in the paired `masm-data-sections-20261202` worktree. Read `docs/RECODE_PERFORMANCE_OPTIMIZATION_GUIDE.md`; traced renderer, independent part tasks, queue finalization, source-index path validation, and focused tests.
- 2026-12-02 - Changed renderer and publisher so part one is `<section>.asm`, later parts are `<section>_part_N.inc`, and every non-final part includes its immediate successor. Removed root-only artifact publication and adapted path/payload validation to the chain.
- 2026-12-02 - Updated focused renderer/index tests and MASM, RPC, and decompilation-index README documentation.
- 2026-12-02 - Ran focused component tests and requested analyzer integration profile in fresh output directories. Inspected generated chain files and source-index projection.
- 2026-12-03 - Rechecked report, working-tree diff, and whitespace; recorded final outcomes and limitations.

## Implementation Details

- [data_section_materialization.cppm](../services/source_materialization/src/masm/data_section_materialization.cppm): added the deterministic part path rule (part 1 `.asm`, subsequent parts `.inc`), emits the common `CHECK_OFFSET` macro in the first artifact, and emits one next-part `INCLUDE` at the end of each non-final part. The renderer retains per-part `EXTERN` declarations, section range directives, and exact chunk byte spans; the final part alone emits `END`.
- [backend_source_rpc_masm_data_sections.cppm](../runtime/rpc/backend_source_rpc_masm_data_sections.cppm): publishes and indexes the first task output at the `.asm` path and subsequent outputs at `.inc` paths using the existing source-file and dependency index logic. Removed the separate root-only assembly artifact. Chain finalization cleans obsolete part-one `.inc` artifacts and stale later parts through existing indexed owner lookup.
- [project_session.cppm](../runtime/project/project_session.cppm): validates the expected extension for each chain position in source refresh and queue coordination. Renamed root finalization state to chain finalization and bumped the development task payload format to v6.
- [data_section_materialization_tests.cppm](../services/source_materialization/tests/masm/data_section_materialization_tests.cppm): covers independent chain parts, macro and include placement, final `END`, and exact byte coverage without gaps or overlaps.
- [decompilation_index_runtime_tests.cppm](../runtime/tests/decompilation_index_runtime_tests.cppm): asserts that the first section part is indexed at its `.asm` semantic path through the unified source-file entity/dependency index.
- Updated [MASM module README](../services/source_materialization/src/masm/README.md), [RPC README](../runtime/rpc/README.md), and [decompilation index README](../runtime/decompilation_index/README.md) to describe the chain and shared index behavior.

The first section file has no special root-only generation task: it is part one of the same independently queued chain. Entities remain whole according to the existing chunk planner, so a protected entity may make a part exceed 4 KiB. That is intentional and prevents splitting entity definitions.

## Problems and Resolutions

- Direct `cmake --build build --target recode-backend --parallel 4` failed in 6.26 seconds because the shell invocation lacked the Visual Studio developer include environment (`cstdint` was not found). Re-running through `.\build.bat`, which establishes that environment, built the affected targets successfully. This was an invocation/environment issue, not a source failure.
- Invoking `build.bat` without `.\` failed because PowerShell does not resolve the current directory implicitly. Re-ran as `.\build.bat`.
- The first focused RPC test run encountered a DLL lock from an isolated profile backend left running in this worktree. Identified and stopped only that isolated backend/host, preserving the user's backend in the main checkout, then reran successfully.
- The first attempt to stop the profile process used `$host`, a reserved PowerShell variable; retried with a non-reserved variable and completed cleanup.
- Integration generated eight files marked incomplete because the fixture has unresolved-reference compile-readiness diagnostics. The emitted chain and source-index records were current; these diagnostics are unrelated to chain publication. No MASM assembly/compile validation is claimed.

## Validation

- `.\build.bat source_materialization --test --gtest_filter=MasmDataSectionChunking.RendersIndependentChainPartsWithExactByteCoverage` — passed; CTest 1/1. The final renamed test run took 11.5 seconds end to end; CTest reported 0.19 seconds.
- `.\build.bat project --test --gtest_filter=*Masm*` — passed twice; CTest 1/1 each (1.42 seconds and 1.61 seconds). End-to-end command durations were about 100.6 and 102.7 seconds while compiling affected module code.
- `.\build.bat runtime --test --gtest_filter=RuntimeDependencyIndex.MasmSectionPartsUseUnifiedSourceFileEntityEdgesAndMetadata` — passed; CTest 1/1 (0.43 seconds), command about 66.5 seconds.
- `.\build.bat rpc --test --gtest_filter=*Masm*` — initial run failed due the worktree-local profile DLL lock; retry passed all 7 registered RPC/patch test entries, CTest reported 130.80 seconds; successful command took about 165 seconds.
- `pnpm dev:extension:test_analyzers_integration_no_pdb` — passed twice, each invocation using a fresh generated project directory. The final run included the v6 task payload. In its output projection, 15 section rows were current (9 `.asm` first parts and 6 later `.inc` parts), and 1,876 generic source-file dependency edges referenced section artifacts. There were no pending section jobs.
- Read-only inspection of final integration output: nine `.asm` files, each with the shared macro; `.rdata` formed a seven-file linear chain. Each non-final file had exactly one include to the next part, the last had none, and only the last had `END`. Its chunk raw lengths were 704, 19,352, 3,800, 7,376, 4,096, 4,100, and 2,556 bytes: total 41,984 bytes, contiguous with no gap or overlap. Oversized protected entity extents explain parts larger than 4 KiB.
- Integration summary reported `pending_files=0`, `incomplete_files=8`, and 204 completed / 8 failed MASM jobs. The failed jobs carry unresolved-reference diagnostics in the fixture; the section publication and index state inspected were current.
- `git diff --check` — clean at final review.
- MASM assembly/compiler validation was not run: this integration fixture does not have complete symbol resolution and is marked incomplete. The tests validate artifact structure, boundaries, and source indexing instead.

## Performance and Process Reflection

- Total wall-clock task duration was about 2 days 4 hours from the recorded start on 2026-12-02 19:05 UTC through final review on 2026-12-03; elapsed time includes the overnight gap, not continuous work. Active investigation/editing and review took roughly 2–3 hours; build/test command wall time was about 7 minutes across successful runs, excluding the first RPC failure and retry. Exact active editing time was not instrumented.
- Focused source-materialization test was run twice (one pre-rename and one final); project MASM checks twice; runtime index test once; RPC MASM checks twice (one failed due to DLL lock); integration profile twice in separate fresh output directories. Build durations and failed command timing are recorded above. The broad integration profile was run at the user's explicit request; component tests were filtered to changed functionality.
- No comparative throughput benchmark or speedup claim was made. Independent queue tasks are preserved; RAM caching was not added. The layout adds one include directive per non-final chunk and keeps each emitted chunk independently materialized and indexed. Disk impact is proportional to the generated source parts already required, with a negligible chain directive; no large temporary artifacts were retained as task deliverables.
- One environment setup retry and one profile-process/DLL-lock retry cost roughly 1–2 minutes. Avoiding direct native CMake invocation and ensuring the isolated integration host exits before RPC builds would shorten a similar run.
- No parallel-agent or worktree conflict occurred. The frontend `package.json` changes for unique test profile directories pre-existed and were preserved.

## Final Outcome

Implemented the requested `<section>.asm -> .inc -> ...` chain, removed root-only aggregation, kept part rendering independently queued, indexed part-one `.asm` and subsequent `.inc` artifacts through the unified source index, and verified exact contiguous byte coverage and include order on integration output. Focused builds/tests and both fresh-profile integration runs passed. Older development queue payload v5 and old source-index projections are not upgraded; recreate development projects that need the new chain and v6 task payload. Remaining limitation: integration fixture symbol-resolution diagnostics prevent claiming successful assembly compilation.




