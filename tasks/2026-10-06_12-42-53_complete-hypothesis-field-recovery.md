# Complete Hypothesis Field Recovery

## Task Statement

Investigate and complete the hypothesis-system integration according to [`todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), update [`todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md), and add required tests. The user reports that repeatedly identical `FUNCTION DATA FLOW GRAPH` and `HIGH CONTROL FLOW GRAPH` hypotheses are accumulating for the same function, including `FUN_140001AD0`; the hypothesis viewer shows 17/17 graph hypotheses with repeated 10-value/6-operation graphs. The function decompiles to a write at `param_1 + 0x18`, and the user expects a corresponding structure-field hypothesis and the related SameType evidence. Fix graph identity/publication idempotency, complete field inference for the supported access shape, validate the query/provenance behavior, and cover the regressions.

The user attached a screenshot of the Hypothesis List showing repeated eligible DFG cards with the same displayed value/operation counts and a selected graph whose stable function-body subject is scoped to the analyzed resource and has two required owners and one support recipe. This visual context confirms the duplicates are persisted hypothesis rows, not merely duplicate UI rendering.

## Execution Timeline

- 2026-10-06 12:42:53 UTC: Started investigation and created this report before repository exploration.
- 2026-10-06 ~13:05 UTC: Reviewed the integration/test plans and existing F10 field/query path. Confirmed field production was limited to call endpoints; an uncalled function's formal pointer had no field producer. The Hypothesis List also omitted function-entry identity from graph cards, making equal graph summaries ambiguous.
- 2026-10-06 ~14:10 UTC: Added a bounded function-entry field inference rule for complete ABI pointer slots and fixed unscaled LOAD/STORE operations in the exact entry block. Added stable `NodeRef`-to-entry-type indexing, graph-publisher support recipes, and strict replay validation. The first builds caught duplicate implementation names and overstrict partial-width binding checks; both were corrected.
- 2026-10-06 ~14:45 UTC: Added the uncalled no-PDB `param_1 + 0x18` fixture/test and extended F10 with separate direct-entry and caller-context fields at `+0x18`/`+0x20`. Reviewed and updated the deterministic F01/F10 goldens.
- 2026-10-06 ~15:15 UTC: Added exact body-owned CFG/DFG cardinality assertions across normal and candidate decompilation, and updated Hypothesis List cards/tests to display function entry addresses and owner suffixes.
- 2026-10-06 16:06:54 UTC: Final combined F01/F10 project tests, RPC graph-idempotency test, Hypothesis List UI test, documentation/report updates, and diff checks completed.

## Implementation Details

The existing F10 field producer only saw memory accesses reached through an ABI call endpoint; it could not infer a field on an uncalled function's own formal pointer. Added `derive_function_entry_struct_fields` in [`core/domain/abi_call_endpoints.cppm`](../core/domain/abi_call_endpoints.cppm), anchored to the exact body ABI slot and paired CFG/DFG. It publishes only complete pointer-width entry inputs and fixed unscaled LOAD/STORE operations in the function-entry CFG block. Each access has a separate recipe on the same type-unknown field proposition. An incomplete/partial ABI mapping is skipped rather than treated as a pointer.

The project completion publisher in [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) emits these field propositions and support recipes from the same native result as CFG/DFG. [`runtime/hypotheses/hypothesis_store.cppm`](../runtime/hypotheses/hypothesis_store.cppm) revalidates the reserved producer recipe against the exact body, CFG, DFG, ABI slot, access operation, offset, width, and scope during add/replay. It also indexes function-entry type occurrences by exact `NodeRef`, allowing the existing [`IHypothesisQuery::struct_fields`](../core/contracts/project_query.cppm) API to resolve entry fields without a call endpoint.

The no-PDB F01 integration test uses an exported, deliberately uncalled function with one four-byte read and write at `param_1 + 0x18`; the reviewed report is [`runtime/project/tests/reports/f01-function-entry-field.md`](../runtime/project/tests/reports/f01-function-entry-field.md). F10 now demonstrates a direct entry field at `+0x18` separately from caller-scoped accesses at `+0x20`; its support/guard/query/replay golden remains [`runtime/project/tests/reports/f10-struct-field-hypothesis.md`](../runtime/project/tests/reports/f10-struct-field-hypothesis.md).

The RPC regression checks the exact body-owned hypothesis closure after ordinary `decompiler/get`, candidate decompile, and repeat candidate decompile; one body/export must retain one High CFG and one DFG. Exact hypothesis IDs were already idempotent in the event publisher, so the production change adds a regression contract rather than deleting/rewriting historical hypotheses. The Hypothesis List card now displays each CFG/DFG function-entry address and abbreviated owner IDs, and its UI test shows same-sized graph rows from different functions as distinct.

Plan/progress/test-ledger and module README updates explicitly leave arrays/scaled indexes, nested pointer-versus-embedded fields, bitfield slices, path-dependent `MULTIEQUAL` guards, automatic SameType linking across unrelated function-entry subjects, and complete aggregate layout pending. No historical hypotheses were removed: propositions with distinct body/export owners remain distinct alternatives by design.

