# Oracle-First Analyzer Equivalence Workflow

Status: **verification and implementation plan, not a parity claim**. This is the authoritative handoff workflow for diagnosing the existing port. Keep the [implementation plan](PLAN.md), [port evidence](GHIDRA_PORT.md) and [execution reports](../../tasks/) as historical evidence; do not infer completion from their older checkpoints.

## 1. Objective and Honest Guarantee

Make the ten selected C++ analyzer implementations observably equivalent to the designated Ghidra implementation on the frozen inputs and configurations, including GTA5. Equivalence requires the same analysis decisions and entity state at meaningful boundaries, not merely successful compilation, the same analyzer names, or matching final totals.

No finite testing workflow can honestly promise universal equivalence or a fixed time to completion. The guarantee this workflow can enforce is narrower and useful: **a failed, incomplete, mismatched, or unverified comparison cannot pass**. Every accepted result must have reproducible provenance, a complete semantic trace, a completed queue, and exact entity equality for the declared scope. Broader claims require more inputs, path coverage, and source-level proof.

The agents must optimize for locating and fixing the **earliest causal divergence**. They must not optimize for making a final counter look closer to Ghidra.

## 2. Why the Compiled Port Still Differs

Compilation establishes that the translated declarations, types, modules, and linker references are compatible. It cannot establish equivalence of numeric operations, null handling, container traversal, exception paths, instruction contexts, scheduling, or model mutations. A correct analyzer body running on a different Program is a different computation.

The current implementation is not a complete one-to-one transfer. Its own source evidence documents the differences:

| Boundary | Concrete current evidence | Verification consequence |
|---|---|---|
| Input Program | [PE import audit](../../tasks/2026-10-19_21-00-02_pe-loader-import-audit.md), [runtime ledger](shared/runtime/GHIDRA_PORT.md) | Header/directory markup, external functions and memory extents are not yet equivalent. Fix this before blaming an analyzer. |
| Function creation and thunks | [command ledger](shared/commands/GHIDRA_PORT.md) | Body carving, reverse-start discovery, computed thunk side effects and other paths remain partial. A matching top-level method name does not close these dependencies. |
| Symbolic propagation | [propagation ledger](constant_propagation/GHIDRA_PORT.md), [dependency ledger](constant_propagation/dependencies/GHIDRA_PORT.md) | Injection, merges, parameter/return inference and operand attribution require explicit verification; do not call a restricted interpreter equivalent. |
| Scheduler and event delivery | [native manager](shared/analysis/AutoAnalysisManager.cppm), [scheduler ledger](shared/analysis/GHIDRA_PORT.md) | Explicit-flush, single-thread/native callback adaptations must preserve source dispatch and batching semantics. They are not proven by an empty final queue. |
| Decoder and language resources | [processor defaults](shared/runtime/ProcessorContextDefaults.cppm), [Sleigh service](../sleigh/README.md) | Equal bytes with a different SLA/PSPEC/context can produce different instructions. Existing PE/Sleigh services remain the primitives, but their inputs and outputs must be audited. |
| Output and telemetry | [CLI](tests/cli/analyzer_cli.cpp), [oracle exporter](tests/cli/oracle_entities.py), [telemetry adapter](shared/src/AnalyzerTelemetry.cppm) | Incomplete attributes, missing checkpoints or unmatched log schemas are verification defects, not evidence of equality. |

Previously observed failures included a missing processor-context default, fabricated default-fallthrough references, signed clipping of a 64-bit maximum address, and temporary native provenance objects that expired. These are concrete language/dependency discrepancies despite compilation. Do not explain them away as harmless C++ implementation details.

The existing Java source/method hash lock is an inventory, not a proof that every C++ method preserves the corresponding Java body. Each reachable difference needs source comparison and behavioral evidence.

Maintain a small exercised-path ledger for the current first-divergence case: original class/method/signature and hash, native method, reached source branches/helpers, representation mapping, unsupported/deviating behavior, and validating artifact. Mark a method `transferred` only for source-backed behavior; mark `equivalent-for-case` only after the matched case passes. A method that merely forwards to a simplified manager or copies its signature is not a completed transfer. Do not audit thousands of unrelated methods before fixing one reproduced source operation.

## 3. Stop Rules and Scope Discipline

1. Do not run another full GTA analysis until the earlier failing gate has been repaired and its narrow reproducer passes. An already-running user-authorized process may finish; do not overwrite its executable, artifacts, configuration or processor resources. Label it as an old-build diagnostic if the sources have changed.
2. Do not change the oracle's algorithm to match native behavior. Instrumentation may observe; it must not add analyses, repair entities, force different event flushes, reorder work or suppress source errors.
3. Never import oracle functions, strings, references or decisions into the native production run. Read-only comparison is allowed; oracle state injection is not acceptance evidence.
4. Do not filter missing entities/categories, strip semantic fields, disable an analyzer/default companion, modify hashes, or change thresholds solely to reduce differences.
5. No successful no-op for an unsupported reachable source method. Record `unsupported` with its exact call path and stop acceptance at that boundary.
6. Counts are navigation aids. Equal counts do not allow advancement if full state, queue order, input ranges or mutations differ.
7. Task return values are compared as source return values, not assumed to mean "the Program changed." Actual changes are measured independently.
8. No broad Ghidra framework port by discovery count. Implement the direct source closure of the first failing operation, including necessary dependencies, and document untouched paths.
9. Never treat a timeout, heap failure, task/error-budget limit, missing terminal record, telemetry loss or failed exporter as a completed oracle or native run.
10. Preserve unrelated worktree changes. Do not create worktrees, change models, run formatting/static analysis, commit, or merge unless separately authorized. Build through repository wrappers and run PyGhidra only through `scripts/run_ghidra_python.bat`.

