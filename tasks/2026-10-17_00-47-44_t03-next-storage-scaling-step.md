# T03 — Storage Scaling Roadmap

## Task Statement

Stop copying the entire RAM projection on each batch to remove the scale multiplier in `SoftwareModelProjection::apply_batch`. Replace whole-map staging with a measured transactional change journal/undo record, versioned copy-on-write of touched buckets, or a candidate delta that is atomically published. Handle reducer exceptions, malformed input, rollback, cancellation, and concurrent read-only queries at revision boundaries without exposing half-applied state. Preserve deterministic update order, stable entity identity, and interdependent function/symbol/type updates. Treat the design as transitional: avoid creating a large persistent in-memory database that will be discarded when later architecture moves most reads out of materialized RAM.

The plan identifies [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm), [`runtime/projections/projection_coordinator.cppm`](../runtime/projections/projection_coordinator.cppm), and read-only query contracts in [`core/contracts/project_query.cppm`](../core/contracts/project_query.cppm). Exit checks require an intentional mid-apply exception with atomic rollback, parallel snapshots at revisions N and N+1, and evidence that memory use scales with touched items rather than all 10M entities. The work is in the existing separate storage-scaling worktree. As requested, run the full backend suite and create a scoped commit after this numbered task, then verify a clean worktree before T04. The user-requested roadmap goal remains active.

## Execution Timeline

- 2026-10-17 00:47:44 UTC — T03 started after T02 commit `dffa1f6f`; verified the dedicated worktree clean and created this report before inspecting T03 implementation details.
- Approximately 2026-10-17 00:48–00:53 UTC — Traced `apply_batch`, every reducer mutation, pinned query snapshots, the projection contract, and current test/benchmark targets. Confirmed the full-container copy and identified an uncaught reducer exception path.

- Approximately 2026-10-17 00:55–01:02 UTC — Added a standalone projection-apply measurement target. Its first clean focused build exposed an explicit strong-ID conversion error in the new runner; the conversion was fixed and the incremental storage-scaling build then passed.
- Approximately 2026-10-17 01:02–01:05 UTC — Captured old implementation baselines with 100K and 1M model rows. A 1,024-row batch added about 69.7 MB and took 139 ms at 100K, and added about 695 MB and took 1.60 s at 1M.
- Approximately 2026-10-17 01:05–01:08 UTC — Implemented node-handle rollback journaling, reducer exception conversion, cancellation boundaries, query snapshot contract documentation, and three runtime regression tests. The focused runtime build and CTest gate passed.
- Approximately 2026-10-17 01:08–01:10 UTC — First post-change measurements exposed a stale object after restoring a temporary baseline source: its file timestamp predated the compiled object. The measurement was discarded; touching the production source and verifying Ninja recompiled it resolved the issue. Repeated the matched 1,024-row baseline and journal measurements at 100K and 1M, and varied the changed-row count after releasing synthetic input history.
- Approximately 2026-10-17 01:10–01:15 UTC — The first full backend build hit a transient Windows file lock during applocal linking. It stopped before CTest; no matching process remained afterward.
- Approximately 2026-10-17 01:15–01:23 UTC — The incremental full-build retry passed all 62 serial CTest entries, including RPC and architecture integration. Final 1M-row touched-item measurements included batches of 1,024 and 4,096 rows.
- Approximately 2026-10-17 01:23–01:25 UTC — Rebuilt the focused storage-scaling targets after final comment edits; the benchmark and runtime target links succeeded.
- Approximately 2026-10-17 01:25–01:29 UTC — Rechecked the final diff, reducer mutation sites, benchmark records, execution-report content, and whitespace; committed the scoped T03 changes and verified the paired backend/frontend worktrees clean.

## Investigation Findings

`SoftwareModelProjection::apply_batch` copies `instructions_`, `functions_`, `regions_`, `symbols_`, `types_`, `type_files_`, `last_modified_at_`, and `applied_events_` before applying even a one-event batch. `apply_locked` mutates those maps directly; a malformed numeric symbol priority can currently throw from `std::stoi` after earlier events have changed the model. The exclusive projection lock is held for the whole call, and `pinned_snapshot()` takes the matching shared lock while it copies a revision-stamped view, which provides the synchronization point needed to keep readers from seeing in-flight writes.

The existing `IProjection::apply_batch` contract has no cancellation input. The plan's cancellation requirement therefore needs an explicit cooperative cancellation boundary that can be tested without making a durable projection transition interruptible from arbitrary points. A touched-row node-handle journal is the leading design candidate because it can hold prior nodes for rollback without cloning unrelated map contents; its memory and lock-hold cost will be compared with the current implementation using a focused scaling measurement before finalizing the design.

