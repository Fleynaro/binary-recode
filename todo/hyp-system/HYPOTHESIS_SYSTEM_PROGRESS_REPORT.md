# Hypothesis System Integration — Progress Report

**Report date:** 2026-10-06

**Overall status:** Implementation is active and incomplete.

**Latest broad validation:** The clean current-source build completed. The final all-mode CTest run passed 58/59 entries in 1813.39 seconds. The RPC entry timed out at 1800.09 seconds: of 104 selected GoogleTests, 85 started, 81 passed, 3 failed, and one was active at timeout. The three failures were generated-source rename/prototype tests. Focused hypothesis, B00, projection, and frontend checks passed. See Section 5 and the task execution report for exact cases and limits.

## 1. What this report covers

This report summarizes work recorded in the integration plan, test plan, initial idea, active test ledger, and implementation journal. It explains what is usable today, how to run the first checks from the repository root in PowerShell, what the checks should show, and which work remains, ordered by importance.

The main design intent in [IDEA.md](IDEA.md) is to represent recovered program knowledge as immutable, explainable hypotheses. Several plausible interpretations should be able to coexist; each should retain the evidence that supports it; withdrawing one piece of evidence should not erase an alternative that still has support. A selected program view should eventually be derived from those hypotheses rather than becoming a second source of truth.

The code now has substantial foundations for that design, plus one narrow end-to-end structure-field example. It does not yet provide the complete binary-to-reconstructed-source experience described by the plans.

## 2. Completed and working foundations

### 2.1 Immutable hypotheses and durable support

The project has typed hypothesis records with stable content-derived identities, typed derivation records describing why a proposition is supported, and support activation/withdrawal events. Equal propositions can keep multiple independent derivations. The registry tracks required owners and dependencies so a dependent record cannot stay eligible after a required owner becomes invalid.

The resolver and read views provide bounded queries over a pinned state. A query taken before a later update continues to see its original state. These pieces establish the basic rule: history is kept, while current eligibility changes as evidence is added or withdrawn.

Relevant implementation: [hypothesis.cppm](../../core/domain/hypothesis.cppm), [hypothesis events](../../core/events/hypothesis_events.cppm), [hypothesis store](../../runtime/hypotheses/hypothesis_store.cppm), and [hypothesis resolver](../../runtime/hypotheses/hypothesis_resolver.cppm).

### 2.2 Event history, replay, and failure handling

Hypothesis records and support changes can be published through the project event path and restored after closing and reopening a project. Event payloads are versioned and validated. New logical event batches use a checksummed frame, and recovery retains compatibility with the older single-event frame format. Tests cover replay, withdrawal, failed batches, malformed data, idempotency conflicts, and incomplete log frames.

For reserved native-analysis records, the publisher checks the proposed payload and its evidence before appending it. This matters because an event log can be append-first: rejecting a record only after append could leave invalid history that fails on reopen. The recent field and contextual type tests verify rejection happens before that point.

Relevant implementation: [append-only log](../../runtime/event_store/append_only_log.cppm), [project publication](../../runtime/project/project_session.cppm), and [active test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md).

### 2.3 Candidate function bodies and graph evidence

Function-body candidates have stable resource/space/entry subjects, exact half-open address ranges, instruction starts, and instruction bytes. The candidate query can retain multiple overlapping body candidates and find every candidate containing an address. This is a candidate-aware path alongside existing selected-function compatibility APIs; it is not yet a complete replacement of the old analysis and selected-program architecture.

The graph layer stores and pages typed CFG/DFG evidence, with graph ownership, instruction/value/operation identity, definitions and uses, and phi predecessor slots. Other implemented foundations include raw Low-Pcode observations, ABI register-slot observations, affine memory expressions, a conservative same-block memory-flow pass, CFG conditions, scoped SameType relations, direct call targets, and one-hop derivation explanations. RPC/frontend contracts and validation were added for several of these pages in earlier slices.

The memory and type results stay conservative: an address expression or a register match is evidence, not by itself proof of a source-language field or type. The store/query implementation and coverage are summarized in the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md).

### 2.4 Direct-call ABI endpoints

For a supported direct call, the system can compare the caller's call-boundary values with the callee's entry values when both graphs have a complete compatible ABI profile. It preserves exact graph/value ownership and byte-level register evidence. A corresponding ABI return-endpoint path links a caller call result to exact callee return values when the profile and raw/High graph evidence agree.

These are conservative ABI may-bindings. They do not yet establish source parameter identity or match a particular runtime invocation across callers. Indirect calls and stack arguments are not covered by this path.

