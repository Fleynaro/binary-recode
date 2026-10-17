# Analyzer-to-Ghidra Correctness Retrospective

## Task Statement

Prepare a detailed Markdown retrospective describing the analyzer-correctness investigation against the GTA5 Ghidra oracle. Identify concrete problems, explain which default analyzers have evidence of matching Ghidra and where behavior diverges, focus on Shared Return Calls and symbolic Constant Propagation, and explain why original Java sources and OpenTelemetry did not make a behavior-identical C++ port straightforward. Separate measurements from hypotheses and failed experiments, reflect candidly, and identify the next evidence needed.

## Executive Summary

No complete default analyzer has been demonstrated identical to Ghidra end to end. There are narrow matching scenarios and supported paths with no separate high-impact defect found, but those do not prove equivalence across callbacks, scheduling, shared state, and a large binary.

The last stable GTA5 native run completed in **365,955 ms (about 6:06)**. Against the fresh Ghidra inventory used for that run (157,846 entries), it reported **147,342 exact functions, 151 body-range mismatches, 10,353 missing/pending entries, one no-return mismatch, and 10,544 total findings**. This did not meet the correctness goal. Its config explicitly disabled AIF and Decompiler Switch Analysis. The fresh Ghidra run excluded them too, but did not enable three requested phases available to native: Constant Propagation, Function Start Pre Search, and Function Start Search In Functions. This was a close profile comparison, not an exact effective-phase match. See the [native config](../build/analyzer_cli_results/gta5_thunk_ownership_trace_20261017.json), [native summary](../build/analyzer_cli_results/gta5_thunk_ownership_trace_20261017_summary.json), and [Ghidra snapshot](../build/analyzer_cli_results/gta5_default_matched_ghidra_instrumented_20261017/SUMMARY.md).

The strongest positive result is narrow: a Constant Propagation change added **55 previously missing functions**, repaired one body mismatch, and increased exact functions by **56**, without adding a body mismatch in that comparison. This validates one stack-backed indirect-tail-jump path, not the full symbolic engine. A Shared Return boundary-order change passed a focused regression and reduced one run's findings from 10,675 to 10,670. A broader flow experiment regressed by 58 exact functions and was reverted.

The central failure was not lack of Java source. I did not consistently turn source observations into a small, Ghidra-generated reproducer before changing code or spending minutes on GTA5. The clearest example was a 14:26 run based on an incomplete reading of FollowFlow; results got worse and the change was rolled back. OTel showed timings and selected mutations, but did not pair same-input Java/C++ decisions with identical pre-state, analyzer provenance, and rejection reasons.

## Execution Timeline

- **2026-10-15:** Completed a static audit of default runtime phases. It recorded 21 source differences across 23 runtime phases in 20 implementation directories and separated them from unproven GTA5 causes. Its scope predates later AIF/DSA profile changes.
- **2026-10-16:** Several GTA5 runs reached a 50-minute watchdog. One summary attributed 20.13 minutes to analyzer callback bodies out of a 50.02-minute pass. Inspection found repeated artifact snapshots walking functions around callbacks, outside analyzer-body totals.
- **2026-10-16:** Compared Java analyzer triggers; native scopes differed for several phases. The enabled native Call-Fixup Installer also had no production rules and returned immediately.
- **2026-10-16 to 2026-10-17:** Extended Constant Propagation with Sleigh-derived stack-register lookup, bounded stack-relative LOAD/STORE facts, Ghidra-like no-injection CALLOTHER fallback, and narrow BRANCHIND/CALLIND target recovery.
- **2026-10-17, 12:30 UTC:** Finished a fresh Ghidra 12.1.3 run with AIF and DSA excluded. It found 157,846 functions, but its effective phase set lacked three native-requested phases.
- **2026-10-17, afternoon:** Added a Shared Return regression for Java's boundary-cache update ordering. One GTA5 run improved by five findings, while the broad difference remained.
- **2026-10-17, 16:21 UTC:** Ran the updated native default selection against the fresh inventory. It completed in about 397.6 seconds and showed the CP gain.
- **2026-10-17, 17:01–17:18 UTC:** Tried permitting initial body discovery across known function entries. The run took 866 seconds and regressed: 58 fewer exact functions, 56 more body mismatches, and two more missing/pending entries. Full Java review found an omitted destination-function check; the code and temporary test were reverted.
- **2026-10-17, 17:19–17:34 UTC:** Traced a thunk/body ownership mismatch through native progress and Java creation order. This produced an unproven hypothesis, not a fix.
- **2026-10-17, 17:43 UTC onward:** Reconciled run configs, summaries, source audit, and port documents for this retrospective.

