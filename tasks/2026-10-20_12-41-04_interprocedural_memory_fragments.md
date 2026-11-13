# Interprocedural Current-Memory Fragment Composition

## Task Statement

Continue the active Program Semantic Model implementation after checkpoint `03775058`. Address the open P4/G07
requirement to compose multiple proven STORE fragments into one current-memory read across supported interprocedural
routes. Preserve each fragment's source and call-route provenance, caller and callee guards, source-to-memory bit
mapping, certainty, and uncovered or unknown alternatives. Add the necessary Global DFG or Class Recovery changes,
focused tests and paired reports, bounded telemetry where a meaningful operation boundary changes, English comments
and documentation, and run focused validation. Keep this as one increment of the complete Program Semantic Model
goal; do not claim P4/G07 or the complete goal is finished unless all requirements are met.

## Execution Timeline

- 2026-10-20 12:41:04 UTC - Started this continuation after committing `03775058 Preserve caller guard alternatives at shared callees`.
- 2026-10-20 12:41–13:20 UTC (estimated from shell and tool activity) - Replaced the one-STORE memory alternative with ordered source-fragment rows; added multi-source bit coverage, constant reconstruction, route endpoint binding, snapshot v40 migration, ruleset v28 identity, telemetry, tests, and reports.
- 2026-10-20 13:20–13:23 UTC (estimated) - A focused experiment using a partial STORE in the relay failed because the raw Global DFG resolver returned `unknown_call_or_memory_history`. Changed the fixture to use a full relay dword STORE followed by the nested leaf's two-byte overwrite, retaining the intended multi-source nested-route case while staying within the resolver's supported proof.
- 2026-10-20 13:23–13:25 UTC - Corrected the fixture assertions and source sketch, validated the focused report and Mermaid syntax, and refreshed all Class Recovery report baselines.
- 2026-10-20 13:25–13:27 UTC - Ran the full Class Recovery snapshot verification and reviewed the generated diff.
- 2026-10-20 13:27 UTC - Updated this report and created checkpoint commit `29d5ac29`.

## Implementation Details

- Added [`SemanticMemoryStateSourceFragment`](../core/contracts/class_recovery.cppm), holding a STORE operation, the
  written SSA value, source-side contexts, and exact source-to-memory bit mappings. A
  [`SemanticMemoryStateAlternative`](../core/contracts/class_recovery.cppm) now represents one memory path and owns
  one or more source rows, preventing fragments on the same path from being mistaken for mutually exclusive values.
- Updated [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) to validate every
  resolver component independently, group mappings by STORE/value source, require complete non-overlapping memory
  coverage, preserve typed contexts, and reconstruct constants only from complete constant source mappings. Big-endian
  mappings retain address-order provenance while constant assembly converts each destination bit to LOAD numeric order.
- Extended interprocedural route binding to recognize STORE sources in intermediate callers as well as one terminal
  writer. Ambiguous multiple terminal source functions remain incomplete and produce an explicit frontier.
- Updated [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm) to write schema
  v40 source arrays and migrate schemas v2-v39 by lifting each legacy single source into a one-row collection. Model
  identity now uses ruleset v28 and hashes all fragments, contexts, and mappings. The service build span/log report the
  bounded composed-alternative and source-fragment counts.
- Added `ClassRecoveryMemoryStateIntegration.ComposesNestedCalleeStoreFragmentsAcrossRoute` in
  [`class_recovery_memory_state_route_tests.cppm`](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm).
  It proves that a relay's 32-bit write and its nested leaf's two-byte overwrite form one MUST path with three byte
  components, two STORE rows, exact bit mappings, value `0x55aabb88`, and a complete two-hop call route. The snapshot
  round-trip checks exact source rows, and the test checks the composed-alternative span attribute.
- Added paired reports:
  [`semantic model`](../services/class-recovery/tests/reports/semantic_model/InterproceduralMemoryFragmentsComposeOneRead.md)
  and [`raw Global DFG`](../services/class-recovery/tests/reports/global_dfg/memory/InterproceduralMemoryFragmentsComposeOneRead.md).
  Refreshed checked-in report snapshots for the ruleset/model-identity change. Updated service and test README files and
  the design-plan implementation note.

## Problems and Resolutions