### 2.5 A narrow end-to-end structure-field example

The latest slice builds a small optimized Windows x64 PE from source, with no debug symbols or source prototype. The integration test sends it through native analysis and decompilation and checks this route:

1. A direct call is identified, and the caller's RCX argument is bound to the callee's exact entry value using ABI evidence.
2. Complete pointer-width evidence plus an exact unscaled memory-base use supports a pointee-level SameType relation. That relation is restricted to the call endpoint's context.
3. Two distinct four-byte reads and one four-byte write at the same fixed displacement, `+0x20`, in the callee DFG support one immutable `StructFieldHypothesis` with width four and **unknown field type**.
4. Each operation has its own derivation and support activation. Withdrawing one activation leaves the field candidate eligible through the other two. Reopen/replay retains all three recipes and their exact activation states.
5. Forged offsets, missing evidence premises, and forged contextual relations/recipes are rejected before append; the test checks the project revision does not advance for rejected proposals.

The full deterministic BEFORE/AFTER/DELTA report is checked against [the F10 golden](../../runtime/project/tests/reports/f10-struct-field-hypothesis.md). The PE fixture is built into the build tree from [its source](../../services/analyzers/tests/data/hypothesis_f10_fixture.cpp); the test does not rely on a manually prepared executable.

This F10 producer still derives fields from one callee graph. The shared field query and repeated-caller isolation delivered in the 2026-10-06 checkpoint are documented below; native cross-function equality inference and layout selection remain open.

### 2.6 Cross-function scoped field query and decompilation lifecycle

The pinned `IHypothesisQuery::struct_fields` API accepts a stable type occurrence, a supported ABI endpoint ID, or an exact graph-local `NodeRef`. It follows only supported SameType routes that match the exact query scope/context and returns typed field rows, guards, contexts, active derivations/activations, and route provenance. The exact endpoint query uses that call's own context. A callee NodeRef can enumerate multiple callsites, but their contextual rows remain separate. The query has deterministic paging and SameType/candidate bounds. The registry test seeds proposition/equality evidence deliberately, so it proves collection and lifecycle behavior rather than native SameType inference.

Ordinary `decompile(FunctionKey)` now maps a unique exact eligible body candidate, or a unique selected preference when same-range candidates are ambiguous, to the existing candidate completion hook. Graph and field hypotheses are published from that same native result without scheduling another decompilation. If concurrent batch completions conflict on a revision, only the bounded graph-hypothesis batch is rebuilt against the latest snapshot. The native F10 golden now includes two LOAD supports plus a STORE support and the endpoint/NodeRef field queries.

## 3. How you can start checking it

Open PowerShell at the repository root, `C:\RE\re`. These commands build the necessary targets and run their tests through the project's supported `build.bat` wrapper.

### Step 1 — Check the core field and ABI rules

```powershell
.\build.bat core --test "--gtest_filter=StructField.*:StructFieldRecord.*:AbiCallEndpointBinding.*:AbiCallEndpointFieldAccess.*"
```

This checks typed field values/records, exact ABI-use matching, and access evidence. A successful run ends with the selected core test target passing. The latest repeated-access slice separately ran the focused ABI filter successfully; the wider StructField codec/record filters passed in the preceding focused core run.

### Step 2 — Run the real no-prototype PE scenario

```powershell
.\build.bat project --test "--gtest_filter=ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation"
```

This is the most useful first end-to-end check. It builds the fixture and verifies the direct call, argument/return endpoints, scoped SameType evidence, the `+0x20` field candidate, two separate supports, rejection of invalid proposals, and replay after reopen. The GoogleTest name still mentions the field observation because the fixture grew from the earlier access-page test; the current test also checks the StructField candidate and independent support.

After it passes, open [the checked report](../../runtime/project/tests/reports/f10-struct-field-hypothesis.md). It shows, in readable form, the state before publication, after publication, and after withdrawing one of the two supports.

### Step 3 — Run all project-mode tests

```powershell
.\build.bat project --test
```

This checks the project integration suite, including the native F10 scenario with the surrounding project lifecycle and replay tests. The latest full project-mode CTest run passed in 54.67 seconds; the wrapper took about 59 seconds.

### Step 4 — Run the complete registered CTest suite

```powershell
.\build.bat all --test
```

The earlier 59/59 run is a baseline. The final clean current-source all-mode run passed 58/59 entries in 1813.39 seconds; the RPC test is the main time cost and timed out after 1800.09 seconds. See Section 5 for the three RPC assertions and exact scope of the partial result.

### Step 5 — Explore the recovered field in the extension

