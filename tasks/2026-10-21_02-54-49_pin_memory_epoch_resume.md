# Pin Memory Epochs in Resumable Dependency State

## Task Statement

Continue the Program Semantic Model implementation described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, following checkpoint `4fefacc8`. Address the remaining P3 requirement for explicit whole-program memory-state epoch identity in resumable pointer dependencies. Inspect the current memory-state facts, immutable model-generation identity, snapshot compatibility, and resume-session rules before selecting the contract. Ensure a resumed memory-dependent transfer cannot be interpreted against stale or mismatched memory state; preserve explicit uncertainty when a sound epoch cannot be proven. Add focused tests, telemetry where meaningful, and synchronized English documentation. Keep the broader Program Semantic Model objective active.

## Execution Timeline

- 2026-10-21 02:54:49 UTC - Started this increment from checkpoint `4fefacc8` and traced the current model identity,
  snapshot schema, Global DFG query environment, and resumable pointer queue contract.
- Investigation found that `memory_epoch_fact_index` names one event-local fact, while the immutable model identity
  already content-addresses all whole-program memory-state rows and pending dependency rows. The query environment's
  service/target counters are useful during live query pinning but are not a durable snapshot epoch.
- Chose a compact model-generation epoch label rather than a second memory digest or a repeated per-dependency string.
  This intentionally over-qualifies changes to non-memory semantic facts too, which is safe and keeps the epoch stable
  across serialization. It is a persisted-generation binding, not a digest for comparing separate independent builds.
- Added schema-v43 persistence and v2-v42 migration, resume validation/refresh, span attributes, regression assertions,
  and synchronized service/plan documentation.
- The first filtered run exposed a fixture mistake: the pointer-chain fixture only read memory and therefore had no
  current-memory facts. Added a known STORE before the LOAD and reran the focused test successfully.
- The first full Class Recovery run passed 161/162 tests; the only failure was a stale golden-report sentence saying
  schema v42. Updated that generated report line and reran the entire feature suite successfully.

## Implementation Details

- Added `ProgramSemanticModel::memory_state_epoch_identity`, a domain-separated label derived from the content-addressed
  `model_id`. The model ID includes memory-state facts, their stable provenance, and pending dependency rows, so the
  epoch qualifies both the fact table and the resumable cursor generation without duplicating a long token per row.
- Updated `SemanticPendingDependency::memory_epoch_fact_index` documentation to clarify that the local fact handle is
  scoped by its owning model epoch.
- Added `refresh_semantic_model_identity` and routed build, resume, hypothesis-projection, and snapshot-reindex
  generation updates through it. The epoch refreshes only after a new immutable model ID is finalized.
- Snapshot schema v43 writes the epoch, requires the exact domain-separated value on v43 decode, and rejects mismatched
  values during encode. Older schemas derive the new field from their persisted model ID, preserving cursor data and
  their existing semantic identity compatibility rules.
- `resume_pending_dependencies` now validates the epoch before dereferencing relation or memory-state indexes and
  records a bounded validity attribute in its span and success log.
- Extended the dependency-resume fixture with an exact STORE before its LOAD. The test verifies non-empty memory
  evidence, epoch round-trip, stale-label rejection at the service and snapshot boundaries, schema-v42 migration, and
  epoch replacement across repeated bounded resumes.
- Updated current-schema expectations and documentation from v42 to v43. Updated the packed current-memory semantic
  report's oracle sentence to match the schema emitted by its test.

Relevant files:

- [class_recovery.cppm](../core/contracts/class_recovery.cppm)
- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm)
- [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm)
- [class_recovery_dependency_resume_tests.cppm](../services/class-recovery/tests/class_recovery_dependency_resume_tests.cppm)
- [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md)

## Problems and Resolutions

- The first resume fixture did not contain any `SemanticMemoryStateFact` rows because it only dereferenced an input
  pointer. The intended test asserted more than the fixture proved. Added a preceding exact-width STORE and retained
  the bounded pointer-transfer frontier; the filtered test then passed with real memory evidence.
- The first full suite caught one expected snapshot change in
  `S3_10PackedCurrentMemoryAlternativesRetainBitRanges.md`: its report oracle still said schema v42. Updated that one
  generated baseline sentence and reran the full feature suite.
