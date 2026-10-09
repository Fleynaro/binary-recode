# Analyzer and Runtime Optimization Research

## Task Statement

Analyze the preceding trace bottleneck report and inspect the corresponding implementation. Propose concrete code changes that could significantly accelerate the analyzers and related modules. Explain in detail why each proposal could improve performance. Where the evidence does not identify a single reliable solution, present multiple hypotheses or alternatives. Include both small, focused changes and substantial architectural options. Produce a detailed Markdown research report; implementation changes are outside this task.

## Execution Timeline

- 2026-10-09 17:33:33 UTC: Started the research task. Confirmed that the backend worktree was clean and read the repository agent instructions. Located the preceding trace report and analyzer port documentation.
- Created the execution report before the substantive source investigation. Read the previous trace report and resolved the paired backend/frontend checkout paths through the repository script.
- Inspected the analyzer context, event scheduler, Scalar Operand References, Aggressive Instruction Finder, Non-Returning Functions, address tables, parameter identification, switch recovery, and native decompiler stages.
- Compared scalar event scoping, aggressive-finder residual scanning/frequency caching, and no-return reference traversal with the original Java sources through GHIDRA_SOURCE_DIR.
- Confirmed that several projection commit and loading stage spans remain alive until method exit. Their inclusive durations cannot be treated as isolated SQLite or decoder costs.
- By 17:44 UTC: Inspected graph publication locking, hypothesis validation, projection rollback copies, and the synchronous stdio RPC loop. Confirmed that the native scheduler already supports bounded pure read-only work reuse.
- Around 17:45 UTC: Confirmed that same-specification Decoder instances share a mutex-protected mutable Sleigh translator; identified the remaining service-level serialization boundary for any proposed decoder pool.
- 17:55:15 UTC: Completed the main research draft. The first Markdown check resolved all 132 local links and checked their line bounds.
- 2026-10-09 17:59:34 UTC: Completed the source-reference, arithmetic, and correctness-contract review. Final report/link validation and worktree checks followed.

## Implementation Details

The investigation uses the measured run in [the preceding trace report](2026-10-09_16-59-39_trace-bottleneck-analysis.md) as its baseline. The proposals are tied to current source, explicit correctness contracts, and a future measurement plan. This report is the only repository change.

### 1. Scope, Evidence, and Main Conclusions

**Inspected backend commit:** 0e3e22302f7c. The measured executable reported revision 5b082c5a776e and RelWithDebInfo. The intervening commit adds the preceding report only; a scoped Git diff found no implementation changes in the inspected modules. Thus the source investigation corresponds to the measured implementation. The frontend source was inspected in the paired checkout resolved by the repository path script.

This report separates three levels of evidence:

- **Observed:** durations, invocation counts, and outcomes recorded in the preceding report.
- **Confirmed in source:** a repeated traversal, locking boundary, decoding call, or copying operation that exists in the implementation.
- **Hypothesis:** how much a proposed change would save, or which unmeasured operation dominates inside a span. No optimization or new benchmark was executed in this task.

The strongest opportunities are reducing repeated whole-model work and replacing linear lookups inside other loops. Increasing optimization flags again is a lower priority: the baseline already uses an optimized configuration.

The recommended first implementation sequence is **P01/P05 indexes, P04 aggressive-finder scan reuse, P08 decoded-instruction reuse, P09 switch candidate filtering, then P03/P06 incremental analysis**. Interactive responsiveness needs **P12 graph publication** and **P16 RPC scheduling** in parallel with the analyzer work. Architectural proposals A01–A04 can extend these changes without discarding the existing runtime.

#### 1.1. Non-overlapping analysis budget

The primary trace is **31e74a1e43abb2cb8e898519a39200b0**, lasting **27.935 seconds**. Its 347 sequential **analysis.legacy_analyzer** calls total **26.538 seconds**, approximately **95.0%** of the wall time. The following table uses those enclosing analyzer calls, rather than adding nested spans.

| Analyzer | Calls | Enclosing duration | Share of trace wall | Principal proposals |
|---|---:|---:|---:|---|
| Aggressive Instruction Finder | 19 | 6.704 s | 24.0% | P04, P08, A02 |
| Scalar Operand References | 20 | 5.726 s | 20.5% | P01–P03, P05 |
| Non-Returning Functions — Discovered | 44 | 4.468 s | 16.0% | P05–P06, A01 |
| Create Address Tables | 20 | 2.400 s | 8.6% | P05, P07 |
| Decompiler Parameter ID | 4 | 2.146 s | 7.7% | P08, P10–P11 |
| Decompiler Switch Analysis | 2 | 1.857 s | 6.6% | P08–P09, P11 |
| Disassemble Entry Points | 1 | 1.446 s | 5.2% | P05, P18 |
| Other legacy analyzers | 237 | Approximately 1.791 s | 6.4% | P18 and shared indexes |
| Outside these analyzer spans | — | Approximately 1.397 s | 5.0% | P00, storage/runtime follow-up |

The first three analyzers account for approximately **16.898 seconds**, or **60.5%** of the entire trace. An ideal elimination of those three costs would still leave approximately **11.037 seconds**. Eliminating only Switch Analysis would leave approximately **26.078 seconds**. This is why a good switch fix should accompany the larger scan/index work.

The 750 **decompiler.native** spans total **3.594 seconds**, including **2.833 seconds** in **decompiler.decode_bodies**. These are already inside analyzer durations. Raw decoding reuse can also accelerate Aggressive Instruction Finder, but its savings must be counted through the enclosing analyzer timing.

#### 1.2. Independent interactive latency budget

The separate **source/map** trace b053000474939e384d0db90dab53c585 took **436.5 ms**: native decompilation approximately **60.5 ms**, graph publication approximately **315.9 ms**. Two small-function reads spent **162 ms** and **293 ms** waiting for a graph-publication lock before returning a reused result.

These measurements justify a separate publication optimization track. They do not establish that every background source-generation call spends 315.9 ms, or that those costs belong to the 27.935-second analysis trace.

### 2. Correct the Measurement Before Selecting a Storage Fix

#### P00 — Bound each stage span to its actual operation

**Size:** small. **Confidence:** high about the attribution defect; no direct algorithmic speedup claimed.

**Source:** [ProjectionCoordinator::commit](../runtime/projections/projection_coordinator.cppm:90), [Span destruction](../runtime/telemetry.cppm:1041), [Span::result](../runtime/telemetry.cppm:1256), [PrimaryBinaryLoader](../runtime/project/loading/primary_binary_loader.cppm:113), [source-tree stage timers](../runtime/rpc/service/source/tree.cppm:183).

The commit method declares read-head, append, persist, flush, apply, and notify spans in the same C++ scope. Calling `result()` sets attributes; it does not end the span. Each stage therefore includes work performed after that stage. The later stages also become children of still-active earlier stages, producing a misleading waterfall.

The preceding report's **230.3 ms SQLite persistence** and **197.1 ms flush** wrapper timings in the interactive trace must be reinterpreted. The actual service spans were approximately **33.2 ms** for **storage.sqlite_projection.persist_batch**, **9.5 ms** for **storage.sqlite_projection.flush**, and **187.3 ms** for **projection.apply_batch**. A substantial part of the apparent flush cost is projection work. The 29 **hypothesis.registry.add** spans total **139.8 ms** inside projection apply, so validation deserves attention before storage tuning.

Use a lexical block or a small operation wrapper for each stage, retaining the outer commit span across the complete operation. Keep result/error values outside the inner scope when later stages need them. Do not change `Span::result()` globally to terminate spans: many callers intentionally set outcome before adding summary attributes.

Apply the same correction to loading spans. In source-tree publication, record the global stage duration before entering the function stage: the present global timer includes the subsequent function loop. The observed 145 ms global and 134 ms function attributes are overlapping measurements.

Add aggregate durations/counters for the currently unseparated work:

- Reference lookup and function-owner lookup.
- AGF frequency construction, shape decoding, candidate proof, and accepted disassembly.
- Parameter/switch decompiler construction, provider decoding, native actions, and output rendering.
- Hypothesis registry clone, payload decode/validation, support eligibility, and projection backup copies.
- RPC request receipt, queue entry, dispatch, response serialization/write, and frontend response processing.

Keep instrumentation at stage boundaries. Per-instruction spans would distort this workload and overwhelm telemetry.

**Validation to add:** ensure stage spans are siblings under the intended operation, their end times precede the next stage, failures retain their stage, and instrumentation changes do not alter results. Investigate the missing manager-level **analysis.legacy_profile** span separately; its absence is not evidence that the legacy profile did not run.

### 3. Scalar Operand References

#### P01 — Replace the instruction offcut full scan

**Size:** small. **Confidence:** high that it removes unnecessary traversal.

**Source:** [ScalarOperandReferencesAnalyzer::analyze](../services/analyzers/scalar_operand_references/src/scalar_operand_references.cppm:105), [existing logarithmic offcut helper](../services/analyzers/shared/src/analyzer_context.cppm:165).

For every plausible mapped scalar target, the local `offcut_instruction` lambda uses `std::any_of` over all instructions. The context already uses an `upper_bound`/predecessor check in its disassembly offcut helper.

Expose one documented context lookup and use it in the scalar analyzer. For a canonical non-overlapping listing, find the last instruction whose start is no greater than the target and test its checked end address. This changes each target lookup from **O(I)** to **O(log I)**. Exact starts must remain accepted; only strict interiors are offcuts.

**Important constraint:** direct `define_instruction()` callers are less restrictive than normal `disassemble()` callers. Establish the non-overlap invariant for all supported insertion paths before relying on a single predecessor. If overlapping instruction records remain supported, use an augmented interval index or a verified fallback that preserves the old any-match behavior.