Start the frontend with `dev:extension:real:ready`, open `FUN_140001B00`, then open the Hypothesis List. Set **Kind** to **All kinds** or **StructField** and **State** to **Eligible**. The screenshot used **High Control Flow Graph**, which correctly filters out a StructField row. The recovered row should show offset `0x10`, width four bytes, unknown type, and a link to its exact DFG evidence. Open that evidence/graph to inspect why the field is proposed.

To check graph duplication, decompile the same eligible function candidate again and compare the graph rows. A producer/configuration-only change should reuse the same semantic CFG/DFG IDs, so it must not add another row for either graph. Existing immutable rows created before this fix can remain in an existing project; their migration or UI grouping is still pending. To see a clean inventory without deleting history, use a fresh temporary project/workspace for the comparison.

## 4. What is not done yet, by importance

The order below reflects what is needed to turn the current demonstration into a dependable, usable hypothesis system. The detailed requirements and scenario-level expected results remain in the [integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md) and [test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md). The F00–F28 cases are an acceptance grid, not a claim that all those cases are implemented.

### Priority 1 — Make field evidence generally queryable and combine independent sources

This is the most direct next step from the current implementation.

- Completed: add the shared pinned `struct_fields` query for type occurrence, endpoint, and exact NodeRef. It returns currently supported `StructFieldHypothesis` candidates, active supports/provenance, guards/context and SameType routes under bounded deterministic paging.
- Allow a stable subject to be nominated and reused outside this single hard-coded endpoint route.
- Supported SameType-connected subjects can now be collected in one query; seeded runtime coverage confirms scope matching and independent support withdrawal. Native SameType inference/normalization across independent function DFGs and merging propositions after explicit stable-subject nomination remain open.
- Preserve caller-specific context so evidence from one invocation cannot silently become a fact about every use of a shared callee.

The query is now a general read contract, but the producer still emits endpoint-scoped fixed-width candidates. Indexed/nested/bitfield path semantics and native cross-function type linking are not yet a complete producer, so a query result is not a complete structure layout.

### Priority 2 — Finish call/return context and type/field semantics

- Match a specific callsite/target/argument to its corresponding return occurrence, including two callers of the same callee, nested calls, and bounded recursion. Current ABI endpoints identify compatible static storage; they do not provide this full invocation-sensitive flow.
- Extend field evidence beyond fixed reads: writes, address-taking, arrays and scaled indexes, nested pointer fields versus embedded members, bit slices/partial writes, and stack/global/other-memory-space distinctions.
- Infer field type/name only from explicit supported evidence. Add positive and negative cases so unknown evidence remains unknown.
- Complete control-flow handling for diamonds, phi routes, loops, irreducible CFGs, and guard widening where field/type/tag conclusions depend on path conditions.
- Finish the planned memory-version, read-set, and invalidation rules needed when a relevant access or graph changes.

These are represented across F02–F08 and F11–F16, plus parts of F20–F22. Several low-level foundations already exist, but the full scenario contracts do not.

### Priority 3 — Reconstruct and select complete layouts safely

- Derive aggregate/layout hypotheses from supported fields without treating one observed access as a complete structure.
- Track incomplete layouts, padding, overlaps, conflicting widths/types, and alternatives explicitly.
- Add a coherent resolver path for choosing a layout; apply user changes as new durable hypotheses/preferences rather than destructive edits.
- Make the selected-program view, decompiler/source output, and candidate/provenance view agree on the same selected resolution.

The current resolver and preference foundations do not yet amount to structure-layout reconstruction or a fully migrated selected-program projection. This work is central to the original goal of producing readable source while preserving behavior.

### Priority 4 — Complete function/call alternatives and the remaining F17–F28 cases

Finish the acceptance coverage for distinct function candidates and graph versions at one entry, equal storage descriptions that are not equal values, indirect-call target alternatives and target-set growth, tail calls, recursive and mutually recursive analysis, opaque/unknown operations, type levels and qualifiers, parameter ownership, globals/enums, and object-oriented evidence separate from conditional layouts.

Some foundations (candidate bodies, direct targets, graph evidence and bounded query machinery) are present. The remaining cases need end-to-end tests for exact ownership, alternatives, withdrawal, replay, and conservative uncertainty; a foundation test for one component is not completion of its full acceptance scenario.

### Priority 5 — Finish migration, branch/history, frontend use, and scale gates