- An early PowerShell `head` command failed because `head` is unavailable in the configured shell; reran the search
  with PowerShell's `Select-Object`. No source changes depended on the failed command.
- Git emitted routine CRLF normalization and missing commit-graph warnings. `git diff --check` still passed, and no
  worktree conflict or report churn outside the expected oracle line occurred.

## Validation

- `git diff --check` - passed four times; only Git's expected LF-to-CRLF normalization
  warnings were printed.
- `.\build.bat class_recovery --test --gtest_filter=ProgramSemanticModelDependencyResume.SnapshotPreservesAndDrainsPointerDeltaWorklist`
  - Run 1: failed at the new non-empty memory-fact assertion because the original fixture had no preceding STORE.
    The wrapper rebuilt the changed C++ module graph; total observed command wall time was about 3m22s, with CTest's
    selected test/Mermaid phase taking 24.00s.
  - Run 2 after the fixture fix: passed 1 GoogleTest and the Mermaid validator (2/2 CTest entries); wrapper duration
    25.34s, including 16.56s for Mermaid validation.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.PackedCurrentMemoryAlternativesRetainBitRanges`
  - Run once: the semantic test reached report verification and failed only because its checked-in oracle still named
    schema v42; CTest reported 46.55s including Mermaid validation (which passed). The matching report sentence was
    updated, so this scenario also passed in the final full suite.
- `.\build.bat class_recovery --test`
  - Run 1: 161/162 GoogleTests passed; the only failure was the stale report sentence above. Mermaid validation passed
    in 21.82s; CTest reported 33.34s total.
  - Run 2: all 162 GoogleTests in 38 suites passed; Mermaid validation passed; 2/2 CTest entries, 36.58s total,
    including 14.43s for the test binary and 22.11s for Mermaid validation. The incremental build had no work to do.
- CTest's final command output is available in [LastTest.log](../build/Testing/Temporary/LastTest.log).
- No project-wide build or unrelated test suite was run; schema codec, resume behavior, and the full affected Class
  Recovery suite were covered.

## Performance and Process Reflection

- Total elapsed task time at the final pre-commit checkpoint: approximately 18m06s, from 02:54:49 to 03:12:55 UTC.
- Estimated time allocation: investigation about 4m, implementation/documentation about 5m, build and test execution
  about 6m, and report/diff review about 3m. Tool-bound waits overlapped with build and test execution; estimates come
  from command and polling durations, with editing and reasoning between commands.
- Test/build command counts: the dependency-resume filter ran twice (one fixture-assertion failure, one pass); the
  packed-memory report case ran once in isolation (golden-text failure, later covered by a passing full suite); the
  full `class_recovery` suite ran twice (one stale-golden failure, one pass). `git diff --check` ran four times and
  passed.
- The first C++ module graph rebuild took about 3m22s. The Windows command runner caps each wait at 30 seconds, so six
  bounded `write_stdin` waits were needed for that one build/test command. Later incremental focused and full runs took
  about 25s and 37s respectively. The wrapper was used because it is the required project build/test entry point.
- Two short retries addressed real test-contract gaps rather than environment failures: add a STORE so the fixture
  contains memory facts, then refresh the one report baseline after schema v43 became visible in its prose.
- No agents, parallel worktrees, rebases, blocked files, or duplicated implementation work were involved. A similar
  change would be faster if the resume fixture's memory accesses and preconditions were asserted before the schema
  implementation, and if report oracles drew schema labels from a shared constant instead of embedded prose.

## Final Outcome

- This increment is complete: the resumable whole-program memory-state epoch is explicit, durable, validated before
  queue-handle access, and covered by schema migration and full Class Recovery tests.
- The epoch deliberately identifies the complete immutable model generation, so unrelated semantic changes also
  advance it and separate independent builds need not share a label. This is conservative and may cause extra
  invalidation; it avoids stale reuse and per-work-item identity duplication.
- P3 remains open only for resumable dependency families beyond pointer inclusion. The broader Program Semantic Model
  objective remains active and has not been declared complete.