**Why this helps:** the measured pass repeatedly inspects roughly 11,000 instructions and 18,000 operands. A map lookup avoids walking thousands of unrelated records for each accepted-address candidate. The exact saving needs a stage timer; the full 5.726-second analyzer duration is only an upper bound.

**Regression coverage:** exact start, strict interior, last byte, adjacent instruction, missing target, maximum address, and supported overlapping synthetic records.

#### P02 — Index relocations and inspect only a source's references

**Size:** small to medium. **Confidence:** high about complexity; magnitude unmeasured.

**Source:** [relocation lookup](../services/analyzers/scalar_operand_references/src/scalar_operand_references.cppm:62), [duplicate-reference lookup](../services/analyzers/scalar_operand_references/src/scalar_operand_references.cppm:168), [existing instruction reference indices](../services/analyzers/shared/src/analyzer_context.cppm:1178).

Currently every scalar operand searches every relocation block/entry, even when no relocation falls inside that instruction. Duplicate detection also searches the complete reference vector.

Build an immutable sorted relocation index once per loaded image. Query entries in the half-open instruction interval with `lower_bound`, then apply the current relocation-type width, encoded-value comparison, masking, and memory-read rules to only those entries. Cache decoded relocation values if the image is immutable. Preserve multiple entries at an address and unknown relocation-type fallback behavior.

For duplicate references, start with `InstructionRecord::reference_indices`, already populated by `add_reference()`. Inspect only indices belonging to the instruction source. P05 provides a general source index for references that precede instruction definition or have no instruction record.

**Why this helps:** relocation work becomes **O(log L + matching entries)** rather than **O(L)** per operand. Duplicate checks become proportional to one source's outgoing degree rather than the entire project's references. Preserve the current predicate: any existing reference for the same operand can suppress the scalar, and certain flow references suppress it when their target matches, even without the same operand index.

**Alternatives:** a hash map by relocation address gives cheap exact lookups but requires up to instruction-length queries; a sorted vector handles interval queries directly and has lower allocation overhead. Benchmark both on realistic relocation densities.

**Validation:** relocation inside an instruction, multiple relocations, HIGH/LOW/HIGHLOW/DIR64 widths, small relocated scalars, non-relocated small values, and existing flow/operand references.

#### P03 — Process the changed instructions and track deferred target dependencies

**Size:** medium. **Confidence:** high that repeated scans are avoidable; incremental correctness needs explicit tests.

**Source:** [ignored event input and complete listing loop](../services/analyzers/scalar_operand_references/src/scalar_operand_references.cppm:29), [AnalysisEvent address payload](../services/analyzers/shared/src/analyzer_types.cppm:59), [event coalescing](../services/analyzers/shared/src/analyzer_manager.cppm:469).

The analyzer subscribes to `code_added` but ignores the supplied events and scans every instruction. The trace records **222,787 scanned instructions**, **361,973 operands**, **37 new references**, and **19 no-match invocations**.

A first implementation should extract and deduplicate `code_added` addresses, look up those exact records, and process their operands. Preserve an explicit full-scan path for direct callers that request it; define empty-event semantics rather than silently treating an empty batch as a completed partial run.

A stricter incremental implementation should also retain an address-target dependency map. Existing operands can become newly acceptable when a function body is carved, ownership changes, or a previously blocked target becomes an entry. Revisit the affected source operands on those changes. A simple persistent `processed_addresses` set would miss these transitions.

Suggested state:

1. Exact instruction decode/version for each examined source.
2. Pending scalar candidates grouped by resolved target interval.
3. Listing and function-body changes that invalidate the candidate's offcut decision.
4. Source-reference changes that invalidate duplicate/priority decisions.

Until fine-grained invalidation exists, use a conservative full scalar pass after relevant body/ownership changes, while normal code-add batches stay local. Merely using the original code trigger semantics is easier, but may change the current C++ implementation's whole-state fixed point; compare both outputs before accepting it.

**Why this helps:** with approximately 11,000 final instructions, the measured instruction visits are close to 20 complete passes. A single initial pass plus small deltas could remove most of those visits. That is a work-count opportunity, not a measured 20x runtime prediction: dependency rechecks and index maintenance consume time.

The original `ScalarOperandAnalyzer.java::added` uses `Listing.getInstructions(set, true)` for the affected address set. This was verified through GHIDRA_SOURCE_DIR. The native proposal preserves the project's additional behavior instead of assuming a literal Java port is sufficient.

**Validation:** incremental batches versus a fresh full analysis, newly decoded code, ownership/carving changes, priority upgrades, repeat events, removal/replacement where supported, cancellation, and deterministic reference ordering.

### 4. Shared Indexes That Benefit Multiple Analyzers

#### P05 — Add source/target reference indexes and exact body ownership lookup

**Size:** medium. **Confidence:** high about repeated linear searches.

**Source:** [AnalysisContext::add_reference](../services/analyzers/shared/src/analyzer_context.cppm:1136), [function_containing](../services/analyzers/shared/src/analyzer_context.cppm:2018), [flow override mutation](../services/analyzers/shared/src/analyzer_context.cppm:1713), [body interval index precedent](../runtime/hypotheses/hypothesis_store.cppm:3658).

This is shared infrastructure rather than a new analysis architecture:

- Maintain `source -> reference indices` for outgoing queries.
- Maintain `target -> reference indices` for incoming queries.
- Maintain a typed identity index for duplicate relations, plus a source/target/operand index for stronger-source precedence.
- Maintain function body intervals, including discontiguous ranges and shared ownership, for containment queries.
- Maintain relocation-address and bookmark-category/address indexes where repeated use justifies them.

Use stable reference indices rather than pointers into the vector. Reallocation invalidates pointers. A flow override changes the reference's effective kind and can require updating derived call/fallthrough indexes even if source and target stay the same. Merge-only access changes must invalidate consumers that depend on read/write classification. Rebuild or patch indexes on any removal/reordering path.

The present `function_containing()` returns the first matching function in entry order. An interval index must preserve that selected-owner result where compatibility code expects it. A simple predecessor in the function-entry map is incorrect for shared bodies and separated ranges. Use overlapping interval lookup with deterministic lowest-entry selection, or return all owners and adapt callers deliberately.

**Complexity:** incoming/outgoing lookups become **O(log R + degree)** or expected **O(1 + degree)**. Body lookup becomes interval-search work rather than scanning every function and range. Duplicate insertion can approach **O(1)** average or **O(log R)** while keeping the exact equality and precedence rules.

**Why this helps:** Non-Returning Functions currently scans all references at each of **577,432** visited fallthrough addresses. Scalar and address-table analyzers also perform repeated listing/ownership lookups. Initial disassembly repeatedly inserts references through two full-vector searches. This change attacks multiplicative work across several of the largest spans.

**Alternatives and tradeoffs:**

- Build local read-only indexes at analyzer entry: fastest to implement and easy to validate, but repeats O(R + body intervals) setup every invocation.
- Maintain context-owned indexes at mutation boundaries: more code and invalidation responsibility, but amortizes setup across the complete profile.
- Build a compact sorted index for each stable epoch: good iteration locality; rebuilding every small mutation can erase the benefit.

Start with local incoming-reference indexing for P06 and source indices for P02, then consolidate into context-owned indexes if maintenance costs are small. Estimated memory is O(R + body intervals); measure retained bytes and capacity, particularly for larger binaries.

**Validation:** compare indexed results with the current linear oracle after additions, access merges, source-priority decisions, flow overrides, body repair/carving, shared bodies, and reset/rebuild. Existing contracts include [stronger-reference enrichment](../services/analyzers/shared/tests/function_body_tests.cppm:29), [shared bodies](../services/analyzers/shared/tests/function_body_tests.cppm:169), and [carving](../services/analyzers/shared/tests/function_body_tests.cppm:199).

### 5. Aggressive Instruction Finder

#### P04 — Scan undefined gaps, cache shapes, and preserve residual work

**Size:** small first patch, medium for persistent state. **Confidence:** high about repeat work; cursor invalidation is a design requirement.

**Source:** [shape-key construction](../services/analyzers/aggressive_instruction_finder/src/aggressive_instruction_finder.cppm:75), [known-function frequencies](../services/analyzers/aggressive_instruction_finder/src/aggressive_instruction_finder.cppm:248), [byte scan and first-discovery return](../services/analyzers/aggressive_instruction_finder/src/aggressive_instruction_finder.cppm:325), [data-overlap check](../services/analyzers/aggressive_instruction_finder/src/aggressive_instruction_finder.cppm:225).

Each invocation rebuilds function-start frequencies, walks executable regions from their beginning, and stops after one discovery. Across 19 calls it considered **454,801 bytes**, produced **31,257 shape candidates**, and ran only **61 proofs**. A final no-candidate pass rejected **40,560 of 43,520 bytes** as already defined.

Implement in increasing scope:

1. **Skip defined intervals in one step.** Walk the merged occupied code/data intervals and scan their complement. The current map predecessor checks are already logarithmic, but they are executed once per defined byte. Retain byte-by-byte trials within undefined x86 gaps; changing to a fixed instruction stride would lose possible starts.
2. **Reuse known instruction records for function-start shapes.** The shape key requires two mnemonics and lengths. It currently calls the full decoder even when both instructions are already in the listing.
3. **Cache each immutable address's shape result**, including invalid decode, within the analysis run. Maintain frequency counts incrementally when known function entries change, rather than redecoding every entry on every pass.
4. **Retain a residual candidate worklist or scan cursor.** Continue after an accepted candidate rather than rescanning all earlier gaps. Refresh occupancy after each disassembly, and let normal higher-priority analyzers run between discoveries.
5. **Replace per-byte/per-data nested overlap checks** in `body_contains_data()` with interval intersection against decoded instruction extents. Cache the proof's decoded records so overlap validation and accepted disassembly do not decode the same addresses again.

