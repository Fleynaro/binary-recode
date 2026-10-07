# TTD Snapshot Universality and Correctness Review — Execution Report

## Task Statement

Perform a fresh, independent review of the current TTD isolated-function snapshot and testing implementation. Inspect current source rather than treating historical design documents or passing fixture tests as proof. Do not implement fixes. Work in the existing worktree.

Create one detailed review report with the 28 sections requested by the user. Explain the complete frontend/RPC-to-TTD-to-JSON-to-compiled-edited-function pipeline, with exact source references, functions, assumptions, rejection branches, and false-pass risks. Assess whether the implementation can correctly handle almost any ordinary optimized C/C++ invocation recorded in TTD; do not invent a success percentage.

The review must cover:

- Dynamic versus static control of extraction, including cold/unexecuted instructions, candidates, paths, and unknown executed PCs.
- Arbitrary executed CFGs: nested branches, joins, switches/jump tables, early/multiple returns, repeated PCs, loops/back edges, nested loops, break/continue, and combinations with memory, calls, and pointer mutation.
- Incremental memory/object discovery: nested pointers, dynamic indexes, arrays, lists/trees/graphs, aliases, overlapping/interior regions, pointer tables, pointer loads/stores, mutation, generated pointer values, and objects absent at entry.
- Byte provenance: initial input, target writes, callee-produced state, overwritten state, later observations, and final visible output, including callee writes that the target never rereads.
- Mock soundness: consumed incoming pointee state, dependencies on target writes, call argument and destination identity, return/completion, and observable effects. Actively search for incorrect implementations that can pass.
- A unified model for direct/register/memory/virtual/function-pointer calls, direct/indirect tail transfers, recursive/mutually recursive calls, calls in loops/branches, external DLL/import/CRT/Win32/allocator calls, and consecutive callees.
- Windows x64 ABI: arbitrary practical argument counts, stack arguments, mixed integer/FP positions, pointers and aliases, canonical hidden `this` indexing, scalar/FP/pointer/reference returns, aggregates, hidden sret, small structs, and variadics. Distinguish extraction from generated adapter limits.
- Escaping local stack objects without serializing private original stack layout; recursion with repeated return PCs, memory, stack arguments, and virtual calls; fresh factory-returned objects and pointer publication.
- Direct globals, global pointer chains, aliasing with arguments, global writes/effects, and TLS.
- Concrete Sleigh/p-code semantics: COPY/LOAD/STORE/PIECE/SUBPIECE, integer and signed arithmetic, shifts/comparisons/extensions, pointer arithmetic/LEA, multiplication/division/remainder, floating point/SIMD, userops, byte order, and intra-instruction store/load forwarding. Consult original Ghidra where useful.
- Concurrency/hermeticity detection granularity, false rejections, missed interference, and final output visibility/liveness policy.
- Test quality and missing combinations, including loop/virtual/alias/mutation, member/stack ABI, tail virtual/transformed arguments, recursive graphs, switch/memory/call, external output objects, callee dependency reads, fresh returned objects, and global chains.
- Production-path experiments where practical: TTD `.run`, RPC via `rpc-agent.bat`, JSON, generated GTest project, SDK, and compiled edited function. Deliberately incorrect edited implementations should fail; record exact commands/outcomes and practical probes for discovered false passes.
- An impact-sorted, exhaustive rejection inventory with IDs, trigger, source/function, common example, necessity classification, severity, and recommended fix. Classifications are Fundamental, Reasonable temporary gap, Unnecessary conservative restriction, Architecture leftover, and Likely bug.
- Performance/scalability, avoidable old static-proof machinery, necessary safety/relocation/identity/ABI/dependency/output concepts, desired dynamic InvocationState architecture, and a concrete prioritized next implementation plan.

End with direct answers about almost-any-function coverage, top blockers, categories of remaining failures, known false passes, and the largest coverage gains for the least complexity. The attached task contains no new screenshot.

