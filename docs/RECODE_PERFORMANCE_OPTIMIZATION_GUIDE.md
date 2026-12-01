# ReCode — Performance Optimization Guide for Coding Agents

## 1. Mission and mandatory rules

When asked to optimize ReCode, investigate and implement measurable improvements to the requested workflow. Do not stop at a list of suggestions unless the user explicitly requests analysis only. ReCode processes large binaries and project databases; an optimization that works for a small fixture but requires loading the entire project into RAM is not acceptable.

Optimize **end-to-end latency, throughput, and peak/retained memory together**, while preserving correctness, durability, and existing observable behavior. The preferred optimization is usually to do less work, not to make unnecessary work faster.

- **MUST** establish a comparable baseline before changing performance-sensitive logic.
- **MUST** investigate the actual execution path, using static code inspection and runtime evidence (Grafana Tempo, logs, SQLite, counters, or a profiler).
- **MUST** identify the cause of the bottleneck, not merely the slow function that contains it.
- **MUST** check for redundant work, bad algorithmic complexity, unnecessary database traffic, and repeated input preparation before introducing caching or more workers.
- **MUST** formulate a falsifiable hypothesis, make one independently attributable change at a time, and measure its effect.
- **MUST** remove unsuccessful experimental changes, including their unused configuration, tests that only enforce rejected tuning values, and documentation. Preserve unrelated user edits and independently useful diagnostics.
- **MUST** verify output correctness and memory impact before accepting an optimization.
- **MUST NOT** claim a speedup from intuition, a passing test, one faster child span, or a reduced query count alone.
- **MUST NOT** specialize production logic for the benchmark binary, hide work by moving it outside the measured interval, silently skip outputs, weaken durability, or add unbounded caches.
- **MUST NOT** introduce speculative abstraction layers, parallel implementations, compatibility fallbacks, or narrow conditional branches just to improve one example. Fix the shared cause at its proper ownership boundary.

Use the existing project architecture, C++ conventions, build/test tooling, SQLite access layer, logging, and tracing facilities. Do not build a new benchmarking or observability framework when existing tools suffice. The following limits and thresholds are defaults for investigation, not new production constants.

## 2. Execution algorithm (follow this order)

```text
DEFINE the user-visible operation, workload, completion condition, and budgets
INSPECT the relevant code and existing diagnostics
MEASURE a reproducible baseline
RECONSTRUCT the actual runtime path and count the work

while performance target is unmet and investigation budget remains:
    RANK proven/suspected bottlenecks by end-to-end impact
    SELECT the largest actionable bottleneck
    if its cause is not established:
        ADD only the missing diagnostics; reproduce and inspect
        if evidence is still insufficient: revise the hypothesis or defer it
    WRITE one falsifiable hypothesis and predicted metric changes
    IMPLEMENT the smallest coherent root-cause fix
    RUN focused correctness tests and cheap validation
    if correctness fails: fix or roll back the experiment
    MEASURE the same workload with the actual updated executable
    if improvement is real, useful, and within resource/correctness budgets:
        KEEP the change; record evidence; use it as the new baseline
    else:
        ROLL BACK only this experiment; record why; verify rollback
    REPROFILE the full operation (the bottleneck may have moved)

VALIDATE the final combined changes, including RAM and scale
REPORT actual results, rejected experiments, and remaining bottlenecks
```

Do not repeatedly reread the same code or rerun the same unchanged workload without a new question. Each diagnostic run must resolve a specific uncertainty. If a target is already met, stop unless another user-requested constraint remains unsatisfied.

## 3. Establish scope and a trustworthy baseline

### 3.1 Define the operation

Write down:

- Trigger and exact completion condition (RPC request, UI action, background queue settlement, artifact publication, etc.). Measure from the user's perspective as well as internally.
- Workload: binary/fixture, project state, entity/function/reference counts, options, input revision, warm/cold state, concurrency and build configuration.
- Expected outputs, side effects, result counts, and correctness invariants. Distinguish unique logical work from execution attempts.
- Performance target and memory budget, if supplied. Otherwise record current usage and aim for meaningful improvements without materially increasing memory; do not invent a project-wide SLA or RAM limit.