**Why this helps:** defined bytes need no candidate decode; repeated failed shapes need no new decoder call. The expensive full decode includes p-code generation and operand/hash metadata even though shape filtering only needs mnemonic/length. P08 and A02 further address that shared cost.

**Invalidation contract:** the key includes immutable bytes, loaded SLA identity, processor context, and decoding options. When a new function shape crosses the frequency threshold of four, previously frequency-rejected addresses with that shape must become candidates again. New data/code changes invalidate occupancy/proof decisions. A monotonically advancing cursor alone is insufficient.

The original Java implementation caches its function-start map and operates on residual undefined sets, scheduling another one-time pass after discovery. That behavior was inspected through GHIDRA_SOURCE_DIR. Its approximate 10% function-count refresh heuristic should not be copied blindly: precise native frequency updates are possible and easier to reason about.

**Architectural alternative:** classify undefined gaps once into shape buckets, then schedule only addresses whose shape is eligible at the current frequency epoch. This saves repeated shape comparisons and supports targeted reactivation. Bound the cache by bytes/entries and do not retain full p-code for every possible byte indefinitely.

**Risks:** accepting many candidates in one batch changes the interleaving of function creation, no-return repair, and data discovery. Preserve the current one-discovery scheduling contract in the first patch. Neither lower proof limits nor reduced candidate coverage is required for the optimization.

**Validation:** the [existing discovered-start fixture](../services/analyzers/aggressive_instruction_finder/tests/aggressive_instruction_finder_tests.cppm:24), minimum-function guard, a new shape becoming frequent after earlier rejection, data defined between passes, interleaving with body repair, cancellation, decoder/context changes, and a final complete no-candidate sweep.

### 6. Non-Returning Functions

#### P06 — Index post-call evidence, avoid unchanged repair, then add a dependency worklist

**Size:** small/medium for local changes; larger for incremental propagation. **Confidence:** high about traversal cost; incremental propagation must preserve grounding.

**Source:** [incoming reference scan](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm:62), [catalog loading](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm:92), [caller repair](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm:182), [CFG traversal](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm:314), [global evidence pass](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm:488).

The 44 invocations visited **577,432 fallthrough addresses**, with **38 no-evidence results**. At each address, `has_inconsistent_references_to()` scans the entire reference collection; `function_containing()` also scans all function ranges. The effective work includes approximately **O(visited fallthrough addresses × R)** plus ownership scans.

**First patch:**

- Build an incoming-reference index once per invocation and route the helper through it.
- Use P05 indexed ownership.
- Cache normalized known-name catalogue data per exact input/configuration identity instead of reopening and renormalizing it each pass.
- Precompute an instruction's textual no-return indicator once per immutable decode.
- Repair only incoming calls whose current override/body state is unsatisfied. Already known targets still need repair when new callers appear; do not use `newly_marked` alone as the gate.

The sequential fallthrough walk advances by a positive instruction length and checks overflow. A further small option is replacing its allocating `std::set` of visited addresses with a checked strict-progress invariant. First verify every supported instruction record has nonzero length; retain a diagnostic/fallback for malformed records. Branch/CFG traversals still need visited sets. Preserve the existing [indicator beyond 300 instructions](../services/analyzers/non_returning_functions/tests/non_returning_functions_tests.cppm:122) contract.

**Second patch: suffix/evidence memoization.** Cache a post-call evidence result keyed by caller ownership, instruction/flow versions, relevant incoming-reference versions, and target call-fixup semantics. Reuse shared suffixes in long fallthrough chains. Record visited intervals so code, data, incoming-reference, or ownership changes can invalidate the affected results.

**Larger alternative: dependency worklist.** Maintain:

- Call target to incoming callers.
- Function to callees/jump destinations and reverse dependents.
- Dirty post-call evidence roots.
- CFG/body version and evaluated no-return summary.

On a newly grounded no-return fact, enqueue its dependent callers; reevaluate changed CFGs rather than every function. Group strongly connected call components if recursion makes repeated traversal material. A recursive component cannot justify itself merely because all its calls stay within that component: preserve the current requirement for a reachable known no-return destination and the absence of returning/unknown exits. Explicit fallthrough call-fixups retain precedence.

The implementation already breaks at the first fixed-point pass with no new no-return function. Adding that break again would not help. The remaining opportunity is eliminating repeated whole-project entry passes and repeated helper scans.

**Why this helps:** indexing removes a multiplicative reference scan without changing evidence rules. Incremental propagation changes work from complete scans per event wave toward changed functions and their dependent edges. Catalogue caching is useful housekeeping but cannot alone explain or remove 4.468 seconds.

**Validation:** [read/write/unspecified references](../services/analyzers/non_returning_functions/tests/non_returning_functions_tests.cppm:205), [unrelated-function reference rejection](../services/analyzers/non_returning_functions/tests/non_returning_functions_tests.cppm:243), [reachable simple blocks](../services/analyzers/non_returning_functions/tests/non_returning_functions_tests.cppm:288), [fallthrough fixup protection](../services/analyzers/non_returning_functions/tests/non_returning_functions_tests.cppm:319), new callers of old targets, recursive chains, stale evidence removal where supported, and full-versus-incremental output equivalence.

### 7. Create Address Tables

#### P07 — Normalize scan ranges and index candidate validation

**Size:** medium, with a small alignment patch available first. **Confidence:** high about redundant checks; individual substage savings need measurement.

**Source:** [linear listing conflict lookup](../services/analyzers/create_address_tables/src/create_address_tables.cppm:123), [target validation](../services/analyzers/create_address_tables/src/create_address_tables.cppm:163), [linear relocation lookup](../services/analyzers/create_address_tables/src/create_address_tables.cppm:215), [scan-range creation](../services/analyzers/create_address_tables/src/create_address_tables.cppm:594), [candidate loop](../services/analyzers/create_address_tables/src/create_address_tables.cppm:639).

This cost is overwhelmingly a **cold first pass**: approximately 2.365 seconds of the 2.392-second child-span total. The other 19 calls collectively cost only approximately 27 ms. The analyzer already uses event-scoped ranges and an incoming-destination index; introducing those features again is not a new optimization.

However, the range container deduplicates identical pairs, not overlapping ranges. An initial full-region range can coexist with thousands of single-address code-event ranges. Normalize to a sorted interval union per memory region before scanning. Preserve separate range starts when they are semantically necessary table boundaries; the current loop has no such explicit boundary rule, but accepted-table consumption and mutation ordering must be compared.

Start each range at the first address satisfying **table alignment**, then advance by that alignment. The measured 96,407 unaligned cells out of 110,421 scanned cells imply that most outer-loop iterations cannot become starts. Alignment rounding must preserve absolute-address alignment, handle overflow, respect the inclusive endpoint, and interact correctly with the accepted-table consumed-byte skip. This reduces loop/check overhead; it does not remove the expensive work at aligned addresses.

The larger saving is likely indexed validation:

- Listing containment/intersection from P05 rather than complete instruction/data scans.
- Immutable relocation set/index; when relocation guidance is active, enumerate only eligible relocated starts where doing so preserves run-start and interior rules.
- Existing-table interval and bookmark indexes.
- Nearest referenced/symbol boundary through sorted indexes instead of rescanning all references and symbols after each proposed run.
- Reuse one-instruction decode results for target validation and later disassembly.

Do not change **pointer-target alignment** to match **table-start alignment**. The measured pointer alignment is one and table alignment is eight; they enforce different contracts.

**Why this helps:** full-vector/table scans are multiplied by aligned candidate and pointer-cell counts. Range union removes repeated start work, relocation guidance can reject earlier, and interval lookups avoid touching roughly 11,000 instructions for one containment decision.

**Validation:** [changed address scope](../services/analyzers/create_address_tables/tests/create_address_tables_tests.cppm:187), undefined replacement with adjacent bytes preserved, UTF-16 trimming, reference/symbol splitting, secondary index, fallthrough collision, shared-routine exception, relocation types, unaligned custom ranges, maximum address, all-target disassembly gate, and identical table/reference output.

### 8. Shared Decoding and Decompiler Work

#### P08 — Reuse immutable decoded instructions and exact body descriptions

**Size:** medium. **Confidence:** high that fresh decoding is duplicated; the attainable runtime fraction needs a benchmark.

**Source:** [AnalysisContext::decode](../services/analyzers/shared/src/analyzer_context.cppm:660), [Parameter ID p-code adapter](../services/analyzers/decompiler_parameter_id/src/decompiler_parameter_id.cppm:64), [Switch p-code adapter](../services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm:55), [native body decoding](../services/decompiler/src/decompiler_impl.cppm:2925), [native translation callbacks](../services/decompiler/src/decompiler_impl.cppm:1128), [existing runtime reuse](../services/decompiler/decompiler_service.cppm:78).

The legacy parameter/switch p-code adapters always call `context.decode()`. This does a fresh memory read and full Sleigh decode rather than returning a known listing instruction. Native preflight decodes bodies, then `ProviderTranslate::oneInstruction()` calls the provider again during flow recovery; length and assembly callbacks can also request the same address. The predecoded body map is not directly used as the provider callback cache.

**Smallest useful implementation:**

1. In legacy analyzer p-code adapters, use the context's exact instruction record when it is complete and belongs to the same bytes/SLA/context. Fall back to decoding only for missing or insufficient evidence.
2. Wrap the provider with a request-local decoded-instruction cache used by both preflight and translation callbacks.
3. Fill the legacy analyzers' `FunctionDescription.body_ranges` and `instruction_starts` from the actual function body rather than supplying only entry/end.
4. Reuse decoded records in AGF shape/proof/disassembly paths.