- Complete the staged migration from legacy single-current-state analysis and compatibility events to one hypothesis-producing path with a selected view derived from hypotheses.
- Complete user edits, project migration, branch/merge semantics, and stale-descendant/read-set invalidation as specified in the plan.
- Build user-facing UI flows for browsing candidate fields, competing interpretations, evidence routes, conditions, and selected alternatives. Existing RPC/frontend work validates several contracts, but it is not a complete hypothesis browser or structure editor.
- Run the remaining scale and resource measurements for large projects: memory footprint, replay/startup, query time, incremental re-analysis, retained graph payloads, and index costs.

These gates matter before calling the system integrated: correctness on one PE proves the vertical slice, not migration safety or performance at the intended project scale.

## 5. Validation status and limitations

- **Build and tests:** The clean current-source all-mode build completed. The final all-mode CTest run passed 58/59 entries in 1813.39 seconds; the sole failed entry was the RPC target, which timed out at 1800.09 seconds. The RPC executable selected 104 GoogleTests; 85 started, 81 passed, 3 failed, and one was active at timeout. The four Windows/TTD entries queued behind it all passed. Focused core, project, runtime, RPC, and frontend checks for the hypothesis work passed.
- **Formatting and diff checks:** the core, runtime, and analyzer format wrappers passed; runtime format was rerun after test edits. `git diff --check` and the cached diff check passed.
- **Static analysis:** coverage is incomplete because the current clang-tidy wrapper cannot analyze many MSVC module consumers. The core tidy run failed to resolve an import from the StructField validation translation unit. Runtime tidy exited successfully after processing two ordinary translation units while skipping 200 module consumers. Analyzer tidy exited successfully but processed zero selected module/fixture files and skipped 172. These results must not be read as a full clean analysis of all modified C++.
- **Current broad-run limitations:** The final current-source RPC target exceeded its 1800-second CTest timeout. It selected 104 GoogleTests; 85 started, 81 passed, 3 failed, and one was active at timeout, including the new function-scope StructField, B00 field, and graph idempotency cases. Three generated-source checks failed: `GeneratedFunctionParameterRenameUsesStableSourceMapIdentity`, `GeneratedGlobalRenamePropagatesAcrossFunctions`, and `GeneratedFunctionHeadersImportUsedPrimitiveAliases`. Their assertions concern symbol/source-map and generated-prototype behavior, not the new hypothesis-list/field contracts; no clean baseline comparison was run, so this work does not establish whether they predate these changes. The full current-source suite is therefore not green even though 58/59 CTest entries passed.
- **Frontend:** contracts, typechecking, backend-client tests (29/29), and Hypothesis List Webview tests (4/4) passed. The new Webview case confirms a StructField returned through evidence scope is visible with offset/width/type and its DFG evidence reference opens the exact graph. Live extension verification was unavailable because runtime RPC discovery found no active backend; this remains an interactive check for the user. The explorer remains a basic list/graph tool, not a complete layout editor.

## 6. Source documents and implementation trail

- [Integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md) — target architecture, migration boundaries, risks, and staged implementation decisions.
- [Test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md) — acceptance cases F00–F28 and expected positive/negative outcomes.
- [Initial idea](IDEA.md) — original motivations and broader product direction.
- [Active test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md) — implemented test slices and their exact remaining gaps.
- [Implementation journal](../../tasks/2026-10-03_14-54-24_hyp-system-integration.md) — commands, fixes, timings, retries, and validation history.
- [Current task execution report](../../tasks/2026-10-06_17-17-01_hypothesis-dedupe-field-recovery.md) — detailed changes, test outcomes, observed failures, duration estimates, and process notes for the graph-identity/B00 recovery checkpoint.
- [Current F10 project test](../../runtime/project/tests/project_tests.cppm) and [native fixture](../../services/analyzers/tests/data/hypothesis_f10_fixture.cpp).

## 7. Cross-function field execution checkpoint — 2026-10-06

The completed portion of this task adds `IHypothesisQuery::struct_fields(TypeOccurrenceRef|HypothesisId|NodeRef)`. It returns supported typed field rows, active proof recipes and activation IDs, source scopes, guard/caller-context payloads, and SameType route IDs. SameType traversal and field collection require exact scope and compatible context; a NodeRef mapped to several callsites returns independent context-specific candidates. Results use deterministic paging and bounded SameType/result traversal. Registry coverage seeds fields and SameType evidence intentionally to validate query aggregation and withdrawal without claiming native type-equality inference.

The real no-PDB F10 fixture now has two volatile LOADs and one volatile STORE at `+0x20`. The three accesses retain independent derivation/support recipes for one width-known/type-unknown field; one withdrawal leaves two active and durable reopen preserves the split. The endpoint overload returns its exact field; the shared callee NodeRef enumerates separate caller-context rows and a mismatched context returns no field.