See the [full analyzer execution log](2026-10-15_11-56-12_reduce_default_oracle_mismatches.md) and the earlier [Java compatibility audit](../services/analyzers/review/2026-10-15_10-32-44_default_java_compatibility.md).

## What “Matches Ghidra” Means

Three levels of evidence were blurred:

1. **Source similarity:** the central rule or option looks similar. This omits helper APIs, input event scope, and scheduling.
2. **Focused scenario match:** native matches a Ghidra-generated fixture for one behavior. Useful, but narrow.
3. **End-to-end parity:** same executable, Ghidra build, effective analyzer set/options, initial state, seeds, and scheduling produce identical final facts with phase attribution. This was not achieved.

The most defensible positive evidence is limited:

- The six-function [test_body_ranges.exe fixture](../services/analyzers/shared/tests/data/test_body_ranges.exe) matched a fresh Ghidra export 6/6, with no body, missing-entry, or no-return differences. It covers only its flow/body scenarios.
- The Shared Return suite passed after adding one Java boundary-cache-order regression; this is not full analyzer parity.
- Constant Propagation's suite passed 4/4 after correcting a fixture whose target was outside executable mapping. It covers selected p-code paths, not Ghidra's whole symbolic evaluator.
- The audit found no separate high/medium core defect in the supported decoded-export path of External Entry References or the simple contiguous-padding path of Condense Filler Bytes. This means “no defect found in the inspected path,” not “proved identical.”

## GTA5 Results and Oracle Caveats

The stable native summary compared 157,846 entries and reported 147,342 exact, 151 body mismatches, 10,353 missing/pending, one no-return mismatch, and 10,544 total findings. Categories can overlap and should not be added as a disjoint partition.

The run config set AIF and DSA false. The supplied original GTA5 oracle was exported from an already-analyzed open program; its summary says export did not run analysis and does not preserve prior settings, manual edits, or extensions. Separate artifacts reported 169,485, 157,965, 157,846, and an interactive Ghidra state at 169,884 functions. These are different states, not a trend line. The fresh 157,846 inventory was the closest comparison for the native run, but three requested phases were unavailable in its effective set. Therefore:

- The user's clarification is right: excluding AIF/DSA should yield fewer functions than the original all-analyzer inventory.
- Missing entries against the fresh inventory are not all explained by AIF/DSA, because that snapshot excluded them too.
- The comparison is still not a perfect phase match because Ghidra could not enable three requested phases.
- “profile=default” is not enough; inspect the explicit JSON booleans and actual effective phase list.

The older audit's 73,849 body mismatches and 37,315 missing entries came from a different comparison, not a valid baseline for the later 151 body mismatches. The executable hash was checked; the main comparability risks were oracle history and phase selection.

### Measured Constant Propagation gain

One comparison after the stack-relative and computed-flow change showed 55 formerly missing entries present, one body mismatch repaired at **0x1403e16ec**, and +56 exact functions with no new body mismatch. Constant Propagation took about 29.9 seconds versus 17.4 seconds previously; this timing is not controlled. See [Constant Propagation port evidence](../services/analyzers/constant_propagation/GHIDRA_PORT.md).

### Failed broad-flow experiment

| Measure | Stable baseline | Experiment | Delta |
|---|---:|---:|---:|
| Exact functions | 147,342 | 147,284 | -58 |
| Body mismatches | 151 | 207 | +56 |
| Missing/pending | 10,353 | 10,355 | +2 |
| Total findings | 10,544 | 10,602 | +58 |

The explicit-flow-across-function-entry change was reverted. Ghidra's FollowFlow rejects flow into an existing function in this mode; I had read only part of that helper before making the broader change.

## Per-Analyzer Findings

This table covers 23 runtime phases in the static audit's scope. It does not claim each was isolated on GTA5. Several analyzers alter references, symbols, data, or no-return facts and affect function output through later callbacks. AIF and DSA were later enabled in a profile revision, then explicitly disabled in these GTA5 runs; their parity was not established.