## Execution Timeline

- 2026-10-07 10:04:25 UTC: Began reading the attached task, checked the clean worktree, and identified reviewed HEAD `4d7489f`.
- Read repository and RPC rules; `scripts/show_project_paths.bat` confirmed the existing paired backend/frontend worktree.
- Created this execution report and a separate detailed review report before substantive source investigation.
- 10:04-10:14 UTC: Inspected the ABI preflight, symbolic memory proof, ordered replay, concrete interpreter, snapshot model, SDK dispatch/materialization, and regression-test structure. Identified whole-body static vetoes, immutable entry graphs, caller-read-derived effects, missing callee input dependencies, and incomplete final-state comparison.
- 10:14-10:22 UTC: Reused the live real-ready extension backend discovered through `rpc-agent.bat`. Regenerated a real `FUN_1400012B0` snapshot, created a second generated test for `FUN_140001C80`, and compiled temporary incorrect source variants. Original generated source is restored after each probe.
- Confirmed false passes for a changed consumed indirect-call argument, an extra final pointer-edge mutation, a wrong target-owned write masked by mock injection, and changed/restored callee-consumed pointee state. Confirmed failures for wrong return, wrong global output, and wrong indirect destination.
- 10:22 UTC: Focused snapshot RPC suite completed with five passes and six failures. Checked fixture hashes and separated obsolete names/addresses from an actual pointer-proof rejection. SDK wrapper build/tests passed.
- Ran the additional analyzer examples in a fresh test process: passed. Its failure after other snapshot cases therefore exposes order/shared-state dependence; the exact contaminating predecessor was not established.
- Ran the broader RPC suite once while completing source review and writing the report: 102 of 110 cases passed, eight failed, and suite cleanup failed. Classified the additional compiler-environment and trace-symbol-contract failures separately.
- Consulted original Ghidra p-code shift/executor sources through `GHIDRA_SOURCE_DIR`, confirming concrete interpreter semantic gaps rather than relying on historical design claims.
- Restored both generated implementations, reran the two-function workflow successfully, moved only the review-created C80 build directory out of the live project, and reran the original one-function workflow successfully. Verified original 12B0 source and snapshot bytes against backups.
- Completed all 28 review sections, 104 rejection inventory entries, 13 prioritized findings, architecture diagrams, production positive/negative probes, and direct A-E verdicts. Checked all local Markdown links and inventory/section IDs.
- 10:51:50 UTC: Final validation confirmed English content, valid local links/fences, unchanged reviewed HEAD, and only the two intended Markdown reports in repository status. Completed the review without implementation fixes.

## Implementation Details

This is a review-only task. Findings and architecture analysis are maintained in the [detailed review](../services/debugger/win_ttd/analysis/review/2026-10-07_10-04-25_ttd-snapshot-universality.md). No production source or checked-in test was changed. Temporary generated test projects were modified for experiments and restored afterward.

The review follows the implementation across RPC metadata/artifact generation, ABI and whole-body preflight, symbolic memory proof, scheduler-ordered TTD replay, concrete instruction interpretation, graph/byte normalization, structural JSON validation, SDK arena/trampoline reconstruction, mock dispatch, and actual edited-function comparison. It distinguishes demonstrated production failures from source-proven limitations and unverified risks. The primary correctness evidence is four false-pass classes from compiled production-generated tests; wrong scalar return, selected global output, and known indirect destination correctly fail.

## Problems and Resolutions

