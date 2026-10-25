# Storage Scaling Roadmap Execution

## Task Statement

Implement the user-provided `RECODE_STORAGE_SCALING_IMPLEMENTATION_PLAN.md` in the specified dependency order, in a
dedicated worktree. The roadmap contains 27 distinct tasks, T00 through T26, covering baseline measurement; event
deduplication and streaming; transactional projection and SQLite write paths; immutable object and captured-input
storage; packed instruction publication and lazy queries; legacy migration and event-history deduplication;
checkpointed/indexed SQLite reads and bounded caches; entity, data-object, XREF, CFG, and High-Pcode persistence;
schema evolution; hypothesis provenance and incremental invalidation; branch/export/garbage-collection safety; and
final 10M-instruction/200K-function certification.

Preserve the roadmap's event-sourced semantics and public RPC behavior unless a versioned migration is supplied, keep
authoritative inputs and user facts recoverable, make SQLite rebuildable, bound RAM use, preserve old-project
compatibility, and measure rather than invent performance claims. Because the user explicitly directed this work to
the attachment, its implementation requirements are the roadmap specification; repository `AGENTS.md` instructions
continue to apply. After every numbered task, run the full backend suite with `build.bat all --test`, inspect actual
results, perform task-specific checks, and create one scoped commit only after the suite is green. Do not proceed to
the next task until the commit exists and the worktree is clean. The user explicitly requested that a goal be set; a
goal was created for this work.

## Execution Timeline

- 2026-10-16 22:23:46 UTC — Task started; read the attached roadmap and created the requested goal.
- 2026-10-16 22:24 UTC — Confirmed the source checkout was clean, resolved the paired frontend checkout with the
  repository path script, and created the dedicated backend/frontend worktree pair with
  `scripts/create_agent_worktree.bat storage-scaling`.
- 2026-10-16 22:24:28 UTC — Started T00 and created its separate task report before investigation or edits.
- 2026-10-16 22:24–22:34 UTC — Audited current event kinds, schema/version behavior, field ownership, producer and
  reducer paths, SQLite and RAM projections, RPC query routes, and existing old-history/PE semantic tests.
- Approximately 22:34–22:43 UTC — Implemented the T00 deterministic fixture, storage benchmark, old-frame replay test,
  build mode, and baseline/field-matrix documentation. Focused build iterations exposed and resolved a C++ module
  boundary error, a missing namespace alias, a Windows file-handle cleanup failure, and an initially disabled SQLite
  `dbstat` feature.
- Approximately 22:43 UTC — T00 focused fixture tests and benchmark passed after enabling the existing vcpkg SQLite
  `dbstat` feature.
- Approximately 22:40–22:50 UTC — Ran `cmd /c build.bat all --test`; the complete backend build and all 62 CTest
  entries passed. The exact 10K metrics were captured again afterward because the earlier build-report directory was
  no longer present.
- 2026-10-16 22:50:59 UTC — Retained T00 `metrics.json` was validated; all 44 `dbstat` entries summed to the reported
  SQLite page allocation.
- Approximately 22:52 UTC — Reviewed the T00 report, final diff, CTest inventory, and storage module-local wrapper.
- 2026-10-16 22:53 UTC — Committed T00 as `9bc8de9b` (`test(storage): establish baseline and scalability fixtures`)
  and verified its worktree was clean before starting T01.
- 2026-10-16 22:54:42 UTC — Started T01 and created its separate execution report before investigating the append path.
- 2026-10-16 23:04–23:15 UTC — Implemented and measured indexed idempotency lookup, collision and concurrency tests,
  and an opt-in SQLite-versus-RAM comparison benchmark. Focused runtime validation passed twice; T01's mandatory full
  backend gate is now in progress.
- 2026-10-16 23:15–23:33 UTC — The first T01 full build stopped late with a truncated diagnostic. Two log-captured
  reruns completed the build and ran 62 CTest entries; each passed 61/62 because the redirected log itself was under
  `build/test-reports`, which `architecture_end_to_end_tests` clears before generating its report.