## 4. Evidence Layout and Status Vocabulary

Use fresh directories under the owning worktree's build tree. Keep a frozen, completed oracle immutable and reuse it only when the full provenance/configuration still matches.

```text
build/analyzers_new/verification/<input-id>/<profile-id>/<pair-id>/
  pair.json                         # requested scope, hashes, capabilities and validity
  java/provenance.json              # source + effective loaded JAR/resource identities
  java/effective-options.json       # typed actual options, not only requested values
  java/registrations.json            # concrete classes/roles, priorities and enabled flags
  java/import-only/*.jsonl           # actual pre-analysis state
  java/semantic-trace.jsonl           # ordered mandatory control/state records
  java/final/*.jsonl                 # complete terminal inventories
  java/summary.json                  # completion, counters, terminal trace integrity
  native/...                        # exactly the same artifact contracts
  comparison/import.json
  comparison/first-divergence.json
  comparison/final.json
  cases/<stable-case-id>/            # bounded first-difference reproducer and source evidence
```

These filenames are a **proposed target artifact contract**. The current scripts do not already generate all of them. Existing `progress.json`, `initial/`, `final/`, `manifest.json` and `ghidra-trace.jsonl` must be retained and mapped explicitly during migration, never renamed in place to imply stronger evidence.

Allowed verdicts:

- `INVALID`: mismatched provenance, missing schema/records, unsupported scope, cancellation or incomplete output.
- `DIFFERENT`: comparable, complete evidence has a semantic or entity difference.
- `PREFIX_MATCHED`: a verified prefix or isolated callback matches; the rest is not accepted.
- `MATCHED_FOR_PAIR`: complete declared process and entity comparison passes for this frozen pair only.

"Compiled," "ran all ten," "same totals," and "completed_with_omissions" are not parity verdicts.

## 5. Gate A: Freeze the Actual Executions

### A1. Pin the designated oracle

Record the uninstrumented algorithm revision and the instrumented checkout revision separately. Compare every changed analyzer/dependency file, not merely `AnalyzerTelemetry.java`. A revision difference is allowed only when its complete relevant diff is reviewed and demonstrated to be instrumentation-only. Otherwise select a single source baseline before testing.

Use `GHIDRA_SOURCE_DIR` for original source comparisons. Locate the instrumented `analyzer-oracle-min/wt/analyzer-other-stages/ghidra` checkout from the supplied setup. Do not silently substitute the installed public Ghidra when that checkout cannot launch.

Record the JARs actually loaded by the JVM, their SHA-256 hashes and Java class origin locations. A successful Gradle task in a source checkout does not prove those JARs were loaded. A mixed-revision launch tree is invalid until all relevant artifacts are resolved and audited. Capture exporter/tool hashes too.

### A2. Freeze primitives and resources

Freeze input SHA-256, image base, loader identity/options, architecture, endian, pointer size, language ID, compiler ID and decoder/loader build identity. Hash the actual `.sla`, `.ldefs`, `.pspec`, `.cspec`, selected pattern constraints/files, `.sng` model and any FID/debug data exercised by the selected profile. The native decoder remains the existing [PE loader](../pe_loader/README.md) and [Sleigh service](../sleigh/README.md), not the old analyzer engine.

Use the same version-aligned resource corpus. Do not merge installed/source pattern roots or assume 12.1.3 resources are interchangeable with a 12.3 Java implementation. Language defaults, explicit context rows and temporary decode overrides are separate states and must all be recorded where applicable.

### A3. Freeze effective registration and options

Export actual typed values after option registration/default resolution, including PSPEC overrides and options consulted indirectly. Record boolean/integer/string/enum types and absence separately; stringifying all values hides relevant distinctions.

Identify registrations by source class and role, not UI name alone. `CreateThunkAnalyzer` and ordinary `FunctionAnalyzer` both display `Subroutine References`; early thunk is a separate default registration. Record every selected processor subclass, deferred Function Start phase, one-time analyzer and background command. Compare category, priority, registration order, enabled/applicable state and effective options.

Begin with a deterministic diagnostic profile using one worker **only if both real implementations honor it**. Record separate pool settings and verify actual execution. A single-thread diagnostic is not proof of default/multithreaded parity. Restore the requested production profile for final acceptance; never disable early thunk or a companion without a separately declared matched profile.

Observed registration gaps requiring audit before the next pair: the CLI explicitly constructs the main Function Start analyzer, but not all separately declared Function Start phase classes; it constructs `CallFixupAnalyzer`, but not the distinct same-name `CallFixupChangeAnalyzer`. Do not enable every source class indiscriminately: first observe the original Java registration/options gates and then reproduce exactly which roles are active for this profile. Missing or extra default roles invalidate scheduling equivalence even when all ten UI labels appear in the native summary.

### A4. Verify the checkpoint really precedes analysis

Label the exact lifecycle boundary: after loader return, after source-owned post-import work, after save/reopen, after registration, and after source event flush. Capture separate boundaries if those operations alter state. Do not call a snapshot `import-only` merely because it precedes `project.analyze`; loader/post-import code may already have created state or queued work.