- The first batched response exceeded the context output budget. Subsequent attachment and source reads use bounded chunks; no source changes resulted.
- Windows PowerShell does not support `Get-Date -AsUTC`; used the clock tool for UTC timestamps. Some exploratory searches used incorrect guessed file names and were corrected through `rg --files`.
- Regenerating an existing deterministic snapshot first returned an I/O failure. Preserved the original JSON outside the generated snapshot directory, then regenerated successfully. Failed response: operation `op_712893c954a64dfda2b600e62e82bfde`, trace `875c6e310434ad1790f1ee72f961f28e`.
- The focused RPC suite mixed one pointer-provenance rejection, four legacy fixture name/address assumptions, and an additional-example predicate failure. Identical checked-in/copied PE hashes exclude a simple stale-copy explanation. The additional-example case passed alone; shared fixture metadata/order dependence remains unresolved rather than silently changing baselines.
- The broader RPC run additionally failed to compile a type-layout check because standalone MSVC could not find `cstddef`, and a TTD stepping case could not find `compute_value` in the supplied analyzer trace. These are environment/trace-contract failures, not evidence of new snapshot semantic defects. Suite teardown reported a nonempty project directory; its remaining file/handle owner was not established.
- The dedicated analysis executable was absent in the preserved build. Its test source was reviewed, but those tests were not claimed as executed. No unrelated full rebuild was performed to conceal that limit.
- Expected negative probe exits are successful review evidence, not implementation regressions introduced by this task. Native fault containment was not claimed; the wrong-destination probe returns before dereferencing a deferred-error pointer result.

## Validation

- Initial `git status --short`: clean.
- `scripts/show_project_paths.bat`: passed; existing paired worktree confirmed.
- Source inspection and experiments: complete; detailed source references, commands and outcomes are in the review.
- Real RPC `traceTestSnapshot/create` for `FUN_1400012B0`: one complete snapshot, zero unsupported invocations, approximately 4.06 seconds including the agent CLI (backend reported 45 ms). Operation `op_2a2bf9ab9d164a01b4fefda4c0d7f9ca`.
- Real RPC `runtimePatch/createTests` and `traceTestSnapshot/create` for `FUN_140001C80`: succeeded; one complete snapshot, backend reported 40 ms. Operations `op_bc087cf70f864ed6bc6ff466ddd0c813` and `op_af9d3004ea6e4395bdc7cea2467af80d`.
- Generated CMake workflow baseline: passed in 7.375 s. Temporary variants, each compiled and executed once: second indirect argument changed (passed, 7.016 s; the original callee ignores that receiver, so this alone is not a semantic counterexample); final vptr cleared (false pass, 5.907 s); return incremented (correct failure, 6.359 s); global output incremented (correct failure, 5.797 s); wrong executable target (correct failure, 5.766 s); first indirect call given `nullptr, 99` instead of its recorded consumed object/scalar (false pass, 6.656 s).
- Generated C80 baseline: passed in 19.562 s after adding its adapter. Wrong caller store `999` (false pass, 7.609 s); changed ID to `999` before callee and restored `22` afterward (false pass, 6.922 s).
- `ctest --test-dir build -R '^recode_patch_sdk(_runtime)?_tests$' --output-on-failure --timeout 60`: passed both entries, 0.669 s.
- `build.bat patch --test`: passed, 7.594 s including configure/build and 0.52 s CTest. This wrapper confirmed the preserved SDK build is current.
- `TTD_TEST_TRACE=<real-ready analyzer .run>; GTEST_FILTER=BackendServiceIntegrationTest.Snapshot*; ctest --test-dir build -R '^recode_runtime_rpc_tests$' --output-on-failure --timeout 240`: five of eleven tests passed, six failed, 135.798 s. No timeout. The checked-in analyzer PE and copied RPC fixture have identical SHA-256 hashes; failures cannot simply be dismissed as a stale fixture copy.
- `GTEST_FILTER=BackendServiceIntegrationTest.SnapshotCreationCapturesAdditionalAnalyzerFunctionExamples; ctest --test-dir build -R '^recode_runtime_rpc_tests$' --output-on-failure --timeout 120`, with the same trace: passed alone, 29.454 s.
- With `GTEST_FILTER` removed and the same trace, `ctest --test-dir build -R '^recode_runtime_rpc_tests$' --output-on-failure --timeout 600`: exit 8, 102/110 passed, eight failed plus suite teardown; wall time 583.989 s, CTest 583.84 s. No timeout. Run once; its failures are preserved and classified in the review.
- Restored two-function generated workflow: passed, 6.797 s. Removed the review-created C80 build from the active generated project by moving it to temporary review artifacts; original 12B0-only workflow passed, 7.422 s.
- Generated workflow validation: twelve compile/run invocations, 93.188 s total; every individual temporary variant was compiled and executed once. Original 12B0 baseline was run twice, original C80-containing baseline twice, and eight edited variants once each. Baseline runs after restoration verify cleanup rather than retry a failing implementation.
- Read-only Markdown/artifact validation: all 28 numbered review sections present, all R001-R104 inventory IDs unique, 13 unresolved finding IDs, no broken local links, and no Cyrillic content in either English report. Original 12B0 source and snapshot bytes match saved backups; the C80 review-created build directory is absent from the live project.
- Final repository status contains only this report and the new review report. C++ formatting/tidy and a full-project build were intentionally skipped because no C++ source, build configuration, or runtime behavior was changed. UI E2E tests were neither added nor run.