Ordinary `decompile(FunctionKey)` now routes through candidate decompilation when one eligible body candidate matches the compatibility function's exact ranges or one selected preference resolves otherwise ambiguous exact candidates. Its completion hook publishes graph hypotheses from the already completed result. When parallel decompilations race while publishing, the publisher recomputes bounded hypothesis records against a fresh snapshot after stale-revision conflict; it does not repeat native decompilation. Unresolved ambiguity/no matching candidates retain the legacy compatibility path.

Focused validation for this checkpoint:

- `build.bat runtime --test --gtest_filter=HypothesisStore.StructFieldQueriesMergeAcrossFunctionsWithoutCrossingScopeOrCallerContext` passed, including its complete Markdown golden at [`runtime/tests/reports/cross-function-scoped-fields.md`](../../runtime/tests/reports/cross-function-scoped-fields.md).
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation` passed with the updated [`F10 field golden`](../../runtime/project/tests/reports/f10-struct-field-hypothesis.md).
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.RealExecutableCompletesNativePipeline` passed and exercised decompile completion plus concurrent graph-publication rebasing.
- `format.bat core`, `format.bat runtime`, and `format.bat analyzer` passed.
- `tidy.bat runtime --check` passed while skipping 200 MSVC module consumers. `tidy.bat analyzer --check` passed but processed zero files and skipped 172. `tidy.bat core --check` remains blocked by the existing clang-tidy/MSVC module limitation: it cannot resolve `recode.core.struct_field` from `struct_field_validation.cpp`; CMake/MSVC builds and focused tests compile the module successfully.
- The full `build.bat all --test` suite was not rerun after this slice. The previous 59/59 result remains the last broad pass, not validation of the current changes.

Still pending from the requested bullets and broader plan: automatic cross-function SameType inference, address-scaled array candidates, nested pointer-versus-embedded field paths, bitfield slices, and path-dependent `MULTIEQUAL`/CFG guard production. Current field candidates use fixed-width LOAD/STORE sites only and remain type-unknown; the raw access API retains affine indexed observations without falsely promoting them to fields. RPC/frontend transport and layout selection were outside this checkpoint.

## 8. Nonblocking generated-function materialization — 2026-10-06

Opening previously invoked `workspace/initialize -> source/tree`, which synchronously decompiled all functions while the RPC server processed requests serially. A second hidden path in global-symbol collection could also request every function artifact when the global cache was empty. Project open now receives a quick generated-source inventory, with `recode/functions` created immediately; missing function sources are decompiled two at a time at background priority and their `.cpp`/`.h` files are written as each artifact completes. `source/tree/status` reports progress/errors, and the frontend polls that small DTO while keeping the workspace available. Function metadata marks files not yet materialized; file notifications update their local state. Global-symbol collection during background generation uses only existing artifacts and never schedules missing functions.

The repository now keys source artifacts by stable function identity, with explicit invalidation for source edits, so graph-hypothesis project revisions do not invalidate every completed C artifact. A source-version manifest records the completed function inventory and prevents needless decompilation on reopen. One bounded repair pass handles a function cache miss after concurrent project refresh; subsequent misses become explicit partial-generation diagnostics rather than an unbounded retry.

Validation: `BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes` passed in 4.37 seconds and verifies the initial tree response under two seconds, an intervening workspace RPC, the immediate directory, asynchronous progress, physical materialization of all function files, and manifest-backed reuse. `BackendServiceIntegrationTest.ProjectLifecycleAndWorkspaceInitialization` passed in 4.39 seconds. The RPC runtime test executable passed its 3 CTest entries. Frontend contract build/typecheck, backend client tests (29/29), Prettier, runtime formatting, runtime tidy, and both backend/frontend `git diff --check` passed. Runtime tidy skipped 200 MSVC module consumers. The full project suite was not run.

## 9. Function-entry field and graph inventory — 2026-10-06

Function graph completion now also derives an unguarded, type-unknown `StructFieldHypothesis` from complete pointer-width ABI inputs used in exact fixed-offset LOAD/STORE operations in the function-entry CFG block. The field subject is stable for the exact function-body ABI slot; each access is an independent DFG-backed recipe. An uncalled no-PDB function that reads/stores `param_1 + 0x18` now has a field without requiring a caller prototype or ABI call endpoint. Exact DFG `NodeRef` queries are indexed back to the entry-slot type subject, and endpoint/NodeRef queries preserve both unconditional entry evidence and context-specific call evidence.