**Gate A pass:** actual artifacts/options/resources match, hidden registrations are accounted for, and the boundary is source-defined and reproduced. Otherwise report `INVALID`, not an analyzer discrepancy.

## 6. Gate B: Make Telemetry Comparable Before Long Runs

### B1. Compare semantics, not wall-clock log bytes

The Java and C++ implementations need the same versioned semantic event names, field definitions and observation boundaries. Distinct service names and trace IDs are desirable for filtering and must not be made identical. Exclude timestamps, durations, host/process IDs, trace/span IDs and allocator addresses from equality. Preserve every field that affects execution.

Grafana must show the same semantic story: registration, selected task, exact input, before-state, callback/command result, delivered events, queued follow-up work and after-state. Duration is compared for performance diagnosis, not as a required equal value.

### B2. Required mandatory event set

| Event | Boundary | Required semantic data |
|---|---|---|
| `run_begin` | Verified Program ready for the declared lifecycle boundary | Pair/profile/schema IDs; semantic provenance digest; capabilities. |
| `registration` | Each actual source registration | Class/role ID, UI name, analyzer type, enabled/applicable/default state, priority, registration ordinal, typed-options digest. |
| `import_checkpoint` | Each source-defined import/setup boundary | Full inventory hashes/counts, memory-byte/block digest, explicit and implicit context digest, pending source-event/queue state. |
| `task_enqueue` | Real scheduler enqueue or coalescing action | Logical task ID, producer/parent ID, registration/command type, priority, FIFO ordinal within its bucket, callback kind, input/restriction/settings digests, coalescing result. |
| `task_begin` | Immediately after source dequeue, before mutation | Dispatch sequence, logical ID, full input/restriction digests, typed parameters/options, before-state and pending queue/event digests. |
| `callback_end` | Source callback/command returned, before source-owned event delivery | Actual return/outcome, mutations summary/digest, resulting state; cancelled/exception/unsupported classification. |
| `events_delivered` | Source batch delivery, not an extra diagnostic flush | Event types/order/ranges and digest, listener/category routing, resulting enqueue/coalescing digest. |
| `task_end` | Same source scheduler boundary in both implementations | After-state digest, queue digest/length, command status and source terminal outcome. |
| `run_end` | Final source completion hooks and required event processing finished | Completed status, queue/event state, full final export manifest, event total and terminal stream checksum. |

Class/role IDs are fixed mappings to original Java classes. A one-time command with the same displayed name must have its own type/role and parent enqueue identity. OTel trace IDs are transport correlation; semantic IDs come from actual deterministic enqueue/dispatch history. Do not align tasks only by display name or nearest timestamp.

Each record needs a contiguous local sequence, schema version and predecessor checksum. A source exception must not be recorded as normal success by a C++ scope destructor. Emit actual cancellation/unsupported outcomes and mark absent diagnostics as unavailable, never a matching zero.

### B3. Input-set and state fingerprints

Canonicalize an address as source space identity plus unsigned offset and bounds. Preserve separate namespaces, external/register/constant spaces, overlays and absent addresses. Address sets are sorted disjoint inclusive ranges with exact bounds; a range count/address count alone is insufficient.

Specify exact encoding rules once and test them on both runtimes: Java long bit patterns versus unsigned offsets, integer widths, enum/source/type IDs, `null` versus absent/empty, UTF-8 versus Java UTF-16 ordering, byte arrays, float exceptional values if exercised, and inclusive body ranges. Pin relevant locale/timezone behavior rather than treating different default string normalization as equivalent. Transport IDs/times are excluded only from the semantic comparison payload; retain them in the envelope and its independent stream-integrity checksum for diagnostics.

Before/after fingerprints cover all analyzer-visible entity fields and relevant nonentity state: options, context, protected sets, analyzer-owned deferred/cached state, queued commands, event batches and initialization flags. Record canonical serializer version. Use full payload comparison when a checksum differs; a matching count or hash without verified complete coverage is not proof.

Do not recompute the entire GTA listing per log line. Use a complete initial snapshot plus a deterministic mutation journal and an incremental state fingerprint, independently audited against periodic full snapshots. Handle updates and deletions of existing keys, duplicate multiplicity and type changes. Commutative aggregate hashes or sampled entities are not acceptance evidence. If incremental fingerprints are not verified yet, use full snapshots on the small fixture first and add the efficient form as a separate instrumentation task.

### B4. Coarse by default, targeted only at the first divergence

Mandatory scheduler/callback records must be emitted at both runtimes' corresponding boundaries. OTel fields stay bounded: hashes/counts, phase IDs, classifications and sanitized errors. Full ranges, exact parameters, changed entities and optional decision windows belong in build-tree JSONL artifacts. Never put raw binaries, full request payloads or private paths into indexed labels.

Local JSONL is not exempt from privacy/integrity rules: allowlist semantic fields, sanitize paths/errors, and retain only necessary model values or addresses. Do not copy arbitrary caller payloads, credentials or raw binary contents into diagnostic events. Explicitly owned entity/binary-digest artifacts have their declared scope; they must not be expanded through unsanitized trace arguments.

Do not trace every instruction/address/reference by default. If a callback starts identically but ends differently, enable one source-aligned internal checkpoint sequence in that callback only: candidate selection, decode result, branch merge, rejected/accepted function body, string candidate/extent, reference insertion/precedence, or deferred-task enqueue. Capture relevant details around the first unequal checkpoint, not unrelated earlier noise.