- Approximately 23:33–23:39 UTC — Moved the captured log to `build/` and reran the full suite with
  `CTEST_PARALLEL_LEVEL=1`; all 62 CTest entries passed in 334.79 seconds. `ctest --test-dir build -N` listed all 62
  tests. T01 is ready for its scoped commit before T02 begins.
- 2026-10-16 23:42:44 UTC — T02 started and its execution report was created before investigation.
- Approximately 23:50–2026-10-17 00:06 UTC — Implemented streaming log recovery, bounded history visitors and ordered commit chunks; added compatibility, retry, overflow, and memory-budget coverage; captured the 100K/1M measurements.
- Approximately 00:10–00:22 UTC — The first full backend gate passed 62/62. Final audit added the missing child-process `before_commit_flush` boundary; the generated crash snapshot was reviewed and updated.
- Approximately 00:25–00:32 UTC — The final sequential full backend gate passed 62/62 in 379.23 seconds of CTest time. T02 is ready for its scoped commit; T03 remains gated on the commit and clean worktree.
- Approximately 00:32–00:45 UTC — Final review caught and fixed same-batch EventBus delivery after an in-callback unsubscribe. Added a regression test, then reran the full backend suite: 62/62 passed with 312.97 seconds of CTest time.
- 2026-10-17 00:46:55 UTC — Committed T02 as `perf(events): stream and bound history processing` and verified the paired worktree clean before starting T03.

- 2026-10-17 02:42:34 UTC - Started T06 and created its required execution report before source investigation.
- Approximately 03:06-03:11 UTC - T06 first serial full backend gate passed 62/62. Final source review then found analysis paths still depending on the informational source locator; those paths and the recovery test were corrected.
- Approximately 03:14-03:19 UTC - T06 full rerun passed 61/62 because of one debugger pause timeout; the focused debugger test passed, and the final serial full gate passed 62/62 by 03:24 UTC.
- 2026-10-17 03:28:40 UTC - Committed T06 as `storage(input): pin and capture binary artifacts` after the final 62/62 backend gate; both paired worktrees were clean.

## Implementation Details

- Backend work is isolated in the dedicated `storage-scaling` worktree/branch; the paired frontend worktree is
  untouched. The project worktree script created the pair from backend base `c7af457b` and frontend base `c3c76bd`.
- T00 adds a seeded, bounded fixture and standalone benchmark under
  [`tests/storage_scaling`](../tests/storage_scaling/README.md), with a focused `storage_scaling` build mode and a
  legacy single-frame semantic replay test. It adds the `dbstat` feature to the existing SQLite vcpkg dependency.
- T00 records the current event registry, field-preservation matrix, replay/query routes, relevant RPC surfaces, old
  history semantic oracle, PE snapshot, baseline metadata, and measured 10K results in
  [`STORAGE_BASELINE.md`](../runtime/storage/STORAGE_BASELINE.md). Detailed T00 implementation, validation, failures,
  and timing are in [the T00 execution report](2026-10-16_22-24-28_t00-storage-baseline.md).
- The captured T00 10K run had seed `20261016`, 10,001 total events, 2,207,671 payload bytes, 10,000 instruction
  rows, 313 hot-target references, 9.41 seconds ingestion, 3.82 seconds replay, 1.9 µs query P95, and 82,407,424
  bytes peak process working set. It is a baseline measurement only; it makes no 10M/200K performance claim.
- T00's scoped commit is `9bc8de9b`. T01 currently replaces both committed and in-batch linear idempotency scans with
  full-key-checked hash indexes, rebuilds the committed index during authoritative recovery, and instruments bounded
  candidate/collision counts. Its focused runtime tests cover source-service compatibility, project scoping, staged
  and committed conflicts, forced hash collisions, and concurrent same-key commits.
- T01's standalone measurements show 100K/1M unique event ingestion at 824 ms/9.11 s and recovery at 416 ms/5.25 s.
  The measured 1M all-RAM index lower bound was 24,388,608 bytes; the isolated SQLite key table was 64,741,376 bytes
  plus a 327,680-byte lower bound for the 4,096-entry recent cache. Details and limitations are in the
  [T01 execution report](2026-10-16_22-54-42_t01-index-event-dedup.md).