For example, `Decompile All` may include queue admission, native decompilation, C++ source publication, MASM companions and final settlement. Finishing native decompilation alone is not finishing the operation. Record substage timings separately.

### 3.2 Create a reproducible test environment

- Read the relevant repository instructions and existing integration tests/launch scripts. Find the shortest representative workflow; reuse it rather than writing a new harness.
- Record the baseline revision, existing working-tree changes, executable path, build type, test command, project path, SQLite settings, worker count and tracing configuration. Verify that the process actually loads the intended executable.
- Use an isolated test project/database and, where needed, an isolated build/backend. Never modify the user's open project or stop their normal backend to benchmark. Reuse the isolated build directory to avoid unnecessary full rebuilds. Stop only your own isolated process when relinking requires it.
- Restore the same starting state for each comparison. Separate fresh-project, warm-cache, incremental-edit and repeat-operation tests when relevant. Do not compare a cold baseline with a warm candidate. Record background work and readiness conditions. Avoid competing benchmarks on the same host.
- Use an optimized build with the same compiler/settings for both versions; debug measurements are diagnostic, not release performance claims.

### 3.3 Record baseline measurements

Collect what is relevant without creating excessive telemetry:

| Metric | What to measure |
|---|---|
| End-to-end | Wall time from trigger to verified completion; throughput (unique outputs/s) |
| Latency | Stage wall times; per-item median and p95 when the sample is adequate; maximum/tail |
| Work | Unique entities, actual invocations/attempts, repeated successful work, retries, rows visited/returned, bytes processed |
| SQLite | Statement/transaction counts, query times, full scans/sorts, lock/busy time, rows read/written |
| Scheduling | Queue delay, dependency wait, lock wait, handler time, active workers, reserved batches, backlog |
| Memory | Process peak private/committed bytes and resident working set; retained memory after completion; relevant per-worker and cache sizes |
| Correctness | Output identity sets/content or semantic equivalence, queue terminal state, failures and relevant tests |

For multiple cooperating processes, measure all relevant processes during the same run; do not add their separate peak RSS values and call the result a simultaneous peak. Measure disk size, I/O and WAL growth if relevant. Use the same sampling method and tracing settings for baseline and candidate. On Windows, use available process memory counters or a profiler; distinguish working set from private committed memory. A single RSS reading at the end is not a peak-memory measurement.

Start with a single diagnostic run if the workflow is expensive. For acceptance, prefer at least three comparable measured runs per version, with more if noise is large or the claimed gain is small. For expensive runs, fewer runs may be justified for a large effect, but state the limitation. Alternate A/B runs when practical. Keep raw values, median and range, not just the fastest run. Use a short fixture for iteration and a realistically large workload for final scale-sensitive validation.

## 4. Static inspection: find likely causes, not speculative fixes

Trace the operation from its entry point through services, task admission, input builders, SQLite queries, processing, and publication. Follow actual callers and callees, including indirect calls hidden behind helpers. Identify the owner of each logical result and the unit of work (function, source file, project, dependency edge, generation, etc.). Do not scan the entire repository when the requested path is known.

For each major stage, record its input size, expected invocation count, actual data access pattern, asymptotic complexity, and retained memory. Ask:

- Is a project-wide scan executed inside a per-function/per-file loop? Is a nested traversal actually O(N²), or does it visit only the required edges?
- Does each item perform its own SQL query, prepare statement, transaction, RPC, file read, event lookup, JSON decode, or input snapshot construction?
- Do multiple callers compute, queue, invalidate, or publish the same logical result? Do final reconciliation passes rerun already completed work?
- Are changed and unchanged inputs distinguished precisely? Does an unrelated project revision invalidate every artifact?
- Are frequently searched RAM collections repeatedly scanned without a suitable lookup structure? Are those structures rebuilt unnecessarily?
- Are SQL predicates and joins supported by existing indexes? Are unnecessary columns, blobs, sorts, `DISTINCT`, offsets, or whole tables materialized?
- Is data copied, parsed, converted or serialized several times across service boundaries?
- Are locks held across I/O or expensive computation? Are workers blocked, polling, over-reserving serial batches, or waiting on artificial phase barriers?
- Are caches, vectors, pending futures, result objects or task queues growing with the entire project? Do several threads each keep a large copy?