The native F10 fixture covers the direct `+0x18` field and a separate caller-context field at `+0x20`; the F01 golden checks the uncalled function, two recipes, and both subject/NodeRef APIs. The RPC repeated-decompile test lists the exact body-owned closure after ordinary and candidate decompilation and verifies exactly one High CFG and one DFG remain. Hypothesis List graph cards now display the stable function entry and short owner IDs so same-sized graphs from different functions/versions are distinguishable.

Focused validation: the uncalled entry-field project test, native F10 field/golden test, RPC graph-idempotency integration test, and Hypothesis List Vitest pass. Remaining planned semantics include nested pointer-versus-embedded fields, arrays/scaled indexes, bitfields, path-sensitive MULTIEQUAL/branch guards, automatic equality linking for unrelated entry-slot subjects, and complete layout inference.

## 10. Semantic graph identity and B00 field recovery — 2026-10-06 UTC

The repeated rows in the screenshot are a backend identity problem for newly exported graphs. The old CFG/DFG identity included one export fingerprint that also changed when producer configuration changed. Graph content is now hashed independently: CFG identity follows CFG content and body ownership; DFG identity follows its own content and the exact CFG digest. The export fingerprint continues to distinguish producer provenance on support recipes. Regression coverage changes the producer fingerprint without changing graph bytes and requires both proposition IDs to stay stable, while changes to raw/prototype evidence change the DFG ID but leave the CFG ID stable. Legacy shared-fingerprint rows continue to decode and corrupted content identities are rejected.

The live project's existing immutable history is not migrated by this identity change. If that project already contains records written with producer-qualified graph IDs, those old rows can continue to appear. A dedicated history migration, a clean/recreated project, or an explicit UI grouping policy is still required to remove or visually consolidate those pre-existing records; this work prevents new duplicates caused solely by producer churn.

`FUN_140001B00`'s `param_1 + 0x10` access crosses a CALL in native code. Optimized High P-Code can represent the post-call access through an INDIRECT alias, so field recovery previously lost the path from the entry pointer. Recovery now accepts that alias only when the Microsoft x64 profile marks its register callee-preserved, raw Low P-Code contains the exact copy from the complete pointer-width entry input before the call, and the exact fixed-width memory access remains in the entry block. Producer and durable rederivation now share one implementation; the earlier duplicate scans had drifted, allowing publication logic and replay validation to disagree. The B00 RPC golden verifies offset `0x10`, width four, unknown field type, exact DFG evidence, and list-page visibility.

The function hypothesis list now includes evidence-linked field rows while keeping owner closure and proof evidence distinct. The attached screenshot selected the `HIGH CONTROL FLOW GRAPH` kind filter, which intentionally excludes `StructField`; choose `All kinds` or `StructField` to inspect the recovered field. The frontend also labels graph rows with function entry and shortened owner IDs so same-sized graphs from different functions or body candidates can be distinguished.

The projection-order regression covers an additional persistence edge found while publishing this field: an idempotent append retry can mix an older unprojected proposition envelope into a batch with newer events. Projection now applies the batch in `global_sequence` order, preventing a later recipe from being processed before its proposition merely because a newer event advanced the revision watermark.

Validation performed for this checkpoint: frontend Hypothesis List Vitest (4/4), typecheck, and backend-client tests (29/29) passed. The final current-source full CTest run passed 58/59 entries in 1813.39 seconds. The RPC target selected 104 GoogleTests; 85 started, 81 passed, 3 failed, and one was active when it timed out at 1800.09 seconds; its new field-list/B00/idempotency cases passed, while three generated-source rename/prototype cases failed. A clean current-source build completed after the documented transient DLL-copy retry. The earlier corrupt analyzer PDB (`LNK1285`) is gone. Static-analysis limits remain as described in Section 5.

Remaining work follows the integration plan priorities:

1. **Priority 1 — General field evidence:** keep the bounded query, but add stable subject nomination/normalization and native SameType linking across independent function graphs while preserving per-caller contexts.
2. **Priority 2 — Call and field semantics:** complete invocation/return correlation and add conservative evidence for arrays, nested pointer versus embedded fields, bit slices, names/types, and path-sensitive memory/phi cases.
3. **Priority 3 — Layouts and selected view:** infer incomplete/conflicting aggregate layouts, expose alternatives, and resolve user selections durably without treating one observed field as a complete structure.
4. **Priority 4 — Remaining F17–F28 cases:** finish alternatives, indirect targets, recursion, globals/enums, type qualifiers, and other end-to-end ownership/replay contracts.
5. **Priority 5 — History, UI, and scale:** complete migration and branch/history semantics, user edit invalidation, the exploratory graph/list UX, and large-project resource measurements. This also includes a migration or explicit grouping policy for graph IDs already persisted under the previous identity scheme.