| Analyzer / phase | Closest preserved behavior | Known difference or evidence limit |
|---|---|---|
| Disassemble Entry Points | Sleigh decoding, executable checks, seed handling, cancellation, progress. | Ghidra also repairs decoded dummy/provider bodies and promotes some external entries; native lacks the full repair stage. |
| Embedded Media | Several bounded family recognizers and non-overwrite guards. | Validators differ from Ghidra data-type/decoder behavior; JPEG validation is weaker. No GTA5 function mismatch attributed. |
| Function Start Pre Search | Pattern matching and selected actions. | Corpus selection ignores language/compiler constraints; actions are delayed; match/action retention and validation are simplified. |
| External Entry References | Main decoded-export guard; no separate high/medium core defect found. | Provider inputs, forwarded exports, and full Listing fallthrough semantics differ. |
| Non-Returning Functions - Discovered | Native evidence walk and iterative propagation. | Flow boundaries, candidate selection, and Java damaged-flow repair differ. |
| Shared Return Calls | Target creation, options, caches, progress; one cache-update order now has a Java-derived test. | Scan scope/order, source-owner gates, and computed/conditional flow eligibility differ. GTA5 improvement was small; broad parity remains. |
| Call-Fixup Installer | Adapter tests accept supplied rules. | Production default supplies no compiler-spec rules and exits early. |
| Subroutine References | Basic call-target filtering and call-derived function creation. | Depends on placeholder repair and shared body/thunk behavior that differ from Java. |
| Non-Returning Functions - Known | Native name catalog/fallback path. | Symbol/namespace selection and section-relative COFF address handling differ. |
| Function Start Search | Pattern search and candidate actions. | Corpus constraints, action alternatives, delayed candidates, validation side effects, and pre-search gating differ. |
| Function Start Search In Functions | Native phase exists. | Scope/delayed-search behavior is not the full Java contract; unavailable in fresh Ghidra run. |
| Constant Propagation | CFG facts, selected arithmetic, stack-relative facts, narrow computed-flow recovery; one GTA5 improvement. | Partial SymbolicPropogator/evaluator: incomplete saved-flow replay, injections, memory/call semantics, and fact invalidation. |
| Scalar Operand References | Candidate/type checks and reference creation. | Operand and pointer interpretation differs from the broader Java path. |
| Reference | Concrete relations and access evidence. | Pointer/table/code discovery, delayed code definition, and target classification are incomplete. |
| Data Reference | Pointer-sized cells and selected relocation paths. | Does not inherit the full Java pointer-chain, validated-subroutine, and delayed-code workflow. |
| Stack | Stack fact extraction and annotations. | Textual/linear approximation rather than semantic symbolic CFG analysis; likely more relevant to lifting/signatures than body errors. |
| ASCII Strings | Printable ASCII scan, options, ownership guards, progress. | Handwritten heuristic replaces Ghidra NGram model; wide strings and substring replacement differ. |
| Condense Filler Bytes | Simple contiguous undefined-padding path and focused tests. | CodeUnit/type model, tie behavior, event scope, and data representation differ. |
| Demangler Microsoft | Substantial supported decorated-name grammar. | Not full MDMang/type system; ABI-aware signatures, namespaces/types, and some thunk behavior differ. |
| WindowsResourceReference | Direct resource/import recognition and bounded x64 value walk. | Java decompiles/follows high-p-code merges and call context; native is narrower. |
| WindowsPE x86 Propagate External Parameters | Legacy PUSH-derived path. | Push order, nested calls, labels, external signatures, and thunk traversal differ. |
| x86 Constant Reference | Fast LEA reference scan. | Java specializes generic symbolic propagation; native misses inherited evaluator/flow behavior and may select stale/global facts. |
| Function ID | Real hashing and database matching. | No parent/child evidence, different thresholds/name selection, incomplete alias conflict policy. |

AIF and DSA were false in the stable run config. Neither has a parity claim from this investigation.

## Deep Dive: Shared Return Calls

Shared Return repeatedly caused confusion because it combines scan selection, cached function boundaries, target filters, and immediate mutations. Creating one target changes ownership and the candidates seen later. Results depend on event scope and candidate order, not only local conditions.

### Established source differences

The audit found:

- Java creates a scan set from the affected function/instruction event and neighboring ranges. Native event coalescing and broad scans did not always supply the same set.
- Java visits sources in address order; native initially used reference insertion order.
- Java does not always reject a source because it lies inside a single-range body; native had an unconditional source-owner rejection in one path.
- Java accepts eligible one-flow jump references including computed flow, and applies conditional-flow policy against incoming-flow evidence. Native direct-branch gates did not cover all cases.
- Java updates the neighbor-boundary cache before later target guards. Native once rejected a target before updating this cache. That particular order was corrected and tested.