### B5. Telemetry integrity and behavior neutrality

Keep the local semantic JSONL stream as the authoritative ordered evidence. Grafana is the correlated inspection surface; OTLP loss, sampling, out-of-order arrival and unflushed Loki index stats must not silently become missing or matched semantic steps. Require a terminal stream footer and sequence completeness. Mark a logging/export failure as invalid verification, never completed equality.

Instrumentation must not modify Program state, create lazy entities, enumerate state in a way that changes source order, inject event flushes, or consume iterators used by the algorithm. Capture retained snapshots/read-only boundaries. Verify uninstrumented versus instrumented outputs for the same frozen fixture; repeat when instrumentation hooks change. C++ logging allocation/errors must not change callback control flow. Exception handling must preserve the original algorithm's failures.

**Gate B pass:** both runtimes emit the same semantic schema and observation boundaries, a known-equal control sequence compares successfully, a deliberately changed field is rejected, and the instrumentation-neutrality control passes. Current OTel spans alone do not satisfy this gate.

### B6. Minimal implementation order, not a new framework project

Deliver this gate in small demonstrable slices:

1. Define one versioned schema and class/role mapping file. Start with run identity, registration/effective settings, task begin/end, exact input-range artifact references and local sequence integrity. Emit it at the actual source boundaries in both runtimes.
2. On the small fixture only, capture complete state snapshots at those boundaries and run a simple streaming first-difference comparator. Use the existing complete entity serializer where possible; avoid introducing a generic snapshot database or a new checkpoint execution engine.
3. Add enqueue/coalescing and source-owned event-delivery records when the first schedule/input difference requires them. They are mandatory for final process acceptance but need not block fixing a proven earlier import mismatch. If a missing record prevents locating causality, report `INVALID` and implement that record before attributing an algorithm bug.
4. Pass same-runtime repeatability and instrumentation-neutrality controls; the comparator must reject a changed parameter/range and a missing/truncated record, not merely accept one happy-path trace.
5. Only after that fixture evidence is correct, replace expensive full-per-task snapshots with audited incremental mutation batches for GTA. Until this optimization exists, capture full snapshots at import/final and selected first-divergence boundaries, and state the unverified interval explicitly. Do not spend days on Merkle/index infrastructure before a usable small-fixture comparison exists.

The comparator's basic deterministic algorithm is: validate schema/provenance/footer; read the next stable record on both sides; compare event kind, logical task ancestry, parameters/input and covered state; on the first mismatch emit the last matching and first differing records and stop diagnosis. EOF on only one side is a difference if both streams are complete, otherwise invalid evidence. A missing causal predecessor or sequence gap is invalid. No fuzzy resynchronization is allowed for acceptance; any diagnostic resynchronization must be separately labeled.

## 7. Gate C: Equal Starting Program, Then Equal Schedule

### C1. Compare complete import/setup state before a callback runs

Run both import-only paths on the existing core fixture with Gate A provenance. Compare all nine existing entity categories: memory, functions, instructions, references, data/strings, symbols, context, bookmarks and relocations. Include fields required by the source algorithms, full function bodies, reference operand/type/source/primary/association/offset/shift, datatype paths, external functions and actual memory byte extents.

Inspect the first changed record and its original loader source. Fix real native memory mapping, header/directory markup, imported function/symbol semantics or context initialization. An analyzer fix is not allowed to compensate for missing loader state. Never seed an entity because its address appears in oracle output; seed it from the exact original PE metadata operation.

Keep file sorting only for unordered full inventory comparison; preserve arrays and duplicate records. An equal hash requires exact scope/serializer verification. Context equality on an empty fixture alone does not validate context merging.

**Gate C1 pass:** exact starting entity state and source-observable nonentity state match, including queued post-import work. If they do not, the first divergence is import/setup, not an analyzer.

Do not let construction of the complete trace system postpone a known import fix: provenance plus the existing complete initial exports already localizes a genuine import-state difference. Repair and verify that gate first or alongside independent schema work. Likewise an exporter-only mismatch must be resolved by checking the real model state; it is not automatically a missing algorithm.

### C2. Compare registration and initial queue

Match typed options, class/role registrations and the real enqueue/coalescing sequence. Then compare the first dequeued task's priority, category, input ranges, command parameters and Program state. Fix the earliest scheduling mismatch before interpreting different callbacks as algorithm bugs.

Use the source's queue tie/order, event accumulation and flush semantics. Do not force a new order to look similar in logs. If concurrency produces different independent completion order, compare the source happens-before/enqueue relations in a separate supported concurrent contract; first obtain a single-worker deterministic control. Never sort away a causally relevant order discrepancy.

**Gate C2 pass:** the paired first task sees the same exact input/state and was selected by equivalent source scheduling.

## 8. Gate D: The First-Divergence Repair Loop

Agents must follow this algorithm exactly:

