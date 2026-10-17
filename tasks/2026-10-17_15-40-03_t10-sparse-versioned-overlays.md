# T10 - Model Interactive Listing Edits as Sparse Versioned Overlays

## Task Statement

Implement T10 from the attached storage scaling plan in the dedicated paired backend/frontend worktree. Complete plan subtasks sequentially; after each subtask, run the full backend test suite, commit it, and only then proceed. T10 must represent user disassembly decisions, instruction replacement, undefinition, masks/context overrides, and user-approved alternatives as stable, ordered events and sparse SQLite overlays keyed by logical address and candidate scope. Resolve active listing state from immutable base chunks plus ordered overlays, validate optional base-publication preconditions with explicit conflict behavior, and preserve alternatives and overlapping candidates while providing a deterministic selected view for legacy consumers.

When bytes or instruction boundaries change, invalidate dependent direct-flow references, function membership, source maps, and per-function graph caches only within affected project regions. Include coverage for a one-instruction edit in a 10-million-instruction listing, undo/replay, alternatives, overlapping candidates, stale-base conflicts, and graph/XREF invalidation. Compaction is not required in this subtask. Run the complete backend suite and commit the subtask as storage(listing): add sparse versioned overlays before starting T11.

The attached document is the implementation specification. The user's request and repository AGENTS.md govern execution order, paired worktrees, reporting, validation, and commits.

## Execution Timeline

- 2026-10-17 15:40:03 UTC - Started T10 after T09 backend commit f8a26549; created this report before inspecting T10 implementation sources.
- 15:40-16:11 UTC - Reviewed T10 requirements and existing implementation. Kept the live T09 session isolated by using a separate build directory and publication root.
- 15:51 UTC - Initial RPC build into the default output directory failed in about 0.46 s because Windows held backend files open for the live T09 session. Switched to the isolated build/publish paths. Three initial runtime compile attempts then exposed and resolved event initializer, address-space conversion, and query helper/lambda issues.
- 15:54-16:05 UTC - Isolated runtime and RPC builds and an initial focused runtime test passed. Added selected-flow recomputation, XREF restoration coverage, scale measurement, storage/RPC docs, and duplicate override-ID handling; these changes required later focused and full validation.
- 18:25-18:29 UTC (estimated) - Confirmed the 10M benchmark result. Frontend typecheck and unit tests passed. Final focused runtime and isolated RPC checks passed after retry-key and base-flow provenance assertions.
- 18:30-18:36 UTC (estimated) - Started the full backend suite. The isolated publish root lacked checked-in Sleigh specifications; copied the required inputs into the isolated root without changing tracked files.
- 18:37-18:45 UTC (estimated) - A full run passed 61/62 targets in 426.77 s. The protocol method coverage fixture omitted the new RPC method; added it and verified the focused protocol test.
- 18:46 UTC - ctest --test-dir build-t10 -N confirmed 62 registered tests. The focused RPC metadata test passed 1/1 in about 18 s.
- 18:48-18:56 UTC (estimated) - Final build.bat all --test passed all 62/62 targets; CTest reported 420.90 s total.
- 18:57-19:01 UTC (estimated) - Ran frontend pnpm run dev:extension:real:ready; it exited 0 and started the VS Code Extension Development Host in ready mode. Reviewed backend/frontend diffs and finalized this report.

## Implementation Details

Added version-one InstructionOverrideChanged events and the typed SetInstructionOverride command for replacement, undefinition, masks, processor context, alternatives, and revert/restore. The SQLite reducer transactionally validates active base publication and stores edits in the sparse listing_instruction_overlays table. Listing reads compose overlays over verified immutable chunks for loaded scopes and preserve overlapping candidates. See [event contracts](../core/events/code_events.cppm), [command contract](../core/contracts/command.cppm), [project session](../runtime/project/project_session.cppm), [SQLite projection store](../runtime/storage/sqlite_projection_store.cppm), and [listing query](../runtime/storage/sqlite_listing_query.cppm).

Direct-flow references are recomputed for edited addresses. Function membership and blocks are invalidated only for functions touching the bounded edit neighborhood; stale CFG reads are blocked, and generated source artifacts are refreshed or dropped as appropriate. The RPC contract and compatibility delete flow are documented in [RPC API](../runtime/rpc/API.md); projection behavior is documented in [storage overview](../runtime/storage/README.md), [event and SQLite guide](../runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md), and [listing module guide](../runtime/storage/listing/README.md).

Added [runtime integration coverage](../runtime/tests/event_projection_runtime_tests.cppm) for stale-publication conflict rollback, replacement, mask/context, overlapping alternatives, undefinition, undo/redo, base-flow restoration, function invalidation, replay, and unchanged chunk/instruction row counts. Extended the standalone [listing scale benchmark](../tests/storage_scaling/listing_chunk_import_benchmark.cpp) to measure one edit after listing traversal and record edit duration plus chunk/overlay counts. The 10M benchmark measures the coordinator commit and local storage/query projection, not the complete VS Code listing-render path.