Write a short candidate table (location, suspected cause, predicted scaling, required evidence). Treat static findings as hypotheses until confirmed on the target path. Inspect existing implementations and prior performance reports before adding new mechanisms.

## 5. Dynamic diagnosis: Grafana Tempo first, targeted tools next

### 5.1 Read existing traces

Find the exact run using operation/trace ID, task ID, project, revision, or timestamp interval. Use the configured Grafana/Tempo tools, API or UI available in the environment. If needed, inspect the project's existing tracing setup to discover the datasource and access method. Never invent endpoint credentials or report traces that were not retrieved.

1. Open the root operation trace and reconstruct its timeline. Check whether it includes all asynchronous work; follow trace links, correlated task IDs and logs when child jobs use separate traces.
2. Locate the stages that determine completion, not just the visually longest span. Identify gaps, queue waits and long-tail tasks.
3. For each important span name, summarize count, total duration, median, p95/max as supported by the sample, and representative slow traces. Look for large counts of individually cheap operations as well as expensive operations.
4. Drill into the highest-impact stage. Separate time in the parent itself from child operations; subtract the **union** of covered child intervals when estimating uncovered wall time, not the sum of overlapping durations. Uncovered time is not necessarily CPU time.
5. For parallel execution, reconstruct the dependency/critical path from timestamps and prerequisites. Summed worker durations measure aggregate work, not elapsed time. An 80-second sum across workers does not imply 80 seconds can be removed from wall time.
6. Cross-check trace counts against complete counters or durable task history. Tempo may sample, truncate, or omit spans; missing spans do not prove work was absent. Fetch compact summaries and selected trace details rather than dumping thousands of spans into the agent context.

For durable queue investigation, use actual run/attempt records (for example `runtime_task_runs` where applicable), not only the mutable logical task row. Inspect the current schema. Join tasks to runs and restrict the cohort to the actual benchmark, including linked dependencies; distinguish pre-existing work, retries, superseded attempts, failures, and completed same-input repetitions.

Separate at least: admission -> eligible -> claimed -> handler start -> handler end -> completion/publication. Attribute retry/dependency wait separately from active execution. Do not infer queue wait from timestamps belonging to different attempts.

### 5.2 Add diagnostics only where evidence is missing

Reuse existing OpenTelemetry/RAII tracing helpers and logging conventions. Instrument meaningful boundaries, not every instruction or tiny helper. Start coarse; add nested spans only to split a confirmed opaque stage.

Useful instrumentation points: query or query-batch execution, transaction, lock acquisition vs hold, input preparation, algorithm traversal, serialization, queue admission/claim, dependency wait, handler execution and publication.

Useful attributes/counters (illustrative names; follow existing naming conventions):

```text
operation / task kind / run ID / input generation
items.requested, items.unique, items.processed, items.skipped
queries.executed, rows.returned, rows.visited (if available)
batch.size, batch.bytes, queue.depth, workers.active
cache.hits, cache.misses, cache.bytes, cache.evictions
work.attempts, work.reused, work.invalidated
wait.reason, lock.wait_ms, retry.reason
```

Use stable span names; put variable identifiers in appropriate trace attributes, not metric labels or dynamic span names. Do not attach full binary buffers, generated source, SQL parameter dumps, or giant entity lists. Avoid per-row logging in hot loops; aggregate counts per stage or batch, gate verbose tracing, and bound exporter queues. Preserve trace correlation across worker threads. Keep useful, low-overhead production spans permanently when they conform to existing instrumentation and their cost is acceptable. Remove temporary/noisy instrumentation or gate it behind existing diagnostic configuration. If new tracing materially changes timing, establish a new instrumented baseline and also validate normal production settings.

### 5.3 Choose the next diagnostic tool based on the symptom