The cache-order correction does not resolve the other differences. See [Shared Return port evidence](../services/analyzers/shared_return_calls/GHIDRA_PORT.md) and the [native implementation](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm).

### Runtime evidence and limits

One run spent about 469 seconds in Shared Return, including about 462 seconds in deferred target materialization. It attempted 49,233 candidates and materialized 49,161. This makes it a major work/mutation phase; it does not mean those targets were wrong or that it caused every final mismatch.

One ownership trace showed:

- Oracle thunk **0x141760220** owns ranges 0x141760220–0x141760224 and 0x141760281–0x141760285.
- Native first created ordinary function **0x14303020f** with 51 instructions over 17 ranges, including 0x141760281–0x141760285.
- Shared Return later pruned most remote ranges but left this block owned by 0x14303020f; it did not transfer the bytes to the thunk.
- Native then changed the jump at 0x141760281 to call-return flow without changing ownership.

Ghidra source suggests an ordering hypothesis: CreateFunctionCmd computes/subtracts the body before resolveThunk(), while native placeholder repair can create a target before following the wrapper body. No minimal fixture proved this explanation. The trace identifies the first wrong owner, not the root cause.

A Shared Return scope/order change reduced one run from 10,675 to 10,670 findings. Individual records changed but many remained. The later explicit-flow experiment changed shared body discovery and regressed the whole inventory. The evidence points to interaction among Shared Return, shared ownership, and scheduling; it does not justify blaming one local predicate.

## Deep Dive: Symbolic Constant Propagation

Native Constant Propagation began as a compact CFG fact walker, not a port of Ghidra's entire symbolic engine.

### What was corrected

- Stack-register storage comes from active Sleigh rather than a hard-coded RSP/ESP offset.
- Bounded symbolic stack offsets track simple copy/add/subtract, allowing values to survive a matching stack-slot store/load.
- The no-injection CALLOTHER fallback preserves unrelated state when there is no output and invalidates only an actual output.
- BRANCHIND/CALLIND with a known executable constant can publish a computed flow reference and request target disassembly.

The first synthetic test used a target outside executable mapping. After fixing the fixture, the focused suite passed 4/4. Its key scenario is an LEA/XCHG-like stack-slot-to-indirect-tail-jump path.

### What remains different

Ghidra behavior spans ConstantPropagationAnalyzer, SymbolicPropogator, VarnodeContext, ConstantPropagationContextEvaluator, compiler-spec p-code injection, and x86 callbacks. Native remains partial for:

- saved/replayed flow state, loop convergence, and join shapes;
- arbitrary symbolic expressions and indirect-flow forms;
- injected call-fixup p-code and complete call-clobber/upon-return behavior;
- memory aliasing, overlapping widths, unknown writes, and writable-memory policy;
- retracting an old fact after unknown write or incompatible join;
- reanalysis on the same body/flow changes as Ghidra;
- evaluator rules for pointed data, address spaces, and suspect constants.

The audit found a risky fact-history behavior: an older mapped value can survive an unknown/non-address overwrite, and x86 lookup can choose facts without a function-generation key. Its GTA5 impact was not measured. The +55 functions and one repaired body prove one useful path was recovered, not that the residual cases are rare.

The [Constant Propagation port document](../services/analyzers/constant_propagation/GHIDRA_PORT.md) correctly labels the implementation partial.

## Why Java Source and OTel Were Not Enough

### Source translation obstacles

1. **The framework is part of the algorithm.** Java analyzers rely on Program, Listing, FunctionManager, reference types, address spaces, transactions, and AutoAnalysisManager. FollowFlow, CreateFunctionCmd, and SymbolicPropogator contain behavior that is not visible in the analyzer entry method.
2. **Ordering changes semantics.** Creation can update ownership, queue commands, repair overlaps, or emit events synchronously. Native has its own scheduler, coalescing, context, and indexes, not Ghidra's ProgramDB transaction and command queue.
3. **The models differ.** Ghidra distinguishes RAM/register/unique/constant spaces, primary symbols, flow overrides, code units, undefined data, and function ranges. A native address or enum is not automatically equivalent.
4. **Configuration was not frozen.** “default” used different AIF/DSA selections. The original pre-analyzed oracle did not record history; fresh installed Ghidra could not enable three requested phases.
5. **A source delta is not automatically the corpus root cause.** Provider-end limits are a real difference, but measurement found only 11 provider-backed mismatch entries whose oracle bodies extended past that bound. It cannot explain tens of thousands of earlier one-byte bodies.
6. **Analyzers feed one another.** References decode code, code triggers more analyzers, and function creation changes ownership and later eligibility. Final inventory is a pipeline fixed point, not isolated outputs.
7. **Optimizations can change behavior.** Caches, indexes, bounded walks, and event coalescing must preserve order and invalidation. The broad flow experiment changed many later bodies.