- T02 replaces whole-file event-log recovery and `records_` retention with bounded frame scanning and local offsets, adds count/byte-bounded history visitation and projection rebuild, and publishes large operations through ordered atomic chunks with same-key retry of a committed prefix. EventBus subscription lookup is project-indexed and snapshots only that project's actual callbacks per envelope, preserving unsubscribe behavior inside a batch. Its 1M append benchmark measured 102,072,320 bytes peak working set versus T01's 1,123,446,784 bytes. The child-process matrix now covers frame header, payload prefix, pre-flush, and post-flush termination. Details, limitations, command failures, and timings are in the [T02 execution report](2026-10-16_23-42-44_t02-stream-bound-history.md).

## T03 Completion Summary

T03 replaces whole-model copies during projection apply with a node-handle rollback journal, catches reducer exceptions,
supports cooperative cancellation at event boundaries, and documents atomic pinned-snapshot publication. For a matched
1,024-row update, the 1M-row model measurement fell from 1.60 s and about 695 MB sampled working-set growth to 20.8 ms
and about 0.58 MB; at 100K rows it fell from 139 ms/about 69.7 MB to 13.6 ms/about 0.10 MB. The full serial backend
suite passed 62/62. A 10M-row model was not run because of host memory limits. See the [T03 execution report]
(2026-10-17_00-47-44_t03-next-storage-scaling-step.md) for timing, limitations, and validation details.

## T04 Completion Summary

T04 adds a bounded reusable SQLite write-statement cache, typed text/integer/BLOB binding, one checkpoint upsert per
batch, aggregate write telemetry, and removes the redundant PASSIVE checkpoint after every committed batch. It keeps
WAL plus FULL synchronous durability and leaves the existing production PRAGMA defaults unchanged after a measured
10K tuning sweep and 100K comparisons. The final 10K run measured 1.55 s ingestion and 0.64 s replay; the final 100K
run measured 17.91 s ingestion and 7.88 s replay with 9 statement preparations for 714,069 writes. The full serial
backend suite passed 62/62. T04 is committed as `perf(sqlite): batch prepared writes and checkpointing`. See the [T04
execution report](2026-10-17_01-29-10_t04-sqlite-write-path.md) for benchmarks, fault-injection coverage, validation,
and workflow timing.

## T06 Completion Summary

T06 adds [`input_manifest.cppm`](../runtime/project/input_manifest.cppm), which captures the primary executable into the T05 immutable object store and publishes a checksummed manifest binding the exact source digest and size to its PE loader/mapping facts. Legacy projects capture bytes from their known path on first load; portable projects restore verified bytes from the immutable object after the original path disappears. Reopening rejects a changed original file, verifies object integrity, and preserves the old locator only as provenance. Project loading, resource currentness, and compatibility analysis now read the verified materialization. Large PE inputs (16 MiB and above) retain their source bytes in a read-only OS mapping rather than a second complete heap copy. The manifest distinguishes section file-backed bytes from zero-fill and records relocations/preferred base without claiming that this loader applies relocations or project patches.

Coverage includes source deletion followed by session reopen and analysis, same-size mutation rejection, corrupted-object rejection, sparse section tails, and copied-project portability. The required final serial backend gate passed 62/62; CTest took 249.04 seconds. One earlier final-code attempt was 61/62 due a timing-sensitive debugger pause timeout; the isolated debugger case and subsequent full gate passed. Details, all retries, logs, and timing estimates are in the [T06 execution report](2026-10-17_02-42-34_t06-pin-capture-binary-artifacts.md). T06 is complete in the scoped commit `storage(input): pin and capture binary artifacts`.

## T07 Completion Summary

T07 adds [`instruction_chunk.cppm`](../runtime/storage/listing/instruction_chunk.cppm) and
[`instruction_chunk_directory.cppm`](../runtime/storage/listing/instruction_chunk_directory.cppm): deterministic
version-one 256 KiB aligned scopes, full-width address deltas, context intervals, ambiguity/provenance, sparse masks
and typed extension facts, exact/range/overlap lookup, candidate-safe context validation, and immutable scope
replacement/partial repair. The format caps records at 200,000, context values and expanded text at explicit bounds,
one instruction at 1 MiB, and the complete chunk at 64 MiB. Tests include 100,001 entries, 300-byte instruction
lengths, interleaved context intervals, malformed offsets, unsupported versions, repairs, and parity against the
legacy listing event on a real PE executable. The real decoder identity binds the SLA digest and versioned PE/Sleigh
adapter tokens. Durable directory publication and replay integration remain T08 responsibilities.