1. Validate Gate A/B evidence. Reject invalid pairs before doing any numerical comparison.
2. Validate the import/setup and registration/queue gates. If one fails, diagnose that earliest failure and do not inspect later analyzer deltas as causes.
3. Scan the two semantic streams once in source order; stop diagnosis at the first unequal stable record or missing sequence element. Use enqueue ancestry and class/role identity, not fuzzy alignment.
4. Classify the first difference using the decision table below. Later mismatches are cascading symptoms until the earlier one is fixed.
5. Write one case record containing the last matching boundary, first different boundary, exact expected/actual values, changed entity or queue evidence, and original Java/C++ method paths.
6. Reproduce the smallest failing operation from an equal state. Prefer rerunning the verified prefix from a fresh import, not recreating an allegedly equivalent Program with guessed metadata. Short-circuit after the diagnostic boundary is allowed only with `PREFIX_MATCHED`/`DIFFERENT` status; never call an intentionally stopped prefix completed.
7. If both `task_begin` records match but `callback_end` differs, add bounded checkpoints inside that one original callback/dependency, rerun, and locate its earliest differing operation. Full final diff is used to select supporting entities, not to guess a repair.
8. Read the complete original method and every reached helper branch relevant to this operation. Inspect numeric widths/overflow/shifts, address-space ordering, object identity, containers, null/absence, exception class, state ownership and source mutation order.
9. Translate the missing/different source behavior. No compensating heuristic, extra entity, threshold tweak or later cleanup. A direct dependency may require a full exercised helper path; an interface/signature alone is not a translation.
10. Build only affected `analyzers_new` targets using the preserved wrapper/configuration. Record failed commands and durations; never accept wrapper exit0 without checking the linker result and actual executable identity.
11. Rerun the failing reproducer and its source-prefix control. Require the former first mismatch to disappear and every earlier matching record to remain equal. Verify full affected entities, including removed/replaced ones.
12. Continue streaming comparison to the next mismatch. Repeat until the small fixture completes with exact process/state/final entities. Only then promote the verified fix to GTA validation.

Efficiency budget: start each case with one reproducer and one concrete source hypothesis. After two unsuccessful changes or repeated identical errors, reassess the last matching boundary and the dependency call graph; do not repeat the same long build/run or introduce a broader heuristic. Cache the valid oracle and verified prefix artifacts. Measure source/edit/build/run time and use the narrowest executable check that exercises the failing operation. A short source-level microcase is useful only if it reproduces the oracle's inputs/state and failure, not as a replacement for the paired integration case.

Keep the initial request's test scope: use CLI fixture/prefix/byte-range reproducers and shared verification-tool controls rather than introducing separate test suites for every analyzer. If a new isolated test is genuinely necessary, keep it within the owning integration/verification harness and document why the available CLI case cannot protect the contract.

| First difference | Owner/path to inspect | Forbidden response |
|---|---|---|
| Resource/config/registration digest | Launcher, actual JAR/SLA/PSPEC/options/class selection | Treat version/default differences as harmless. |
| Import state | Original PE loader markup/mapping and native model seeder | Patch an analyzer to recreate an oracle-listed address. |
| Queue or input set differs before task | Event batching, routing, priority/FIFO, deferred roles, source state | Change callback order or ignore extra tasks. |
| Same input/state, different decode | Context precedence, language resources and direct Sleigh primitive | Force expected instruction length or discard bad branches. |
| Same decoded facts, different body/thunk | CreateFunction/CreateThunk source walk, boundaries, overlap and side effects | Merge/split bodies to match the final oracle without source evidence. |
| Same candidate bytes, different string result | Search width/alignment/model/terminator/extent/overlap | Adjust minimum length or score to fit a fixture. |
| Same proposed reference, different stored result | Operand attribution, type/source precedence, association, primary and offset/shift | Compare endpoints only or map every operand to mnemonic. |
| Same mutation, different later state | Manager identity/lifetime/invalidation/events/rollback | Add a post-pass repair to mask the first mutation discrepancy. |
| Same actual state, different JSON | Complete serializer/field/null/multiplicity contract | Remove a real field or emit an assumed default. |
| Missing/truncated telemetry | Instrumentation/exporter integrity | Declare equality from the surviving records. |

### Required case record

```json
{
  "case_id": "immutable-input-profile-boundary-id",
  "verdict": "DIFFERENT",
  "last_matched": "task_begin:logical-id",
  "first_different": "checkpoint:logical-id:ordinal",
  "classification": "dependency_semantics",
  "expected_artifact": "java/exact-record-location",
  "actual_artifact": "native/exact-record-location",
  "original_method": "Ghidra/path/File.java:method-signature",
  "native_method": "services/analyzers_new/path/File.cppm:method-signature",
  "hypothesis": "One testable cause, not a final-count correlation",
  "source_evidence": "Exact branch/contract that differs",
  "reproducer": "Existing supported command or explicitly proposed missing harness",
  "validation": "Not yet run",
  "next_action": "Implement the specific original branch and rerun this case"
}
```

This is a proposed schema, not a claim that the current CLI already emits case files. Do not write placeholder evidence and mark the case fixed.

### Worked diagnosis examples

- Different SLA hashes or different effective thread options: `INVALID` pair. Fix launcher/profile selection and reproduce; do not patch disassembly or propagation from that comparison.
- Same input/provenance, but native import lacks PE header data units present in Java: first failing boundary is import markup. Trace the original loader's structure creation and references; do not lower the string analyzer's acceptance to avoid strings in those missing structures.
- Same task input and full before-state, but native flow refs differ: inspect source prototype/default flows, reference construction and operand indices at a bounded internal checkpoint. Do not use final endpoint counts to choose an arbitrary `operand=-1` or delete a call edge.
- Same function candidate and source-decoded instructions, but its body absorbs another entry's range: inspect original body traversal/overlap/thunk rules at the first accepted extra edge. Keep the exact old prefix as the regression; do not carve the final body with oracle-listed addresses.
- Same actual model state, but native JSON adds a field absent from the declared common schema: fix the serializer to that agreed complete schema and rerun. This is distinct from deleting a required function signature field merely because the native model does not implement it.