| Observed symptom | Next action |
|---|---|
| Many short identical SQL calls | Count per logical operation, inspect callers for N+1, inspect query plan |
| Slow SQL statement | Inspect `EXPLAIN QUERY PLAN`, actual rows/work and lock/busy time |
| Long parent, short children | Split input preparation, waiting, copying, allocation and publication; inspect gaps |
| Repeated completed tasks | Group run records by logical identity + effective input; inspect all admission paths |
| Workers idle with pending work | Inspect eligibility, claim logic, dependencies, dispatcher wakeups and limits |
| Workers saturated, little progress | Inspect actual worker service time, lock contention, oversized reserved batches and repeated work |
| High CPU with no clear trace cause | Use a CPU sampling profiler (e.g. VTune or the available native profiler) |
| Growing or excessive RAM | Use process sampling, allocation/lifetime profiling, cache and in-flight byte counters |
| Large unaccounted I/O | Measure file reads/writes, SQLite I/O and OS wait; use an appropriate system profiler |

If Tempo is unavailable, use existing local timing/logs, durable SQLite records and profilers. If no comparable execution is possible, report the change as **unverified**; do not fabricate measurements or turn a static finding into a proven bottleneck.

## 6. Prioritize bottlenecks and form hypotheses

Rank candidates by measured contribution to the completion path, frequency, scaling risk, memory impact and implementation risk. Focus on the largest actionable source of waste. Estimate an upper bound on the benefit: eliminating 100 ms of work outside the critical path cannot automatically save 100 ms of end-to-end latency. For serial fractions, use the simple Amdahl-style bound; for parallel workloads use observed dependencies and timelines.

Before editing, write a compact experiment record:

```text
H1: [specific cause] at [file/function/query/caller].
Evidence: [trace ID, counters, SQL plan, code path].
Mechanism: [why work happens / why it delays completion].
Proposed change: [one coherent root-cause fix].
Prediction: [which work counter changes, expected wall-time direction/range].
Memory/disk/correctness impact: [bounds and risks].
Falsification: [what result would show this change is ineffective or unsafe].
Validation: [same workload, focused tests, scale case if needed].
```

Do not guess a precise percentage without supporting data. A useful hypothesis predicts an observable mechanism, e.g. "SQL calls fall from one per function to one per bounded batch" or "second same-generation successful execution disappears". If the evidence cannot distinguish two causes, measure the distinguishing variable first.

## 7. Root-cause fix playbook (use in this priority order)

These are investigation patterns, not a checklist of changes to implement blindly. Select the pattern supported by evidence.

### 7.1 Eliminate unnecessary and duplicate work

Check this before tuning the cost of individual calls. For every expensive operation, establish:

- **Identity:** what unique result is being produced (project + function, physical source-file identity, artifact kind, etc.)?
- **Validity:** which effective inputs, dependency versions, output options, and forced-refresh semantics determine whether the result is current?
- **Ownership:** which component is responsible for admitting, computing, and publishing that result?

Count unique identities, actual attempts, and successful executions for the same effective input. Trace every path that requests the result, including bulk coordinators, interactive actions, mutation-triggered updates, retries, recovery, and final settlement. A deduplicated logical task row can still have multiple redundant successful runs.

Prefer removing duplicate scheduling at the owner; reuse current durable results, coalesce equivalent in-flight work, deduplicate a bounded input page, or move invariant work outside a loop. A final sweep should generally check current results and schedule only missing/stale work, not force every operation to run again. Reuse an existing canonical identity/fingerprint mechanism if possible. Avoid making mutable retry metadata part of semantic input identity.

Do not confuse valid retries or changed inputs with redundant work. A result can be reused only if it exists, is complete, and is valid for all relevant inputs. Respect explicitly forced execution. In concurrent admission, use the existing atomic queue/transaction mechanism rather than a racy check-then-enqueue. Protect against stale publication, failed work, cancellation, and recovery after restart. Do not promise exactly-once execution across crashes; ensure safe retries and idempotent publication where applicable.

**Required validation:** overlapping requests for the same valid input coalesce; changed inputs and legitimate forced refreshes execute; failures can recover; stale outputs cannot overwrite newer results. Measure actual successful reruns and end-to-end time.

### 7.2 Remove N+1 and redundant boundary crossings

Look beyond SQL: RPC calls, event-log reads, file reads, input builders, per-entity serialization, lock acquisition, and queue claims can all exhibit N+1 patterns.