## Problems and Resolutions

1. Two identical definitions of the new function-entry inference helper resulted from an earlier interrupted patch. They were given distinct producer/revalidation responsibilities; the store uses the rederivation path to reject forged function-entry field recipes.
2. The first native field inference rejected a partial-width high-value candidate with a generic “exact pointer-width” error. Real functions can expose several High uses of one ABI slot, including partial-width uses; inference now skips those incomplete candidates and accepts only the exact complete-width value. The positive F01 pointer candidate is separately asserted at eight bytes.
3. Expanding the F10 fixture to include a second scalar argument invalidated its prior no-prototype caller assertion. The fixture keeps the original single-pointer F10 call for endpoint tests and adds a separate uncalled exported two-argument function for direct entry-field coverage.
4. Adding function-entry evidence changed the complete F10 Markdown output. The renderer and checked-in baseline were updated deliberately; the focused native golden now passes byte-for-byte.
5. The current workspace has clang-tidy's known MSVC module limitation; `tidy.bat core --check` fails when clang-tidy cannot resolve `recode.core.struct_field`. MSVC/CMake builds and the project/RPC tests successfully compile and exercise the changed modules.

## Validation

Final focused validation, all run synchronously through finite-timeout wrappers:

- `build.bat project --test --gtest_filter=ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField`: final project test time 6.743 s; passed the uncalled pointer-only `NodeRef`/subject field query, exact body+DFG support recipes, no-endpoint evidence, and F01 golden. The test was invoked three times while correcting candidate/type validation.
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation`: final project test time 4.920 s; passed direct `+0x18` entry evidence plus caller-context `+0x20` LOAD/STORE behavior and F10 golden. It was rerun while updating fixture/report and per-context expectations.
- Final `build.bat project --test "--gtest_filter=ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField:ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation"`: both tests passed; 12.54 s total CTest time.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionAndDecompilerQueriesExposeNativeFacts`: passed; CTest duration 26.62 s. The exact body-owned page contains one CFG and one DFG after ordinary decompilation, candidate decompilation, and repeat retrieval. The RPC test was run twice while integrating function-entry publication.
- `pnpm exec vitest run tests/hypothesisListViewer.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1`: final Vitest run passed all 3 UI tests; graph cards show function entry and abbreviated owner IDs. It was run three times while refining the test rows and owner display.
- `format.bat core`, `format.bat runtime`, and `format.bat analyzer`: passed after the corresponding C++ edits.
- `tidy.bat runtime --check`: passed; 2 ordinary translation units analyzed, 200 MSVC module consumers skipped. `tidy.bat core --check` remains blocked by the existing MSVC `.ifc`/clang-tidy import limitation.
- `git diff --check` in backend/frontend worktrees: passed.
- The full `build.bat all --test` suite was not run; the F01/F10 native field tests and RPC/UI idempotency checks were targeted at changed behavior.

## Performance and Process Reflection

Wall-clock duration was 3 hours 28 minutes 51 seconds, from 2026-10-06 12:42:53 UTC to 16:11:44 UTC. Approximate effort: 25 minutes reviewing the plan and tracing graph/field producer identity; 75 minutes implementing entry-field inference, store validation/indexing, UI identity, and native tests; 118 minutes in CMake builds, fixture decompilations, and integration waits/retries; and 13 minutes on formatting, static analysis, documentation, and report review. Phase totals are estimates from shell/test timestamps and overlap slightly.

The F01 project test decompiles one uncalled native function; F10 covers direct entry plus endpoint evidence; the RPC test exercises decompilerGet/candidateGet idempotency; and the focused webview test runs in-process. The exact-owner RPC test ran twice; the project F01/F10 tests were run separately and in one combined invocation. Module format wrappers were repeated after late edits; a similar task should batch changes before the final module-format pass. No Agent Manager sessions, worktrees, rebases, or unrelated file modifications were involved. The full suite was intentionally skipped for focused feedback; this is not a claim that all F01–F28 cases are complete.

## Final Outcome

Implemented a native function-entry field producer for complete pointer-width, fixed-unscaled entry-block accesses, including writes, with independently removable body/DFG support and exact NodeRef/subject queries. The uncalled F01 native test proves `param_1 + 0x18` yields a type-unknown field without any incoming caller endpoint; F10 covers the separate caller-context path. Exact body/export graph publication is verified idempotent across ordinary and candidate decompilation, and graph list rows expose function/owner identity.

The entire hypothesis integration plan is not complete: nested pointer/embedded members, scaled arrays, bitfields, path-sensitive `MULTIEQUAL`/guard derivation, unrelated-function SameType normalization, and aggregate layout selection remain open. No historical persisted graph propositions were purged; distinct body/export candidates remain separate evidence alternatives. These boundaries are recorded in the updated test plan/progress report rather than being presented as completed functionality.
