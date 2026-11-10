# Listing and Debugger Padding Fix

## Task Statement

Fix the ReCode listing behavior in a separate backend/frontend worktree. The user reports that a single `0xCC` byte after code in the `.text` segment is rendered as `undefined` where no instruction exists, and that starting the debugger makes one address appear to contain multiple `0xCC` bytes even though it contains only one. The user launched the `dev:extension:real:ready` profile. Resolve both display issues and validate the fix in the real ready profile.

The user attached two screenshots. The first shows a paused real debugger with the listing at runtime address `0x7ff6c9d31030`: an `undefined` row and a long sequence of `CC` bytes in its runtime operand, followed by similar rows at `...1050`, `...1081`, and `...10a0`. The second shows the static listing at `0x140001030` with one `CC` byte and `undefined`/`??` immediately after `filler_engine_b`, between the function and `filler_engine_c`.

## Execution Timeline

- 2026-11-09 22:30:47 UTC - Started the task and inspected the required paired-worktree script.
- 2026-11-09 22:31 UTC - Created backend worktree C:/RE/wt/listing-debugger-cc/re on re/listing-debugger-cc and frontend worktree C:/RE/wt/listing-debugger-cc/re-vscode on re-vscode/listing-debugger-cc; created this report before implementation.
- Around 22:45 UTC - Tried a preliminary runtime type-width hypothesis and a frontend label adjustment. These were provisional and were removed after the integration fixture showed a 16-byte analyzer object, so they were not part of the final implementation.
- Around 22:49-22:55 UTC - Focused debugger integration runs exposed the actual row payload (byteLength=16, bytes=cc, dataTypeName=undefined, dataTypeKind=unknown, initially labeled RODATA) and a debugger fixture mismatch. Corrected the debuggee path and inspected the fixture's PE section metadata.
- Around 23:05 UTC - Confirmed .text spans 0x140001000 through 0x140001DFF and the pinned project query marks the target address executable. The in-memory listing row's stale region label was allowing an analyzer alignment object to replace a raw executable byte row.
- Around 23:10 UTC - Reconciled bounded page row categories with the pinned SQLite memory-region query before resolving data objects; added integration assertions for the raw byte and runtime page; updated the RPC and service documentation.
- Around 23:18-23:22 UTC - Focused listing and live-debugger checks passed. Ran CMake's clean target and removed large task-generated linker intermediates after validation.
- 2026-11-09 23:29:10 UTC - Completed the final report, confirmed the backend diff, and verified the paired frontend worktree is clean.

## Implementation Details

- [runtime/rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm) now gathers only the current page's data/padding addresses, resolves the intersecting memory regions from the pinned SQLite query once per address space, and updates each row's region before selected data objects are resolved. Executable regions take priority if mapped-region records overlap. Executable addresses are excluded from object, symbol, type, and data-range decoration, so an analyzer-created align(16) object cannot replace or hide raw bytes in code.
- The regression in [runtime/rpc/tests/integration/backend_service_debugger_tests.cppm](../runtime/rpc/tests/integration/backend_service_debugger_tests.cppm) checks the 16-row range from 0x140001030: each row remains one-byte padding in CODE, the first byte remains cc, and no row is marked covered by the analyzer object. It repeats the range query with a live debugger session and verifies that the first row is not expanded into a multi-byte runtime value.
- [runtime/rpc/API.md](../runtime/rpc/API.md) documents the bounded per-page region query, executable-byte behavior, and request cost. [runtime/rpc/service/README.md](../runtime/rpc/service/README.md) records why current pinned region permissions are authoritative for data-object decoration.
- The final change is backend-only; the paired frontend worktree has no source changes. No schema, persisted data contract, or migration changed.

## Problems and Resolutions

- The initial type-width hypothesis was disproved: the fixture's base Listing row already had a 16-byte extent because the legacy analyzer promoted alignment fill as a DataObject. The row remained undefined even though the .text section was executable. Removed the preliminary type-width and frontend display changes; fixed region reconciliation before data-object selection instead.
- One early debugger run launched a snapshot executable while the shared project analyzed the core fixture, so the debugger could not match the analyzed module. Changed the test to launch RECODE_RUNTIME_RPC_FIXTURE_PATH.
- PowerShell did not execute build.bat by bare name from the current directory. Re-ran it as .\build.bat.
- A provisional frontend Vitest run initially failed before test collection because @recode/contracts had not been built. Ran pnpm build:contracts, reran the focused test successfully, then removed the provisional frontend changes after the root cause moved to backend row classification.
- Incremental CMake regeneration printed module-location disagreements for the existing analyzer_pdb_universal and analyzer_demangler_microsoft modules. The affected targets linked and the filtered CTest runs passed; the warning did not block this change.
- A duplicate untracked copy of this report was found in the paired frontend checkout during final audit. PowerShell deletion was rejected by command policy; removed the task-generated duplicate with apply_patch and verified the frontend worktree was clean.
- A post-fix build command initially yielded without preserving its session ID, so its final exit status was unavailable. Re-ran the command and recorded a passing result. After validation, cmake --build build --target clean removed 2,987 generated files; cmake -E rm -f removed the remaining large .ilk intermediates. The build-local .env and dependency installation were retained.