## 9. Fast GTA5 Workflow

1. Reuse the existing small core PE and targeted subranges/functions as CLI diagnostics. Do not spend hours on GTA to discover a missing context default, schema field or wrong loader seed.
2. Complete the source-aligned instrumentation and import-only gates on the fixture, then on GTA. GTA import may exercise directories/mapping not represented by the fixture; a fixture match does not waive the GTA import gate.
3. Produce one immutable instrumented GTA oracle with frozen requested options, completed analysis and complete final export. Store its compact semantic stream and boundary hashes. Export no per-function decompilation or large Markdown dossiers by default.
4. Run native against the same input/profile, reading that oracle **only for comparison**. An optional live observer compares stable committed callback/batch boundaries. Do not compare final Ghidra bodies against transient native functions and stop on legitimate intermediate growth/merge.
5. If a stable first mismatch occurs, save its causality window and diagnose it. The full census may continue only when explicitly selected as diagnostic mode; it must not generate thousands of unrelated fixes. The current user-authorized live GTA run is such diagnostic evidence, not a trusted paired parity run.
6. Use a verified prefix replay or focused source harness to validate each fix. If checkpoint reload is not yet fully source-equivalent, restart from fresh input and replay the matched prefix; do not implement a lossy snapshot loader to save time.
7. Run broader native acceptance only after narrow evidence is green. Regenerate the Java oracle only when its actual input/options/resources/instrumentation semantic schema changed. A native algorithm fix alone does not invalidate an immutable valid Java oracle.
8. Record active task, phase, task input size/ranges, queue size, stage elapsed time, inspected work and memory in durable progress. A heartbeat is diagnostic liveness, not a semantic event; never compare heartbeat arrival times for equality.
9. If a stage is slow, identify its stack and source complexity using bounded passive evidence, without stopping an active user-authorized run. Representation-only indexing changes require exact before/after record and trace controls. Build into a separate directory while a binary is mapped by the running process; verify the next run uses the intended executable hash.

### Avoid expensive false starts

- Verify free memory/disk and exact launcher artifacts before a large oracle. A bigger heap is an environment change, not an algorithm fix.
- Keep OTLP enabled but bound per-task records; disable per-item tracing except for the failing window.
- Write final large JSONL streams incrementally and compare on disk. The existing [comparator](tests/cli/compare_entities.py) retains full payloads and multiplicity using scratch SQLite; it is comparison storage, not a copied Ghidra database.
- Check completion state and stream/export checksums before comparing. Do not search several hours of unrelated Grafana streams; use the exact paired operation/trace IDs and a narrow window.
- A long-running process wait must use tracked background monitoring or scheduled observations. Do not use shell sleeps/log-poll loops. Never start a second GTA run because the initial progress file is stale.

## 10. Final Summary and Acceptance

Each CLI should produce a small final summary containing actual provenance/configuration, completion/queue status, resource identities, registration/callback counts, per-stage work/duration, complete entity file/count/checksum manifests, stream integrity, unsupported scope and comparison verdict. Persist the before/after full entities separately.

The final diagnostic report must distinguish:

- Function entries missing/extra versus differing bodies at shared entries; compare full discontiguous inclusive bodies, name/source/thunk/no-return/signature/ABI and external functions separately.
- All string entities versus ASCII-analyzer-produced strings; show address, datatype path, content, width, length and terminator extent. A content match is not a full entity match.
- Reference exact `(from,to,operand)` attachment plus kind/type/source/primary/association/offset/shift payload; endpoint-only equality is a diagnostic projection.
- Instructions, data, symbols, explicit/implicit context, memory extents/bytes, relocations and bookmarks. A matching empty context export is not validation of nonempty context algorithms.
- First process divergence and its causal record versus final cascading differences. Both must be linked, not conflated.

Use the existing [complete comparator](tests/cli/compare_entities.py) unchanged in principle: exit0 is complete exported-record equality, exit1 is a difference, exit2 is invalid/incomplete comparison. Add a separate semantic-stream comparator with equally explicit verdicts. A full record comparator needs the same declared complete schema on both sides; all required fields must be implemented, not removed from both exporters.

Acceptance for a frozen pair requires all of the following:

- Valid source/JAR/decoder/resource/options/registration provenance and verified import lifecycle boundaries.
- Equal full initial Program state and source-relevant deferred state.
- Equal complete semantic sequence or verified source concurrency contract, with no missing records or unmatched scheduled work.
- Completed native and oracle analysis, source completion hooks executed, no pending queue/events, no cancellation/task-budget/error/unsupported stop.
- Equal complete final entity multisets across all required fields/categories and identical relevant loaded memory bytes.
- No reachable pending/deviating source path silently bypassed, no oracle data injected into native analysis, no hard-coded expected entity repairs.
- Source-aligned regression reproducer, instrumentation-neutrality evidence, focused build/tests and independently checked evidence report.

Before accepting a deterministic profile, run it at least twice on each engine with fresh state and require identical semantic traces and complete final entities within that engine. If repeatability fails, investigate actual source concurrency/container/environment dependencies instead of sorting away the disagreement. Then exercise the required production worker profile under its declared scheduling contract; deterministic single-worker evidence alone cannot certify it.