- **Partial local STORE plus nested callee fragments remained unresolved.** The raw resolver reported
  `unknown_call_or_memory_history` when the relay wrote only one byte and the leaf supplied additional bytes. This is
  a lower-level Global DFG memory-history limitation, not a failure of the Class Recovery projection. The fixture now
  makes the relay initialize the entire dword and has the leaf replace its middle two bytes. This still exercises two
  STORE sources from two functions on one nested call route. General composition when a prior local partial STORE is
  combined with later callee writes remains open.
- **The first composed fixture retained a caller seed that was fully overwritten.** It did not contribute to the final
  memory value and made the source explanation misleading. Removed it and changed the assertions and C source sketch to
  describe only the relay and leaf sources.
- **PowerShell rejected `git status --short && git log -2 --oneline`.** The installed shell does not accept `&&`; reran
  the inspection using `;`. No repository state was changed by the failed command (approximately 0.4 seconds).
- **Snapshot-mode change caused a broad rebuild.** Switching from REWRITE to VERIFY made CMake reconfigure the build
  and recompile the test executable's dependencies. This was expected tooling cost; all resulting checks passed.

## Validation

- `.\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryMemoryStateIntegration.ComposesNestedCalleeStoreFragmentsAcrossRoute`
  - Passed: focused GoogleTest and Mermaid validation; first run took about 38.8 seconds including its one wait for the
    wrapper process to finish.
- Repeated the focused command after correcting the caller source sketch.
  - Passed: GoogleTest in 0.08 seconds and Mermaid validation in 17.85 seconds; wrapper wall time was 29.7 seconds.
- `.\build.bat class_recovery --test --snapshot-mode=rewrite`
  - Passed: both registered CTest entries. Class Recovery GoogleTest executable passed in 12.58 seconds; Mermaid
    validation passed in 16.97 seconds; total CTest time was 29.60 seconds, wrapper wall time about 30.1 seconds.
- `.\build.bat class_recovery --test --snapshot-mode=verify`
  - Passed: both registered CTest entries. GoogleTest executable passed in 12.40 seconds; Mermaid validation passed in
    17.36 seconds; total CTest time was 30.28 seconds. Wrapper wall time was about 107 seconds because CMake changed
    snapshot mode and rebuilt 36 targets after configuration.
- `git diff --check` - Passed with no whitespace errors. Git printed its normal LF-to-CRLF working-copy notices.
- The earlier partial-relay experiment failed in GoogleTest with `raw_memory->has_unresolved_remainder == true` and
  reason `unknown_call_or_memory_history`; it exposed the supported-case boundary described above. The fixture was
  adjusted and the final focused plus full VERIFY runs passed.

## Performance and Process Reflection

- Total wall-clock span: approximately 46 minutes, from 12:41:04 UTC to 13:27 UTC. Editing, implementation review,
  report inspection, and task-report updates took an estimated 31 minutes; investigation and fixture iteration took an
  estimated 10 minutes; builds and tests consumed about 3 minutes 45 seconds of measured wrapper time, with another
  minute or two in command setup and diff review. The split is approximate because work before context compaction did
  not retain per-command timings.
- Validation command counts: focused REWRITE ran twice; full Class Recovery REWRITE ran once; full Class Recovery
  VERIFY ran once; `git diff --check` ran once. The full GTest suite was not run separately because both wrapper runs
  execute the registered Class Recovery GoogleTest executable and report validator.
- VERIFY reconfigured and rebuilt the feature because the cached snapshot mode changed. That added roughly 77 seconds
  beyond the 30.28-second CTest execution. In later iterations, keep VERIFY configured through implementation and switch
  to REWRITE only once at a deliberate report-baseline milestone, then restore VERIFY for the final check.
- One experimental test failure cost roughly 15–20 seconds (estimated; exact wrapper duration was not retained after
  context compaction). The PowerShell syntax retry cost less than one second. No agent or worktree conflicts occurred.
- A useful improvement for similar work is to keep a short table of command start/end timestamps in the task report
  during each build instead of reconstructing the time split later.

## Final Outcome

- Completed and validated the ruleset-v28 multi-STORE source-fragment representation for complete, proven byte ranges
  on a supported nested call route; schema v40 persists it and older schemas migrate without invented facts.
- Added a multi-function integration test, checked paired report baselines, coverage/provenance assertions, snapshot
  round-trip checks, and bounded telemetry assertions.
- Checkpoint commit: `29d5ac29 Compose interprocedural memory source fragments`. This increment does not finish P4/G07: local partial writes
  composed with callee writes, general alias-driven updates, call clobbers, activation-aware memory solving, and complete
  memory epochs remain follow-up work. The wider Program Semantic Model goal is still active.