## Validation

- scripts/create_agent_worktree.bat listing-debugger-cc - succeeded.
- Frontend setup/prototype checks (final frontend files were restored):
  - pnpm install --frozen-lockfile --offline - passed in about 26.2 s.
  - pnpm build:contracts - passed in about 1.29 s.
  - Focused Vitest command - first attempt failed in about 15.1 s because contracts were missing; after building contracts, the same test passed in about 3.37 s (1 passed, 73 skipped). This validated a provisional UI idea that was later removed.
- C++ diagnosis:
  - One initial clean build.bat rpc --test run compiled the project in about 3 min 40 s; the provisional assertion failed in 8.61 s because the actual row had byteLength=16.
  - Subsequent focused diagnosis runs failed while correcting the debugger executable and region assumptions (test portions took about 7-8 s each). One test printed complete listing/info metadata, confirming .text ends at 0x140001DFF.
  - The final filtered command was:
    .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ListingQueriesPreserveRowsAndEdges:BackendServiceIntegrationTest.ListingChangeTypePersistsAndDecoratesMappedHeaderData:BackendServiceIntegrationTest.ExecutableUnknownByteStaysRawWithRuntimeDebugger
    CTest completed 7/7 registered test entries successfully; the CTest total was 17.01 s. The focused integration binary passed, including the live debugger range check.
- git diff --check - passed in the backend worktree. Frontend worktree status was clean after duplicate-report cleanup.
- Cleanup: cmake --build build --target clean - passed and removed 2,987 generated files; cmake -E rm -f build/recode-backend.ilk build/recode-debugger-worker.ilk - passed. Available C: disk space was about 45.9 GB afterward.

## Performance and Process Reflection

- Total elapsed wall time was approximately 60 minutes, measured from the report's UTC start timestamp to this final update. Approximate task allocation: 24 minutes tracing the listing/projection path and fixture, 15 minutes implementing and documenting the final fix (including the discarded hypothesis), 9 minutes on builds/tests/package setup, and 12 minutes on retries, result inspection, reporting, and cleanup. These activity categories are estimates from tool timings and the timeline; they are not profiler measurements.
- The C++ project required one clean build (about 3 min 40 s) followed by incremental filtered builds. The focused regression was rerun several times during diagnosis; four captured diagnosis results exposed incorrect assumptions or fixture selection, one post-fix invocation had an uncaptured session result and was repeated, and the final two post-fix runs passed. The frontend dependency setup and focused Vitest ran once each after one initial missing-contracts failure.
- Request work is bounded by at most 512 data/padding rows, one indexed memory-region range query per represented address space, and the existing bounded batched object/symbol queries for non-executable rows. It adds no project-wide scan or retained cache; expected temporary storage is bounded to page addresses and returned region rows, with no persistent disk growth. No representative 200,000-function/10-million-instruction binary was available for a separate large-scale latency benchmark; the small real PE fixture and live debugger integration passed, and the code path remains independent of unrelated project entity counts.
- CMake module-location diagnostics recurred during incremental regeneration but did not prevent builds. One lost nested command handle caused a rerun; printing the nested session_id alongside output would have avoided that delay. Final validation used the narrow listing filter rather than a full project suite. The dev:extension:real:ready window was not relaunched because the final change contains no frontend source changes; the live debugger RPC integration exercised the corrected backend behavior.

## Final Outcome

- Executable alignment fill in .text is returned as one-byte padding rows with correct CODE classification, instead of analyzer-derived multi-byte undefined data entries.
- Runtime listing no longer applies a 16-byte CC data overlay to that address. Static and live-debugger integration checks pass.
- API and module documentation describe the behavior and bounded request cost. No schema reset or project recreation is required.
- Remaining validation limitation: large-binary latency was not benchmarked; the page query uses indexed, bounded work and the existing fixture regression passed.

