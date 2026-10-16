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
  T00 is ready for its required scoped commit; T01 has not started.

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
- `git diff --check` — passed during final review; the check will be repeated after the task reports are staged.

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

## Final Outcome

T00's correctness matrix, deterministic fixture, standalone baseline runner, old-history semantic test, PE oracle
reference, measured baseline, and full-suite validation are complete. Its scoped commit is created after the final task
report update as `test(storage): establish baseline and scalability fixtures`. The next task is T01; no subsequent
roadmap task may begin until the T00 commit is verified and the worktree is clean. T01–T26 remain outstanding.