## Implementation Details

Replaced whole-map snapshots in apply_batch with a private node-handle change journal. A journal record is registered
before mutation, retains the prior map or set node, and rolls changes back in reverse order under the exclusive
projection lock. Map updates, removals, idempotency entries, last-modified timestamps, legacy type updates, and
TypeRemoved file bindings all use the journal during a live batch; history rebuild keeps its direct unpublished
mutation path. Reducer exceptions now return a sanitized projection_failure after restoring the previous rows and
revision. Cooperative cancellation is checked before reduction and at event boundaries, and rolls back the whole
direct batch. The default empty CancellationToken is now allocation-free. ProjectionCoordinator explicitly keeps the
post-durable apply step non-cancelable so log, SQLite, and in-memory revisions do not diverge.

Clarified in IProjectQuery that pinned snapshots capture revision and rows at one publication boundary. Added runtime
coverage for a reducer exception after an earlier row replacement, retry of the rolled-back event identity,
pre-cancelled batches, and repeated concurrent snapshots during a 512-row batch.

Added [projection_apply_benchmark.cpp](../tests/storage_scaling/projection_apply_benchmark.cpp), registered it in
[tests/storage_scaling/CMakeLists.txt](../tests/storage_scaling/CMakeLists.txt) and the focused build.bat mode, and
documented it in [tests/storage_scaling/README.md](../tests/storage_scaling/README.md). The standalone runner prepares
history outside its measured window, populates a synthetic symbol model, changes a requested number of existing rows,
samples working set during the update, and records concurrent checkpoint latency to build-tree JSON.

## Problems and Resolutions

The first clean storage-scaling build took about 90 seconds and failed because the benchmark constructed a strong
ProjectId directly from string_view. Converting explicitly to std::string fixed the code; the next focused build passed.
During baseline restoration, an incremental build reused a newer object because the restored source file had an older
timestamp. The resulting first post-change measurement matched the old behavior, so it was discarded; updating the
source timestamp and confirming the compile step forced a valid journal build. The subsequent matched measurements
passed.

Several short tool-construction attempts also failed before modifying tracked source: a PowerShell search had nested
quotes, a source lookup used the wrong path, and patch strings conflicted with JavaScript interpolation or Markdown
backticks. One temporary baseline patch did not match current context and made no change. These retries were tooling
overhead; the stale-object measurement was the only validation result that required explicit invalidation.

The first full backend command stopped during the analyzer constant-propagation test executable applocal link because
Windows reported that a file was being used by another process. No matching build or test process remained afterward.
An incremental retry relinked the target successfully and continued through all tests; the failure was environmental
and did not reproduce.

## Validation

The focused target-graph refresh command
cmd /c "build.bat storage_scaling --clean > build\\t03-storage-scaling-baseline-build.log 2>&1" failed after about
90.2 seconds with C2440 in the new benchmark runner because ProjectId could not be initialized from string_view.
After changing to an explicit std::string conversion, cmd /c "build.bat storage_scaling >
build\\t03-storage-scaling-baseline-build-retry.log 2>&1" passed in 6.6 seconds. Eight subsequent storage_scaling
build invocations covered the reducer, benchmark refinements, and final target links; one restore build took 2.2
seconds but did not rebuild because the source timestamp was older than its object. The forced rebuild took 11.9
seconds and the log confirms software_model_projection.cppm was recompiled.

The final focused runtime command
cmd /c "build.bat runtime --test > build\\t03-runtime-focused-final.log 2>&1" passed in 37.2 seconds. CTest passed
recode_runtime_tests (1/1; 5.90 seconds; total CTest time 6.08 seconds). The log is
[build/t03-runtime-focused-final.log](../build/t03-runtime-focused-final.log).

The benchmark compares the old full-copy implementation and the journal implementation with the same 1,024 changed
rows:

| Model rows | Full-copy batch time | Full-copy sampled working-set increase | Journal batch time | Journal sampled working-set increase |
|---:|---:|---:|---:|---:|
| 100,000 | 138.5 ms | 69,652,480 bytes | 13.6 ms | 102,400 bytes |
| 1,000,000 | 1,602.6 ms | 695,033,856 bytes | 20.8 ms | 581,632 bytes |