## Problems and Resolutions

- The default RPC build failed because the active backend process held output files open. Isolated build and publication directories resolved the lock without stopping the existing session.
- Initial runtime compile attempts failed on implementation issues: event field initializer type (~34.8 s), string-view/address-space conversion (~4 s), lambda-name collision and unqualified hex decoder (~16.6 s), and returning Result<ObjectMetadata> from a Result<void> function (~21.4 s). Corrected these; subsequent isolated builds passed.
- Replay tests initially failed on duplicate overlay primary keys (three attempts, about 13 s each). Changed replay to accept an identical payload idempotently and reject a conflicting payload, and reset the in-memory override address map during projection rebuild. Later focused runtime tests passed.
- First full suite failed because the isolated publication root lacked required .sla files; 37/62 targets reported missing inputs (CTest 17.71 s; command duration was a few minutes, estimated from the run). The next attempt failed again in 22.39 s because CMake retained the cached Sleigh path. Copied the two checked-in specifications into the cached isolated source root.
- The third full suite passed 61/62 in 426.77 s; its sole failure was a test fixture that did not list the new instruction/override RPC method. Updated the fixture; focused verification and the subsequent full suite passed.
- The 10M benchmark emitted one OpenTelemetry SDK error-level message while its machine-readable report remained valid; no cause was inferred from that message. Benchmark scope is limited to the storage/event/query projection layer.

## Validation

Final backend validation passed:

- build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.SparseInstructionOverlaysComposeAndReplayWithoutRewritingChunks - CTest 1/1; test 0.75 s; command about 53 s.
- build.bat rpc using the isolated build and publish roots - compile passed in about 107 s.
- build.bat rpc --test --gtest_filter=RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher - CTest 1/1; command about 18 s.
- ctest --test-dir build-t10 -N - confirmed 62 registered tests.
- Final build.bat all --test - passed 62/62; CTest total 420.90 s. The RPC runtime and architecture end-to-end integration targets took 407.31 s and 327.27 s respectively. The full suite command was run four times: two environment-path failures, one test-fixture failure, and this final pass.

The standalone 10M benchmark passed with 10,000,000 exact queries/traversal records, 39 durable chunks, maximum lazy page size 512, a 265.943 ms single edit, 39 chunks both before and after, and one sparse overlay row. The report is under build-t10/test-reports/storage-scaling/; end-to-end benchmark wall runtime was about 261.8 s.

Frontend validation passed: pnpm run typecheck in 18.77 s; pnpm test passed its tooling (20), Webview (331), source-mapping/debugger (18), extension (167), and observability (21) test groups plus two standalone source-mapping scripts; total command time was about 269 s. The required pnpm run dev:extension:real:ready exited 0 and launched the integrated ready-mode VS Code session. A nonfatal npm config/TLS warning appeared in its log.

git diff --check passed in both worktrees; Git emitted only expected LF-to-CRLF notices for four backend files. Detailed command logs are retained in the isolated build tree, including t10-full-backend-suite.log through t10-full-backend-suite4.log, focused logs, frontend logs, and the benchmark log. Local build and publication directories are untracked and excluded from the commit.

## Performance and Process Reflection

Elapsed wall time was approximately 3 hours 21 minutes from 15:40:03 to 19:01:31 UTC, including the 10M benchmark, all validation attempts, setup, and interruptions. Measured long-running validation included four full backend-suite attempts (about 17.71 s, 22.39 s, 426.77 s, and 420.90 s of CTest time), the 261.8 s benchmark, and about 269 s for frontend tests. The focused runtime test command took about 53 s, focused RPC test about 18 s, isolated RPC build about 107 s, and typecheck 18.77 s. Editing/investigation/setup and command startup/compile overhead are estimated together at roughly 90 minutes; waiting for long test/build processes and the benchmark accounted for roughly 45 minutes, with the remainder spent on implementation, review, and integration. These category estimates are approximate because they were reconstructed from command logs and UTC milestones.

The full suite was intentionally repeated four times because each run exposed a distinct missing environment input or test fixture, followed by a required clean pass; the long final run was not repeated after success. Focused checks provided faster feedback for each fix. No parallel agents or worktree conflicts occurred. The only output lock was avoided by using task-specific build and publication directories. A preserved isolated CMake source-root configuration with all required Sleigh inputs would have avoided the two environment-related full-suite retries.

## Final Outcome

T10 is implemented and validated. Sparse overlays preserve immutable chunks, stable ordered user edits, candidate alternatives, and bounded invalidation; focused runtime/RPC checks, the 10M storage-layer benchmark, frontend checks, integrated ready launch, and the required final backend suite all passed. The backend subtask is ready to commit as storage(listing): add sparse versioned overlays; the paired frontend contract/notification work is ready for its own commit. No compaction was undertaken because T10 does not require it.