## Performance and Process Reflection

- Start: 2026-10-07 10:04:25 UTC. Final validation: 10:51:50 UTC. Total wall-clock duration: 47 min 25 s, measured from those UTC timestamps; the final timing update took less than one additional minute.
- Measured build/test command wall times total approximately 850.692 s (14 min 11 s), including the 583.989 s broader RPC run that overlapped source review/report writing. This sum is not exclusive waiting time. Focused SDK CTest ran once (0.669 s), the SDK wrapper once (7.594 s), focused RPC once (135.798 s), the isolated additional-example case once (29.454 s), broad RPC once (583.989 s), and generated workflows twelve times (93.188 s).
- Approximate activity allocation, inferred from milestones rather than a stopwatch: 15-20 min source investigation, 20-25 min report drafting/editing, 2-3 min experiment setup/editing, and 4-6 min exclusive build/test waiting; activities overlapped. The broader run was scheduled during drafting to avoid a ten-minute idle wait. RPC regeneration/setup took approximately 11 s across the failed first attempt and successful requests.
- Setup/retry overhead was approximately 1-2 min, estimated from failed-command handling: deterministic-name backup/retry, correcting guessed file paths and a PowerShell UTC-date option, reissuing bounded reads after oversized output, and correcting one report-patch context. Short exploratory failures completed in under a second each; exact individual timings were not retained. No product fix was attempted as a shortcut to make validation green.
- No subagents, new worktrees, rebases, parallel-agent conflicts or duplicated implementation work occurred. Independent source reads were batched; dependent production mutations remained sequential.
- Focused checks provided fast feedback. The additional-example-only run was a deliberate diagnostic repeat to distinguish order dependence; the broader RPC run was reserved for the validation milestone and was not repeated after its failures. The dedicated analysis suite and unrelated full-project build were intentionally omitted for the documented scope/build-state reasons.
- Improvements for the next review: stable fixture symbol/version contracts, isolated per-case project metadata, a reusable read-only production-probe harness, one structured source-reference extraction pass, and smaller bounded output chunks. These would reduce legacy-fixture triage, setup and late reference corrections.

## Final Outcome

Completed the requested independent review and practical production-path validation. The result is one detailed review with all 28 sections, a 104-entry rejection backlog, and 13 unresolved findings (one critical, seven high, four medium, one low). The current implementation does not support almost any ordinary optimized C++ invocation reliably, and four classes of incorrect edited implementation demonstrably pass.

No fixes, checked-in test edits, new worktrees, new large-corpus traces, or UI E2E tests were performed. Existing production generated files were restored. Known suite failures and review limits remain explicit. Follow-up implementation is intentionally left for separate authorization by finding ID.