```text
Bad:    for each function: load its dependencies individually
Better: collect one bounded page of function identities
        fetch only required dependency facts for that page in batches
        group by identity using a temporary local lookup
        process and release the page
```

Prefer existing bulk APIs, set-oriented SQL, bounded multi-key lookups, and transaction batching. Deduplicate keys before fetching when semantically valid. Avoid replacing N+1 with one massive query or an unbounded join that duplicates large payloads. Validate fan-out, row counts, missing keys, result ordering, consistent snapshots and error behavior. Measure both the number of boundary crossings and total rows/bytes returned.

Distinguish three independent kinds of batching: queue admission/claim, service input preparation, and database read/write. Batching queue reservations alone does not batch database queries or input generation. Increasing one can hurt fairness without reducing the cost of another.

### 7.3 Optimize SQLite access

1. Identify the exact SQL, its callers, bind values/types, call count, table cardinalities, schema, existing indexes and representative selectivity. Run diagnostics against an isolated database or read-only connection; avoid intrusive queries during a timed run.
2. Use `EXPLAIN QUERY PLAN` with representative conditions. Inspect `SCAN`, `SEARCH ... USING INDEX`, join order, automatic indexes, temporary B-trees for sorting/grouping, and covering-index opportunities. A scan is not automatically wrong for a tiny table or a query that needs most rows.
3. Where supported by the existing SQLite build/wrapper, use statement status counters (`SQLITE_STMTSTATUS_FULLSCAN_STEP`, `SQLITE_STMTSTATUS_SORT`, `SQLITE_STMTSTATUS_VM_STEP`) or scan status (`sqlite3_stmt_scanstatus`, if enabled) to distinguish real work from estimated plans. Measure lock/busy time separately from execution. Do not assume a slow wrapper span means a slow SQL engine.
4. Reduce data volume and query count first. Select only required fields; do not hydrate entire entities or large BLOBs to obtain an ID. Use selective predicates, efficient joins, prepared statement reuse, bounded keyset pagination for large ordered walks and batch writes in appropriately scoped transactions.
5. Add or adjust indexes only when a measured access pattern warrants it. Match composite index order to actual equality/range/order predicates; consider partial/covering indexes where useful. Check existing indexes for overlap. Preserve uniqueness constraints, deterministic ordering, and nullable-key semantics. Ensure keyset pagination has a stable unique tie-breaker and handles concurrent mutations consistently.
6. Re-run the query plan and benchmark the operation. Measure database/index size, write amplification, migration cost, and update latency as well as read latency. Test migration on existing projects if the schema changes.

Use the effective SQLite bind-variable limit (query `sqlite3_limit` where appropriate) and a bounded batch budget; account for fixed and per-row parameters. Do not assume every SQLite build has the same limit. Prefer stable prepared statement shapes when practical. Bound transactions to balance commit overhead, writer contention, memory, WAL growth and crash/cancellation semantics. SQLite permits only one writer at a time even in WAL mode; adding writer threads is not automatically helpful.

Do not disable journaling, synchronization, integrity checks, or transaction guarantees to manufacture a speedup. Avoid speculative global PRAGMA changes and blanket index creation. Consider statistics maintenance (`ANALYZE` / `PRAGMA optimize`) when relevant to the installed SQLite version and measured planner behavior, not as a substitute for fixing the query.

### 7.4 Improve algorithms and RAM-side lookups

Remove unnecessary full traversals; restrict work to affected entities and dependencies. Prefer direct lookup or an appropriate range index to repeated linear searches. For graph operations, use adjacency access and a bounded visited/worklist strategy where the semantics permit; avoid rescanning the entire graph for each vertex. Combine compatible passes when it reduces work without compromising clarity or correctness.

Choose structures based on the operation, data distribution, lifetime and actual cardinality: sorted vectors/binary search for compact read-mostly sets, hash maps for repeated equality lookups, suitable ordered indexes for range queries, or existing SQLite indexes for persistent large collections. Do not blindly replace small vectors with hash maps. Estimate construction cost, per-entry overhead, capacity, and lifetime. Preserve deterministic iteration if outputs depend on ordering.