The standalone benchmark compares delta/fixed-width starts and AoS/SoA layouts, and raw/LZ4/Zstandard packs for
100,001 synthetic records and 153,734 decoded instructions from a real PE slice. In the final single run, delta layouts
used 200,002 bytes for synthetic records and 307,469 bytes for the PE sample, versus 800,008 and 1,229,872 bytes for
fixed-width offsets. The complete measured chunks ranged from 1,009,058 to 1,712,342 uncompressed bytes. LZ4 and
Zstandard reduced the synthetic pack to 8,128 and 5,338 bytes; on the PE sample they used 203,216 and 102,759 bytes.
These are one-run measurements, not production codec defaults; the benchmark JSON and the full metric table are in
[`tests/storage_scaling/README.md`](../tests/storage_scaling/README.md).

The final serial backend gate passed 62/62; CTest took 250.74 seconds and the complete `build.bat all --test`
command took 7 minutes 2.8 seconds. The scoped commit subject is
`storage(listing): define and verify instruction chunks`. Implementation details, every failed attempt, focused
validation, benchmark measurements, and process timing are in the [T07 execution report]
(2026-10-17_03-29-16_t07-instruction-chunk-format.md).
## Problems and Resolutions

- The first focused build attempts exposed source-structure and test-cleanup errors; these were fixed within T00 and
  are documented with durations in the [T00 report](2026-10-16_22-24-28_t00-storage-baseline.md).
- The first benchmark attempt could not query `dbstat` because the repository's existing SQLite package feature was
  disabled. The vcpkg port already supports the feature; it was enabled in the project manifest and the build
  succeeded without adding a dependency.
- CTest inventory before `build.bat all` showed expected missing-executable warnings because the focused mode had
  compiled only its selected target. A post-full-build inventory listed all 62 tests without warnings.
- The first successful benchmark output directory was absent on a later inspection. Its cause was not isolated; the
  benchmark was repeated after the suite and its metrics were immediately copied into the checked baseline document.
- Two patch-context failures, one PowerShell parser failure, and one shell-quoted search failure made no source edits;
  each was retried with a narrower command or current-file context. Detailed diagnostics are in the T00 report.
- The first T03 full backend build stopped on a transient Windows file lock during applocal linking; no matching process
  remained afterward. The incremental retry completed the build and all tests. A separate temporary stale-object
  measurement was discarded after checking source and object timestamps, then repeated after a forced source rebuild.

## Validation

- `cmd /c scripts/show_project_paths.bat` — passed; resolved the expected paired backend/frontend checkouts.
- `cmd /c scripts/create_agent_worktree.bat storage-scaling` — passed (exit code 0); created the required worktree
  pair and task branches.
- `cmd /c build.bat storage_scaling --test` — focused target passed after the dependency change; three GoogleTest
  cases passed. Earlier failed iterations and durations are captured in the T00 report.
- `cmd /c tests\storage_scaling\build.bat --test` — passed twice; verified the corrected local wrapper path and the
  final test source state.
- Standalone 10K storage benchmark — passed after `dbstat` was enabled; emitted `status: valid`, and its 44 SQL-object
  allocated byte values sum to exactly 5,150 × 4,096 = 21,094,400 bytes.
- `cmd /c build.bat all --test` — exit code 0; full backend CTest suite passed 62/62 tests. CTest reported 247.78
  seconds total test time; the complete command took an estimated 9 minutes 4 seconds including the full build.
- `ctest --test-dir build -N` — after the full build, listed 62 registered tests with no missing-executable warnings.
- T07 final `cmd /c "set CTEST_PARALLEL_LEVEL=1&& build.bat all --test > build\t07-full-backend-test-final.log 2>&1"` passed all 62 tests. CTest reported 250.74 seconds; log creation-to-close time was 7 minutes 2.8 seconds. The focused runtime suite passed 1/1, and the standalone real-PE/layout/codec benchmark passed after byte-for-byte reconstruction checks.
- `git diff --check` — passed during final review; the check will be repeated after the task reports are staged.
- `cmd /c build.bat runtime --test` — T01 focused runtime gate passed twice, with `recode_runtime_tests` 1/1 each
  time. The latest run took 36.9 seconds including build/reconfiguration, and CTest reported 5.85 seconds.