### Telemetry gaps

OTel showed stage time, work counts, and selected native mutations, but did not produce a semantic differential trace.

- Native progress contained useful address-level changes but bounded events, not every edge and ownership transition.
- Deferred Ghidra CreateFunctionCmd work often lost the analyzer name that queued it, so aggregate phase counts could not explain most function growth.
- Ghidra source was 12.3 DEV while installed runtime was 12.1.3. Replacing Base.jar failed with NoSuchMethodError before analysis. Restoring the installed jar and overlaying compatible BytePatterns narrowed instrumentation options.
- A Loki query for one Ghidra service/time selector returned no stream. Local application logs and native progress were better for selected addresses. A 579-span native Tempo trace had no matching Ghidra event stream.
- A 50.02-minute run summed to 20.13 minutes of analyzer callback time. Repeated whole-function artifact counting around callbacks was an O(function-count) measurement cost outside those spans. The remaining wall time could not be attributed to analyzers from those spans alone.
- There was no shared run manifest binding both traces to the same executable hash, revisions, effective phase list, options, seeds, and normalized event input.

OTel was useful for **where time went and when selected mutations happened**. It was not yet able to answer **why Ghidra accepted a candidate and native rejected it from the same pre-state**. That needs bounded decision counters and provenance at analyzer/scheduler boundaries, not only more aggregate spans.

## Main Stumbling Blocks and Reflection

### Hypotheses outran minimal reproducers

The explicit-flow attempt is the clearest failure: incomplete source reading led to a broad change and a 14:26 full run before a small fixture existed. Full review exposed the missing function-entry guard; the change was rolled back. The thunk-order lead also remained unproven without a fixture.

### Oracle/config drift weakened comparison

Multiple Ghidra states produced counts from 157,846 to 169,884. AIF/DSA selection changed during the work. Historical totals were sometimes compared before the denominator was reconciled. The remedy is a frozen oracle and manifest, not further interpretation of “default.”

### Aggregate timings were mistaken for causal evidence

A 469-second Shared Return span says it is slow, not which candidate filter differs or who first assigned a wrong owner. A CP duration does not prove facts are valid. Candidate, rejection reason, event scope, owner before/after, and queued-command producer were missing.

### Focused tests were treated too optimistically

The CP fixture initially tested executable-target rejection. Shared Return fixtures needed corrections to reach the Java path. Compatibility tests must model original preconditions and derive expected behavior from Ghidra, not only native assumptions.

### Correctness and performance work became entangled

Watchdog runs mixed analyzer work with high callback volume and measurement overhead. Performance and correctness experiments interleaved. The later six-minute run proves completion, not parity or same-result optimization. Each correctness change needs a focused fixture; each optimization needs frozen-output equivalence.

## Problems and Resolutions

| Problem | Resolution or current state |
|---|---|
| Different oracle totals and profiles | Configs/summaries distinguish runs, but there is no canonical all-analyzer oracle manifest. |
| Shared Return scope/order | One Java cache-order regression and a five-finding run improvement; other scope/flow differences remain. |
| CP indirect-flow gaps | Narrow stack/computed-flow recovery added; +56 exact functions measured. Full symbolic semantics remain partial. |
| False explicit-flow assumption | Re-read complete helper; reverted code/test and retained negative result. |
| Missing OTel causal attribution | Added selected-address progress; deferred Java work and complete candidate decisions remain untraced. |
| Ghidra source/runtime mismatch | Restored installed Base.jar after 12.3 overlay failed; limited overlay to compatible components. |
| Callback totals failed to explain wall time | Identified repeated O(function-count) snapshots outside analyzer spans; manager overhead needs separate measurement. |

## Next Evidence Needed