Prefer a durable indexed lookup or a page-local index to a permanent RAM mirror of the database unless measurements justify the latter. Store compact keys/IDs instead of copying whole objects. Avoid rebuilding the same index per item. If the index is project-lifetime, specify its memory bound, mutation synchronization, invalidation and close/reopen behavior.

### 7.5 Reduce materialization, copies and input preparation

Inspect expensive providers and input builders for repeated queries, JSON parsing, copying of entity/IR data, duplicate string construction, and serialization across layers. Fetch only the facts required for the selected function/file/batch; reuse invariant preparation within its valid scope; stream or page large inputs and outputs. Preserve object ownership and lifetime when using views/spans/references or moving values. Do not replace safe copies with dangling references or shared mutable state.

Prefer a single canonical preparation path over several almost-identical versions. If a batch shares common dependencies, reuse the bounded common input without loading unrelated entities. Release temporary buffers before advancing to the next page. Measure allocation and copy volume when these are the suspected cause; optimize individual allocations only after proving aggregate cost.

### 7.6 Improve scheduling and contention

Before adding threads, check queue eligibility, dependency readiness, reserved-but-not-running work, actual handler time, serial barriers, lock wait/hold time, and SQLite writer contention. A long queue lifetime can hide a very short renderer or analyzer.

- Reduce unnecessary queue rows, admission rounds, transactions and lock acquisitions. Shorten critical sections safely; move unrelated expensive work outside locks while preserving invariants.
- Prefer dependency-aware readiness/wakeups over repeatedly polling expensive handlers when existing infrastructure supports it. Avoid lost wakeups, busy loops and dependency cycles.
- Remove artificial barriers only when the dependency graph allows independent stages to overlap and backlog remains bounded. A coordinator should not needlessly occupy a worker while waiting on its own children.
- Tune claim batch size, execution concurrency, page size and priorities independently. Check worker occupancy, fairness, tail latency, interactive responsiveness, cancellation and memory. Priority cannot preempt work already reserved by another task unless the scheduler supports that behavior.
- Increase concurrency only if there is measured capacity to exploit and the per-worker memory and contention budgets allow it. Use existing worker pools and backpressure; do not spawn a thread per entity.

Measure the whole workflow after each tuning change. Reject a larger batch or worker count if it simply shifts latency, starves other work or increases memory without useful benefit.

### 7.7 Introduce caching only when justified

A cache is not the first solution to avoidable work, missing indexes, or duplicate scheduling. First fix those causes. If repeated expensive access remains and reuse is frequent enough, choose the smallest useful lifetime: request -> page/batch -> bounded project/session cache -> durable artifact reuse.

Specify key completeness (including relevant versions/options), value size, byte and/or entry capacity, eviction, invalidation, thread safety, lifetime, and behavior on cache miss. Cache compact reusable facts, not entire project snapshots. Do not introduce permanent state just to compensate for a slow path. Measure hit rate, memory, cold/warm latency, and mutation/reopen behavior. Remove caches that do not pay for their complexity and retained memory.

## 8. Mandatory RAM and scale review

ReCode must remain usable with large binaries (potentially hundreds of thousands of functions and far more references/instructions). A small fixture is insufficient evidence of scalability. For each experiment, estimate the actual memory budget before implementation and verify it after.

```text
Peak additional memory estimate =
    shared retained state
  + maximum active workers * worst relevant per-worker working set
  + maximum queued/reserved in-memory items * bytes per item
  + batch/page data + temporary indexes/sorts + overlapping buffers
  + cache capacity + telemetry/export buffers
```

This is a budgeting model, not an exact RSS formula. Avoid double-counting shared data; account for allocator/container overhead, variable-size payloads, and simultaneous stages. Include SQLite page/temp caches and other significant buffers where relevant. A limit of 1,000 entities is not a byte limit when entities contain variable-size blobs. Bound bytes as well as counts where needed. A 128 MiB buffer per worker with eight concurrent workers allows up to 1 GiB of those buffers alone, before other memory.

Default preferences:

- Bounded pages, streaming, backpressure, indexed selection, and durable worklists over whole-project vectors/maps.
- Reuse existing storage and small per-operation state over persistent duplicate indexes in RAM.
- Release data promptly; bound active jobs, result queues, cache lifetime and diagnostic buffers.
- Prefer processing only affected entities over scanning every entity after each mutation.