- T01's 100K and 1M event-log and RAM-versus-SQLite benchmark runs passed their integrity checks; their JSON reports
  are under the ignored build output directory. The first full T01 build failed late with a truncated diagnostic; a
  log-captured rerun built successfully but CTest passed 61/62 because the stdout log was under the report directory
  that `architecture_end_to_end_tests` resets. The final sequential full gate, with its log outside that directory,
  passed all 62 entries; CTest reported 334.79 seconds. Its log is at
  [`build/t01-full-backend-serial.log`](../build/t01-full-backend-serial.log).

T02 focused runtime/project tests passed, as did the 100K/1M append and recovery benchmarks. The first focused runtime run after adding the final pre-flush crash case failed only because its reviewed Markdown snapshot had not yet been updated; after updating it, the focused test passed. Final review added an EventBus unsubscribe regression test, which passed focused runtime validation. The third serial `cmd /c "set CTEST_PARALLEL_LEVEL=1 && build.bat all --test > build\t02-full-backend-serial.log 2>&1"` gate passed 62/62; CTest time was 312.97 seconds. Its log is at [`build/t02-full-backend-serial.log`](../build/t02-full-backend-serial.log).

T03 focused runtime tests passed with exception rollback, cancellation, and concurrent snapshot checks. The full serial
backend gate passed 62/62; CTest took 327.91 seconds. Its log is at
[`build/t03-full-backend-serial-retry1.log`](../build/t03-full-backend-serial-retry1.log). The first full command
failed before CTest on a transient applocal file lock; details are in the
[T03 report](2026-10-17_00-47-44_t03-next-storage-scaling-step.md).

T04's typed-binding/cache-invalidation tests, batch aggregate metrics and checkpoint test, and trigger-injected rollback
test passed. `build.bat storage_scaling --test` passed twice and `build.bat runtime --test` passed three times after
one compile-only failure was fixed. The final `cmd /c "set CTEST_PARALLEL_LEVEL=1&& build.bat all --test >
build\\t04-full-backend-test.log 2>&1"` gate passed all 62 tests; CTest reported 300.03 seconds and the full command
took about 10 minutes 45 seconds. Its output is at [`build/t04-full-backend-test.log`](../build/t04-full-backend-test.log).

T06 took approximately 46 minutes from its 02:42:34 UTC start through the 03:28 UTC commit. Estimated time: 7 minutes investigation, 10 minutes implementation/review, 21 minutes build/test execution and waits, and 8 minutes reporting, worktree review, and commit. Three full suite attempts were required: two passed 62/62 and one failed only the debugger pause timing case. Focused source/currentness and debugger checks passed. No worktree conflicts, rebases, or duplicate work occurred. Further timing and retry detail is recorded in the T06 report.

T06 validation had two green full backend gates (62/62), one 61/62 run with a debugger timing failure, a passing focused retry, and a final 62/62 serial gate. The final command was `cmd /c "set CTEST_PARALLEL_LEVEL=1&& build.bat all --test > build\t06-full-backend-test-rerun.log 2>&1"`; CTest reported 249.04 seconds. See the [T06 report](2026-10-17_02-42-34_t06-pin-capture-binary-artifacts.md) for the focused commands and earlier failures.

## Performance and Process Reflection

- Elapsed time from task start at 22:23:46 UTC to the current T00 review at approximately 22:52 UTC is about 28
  minutes. The T00-specific elapsed time from 22:24:28 UTC is approximately 27 minutes.
- Approximate T00 time allocation: 7 minutes source investigation, 9 minutes implementation/documentation/review,
  about 11 minutes for builds and the full backend gate, and about 1 minute for benchmark capture and final checks.
  The command categories overlap where execution waited on build/test processes; estimates are rounded.