1. Freeze one clean Ghidra run with executable hash, build, effective analyzer classes/options, seeds, and whether the program was new or already analyzed.
2. Reproduce each mismatch family in a minimal binary and compare Ghidra/native body, reference, and flow deltas.
3. Add bounded telemetry for callback scope, candidate source/address, accept/reject reason, owner before/after, and queued-command producer.
4. Test Shared Return scope, ordering, computed/conditional jumps, overrides, and thunk ownership independently. Prove or reject the thunk-order hypothesis before changing ownership logic.
5. Test CP unknown writes, conflicting joins, overlapping slots, cross-function register reuse, delayed flow changes, call clobbers, and injected user-op behavior.
6. Only after focused proof, run the frozen large-binary comparison. Partition missing/extra entries by analyzer provenance and distinguish wrong-owner bytes from unowned bytes.
7. Run requested backend tests, including FunctionReportGenerationWritesAllOracleStyleFiles, after a verified correctness change. They remained pending.

## Implementation Details

This task created this retrospective only. No analyzer behavior, test, runtime configuration, oracle, Grafana data, or telemetry instrumentation changed. See [Constant Propagation port evidence](../services/analyzers/constant_propagation/GHIDRA_PORT.md), [Shared Return port evidence](../services/analyzers/shared_return_calls/GHIDRA_PORT.md), the [source audit](../services/analyzers/review/2026-10-15_10-32-44_default_java_compatibility.md), and [execution log](2026-10-15_11-56-12_reduce_default_oracle_mismatches.md).

## Problems and Resolutions

During report preparation, “default” and “oracle” referred to different effective phase sets and Ghidra program states. I cross-checked JSON config, fresh Ghidra metadata, and run summaries, and qualified totals rather than combining unlike results.

## Validation

- Reviewed the analyzer execution log, latest GTA5 checkpoints, and static Java compatibility audit.
- Cross-checked the last stable native config/summary against fresh Ghidra snapshot metadata and count.
- Cross-checked CP and Shared Return status against current GHIDRA_PORT.md and recorded test outcomes.
- Confirmed the explicit-flow experiment is described as a regression and was rolled back.

Historical focused validation referenced by this retrospective:

| Command or run | Result |
|---|---|
| `build.bat constant_propagation --test` | Passed all 4 Constant Propagation cases after fixing the synthetic target mapping; wrapper about 8.73 seconds. |
| `build.bat shared_function_body --test` | Passed all 57 cases after the reverted flow experiment; wrapper about 60.4 seconds. |
| `scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input services\analyzers\shared\tests\data\test_body_ranges.exe --output-dir build\analyzer_cli_results\body_ranges_followflow_probe_20261017 --exclude-analyzers "Aggressive Instruction Finder,Decompiler Switch Analysis" --max-functions 0` | Ghidra completed analysis in 2.53 seconds; wrapper elapsed about 13.4 seconds; exported six functions. |
| `build\analyzer_cli.exe --exe services\analyzers\shared\tests\data\test_body_ranges.exe --config build\analyzer_cli_results\body_ranges_followflow_probe_20261017.json --oracle build\analyzer_cli_results\body_ranges_followflow_probe_20261017\functions.json --no-dashboard --no-telemetry` | Passed in 1.48 seconds; 6/6 exact, zero body/missing/no-return discrepancies. |
| Full backend suite including `FunctionReportGenerationWritesAllOracleStyleFiles` | Not run; the correctness milestone was not reached. |

No build, test, full analysis, or telemetry service mutation was run for this documentation-only task.

## Performance and Process Reflection

This retrospective took approximately **6 minutes 55 seconds** of active wall time from 17:43:55 UTC to 17:50:50 UTC, using prior records rather than rerunning costly analyses. Rough estimates are 2 minutes for evidence reconciliation, 2 minutes drafting, and 2 minutes 43 seconds for report updates, tooling retries, and validation. No builds or tests were run because this task only changes documentation. One broad extraction was truncated and a PowerShell regex failed because a literal plus sign was treated as a regex quantifier; both were corrected with narrower queries. Report writing had three fast tool failures: a JavaScript template parse error from Markdown delimiters, a Windows command-line length limit, and an apply_patch call aimed at the main checkout instead of this worktree. A later link-check one-liner had a missing parenthesis and failed in 0.5 seconds. I switched to nine bounded PowerShell writes; the corrected section, whitespace, and 14 local-link checks passed. No parallel work, worktree conflicts, or duplicated implementation occurred. Bounded report sections and structured JSON fields were faster than printing full telemetry or artifacts.

## Final Outcome

This report documents measured improvements, unresolved gaps, source differences, failed hypotheses, and why parity work stalled. It does not claim a full analyzer is identical or that GTA5 correctness is achieved. The concrete positive result is the narrow CP improvement (+56 exact functions). The largest unresolved surface is the interaction among Shared Return, shared function-body ownership, and scheduling. End-to-end validation and backend tests remain follow-up work.