Measure peak memory and retained memory after completion, repeated operations, and close/reopen where relevant. Use two or more materially different workload sizes to detect scaling problems; include high-fan-out or large-payload cases when affected. If a full-size project is unavailable, state the untested scale explicitly and provide an analytical bound; do not claim large-project validation.

## 9. Run controlled experiments and decide whether to keep changes

1. Preserve the current accepted state. Record `git status`/diff and isolate your experiment (e.g. a separate patch or local checkpoint). Do not use destructive reset/clean commands or overwrite user changes. Follow repository policy for commits.
2. Make one coherent change addressing one hypothesis. Avoid unrelated formatting, broad refactors, or tuning several independent constants at once. A root-cause fix may legitimately span several files; the goal is causal attribution, not an arbitrary line-count cap.
3. Run focused tests and validate expected output equivalence first. Then rebuild the correct target, launch the actual new executable, reset the isolated fixture, and repeat the baseline workflow with comparable tracing and concurrency.
4. Compare the predicted work counters, end-to-end measurements, memory, and correctness. Inspect new traces: did the bottleneck disappear, move, or merely become less visible?
5. Decide using the rules below. A rejected experiment must leave no dead optimization branches, dormant flags, unused caches, or changed tuning defaults. Keep diagnostics/tests that independently remain valuable. Rebuild the final accepted version after rollback where necessary.

| Result | Decision |
|---|---|
| Reproducible meaningful end-to-end gain; correctness and resource budgets satisfied | Keep |
| Meaningful RAM reduction with acceptable latency/throughput | Keep |
| Local mechanism improved, but end-to-end difference is within run-to-run noise | Repeat only if necessary to resolve uncertainty; otherwise reject as a speed optimization. Keep separately justified correctness/duplicate-work fixes only with explicit evidence and no unacceptable regression |
| Faster but exceeds RAM/disk/fairness budget | Reject or redesign; do not silently trade resources |
| No useful gain or worsened outcome | Revert and record why |
| Correctness, consistency, durability or recovery regression | Reject or fix before retesting |
| Cannot run representative validation | Report unverified; do not label it a proven optimization |

As a default heuristic, a sub-5% wall-time gain deserves extra repetitions and a noise check; it is not an automatic acceptance or rejection threshold. A large confirmed reduction in unnecessary work may be useful for scale even if a tiny fixture shows no timing gain, but validate a larger workload or explicitly report the limited evidence. Do not accumulate unmeasured changes in the hope that they add up.

After an accepted change, profile again. The old bottleneck ranking is no longer reliable. Prefer the next major bottleneck over micro-optimizing a now-cheap stage.

### Investigation stopping and escalation rules

Stop when the requested target and correctness/resource constraints are satisfied, or when no evidence-supported high-value opportunity remains within the task's budget. Do not optimize unrelated subsystems indefinitely. After two failed experiments on the same proposed mechanism, stop tuning it, revisit the diagnosis and choose a different mechanism or escalate the architectural question. If two successive diagnostic runs produce no actionable new evidence, change the diagnostic approach rather than repeating them. These are anti-loop defaults, not a reason to abandon a clearly evidenced issue.

If blocked by unavailable data/tools, expensive rebuilds, uncertain invariants or a major architectural trade-off, provide the strongest established evidence, the remaining unknown, and the next specific diagnostic action. Never claim a target was met when it was not.

## 10. ReCode case study: redundant work in Decompile All

