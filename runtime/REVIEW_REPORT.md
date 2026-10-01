# Runtime Refactoring Plan Review — 2026-10-01

## Scope, assumptions, and status

- [x] Scope confirmed: architectural implementation readiness of [`../REFACTOR.md`](../REFACTOR.md), especially sections 3, 4F, and 8. This is a plan review, not a new defect audit of production code.
- [x] Reviewer/date: Codex, 2026-10-01 UTC.
- [x] Reviewed version: the staged addition of `REFACTOR.md` against `HEAD` `929b67e`; the plan was not edited during review.
- [x] Assumptions: preserve existing APIs/behavior; follow [`../AGENTS.md`](../AGENTS.md), including complete primary classes in dedicated `.cppm` modules; future implementation uses the existing wrappers.
- [x] Source inspection: runtime inventory, target/file sets, telemetry classes/context ownership, projection query/lock boundaries, and supporting RPC contracts inspected.
- [x] Test inspection: [`tests/runtime_tests.cppm`](tests/runtime_tests.cppm), [`project/tests/project_tests.cppm`](project/tests/project_tests.cppm), RPC tests and registrations inspected.
- [x] Validation status: static plan/source/build-wrapper comparison completed; no production code changed and no build/test/format/tidy command executed.
- [x] RPC-specific findings are recorded in [`rpc/REVIEW_REPORT.md`](rpc/REVIEW_REPORT.md#runtime-refactoring-plan-review--2026-10-01).
- [x] Final follow-up: revise the plan's class/module mapping, RPC dependency seam, JSON compatibility gate, and validation instructions; the revisions are now in [`../REFACTOR.md`](../REFACTOR.md). The later code implementation remains outstanding.

The earlier runtime implementation review below is preserved verbatim. Its finding IDs and status belong to that historical review; they are not findings newly reproduced by this plan review.

## Findings: critical

No findings in the reviewed plan.

## Findings: high

No findings in the reviewed plan.

## Findings: medium

### MEDIUM-PLAN-002: Telemetry split lacks a class-complete module mapping

- [x] Remediation status: plan gap addressed in [`../REFACTOR.md`](../REFACTOR.md#f-telemetry-transport-and-protocol-helpers). Implementing the telemetry split remains outstanding.
- **References:** [`../REFACTOR.md`](../REFACTOR.md), section 4F, line 173 and checklist line 293; [`telemetry.cppm`](telemetry.cppm), `ContextSnapshot` (line 46), `ContextScope` (line 74), `Span` (line 99), and their implementations (lines 400–550); [`../AGENTS.md`](../AGENTS.md), one-class-per-module rule, line 120.
- **Affected component:** proposed telemetry package and stable `recode.runtime.telemetry` facade.
- **Technical evidence:** the plan places snapshot/context scope responsibilities together in `context.cppm` and span/log behavior in `instrumentation.cppm`, without assigning complete classes to dedicated modules. `ContextSnapshot` currently declares both scope/span friendship, and their constructors directly read its opaque private context. Provider state and thread-local operation identity are also accessed by both implementations.
- **Expected behavior:** an implementer has an explicit, acyclic module map in which each independent primary class has its complete declaration and implementation in one dedicated file, with a defined internal access mechanism and unchanged public imports.
- **Actual plan:** concern-based file names leave class ownership, friend declarations, opaque access, and common provider/thread-local helpers unresolved. A literal context split retains multiple independent primary classes in one module; leaving declarations in the facade while moving implementations would also violate the repository rule.
- **Impact:** implementation requires architectural redesign during extraction, with risks of cross-module declaration ownership errors, import cycles, or exposing SDK/private state to resolve access problems.
- **Failure scenario:** move snapshot/scope into the proposed context module and span into instrumentation while retaining today's friend/access arrangements or facade declarations; the intended class layout and visibility no longer have an explicit valid design.
- **Root cause:** the proposed mapping divides responsibilities without mapping concrete classes and their private collaborators.
- **Recommended fix:** specify, for example, `runtime/telemetry/context_snapshot.cppm`, `context_scope.cppm`, and `span.cppm`, each containing one complete class, plus provider/free-function modules as justified. Define the shared opaque SDK bridge and operation-context ownership before moving classes; make the old module a re-export facade. Record named module imports, internal accessibility, and the complete acyclic dependency direction. Do not assume copying friend declarations between named modules is sufficient.
- **Regression risks:** current-context restoration, move-only token ownership, provider singleton lifetime, exceptions swallowed at telemetry boundaries, and public type identity.
- **Relevant tests/validation:** retain `ExtractsW3CParentAndRejectsMalformedTraceContext`, `WorkerPoolRestoresCapturedTraceAndOperationContext`, and `NestedSpanAndContextScopesRestoreTheirParentContext`; compile existing consumers through the original telemetry import using `build.bat runtime --test`, then the affected project/RPC modes. Review every moved class's complete definition and imports.

## Findings: low

### LOW-PLAN-001: Validation checklist omits the tidy coverage limitation

- [x] Remediation status: validation instructions clarified in [`../REFACTOR.md`](../REFACTOR.md#8-incremental-implementation-checklist). Future implementation validation remains outstanding.
- **References:** [`../REFACTOR.md`](../REFACTOR.md), section 8, lines 301–302; [`../tidy.bat`](../tidy.bat), lines 62–90; [`../build.bat`](../build.bat), runtime/project/rpc mode branches; [`../format.bat`](../format.bat), runtime/rpc selectors.
- **Affected component:** implementation acceptance checklist.
- **Technical evidence:** the tidy wrapper skips any translation unit with `import`, `export import`, or `export module`, explicitly because it cannot consume MSVC `.ifc` files. The planned refactoring primarily changes such `.cppm` files. The checklist names wrappers generically and places formatting after the final full build/test pass.
- **Expected behavior:** validation instructions state exact commands, identify actual analyzed/skipped files, and ensure the final edited tree has been compiled/tested.
- **Actual plan:** a successful wrapper exit can be interpreted as static-analysis coverage of the extracted modules, and the named final test gate precedes a source-mutating formatter.
- **Impact:** overstated validation evidence and ambiguity about which final source revision was checked; this is a process limitation, not a demonstrated code defect.
- **Failure scenario:** run the wrapper, receive success with all module interfaces skipped, and mark the module static-analysis gate complete without documenting that omission.
- **Root cause:** repository wrapper behavior is not incorporated into the checklist.
- **Recommended fix:** name `build.bat runtime --test`, `build.bat project --test`, and `build.bat rpc --test` for focused checks; name `format.bat runtime`/`rpc` and `tidy.bat runtime --check`/`rpc --check`. Format before the final affected build/test gates, inspect formatter changes, and record tidy skip counts and module coverage limitations. Retain `build.bat all --test` as the final integration gate; do not invent an ad hoc unsupported tidy workflow.
- **Regression risks:** broad formatting may touch unrelated runtime files; inspect the diff and narrow the selector where available.
- **Relevant tests/validation:** wrapper source inspection confirms the limitation; future compile/test gates must cover the changed modules and preserved CTest registrations.

## Verified strengths and areas with no findings

- [x] Stable public import facades, full-request backend serialization, and unchanged wire/durable schemas are explicit goals.
- [x] Loader versus analysis/legacy adapter extraction preserves the legacy promotion contract and commit authority.
- [x] Projection/event/SQLite ordering is explicitly preserved; the plan does not conflate extraction with a recovery/schema redesign.
- [x] Debugger process ownership, notification lifetime, shutdown, and CTest debugger resource locking are identified as risks.
- [x] Documentation, new directory READMEs, port-document links, comments explaining invariants, non-goals, and incremental work are covered.
- [x] Cleanup proposals are conditional on actual consumers and supported external imports.

## Validation, unresolved questions, and residual risks

- [x] Read-only comparisons covered all plan sections and the 97-path runtime inventory. This review concentrated on proposed boundaries; it did not repeat a full production implementation audit.
- [x] No builds, tests, formatter, or tidy run: this task changes Markdown review/report artifacts only. Existing test success and runtime behavior were not experimentally revalidated.
- [x] No SDK/module compilation spike or JSON dependency installation was performed. These remain implementation preparation gates.
- [ ] Resolve concrete new class/module ownership and internal visibility before committing the telemetry split.
- [ ] Supported external imports and actual dependency-spike costs remain unknown; the plan correctly makes those gates conditional.
- [x] No refactoring or plan edits performed. Proposed next action is to fix `MEDIUM-PLAN-001`, `MEDIUM-PLAN-002`, `MEDIUM-PLAN-003`, then `LOW-PLAN-001` in the plan after user authorization. There are no new critical/high plan findings.

---

# Historical Runtime Module Review Report

## Review Metadata

- [x] **Scope:** exactly `HEAD~2..HEAD` (`778c5d87ad` and `3c123d1fda`), covering workers, persistence, projections, analysis scheduling, project lifecycle, and runtime composition.
- [x] **Date:** 2026-09-16.
- [x] **Reviewer:** Kilo, independent read-only pass.
- [x] **Assumption:** runtime owns task lifetime, commit ordering, projection durability, and project shutdown.

## Review Status

- [x] Scope confirmation.
- [x] Runtime source, CMake, and test inspection.
- [x] Service ownership and shutdown inspection.
- [x] Validation status recorded.
- [x] Audit baseline recorded; projection payload fixes were applied in the authorized follow-up pass.

## Findings: Critical

### CRITICAL-001: Queued service tasks can call destroyed service objects

- [ ] **Remediation status:** Open.
- **References:** `project/project_manager.cppm:38-50`, `project/runtime_core.cppm:52-59`, with raw task captures in [`../services/REVIEW_REPORT.md`](../services/REVIEW_REPORT.md#critical-001).
- **Affected component:** Runtime shutdown and worker-pool ownership.
- **Technical evidence:** Project close releases session ownership before worker shutdown, while queued service lambdas retain raw service pointers and the pool continues draining work.
- **Expected behavior:** Shutdown must cancel/await work or retain service state until task completion.
- **Actual behavior:** A queued task can execute after its service has been destroyed.
- **Impact:** Use-after-free and process crashes during close/shutdown.
- **Failure scenario:** Queue decompilation with a busy worker, close the project, then let the worker drain.
- **Root cause:** No task/service lease or shutdown barrier.
- **Recommended fix:** Add shared service state and a defined cancellation/drain barrier.
- **Regression risks:** Task completion status and close latency.
- **Relevant validation:** No race or destruction-order test was run or found.

## Findings: High

### HIGH-001: Event commits are not atomic across log, memory projection, and SQLite

- [ ] **Remediation status:** Open.
- **References:** `event_store/append_only_log.cppm:38-79`, `projections/projection_coordinator.cppm:24-48`, `storage/sqlite_projection_store.cppm:47-62`.
- **Affected component:** Durable project commit path.
- **Technical evidence:** Log frames are written during draft iteration; projection and SQLite are applied afterward with no compensating transaction.
- **Expected behavior:** Failed commits leave all stores at one revision or recover through a durable transaction protocol.
- **Actual behavior:** A later invalid draft or SQLite failure can leave partial history and divergent projections.
- **Impact:** Replay, revision checks, and in-process queries can disagree.
- **Failure scenario:** Submit a mixed-project batch or inject a second-event SQLite failure.
- **Root cause:** Separate append/apply/persist stages lack atomic coordination.
- **Recommended fix:** Validate the full batch first and implement transactional/compensating persistence.
- **Regression risks:** Retry and idempotency behavior.
- **Relevant validation:** Only successful replay/commit paths are covered.

### HIGH-002: Runtime analysis does not commit scheduler mutation commands

- [ ] **Remediation status:** Open.
- **References:** `analysis/analysis_scheduler.cppm:31-52`, `project/project_session.cppm:190-200`.
- **Affected component:** Analysis scheduler/project commit lane.
- **Technical evidence:** Scheduler returns `report.commands`, but `ProjectSession::analyze` commits only started/completed lifecycle events.
- **Expected behavior:** Analyzer mutation proposals become durable domain events before analysis completion.
- **Actual behavior:** Any command-producing analyzer result is dropped.
- **Impact:** Analysis can report success while no analyzer state changes persist.
- **Failure scenario:** Register an analyzer returning one `MutationCommand` and call `ProjectFacade::analyze`.
- **Root cause:** No scheduler-to-coordinator mutation bridge.
- **Recommended fix:** Validate and translate commands into event drafts and commit them in the project lane.
- **Regression risks:** Revision ordering and analyzer retry semantics.
- **Relevant validation:** Existing entry analyzer returns no commands, so this path is untested.

### HIGH-003: SQLite projection tables are declared but never materialized

- [ ] **Remediation status:** Open.
- **References:** `storage/sqlite_projection_store.cppm:27-36`, `storage/sqlite_projection_store.cppm:47-61`, `projections/software_model_projection.cppm:88-154`.
- **Affected component:** Durable runtime projection.
- **Technical evidence:** SQLite creates domain tables but `persist()` records only event IDs/checkpoints; query state remains in-memory.
- **Expected behavior:** Domain rows are persisted transactionally or the store is explicitly a checkpoint-only implementation.
- **Actual behavior:** SQLite domain tables remain empty after successful commits.
- **Impact:** Durable query projection is unavailable and checkpoint state overstates materialization.
- **Failure scenario:** Inspect `projection.sqlite` after loading instructions/functions.
- **Root cause:** Event-to-row SQL application is missing.
- **Recommended fix:** Materialize domain rows in the same transaction or remove/document the tables.
- **Regression risks:** Replacement/deletion and migration semantics.
- **Relevant validation:** Replay tests do not query SQLite domain rows.

## Findings: Medium

### MEDIUM-001: Operation-context cancellation is disconnected from returned tasks

- [ ] **Remediation status:** Open.
- **References:** `project/project_session.cppm:204-218`, `workers/worker_pool.cppm:45-85`, service references in [`../services/REVIEW_REPORT.md`](../services/REVIEW_REPORT.md#medium-002).
- **Affected component:** Worker task cancellation.
- **Technical evidence:** `WorkerPool::submit` creates a new control instead of adopting `OperationContext::operation`; pre-start cancellation stores an exception in the promise.
- **Expected behavior:** Context and returned task cancellation share state and preserve the declared result contract.
- **Actual behavior:** Context cancellation is ignored and `Task::get()` can throw for cancellation.
- **Impact:** Shutdown/scheduler cancellation is ineffective and callers need undeclared exception handling.
- **Failure scenario:** Cancel the supplied operation after dispatch or cancel a queued task before start.
- **Root cause:** Independent worker control ownership.
- **Recommended fix:** Submit with the supplied operation state and normalize cancellation results.
- **Regression risks:** Operation status races.
- **Relevant validation:** Worker-local cancellation only; context identity is untested.

### MEDIUM-002: Project load failures can leave status stuck at `loading`

- [ ] **Remediation status:** Open.
- **Reference:** `project/project_session.cppm:97-137`.
- **Affected component:** Project lifecycle state machine.
- **Technical evidence:** Decoder-open and entry-point failures return after setting `loading` but do not set `failed` or restore the prior state.
- **Expected behavior:** Every failure has a stable lifecycle state and cleanup policy.
- **Actual behavior:** Missing SLA/invalid entry can leave a partially initialized session reporting `loading`.
- **Impact:** Retry and caller state handling are ambiguous.
- **Failure scenario:** Configure an invalid SLA and inspect state after `load()` returns an error.
- **Root cause:** Error transitions are handled on only some branches.
- **Recommended fix:** Centralize failure cleanup/status transition.
- **Regression risks:** Persisted input events and retry semantics.
- **Relevant validation:** No load-failure lifecycle test.

### MEDIUM-003: Event subscriber exceptions escape after durable commit

- [ ] **Remediation status:** Open.
- **References:** `event_bus/event_bus.cppm:32-42`, `projections/projection_coordinator.cppm:45-48`.
- **Affected component:** Runtime publication boundary.
- **Technical evidence:** Callbacks are invoked after durable persistence without exception containment.
- **Expected behavior:** Subscriber failures are isolated from commit success.
- **Actual behavior:** A callback exception escapes after state has advanced.
- **Impact:** Process termination or inconsistent caller-visible commit status.
- **Failure scenario:** Subscribe a throwing callback and commit an event.
- **Root cause:** No bus failure policy.
- **Recommended fix:** Catch/aggregate failures or use durable asynchronous delivery.
- **Regression risks:** Notification timing changes.
- **Relevant validation:** No throwing-subscriber test.

### MEDIUM-004: Project analysis records an invalid resource identity

- [ ] **Remediation status:** Open.
- **Reference:** `project/project_session.cppm:179-185`.
- **Affected component:** Runtime resource reproducibility.
- **Technical evidence:** Primary resource snapshots use byte size `0` and caller-provided hash text.
- **Expected behavior:** Snapshot identity matches loaded bytes.
- **Actual behavior:** Non-empty input can be represented as zero bytes.
- **Impact:** Resource validation/reproducibility is unreliable.
- **Failure scenario:** Validate the snapshot with `ResourceManager`.
- **Root cause:** Load metadata is not computed/propagated.
- **Recommended fix:** Compute actual digest and size before analysis.
- **Regression risks:** Load cost and metadata changes.
- **Relevant validation:** End-to-end tests use placeholder metadata.

## Findings: Low

### No findings

## Verified Strengths

- [x] Worker priority selection, append-only framing, checksum recovery, and in-memory replay have explicit implementations and focused tests.
- [x] Project manager, session, runtime core, and persistence responsibilities are separated into runtime modules.
- [x] Projection coordinator exposes one commit/rebuild boundary for future transactional remediation.

## Reviewed Areas With No Findings

- [x] Basic worker priority ordering and successful task completion.
- [x] Successful event-log replay and checkpoint advancement.
- [x] Basic project registration and close lookup behavior.
- [x] Runtime CMake module registration.

## Validation Results

- [x] Runtime source/CMake/test registration inspected read-only.
- [x] Existing generated CTest metadata inspected.
- [x] `ctest --test-dir build --output-on-failure`: 49/49 passed.
- [x] `git diff HEAD~2..HEAD --check`: passed.
- [ ] Fault injection, multi-process, sanitizer, and shutdown stress validation were not run.

## Unresolved Questions And Residual Risks

- [ ] Decide whether SQLite is authoritative domain projection or only an event checkpoint/cache.
- [ ] Define whether shutdown drains, cancels, or awaits queued native tasks.
- [ ] Define the transaction boundary between event log, memory projection, SQLite, and event publication.

## Follow-Up Decision

- [ ] Runtime findings `CRITICAL-001`, `HIGH-001` through `HIGH-003`, and `MEDIUM-001` through `MEDIUM-004` remain open.
- [x] Listing projection now persists/replays hash-critical bytes, masks, and operand object facts; full `\build.bat all` passed 49/49 tests.

## Review Addendum: TRACE Filter API (2026-09-24)

- Reviewer: Kilo.
- Reviewed diff: `runtime/telemetry.cppm` changes based on `bca051e` on branch `re/observability-logs`; the decompiler consumer is reviewed separately in [`../services/decompiler/REVIEW_REPORT.md`](../services/decompiler/REVIEW_REPORT.md#review-addendum-internal-trace-pipeline-2026-09-24).
- Assumptions: `RECODE_LOG_LEVELS` is read during telemetry initialization and component overrides are exact-name filters; this change must preserve default INFO filtering and avoid throwing from the filter query.
- [x] Scope confirmed: severity parsing, `minimum_severity`, `enabled()`, and `log()` in [`telemetry.cppm`](telemetry.cppm).
- [x] Source and integration-test behavior inspected.
- [x] Validation status recorded below.
- Files not inspected: live collector delivery, Grafana/Loki query configuration, and unrelated runtime subsystems from the earlier review above.

### critical
- [x] No findings.

### high
- [x] No findings.

### medium
- [x] No findings.

### low
- [x] No findings.

## Verified Strengths

- [x] `enabled()` delegates to the same global/component severity selection used by `log()`.
- [x] Filter lookup failures return disabled rather than throwing into the decompiler.
- [x] The call-site uses the existing component name `decompiler`, so `RECODE_LOG_LEVELS=decompiler=TRACE` activates it without a new setting.

## Reviewed Areas With No Findings

- [x] Default level remains INFO and existing TRACE parsing is unchanged.
- [x] The decompiler module dependency is private to the implementation target.

## Validation Results

- [x] `format.bat runtime`: passed.
- [x] `build.bat decompiler` and `build.bat project`: passed, including final integration testing.
- [x] TRACE-enabled project integration test passed 1/1 in 23.10 seconds.
- [x] `tidy.bat runtime --check`: wrapper completed; clang-tidy processed 0 files and skipped 103 MSVC module consumers.
- [x] Final `git diff --check`: passed.

## Unresolved Questions And Residual Risks

- [x] No unresolved API/filter questions.
- [x] clang-tidy cannot inspect the MSVC module interface, and no live log-export query was run.

## Remediation Tracking

- [x] No findings in this telemetry-filter change require remediation. The older runtime findings above are out of scope and remain separately tracked.

## Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this addendum are proposed for remediation.

## Parallel Batch Decompilation Self-Review (2026-09-26)

- [x] Scope confirmed: bounded worker-pool scheduling, queue-capacity waiting, shared-reader projection access, and RPC-facing batch orchestration in the runtime.
- [x] Reviewer: Kilo, implementation self-review. Reviewed diff: uncommitted changes against `33c23a7` on `re/batch-decomp`.
- [x] Assumptions: `BackendService::handle` serializes mutable RPC cache access; batch consumers run on the orchestration thread after each wave has completed.
- [x] Sources inspected: [`workers/worker_pool.cppm`](workers/worker_pool.cppm), [`project/project_session.cppm`](project/project_session.cppm), [`projections/software_model_projection.cppm`](projections/software_model_projection.cppm), and [`rpc/backend_service.cppm`](rpc/backend_service.cppm).
- [x] Tests inspected: project wave-order test and cold source-tree integration test.
- [x] Areas not inspected: external runtime clients and concurrency under sanitizers.

### Findings By Severity

#### critical
- [x] No findings in this diff; historical runtime findings above remain separately scoped.

#### high
- [x] No findings in this diff.

#### medium
- [x] No findings in this diff.

#### low
- [x] No findings in this diff.

### Verified Strengths And Reviewed Areas

- [x] Queue fan-out is bounded by worker count and queue capacity; queue-space waiting blocks the caller, not a worker.
- [x] Shared projection reads can proceed concurrently while event writes retain exclusive locking.
- [x] Worker wakeups and queue-capacity waiters use separate condition variables to avoid broadcast wakeups during batch dequeue.
- [x] RPC source generation drains each wave and consumes ordered results before advancing.

### Validation Results

- [x] Focused project/RPC/decompiler tests passed; the cold RPC integration suite completed in 261.19 seconds.
- [x] `build.bat all`: full build passed and 56/56 CTest targets passed in 355.64 seconds.
- [x] Runtime clang-tidy wrapper completed but skipped MSVC module consumers; `git diff --check` passed.

### Unresolved Questions And Residual Risks

- [x] The shared Sleigh decoder remains serialized only for instructions absent from analyzed P-code snapshots.
- [x] The source tree was validated with the repository fixture; no synthetic 100,000-function stress or speedup-ratio benchmark was run.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.

## Review Addendum: OTel and Logging Transparency (2026-09-27)

### Runtime Telemetry Change Self-Review

Date: 2026-09-27
Reviewer: Codex (self-review)
Reviewed diff: task worktree changes against the current base revision

#### Scope and assumptions

- [x] Scope confirmed: inspect telemetry context ownership, RPC summaries, batch outcomes, and the nested-context regression test.
- Reviewed [telemetry.cppm](telemetry.cppm), [project_session.cppm](project/project_session.cppm), [server.cppm](rpc/server.cppm), [backend_service.cppm](rpc/backend_service.cppm), [rpc-agent.ps1](rpc/rpc-agent.ps1), and [runtime_tests.cppm](tests/runtime_tests.cppm).
- Assumption: this change is limited to telemetry transport, structured logs, and diagnostic reporting; domain RPC results remain unchanged.
- Not inspected: unrelated runtime source and frontend implementation.

#### Source and test inspection

- [x] Source diff inspected for the scoped files.
- [x] Regression test inspected: [runtime_tests.cppm](tests/runtime_tests.cppm), `NestedSpanAndContextScopesRestoreTheirParentContext`.
- [x] Mutation summaries checked for bounded fields and absence of request/response bodies.
- [x] Validation status recorded below.

#### Findings

##### Critical

- [x] No findings.

##### High

- [x] No findings.

##### Medium

- [x] No findings.

##### Low

- [x] No confirmed findings.

#### Verified strengths

- The telemetry state is installed before default span attributes are applied, so operation and component attributes are retained.
- String literals remain string attributes and failure results are explicitly typed.
- Captured context tokens are detached once by their owning SDK token, preventing nested teardown from removing an equal parent frame.
- Successful write RPCs receive one bounded INFO summary; read summaries remain DEBUG.
- `rpc.backend.lock_wait` records mutex contention before serialized handler work, with method and wait duration.
- Cache-only decompiler/get requests have an explicit cache outcome span and one focused DEBUG log.
- Rename TRACE output captures the final generated function source only when decompiler TRACE is enabled and caps it at 64 KiB.
- A regression test exercises nested child, captured-context, and sibling trace IDs.
- [x] Reviewed areas and validated behavior with no findings.

#### Validation

- [x] `build.bat runtime`: passed; final focused run 1/1 CTest target, 10.69 seconds.
- [x] `build.bat rpc`: passed on retry; RPC CTest passed, total command 284.09 seconds.
- [x] `build.bat all`: final complete run passed all 56/56 tests; CTest total 273.95 seconds.
- [x] `git diff --check`: passed; Git emitted only expected LF-to-CRLF working-copy notices for Markdown/PowerShell files.
- [x] Live JSON-RPC check: `decompiler/get` operation `op_9c1c54072732415b9fd4b7c9df308680`, trace `0b9ecb4c5ab9e124a5fb49f1fd05059d`, showed a 7,702 ms `rpc.backend.lock_wait`, a 0.233 ms artifact lookup, and a correlated DEBUG cache-hit log.

#### Unverified risks and limitations

- [ ] The numeric address attributes cast 64-bit offsets to signed `int64_t` in [backend_service.cppm](rpc/backend_service.cppm), [project_session.cppm](project/project_session.cppm), and decompiler callers. Fixtures use ordinary low user-space addresses; offsets above `INT64_MAX` were not exercised and may appear negative in telemetry. This is an unverified representational edge case, not a confirmed defect in the tested workloads.
- Read completion logs remain DEBUG by design; an INFO-only Loki query for a read may therefore return no matching log even though its trace exists.

#### Unresolved questions

- None for the scoped runtime changes.

#### Residual risks and follow-up decision

- [x] Final follow-up decision: no critical, high, or medium remediation is required by this review. If high-bit address offsets need first-class querying, preserve them as canonical hexadecimal strings or introduce an explicit unsigned-address serialization contract.

## Phase 2 Runtime Module Self-Review (2026-10-01)

### Review Scope

- [x] Scope confirmed: runtime CMake/README changes, [telemetry.cppm](telemetry.cppm), child [telemetry/types.cppm](telemetry/types.cppm), [projections/software_model_projection.cppm](projections/software_model_projection.cppm), and runtime tests.
- [x] Reviewer/date: Codex implementation self-review, 2026-10-01.
- [x] Assumptions: public telemetry imports and serialized project query behavior stay stable; reducer and provider ownership remain with their parent modules.
- [x] Sources/tests inspected: facade re-export, CMake registration, query delegation, SQLite/runtime test changes, and context propagation coverage.
- [x] Validation: final clean build/test passed 56/56; tidy wrapper passed.
- [x] Areas not inspected: broader OpenTelemetry SDK/provider lifecycle was not refactored; detailed child reports are in [telemetry/REVIEW_REPORT.md](telemetry/REVIEW_REPORT.md) and [projections/software_model/REVIEW_REPORT.md](projections/software_model/REVIEW_REPORT.md).

### Findings for This Diff

#### critical

- [x] No findings; no remediation items.

#### high

- [x] No findings; no remediation items.

#### medium

- [x] No findings; no remediation items.

#### low

- [x] No findings; no remediation items.

### Verified Strengths and Reviewed Areas

- [x] Existing public telemetry consumers retain the same facade import.
- [x] QueryContext does not own projection state and query results remain copies under the projection's shared lock.
- [x] Added module file sets compile in the clean full build.

### Validation and Residual Risks

- [x] `build.bat all --clean --test`: passed 56/56.
- [x] `tidy.bat runtime --check`: exit 0; 1 translation unit analyzed and 162 module consumers skipped.
- [x] `git diff --check`: passed.
- [ ] ContextSnapshot, ContextScope, Span, and provider/log modules remain in the parent telemetry module for later extraction.

### Final Follow-up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.