Do not declare the current port equivalent merely because all callbacks executed or several categories happen to match. Maintain separate `compiled`, `runnable`, `import-matched`, `prefix-matched`, `fixture-matched` and `GTA-pair-matched` statuses.

## 11. Agent Handoff and Ownership

The coordinator owns the frozen pair, stage gates, scheduler/export schema and first-divergence queue. One agent owns each active case and its implementation files. A second agent can review the specific Java/C++ branch independently; it must not edit the same file. Independent source research is allowed, but concurrent edits to shared model declarations/aggregators caused duplicate definitions previously and must not recur.

Assign work only after the first-divergence case is localized. Import, decoder, scheduler, strings and propagation are **owner categories**, not invitations to implement all of them in parallel. Never let cheaper agents independently guess interfaces or add fallback classes to unblock compilation.

Every assignment must contain:

- Goal and non-goals; exact input/profile/pair/case ID.
- Original source revision/path/method and native path; last matching and first differing evidence.
- Exact owned files and forbidden shared files; known tool/command capabilities.
- Required source behavior, allowed representation changes, current unsupported scope.
- Narrow reproducer, expected verdict, regression control and build timeout.
- Required return: cause, changed branch/dependency, actual command results/durations, earlier-prefix preservation, remaining differences and updated source evidence.

The agent's execution report must be created at task start under `tasks/` in the owning worktree. `GHIDRA_PORT.md` status may advance only with corresponding source and run evidence. "Implemented most methods," "should compile," and "root will verify later" are not completed case verdicts.

Agent loop, suitable for a short system/task prompt:

```text
Validate the supplied frozen pair and last matched boundary.
Reproduce ONLY the first supplied semantic difference.
Read the original method plus its exercised helpers.
Identify one concrete language/model/scheduler/decoder discrepancy.
Implement the original behavior in the assigned files; no compensating heuristic.
Run the focused build and the exact reproducer/control.
Reject incomplete evidence and preserve every earlier matching boundary.
Return source-backed cause, results, artifacts and the next first difference.
Do not start a broad GTA pass or edit shared schemas without coordinator approval.
```

## 12. Current Tools Versus Work to Implement First

| Capability | Current state | Required next action |
|---|---|---|
| Ten-source compilation and real fixture run | Implemented in `build.bat analyzers_new`; five focused checks include [native pipeline](tests/cli/verify_native_run.py) | Keep as runnable regression, not parity acceptance. |
| Complete category exports | Nine category files now exist; remaining function/datatype/reference field gaps are declared in manifests | Finish fields from actual source model state; keep omissions invalid for full parity. |
| Exact full record comparison | Implemented in [compare_entities.py](tests/cli/compare_entities.py) | Pair it with provenance/terminal-state validation before declaring equality. |
| Native algorithm/task OTel | Existing stage scopes/task logs and counters | Add agreed schema, effective typed parameters, stable class/role IDs, exact input/state digests and exception-safe terminal events. |
| Java differential JSONL | Existing helper emits a partial `ghidra-trace.jsonl` event stream, not a scheduler-complete trace | Add actual registration/enqueue/dispatch/event-batch boundaries, space-preserving addresses, schema/integrity/footer; do not treat current selected candidate/mutation events as complete coverage. |
| Native complete local semantic JSONL | Not established by the current exporter | Implement durable matched stream with sequence/integrity and bounded local detail before relying on OTel as a comparator. |
| First-divergence stream comparator | Not established | Implement one-pass causal alignment with strict invalid/different/prefix/full verdicts. |
| Stable boundary checkpoints/prefix replay | Current initial/final exports only; no proven source-equivalent checkpoint loader | Add source-aligned checkpoint observers and bounded stop-after-boundary diagnostic mode; replay from fresh import first. |
| Oracle provenance/default production profile | Saved core oracle exists but differs from earlier native thread/resource settings | Freeze a fully matched pair; do not label an old diagnostic snapshot as acceptance. |
| Live GTA diagnostic | Existing old-build uncapped process was still running at planning start | Preserve it unless separately authorized; never combine its old-build state with newer source results. |

Additional observed runner hazards: native and oracle parsers currently default the constant-thread option to two, while previous native fixture runs explicitly selected one. Always set and record the chosen value rather than remembering an old default. The copied `tests/cli/default.json` is a legacy broad profile containing additional analyzer keys; do not pass that file as an "exactly ten" profile. Omit `--config` for the current native supported-ten selection, or prepare a separately validated typed ten-only profile. The intended final profile must still include every actual Java role associated with those ten names.