Reference: [commit 361490df1def8141a4724ad718ca87cf311c83e5](https://github.com/Fleynaro/binary-recode/commit/361490df1def8141a4724ad718ca87cf311c83e5) and its [investigation report](https://github.com/Fleynaro/binary-recode/blob/361490df1def8141a4724ad718ca87cf311c83e5/tasks/2026-12-01_18-36-47_latest-decompile-slowdown.md).

The report illustrates why profiling individual algorithms is insufficient:

- An observed all-functions refresh took 73.352 seconds from creation to completion. The workflow included source and MASM publication, not just native decompilation.
- Joining actual run records revealed 108 completed companion executions repeated for the same task and identical input fingerprint. The C++ publication path had already scheduled the MASM companion; the final sweep could restart it unnecessarily.
- The fix reused valid completed results and retained changed-input regeneration. A regression test checked same-input reuse and changed-input execution. A later finding showed that mutable execution-only retry metadata could also cause redundant runs despite unchanged semantic input.
- Subsequent measurements found dependency-refresh fan-out, scheduling waits, and serial batch saturation. A fast MASM render span did not mean the entire companion task was fast. Native decompilation finished much earlier than the full workflow.
- Increasing the source claim budget from 10 to 20 and changing coordinator priority from 200 to -1 were tested and reverted after they failed to deliver useful end-to-end improvements. The report's best fresh-folder run was 26.720 s create-to-terminal / 27.103 s click-to-terminal; the strict 25-second target was not reached. These are historical fixture-specific results, not current guarantees. The report explicitly notes the lack of a full-size 200k-function benchmark.

General lessons: count attempts, not just logical task rows; separate waiting from computation; reuse valid work; fix ownership and readiness before making renderers faster; measure the entire requested workflow; discard failed tuning changes. Do not copy the historical constants into unrelated code.

## 11. Final validation and reporting

Run relevant unit/integration/regression tests using the repository's existing tooling. Depending on the changed path, cover empty inputs, small and multi-page inputs, high fan-out, duplicates, changed inputs, concurrency, retries, restart/recovery, cancellation and output equivalence. Prefer deterministic work-count and correctness assertions in automated tests over flaky hard wall-time thresholds. Add a reusable performance scenario only when the existing harness cannot express the workload and the scenario is justified.

Inspect the final diff: remove failed experiments, duplicate implementations, benchmark-only branches, redundant flags and dead code. Keep only accepted changes and appropriate diagnostics/tests/docs. Verify the final build and measure the final accepted configuration (not a previous experimental executable).

Produce a concise English investigation report in the existing task-report location if the repository requires one; otherwise include it in the final response. Update it after each significant experiment so the next iteration can resume without repeating the investigation. Do not create a new reporting subsystem. Use the following format:

```markdown
# Performance investigation: <operation>

## Scope and reproducibility
- Operation / completion condition:
- Baseline and final revision, build/executable, command:
- Workload / state / worker count / tracing settings:
- Target and memory budget:

## Root causes
- Evidence, trace IDs, task/run cohort, SQL plans, source locations:
- Mechanism and critical-path impact:

## Experiments
| Hypothesis / change | Predicted effect | Measured effect | RAM impact | Keep/revert |
|---|---|---|---|---|

## Final comparison
| Metric | Baseline | Final | Change |
|---|---:|---:|---:|
| End-to-end median (range; run count) | | | |
| Relevant stage time / throughput | | | |
| Unique work / actual attempts | | | |
| SQL calls / transactions (if relevant) | | | |
| Peak / retained memory | | | |

## Correctness validation
- Commands, test outcomes, output counts/equivalence:
- Scale and recovery cases checked:

## Final status
- Retained changes and rejected experiments:
- Target met / improved but unmet / no gain / unverified:
- Remaining bottleneck and measurement limitations:
```

Use `N/A` or `not measured` for unavailable metrics, never invented values. Report latency reduction as `(baseline - final) / baseline * 100%`, and speedup as `baseline / final` for comparable positive times. Distinguish historical, sampled, measured, estimated, and hypothetical results.

### Definition of done

- [ ] The user-visible operation and its actual completion were measured.
- [ ] The major bottleneck was identified using concrete evidence.
- [ ] Each retained optimization has a demonstrated mechanism and justified benefit.
- [ ] Output correctness, relevant tests and memory/scaling impact were checked.
- [ ] Rejected experiments were removed; unrelated user changes were preserved.
- [ ] The final accepted code was built and validated, or missing validation is explicitly reported.
- [ ] The final report makes the result reproducible and states whether the target was reached.

**Core principle: Measure -> explain -> change -> verify -> keep or revert -> repeat. Do not accumulate code. Accumulate evidence and remove unnecessary work.**