Explicit body descriptions avoid decoding holes, padding, or neighboring bytes between a function's minimum and maximum addresses. They also strengthen exact-candidate ownership. Before adopting them, compare switch/parameter output on shared and fragmented bodies: the existing contiguous adapter might be accidentally relying on extra bytes for recovery.

The runtime's `ContractPcodeProvider` already reuses analyzed p-code when it exists. Optimize the legacy path where that behavior is missing; do not assume all runtime tasks always invoke Sleigh for each record.

**Cache layers:**

| Layer | Safe reusable content | Key and invalidation | Main benefit |
|---|---|---|---|
| Request-local | Complete immutable decode result | Address/space within the fixed provider request, with its context identity | Eliminates preflight/translation duplication |
| Analysis-context | Decoded instructions and failed shape decoding | Image identity/bytes, address/space, loaded SLA digest, processor context, relevant options | Shared benefit across AGF and analyzer decompiles |
| Cross-request, bounded | Immutable decode blocks | Same inputs plus provider schema/normalization version | Warm interactive/background reuse |
| Full decompilation | Structured output, not native pointers | See P11; includes semantic providers and output mode | Avoids an entire compatible repeat task |

A context-level `decode()` replacement must preserve execute-permission checks; returning a cached record cannot bypass changed options. Test-injected instructions require an explicit distinction between synthetic provider evidence and canonical binary decoding. Do not cache mutable native `Funcdata`, datatype pointers, parser contexts, or architecture-owned objects across request lifetimes.

**Why this helps:** 2.833 seconds, approximately 79% of recorded native decompile duration, was in body decoding. It is the first decompiler stage to optimize. The absolute main-trace native pipeline budget is 3.594 seconds; decoding savings and reductions in call count overlap.

**Validation:** body gaps/shared tails, changed bytes at the same address, changed SLA content at the same path, processor mode/context changes, injected-record tests, exact p-code equality, raw-instruction provenance, malformed provider rejection, and maximum-address bounds.

#### P09 — Filter switch candidates before decompilation

**Size:** small. **Confidence:** high for a gate equivalent to the current native recovery path.

**Source:** [event candidate gathering](../services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm:194), [decompile-before-branch-filter ordering](../services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm:237), [indirect-branch check](../services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm:247).

The implementation already deduplicates changed function entries. Its remaining broad pass decompiled **350 functions**, yielding **346 no-switch results**, three failures, and one recovered switch. It does not check for a possible indirect branch before calling the frontend.

For a function with complete instruction evidence, inspect its recorded flow/p-code and reject candidates that cannot satisfy the later indirect-branch recovery gate. Use the same semantic branch classification as the implementation, including raw BRANCHIND evidence where appropriate. Keep an unknown/incomplete candidate in the decompile set.

Do not reject based on mnemonic text or a minimum function size. Future call-fixup/injection support can create computed control flow that is not visible in a simplistic assembly check; version the eligibility predicate and include those inputs. The original Java `findLocations()` filters computed jumps and applicable call-fixups before parallel decompilation; this was verified in the original source.

**Why this helps:** native calls for functions that cannot produce switch targets become a cheap instruction-summary lookup. Potential savings approach the rejected candidates' contribution to the **1.857-second enclosing budget**, but the count and cost of functions with real indirect branches have not been measured. One recovered switch does not imply exactly one remaining candidate.

**Alternative:** memoize a no-switch result by body/flow/context version. This helps later waves but does not remove the initial 350-function pass. Use both only after measuring the prefilter.

**Validation:** direct-only functions, jump tables, unresolved computed branches, fragmented/incomplete bodies, injection/fixup candidates, a new indirect branch after a prior skip, existing unsupported-function isolation, and identical recovered target sets.

#### P10 — Parameter ID summaries, selective retry, and dependency-aware batching

**Size:** medium; parallel dependency batching is larger. **Confidence:** mixed; required decode work is observed, construction/rendering overhead is unmeasured.

**Source:** [existing eligibility and completion gates](../services/analyzers/decompiler_parameter_id/src/decompiler_parameter_id.cppm:181), [per-function frontend construction](../services/analyzers/decompiler_parameter_id/src/decompiler_parameter_id.cppm:269), [callee prototype provider](../services/analyzers/decompiler_parameter_id/src/decompiler_parameter_id.cppm:77), [atomic signature/completion mutation](../services/analyzers/shared/src/analyzer_context.cppm:1546), [FunctionDescription modes](../services/decompiler/src/decompiler.cppm:600).

The main pass is productive: **341 attempts**, **338 committed signatures**, and **67 parameters with recovered storage**. The current implementation already excludes external/thunk/stronger-source/completed/attempted functions. A generic processed-function set would add little and could prevent valid retries after signature changes.

Options:

1. **Apply P08 first.** It accelerates the existing full-quality pass and retains its semantics.
2. **Add an explicit parameter-analysis output mode.** Return structured prototype and input measurements without building unnecessary C/assembly/control-flow strings. Replace the current nonempty-C-source success gate with an explicit native completion result. Preserve native analysis actions needed for prototype recovery. The original Java parameter command disables C output and has specialized parameter settings; copying its entire mode is a separate parity change, not required for a rendering-only optimization.
3. **Select candidates from function/signature dependency changes**, with a full-scan fallback for initialization. Track body, calling convention, parameter/return source, no-return/fixup, and callee prototype versions. Boolean attempted/completed flags alone are too coarse for a future reusable result.
4. **Reuse immutable architecture configuration and providers** across a batch. Native Architecture/Funcdata reuse needs an audited reset protocol; measure construction separately before introducing pooling.
5. **Batch independent functions by call-graph component.** Analyze callees before dependent callers. Within an independent layer, compute against one immutable snapshot and merge signature proposals deterministically. Process recursive components with a bounded fixed-point policy preserving current source precedence.

Parallelizing the current loop directly can change the prototype evidence a later function sees: signatures are committed between calls today. Shared context mutation would also race. A snapshot/proposal/merge boundary is required. A02 explains why even separate frontend instances currently share a serialized decoder resource.

**Why this helps:** decode reuse removes repeated byte translation; output modes save allocation/render work; dependency batching can reduce necessary serial wall time. The trace's 198 ms total native action-pipeline cost does not support claims that action optimization alone will save multiple seconds. Construction/rendering savings need their own spans.

**Validation:** existing source/storage preservation and empty-measurement tests, [completion reset after signature changes](../services/analyzers/decompiler_parameter_id/tests/decompiler_parameter_id_tests.cppm:105), return type/storage parity, callee-driven recovery, recursive calls, serial-versus-batched output equivalence, cancellation, and unsupported-function isolation.

#### P11 — Share compatible decompile work and cache deterministic failures

**Size:** medium. **Confidence:** high about duplicate requests; reuse-key completeness must be proven.