- Focused storage builds ran five times due to four actionable compile/test/dependency findings and one final green
  build. The module-local wrapper ran twice. The standalone benchmark ran three times: one failed 11.4-second run,
  one successful 10.6-second run whose generated output later was absent, and one final successful 14.7-second capture.
  The full backend suite ran once after implementation changes.
- The Windows command runner returns after 30 seconds for long commands, so the approximately 9-minute full build and
  test command needed 17 continuation waits plus a short final wait. This overlapped its runtime and did not add
  separate idle time. No agent, worktree, rebase, or duplicate-work conflicts occurred.
- A similar task would be faster by checking supported vcpkg SQLite features before implementing a `dbstat` consumer
  and preserving the baseline summary before running the suite that shares the build-report directory.
- T01 ran about 45 minutes from 22:54:42 to 23:39:39 UTC: roughly 5 minutes source investigation, 10 minutes
  implementation/review, 3 minutes benchmark execution, 4 minutes focused build/test time, 18 minutes full-gate
  execution, and 5 minutes report/final-diff review. These are rounded estimates and some command waits overlap.
  Four full command attempts were needed: one late build failure with a truncated diagnostic, two CTest runs that
  passed 61/62 because the captured log was inside the directory a test resets, and the final 62/62 pass. Moving the
  log outside `build/test-reports` resolved the harness issue. No parallel agents, worktree conflicts, rebases, or
  duplicated edits occurred.

T02 took about 64 minutes from 23:42:44 to 00:46:55 UTC. Approximate allocation was 7 minutes investigation, 14 minutes implementation/test authoring, 8 minutes focused build/test work, 28 minutes across three full build-and-test gates, 3 minutes benchmarks, and 4 minutes final review/report/commit; estimates overlap and are rounded. All three gates passed 62/62 with CTest times of 362.35, 379.23, and 312.97 seconds. One focused run took 16.85 seconds to expose a stale golden snapshot; updating it resolved the issue. The unsubscribe regression passed in a 21.70-second focused run. No worktree or agent conflicts occurred. The command runner's 30-second yield limit required bounded continuations for the final gate.

T03 took about 41 minutes from 00:47:44 UTC through its scoped commit and clean-worktree verification. Approximate allocation was 7 minutes investigation, 10 minutes implementation and test authoring, 19 minutes build/test waiting, 2 minutes benchmark execution, and 3 minutes reporting and final review. One full backend gate failed before CTest on a transient Windows applocal file lock; the incremental retry passed all 62 tests in 327.91 seconds. The focused runtime suite passed, and the benchmark ran 11 times. There were no worktree, rebase, or parallel-agent conflicts.

T04 took about 41 minutes. Approximate allocation was 8 minutes investigation/baseline capture, 10 minutes editing and
test authoring, 4 minutes benchmark execution, 2 minutes focused build/test execution, 10 minutes 45 seconds on the
full build and backend test gate, and 6 minutes reporting/commit/review; estimates are rounded and overlap. The full
backend gate ran once, with 300.03 seconds of CTest time. Fourteen benchmark invocations passed, including a seven-run
10K tuning matrix that took 21.4 seconds total. No worktree or parallel-agent conflicts occurred. Initial path/shell
syntax mistakes and several compile or patch-context retries were recorded in the T04 execution report; validating
module paths and result types before editing would reduce similar setup overhead.

T05 implementation, validation, commit, and paired-worktree verification took about 30 minutes. The new immutable pack
store passed the required full backend gate once: 62/62 tests, 238.69 seconds of CTest time, and 8 minutes 51 seconds
total command time. A focused runtime pass and the object codec/inline-size benchmark also passed. The benchmark
recommended a 1 MiB inline limit on the measured filesystem; at 4 MiB, raw packs used fewer allocated bytes. A
non-fatal C++ module dependency-location diagnostic appeared during the full build but did not affect its exit status
or test results. T05 is complete in commit `storage(objects): add immutable verified object packs`; detailed iterations
and retry costs are in
[`2026-10-17_02-10-44_t05-immutable-object-store.md`](2026-10-17_02-10-44_t05-immutable-object-store.md).

## Final Outcome

T00-T07 are complete in scoped commits, each with a dedicated execution report and full backend validation. T08-T26 remain outstanding.