## 11. Evidence-only list DTO and repeated ABI-return graph cards — 2026-10-06 UTC

The `FUN_140001B00` list error came from the WebView's second RPC validator, not the extension-host validator or the backend serializer. For an evidence-only function-list row, the backend correctly sends `scopeRelation: "evidence"`, nonempty `scopeEvidenceReferences`, and `ownerDepth: null`. The extension accepted this row, but [`webview/src/lib/rpcClient.ts`](../../re-vscode/webview/src/lib/rpcClient.ts) still required `ownerDepth` to be a number and rejected the whole page. Both validation boundaries now accept the current evidence shape and older rows with omitted association metadata; ambiguous null-depth rows without evidence references remain invalid. The shared DTO marks `ownerDepth` optional for older backend responses, and the list inspector omits the depth field when it is null or absent.

The graph neighborhood path merges identical typed IDs, so separate visible cards have separate hypothesis IDs. An ABI return endpoint's immutable payload identifies its exact CallTarget plus caller and callee DFG versions, CALL output, callee RETURN operation/input, and value IDs. Different graph versions or return-use alternatives therefore receive different IDs. The graph API currently returns historical ownership rows and marks hypothesis eligibility unknown; it does not collapse history to the latest supported view. Existing repeated-candidate integration coverage requires one stable CFG/DFG identity and unchanged CallTarget/ABI endpoint counts when the exact same decompiler export is requested again. Earlier graph IDs already persisted in a user's project are not migrated by that idempotency fix.

For usability, non-FunctionBody graph roots now fetch direct ownership automatically and leave sibling expansion behind a card action; opening a FunctionBody still completes its function-owned inventory. Cards show a short ID suffix, ABI return cards show their exact CALL/RETURN operation coordinates and return slot, and unloaded support is labeled “Not inspected” instead of “Unconfirmed.” These changes keep distinct provenance visible and reduce unrelated graph fan-out without discarding history.

Validation for this follow-up: `pnpm --filter @recode/webview exec vitest run tests/rpcClient.test.ts tests/hypothesisGraphViewer.test.tsx tests/hypothesisGraphPresentation.test.ts tests/hypothesisListViewer.test.tsx --pool=forks --maxWorkers=1 --minWorkers=1` passed 38/38; `pnpm --filter recode-vscode exec tsx --test tests/backendClient.test.ts` passed 29/29; `pnpm typecheck`, targeted ESLint, Prettier checks, and backend/frontend `git diff --check` passed. No C++ source changed in this follow-up. Live verification against the user's current project remains pending because runtime RPC discovery found no active backend during investigation.

The live repeated IDs and payloads have now been inspected in the user's project. The 2026-10-07 follow-up in Section 12 records the pointer-bearing fields and prevents those process-local addresses from creating new DFG identities. The remaining high-priority follow-up is to decide on and validate a provenance-preserving migration or explicit history-grouping policy for old graph-version records. Do not merge rows only by kind/subject; exact owners, scopes, callsites, and return-use evidence are part of the current identity contract.

## 12. Native pointer noise in repeated DFG identities and field provenance navigation — 2026-10-06 UTC

The live `FUN_140001B00` export confirmed a backend identity defect: two DFGs had the same exact owners, 13 values, 8 operations, and byte-for-byte identical operations, but three Varnode offsets and the export fingerprint differed. Those offsets were a `const` LOAD memory-space selector, an `fspec` pointer to a native `FuncCallSpecs`, and an `iop` pointer to a native `PcodeOp`. They are process-local pointer bits, so including them in the DFG content digest made equivalent repeated exports acquire different hypothesis IDs. DFG materialization now canonicalizes the memory-space selector and `fspec` offsets because their semantic relationships are already retained elsewhere in the graph. An `iop` pointer resolves to its stable graph-local operation sequence and stores that relationship as `referencedOperation`. True constants remain part of identity. A focused core regression verifies that pointer-bit changes reuse the same DFG and export fingerprint, while changing the actual `iop` target or a real constant changes the DFG identity.

The `+0x8` rows are not a misread of B00's `+0x10` LOAD. They are endpoint-scoped fields justified by `FUN_140001AF0`, whose decompiled body reads one byte at `param_1 + 8`; B00 independently reads a four-byte value at `param_1 + 0x10`. The list inspector now resolves each field's retained evidence back to exact LOAD/STORE operations, shows the memory expression and access width, and opens the DFG with that operation selected. SameType descriptions now identify endpoint profile, argument ordinal, and value-versus-pointee role. CallTarget addresses navigate to the Listing, while StructField, SameType, CallTarget, and ABI input/return entries open the related DFG with the corresponding operation or value selected.