An additional 1M-row journal run changed 4,096 rows in 52.2 ms and sampled a 909,312-byte working-set increase.
These are sampled resident working-set measurements, not allocator-exact byte counts. The same 1,024-row update at 10x
the model size remained below 0.6 MB with the journal, while the prior implementation grew from about 70 MB to 695 MB.
No 10M-row model was run: the host had about 10.8 GB free physical memory, and the 1M-row seeded process reached
about 1.8 GB when the seed history was still retained. This is a material scale sample, not a claim of an observed
10M-row run.

The first full command,
cmd /c "set CTEST_PARALLEL_LEVEL=1 && build.bat all --test > build\\t03-full-backend-serial.log 2>&1", ran for about
248.9 seconds before Windows denied an applocal file access while linking
analyzer_constant_propagation_tests.exe; CTest did not start. After confirming no matching process remained, the
incremental retry
cmd /c "set CTEST_PARALLEL_LEVEL=1 && build.bat all --test > build\\t03-full-backend-serial-retry1.log 2>&1" passed
in about 475.5 seconds, including the remaining build and full serial test suite. CTest passed 62/62 in 327.91
seconds; recode_runtime_rpc_tests took 223.22 seconds and architecture_end_to_end_tests took 31.93 seconds. The
successful log is [build/t03-full-backend-serial-retry1.log](../build/t03-full-backend-serial-retry1.log); the
transient file-lock failure is recorded in [build/t03-full-backend-serial.log](../build/t03-full-backend-serial.log).

After the full suite, the final focused storage-scaling build
`cmd /c "build.bat storage_scaling > build\\t03-storage-scaling-final-review-build.log 2>&1"` passed in about
29.4 seconds and rebuilt the runtime and benchmark targets. Its log is
[build/t03-storage-scaling-final-review-build.log](../build/t03-storage-scaling-final-review-build.log).

Final source review confirmed that all associative model mutations in apply_locked go through journal-aware helpers,
and `git diff --check` passed. Formatting and static-analysis tools were not run because they were not requested.

## Performance and Process Reflection

Task start time was 2026-10-17 00:47:44 UTC; commit and clean-worktree verification completed at approximately 01:29 UTC, for about 41 minutes total.
Approximate allocation: 7 minutes source and API investigation, 10 minutes implementation/test/report editing, 19
minutes build and test waiting, about 2 minutes direct benchmark runtime, and about 2 minutes to tooling retries,
report capture, and final review. Categories are rounded and include command startup and bounded waits.

The storage_scaling wrapper ran 10 times: one clean target-graph refresh failed after 90.2 seconds, and nine
incremental invocations followed; one restore invocation took 2.2 seconds but did not rebuild because timestamps
were stale. The final focused build took 29.4 seconds; other focused build durations ranged from 4.8 to 25.4 seconds.
Runtime tests ran twice; the final focused command took 37.2 seconds and CTest 6.08 seconds. The full backend command ran twice: the first 248.9-second
attempt failed at a Windows applocal file lock before CTest, and the 475.5-second incremental retry passed all 62
tests. CTest ran once in the successful full command for 327.91 seconds; the RPC and architecture end-to-end tests
took 223.22 and 31.93 seconds.

The standalone benchmark ran 11 times: two full-copy one-event pilots, two full-copy 1,024-row baselines, two
journal one-event sampler pilots, one discarded stale-object measurement, two matched 1,024-row journal runs, and
two fixed-model touched-row probes. 100K runs took about 1.0–1.2 seconds including model seeding; 1M runs took about
10.2–13.5 seconds. No 10M run was attempted because
the 1M seeded process used about 1.8 GB before releasing history and free physical memory was about 10.8 GB. No
formatting or static-analysis check was run because neither was requested. No parallel-agent, worktree, rebase, or
blocked-file conflicts occurred.

Time lost to setup was about 3 minutes, mainly patch-string quoting attempts and diagnosing/restoring a stale build
object. The full build had one transient file-lock retry. A similar task would be faster by preserving timestamps when
switching source revisions, checking compile logs before accepting an incremental measurement, and including the
changed-row parameter in the first benchmark draft.

## Final Outcome

T03 implementation, focused benchmark, documentation, and validation are complete. Whole-map batch copies are replaced
with a row-level rollback journal; reducer exceptions and cancellation preserve the previous revision; query snapshots
remain revision-consistent; and all 62 backend tests pass. The matched 100K/1M measurements show lower apply time and
sampled working-set growth. The 10M-row model was not directly exercised because of host memory limits, so that
remains a scale-validation limitation. The scoped commit `perf(projection): apply bounded transactional deltas` was
created, and the backend plus paired frontend worktrees were verified clean.