**Source:** [decompiler queue and completion](../services/decompiler/decompiler_service.cppm:544), [candidate decompile completion setup](../runtime/project/project_session.cppm:5981), [native scheduler's existing read-only work coalescing](../runtime/analysis/analysis_scheduler.cppm:171).

Repeated requests for the same function can join one in-flight computation or reuse completed structured results. The native scheduler already has bounded in-flight and completed-work reuse for explicitly pure, output-free analyzers; it does not automatically cache output-producing legacy decompilation.

A decompile key needs:

- Exact candidate/body identity and instruction bytes/ranges.
- Architecture, compiler/ABI, loaded decoder identity and provider normalization version.
- Relevant callee prototypes, flow overrides, no-return/fixups, type and symbol inputs.
- Requested output/provenance/parameter/signature mode.
- Algorithm/schema version.

A Parameter ID result and a Switch Analysis result are not automatically interchangeable: the former supplies prototype evidence and neutralizes weak root types; the latter has a different provider context. Share raw decoding first. Share final results only when all semantic inputs and modes match, or derive different outputs from an explicitly compatible immutable intermediate result.

The previous trace saw the same three functions fail flow recovery five times each. Cache **deterministic unsupported-input failures** for the exact input key; return their typed failure and diagnostics. Cancellation, queue saturation, temporary provider failures, or partially completed output must remain retryable.

The reported approximately 66 ms describes only failing flow-recovery spans. Avoiding a failed invocation can additionally avoid its preceding body decoding; some repeated native calls were approximately 44–46 ms. Obtain complete failed-call durations before estimating this saving.

Joining a task must not let a cancelled follower cancel other consumers. Keep per-caller telemetry and completion/publication contracts: a shared native result can still require publication currentness checks for each requester.

**Validation:** concurrent identical requests execute once, different body/provider/mode keys do not alias, follower cancellation, eviction, shutdown, deterministic versus transient errors, and unchanged failure status/diagnostics.

### 9. Hypothesis Graph Publication and Projection

#### P12 — Move pure graph preparation outside the global publication lock

**Size:** medium. **Confidence:** high about lock-induced interactive latency.

**Source:** [global publication lock and eligibility](../runtime/project/project_session.cppm:4048), [graph export](../runtime/project/project_session.cppm:4151), [late reused-result decision](../runtime/project/project_session.cppm:5425), [serialized publication entry](../runtime/project/project_session.cppm:404), [worker completion contract](../services/decompiler/decompiler_service.cppm:570).

The recursive project-wide graph-publication mutex is acquired before snapshot eligibility, graph construction, inference, event construction, and durable commit. Even a result eventually marked **reused** waits for unrelated graph publication. In the measured small-function traces, that wait was **162/293 ms** while native work took **2.7–3.0 ms**.

Candidate completion currently waits for a publication attempt, but retains valid native C with a graph-publication diagnostic when that attempt fails. Preserve this behavior while optimizing the path; a graph-specific failure must not suppress an otherwise usable all-functions source batch.

Refactor into explicit phases:

1. Capture a current immutable query and exact candidate/read-set evidence.
2. Compute immutable graph records and inference proposals outside the global lock.
3. Join duplicate preparation by an exact publication key.
4. Acquire the existing commit lane for currentness/idempotence checks and atomic publication.
5. If relevant inputs changed, recompute the affected phase or return the established conflict; do not publish stale support.

Initially retain a short global reconciliation lock if interactions require it. Per-candidate locks alone are insufficient: caller/callee graph association and shared support recipes can span candidates.

Add a fast reuse path for already published exact graph output. Its key must also cover support/eligibility and graph-pair inputs. A body ID alone is unsafe: [LateCalleeGraphPublicationCreatesTheExactAbiEndpoint](../runtime/project/tests/project_tests.cppm:7516) requires a later callee graph to create previously unavailable ABI associations. Relevant late graph arrivals, withdrawals, scope changes, and producer changes must invalidate reuse or enqueue explicit follow-up work.

**Why this helps:** pure preparation stops blocking unrelated completed reads; duplicate graph construction joins once. The short commit remains serialized for correctness. The goal is reduced lock hold/wait and tail latency, not pretending durable publication is free.

**Architectural alternative:** return an immutable native artifact promptly and queue publication in a project-owned durable task. This requires an explicit pending/publication-failed response state, source-map identity guarantees, lifetime/cancellation handling, and eventual visibility. The existing completion contract intentionally makes publication part of the task; silently detaching it would be a behavior regression.

**Validation:** same-candidate races, independent candidates, caller/callee arrival in both orders, stale expected revision, body support withdrawal, no duplicate recipes/events, close during preparation, committed-but-pending recovery, and source-map availability at response time.

#### P13 — Decode and validate immutable graph payloads once per epoch/batch

**Size:** medium; typed storage is larger. **Confidence:** high about repeated payload processing, unknown exact cost split.

**Source:** [HypothesisStore::add_hypothesis](../runtime/hypotheses/hypothesis_store.cppm:123), [owner DFG decoding](../runtime/hypotheses/hypothesis_store.cppm:224), [duplicate decision after typed validation](../runtime/hypotheses/hypothesis_store.cppm:590), [condition owner validation](../runtime/hypotheses/hypothesis_store.cppm:709), [preflight preview](../runtime/projections/software_model_projection.cppm:559).

For the interactive graph batch, 29 registry additions total **139.8 ms**. The method validates canonical identity and typed payloads, repeatedly decodes graph owners, and can rederive graph-dependent field/condition facts. This is necessary validation, but immutable owners are suitable for decoded-value reuse.

Options:

- A **batch validation context** keyed by full immutable owner identity/canonical content, containing parsed CFG/DFG/body values and adjacency/node indexes.
- A **bounded epoch-local typed payload cache** in the immutable registry snapshot.
- An **early identical-record path** after verifying supplied decoded identity agrees with canonical content and the stored immutable record. Preserve collision/corruption rejection; do not trust a supplied ID or stored-key string alone.
- Pass validated typed payloads between creation, preflight, and projection apply through an internal proof/value object bound to the exact source epoch and content. External event replay must still validate fully.

**Why this helps:** if many condition/field hypotheses use the same DFG, parse/index work can drop from approximately O(records × graph size) to O(graph size + record-specific validation). The source confirms repeated owner decoding; profiling must separate parse, graph validation, canonical hashing, index insertion, and telemetry costs before selecting a more invasive change.

Cache **structural validity** separately from **current support eligibility**. An immutable payload can remain structurally valid after its support is withdrawn, while a publication depending on that support becomes stale.

Keep aggregate spans and bounded logs. If TRACE export/field formatting materially contributes, make expensive diagnostic samples bounded per batch and construct them only when enabled. Compare TRACE and normal-log runs as a measurement experiment; removing observability is not the proposed functional optimization.

**Validation:** corrupt canonical key/ID, collisions, absent/wrong-scope owners, forged graph observations, cache invalidation across registry reset, replay without in-memory caches, proof withdrawal, and all existing graph/field identity contracts.

#### P14 — Stage only changed projection state and cache grounded eligibility

**Size:** medium for selective staging; large for persistent snapshots. **Confidence:** high about complete copies; magnitude needs instrumentation.

**Source:** [complete rollback copies](../runtime/projections/software_model_projection.cppm:167), [complete hypothesis clone](../runtime/hypotheses/hypothesis_store.cppm:94), [pinned snapshot copy](../runtime/projections/software_model_projection.cppm:316), [grounded support reconstruction](../runtime/hypotheses/hypothesis_store.cppm:2498), [uncached eligibility read](../runtime/hypotheses/hypothesis_store.cppm:3670).

`apply_batch()` copies instructions, functions, regions, symbols, references, types, applied-event IDs, and other metadata before applying any batch. It then clones the complete hypothesis registry and its indexes. A small graph/support batch pays costs proportional to accumulated project size even when most collections are untouched.

**Focused options:**

1. Detect an entirely already-applied batch before allocating rollback state, while preserving event sequence/idempotence checks.
2. Clone the hypothesis store lazily only when a supported hypothesis/support event actually changes it.
3. Capture backups only for collections the event types can mutate. Audit nested mutations, authority/migration effects, and derived indexes; an incomplete event-to-mutation table is unsafe.
4. Stage changes in a transaction-local overlay and publish only after every event succeeds. Keep the current all-or-nothing read-head semantics.

**Larger option:** immutable shared chunks or persistent maps for model collections and registry payloads. New epochs copy changed chunks/indices rather than complete payload strings. Readers retain prior epochs without holding the writer lane. This benefits projection commits and pinned analysis snapshots, especially as candidate graph counts grow.

Eligibility is also recomputed on repeated snapshot reads. The current algorithm already uses a grounded work queue; the opportunity is avoiding a fresh reconstruction of dependency maps for an unchanged support epoch. Cache a complete scope-aware eligibility summary on the immutable snapshot or at batch completion. Invalidate on support activation/withdrawal, new recipes/owners, producer-set replacement, and registry reset.

For a future incremental solver, retain reverse dependencies and support counts, but preserve **AND premises, OR alternatives, required-owner support, scope, and grounded-cycle semantics**. Simple positive reference counts can leave a circular proof erroneously supported after its external root disappears.

**Why this helps:** projection work moves from approximately O(total accumulated state) per small commit toward O(changed state), and repeated eligibility reads reuse one closure. It may remove a large part of the interactive 187 ms apply time and improve scaling; clone-versus-validation attribution is not yet measured.

**Validation:** rollback after failure late in a batch, immutable readers surviving a commit, replay/idempotent append ordering, alternate support withdrawal, circular proof rejection, scope isolation, late callee graph association, pinned revision consistency, and cache memory bounds. Existing [registry consistency](../runtime/tests/runtime_tests.cppm:2122) and [circular proof tests](../runtime/tests/runtime_tests.cppm:1822) are relevant.

### 10. Storage, RPC, Source Inventory, and Secondary Analyzers

#### P15 — Amortize compatible commits and reconsider checkpoint frequency

**Size:** small/medium, with a durability-contract review. **Confidence:** low priority for the current analysis budget.

**Source:** [commit sequence](../runtime/projections/projection_coordinator.cppm:133), [transactional SQLite persist](../runtime/storage/sqlite_projection_store.cppm:206), [PASSIVE checkpoint](../runtime/storage/sqlite_projection_store.cppm:742), [WAL connection setup](../runtime/storage/sqlite_connection.cppm:36).

The primary trace has 51 event commits, 49 containing one event. SQLite persistence already uses a transaction for each complete batch. Group compatible internal lifecycle/support events at a defined barrier when they do not need immediate independent visibility; preserve command idempotency, event ordering, notifications, expected revisions, and failure attribution.

The store's `flush()` executes `PRAGMA wal_checkpoint(PASSIVE)` after every batch. SQLite distinguishes WAL transaction commit from checkpointing and permits controlling checkpoint scheduling. Moving checkpoint work requires preserving the application's durability/read-head contract, checking the active synchronous setting, and bounding WAL growth; PASSIVE itself may leave work unfinished. See the primary [SQLite WAL documentation](https://www.sqlite.org/wal.html#how_wal_works) and [checkpoint pragma documentation](https://www.sqlite.org/pragma.html#pragma_wal_checkpoint).

Possible policies are an explicit batch barrier, a WAL-size threshold, or a project-owned maintenance task with a separate connection and a final shutdown policy. Do not remove checkpointing, lower durability settings, or let a checkpoint failure silently advance visibility without deliberately changing and testing the contract.

**Why this helps:** fewer transaction/checkpoint boundaries can reduce repeated fixed overhead. The actual main-trace storage persist/flush service totals are approximately **415 ms/236 ms**, and the complete event-commit total is approximately **763 ms**. These are not additive. Storage alone cannot explain or eliminate 27.935 seconds.

**Validation:** crash/reopen replay, persist/checkpoint/apply failure ordering, committed-but-pending retries, long-lived readers, bounded WAL growth, shutdown, disk-full behavior, and notification ordering. Existing [durability tests](../runtime/tests/hypothesis_durability_tests.cppm) must remain authoritative.

#### P16 — Isolate ingress wait and allow cheap status reads during expensive RPC work

**Size:** small instrumentation; medium/large scheduling. **Confidence:** high that serialization exists, moderate that it explains the particular unmeasured delay.

**Source:** [serial stdio loop](../runtime/rpc/server.cppm:41), [server span starts after parsing](../runtime/rpc/server.cppm:184), [request/state locks](../runtime/rpc/backend_service.cppm:586), [frontend direct send](../../re-vscode/extension/src/backendClient.ts:392), [source-status poll](../../re-vscode/extension/src/generatedSource.ts:859).

The stdio loop reads a frame, parses it, calls `process()` synchronously, writes the result, and only then reads the next frame. A request can wait behind earlier work **before its rpc.server span starts**. Backend dispatch additionally holds a request mutex across a method. The frontend sends through `connection.sendRequest`; there is no explicit serial queue in this inspected request path.

This is a concrete alternative to attributing the 2.045-second status outlier entirely to the Extension Host. The trace alone cannot split pipe/ingress wait, previous RPC work, response writing, and frontend scheduling.

First measure receipt/dispatch/write boundaries and correlate adjacent long RPCs. Then consider:

- A framed reader that enqueues requests while bounded workers process eligible reads.
- A cheap status lane backed by immutable/atomic progress snapshots.
- Releasing broad request/state locks around long immutable computation, with narrow publication locking afterward.
- Notifications for generation progress and frontend deduplication of in-flight status work; retain a bounded reconciliation poll if required.

Writes still require deterministic ordering and the existing write/source-change notifications. Reads need explicit captured revisions. Do not merely launch one thread per request: that can increase contention, violate lifecycle ordering, and exhaust resources. HTTP and stdio must retain the same method contract.

**Why this helps:** short status/search reads stop inheriting an unrelated decompile or publication duration. It improves perceived responsiveness and tail latency; it does not automatically shorten CPU analysis.

**Validation:** a cheap status read during a blocked long read, concurrent mutation/read consistency, ordered writes, fragmented frames, output serialization, cancellation/shutdown, discovery HTTP behavior, and telemetry context propagation. Update [RPC API/transport documentation](../runtime/rpc/API.md) and frontend contracts if public behavior changes. Global Search had no dedicated timed trace in the baseline, so its acceleration remains a hypothesis until measured.

#### P17 — Reconcile source files by semantic content and reuse inventory

**Size:** small/medium. **Confidence:** source-confirmed redundant filesystem work; low primary-analysis priority.

**Source:** [type files rewritten on publication](../runtime/rpc/service/source/tree.cppm:145), [function filesystem reconciliation](../runtime/rpc/service/source/tree.cppm:225), [manifest existence checks](../runtime/rpc/service/source/generated_source_repository.cppm:67), [file replacement/readonly work](../runtime/rpc/service/source/generated_source_repository.cppm:206).

The inspected source-tree call cost 175.6 ms despite reusing all 351 function files. The publisher still reconciles directories, writes type files, may recreate globals when the broad manifest is stale, and serializes the full inventory.

Cache the last published inventory against relevant function/type/global content generations rather than every unrelated project revision. Retain a content digest for each generated file and skip identical replacement. Use filesystem change detection or explicit revalidation to notice deleted/corrupt files; cached materialization flags cannot become permanent assertions.

Keep atomic replacement, readonly attributes, stale-file cleanup, user-owned directory exclusions, and the single-missing-artifact recovery contract. Batch directory work and avoid repeated path construction/existence checks when one validated manifest already supplies the answer.

**Why this helps:** a warm tree read can become mostly in-memory DTO assembly, and unchanged type/global files avoid Windows filesystem operations. The measured approximately 0.17-second budget limits the immediate whole-analysis gain.

**Validation:** deleted source/header, stale manifest, renamed function with stable paths, unchanged types, changed global declarations, readonly failures, interrupted replacement, user-owned files, and partial generation/error states.

#### P18 — Apply dirty summaries to secondary passes and avoid duplicate seed traversal

**Size:** small/medium per analyzer. **Confidence:** lower priority than the top three.

**Source:** [entry-point flow calls](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm:33), [flow traversal](../services/analyzers/shared/src/analyzer_context.cppm:701), [Constant Propagation](../services/analyzers/constant_propagation/src/constant_propagation.cppm:335), [Function ID database cache](../services/analyzers/function_id/src/function_id.cppm:278), [scheduler telemetry byte traversal](../services/analyzers/shared/src/analyzer_manager.cppm:556).

- **Entry points:** 281 flow attempts yielded newly decoded instructions for 124 seeds. Measure unique versus repeated flow visits; share traversal summaries for an unchanged listing/flow version. A defined seed does not prove its complete flow has already been explored, so skipping every defined seed is unsafe. P05 also reduces the repeated linear cost of inserting 4,346 references.
- **Constant propagation:** 20 calls, 18 without state changes, approximately 516 ms. Keep per-function summaries keyed by CFG/p-code, symbol/address evidence, flow semantics, and relevant callee facts; recompute dirty functions and dependents. Avoid using only instruction count as a version.
- **Reference/x86/subroutine/shared-return passes:** route source/target searches through P05 and use changed sources/owners when their contracts allow it. Preserve references produced by another analyzer and source-priority rules.
- **Function ID:** database parsing is already cached: one cold approximately 298 ms load and seven cache hits. Cache hashes/matches by actual instruction body and hash-provider metadata. Optional early database loading may overlap useful work but cannot eliminate parsing CPU. Do not promise an eightfold database-load improvement from a cache that already exists.
- **Telemetry bookkeeping:** maintain an exact instruction-byte aggregate at canonical insert/reset boundaries instead of scanning every instruction before all 347 dispatches. Store immutable analyzer descriptors and trigger indexes; deduplicate queued addresses with bounded sets or sorted batches instead of repeated linear finds. Keep the same deterministic priorities, event-limit accounting, and mutation summaries.

These shared changes can matter more as binaries grow, but the current trace does not isolate their individual overhead. Instrument before undertaking a broad scheduler rewrite.

### 11. Architectural Options for Larger Gains

#### A01 — Migrate the hot compatibility analyzers onto versioned partitions and typed deltas

**Size:** large, staged per analyzer. **Potential:** remove repeated whole-project fixed-point work and make future reuse reliable.

**Existing foundation:** [AnalysisScheduler](../runtime/analysis/analysis_scheduler.cppm:57), [typed analyzer contracts](../core/contracts/analyzer.cppm), [read-set currentness](../runtime/analysis/read_set_currentness.cppm), [coordinator snapshot capture](../runtime/project/analysis/analysis_coordinator.cppm:263), [legacy adapter ownership](../runtime/project/analysis/README.md).

The project already has immutable revision-stamped snapshots, typed read sets, producer publication sets, a bounded work cache, in-flight coalescing, and native delta waves. These facilities are not yet a reusable incremental execution engine for the mutating compatibility analyzers. Extend them rather than building an unrelated scheduler.

Migrate one hot analyzer at a time:

1. Define its true reads: exact code addresses or complete ranges, relevant references, function ownership, decoder/configuration, and external model files.
2. Define outputs as typed proposals/deltas with stable producer identity.
3. Give each input partition a semantic generation/content token; unrelated lifecycle events must not invalidate every task.
4. Record dependencies between results and consumed partitions, including negative reads that proved absence.
5. Reevaluate only invalidated results and downstream consumers.
6. Publish through the existing serialized currentness/commit path.

For scalar references, partition by changed instructions and target ownership. For no-return, partition by function CFG and incoming-call evidence. For AGF, partition by undefined intervals, shape-frequency generation, and context.

**Why this helps:** repeated scan complexity can approach initial work plus changed partitions rather than number of waves times total model size. Native snapshots provide safe parallel read computation and precise stale-result rejection.

**Required contracts:** a partial delta cannot retire a previously completed whole-producer set. Distinguish complete replacement, monotonic additive output, and dirty-partition replacement. The current read-only work cache accepts output-free results only; do not mark a mutating analyzer reusable to bypass it. Output caching needs proposal replay, currentness, idempotency, cancellation, and bounded retention.

Whole-collection token computation is itself O(collection size) and can hit current bounded-query limits. Prefer exact rows/ranges and cached partition generations where justified, while preserving complete-membership evidence for absence/retirement decisions.

**Tradeoffs:** new dependency state and schema/version maintenance; missed negative-read invalidation can silently lose facts. Keep a full-profile oracle and compare after every migration. Include PDB, FID, pattern/configuration, SLA, and no-return catalogue identities when consumed; current documentation notes that some external analyzer inputs are not yet captured.

#### A02 — Separate immutable SLA data from mutable decoder lanes

**Size:** medium for a bounded independent-translator pool; large for immutable/mutable separation.

**Source:** [shared runtime cache](../services/sleigh/sleigh_runtime_adapter.cppm:845), [shared translator ownership and mutex](../services/sleigh/sleigh_runtime_adapter.cppm:770), [entire decode under one mutex](../services/sleigh/sleigh_runtime_adapter.cppm:905), [service-level decoder lock](../services/sleigh/sleigh_service.cppm:65).

This is an additional source-level finding beyond the span ranking: decoder instances for the same normalized SLA path/content use **one SharedSleighRuntime translator**. Every full decode locks its mutex while rebinding image/context, printing assembly, generating p-code, and materializing operand/hash metadata. Multiple Decoder objects do not imply independent native translation lanes.

Therefore, directly parallelizing the parameter/switch loops can leave the dominant decode stage serialized. There is no evidence that mutex wait caused the current serial legacy duration; the issue is a limit on proposed parallel speedup and a possible existing background contention source.

Options:

1. **Cache first (P08).** Reduce the number of calls and lock acquisitions without changing translator ownership.
2. **Lightweight shape decode.** Add a provider operation returning only mnemonic/length needed by AGF, avoiding p-code capture, operand classification, and hash metadata. The underlying adapter already separates `printAssembly` and `oneInstruction`. Verify that omitted decoding stages do not change error acceptance or processor context; selected candidates still receive full decode/proof. This can reduce work for thousands of rejected starts.
3. **Bounded independent translator pool.** Give each lane its own mutable image/context/parser/translator state. Initially loading separate SLA translators is simpler but multiplies startup cost and memory. Lease a lane for a batch rather than constructing one per function. Keep register queries and decode output bound to the correct immutable specification. Route service calls through those leases as well: retaining the current single SleighService decode mutex around the entire pooled call would still serialize one service's consumers.
4. **Separate parsed immutable SLA tables from mutable parse context.** Share only data verified immutable, and give each worker independent parser caches/rebinding state. This offers lower retained memory but requires a detailed ownership audit of the port.
5. **Decode a wave into immutable blocks once, then run native actions in parallel** over those records. This avoids repeated cross-worker decoder contention, though missing/callee/fallback addresses still need a controlled lane.

**Why this helps:** after workload reduction, true independent lanes can accelerate remaining translation CPU. An upper-bound model is `T = serial work + decode work / effective lanes + queue/setup/merge overhead`; effective lanes may be one under the current shared mutex.

**Risks:** native pointer lifetime, parser-state rebinding, address-space identity, retained SLA memory, and prior optimized-build heap-corruption sensitivity. Never remove the mutex from a shared mutable translator. Keep per-request Architecture/Funcdata ownership; native rendering counters are already thread-local and registry initialization already uses call_once, so those completed fixes should not be proposed again.

**Validation:** serial-versus-parallel decode/p-code equality across addresses/contexts, repeated SLA load/unload, same-path replaced-content identity, concurrent register/decode queries, optimized-build repeated execution, cancellation/shutdown, and retained-memory scaling at one/two/four lanes.

#### A03 — Store typed immutable graph objects and publish changed projection chunks

**Size:** large. **Potential:** address projection/publication scaling rather than only this fixture.

**Source:** [hypothesis payload identities](../core/domain/hypothesis.cppm:307), [graph payload construction](../core/domain/high_pcode_graph.cppm), [registry clone](../runtime/hypotheses/hypothesis_store.cppm:94), [projection staging](../runtime/projections/software_model_projection.cppm:162).

Store immutable body/CFG/DFG/condition payloads as interned typed objects addressed by verified canonical content identity. Events retain stable identities and references; read models share decoded graph objects across epochs. Serialize at durable/API boundaries and validate once when ingesting each exact immutable object.

Combine this with persistent/chunked model state and a transaction-local delta:

- Proposed records retain exact owner and scope references.
- Commit validates changed dependency closure against the current snapshot.
- Publish one new complete snapshot root.
- Readers retain old immutable chunks.
- Support activation/withdrawal updates the relevant dependency region.

**Why this helps:** repeated string copying, parsing, adjacency construction, and full registry clone work become shared immutable storage plus changed index updates. Benefits should grow with graph volume; they are not a prediction that this alone makes the initial analysis subsecond.

**Costs:** schema/migration design, memory eviction, recovery validation, content verification, graph-object reachability, and preserving deterministic event replay. A digest alone must never bypass canonical-content/collision checks. Implement P13/P14 measurements and local caches first to establish the need.

#### A04 — Analyze in dependency waves and materialize useful source progressively

**Size:** large. **Potential:** reduce serial compute and time to usable source independently.

**Existing boundaries:** [coordinator](../runtime/project/analysis/analysis_coordinator.cppm), [worker pool](../runtime/workers/worker_pool.cppm), [decompiler completion](../services/decompiler/decompiler_service.cppm:570), [source-tree publication](../runtime/rpc/service/source/tree.cppm:194).

Separate analysis into explicit stabilization waves: initial listing/entry evidence, function discovery and ownership, reference/no-return stabilization, parameter/switch refinement, graph/type inference, and materialization. Within a wave, run independent read-only computations on one immutable epoch; collect proposals, merge deterministically, validate dependencies, and start the next dirty wave.

This is not a blanket parallel run of 34 analyzers. Priorities and prerequisites encode semantic ordering, while several current analyzers mutate shared context. Build a dependency DAG including reads/writes, shared-tail ownership, prototype propagation, and producer completeness.

For frontend readiness, publish already valid function/type artifacts progressively. Report distinct states for discoverable, generated, and fully analyzed functions. Prioritize an explicitly requested function over unrelated background generation. Preserve exact candidate/source-map identity and schedule updates when later inference changes output.

**Why this helps:** independent CPU work overlaps after A02/P08 remove decoder serialization; useful files can appear before the complete fixed point. Early usability alone does not reduce total analysis CPU or satisfy a claim that analysis is complete. Track both time to first useful source and time to the complete supported result set.

**Risks:** nondeterministic proposal conflicts, oscillating analysis, partial results incorrectly replacing complete producer sets, worker starvation/deadlock when a worker waits for tasks on its own saturated pool, and publication lifetime races. Use bounded queues, structured ownership, stable merge ordering, and explicit quiescence/budget/error states.

### 12. Prioritized Implementation Roadmap

| Order | Work package | Scope | Reason to do it now | Acceptance signal |
|---:|---|---|---|---|
| 0 | P00 span scope and stage counters | Small | Prevents optimizing the wrong storage stage | Non-overlapping stage timings and unchanged outcomes |
| 1 | P01/P02 local scalar lookups; P05 incoming-reference index | Small/medium | Removes proven nested full scans with limited scheduling changes | Same references/no-return facts; fewer inspected records |
| 2 | P04 gap skipping, known-shape reuse, bounded shape cache | Small/medium | Targets the largest 6.704-second analyzer | Same discoveries; sharply fewer decoded candidate addresses |
| 3 | P08 legacy decode reuse and request-local memoization | Medium | Targets 2.833 seconds of native decode and shared AGF work | Identical raw p-code; lower actual decoder-call count |
| 4 | P09 conservative switch prefilter | Small | Avoids unproductive native calls in the first pass | Same switch targets; attempts track plausible computed-flow functions |
| 5 | P03 scalar dirty scope and P06 evidence dependencies | Medium | Removes repeated complete passes | Incremental result equals full oracle after every change |
| 6 | P07 address-table indexed cold scan | Medium | One useful stage still takes approximately 2.365 seconds | Same tables/index bytes; fewer overlap/relocation inspections |
| 7 | P12/P13 graph publication and validation | Medium | Explains measured interactive lock/CPU latency | Lower p95/p99 publication wait and equivalent support closure |
| 8 | P14 selective projection staging and eligibility cache | Medium/large | Prevents small commits scaling with entire graph history | Stable commit time as unaffected state grows |
| 9 | P10/P11 compatible summaries/result reuse; P16 responsive RPC lanes | Medium/large | Reduces required decompile work and UI tail latency | Fewer duplicate tasks; status remains responsive during long work |
| 10 | A01/A02 targeted architectural migration | Large | Enables further gains after cheap repetition is removed | Dirty-partition work and useful multicore scaling |
| 11 | A03/A04 persistent graphs and dependency waves | Large | Supports much larger binaries and progressive usability | Bounded memory, deterministic replay, reduced complete-analysis wall time |
| Later | P15/P17/P18 low-budget paths | Per-module | Useful after dominant costs fall or scaling evidence changes | Improvement exceeds setup/maintenance cost |

P05 benefits P07/P18 earlier even if those analyzers are not being changed directly. P08 and A02 are alternatives at first: use decoding caches before committing to translator-pool complexity. Architectural work should not postpone the small switch and lookup fixes.

#### 12.1. Illustrative budgets, not forecasts

For planning only, if the first three analyzer durations were halved while all other work stayed constant, the run would be approximately **19.486 seconds**. If they were reduced to one quarter, it would be approximately **15.262 seconds**. These are arithmetic scenarios using the observed non-overlapping budget, not promised speedups.

Reaching a substantially lower time requires reducing the cold table/disassembly stages and necessary decompile work too. Savings from P08, P09, P10, and P11 cannot be summed independently because they affect the same native calls. Repeated complete runs and larger fixtures are needed to find the next dominant cost.

### 13. Approaches That Need Stronger Evidence or Would Change Quality

- **Disable AGF/scalar/no-return/parameter analysis:** reduces work by dropping functionality; does not meet the complete binary-lifting objective.
- **Cap fallthrough walks or proofs aggressively:** can lose no-return/function evidence. The existing long-chain regression was added specifically to prevent arbitrary truncation.
- **Mark all no-op analyzers permanently complete:** later data/ownership/prototype changes can make them productive.
- **Parallelize the mutable legacy context directly:** risks data races, different fixed points, and pointer lifetime failures.
- **Remove decoder/publication locks:** current state sharing and commit invariants require them until ownership is redesigned.
- **Reuse by function address or function count only:** bodies, contexts, support, callees, types, and decoder contents can change without changing those values.
- **Trust cached canonical IDs without content validation:** breaks corruption/collision protection.
- **Remove SQLite flush or weaken synchronous durability as a quick fix:** changes recovery guarantees and targets a comparatively small measured budget.
- **Optimize Embedded Media first:** its observed approximately 4.4 ms offers negligible current benefit.
- **Treat passing functional tests as a performance guarantee:** they do not assert scan counts, queue delay, or complete-analysis timing.
- **Claim subsecond analysis now:** the single trace and source inspection do not support that prediction. Establish work-count reductions, then measure wall time.

### 14. Future Verification and Benchmark Design

The commands below are an implementation validation plan, **not commands run in this research task**.

#### 14.1. Correctness matrix

| Change | Existing test area | New cases required |
|---|---|---|
| Scalar/index work | [scalar tests](../services/analyzers/scalar_operand_references/tests/scalar_operand_references_tests.cppm), [shared context tests](../services/analyzers/shared/tests/function_body_tests.cppm) | Indexed-versus-linear oracle after every mutation; incremental batches versus full run |
| AGF | [AGF tests](../services/analyzers/aggressive_instruction_finder/tests/aggressive_instruction_finder_tests.cppm) | Newly frequent shape, residual cursor invalidation, changed occupancy/context |
| No-return | [no-return tests](../services/analyzers/non_returning_functions/tests/non_returning_functions_tests.cppm) | New caller repair, shared suffix invalidation, recursive grounding, dirty CFG |
| Address tables | [table tests](../services/analyzers/create_address_tables/tests/create_address_tables_tests.cppm) | Overlapping scan ranges, aligned iteration boundaries, cache/index updates during disassembly |
| Decode reuse/output modes | [provider contracts](../services/decompiler/tests/provider_contract_tests.cppm), [provenance tests](../services/decompiler/tests/provenance_mapping_tests.cppm), [Sleigh configuration tests](../services/sleigh/tests/decoder_configuration_tests.cppm) | Same address/different bytes/SLA/context; candidate gaps; complete raw p-code equality |
| Parameter/switch | [parameter tests](../services/analyzers/decompiler_parameter_id/tests/decompiler_parameter_id_tests.cppm), [switch tests](../services/analyzers/decompiler_switch_analysis/tests/decompiler_switch_analysis_tests.cppm) | Conservative prefilter, dependent prototype changes, compatible versus incompatible reuse |
| Projection/publication | [runtime hypothesis tests](../runtime/tests/runtime_tests.cppm), [project tests](../runtime/project/tests/project_tests.cppm), [durability tests](../runtime/tests/hypothesis_durability_tests.cppm) | Late callee graph, withdrawal, scope/cycles, failed batch rollback, retained immutable reader |
| RPC/source | [RPC tests](../runtime/rpc/tests/rpc_tests.cppm), [backend integration](../runtime/rpc/tests/backend_service_integration_tests.cppm), [frontend client tests](../../re-vscode/extension/tests/backendClient.test.ts) | Cheap status under long work, write ordering, file deletion/stale manifest, cancellation/shutdown |

Use module wrappers for the affected analyzer, for example `services/analyzers/scalar_operand_references/build.bat --test`, and `build.bat shared_function_body --test` for shared mutation/index contracts. Use `build.bat analyzer_global_integration --test` at the first scheduler/invalidation milestone; the [global integration test](../services/analyzers/tests/analyzer_global_integration_tests.cppm) compares the real pipeline.

For native decoding or runtime/RPC changes, use the relevant `build.bat sleigh --test`, `build.bat decompiler --test`, or `build.bat rpc --test` mode, adding a supported `--gtest_filter` for the focused scenario. Inspect the registered tests before selecting exact filters. Reserve `build.bat all --test` for the final broad verification of an authorized implementation, not each small iteration.

Run optimized configurations throughout. If translator ownership, pooling, or concurrent native work changes, add repeated focused optimized runs and supported memory diagnostics for the earlier heap-corruption risk. Do not treat a Debug-only pass as sufficient.

Compare semantic outputs, not only counts: exact function-body candidates, bytes/provenance, references/access/source priority, no-return/flow overrides, parameter types/storage, switch targets, supported graph/field recipes, replayed state, and generated artifacts. A golden report mismatch requires investigation before deliberately updating a baseline.

#### 14.2. Performance experiment

1. Preserve the exact executable fixture, build configuration, code revision, analyzer options, logging profile, and decoder identities.
2. Distinguish cold process/new project, warm process/new project, unchanged rerun, and small incremental edit. Clear only task-owned project/telemetry artifacts when required; label cache state explicitly.
3. For each accepted change, collect at least three comparable runs and report median/range; use more samples for noisy tail-latency comparisons.
4. Measure full analysis, source generation, time to first useful source, and time to complete supported output separately. The prior source-tree trace was a warm inventory read, not the full preceding generation pass.
5. Record actual work: instructions/operands scanned, unique decoder addresses/calls, occupied bytes skipped, shape/proof cache hits, no-return chain visits, incoming references inspected, table ranges/cells, switch candidates, payload decode count, copied projection bytes, lock hold/wait, and RPC queue delay.
6. Compare TRACE with the normal logging profile in a controlled pair to quantify telemetry overhead. Retain comparable trace collection and feature instrumentation; do not use logging removal as the only reported improvement.
7. Use the existing optional VTune wrapper on a sufficiently long focused fixture if stage times still fail to identify CPU work, for example `build.bat analyzer --test --profile --gtest_filter=PATTERN` after selecting an actual case. Treat sampled CPU time, span wall time, lock wait, and cumulative child durations as different measurements.
8. Run synthetic scaling cases with larger instruction/reference/function counts and controlled sparse deltas. An optimization that helps this 350-function fixture can still regress large overlapping bodies or increase memory without bounds.

Acceptance requires both identical supported behavior and lower comparable wall/work cost. Report regressions in other stages, cache memory, stale retries, and tail latency rather than only the best run.

## Problems and Resolutions

- A requested scalar-specific port document was absent; the shared port documentation and original ScalarOperandAnalyzer.java are the available behavior references. This was a documentation lookup issue, not a source failure (command duration approximately 0.21 seconds).
- Two guessed application-entry paths were absent. Repository file discovery resolved the entry to runtime/rpc/main.cpp; the actual serial transport behavior is directly visible in Server::run (lookup command durations approximately 0.23 and 0.51 seconds).
- Additional discovery commands used absent legacy paths (features/sleigh, runtime/storage/tests, and core/contracts/analysis.cppm) or literal shell wildcards that rg does not expand. File inventories and directory searches with explicit glob filters resolved these lookups. Individual affected commands took approximately 0.18–0.33 seconds; these were tooling/path-assumption issues, not compiler or runtime failures. Searches with no matches also returned exit code 1.
- Some combined source-read outputs exceeded the runner output budget. Important sections were re-read with bounded line ranges; no builds or tests were retried.
- The baseline report's nested stage names initially suggested much larger SQLite flush work. Inspection of RAII span lifetime and the actual storage service spans resolved that interpretation. The new recommendations prioritize projection validation/copying and publication locking accordingly.

## Validation

- Read the complete preceding report and inspected the source boundaries referenced by the proposals. Compared selected scalar, aggressive-finder, no-return, parameter, and switch behavior with original Ghidra Java sources through GHIDRA_SOURCE_DIR.
- Ran scripts/show_project_paths.bat once to resolve the paired repositories and inspected both repositories' agent rules, including runtime/rpc/AGENTS.md.
- Compared the inspected implementation against the measured executable revision using a scoped Git diff and a changed-file listing. Only the preceding task report differs between 5b082c5a776e and 0e3e22302f7c.
- Markdown link/file/line-bound validation: two passes, approximately 0.6 seconds each; all 132 local links resolve. Reviewed the 19 P-series proposals and four architectural options for evidence, invalidation, outcome preservation, and overlap between savings.
- Reviewed arithmetic using the non-overlapping enclosing analyzer budget. Corrected the secondary analyzer call count to 237; child-span durations are not added to enclosing durations.
- Final worktree review: only this new Markdown report is present as an untracked change; no implementation, configuration, or frontend file was changed. Inspected the new report directly because ordinary Git diff does not include an untracked file.
- Build commands: zero. Test commands: zero. Formatting/static-analysis commands: zero. Fresh frontend launches/RPC calls/trace deletion: zero. The current task requests proposal research using the existing report; implementation validation and renewed performance runs are deferred until a code change is authorized.
- Consulted only SQLite's primary documentation for the distinction between WAL commit, checkpoint scheduling, and durability; those claims have inline source links.

## Performance and Process Reflection

- Wall-clock research/report duration: **26 minutes 1 seconds**, from 17:33:33 to 17:59:34 UTC; the final link/status command adds less than one second.
- Phase estimates from recorded milestones: approximately **11 minutes 15 seconds** investigating source and original behavior, **10 minutes 30 seconds** drafting/editing, and **4 minutes 16 seconds** reviewing source references, correctness assumptions, arithmetic, and documentation checks. Source editing/building/testing time: zero.
- Approximately **53 shell invocations** performed document/source reads, searches, Git inspection, and link validation. This count is based on the tool-call record; commands often grouped several independent reads. Purpose-built file searches and batched independent reads kept command runtime short.
- Link validation ran twice. Git revision comparisons ran twice with complementary scope/file-list output. No expensive validation command was repeated. Individual source commands generally took 0.1–0.6 seconds; the documentation browse took approximately 3.2 seconds. Cumulative tool runtime/wait is estimated under 20 seconds from returned command durations; no sleeps, service polling, or long-running processes were used.
- Setup/retry loss is estimated at **1–2 minutes** for guessed paths, literal wildcard mistakes, and truncated read output. Failed/no-match discovery commands were retained above. No functional code failure was encountered.
- No subagents, extra worktrees, merges, rebases, blocked files, or shared-worktree conflicts occurred.
- A similar investigation would be faster with one initial source inventory, smaller bounded output batches, cached line-numbered source excerpts, and a compact source-to-span index. The existing trace avoided another startup and analysis wait; actual speedups remain deliberately unclaimed until implementation measurements exist.

## Final Outcome

Completed the requested research report: **19 concrete optimization proposals and four architectural options**, each grounded in source/evidence, with speedup mechanisms, alternatives, correctness/invalidation constraints, risks, a prioritized implementation sequence, and future validation/benchmark criteria.

The highest-priority analysis work is shared address/reference indexing, aggressive-finder residual/shape reuse, reuse of decoded instruction evidence, conservative switch candidate filtering, and incremental scalar/no-return dependencies. The report also addresses parameter recovery, graph publication, payload validation, projection copying/eligibility, storage, RPC ingress, source reconciliation, and secondary analyzer overhead.

Two attribution/design findings materially refine the previous conclusions: stage span lifetimes overstate isolated SQLite work, and same-SLA decoders share a serialized mutable translator. No optimization was implemented, no new speedup was measured, and no functional-test success is claimed by this documentation-only task.
