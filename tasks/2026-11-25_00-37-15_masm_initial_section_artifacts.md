# MASM Initial Section Artifact Generation - Execution Report

## Task Statement

Fix the first-generation behavior of MASM data-section artifacts after project migration. The user reports that the initial `.asm` files contain almost exclusively raw `DB` directives and omit most global labels, references, `EXTERN`, and related symbol annotations. Regenerating those same files later (for example, after renaming an unrelated global) produces many more symbols. Identify and correct the lifecycle, ordering, or invalidation issue so the first generated section artifacts include the project entities available after migration. Launch the `dev:extension:migration` profile and inspect freshly generated artifacts to verify the fix.

## Execution Timeline

- 2026-11-25 00:37:15 UTC - Began investigating the initial-generation discrepancy.
- 2026-11-25 00:37-01:05 UTC (approx.) - Compared migration task history, source-tree publication order, task fingerprints, and generated artifacts across repeated fresh migration profiles. The first fixes still produced raw-byte-only sections because the database revision did not change when global source files were first materialized.
- 2026-11-25 01:05-01:23 UTC (approx.) - Added a source-overlay fingerprint and retried the migration profile. One build exposed an incorrect source-tree member name (`companion_materialized`); corrected it, but another profile showed that the chosen source-tree scheduling point was not the durable publication event for the global definitions.
- 2026-11-25 01:23-01:27 UTC (approx.) - Moved refresh scheduling to the completed global-source publication barrier and the global definition file publication path. A fresh migration profile then regenerated the section artifacts with global symbols.
- 2026-11-25 01:27-01:28 UTC - Ran the focused integration test and final whitespace/diff checks; completed this report.

## Implementation Details

The root cause was stale task identity. Initial MASM section-generation tasks were keyed by the SQLite project revision, but first-time generation of global `.cpp` files happens as a derived source overlay and does not necessarily advance that revision. Thus, the inventory task could finish before globals were materialized, and later requests with the same task fingerprint could reuse the completed raw-byte-only section tasks.

The fix makes section task identity include a deterministic 64-bit fingerprint of the published global-source overlay. Inventory and section task payloads use schema version 2 and carry this fingerprint through task admission, parsing, and regeneration. The section inventory is now refreshed only after the global source publication barrier has durably published global headers/definitions. The global definition artifact publication path also requests a refresh after publishing a global `.cpp` file. This preserves eventual regeneration while distinguishing the post-publication task from an earlier task at the same SQLite revision.

Relevant changes:

- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) adds the overlay revision to inventory/section tasks and their fingerprints; removes the too-early project-header finalizer enqueue.
- [`runtime/rpc/service/source/tree.cppm`](../runtime/rpc/service/source/tree.cppm) exposes and invokes the global-source-published barrier after global files are published.
- [`runtime/rpc/backend_source_rpc_tree.cppm`](../runtime/rpc/backend_source_rpc_tree.cppm) fingerprints published global source members and queues the post-publication inventory refresh.
- [`runtime/rpc/backend_source_rpc_function_artifacts.cppm`](../runtime/rpc/backend_source_rpc_function_artifacts.cppm) also queues regeneration after publishing a standalone global definition file.
- [`runtime/api/project_facade.cppm`](../runtime/api/project_facade.cppm) passes the source-overlay fingerprint into the project task runtime.
- [`runtime/rpc/tests/integration/backend_service_source_artifact_tests.cppm`](../runtime/rpc/tests/integration/backend_service_source_artifact_tests.cppm) waits for the global symbol to appear before asserting the completed section artifact.
- [`runtime/rpc/README.md`](../runtime/rpc/README.md) documents the publication barrier and task identity.

## Problems and Resolutions

- Initial enqueue from project-header finalization was premature: global `.cpp` definitions had not yet been published. Removed that enqueue and moved refresh to a post-global-publication barrier.
- Changing only the SQLite project revision was insufficient because first source materialization is an overlay operation and can leave that revision unchanged. Added the stable source-overlay fingerprint to task identity so a second refresh is not coalesced with the earlier completed raw-byte task.
- An intermediate build failed because an attempted source-tree member name did not exist. The compiler identified the actual API; corrected the usage. This was a code error, not an environment failure.
- Two intermediate migration profiles still produced incomplete initial artifacts. Inspection of their task queues showed a single completed inventory at the old overlay revision. The later publication callback fixed the ordering; the final profile shows a new overlay revision and completed section tasks.

## Validation

- `pnpm run dev:extension:migration` - launched successfully after the final code changes (including frontend/backend compilation). The final fresh migration workspace was `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-HbvlBj`.
- Inspected `recode/globals/default.cpp` and `recode/asm/data.asm` in the fresh workspace. The global `.cpp` was published at 06:26:40 and `data.asm` regenerated at 06:26:41. `data.asm` contained 54 `PUBLIC` declarations, 9 `EXTERN` declarations, and the expected symbol:
  ```asm
  PUBLIC ?engine_state@@3IA
  ; uint4 engine_state (4 bytes)
  ?engine_state@@3IA LABEL BYTE
  ```
- Inspected the runtime SQLite task queue in the same workspace: the post-publication inventory used a new `sourceOverlayRevision` (`14711928994150868343`), and section regeneration tasks completed at that revision without errors.
- `build/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.MaterializesStandaloneMasmDataSections` - passed (1 test; 8.3 seconds reported by Google Test; process exited successfully).
- `git diff --check` - passed. Git only reported the repository's existing LF-to-CRLF notice for `runtime/rpc/README.md`.
- Earlier migration-profile attempts were used diagnostically and did not satisfy acceptance: they produced stale raw-byte artifacts or encountered the corrected compile error described above. The final fresh profile is the acceptance run.
- The full RPC test suite and a full `.asm` compile sweep were not run; this change was covered by the focused integration test and a fresh migration profile artifact inspection.

## Performance and Process Reflection

Elapsed wall-clock time was approximately 51 minutes from task start at 00:37 UTC to completion at 01:28 UTC. Investigation and code iteration accounted for most of the time; there were about five migration-profile attempts, including setup/build time and waiting for fresh migration output. The final incremental migration profile build took approximately 25 seconds. The focused integration test ran once and took 8.3 seconds according to Google Test. The final diff check completed in under one second.

The main inefficiency was validating assumptions about when globals become durable by repeatedly running complete migration profiles. Earlier artifact/task-queue inspection should have identified the actual global source publication barrier before implementing the first scheduling hook. After locating it, one post-publication fingerprint was enough to make the queue refresh deterministic. No parallel agents or worktree conflicts were involved. A similar investigation would be faster by first tracing the task queue's terminal fingerprint, then identifying the exact durable publication callback, and only then running one fresh profile.

## Final Outcome

The first-generation section artifacts now get a new task identity and are regenerated after global source definitions have been published, so they include the current global labels and references without requiring an unrelated rename. A fresh `dev:extension:migration` profile confirmed the expected `engine_state` symbol in `data.asm`, and the focused MASM section integration test passed.

The task payload/fingerprint format changed to schema version 2. Development migration projects with already queued version-1 MASM section tasks may retain obsolete terminal task rows; recreate the development project or run a fresh migration profile to validate the current format. No production project-data compatibility is required by the repository instructions. The full RPC suite and all-region MASM assembler sweep remain unrun because they are outside the focused validation for this task.