Observed instrumentation starting points: native [task span/log boundary](shared/analysis/AutoAnalysisManager.cppm#L274-L296) records name/priority/invocation, and [stage adapter](shared/src/AnalyzerTelemetry.cppm) emits stage counts/enter/exit. The original instrumented `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java:194-228` writes sequence/timing plus selected events, but has no common schema version, predecessor checksum or terminal footer. Its scheduler hooks at lines467-519 report profile/registration/callback counts, enabled/priority/trigger and aggregate add/remove input sizes, not typed effective option values or full input ranges. Its current trace address normalization is offset-only. `FunctionAnalyzer.java:103-184` emits candidate events absent in the native counterpart, and the current oracle exporter configures an empty address filter, so candidate tracing is unfiltered. These are audited current gaps; implement the common contract, do not pretend both existing helpers already record it.

The completed telemetry audit also found native stage `enabled=true` is hard-coded rather than taken from its actual scheduler registration, native `AnalysisScheduler.runAnalyzer` has no matching callback telemetry, and no inspected native analyzer callsite invokes its explicit `recordDifferentialEvent` API. Existing stage scopes cover selected algorithms, not every source operation. Java `analysis.legacy_analyzer` spans wrap added/removed callbacks, while native `analyzer.task` wraps dequeued work; these are different boundaries and must not be aligned by name alone. The Java writer is synchronous/locked and its trace setup installs a listener and queries Program state; observational intent is not proof of behavior neutrality. Verify those effects with the control in Gate B instead of claiming zero impact.

### Safe existing command skeletons

Run from the owning backend worktree. Resolve paths from project scripts/environment and the actual manifest, not from copied workstation constants. These commands do **not** implement the missing telemetry/checkpoint tooling above.

```powershell
# Build the independent implementation, not the old analyzer_cli.
cmd /c build.bat analyzers_new --test

# Current native supported syntax. Choose a fresh output and verified version-aligned SLA.
& '<actual-build-output>\analyzers_new_cli.exe' --input '<fixture-or-GTA5.exe>' --sla '<verified-x86-64.sla>' --output '<fresh-native-output>' --constant-threads 1

# Every PyGhidra script must use the repository wrapper.
# Ensure its actual Ghidra selection points at the verified instrumented runtime first.
scripts\run_ghidra_python.bat services\analyzers_new\tests\cli\oracle_entities.py --input '<same-input.exe>' --output '<fresh-java-output>' --constant-threads 1

# Strict complete final/initial entity comparison; not a process-sequence comparator.
python services/analyzers_new/tests/cli/compare_entities.py --expected '<completed-java-phase>' --actual '<completed-native-phase>' --report '<fresh-comparison.json>'
```

Verify `--help`, effective settings and wrapper argument forwarding before invoking a large run. The older `services/analyzers/tests/cli` accepts `--oracle`, `--strings-oracle` and dossier arguments; the new CLI does not automatically inherit them. Study its report infrastructure for reuse, but never route the fresh port through the old `AnalysisContext`/analyzer algorithms. New verification flags must be implemented and tested before this workflow can use them.

## 13. Immediate Prioritized Work Queue

1. **Coordinator:** freeze one version-aligned fixture pair; inspect actual instrumented JAR/resource origins and typed options. Publish the real partial-port list and stop claiming that compilation established a faithful transfer.
2. **Verification owner:** implement the common mandatory local semantic stream and matched OTel boundaries, plus the first-divergence comparator and terminal integrity. Add one known-equal control and one deliberately mismatched control. Do not instrument every item.
3. **Import owner:** pass the fixture import-only gate using original PE mapping/headers/directories/external functions/context. Verify memory extents and contents, not just loader metadata presence. Do not repair downstream strings/references to compensate.
4. **Scheduler owner:** compare real registrations, event batches and initial queue after import equality; close the first routing/coalescing/order/parameter mismatch. Include commands and source callbacks without conflating duplicate UI names.
5. **First failing dependency owner:** use the Gate D loop. The current known body/thunk, reference attribution, propagation and string differences are candidate evidence, not an unconditional parallel fix list.
6. **Coordinator:** require exact fixture process/final-state equality before the next acceptance GTA pair. Use the already-running GTA only as retained performance/candidate evidence.
7. **Acceptance reviewer:** check complete GTA initial/process/final evidence and all required source scope. If any gate is missing, report the exact first remaining failure and keep the goal open; do not deliver a synthetic 100-percent guarantee.

This queue is designed to make progress monotonic: every verified prefix remains a regression control, and only the earliest unexplained difference is repaired next. It replaces repeated full-binary trial-and-error and final-count tuning with a reproducible cause-and-effect workflow.

## 14. Coordinator Checklist

- [ ] Frozen pair: actual source/JAR/SLA/PSPEC/CSPEC/pattern/model provenance and typed options validated.
- [ ] Registration audit: original classes and hidden/default companion roles observed and reproduced; no UI-name-only matching.
- [ ] Comparable evidence: source-aligned local semantic stream exists on both sides, with integrity and known-equal/known-different controls.
- [ ] Starting state: complete import/setup entity and deferred-state comparison passes for the small fixture.
- [ ] Initial dispatch: real source queue/events/input sets match; source concurrency profile is recorded.
- [ ] First-divergence case: one owner, one concrete cause, original method/helper evidence and a narrow replay command.
- [ ] Regression: fixed case and every previously verified prefix remain equal; updated port ledger records unsupported reachable paths.
- [ ] Fixture acceptance: complete process and full final records match with no omissions, unfinished tasks or invalid evidence.
- [ ] GTA import gate: version-aligned actual GTA import/setup state matches before interpreting analysis differences.
- [ ] GTA acceptance: immutable completed oracle, paired native stream, zero unexplained process/entity differences, independent evidence check.

After every work interval, report **the first failed gate/case and its exact evidence**, not just elapsed time or counts. If a worker cannot produce the failing reproducer, it must return the missing evidence/tool capability and must not start broad speculative implementation. If a fix requires an additional dependency, show the actual original call that reaches it and assign that dependency under the same case before proceeding.