Historical IDs already persisted from pointer-bearing payloads remain immutable; this change prevents new duplicates caused by process-local pointer churn but does not migrate or delete old records. Identical legacy rows can therefore remain visible until a provenance-preserving history migration or explicit history-grouping policy is designed. Such grouping must preserve owner, scope, callsite, and evidence distinctions.

Focused validation completed on 2026-10-06 UTC: `HighPcodeGraph.CreatesDeterministicOwnedHypothesesForOneNativeExport` and the full `HighPcodeGraph.*` group pass; the decompiler LOAD/STORE and provider-flow tests pass; the B00 RPC integration test passes with checks for one owned DFG, stable repeated export identity, and a resolved `iop`-to-operation link. Frontend typecheck, 23 Hypothesis List/viewer tests, 7 protocol bridge tests, and targeted ESLint pass. C++ formatting and both checkout `git diff --check` pass. The RPC integration run rebuilt its test executable and passed its selected B00 case, but publication of `build/recode-backend.exe` was blocked because an existing live backend held that file open (`LNK1168`). Core clang-tidy fails because clang-tidy cannot read the MSVC module interfaces and then cannot resolve `recode.core.struct_field` in `struct_field_validation.cpp`. Decompiler clang-tidy exited successfully but skipped all 132 module consumers; RPC clang-tidy processed two files and skipped 86 module consumers, including the modified RPC modules. These wrapper results do not provide static-analysis coverage of the changed module consumers; no clang-tidy fixes were applied. A full-project suite was not rerun because its preceding checkpoint took about 30 minutes and this slice has focused regression coverage.

Remaining priorities continue to follow the integration plan: (1) design and test a provenance-preserving migration or explicit UI grouping for immutable graph history from the old pointer-bearing identity; (2) complete broader SameType subject nomination and cross-function field evidence; (3) continue call/return context and conservative array, nested-field, bit-slice, and path-sensitive memory semantics; (4) continue incomplete/conflicting aggregate layout selection and the remaining plan acceptance cases; and (5) assess scale budgets and history semantics. The just-added inspector navigation closes this task's requested interactive workflow but does not complete the plan's larger hypothesis architecture.

## 13. Native lowercase LOAD selector caused repeated B00 DFG records (2026-10-07)

The reported rows were distinct immutable hypothesis IDs, not duplicate frontend rendering. Runtime inspection through `rpc-agent.bat` showed a clean real-ready project publishes one B00 DFG. Grafana Tempo/Loki showed repeated decompile/export activity and registry insertions. To reproduce the accumulated state safely, a copy of an older real-ready project was opened; its B00 history contained 27 DFG hypotheses with the same owners and all semantic payload fields equal except one value: the native pointer used as the LOAD memory-space selector.

Root cause: `create_function_graph_hypothesis_records` normalized selector values only when `operation.opcode` equaled uppercase `LOAD` or `STORE`. Native High P-Code serializes this display name as lowercase `load`, so the pointer was retained in the canonical payload and its content hash. Every new decompile could therefore produce another immutable DFG identity. The fix classifies selectors by numeric `PcodeOpcode::load/store`, independent of presentation spelling, and retains the resolved `memorySpace` name as the semantic field. The synthetic identity test now uses lowercase `load`; the B00 RPC integration test checks that the selector value is canonicalized to offset zero and that the memory space remains `ram`. Hypothesis registry spans/logs now record bounded proposition kind, payload size, required-owner count, and inserted versus duplicate outcome without emitting hypothesis IDs or payload contents.

Old persisted IDs are immutable and are not rewritten by this fix. Existing projects may still list historical duplicates until a deliberate history migration or UI grouping policy is implemented. Validation and build results for this change are recorded in [`../../tasks/2026-10-06_23-51-01_deduplicate-function-dfg-hypotheses.md`](../../tasks/2026-10-06_23-51-01_deduplicate-function-dfg-hypotheses.md).

Validation passed for the focused `HighPcodeGraph.*` core group and the B00 RPC integration test. With `dev:extension:real:ready`, two repeated `decompiler/candidateGet` calls returned the same DFG ID; the paginated B00 function list contained one owned DFG row, and the LOAD selector page showed `const` offset `0` while the operation retained `memorySpace: ram`. Grafana Tempo reported `project.hypothesis.graph_publish` as `reused` for both candidate exports. The full all-target CTest suite was not rerun; its previous timeout and unrelated failures remain the broader validation limitation.
