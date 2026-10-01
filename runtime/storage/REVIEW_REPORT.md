# SQLite Projection Logic Review

## Scope And Validation

- [x] Reviewed [`sqlite_projection_store.cppm`](sqlite_projection_store.cppm), event persistence schema, and the SQLite sections of [`../../tests/integration/reports/FullPeRuntimePipelineProducesProjectionAndReport.md`](../../tests/integration/reports/FullPeRuntimePipelineProducesProjectionAndReport.md).
- [x] Reviewed fresh projection counts after the PE pipeline: checkpoint 539, functions 31, instructions 444, symbols 53, references 0, data objects 0.
- [x] **Date:** 2026-09-18.
- [x] **Reviewer:** Kilo, independent read-only business-logic review.
- [x] **Reviewed diff:** current working-tree storage/project recovery code and checked-in golden report.
- [x] **Assumptions:** The event log is authoritative and SQLite is required to be a replayable materialized view of the same project revision.

## Critical

- No critical defect was independently confirmed in SQLite transaction/checkpoint handling during this pass.

## High

### HIGH-001: Durable projection is structurally incomplete for references/data

- [ ] Remediated.
- **Reference:** [`sqlite_projection_store.cppm:46-49`](sqlite_projection_store.cppm#L46-L49), report `:548-566`.
- **Evidence:** `references_projection` and `data_objects` tables exist but no event path populates them, despite corresponding query-contract entity kinds and fixture evidence.
- **Expected behavior:** Every supported reference/data event must be applied to the durable table in the same transaction as its event identity and checkpoint.
- **Actual behavior:** The tables are created but `persist` has no `ReferenceStateChanged`/`DataStateChanged` branches; the current report therefore contains zero rows and a passing checkpoint.
- **Impact:** Reopen/replay of the project cannot recover cross-references or data entities.
- **Reproduction:** Query the report's `SQLite References` and `SQLite Data Objects` sections after the fixture run; both are empty while instruction rows contain call and memory-operand evidence.
- **Root cause:** The durable schema was added before reference/data event producers and projection handlers.
- **Recommended fix:** Add versioned reference/data event schemas, persistence branches, replay tests, and known-fixture assertions.
- **Regression risks:** Reference target spaces, nullable/external targets, duplicate identity, and data range updates must be encoded without lossy coercion.
- **Regression validation:** Compare live projection and reopened SQLite counts for both entity kinds.

## Medium

### MEDIUM-001: Listing events now persist flow but not full p-code operations

- [ ] Partially remediated: flow fields and p-code counts are durable; operation bodies remain open.
- **Reference:** [`../../core/events/code_events.cppm:50-70`](../../core/events/code_events.cppm#L50-L70), [`../projections/software_model_projection.cppm:284-320`](../projections/software_model_projection.cppm#L284-L320).
- **Evidence:** The report's SQLite instruction metadata now includes flow/fallthrough/terminal/target and p-code-count columns; replay still lacks operation-level p-code.
- **Expected behavior:** The durable instruction row and replayed in-memory instruction must preserve flow kind/target and p-code operations needed by analysis and navigation.
- **Actual behavior:** Replay preserves flow metadata/counts but `PcodeSequence` operation bodies remain empty; SQLite has no opcode/varnode representation.
- **Impact:** A reopened projection is not equivalent to the live decoded model and cannot support p-code/flow-driven analyzers.
- **Reproduction:** Inspect `SQLite Instructions` metadata for visible `JG`, `CALL`, or `JMP` rows; each reports `flow=0`, `target=<none>`, and `pcode=0`.
- **Root cause:** Operation-level p-code serialization remains omitted.
- **Recommended fix:** Version listing events and persist opcode/varnode sequences or define/test deterministic replay-time reconstruction.
- **Regression risks:** Existing event frames need a migration/default policy; malformed p-code must fail transactionally rather than silently default.
- **Regression validation:** Round-trip branch, memory, and p-code instructions through events and SQLite.

### MEDIUM-002: Opening an existing project could leave SQLite stale while memory was rebuilt

- [x] Remediated in `ProjectSession::open`: durable rebuild now runs through `ProjectionCoordinator` before the session becomes ready.
- **Reference:** [`../project/project_session.cppm:39-60`](../project/project_session.cppm#L39-L60), [`../projections/projection_coordinator.cppm:51-63`](../projections/projection_coordinator.cppm#L51-L63), and [`sqlite_projection_store.cppm:19-57`](sqlite_projection_store.cppm#L19-L57).
- **Affected component:** Project recovery and in-memory/SQLite revision consistency.
- **Technical evidence:** `ProjectSession::open` reads `events.log` and calls `projection->rebuild(stream->events)`, then sets the session revision from that rebuilt in-memory projection. It never calls `ProjectionCoordinator::rebuild` or persists those events into SQLite. The coordinator's durable rebuild exists as a separate method but is not used by the open path.
- **Expected behavior:** Opening a project must either validate the durable checkpoint and rebuild SQLite from authoritative history when it is missing/stale, or fail explicitly before exposing a ready session.
- **Actual behavior:** The previous open path rebuilt only memory; it now replays the authoritative event stream into both projections. Fault-injection/reopen parity still needs a dedicated test.
- **Impact:** Consumers reading SQLite after recovery can miss functions, instructions, symbols, and analysis runs even though the live query appears complete; later reports and exports become inconsistent.
- **Reproduction or failure scenario:** Create and load a project, close it, remove `projection.sqlite` while retaining `events.log`, then reopen. `open()` rebuilds memory from the log but only recreates empty SQLite tables/metadata; no durable rows or checkpoint are restored.
- **Root cause:** Event-log replay and durable projection replay are separate, and recovery invokes only the in-memory half.
- **Recommended fix:** Add checkpoint comparison and a close/delete/reopen test to verify the new coordinator rebuild path under failure.
- **Regression risks:** Rebuild must be idempotent and must not duplicate rows/events; test interruption and corrupt-event handling separately.
- **Relevant tests or validation:** Add a close/delete-SQLite/reopen test that compares checkpoint, counts, addresses, and representative rows in memory and SQLite.

## Verified Strengths

- [x] SQLite writes applied-event identity, event payload, and checkpoint in one transaction per event.
- [x] Memory, function, instruction, symbol, and analysis-run tables use deterministic stable keys for the current fixture.

## Reviewed Areas With No Findings

- [x] Basic schema creation and project metadata initialization.
- [x] Checkpoint monotonicity and transaction rollback paths in `persist` for the event kinds currently handled.

## Validation Results

- [x] Read-only inspection of storage source and the checked-in report completed.
- [x] Current report checkpoint and counts were recorded: revision 539, functions 31, instructions 444, symbols 53.
- [ ] No fault-injection or close/delete/reopen runtime test was run; the normal project/integration tests passed after the recovery fix.

## Unresolved Questions And Residual Risks

- [ ] Migration behavior for existing SQLite schemas after adding reference/data/p-code columns is unspecified.
- [ ] A durable rebuild must define whether old materialized rows are cleared atomically before replay.

## Follow-Up

- [ ] Coordinate `HIGH-001` with runtime project event producers.
- [ ] Add recovery parity coverage for `MEDIUM-002`.
- [ ] Repeat SQLite reopen/replay validation after fixes.

## Phase 2 SQLite Statement Review Addendum (2026-10-01)

### Review Scope

- [x] Scope confirmed: [sqlite_connection.cppm](sqlite_connection.cppm), child [sqlite/statement.cppm](sqlite/statement.cppm), [tests/runtime_tests.cppm](../tests/runtime_tests.cppm), CMake registration, and storage documentation.
- [x] Reviewer/date: Codex implementation self-review, 2026-10-01.
- [x] Assumptions: the connection outlives its statements; statement destruction is a fallback, while explicit finish is used when deferred SQLite errors matter.
- [x] Source/tests inspected for ownership, bind/step/finalize return paths, empty text, constraint failure, and no-row scalar query behavior.
- [x] Validation: clean full build/test passed 56/56; runtime statement test passed.
- [x] Areas not inspected: schema migration and store transaction orchestration were unchanged; pre-existing storage findings above remain unresolved.

### Findings for This Diff

#### critical

- [x] No findings; no remediation items.

#### high

- [x] No findings; no remediation items.

#### medium

- [x] No new findings in this diff; existing report findings remain tracked above.

#### low

- [x] No findings; no remediation items.

### Verified Strengths and Reviewed Areas With No Findings

- [x] Connection call sites explicitly check binding, stepping, and finalization results, including combined diagnostics when both execution and finalize fail.
- [x] Statement ownership is move-only and the SQLite native handle remains private to the module.
- [x] Empty-string persistence and error-path behavior have runtime coverage.

### Validation and Residual Risks

- [x] `build.bat runtime --test`: passed after the no-row diagnostic correction.
- [x] `build.bat all --clean --test`: passed 56/56.
- [x] `git diff --check`: passed.
- [ ] Pre-existing SQLite event-family/replay parity issues, including tracked findings in this report, are not resolved by the RAII wrapper.

### Final Follow-up Decision

- [x] No new critical, high, or medium finding IDs are proposed for this diff; previously recorded issues remain open.
