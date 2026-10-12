# Hypothesis System Integration — Progress Report

**Report date:** 2026-10-07

**Overall status:** Implementation is active and incomplete.

**Latest broad validation:** The latest all-mode check during this task passed 59/59 CTest entries in 975.39 seconds, before INC-27 through INC-32. All later checks have been focused; the final full suite is still reserved for the end of implementation. Recent focused coverage includes selected canonical layout materialization and typed read-set validation for promoted legacy output. See the dated checkpoints below and the task execution report for exact cases and limits.

## 1. What this report covers

This report summarizes work recorded in the integration plan, test plan, initial idea, active test ledger, and implementation journal. It explains what is usable today, how to run the first checks from the repository root in PowerShell, what the checks should show, and which work remains, ordered by importance.

The main design intent in [IDEA.md](IDEA.md) is to represent recovered program knowledge as immutable, explainable hypotheses. Several plausible interpretations should be able to coexist; each should retain the evidence that supports it; withdrawing one piece of evidence should not erase an alternative that still has support. A selected program view should eventually be derived from those hypotheses rather than becoming a second source of truth.

The code now has substantial foundations for that design plus several bounded end-to-end examples for fields, arrays, calls, replay, RPC, and the Hypothesis List. It does not yet provide the complete binary-to-reconstructed-source experience described by the plans.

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

The end-of-checkpoint-58 `build.bat all --test` passed 59/59 entries in 975.39 seconds; `recode_runtime_rpc_tests` took 967.79 seconds. This broad pass followed a temporary LF normalization of the three report-golden directories because global `core.autocrlf=true` had materialized their LF repository blobs as CRLF. Generated reports and reviewed goldens matched after normalization; baseline content was not changed, and checkout line endings were restored. This full pass predates checkpoint 59's in-flight coalescing change, so another full run remains necessary at the end of the overall integration task.

### Step 5 — Explore the recovered field in the extension

Start the frontend with `dev:extension:real:ready`, open `FUN_140001B00`, then open the Hypothesis List. Set **Kind** to **All kinds** or **StructField** and **State** to **Eligible**. The screenshot used **High Control Flow Graph**, which correctly filters out a StructField row. The recovered row should show offset `0x10`, width four bytes, unknown type, and a link to its exact DFG evidence. Open that evidence/graph to inspect why the field is proposed.

To check graph duplication, decompile the same eligible function candidate again and compare the graph rows. A producer/configuration-only change should reuse the same semantic CFG/DFG IDs, so it must not add another row for either graph. Existing immutable rows created before this fix can remain in an existing project; their migration or UI grouping is still pending. To see a clean inventory without deleting history, use a fresh temporary project/workspace for the comparison.

## 4. What is not done yet, by importance

The order below reflects what is needed to turn the current demonstration into a dependable, usable hypothesis system. The detailed requirements and scenario-level expected results remain in the [integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md) and [test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md). The F00–F28 cases are an acceptance grid, not a claim that all those cases are implemented.

### Priority 1 — Make field evidence generally queryable and combine independent sources

This is the most direct next step from the current implementation.

- Completed: add the shared pinned `struct_fields` query for type occurrence, endpoint, and exact NodeRef. It returns currently supported `StructFieldHypothesis` candidates, active supports/provenance, guards/context and SameType routes under bounded deterministic paging.
- Completed: expose explicit stable type nomination from the StructField inspector. The command records a user-owned, exact pointee SameType assertion and transfers current unconditional fields atomically; the named subject can be reused across source subjects by repeating the explicit action. It does not infer equality from registers, ABI shape, or offsets.
- Supported SameType-connected subjects can now be collected in one query; seeded runtime coverage confirms scope matching and independent support withdrawal. Native SameType inference/normalization across unrelated function DFGs remains open, as do a multi-source user-flow test and later incremental field arrivals.
- Preserve caller-specific context so evidence from one invocation cannot silently become a fact about every use of a shared callee.

The query is now a general read contract. Field producers cover endpoint-scoped fixed-width accesses and one exact two-input function-entry phi; array producers cover endpoint-rooted and uncalled function-entry affine accesses with bounded branch guards. Nested members, bit slices, general phi/loop semantics, native cross-function type linking, and complete layouts remain incomplete, so a query result is not a complete structure layout.

### Priority 2 — Finish call/return context and type/field semantics

- Match a specific callsite/target/argument to its corresponding return occurrence, including two callers of the same callee, nested calls, and bounded recursion. Current ABI endpoints identify compatible static storage; they do not provide this full invocation-sensitive flow.
- Extend field evidence beyond fixed reads: writes, address-taking, arrays and scaled indexes, nested pointer fields versus embedded members, bit slices/partial writes, and stack/global/other-memory-space distinctions.
- Infer field type/name only from explicit supported evidence. Add positive and negative cases so unknown evidence remains unknown.
- General control-flow handling for diamonds, nested phi routes, loops, irreducible CFGs, and guard widening where field/type/tag conclusions depend on path conditions. One-level two-input F04 phi-origin fields and bounded acyclic CBRANCH-only array routes now work; unconditional propagation and general joins remain open.
- Finish the planned memory-version, read-set, and invalidation rules needed when a relevant access or graph changes.

These are represented across F02–F08 and F11–F16, plus parts of F20–F22. Several low-level foundations already exist, but the full scenario contracts do not.

### Priority 3 — Reconstruct and select complete layouts safely

- **Completed foundation:** a typed partial `TypeAggregateHypothesis.v1` can be created from an exact same-root, same-scope set of supported unconditional non-overlapping fields. Event decoding, registry admission, project preflight, support lifecycle and replay are covered. Complete, union, guarded, contextual and cross-scope claims fail closed. See the LAYOUT checkpoint below.
- **Still open:** derive aggregates from the complete pinned F05 field query and retain its exact proofs/read set without enumerating proof-route products.
- Track incomplete layouts, padding, overlaps, conflicting widths/types, and alternatives explicitly.
- Add a coherent resolver path for choosing a layout; apply user changes as new durable hypotheses/preferences rather than destructive edits.
- Make the selected-program view, decompiler/source output, and candidate/provenance view agree on the same selected resolution.

The current resolver and preference foundations do not yet amount to structure-layout reconstruction or a fully migrated selected-program projection. LAYOUT-01 through LAYOUT-08 remain open. This work is central to the original goal of producing readable source while preserving behavior.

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

The `FUN_140001B00` list error came from the WebView's second RPC validator, not the extension-host validator or the backend serializer. For an evidence-only function-list row, the backend correctly sends `scopeRelation: "evidence"`, nonempty `scopeEvidenceReferences`, and `ownerDepth: null`. The extension accepted this row, but [`webview/src/lib/rpcClient.ts`](../../../re-vscode/webview/src/lib/rpcClient.ts) still required `ownerDepth` to be a number and rejected the whole page. Both validation boundaries now accept the current evidence shape and older rows with omitted association metadata; ambiguous null-depth rows without evidence references remain invalid. The shared DTO marks `ownerDepth` optional for older backend responses, and the list inspector omits the depth field when it is null or absent.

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

## 14. Native caller-to-callee SameType route for F10 (2026-10-07 UTC)

The F10 no-prototype fixture now exercises a narrow but real cross-function type route. Its caller reads a counter through its unchanged incoming pointer and passes that pointer through the raw pre-clobber ABI boundary to the callee. The callee separately uses the complete entry pointer as an address. The backend publishes two independently derived, call-context-only SameType propositions: caller entry slot to that exact call boundary, and that boundary to the exact callee entry slot. Each proposition keeps the exact endpoint and its own function body/DFG evidence; the shared context permits a route without claiming source-parameter identity or runtime object identity.

The production publisher stages both sides independently, includes both owner sets in pre-append validation, and records a bounded caller-side SameType count on the aggregate graph-publish span. The durable hypothesis store rederives either side from its exact endpoint, caller body, scoped caller/callee DFGs, and recipe version, so a forged route cannot be registered or replayed. The F10 `type/fields(caller-entry)` query reaches the callee's `+0x20` field only through both relation IDs, while a different endpoint context cannot see that contextual field.

The native project regression also removes caller LOAD/STORE evidence and truncates the raw ABI slot in independent negative copies; neither mutation may yield a caller-side pointee relation. Existing callee-side ABI-only rejection remains covered. The reviewed F10 golden records the newly observed route. Focused command `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation` passes 1/1 after the expected golden update; `git diff --check` passes.

This does not close the broader F05 contract. Three-function bridge aggregation, unrelated/multiple caller contexts, graph-owner withdrawal across independent DFGs, general subject nomination/normalization, arrays, nested members, bit slices, branch/phi-sensitive memory evidence, and layout selection remain open. See the current checkpoint in the [test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md) and [execution report](../../tasks/2026-10-07_00-49-40_complete-hypothesis-system-integration.md).

## 15. Preserve DFG identity when optional operation links are absent (2026-10-07 UTC)

A focused existing `HypothesisStore.StructFieldQueriesMergeAcrossFunctionsWithoutCrossingScopeOrCallerContext` check found that the exact DFG NodeRef row no longer matched its checked report. The generated-versus-fixed diff showed only the DFG identity embedded in the NodeRef subject changed. The cause was the newly added `referencedOperation` serialization: encoding `"referencedOperation": null` for every ordinary value changed the canonical JSON (and therefore every new DFG content ID), even for functions with no internal `iop` references.

The encoder now omits this optional field when there is no operation link, preserving legacy canonical bytes and IDs for ordinary values. A resolved `iop` reference is still serialized and remains identity-bearing. The synthetic preserved-entry fixture was also brought up to the new graph contract by assigning its `INDIRECT` pseudo-value to the exact CALL operation ID rather than relying on raw pointer bits.

The deterministic identity test now asserts both codec cases. Focused validation passes: `build.bat core --test --gtest_filter=HighPcodeGraph.*:AbiCallEndpointBinding.*:AbiCallEndpointFieldAccess.*:AbiCallEndpointStructField.*` (14 tests), `build.bat runtime --test --gtest_filter=HypothesisStore.SameTypeBridgeWithdrawalPreservesAlternateAndUnrelatedRoutes:HypothesisStore.StructFieldQueriesMergeAcrossFunctionsWithoutCrossingScopeOrCallerContext` (2 tests), and the native F10 project test (1 test). The prior runtime golden failed twice before the fix (0.16 s and 0.08 s test time), then passed unchanged after the codec correction. The earlier core focused run also exposed the missing fixture link; the repaired 14-test group passes.

Existing immutable DFG rows created while null links were serialized are not rewritten; history migration/grouping remains pending. This change prevents new ordinary DFG exports from acquiring a compatibility-only identity change. Remaining history migration, broader F05 SameType aggregation, arrays/nested fields, bit slices, path-sensitive evidence, layouts, and remaining plan gates are still open.

## 16. Explicit SameType context composition for multi-call routes — 2026-10-07

The existing SameType traversal filtered every context-only relation against one `condition_context`. That was sufficient for a single F10 call but prevented a type-field query from crossing two supported static callsites in a chain such as A→B→C, because the A→B and B→C endpoint identities necessarily carry different contexts.

`SameTypeQueryOptions` and `StructFieldQueryOptions` now expose an explicit context-composition mode. Strict exact-context filtering remains the default. In composition mode the first contextual edge still has to match an explicitly requested starting context; later edges may use their own exact call contexts after the route reaches the shared stable type subject. Each proof route records one context per relation edge, along with its ordered relation IDs and accumulated guards/precision. Field candidates with their own nonempty context are included only when that context matches the root or appears on the retained proof route. Exact scope matching remains required.

Core and runtime regression tests were added for an A→B→C route with a separate decoy A→B call context. They verify default-mode isolation, exact starting-context selection, two-context route provenance, unrelated-field exclusion, guard/precision preservation, and wrong-scope exclusion. These tests seed supported relations and fields: they validate the query contract, not production inference across three native functions.

Still pending from F05: build a real three-function no-prototype fixture, publish both call endpoints from native graphs, prove query from A reaches C's native field through both independently derived relations, exercise multiple callers and owner withdrawal, and nominate/normalize stable function-entry subjects for broader collection. No F05 or full-project completion claim is made by the current query-level checkpoint.

## 17. Native F05 call-chain context composition — 2026-10-07

The query-level composition test exposed a second filter in `HypothesisReadView::related_types`: before the core route evaluator ran, the registry component collector discarded every context-bound relation whose context differed from the query's initial context. This made the core composition algorithm unreachable for realistic A→B→C evidence even though each individual edge was supported. The collector now includes all supported relations in the exact requested scope when composition is explicitly enabled; the core route evaluator still requires the first contextual edge to match the requested starting context and retains each later edge's exact context and relation ID. Default strict behavior remains unchanged. The same type-query span now records a bounded boolean indicating whether explicit context composition was requested.

The source-built no-PDB PE fixture now exports two root callers that share one middle function and one leaf. Each function accesses a different fixed field and forwards the same incoming pointer across its direct call. `ProjectRuntimeTest.NativeF05ComposesCallContextsAcrossThreeFunctions` decompiles the chain, verifies one exact pointer endpoint per callsite, checks the caller-side and callee-side SameType proofs at each boundary, and queries the leaf's contextual `+0x40` field from both roots. Each route retains four exact relation IDs and that root's own call context followed by the shared middle-to-leaf context. Substituting the other root's initial context must not reach the field. The complete output is fixed in [`runtime/project/tests/reports/f05-native-call-context-composition.md`](../../runtime/project/tests/reports/f05-native-call-context-composition.md).

Focused validation passed: core `SameType.*`, the runtime context-composition test plus the existing cross-function field-merge and bridge-withdrawal regressions, the native F05 integration test with two independent roots, and the F01/F10 fixture regressions. The new fixture verifies native inference and per-caller context isolation; the test-plan variants for alternate equality proofs, withdrawal on this native chain, zero-field members, bounded large components, durable nominated aggregates, and queries before any parameter/prototype remain pending.

## 18. Native F05 caller-specific withdrawal and replay — 2026-10-07 UTC

The native F05 project regression now withdraws the active support tag for root A's caller-side SameType relation after both callers have reached the shared leaf's `+0x40` field. A new snapshot no longer returns that field for root A, while root B still reaches it through its own context and the field hypothesis remains eligible from the leaf's independent access evidence. The previously pinned snapshot continues to return its original result. The test closes and reopens the project, then verifies the withdrawal and the independent root B route replay as expected.

The fixed report is [`runtime/project/tests/reports/f05-native-call-context-composition.md`](../../runtime/project/tests/reports/f05-native-call-context-composition.md), and the owning test is documented in [`runtime/project/tests/README.md`](../../runtime/project/tests/README.md). Focused `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeF05ComposesCallContextsAcrossThreeFunctions` passed after deliberately refreshing the report from inspected generated output. This closes the caller-side withdrawal variant for one native edge. At this checkpoint, callee graph-owner withdrawal, alternate proof survival, stable subject nomination, aggregate enumeration/completeness, and large-component budgets remained open.

## 19. Native F05 DFG-owner invalidation and replay — 2026-10-07 UTC

The same native call-chain regression now withdraws the last export support activation for the leaf DFG after verifying the independent caller-route withdrawal. In the new snapshot, the leaf DFG, its contextual `+0x40` field, the middle-to-leaf ABI endpoint, and the callee-side SameType relation all remain in immutable history but are no longer eligible. The root B field query can no longer traverse to the leaf candidate. A query pinned immediately before the withdrawal retains its original field result.

The project is closed and reopened after the DFG-owner withdrawal. Replay preserves the graph, field, endpoint, and relation records while keeping them ineligible, and the root B field query remains empty for the leaf field. The deterministic report is [`runtime/project/tests/reports/f05-native-call-context-composition.md`](../../runtime/project/tests/reports/f05-native-call-context-composition.md). The focused `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeF05ComposesCallContextsAcrossThreeFunctions` passed (12.60 seconds in CTest). This covers invalidation from one exact native DFG producer activation; F06's independent alternate graph-owner support for the same nominated field, graph replacement, and broader dependent-index/closure cases remain open.

## 20. Stable-subject field lift proof boundary — 2026-10-07 UTC

Added a narrow core rule for transferring one unguarded field candidate from subject X to an explicitly nominated stable subject such as `T_ROOT`, when an exact, unconditional pointee-level SameType proposition connects those subjects. The field's canonical identity is computed after subject replacement, and its record has no mandatory reference to either source DFG. Each source field plus its own SameType proposition yields a separate AND proof for the same field identity, so independent evidence is represented as OR alternatives by the existing registry.

The registry and project publication path now rederive this rule and reject missing, mistyped, guarded, contextual, wrong-scope, or content-mismatched premises before accepting the recipe. Runtime coverage gives X and W equal field observations on `T_ROOT`, confirms both proofs share one field ID, checks a mismatched X-field/W-binding pair and a forged store recipe are rejected, and withdraws X's two graph-export supports in turn before withdrawing W. A project integration test publishes one exact lift, rejects a forged destination offset without advancing revision, then closes/reopens and checks the accepted proof replays.

The first runtime test run exposed an incorrect assertion in the new fixture: withdrawal makes the lift recipe ineligible through its AND premises, but its explicit activation tag remains recorded in immutable support history. The assertion now checks the eligible recipe set, preserving the intended distinction between durable activation history and current derivability.

Focused validation passed: `build.bat core`; `build.bat runtime --test --gtest_filter=HypothesisStore.SameTypeLiftKeepsOneFieldAcrossIndependentDfgWithdrawal`; and `build.bat project --test --gtest_filter=ProjectRuntimeTest.SameTypeFieldLiftRejectsForgedConclusionAndReplays`. The F05/F10 project regression pair passed too. `format.bat core` and `format.bat runtime` passed. A broader project target build took about 63 seconds because the previous clean CMake target graph caused dependent modules to be rescanned/relinked; the incremental test run took about 18 seconds. The initial runtime lifecycle attempt failed only on the test assertion described above and passed after correction.

This is an F06 proof-storage and publication-validation slice, not the planned native inference integration. X and W are synthetic registry roots; the project test has one synthetic source and nomination. The native producer does not yet choose a durable shared subject from real ABI/caller evidence or automatically emit these lift recipes for multiple function graphs. F06 still needs native independent-graph convergence, exact reactivation with a new tag, owner invalidation and replacement cases, query deltas, node-tag behavior, and complete evict/reload/historical-view coverage. No broader plan-completion claim is made.

## 21. Native independent-graph field lift — 2026-10-07 UTC

`ProjectSession::derive_and_publish_struct_field_lifts` and its `ProjectFacade` wrapper now turn an explicit stable-subject binding into supported field hypotheses. The operation verifies that the supplied SameType relation is active, unguarded, context-free, pointee-level, and connects the exact source and destination in the same scope. It enumerates direct source fields through bounded subject-index pages, filters out guarded and call-context candidates, rederives each destination with the core lift rule, and commits all new records/recipes/activation tags against the same pinned revision. It refuses reflexive self-lifts and caps a single output at 4,096 candidates. Active repeats are idempotent; a later rerun after withdrawal uses a new revision-scoped activation tag.

The native project test uses production DFGs for `hypothesis_f01_entry_field` and `hypothesis_f10_callee`. Both produce unconditional width-four fields at `+0x18` on distinct function-entry subjects. The test explicitly supports two SameType bindings to one stable root, so this remains a nomination/lifecycle test rather than automatic SameType inference. The root field is one immutable ID with independent X/W recipes. Withdrawing all X source access tags leaves W support; withdrawing W too makes it ineligible; a new X activation restores it; project reopen restores that exact identity/tag. The test also checks repeated lift idempotency and an earlier pinned snapshot. Its golden is [`runtime/project/tests/reports/f06-native-independent-field-lift.md`](../../runtime/project/tests/reports/f06-native-independent-field-lift.md).

Focused validation passed: `build.bat core --test --gtest_filter=StructField.*` (all selected cases passed; CTest 0.13 seconds), `build.bat runtime --test --gtest_filter=HypothesisStore.SameTypeLiftKeepsOneFieldAcrossIndependentDfgWithdrawal` (1/1 selected test; CTest 0.16 seconds), and `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` (1/1 selected test; CTest 9.77 seconds). The first project run stopped at the expected missing-golden assertion after all scenario assertions passed; the full generated report was inspected before adding the baseline. An earlier compile attempt failed after 8.83 seconds because the activation type was incorrectly qualified as `core::HypothesisSupportActivation`; it was corrected to `core::events::HypothesisSupportActivation`. The final project build took about 42.6 seconds including configuration/rebuild and one 30-second command-runner continuation; CTest took 9.77 seconds. `format.bat core` passed twice (6.03 and 5.98 seconds), and `format.bat runtime` passed twice (9.09 and 9.14 seconds).

This advances explicit field nomination and independent native graph support, but does not close F06. Automatic same-type inference, an RPC/frontend nomination flow, incremental reruns for later fields, graph-owner invalidation/replacement in this scenario, node tags, aggregate deltas, eviction/reload, and historical branch views remain pending. It does not complete the larger integration plan.

## 22. Native F06 graph-owner withdrawal and support restoration — 2026-10-07 UTC

Extended `ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` to withdraw every active export activation of source X's exact native DFG after its independent W support has already been removed. The test checks that the DFG and its immutable records remain queryable in history while the graph, native field, explicit SameType binding, and nominated field all become ineligible through the exact owner closure. The body remains supported, and a snapshot pinned before withdrawal retains its earlier field result.

The test then activates the existing graph export recipe with a fresh causal tag. The same immutable DFG identity and all exact dependent field/binding/lift conclusions become eligible again; rerunning the lift publisher is an idempotent no-op. Closing and reopening the project preserves the restored graph support, the lifted field ID, and the prior source-field activation. This verifies native owner withdrawal and support restoration/replay. It does not represent changed graph content or a distinct graph-version replacement.

Validation: `format.bat runtime` passed twice (9.19 and 9.15 seconds). The first focused `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` built successfully and passed every scenario assertion, then failed only because the deterministic golden did not include the two new owner-lifecycle rows; the generated report was inspected and the baseline was deliberately updated. The focused project test then passed twice, including after adding an explicit complete-support-page guard (CTest 9.90 and 10.02 seconds). `git diff --check` and all F06 links in the task report, golden, plans, ledger, and test README passed. I replaced adjacent same-typed field-lift parameters with documented named evidence bundles; core tidy then stopped only at the MSVC module import error, with the parameter warnings gone. Runtime tidy remains blocked by missing generated `.obj.modmap` inputs for two helper sources.

Remaining F06 work includes native/automatic SameType inference and broad multi-source subject nomination, incremental relifts when fields arrive later, content-changing DFG/body replacement, exact graph eviction/reload, node tags, aggregate/read-set deltas, and historical branch views. The explicit RPC/frontend nomination slice is now implemented and is recorded in Section 24 and the latest test-plan checkpoint. F01–F28 coverage and full migration/scale gates remain open.

## 23. Typed field-lift request bundles — 2026-10-07 UTC

Core field-lift derivation and validation now receive named `StructFieldLiftEvidence` and `StructFieldLiftValidation` bundles rather than adjacent same-typed parameters. The bundles keep non-owning references valid for the duration of the synchronous call, clarify each proof role, and avoid copying large hypothesis records. Core, registry, project, and tests use the updated API; the core domain README documents the lifetime contract. The change removed clang-tidy's easily-swappable-parameter warnings.

Focused validation passed: `build.bat core --test --gtest_filter=StructField.*`; `build.bat runtime --test --gtest_filter=HypothesisStore.SameTypeLiftKeepsOneFieldAcrossIndependentDfgWithdrawal`; and `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject:ProjectRuntimeTest.SameTypeFieldLiftRejectsForgedConclusionAndReplays`. Both project cases passed. Core/runtime tidy still cannot complete because clang-tidy lacks the MSVC `.ifc` import and two generated `.obj.modmap` files. This cleanup does not change the remaining F06 or overall plan gaps.

## 24. Explicit user-nominated stable type through RPC and Hypothesis List — 2026-10-07 UTC

The Hypothesis List now offers an explicit type-name action for a selected eligible StructField. The backend validates the bounded, trimmed name, creates a deterministic versioned type subject, stages an empty-premise user SameType assertion, and lifts every currently supported unconditional field from the selected source subject in the same revision. A per-action operation ID makes the request retry-safe; repeating the same action adds no revision, while a distinct stale-revision action is rejected without changing project state. This is a user declaration and does not infer equality from matching registers, offsets, or ABI slots.

The production RPC integration test covers the native no-PDB F01 field, successful nomination, same-action retry, stale-command rejection, unchanged revision after rejection, and visibility of the named-subject field in the list. Core tests cover deterministic stable-subject identity and invalid names. The frontend contract types, extension and Webview response validators, write notification, Hypothesis List action, human-readable named-type row summary, and associated tests were added. The frontend implementation is in the sibling checkout; the test ledger links to it from the backend workspace.

Validation passed: focused core stable-name test (1 CTest entry); focused RPC integration filter (3/3 selected CTest entries, including native nomination); contracts build; Webview and extension typechecks; targeted Webview tests (27/27), extension tests (36/36), targeted ESLint, and Prettier check. The RPC wrapper's test run passed but its final publish step could not replace the root backend executable because a live RPC backend held a DLL open; a second isolated run used an incorrect `RECODE_SOURCE_ROOT` and failed backend fixtures for the missing SLA under the temporary path. No root backend was stopped. Runtime tidy exited successfully while skipping 204 module consumers; core tidy could not parse MSVC `.ifc` modules. Exact invocations, durations, and failure classification are in the current task report.

Remaining F06 work is native SameType inference for unrelated roots, multi-source UI convergence, content-changing graph/body replacement, node-level support tags, aggregate/read-set deltas, graph eviction/reload, and historical branch views. Later direct field evidence is now lifted automatically when it enters the project event lane; the explicit nomination slice does not close the remaining F06 cases or the broader F01–F28, migration, semantics, and scale gates.

## 25. Incremental lift for fields arriving after a user nomination — 2026-10-07 UTC

`ProjectSession::publish_hypothesis_events` now recognizes newly introduced unconditional StructField propositions. Before committing the input batch, it queries the scoped SameType component for that field's exact pointee source, retains only direct one-relation routes with exact precision and empty context/guards, and derives one destination field plus one AND recipe per active binding. Those derived events are appended after the source proposition and its producer proof, so the source field, lift, and support activation commit together. Existing source field identities need no extra lift when only another support recipe is added: the lifted proof depends on the source proposition's grounded eligibility. Lift-derived fields are excluded from re-triggering the rule, avoiding unbounded transitive propagation and accidental cycles.

The SameType component query is capped at 4,096 states and 32 routes per target for this publisher. An incomplete component or output beyond the bounded budget rejects the whole incoming field batch before event append; a partial type component cannot be presented as complete. Contextual, guarded, approximate, transitive-only, or wrong-scope relations do not create a direct lift. The existing project span records the bounded incremental-lift count.

`ProjectRuntimeTest.NewlyPublishedFieldIsLiftedThroughExistingUserNomination` creates one user-named relation, publishes a second exact source field later, and verifies the named-subject field has the exact source-field and SameType premises. The expected six event sequence positions account for three source events and three lift events in the same ordered commit. It is a focused synthetic project-event test; production native graph field publishers call this same boundary. The existing native independent-field and forged-lift project regressions also pass unchanged.

Validation passed: `format.bat runtime`; `build.bat project --test --gtest_filter=ProjectRuntimeTest.NewlyPublishedFieldIsLiftedThroughExistingUserNomination`; and the combined filter `ProjectRuntimeTest.NewlyPublishedFieldIsLiftedThroughExistingUserNomination:ProjectRuntimeTest.SameTypeFieldLiftRejectsForgedConclusionAndReplays:ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` (all selected project scenarios passed). The first implementation attempt queried the generic hypothesis subject index, which does not index SameType edges by endpoint; replacing it with the pinned relation-aware query fixed discovery. A later assertion initially selected the source-side field returned through route traversal instead of the lifted destination; requiring the deterministic `user-type.v1:` subject corrected the test. Detailed command failures and timings are in the task report.

Still open: automatic SameType inference between unrelated native subjects, changed graph/body replacement, node-level tags, aggregate/read-set deltas, graph eviction/reload, historical branches, larger-component performance tests, and remaining F01–F28 and global scale/migration gates.

## 26. Multi-source user-nominated field convergence through RPC and Hypothesis List — 2026-10-07 UTC

The native no-PDB RPC integration test now exercises the same per-row `hypothesis/field/nominate` operation the Hypothesis List sends for two separate native function bodies. It first names the unconditional F01 entry field at `+0x18`, then selects F10's separate unconditional entry field at the same offset and width and nominates it with the same stable type name. The two source fields have distinct IDs and source subjects. The destination `+0x18` field keeps its original stable ID and gains a second independent proof recipe; it is not duplicated. F10's `+0x20` field is also lifted as a distinct conclusion. The test inspects direct explanations to verify each `+0x18` recipe cites the exact field from one source DFG.

The F10 list also contains an endpoint/call-context interpretation at `+0x18`; the nomination fixture explicitly filters to the unconditional exact source candidate. This protects the rule that a user type name does not erase call context. A Webview regression selects two field rows sequentially, performs both actions with the same type label, and verifies that the second request uses the refreshed list revision and a distinct operation ID.

Validation passed: `$env:RECODE_BUILD_DIR=$env:TEMP\recode-hypothesis-multisource; .\build.bat rpc_debugger --test --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` (1/1 CTest entry, 16.58 seconds test time) and `pnpm --filter @recode/webview test -- tests/hypothesisListViewer.test.tsx` (7/7, 1.57 seconds Vitest time). `pnpm exec eslint webview/tests/hypothesisListViewer.test.tsx` and scoped Prettier passed. The first isolated compile found a test-only unavailable helper; the next run correctly rejected F10's context-specific field; selecting only the unconditional field resolved the fixture selection. The default RPC build stopped while copying a DLL held by the running backend, so the focused test used the documented `RECODE_BUILD_DIR` override and did not disturb that process.

This closes sequential multi-source convergence through the actual RPC and list action contract. It does not add bulk multi-select, infer SameType automatically, or close F06. Changed graph/body replacement, node-level support tags, aggregate/read-set deltas, graph eviction/reload, historical branches, large-component budgets, and the remaining integration/test-plan cases remain open.

## 27. F06 alternate field proof survives full native DFG-owner withdrawal — 2026-10-07 UTC

The native independent-field project regression now removes every export activation for X's exact DFG while W's equal `+0x18` field remains supported. X's graph, X-owned source field, and X-to-root SameType binding become ineligible, while the one shared root field remains eligible through W's independent recipe. The test checks that the surviving proof names W's exact source-field proposition and that a view pinned before the withdrawal still retains the prior X graph.

The same X graph recipe is reactivated with a fresh causal tag. Its stable graph ID returns, but the previously withdrawn X field-access activation remains withdrawn. The scenario then withdraws W, verifies the root field becomes ineligible, reactivates X field evidence, and continues through the existing final DFG-owner withdrawal, fresh-tag restoration, and close/reopen replay checks. The full generated/fixed report diff contained only the two new verified lifecycle rows; the golden was updated deliberately after reviewing the diff.

Validation passed: `.\format.bat runtime`; the first isolated `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` (1/1, CTest 10.56 seconds) passed the new assertions and failed only because the reviewed golden lacked those rows; after updating the golden, the same focused command passed (1/1, CTest 10.02 seconds). The isolated build directory avoided interfering with a running backend. No production runtime behavior changed.

Still open under F06: automatic SameType inference, content-changing graph/body replacement, node-level tags, aggregate/read-set deltas, cold graph eviction/reload, and historical branch views. F07–F28, broader migration/authority-cut coverage, large-component/performance gates, and final full-project validation also remain open.

## 28. Complete field-query read-set fingerprint groundwork - 2026-10-07 UTC

A complete `struct_fields` query now returns a versioned SHA-256 fingerprint over the exact target, effective scope and condition context, discovered field propositions, their active recipes/activation tags, and the SameType routes and live relation proofs used to reach them. Page offsets/limits are excluded so all pages from one complete query share the same token. The implementation uses length-framed canonical components and bounded serialization; incomplete traversal or fingerprint-budget exhaustion marks the query incomplete and omits the token. Telemetry records availability and token length only, not the digest.

`HypothesisStore.StructFieldQueriesMergeAcrossFunctionsWithoutCrossingScopeOrCallerContext` now checks stable page fingerprints, scope/context separation, field addition, SameType support change with an unchanged field set, proof withdrawal restoration, field-support withdrawal, and absence of a token on state-budget truncation. The focused isolated runtime test passed after reviewing and correcting two test-fixture interactions: the first added an extra row to the report golden; the next leaked into caller-context views because the fixture was context-free. The final fixture uses its own caller context and leaves the established golden unchanged.

This supplies a deterministic registry read-set primitive for future reconciliation, but does not implement aggregate/layout hypotheses, read-set deltas, dependency scheduling, or stale-descendant invalidation. F06 still requires graph/body replacement, node-level tags, graph eviction/reload, historical branch semantics, broader automatic SameType inference, and scale coverage; F07-F28 and the final broad validation gates remain open. See the active [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md) and [focused runtime test notes](../../runtime/tests/README.md).

## 29. Typed partial aggregate foundation - 2026-10-07 UTC

Added `TypeAggregateHypothesis.v1` with a bounded canonical payload containing a stable nominated subject and exact sorted StructField hypothesis IDs. The first schema permits partial, non-overlapping structure candidates only. Complete enumeration claims, unions, guarded/contextual fields, overlapping ranges, and fields from another subject or scope are rejected. Field-set identity is independent of each field's active support recipe; the initial support derivation requires the exact member set, so ordinary grounded-support rules invalidate the aggregate when any required field loses eligibility and restore it when that field is supported again.

Validation now crosses the event codec, registry admission/replay, derivation validator, and project pre-append boundary. The project test verifies malformed membership and forged recipe attempts do not advance the revision, while a valid aggregate is retained and remains queryable after close/reopen. New core tests cover canonical identity, exact membership, repeated creation, unsupported completeness, and unsafe candidates. The codec and integrity implementation live in [`core/domain/type_aggregate.cppm`](../../core/domain/type_aggregate.cppm) and [`core/domain/type_aggregate_validation.cpp`](../../core/domain/type_aggregate_validation.cpp); focused tests are registered in [`core/tests/CMakeLists.txt`](../../core/tests/CMakeLists.txt).

Focused validation passed: `build.bat core --test --gtest_filter=TypeAggregate.*:CoreEventTest.AggregateEventRequiresTypedPartialPayloadAndExactFieldOwners`; `build.bat runtime --test --gtest_filter=HypothesisStore.PartialTypeAggregateRequiresExactSupportedFieldSet`; and `build.bat project --test --gtest_filter=ProjectRuntimeTest.PartialAggregateRequiresExactFieldsAndReplays`. The API was changed to documented request bundles after clang-tidy flagged adjacent, easily-swapped parameters. Formatting passed for core and runtime. `tidy.bat runtime --check` exited successfully while skipping 204 MSVC module consumers. `tidy.bat core --check` remains blocked by clang-tidy's inability to import MSVC `.ifc` modules (`recode.core.struct_field` and `recode.core.type_aggregate`); MSVC builds compiled those units and their consumers. `git diff --check` passed.

This does not implement LAYOUT-01 through LAYOUT-08. The producer does not yet assemble an aggregate from F05's three-function `struct_fields` result; independent SameType-route recipes, enumeration-only freshness, aggregate delta events, scheduler-driven stale refresh, aggregate RPC/UI actions, conditional variants, extent/alignment rules, and selected declaration integration remain open. In particular, the existing field-query fingerprint includes active support routes and must not be treated as a completeness-only token. See [`HYPOTHESIS_TEST_LEDGER.md`](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), which records `LAYOUT-00` as passing and keeps the end-to-end cases pending.

## 30. F05 query-to-aggregate publication — 2026-10-07 UTC

Added a project/facade operation that reads every page of one revision-pinned `struct_fields` query, checks total/page/fingerprint consistency, and publishes one partial aggregate with the exact unconditional same-scope field set. Cross-subject fields now require exact unguarded pointee SameType route premises; route alternatives become separate sufficient recipes for the same root-plus-field-set aggregate ID. The route-combination budget fails closed before event append. The proof-sensitive `struct_fields` fingerprint is returned to the caller for diagnostics and is excluded from aggregate and recipe identity. The publisher emits bounded OTel span attributes and a structured success log without high-cardinality IDs.

`ProjectRuntimeTest.ThreeFunctionAggregateRequiresSameTypeRouteAndReplays` now exercises a fixed root, three source subjects, a chain route plus an independent shortcut, forged missing-route rejection before revision advance, multiple sufficient recipes, idempotent repeat publication, and reopen replay. `ProjectRuntimeTest.PartialAggregatePublisherCollectsAllFieldPages` covers 257 fields across the 256-row page boundary. A core route test also verifies project-wide SameType evidence can support a resource-scoped aggregate.

Focused validation passed: `format.bat core` (6.02 seconds); `format.bat runtime` (9.22 seconds); `build.bat core --test --gtest_filter=TypeAggregate.*:CoreEventTest.AggregateEventRequiresTypedPartialPayloadAndExactFieldOwners` (1/1 CTest, 0.07 seconds test, 17.28 seconds command); `build.bat runtime --test --gtest_filter=HypothesisStore.PartialTypeAggregateRequiresExactSupportedFieldSet:HypothesisStore.SameTypeAggregateRoutesRemainIndependentSufficientRecipes` (1/1 CTest, 0.09 seconds test, 14.75 seconds command); and `build.bat project --test --gtest_filter=ProjectRuntimeTest.ThreeFunctionAggregateRequiresSameTypeRouteAndReplays:ProjectRuntimeTest.PartialAggregatePublisherCollectsAllFieldPages` (1/1 CTest entry containing both cases, 9.87 seconds CTest, about 33.8 seconds command including one runner continuation). `tidy.bat runtime --check` exited 0 in 7.28 seconds but skipped 204 MSVC module consumers. `tidy.bat core --check` exited 1 in 7.10 seconds because clang-tidy cannot import the required MSVC `.ifc` modules; no source diagnostic identified a new issue. `git diff --check` passed; Git printed its usual LF-to-CRLF normalization warnings.

The first project compile caught invalid structural comparison of `HypothesisRecord`; the checks now compare stable ID, canonical key, and immutable identity. One assertion initially expected exactly two route recipes, while the pinned component exposed five valid route unions; it now asserts the intended multiple-alternative contract. The first 257-field run exposed that pagination never advanced `StructFieldQueryOptions::offset`; the publisher now updates it before each page request, and the full multipage case passes. A PowerShell inspection command also used the unavailable `Tail` alias and was immediately rerun with `Select-Object -Last`.

This closes only a portion of `LAYOUT-01/02`. Enumeration-only freshness and stale-layout deltas (`LAYOUT-03`), proof invalidation scheduling, aggregate RPC/UI actions, explicit unions/variants, extent/alignment/bitfield representation, and selected declaration integration remain open. No full-project build/test or frontend test was run in this checkpoint; the goal remains active.

## 31. Enumeration-only field fingerprint groundwork - 2026-10-07 UTC

`StructFieldQueryPage` now carries two bounded query tokens. The existing `read_set_fingerprint` remains proof-sensitive and changes when active field recipes, SameType routes, or route activations change. The new `enumeration_fingerprint` includes the exact target, effective scope/context, composition mode, and sorted immutable field proposition identities, but excludes support and route details. Adding/removing an eligible proposition changes the enumeration token; support-only changes leave it stable. Both are page-independent. Truncated traversal withholds both, while serialization limits are tracked independently. OTel reports bounded result categories and token availability without logging the digest.

`HypothesisStore.StructFieldQueriesMergeAcrossFunctionsWithoutCrossingScopeOrCallerContext` passes with assertions for page stability, target/scope/context separation, support-only SameType changes, field addition, last-support removal, and traversal truncation. The existing project publisher still creates only partial aggregates and consumes the proof-sensitive token; enumeration-based completeness identity, durable membership deltas, and stale-aggregate invalidation are not implemented. `LAYOUT-03` therefore remains open, with its registry token prerequisite now covered.

The existing partial aggregate publisher's `LAYOUT-01/02` integration regressions also passed after the query-page contract change: `ProjectRuntimeTest.ThreeFunctionAggregateRequiresSameTypeRouteAndReplays` and `ProjectRuntimeTest.PartialAggregatePublisherCollectsAllFieldPages` passed together in the focused project CTest target.

## 32. Complete aggregate freshness and stale-claim invalidation - 2026-10-07 UTC

Complete structure candidates now carry a validated `enumeration_fingerprint` alongside their exact field membership. The complete aggregate ID changes when the field enumeration changes; the corresponding support recipe also includes that token. Partial candidate encoding and identities remain unchanged, and proof-support route changes remain in derivation identities rather than the completeness token.

`ProjectSession::derive_and_publish_complete_struct_aggregate` reads every page from a pinned field query and fails closed if any enumerated candidate is unsupported, conditional, approximate, out of scope, missing an exact SameType route, or otherwise omitted. Project preflight compares the candidate's exact field IDs and token with the current query before append. It repeats currentness validation for both recipe-bearing and activation-only support retries, and rejects a complete claim batched with field or SameType support changes. `struct_aggregate_currentness` reports partial/current/stale/unavailable on one captured revision. Adding a newly supported field reachable from a complete candidate's fixed root withdraws the candidate's active recipe tags in the same atomic commit. Newly supported SameType edges currently trigger conservative invalidation of complete candidates in their resource scope because staged graph topology may expand multiple roots. The immutable stale record remains in history; a refreshed candidate receives a new identity. A prior partial aggregate remains independently eligible.

Core tests validate complete token encoding/decoding, malformed token rejection, complete versus partial identity, and rejection of a guarded member even with a valid-shaped token. `ProjectRuntimeTest.CompleteAggregateBecomesStaleWhenNewFieldAppears` keeps the first two field supports active, adds a third, verifies the old complete claim becomes stale/ineligible while the prior partial remains eligible, rejects stale reactivation both with its record and through an activation-only retry without advancing revision, refreshes a distinct complete identity, and checks replay after reopen. Existing three-function route and multi-page aggregate tests also pass.

Focused validation passed: `build.bat core --test --gtest_filter=TypeAggregate.*:CoreEventTest.AggregateEventRequiresTypedPartialPayloadAndExactFieldOwners` passed twice during the checkpoint (final command: 9.54 seconds; CTest 0.14 seconds). The focused project currentness test passed alone (19.05 seconds command; CTest 0.48 seconds), then the final filter with `CompleteAggregateBecomesStaleWhenNewFieldAppears`, `ThreeFunctionAggregateRequiresSameTypeRouteAndReplays`, and `PartialAggregatePublisherCollectsAllFieldPages` passed (37.5 seconds command including one runner continuation; CTest 10.34 seconds). `format.bat core` and `format.bat runtime` passed. `tidy.bat runtime --check` exited 0 while skipping 204 MSVC module consumers; `tidy.bat core --check` remains blocked by clang-tidy's MSVC `.ifc` import limitation. `git diff --check` passed with the repository's line-ending normalization warnings.

This is the first end-to-end LAYOUT-03 slice, not full layout lifecycle completion. Support-loss membership deltas, precise relation-edge invalidation, every analyzer replacement path, scheduler-driven refresh, RPC/UI actions, variants/unions, extent/alignment/bitfields, and selected declaration integration remain open. `LAYOUT-04` through `LAYOUT-08`, the broader F01-F28 plan, full project/frontend validation, and overall goal completion remain pending. See the [test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md), [integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), and [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md).

## 33. Precise invalidation for newly supported SameType routes - 2026-10-07 UTC

Complete aggregate invalidation no longer treats every new SameType proposition in a resource scope as a membership change. The publication lane compares newly supported exact, unconditional pointee relations with each complete aggregate's currently reachable component. It closes over every eligible relation staged in the same batch, including a chain whose edges arrive in an order requiring another closure pass. The traversal is bounded at 4,096 staged relation records per aggregate; exceeding the bound conservatively retires the potentially affected candidate without copying the oversized relation set. A bounded OTel span attribute records how many aggregate evaluations used that fallback, without exposing subjects or relation IDs. A disconnected relation in the same scope leaves the aggregate eligible and current. If the new closure reaches a subject with a currently supported or same-batch unconditional field, the aggregate's support is withdrawn atomically. If the pinned root query is incomplete, invalidation remains conservative.

`ProjectRuntimeTest.CompleteAggregateInvalidationTracksNewTypeReachability` tests both sides of this contract: an unrelated supported edge must not change currentness, then a reverse-ordered two-edge chain and a new field in one publication must stale the old aggregate. `ProjectRuntimeTest.CompleteAggregateBecomesStaleWhenNewFieldAppears` remains a direct-field regression. The test and user-facing plan document these expected outcomes.

Focused validation passed: `format.bat runtime` (9.32 seconds on the final pass); `$env:RECODE_BUILD_DIR = Join-Path $env:TEMP 'recode-hypothesis-multisource'; .\build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteAggregateInvalidationTracksNewTypeReachability:ProjectRuntimeTest.CompleteAggregateBecomesStaleWhenNewFieldAppears` (1/1 CTest entry containing both selected GoogleTests, 0.60 seconds test time and 0.71 seconds CTest time); `tidy.bat runtime --check` (7.09 seconds, two compatible translation units analyzed and 204 module consumers skipped); and `git diff --check` (0.16 seconds; existing LF-to-CRLF warnings only).

This sharpens one LAYOUT-03 lifecycle edge, but does not complete it. Field support-loss lifecycle behavior, all producer/replacement paths, durable membership delta events, scheduled refresh, aggregate RPC/UI exposure, LAYOUT-04 through LAYOUT-08, remaining F01-F28 acceptance scenarios, and full project/frontend validation are still open. The overall integration goal remains active.

## 34. Aggregate build/currentness RPC and Hypothesis List actions - 2026-10-07 UTC

The backend now exposes revision-bound `hypothesis/aggregate/build` for partial and complete-known-field proposals and read-only `hypothesis/aggregate/currentness` for partial/current/stale/unavailable checks. `hypothesis/field/nominate` returns the durable type subject so a caller can follow nomination with an aggregate action. The service methods are routed and classified by write/read semantics, documented in the RPC API, and instrumented with bounded spans/result attributes. Frontend contracts and response validators were added in the extension and Webview; the Hypothesis List offers readable partial and complete-known-field actions and checks currentness for the chosen aggregate.

The production RPC integration regression covers a named type with overlapping field observations, missing expected revision, an invalid completeness mode, an unknown aggregate identity, and unchanged revision after overlap rejection. Project/facade tests cover successful partial/complete publication and currentness, while Webview tests cover the successful action flow and status presentation. An attempted positive RPC assertion on the shared F01/F10 nominated type failed safely because its complete query includes overlapping alternatives; isolating the F10 field under a separate display name did not remove the overlapping observations in that scope. Those speculative assertions were removed. The native fixture therefore remains a negative RPC test until a compatible non-overlapping fixture or LAYOUT-04 alternative representation is added. No width is selected and no union is fabricated.

Validation passed: the focused final command `build.bat rpc --test --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` completed successfully (3/3 selected CTest entries; the RPC integration entry passed in 16.00 seconds and the full command took about 57 seconds). Earlier in this checkpoint, an experimental success expectation failed on the real fixture's overlap contract; after removing that incorrect assumption, the focused regression passed. One initial build attempt exited during parallel module compilation because `debugger_worker_main.cpp` could not find the concurrently generated `sleigh_runtime` BMI; an immediate retry generated the BMI and built the target. The existing focused facade/currentness filters, frontend contract build, typechecks, targeted frontend tests, formatting and runtime tidy results are recorded in the task execution report.

This closes the initial RPC and explorer wiring for aggregate candidates, not all LAYOUT or integration work. A successful production RPC build using compatible field evidence, overlap alternatives/explicit unions, support-loss and producer-wide deltas, scheduler refresh, extent/alignment/bitfield validation, selected-layout integration, remaining F01-F28 scenarios, and broad final validation remain open. The overall integration goal remains active.

## 35. LAYOUT-04 explicit field-alternative selection - 2026-10-07 UTC

Partial aggregate creation now accepts an optional exact field-hypothesis subset from the same revision-pinned query. The project publisher validates each selected identity is unique, bounded, present, supported, unconditional, in-scope, and has an exact route; a conflicting chosen set still fails before append. The aggregate identity is derived from the exact selected field set, while unselected field hypotheses and their support remain intact. The RPC accepts `fieldHypothesisIds` only for partial claims and requires a nonempty bounded array. The Hypothesis List displays checkboxes for eligible field rows after type nomination, seeds the selected source field, and submits only checked IDs for partial proposals; complete-known-field claims continue to describe the full pinned enumeration.

`ProjectRuntimeTest.PartialAggregateExplicitlySelectsConflictingAlternatives` chooses either of two overlapping widths with one shared non-overlapping field, checks distinct aggregate IDs and preserved field eligibility, and rejects missing and duplicate IDs without revision changes. The real F01/F10 RPC test retains collect-all overlap rejection and additionally verifies positive selected-subset publication, idempotent replay, empty-array rejection, and rejecting a subset on complete claims. The Webview regression verifies selecting multiple rows sends the sorted exact IDs for partial proposals and omits them from the complete claim.

Focused validation passed: `build.bat project --test --gtest_filter=ProjectRuntimeTest.PartialAggregateExplicitlySelectsConflictingAlternatives` (one CTest entry, 0.55 seconds); `build.bat rpc --test --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` (3/3 CTest entries, 17.40 seconds total); `pnpm --filter @recode/webview typecheck`; `pnpm --filter @recode/webview test -- hypothesisListViewer.test.tsx` (8/8); `pnpm --filter @recode/contracts build`; `pnpm --filter recode-vscode typecheck`; `pnpm --filter recode-vscode test -- tests/backendClient.test.ts` (the package script runs the full extension suite, 149/149); `format.bat runtime`; and `tidy.bat runtime --check` (2 translation units processed, 204 MSVC module consumers skipped). The full task report records durations, failed first attempts, and process reflection.

This closes only the explicit subset-selection portion of LAYOUT-04. It does not add an explicit union member-group representation or prove consumer support for overlapping unions/vector spans. LAYOUT-05 through LAYOUT-08, lifecycle deltas and scheduler refresh, other F01-F28 scenarios, live extension/RPC/Grafana checks, and full-plan validation remain open; the overall goal is active.

## 36. Caller-declared union-member groups for partial layouts - 2026-10-07 UTC

Partial structure candidates can now represent an explicit group of overlapping field interpretations as alternatives occupying one union slot. The group is part of the immutable aggregate payload and identity, and each member must be in the selected field set. Validation rejects groups on complete enumeration claims, duplicate or unknown members, groups with fewer than two fields, different starting offsets within one group, and any actual overlap that is ungrouped or spans multiple groups. Overlap alone continues to reject; the Webview sends a group only after the user enables the explicit grouping control. The UI summary names the count of user-declared union slots while retaining the partial-evidence label.

The project publisher and `hypothesis/aggregate/build` RPC accept bounded group arrays only for partial proposals. The RPC validates that every group member is part of the caller-selected subset and reports a bounded group count. Tests cover canonical group identity and sorting, acceptance of explicit same-offset alternatives, rejection of malformed and incomplete groups, field support preservation, RPC request validation, and the Hypothesis List opt-in and summary. The current UI action sends one group containing the selected fields; combining that group with other non-overlapping fields or submitting multiple independent groups in one action needs additional UI support.

Focused validation passed: `.\build.bat core --test --gtest_filter=TypeAggregate.*` (1/1 CTest entry, 0.31 seconds CTest time); the focused project alternative-selection test (1/1, 0.52 seconds CTest time); the RPC field nomination/aggregate filter (3/3 selected CTest entries, 16.51 seconds total CTest time); Webview typecheck and focused tests (34/34); extension typecheck and tests (149/149); contracts build; core/runtime formatting; runtime tidy; Prettier; and backend/frontend `git diff --check`. Core tidy still exits unsuccessfully because clang-tidy cannot resolve the MSVC module imports `recode.core.struct_field` and `recode.core.type_aggregate`; an unnecessary value-copy warning in the touched aggregate validator was fixed before the final run.

This completes an explicit representation slice of LAYOUT-04 only. A positive same-offset real-binary RPC fixture, union-group freshness for complete claims, materialization into a selected `DataTypeDescriptor` behind consumer capability checks, vector-span evidence handling, support-loss deltas, scheduler refresh, and LAYOUT-05 through LAYOUT-08 remain open. The overall hypothesis-system integration objective remains active.

## 37. Multiple explicit union slots in one partial proposal - 2026-10-07 UTC

The Hypothesis List can now combine several explicit same-offset union slots with ordinary selected fields in one partial proposal. After the user opts in, selected eligible StructField rows are partitioned by their exact canonical byte offset; offsets with at least two selected members become explicit groups, while singleton offsets remain ordinary fields. Group arrays are offset-ordered and member IDs are sorted for deterministic requests. Before opt-in, the computed groups only determine whether the explicit control can be offered; no union interpretation is sent or persisted. Malformed or truncated field previews stay ungrouped, so the existing backend overlap validation remains authoritative and rejects unsupported collisions.

`builds multiple explicit union slots alongside ordinary selected fields` verifies the list sends two same-offset groups, includes a separate ordinary field in the selected set, and displays the accepted group count. `builds multiple deterministic union groups and leaves singleton fields ungrouped` verifies exact grouping, offset ordering, member ordering, and exclusion of an unselected same-offset row. The existing selected-alternatives UI regression now verifies no union option is offered for selected fields at distinct offsets.

Focused validation passed: `pnpm --filter @recode/webview test -- hypothesisListViewer.test.tsx hypothesisGraphPresentation.test.ts` (13/13 tests, 2.98 seconds Vitest time); `pnpm --filter @recode/webview typecheck` (5.48 seconds); `pnpm exec eslint` for the four changed Webview source/test files (37.6 seconds); Prettier check for those files; and backend/frontend `git diff --check`. The first Prettier check found formatting differences after the implementation; `pnpm exec prettier --write` corrected them and the final check passed. No backend or protocol contract changed in this checkpoint.

This resolves the one-group UI limitation recorded in checkpoint 36. LAYOUT-04 still needs a positive same-offset real-binary RPC fixture, complete-union freshness, selected-layout materialization/capability checks, vector-span handling, and broader acceptance cases. LAYOUT-05 through LAYOUT-08, producer-wide lifecycle deltas, scheduler refresh, remaining F01-F28 scenarios, and full-plan validation remain open; the integration goal remains active.

## 38. Positive native same-offset union RPC coverage - 2026-10-07 UTC

The isolated no-PDB hypothesis fixture now exports an uncalled function that performs volatile four-byte and eight-byte reads at the same `param_1 + 0x50` displacement. The production RPC integration confirms native analysis preserves these as two distinct StructField propositions backed by the same DFG. After one field is nominated under a user-named type, the test selects both exact lifted field IDs and verifies an ungrouped overlap is rejected without a revision change. The same exact selection succeeds when the request explicitly lists one union-member group; the response records two fields and one caller-declared slot, currentness remains `partial`, and replay returns the same aggregate ID without revision growth. A deterministic generated-report contract was reviewed and added at [`../../runtime/rpc/tests/reports/explicit-union-rpc.md`](../../runtime/rpc/tests/reports/explicit-union-rpc.md).

The first focused run compiled the fixture and backend and reached the final report comparison; it failed only because the new golden baseline was not yet present. The generated report was inspected and checked in as the baseline. The final command `build.bat rpc --test --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` passed all 3 selected CTest entries; the RPC integration entry passed in 16.41 seconds and total CTest time was 16.59 seconds. `format.bat rpc` and `format.bat analyzer` completed successfully (88 and 175 files processed). `tidy.bat runtime --check` completed successfully with two compatible translation units analyzed and 204 module consumers skipped; `tidy.bat analyzer --check` completed successfully but analyzed zero production translation units because its 172 module consumers were skipped and the changed fixture is classified as test data. `git diff --check` passed; Git printed only the repository's existing LF-to-CRLF normalization warnings.

This closes the missing positive same-offset real-binary RPC case for LAYOUT-04. Complete-union freshness, selected-layout materialization/capability checks, vector-span consumers, support-loss deltas, producer-wide invalidation, scheduler refresh, LAYOUT-05 through LAYOUT-08, remaining F01-F28 acceptance scenarios, and full-plan validation remain open; the integration goal remains active.

## 39. Complete union membership freshness through project, RPC, and Hypothesis List - 2026-10-07 UTC

Complete structure candidates now accept explicit union-member groups while retaining their full pinned field enumeration. The project publisher verifies that group members occur in that query and that every overlap is covered by one same-offset group. Complete aggregate identity and union support recipes bind the group to the enumeration fingerprint; adding another eligible field makes the old candidate stale, withdraws its support, and requires a refreshed identity. RPC continues to reject `fieldHypothesisIds` on complete requests. The Hypothesis List now submits its caller-selected union groups with the complete action while leaving the field subset out of the request. Ungrouped-overlap diagnostics include the conflicting offsets and widths.

`TypeAggregate.ExplicitUnionMemberGroupRecordsOverlapWithoutAutomaticInference` now proves the complete payload and its enumeration-bound recipe in addition to partial identity. `ProjectRuntimeTest.CompleteAggregateBecomesStaleWhenNewFieldAppears` starts with a complete candidate containing a two-member group, adds a third width at that offset, confirms stale withdrawal and rejection of old support reactivation, then refreshes with all alternatives grouped. The native RPC fixture verifies partial and complete ungrouped rejection without revision growth, grouped publication, partial/current currentness, and idempotent retry. The complete query contains four field hypotheses: the two +0x50 alternatives and two ordinary fields. The Webview regression verifies its complete request includes both explicit union groups and omits `fieldHypothesisIds`.

Focused checks passed: core aggregate tests; project complete-freshness test; the production RPC integration test (including its deterministic updated report at [`../../runtime/rpc/tests/reports/explicit-union-rpc.md`](../../runtime/rpc/tests/reports/explicit-union-rpc.md)); Webview `hypothesisListViewer.test.tsx` (9/9); Webview typecheck; core/runtime formatters; runtime clang-tidy check; and backend/frontend `git diff --check`. Core clang-tidy still fails before analyzing the two touched C++ translation units because it cannot resolve the MSVC module imports `recode.core.struct_field` and `recode.core.type_aggregate`; the captured output is [`../../build/core-tidy-check.log`](../../build/core-tidy-check.log). A project test build initially found a narrowing conversion in the test helper, which was corrected; two intermediate RPC runs exposed the full-query field count and required complete group membership, and the final RPC run passed. The first golden mismatch was inspected and deliberately updated before the passing rerun.

This closes complete-union freshness for LAYOUT-04 across core, project, RPC, and Hypothesis List. Selected-layout materialization and capability checks, vector-span consumers, support-loss deltas and producer-wide lifecycle coverage, automatic scheduling/refresh, LAYOUT-05 through LAYOUT-08, remaining F01-F28 cases, and broad full-plan validation remain open. The overall integration goal remains active.

## 40. Complete-layout invalidation on field and SameType support loss - 2026-10-07 UTC

The pinned hypothesis query can now resolve a durable support activation tag to its immutable derivation. `SoftwareModelProjection::preview_hypothesis_events` clones the current registry and applies a proposed typed batch without appending it, exposing the same grounded support closure the projection would publish. During direct StructField or SameType support withdrawal, `ProjectSession` uses that preview to compare affected complete layouts against their updated enumeration before commit. Withdrawing one of multiple independent field assertions preserves the field and complete layout; withdrawing the final field assertion changes membership and adds withdrawals for all active complete-layout recipes in the same durable event commit. The same mechanism uses the premise-to-dependent index to locate layouts whose exact SameType route is withdrawn, then withdraws those layouts when the preview loses a field. The preview fails closed when the bounded membership query cannot be established. Replay preserves both field/route loss and aggregate staleness.

`ProjectRuntimeTest.CompleteAggregateWithdrawsOnlyAfterFieldLosesLastSupport` covers alternate-tag preservation, final-tag invalidation, currentness, eligibility, aggregate activation tags, and close/reopen replay. `ProjectRuntimeTest.CompleteAggregateWithdrawsWhenSameTypeRouteLosesSupport` covers a field from another subject, direct route-premise indexing, membership loss, withdrawal, and replay. The final focused command `build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteAggregateWithdrawsOnlyAfterFieldLosesLastSupport:ProjectRuntimeTest.CompleteAggregateWithdrawsWhenSameTypeRouteLosesSupport:ProjectRuntimeTest.CompleteAggregateBecomesStaleWhenNewFieldAppears:ProjectRuntimeTest.CompleteAggregateInvalidationTracksNewTypeReachability` passed all four cases in its one selected CTest entry (1.10 seconds test time, 1.26 seconds CTest time). The earlier focused field-only build/test also passed. `format.bat core` and `format.bat runtime` passed; the final `tidy.bat runtime --check` passed while skipping 204 MSVC module consumers; `git diff --check` passed. `tidy.bat core --check` still fails because clang-tidy cannot parse the two production module consumers that import MSVC `.ifc` modules, matching the existing tool limitation.

This covers direct field and exact SameType route support loss, not complete producer-wide lifecycle handling. Loss through graph/body mandatory-owner cascades, producer replacements across all assertion types, scheduled refresh/republication, selected-layout materialization, vector spans, LAYOUT-05 through LAYOUT-08, remaining F01-F28 cases, and full-project validation remain open. The overall integration goal remains active.

## 41. Complete-layout support loss through transitive producer ownership - 2026-10-07

Complete-layout invalidation now follows the registry dependency graph from every staged support withdrawal, traversing both required-owner children and premise-dependent conclusions. It finds complete TypeAggregate candidates transitively and continues through their descendants, then compares each candidate's field membership against an isolated preview of the full event batch. If alternate proof support keeps the same enumeration, the layout stays supported; if an upstream owner withdrawal removes a field, all active complete-layout support tags are withdrawn in the same commit. The traversal validates stable pagination and fails before append if either the unique proposition or traversed-reference count exceeds 8,192. The publication span records bounded closure, reference, and candidate counts.

`ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss` covers producer root → mandatory-owner child → field premise → complete aggregate, same-commit tag withdrawal, alternate producer proof preservation, immutable records, pre-withdrawal pinned reads, stale currentness, and close/reopen replay. The first test run failed because the fixture omitted an activation for its derived field recipe; the fixture was corrected. The focused group reran direct field-loss, SameType route-loss, membership-addition, new-reachability, and real native DFG-owner tests: six selected GoogleTest cases passed in one CTest entry (11.63 s GoogleTest, 11.76 s CTest; command 39.5 s). After adding alternate producer proof assertions, the new test passed again standalone (0.36 s GoogleTest, 0.53 s CTest; command 21.5 s). `format.bat runtime` passed three times, formatting 206 files each run; `tidy.bat runtime --check` passed three times, analyzing two compatible translation units and skipping 204 MSVC module consumers; the final `git diff --check` passed, with only repository line-ending normalization warnings.

## 42. Durable producer/scope publication-set replacement foundation - 2026-10-07

Added a bounded, versioned `HypothesisProducerPublicationSet` event containing a stable producer namespace, semantic version, exact scope, read-set fingerprint, and the complete activation set. Its codec canonicalizes derivation order, rejects duplicate/empty outputs and activation-tag reuse, and derives an event idempotency key from exact content. The runtime registry now remembers the last completed set by producer/scope, retains identical live tags, requires fresh tags for new outputs, rejects foreign or stale tags and scope mismatch, and withdraws only omitted activations owned by that producer/scope. Empty completion is explicit. Projection staging and replay apply this transition to a cloned store; `ProjectSession` requires the caller's expected revision to match the pinned query, rejects duplicate producer/scope replacements in one batch, and previews the full set before append so validation failure cannot retire the previous set.

`CoreEventTest.ProducerPublicationSetRoundTripsCanonicalOutputAndRejectsDuplicates` and `ProjectRuntimeTest.ProducerPublicationSetReplacementIsScopedAndReplayable` cover the event codec, `{A,B} → {A,C}`, unchanged A activation, user/other-producer support for B, separate scope, empty set, pre-append cross-scope rejection, exact idempotent retransmission, and close/reopen parity. The active query's event-backed registry reconstructs the producer index during replay; a separate persistent lookup index is not implemented.

This is the first durable producer replacement primitive, not scheduler completion integration. `AnalyzerDescriptor`/`AnalyzerInput`/`AnalyzerOutput`, producer completion/cancellation status, relevant partition read-set comparison, WorkKey coalescing/backpressure, stale-input retries, multi-writer completion ordering, and analyzer-free replay instrumentation remain pending. These limits are recorded under §14 of the [integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), INC-05/07 in the [test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md), and the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md).

Initial focused validation: `build.bat core --test --gtest_filter=CoreEventTest.ProducerPublicationSetRoundTripsCanonicalOutputAndRejectsDuplicates` passed (1/1 CTest entry; 21.77 s command duration). The first project build exposed one old test visitor that treated the new variant as withdrawal; after updating that visitor, `build.bat project --test --gtest_filter=ProjectRuntimeTest.ProducerPublicationSetReplacementIsScopedAndReplayable` passed (1/1 CTest entry; 23.16 s command duration). Formatting passed for core (197 files, 10.15 s) and runtime (206 files, 13.79 s); broader focused regression, tidy, and final diff checks are still pending at this checkpoint.

This closes one synthetic transitive owner-loss case for LAYOUT-03, not producer replacement deltas or the full lifecycle. Content-changing graph/body replacement, node-tag cascades, scheduler refresh/republication, aggregate read-set deltas, graph eviction/reload, historical branches, dependency-budget exhaustion coverage, selected-layout materialization/capability checks, vector spans, LAYOUT-05 through LAYOUT-08, remaining F01-F28 cases, and broad final validation remain open. The full integration goal remains active.

## 43. Producer replacement enters complete-aggregate support-loss lifecycle - 2026-10-07

The first producer-set implementation removed omitted activations inside the registry reducer, but the complete-aggregate invalidation path only discovered support loss from explicit `HypothesisSupportWithdrawal` events. The session now obtains active old derivation/tag pairs for the exact producer/scope from the pinned hypothesis query. It appends the producer-set event first so the registry can validate retained activation identity, then records idempotent ordinary withdrawals for omitted live tags. Existing bounded owner/premise traversal and projection preview therefore invalidate affected complete aggregates in the same commit; alternate evidence that preserves the field enumeration keeps the aggregate active. The session records a bounded omitted-output count in its publish span and emits an info log when outputs are retired.

The project lifecycle regression now seeds both root proofs through completed producer sets. Removing one producer output preserves the field and complete aggregate through the alternate proof. Removing the final output makes the owned observation, field, and complete aggregate ineligible and withdraws the aggregate activation in the same commit. Reopening reconstructs the stale result. The test also checks that the pinned query returns exactly the active prior publication outputs and that omitted outputs disappear from the replacement index.

An initial project test run caught two defects in the first bridge attempt: a synthetic withdrawal placed before the replacement let a changed activation tag bypass the retained-output check, and the lifecycle fixture still activated its primary root with a raw event instead of a producer set. Moving synthetic withdrawals after the set reducer restored the tag-churn rejection, and the fixture now uses actual publication sets. `ProjectRuntimeTest.ProducerPublicationSetReplacementIsScopedAndReplayable`, `ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss`, and `ProjectRuntimeTest.CompleteAggregateInvalidationTracksNewTypeReachability` passed together (3 GoogleTest cases in one CTest entry; 0.75 seconds test time, 0.87 seconds CTest time; focused build command approximately 30.2 seconds). An earlier run of the same group failed the tag-churn and aggregate-loss assertions before these fixes.

Final formatting passed with `format.bat runtime` (206 files; 10.96 seconds) and `format.bat core` (197 files; 7.05 seconds). `tidy.bat runtime --check` passed in 7.81 seconds, analyzing two compatible translation units and skipping 204 MSVC module consumers. `tidy.bat core --check` exited 1 in 7.28 seconds because clang-tidy could not resolve MSVC `.ifc` module imports in existing core consumers, including the unrelated `recode.core.struct_field` and `recode.core.type_aggregate` modules. `git diff --check` passed in 0.11 seconds with only the repository's LF-to-CRLF normalization warnings.

This checkpoint connects producer output replacement to the existing LAYOUT-03 stale-aggregate lifecycle; it does not implement scheduler-originated complete sets. Analyzer completion/failure/cancellation gating, partition-version fingerprint validation and stale retries, WorkKey coalescing/backpressure, concurrent completed-run ordering, durable producer lookup indexes, graph/body replacement integration, selected-layout materialization, vector spans, LAYOUT-05 through LAYOUT-08, remaining F01-F28 cases, and full-plan validation remain open. The full integration goal remains active.

## 44. Completed legacy candidate publication integration - 2026-10-07

`AnalysisCoordinator` now supplies the pinned `IHypothesisQuery` and a mixed publication callback to `LegacyAnalysisAdapter`. For a successful default legacy profile that passes the existing full-profile completeness check, the adapter converts function-body/name candidates into typed events and one complete `HypothesisProducerPublicationSet` scoped to the stable artifact resource. Its read-set fingerprint frames artifact identity, decoder identity, profile version, and the canonical sorted analyzer set. Unchanged derivations retain their producer activation tags; newly emitted outputs receive tags tied to the run correlation. Selected/partial profiles keep their generic compatibility event path and cannot replace the prior complete set.

`ProjectSession::publish_analysis_batch` preflights ordinary drafts and typed hypothesis events together, then appends them under the existing commit lock in one event batch. The coordinator uses the lock-aware internal entry point because `ProjectSession::analyze` already owns that lifecycle mutex. Analysis start/end markers remain separate lifecycle commits. OTel exposes bounded producer-set and activation counts separately.

Coverage: `ProjectRuntimeTest.CompleteCandidateProfilePublishesAndReplacesAtomically` exercises `{alpha,beta} → {alpha,gamma}`, retained `alpha` activation, other-producer `beta` support, no ordinary-event prefix on invalid typed output, correlation, and reopen replay. `ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` exercises the real completed legacy profile, asserts a nonempty candidate publication set, then runs a selected partial profile and verifies the completed set is unchanged. Both passed in the final focused project run. Commands and prior iteration failures are recorded in the [task report](../../tasks/2026-10-07_11-28-19_analyzer-publication-integration.md).

Limitations: this producer owns only the legacy function-candidate output class, not native scheduler analyzer partitions. Per-analyzer `AnalyzerDescriptor`/`Input`/`Output`, relevant-index read-set validation, cancellation/failure injection through a scheduler-owned producer, stale retries, coalescing/backpressure, concurrent completion ordering, and a persisted producer index remain pending. Old generic `legacy-analysis:v1` support claims are not migrated or retired because their producer ownership cannot be distinguished safely. Keep the overall integration goal active.

## 45. Native scheduler typed output and pinned result guard - 2026-10-07

`AnalyzerResult` now transports typed hypothesis events in addition to ordinary mutation commands. `AnalysisScheduler` collects those events into `SchedulerReport` only after each triggered analyzer returns successfully against the same `AnalysisSnapshot::revision`. Invalid tasks and thrown task exceptions become bounded errors; a result tagged with another revision is rejected as stale. Parent or task cancellation after a result is computed rejects the run before it returns a report. If a later analyzer fails, no report is returned, so earlier accumulated producer events cannot reach the coordinator.

`AnalysisCoordinator` merges scheduler typed events with the legacy adapter's typed outputs and commits them with ordinary result facts through `publish_analysis_batch`. OTel records bounded per-analyzer and aggregate typed-event counts.

Tests: `RuntimeInfrastructureTest.AnalysisSchedulerCarriesTypedHypothesisPublication`, `AnalysisSchedulerRejectsStaleAnalyzerRevision`, `AnalysisSchedulerDiscardsOutputWhenCancelled`, `AnalysisSchedulerRejectsInvalidTask`, `AnalysisSchedulerContainsTaskException`, `AnalysisSchedulerContainsAnalyzerException`, and `AnalysisSchedulerFailureDiscardsEarlierPublicationResults`; project integration was rerun after coordinator changes. Exact commands and durations are listed in the [scheduler contract task report](../../tasks/2026-10-07_11-56-16_analyzer-scheduler-output-contract.md).

Limitations: the scheduler still has no dedicated `AnalyzerInput` partition/read-set type, producer namespace/version descriptor, completion/budget status, partial-delta policy, stale relevant-index retry, WorkKey coalescing, or externally wired cancellation source. The revision equality check is conservative and global; it is not a substitute for precise relevant-read-set validation. Keep the overall hypothesis-system goal active.

## 46. Native producer identity and read-set binding - 2026-10-07

`AnalyzerDescriptor` now declares an optional stable producer namespace and semantic version as a pair; the registry rejects half-specified producer metadata and captures the descriptor for scheduler execution. `AnalyzerResult` carries an input read-set fingerprint. Before it adds any typed proposals to `SchedulerReport`, `AnalysisScheduler` validates every completed producer set against the captured descriptor and requires its persisted read-set token to equal the result token. Wrong-owner/version sets and mismatched/empty tokens fail closed, preventing them from reaching the project publisher or replacing a prior complete set.

Coverage: `AnalysisSchedulerCarriesTypedHypothesisPublication`, `AnalysisSchedulerUsesRegisteredProducerDescriptorSnapshot`, `AnalysisSchedulerRejectsForeignProducerPublication`, `AnalysisSchedulerRejectsProducerVersionMismatch`, `AnalysisSchedulerRejectsUnboundProducerReadSet`, and `AnalyzerRegistryValidatesGraph`. The focused runtime group passed; formatting passed for core and runtime. Exact command and duration are listed in the [checkpoint task report](../../tasks/2026-10-07_12-12-33_analyzer-partition-freshness.md).

This is output consistency, not read-set freshness: the analyzer supplies one opaque fingerprint and the scheduler only checks that the event repeats it. Typed partition inputs, recomputation against current partition versions, safe acceptance across unrelated project revisions, stale retries, completion/budget status, partial-delta rules, WorkKey coalescing/backpressure, and external cancellation remain open. Continue the overall integration goal.

## 47. Analyzer completion and budget-incomplete output gate - 2026-10-07

`AnalyzerResult` now reports `complete`, `partial`, or `budget_incomplete`. The scheduler exposes output commands, affected entities, and hypothesis events only for a complete result. A partial or budget-limited run keeps its diagnostics, adds a warning explaining that output was discarded, and cannot reach the coordinator's producer replacement path. This protects the last complete producer set from an incomplete enumeration that would otherwise look like missing output.

`RuntimeInfrastructureTest.AnalysisSchedulerDiscardsIncompleteProducerOutputs` covers both partial and budget-incomplete results with both an ordinary mutation and a completed producer-set proposal. The focused runtime group passed; exact command and duration are recorded in the [checkpoint task report](../../tasks/2026-10-07_12-22-33_analyzer-partition-currentness.md).

Currentness investigation found `ProjectSession::analyze_impl` holds the session mutation mutex across `AnalysisCoordinator::run`, while the analysis snapshot retains a pointer to the mutable projection. The current API therefore cannot safely interleave unrelated commits and validate against changed partition state. A genuinely pinned project read view is a prerequisite for that concurrency contract. Typed partition keys, commit-time currentness, stale retries, marked partial deltas, and numeric budget reporting remain open; continue the overall plan.

## 48. Revision-pinned analyzer project query (2026-10-07)

Added `IProjectQuery::pinned_snapshot()` and implemented it in
`SoftwareModelProjection`. It copies query-visible rows and clones the
hypothesis store under the same shared lock, so both ordinary queries and
hypothesis queries retain one revision after later commits. `AnalysisCoordinator`
now gives that snapshot to native analyzers and the legacy adapter, and rejects
a snapshot revision that differs from the project lifecycle revision.

`RuntimeInfrastructureTest.ProjectQuerySnapshotPinsAllModelReadsToOneRevision`
checks a captured view after a subsequent listing commit: the old view keeps
its revision and one-instruction result, its hypothesis query has the same
revision, and the live projection advances to two instructions. Focused build
and test results are in the task report.

This does not make the `PeImage` memory provider or `SleighService` decoder
immutable, and the session lock remains held during analysis. Explicit typed
partition read tokens, currentness validation, stale retries, coalescing, and
safe unlock/relock behavior remain pending. The full integration goal is still
open.

## 49. Canonical typed analyzer read set (2026-10-07)

Replaced `AnalyzerResult.input_read_set_fingerprint` with a typed
`AnalyzerReadSet` that carries exact immutable hypothesis identities and
semantic partition reads. Each partition names a stable family and key, carries
the observed content token, and declares whether enumeration was complete. The
core contract canonicalizes both collections independent of caller order,
rejects duplicate IDs/keys, incomplete entries, empty/oversized fields, unknown
kinds, and over-budget read sets, then computes a versioned SHA-256 aggregate.
The scheduler requires a declared read for any output and at least one complete
partition for completed producer sets, then recomputes the digest and requires
the event to carry exactly that value. OTel reports only the bounded total read
item count.

`RuntimeInfrastructureTest.AnalyzerReadSetFingerprintIsCanonicalAndComplete`
checks partition and exact-ID order invariance, content sensitivity, duplicate
rejection, and incomplete partitions. Scheduler tests verify outputs cannot
escape without typed reads and a completed collection cannot be authorized by
exact IDs alone. `AnalysisSchedulerRejectsUnboundProducerReadSet` and existing
producer identity/version cases now bind their event token to the typed
read-set digest.

This does not validate provider-supplied content tokens against the current
project partitions. Commit-time read-set currentness, negative-dependency
subscription, stale retry, `AnalyzerInput` construction, and WorkKey
coalescing remain open; see [INC-16](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-16-canonical-typed-analyzer-read-sets).

## 50. Project-backed analyzer read-set currentness (2026-10-07)

Added `runtime/analysis/read_set_currentness.cppm`. Before native scheduler
output reaches publication, `AnalysisCoordinator` now checks exact hypothesis
IDs against a fresh pinned hypothesis query and recomputes tokens for
`hypothesis_subject` and canonical `function_candidate_set` partitions. The
subject token is enumerated through bounded 64-row pages with stable subject,
offset, total-count, and unique-ID-order checks; it does not materialize the
project's global eligibility set. Its digest includes candidate identity,
canonical meaning-bearing identity, and current grounded eligibility. It
detects both added propositions and support changes; the function-candidate
token is restricted to body candidates for the exact resource, address space,
and entry. Candidate count and canonical bytes have fixed upper bounds.
Unsupported provider families fail closed with an actionable diagnostic. The
serialized session lock remains held, so no provider is claimed to have
snapshot semantics it does not provide.

Integration testing exposed an existing scheduler contract violation in the
read-only `EntryMaterializationAnalyzer`: it copied every current function ID
into `affected_entities` even though it emitted no entity mutation. The
scheduler correctly rejected that undeclared output. The analyzer now keeps
its materialization check and empty-input diagnostic but no longer republishes
unchanged input rows as affected output.

Coverage added/extended:

- `RuntimeInfrastructureTest.AnalyzerSubjectPartitionCurrentnessTracksMembershipAndEligibility` verifies candidate addition, missing exact-ID rejection, and support-driven eligibility change.
- `RuntimeInfrastructureTest.FunctionCandidatePartitionCurrentnessTracksCandidateMembership` verifies that adding a second body alternative invalidates the previously observed candidate set.
- `RuntimeInfrastructureTest.AnalyzerReadSetCurrentnessRejectsUnsupportedPartitionFamily` verifies provider families without an adapter fail closed.
- Scheduler tests continue to reject outputs with no declared read set and to bind producer publication to the canonical read-set digest.
- `ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` verifies a real complete legacy-analysis run succeeds through the built-in scheduler after the read-only analyzer stops labeling inputs as output.

The focused runtime and project filters pass. Commands, durations, earlier
failed attempts, formatting and tidy outcomes are recorded in the
[checkpoint task report](../../tasks/2026-10-07_12-50-09_analyzer-readset-currentness.md).
Currentness adapters for project-model rows, struct-field enumeration,
SameType, call-targets, artifact memory, and decoder configuration remain open.
Stale work currently fails without automatic retry; WorkKey scheduling and
explicit budget counters remain open; the session lock must stay held until
all reads have currentness/snapshot semantics. See [INC-17](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-17-project-backed-analyzer-read-set-currentness).

## 51. Exact project-model row currentness (2026-10-07)

Added canonical versioned project-model partition keys for exact function-entry
and instruction-address reads. `IProjectQuery` exposes a provider-backed row
fingerprint contract; the default fails closed. `SoftwareModelProjection`
implements it by serializing every query-visible field from the exact row and
hashing the bounded representation. Absent rows have distinct tokens, so
inserting a previously missing function or instruction invalidates a negative
read. Unrelated rows do not change an exact row's token. The row serialization
budget is 256 KiB.

`AnalysisCoordinator` now captures one fresh pinned project query before
publication and validates exact hypothesis IDs, supported hypothesis
partitions, and exact project-model rows against that same revision. The
project mutation lock remains held because memory and decoder providers still
lack snapshot/currentness semantics.

Coverage added:

- `RuntimeInfrastructureTest.ProjectModelFunctionPartitionTracksExactRowAndIgnoresUnrelatedRows` checks absence, insertion, function content changes, unrelated instruction commits, and pinned snapshots.
- `RuntimeInfrastructureTest.ProjectModelInstructionPartitionTracksExactRowContent` checks absence, unrelated address isolation, instruction insertion, and assembly-content changes.
- `RuntimeInfrastructureTest.ProjectModelPartitionKeysAreVersionedAndCanonical` checks round-trip and rejects malformed/non-canonical scope keys.
- Existing subject/function-candidate currentness and unsupported-family tests passed in the same runtime filter.

Validation: `build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.ProjectModelFunctionPartitionTracksExactRowAndIgnoresUnrelatedRows:RuntimeInfrastructureTest.ProjectModelInstructionPartitionTracksExactRowContent:RuntimeInfrastructureTest.ProjectModelPartitionKeysAreVersionedAndCanonical:RuntimeInfrastructureTest.AnalyzerSubjectPartitionCurrentnessTracksMembershipAndEligibility:RuntimeInfrastructureTest.FunctionCandidatePartitionCurrentnessTracksCandidateMembership:RuntimeInfrastructureTest.AnalyzerReadSetCurrentnessRejectsUnsupportedPartitionFamily` passed after the module-interface visibility issue in the new fingerprint module was corrected. Full command timing and the failed first build are in [checkpoint report 51](../../tasks/2026-10-07_13-13-58_project-model-read-currentness.md).

Broad project-model enumeration, struct-field, SameType, call-target,
artifact-memory, and decoder currentness remain unsupported. Stale work still
rejects without retry; per-analyzer input materialization, numeric budget
counters, WorkKey coalescing, and safe lock release remain pending. The full
integration goal remains open. See [INC-18](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-18-exact-project-model-row-currentness) and
[checkpoint 51 in the integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#exact-project-model-row-currentness-checkpoint-2026-10-07-utc).

## 52. Struct-field read currentness (2026-10-07)

Added canonical, versioned StructField query partition keys and two explicit
currentness modes. Membership-only reads use the existing enumeration token:
they ignore proof-strength changes but detect supported field additions and
removals. Evidence-sensitive reads use the full read-set token, so active
recipes and SameType proof routes also invalidate prior analyzer output. Keys
retain the exact type/endpoint/DFG-node target, requested scope and context,
composition flag, and bounded traversal budgets. They omit page offset/size
because both provider tokens cover the complete logical query independent of
pagination.

The currentness adapter recomputes these tokens from the immutable hypothesis
query passed by the coordinator, checks the exact target and first-page shape,
and rejects missing tokens or incomplete/over-budget traversal. The coordinator
continues to use one fresh pinned project query and keep the mutation lock held.

Coverage added:

- `RuntimeInfrastructureTest.StructFieldPartitionKeysRoundTripTargetsAndIgnorePagination` checks all three target families and normalized page-independent keys.
- `RuntimeInfrastructureTest.StructFieldPartitionCurrentnessTracksMembershipAndProofChanges` verifies a support-only change preserves membership currentness but stales the proof-sensitive token, while adding another field stales membership.
- `RuntimeInfrastructureTest.StructFieldPartitionCurrentnessRejectsIncompleteTraversal` verifies a low SameType state budget cannot produce an accepted membership token.

Validation: `build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.StructFieldPartitionKeysRoundTripTargetsAndIgnorePagination:RuntimeInfrastructureTest.StructFieldPartitionCurrentnessTracksMembershipAndProofChanges:RuntimeInfrastructureTest.StructFieldPartitionCurrentnessRejectsIncompleteTraversal` passed, and direct execution confirmed 3/3 tests passed. Exact durations and the initial path-discovery error are recorded in [checkpoint 52](../../tasks/2026-10-07_13-30-06_struct-field-read-currentness.md).

SameType component, call-target, broad model, artifact-memory, and decoder
currentness remain unsupported. Stale work still rejects without automatic
retry; per-analyzer input materialization, numeric budget counters, WorkKey
coalescing, and safe lock release remain pending. The overall integration goal
is still open. See [INC-19](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-19-struct-field-read-currentness)
and [checkpoint 52 in the integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#struct-field-partition-currentness-checkpoint-2026-10-07-utc).

## 53. SameType component read currentness (2026-10-07)

Added canonical SameType query partition keys that preserve the exact source
occurrence and type level, scope, condition context, context-composition mode,
and both traversal budgets. The runtime currentness resolver reruns
`related_types` on the coordinator's pinned hypothesis query and hashes every
reachable occurrence and its deterministic proof routes, including relation
IDs and their per-edge contexts, guard expressions, and weakest precision.
Alternate support recipes for an already supported immutable relation leave
the token unchanged; adding a new reachable route changes it. Provider results
with malformed ordering/shape or incomplete traversal fail closed.

Coverage added:

- `RuntimeInfrastructureTest.SameTypePartitionKeysRoundTripExactQueryInputs` verifies the key round trip, exact inputs, and invalid-bound rejection.
- `RuntimeInfrastructureTest.SameTypePartitionCurrentnessTracksComponentRoutesAndSupport` checks duplicate support stability, route-sensitive token changes, stale read-set rejection, and final-support withdrawal.
- `RuntimeInfrastructureTest.SameTypePartitionCurrentnessRejectsIncompleteTraversal` verifies an exhausted state budget cannot claim a complete token.

Validation: the focused runtime build/filter passed with all three SameType
tests and all three StructField currentness regressions. Exact command timings,
formatting, tidy results, and workflow notes are in
[checkpoint 53](../../tasks/2026-10-07_13-45-52_same-type-read-currentness.md).

This closes SameType component currentness only. Call-target, artifact-memory,
decoder, broad model enumeration, stale retry, per-analyzer input
materialization, WorkKey scheduling, and safe lock release remain pending. See
[INC-20](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-20-same-type-component-read-currentness)
and [checkpoint 53 in the integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#same-type-component-currentness-checkpoint-2026-10-07-utc).

## 54. Call-target set currentness (2026-10-07)

Added a canonical CallTarget partition key containing the exact shared callsite
subject and required non-empty scope. The currentness resolver enumerates only
`CallTargetHypothesis.v1` rows for that subject and scope, preserving those
filters across every bounded page. It hashes complete immutable proposition
identity and grounded eligibility; alternative recipes leave the token stable
while target membership or eligibility changes stale old analyzer output.
Malformed pages, scope mismatches, changed totals, duplicate/order anomalies,
and budget exhaustion fail closed.

The direct-call project regression now publishes 65 same-entry body candidates
to cross the 64-row page boundary. It verifies scope-specific tokens,
replay-stable identity, alternate-recipe stability, invalidation after final
body support withdrawal, eligibility recovery under a new activation, and
growth after a new body candidate is published.
An adversarial pinned-query test returns 65 requested-scope rows plus a
same-subject row in another scope and asserts that page two retains the scope
filter, directly guarding the continuation-page regression.
The first project compile exposed MSVC's default COFF section ceiling for the
large integration module; the project test target now enables `/bigobj`. Two
subsequent test runs also caught page-size assumptions in the test helpers,
which now enumerate at the documented 64-item limit.

Validation passed: `build.bat runtime --clean --test
--gtest_filter=RuntimeInfrastructureTest.CallTargetPartitionCurrentnessRetainsScopeAcrossPages:RuntimeInfrastructureTest.CallTargetPartitionKeysRoundTripExactSubjectAndScope`
and `build.bat project --test
--gtest_filter=ProjectRuntimeTest.DirectCallTargetsPreserveBodyAmbiguityAndRejectForgedGraphBindings`.
The first clean runtime attempt exposed a test-proxy namespace error; the corrected incremental runtime command passed both cases.
Formatting passed. `tidy.bat core --check` remains blocked by two existing
missing-module diagnostics in `struct_field_validation.cpp` and
`type_aggregate_validation.cpp`; `tidy.bat runtime --check` remains blocked by
two missing MSVC `.obj.modmap` files in debuggee helpers. Exact attempts and
durations are recorded in [checkpoint 54](../../tasks/2026-10-07_14-05-17_call-target-read-currentness.md).

Broad project-model enumeration, artifact memory, decoder configuration,
automatic stale retries, per-analyzer input materialization, WorkKey
scheduling, and safe lock release remain open. The overall integration goal is
still in progress. See [INC-21](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-21-call-target-set-currentness)
and [checkpoint 54 in the integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#call-target-set-currentness-checkpoint-2026-10-07-utc).

## 55. Whole project-model collection currentness (2026-10-07)

Added canonical analyzer partition keys and pinned currentness fingerprints
for complete function, instruction, data-object, symbol, memory-region,
data-type, and type-file-binding collections. Canonicalization sorts by stable
row identity and includes query-visible row fields; content tokens do not use
the global project revision. An unrelated collection update therefore leaves
the read current, while additions, edits, removals, and membership changes in
the selected collection make it stale. Empty or duplicate identities and
collections over 4,096 rows, 256 KiB per row, or 16 MiB canonical bytes fail
closed. Collection fingerprint attempts emit bounded OpenTelemetry spans.

`RuntimeInfrastructureTest.ProjectModelEnumerationKeysAreVersionedAndCanonical`
checks each collection key. `ProjectModelEnumerationTracksMembershipAndScopedRowChanges`
covers per-collection additions, stable pinned snapshots, function/symbol edits,
and type removal's effect on generated-file membership.
`ProjectModelEnumerationRejectsOverBudgetCollectionsAndRows` exercises row,
count, and aggregate-byte limits. Provider paging and malformed-page
validation are now covered by checkpoint 56 below. Range-specific
instruction/reference queries, artifact memory, decoder configuration, stale
retry, per-analyzer input materialization, WorkKey scheduling, and safe lock
release remain open. See [INC-22](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-22-whole-project-model-collection-currentness)
and [checkpoint 56 in the integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#whole-project-model-collection-currentness-checkpoint-2026-10-07-utc).

## 56. Bounded project-model enumeration pages (2026-10-07)

Added `ProjectModelEnumerationPage` to the read-only project-query contract.
Pages have a 64-row maximum and carry the collection kind, requested offset,
and stable total. The shared validator rejects wrong kinds or row variants,
changed totals, invalid offsets, incomplete pages, and invalid page sizes.
Project-model fingerprints now consume pages in order and reject empty,
duplicate, or out-of-order identities while preserving the existing 4,096-row,
256 KiB row, and 16 MiB canonical-byte budgets. The over-count regression
confirms the provider copies only 64 rows before rejecting a 4,097-row result.

Map-backed collections page directly from the pinned projection maps. Function
enumeration also accounts for the hypothesis-backed body overlay: it bounds
registry records, proof links, and candidate rows to 4,096 work items, builds a
temporary address index, and returns only the requested function page. If the
overlay estimate exceeds the cap, currentness fails closed. An aggregate OTel
span remains around each fingerprint attempt; no per-row spans or
high-cardinality labels were added.

Added `RuntimeInfrastructureTest.ProjectModelEnumerationPagesAreStableAndBounded`
to cross the 64-row boundary and
`RuntimeInfrastructureTest.ProjectModelEnumerationPageValidatorRejectsMalformedResponses`
to exercise malformed page shapes. The over-budget case also checks the actual
provider page size. `pinned_snapshot()` itself still clones the full maps and
hypothesis registry; paging removes extra per-fingerprint vector copies but
does not make snapshot capture lazy.

Range-specific `instructions_in` and `references_from` currentness remain
open, as do artifact-memory and decoder snapshots, stale retry, per-analyzer
input materialization, WorkKey scheduling, and safe lock release.

## 57. Range-scoped project-model read currentness (2026-10-07)

Added canonical currentness keys for normalized inclusive instruction ranges
and exact `references_from` source addresses. The project query now serves these
collections as stable 64-row pages and enforces a 4,096-row work/result limit
before exposing any partial page. Range tokens bind the full range set and all
query-visible instruction fields; reference tokens bind the source and all
visible reference fields. Page validation rejects wrong row families, changed
totals, bad offsets, incomplete pages, out-of-scope results, duplicate
reference identities, malformed keys, and over-budget reads. Instruction pages
preserve address order and reference pages preserve the existing insertion
order. The projection emits one aggregate OTel span per fingerprint attempt.

`ProjectModelScopedPartitionKeysRoundTripAndRejectAliases` covers exact
canonical keys, including an empty range set. `ProjectModelInstructionRangeTracksMembershipContentAndIsolation`
checks negative-read invalidation, membership/content edits, unrelated-address
stability, pinned snapshots, and that an empty-range page/fingerprint stays
empty after an unrelated listing update. `ProjectModelInstructionRangePagesAreBoundedAndValidated`
crosses the page boundary and rejects changed totals.
`ProjectModelScopedPartitionPagesRejectOversizedQueries` checks the 4,096-row
ceiling for both page families. `ProjectModelReferencesFromCurrentnessIsAddressScoped`
checks negative currentness, scope filtering, page continuation from a
synthetic query context, and malformed row-family rejection.

The production projection currently has no reference mutation event; only
empty references can be published through committed history. Thus, populated
reference-page logic is unit-tested directly, but a production event-to-stale
read integration test remains open. The complete runtime test suite passed,
including the final five-test range-scoped filter. Core/runtime `clang-tidy` still cannot parse
MSVC module artifacts in two unrelated files each; see the task report for exact
paths and commands. Artifact-memory and decoder currentness, stale retry,
per-analyzer input construction, WorkKey scheduling, and safe lock release
remain pending. Overall plan progress remains incomplete.

Repository-wide validation after checkpoint 57: `build.bat all --test` built all
targets on an incremental retry, then passed 57/59 CTest targets. The two
failing targets were `core_domain_tests` (one HYP-GRAPH-ID-01 golden-report
mismatch) and `recode_runtime_rpc_tests` (eight source-map/prototype/type and
analyzer-fixture cases). These failures are outside the range-read checkpoint;
no later plan item was started. At the user's request, the single core failure
and all eight RPC failures were rerun in focused GoogleTest filters; all nine
reproduced. The RPC filter took 941 seconds. No full test suite was run after
that request. See the task report for exact test names, durations, and failure
evidence.

See [INC-23](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-23-range-scoped-project-model-currentness),
[checkpoint 57 in the integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#range-scoped-project-model-currentness-checkpoint-2026-10-07-utc),
and [task report 57](../../tasks/2026-10-07_15-15-09_range-read-currentness.md).

## 58. Native input currentness, materialized analyzer inputs, and stale retry (2026-10-09)

Artifact-content partitions now compare the stable resource identity, exact
source-byte SHA-256, byte size, PE format, loader options, and mapped-region
metadata. Decoder-configuration partitions compare language/compiler
selection with a versioned fingerprint of the exact compiled SLA bytes and
Sleigh adapter semantics. Missing or malformed identities still fail closed.
Focused tests cover changes in source bytes, loader mapping, compiled language
rules, and compiler selection.

`AnalysisScheduler` now builds an owning `AnalyzerInput` for every triggered
analyzer from its declared partitions. Whole function/instruction collections
arrive in validated bounded pages. The descriptor-aware overload remains
compatible with existing snapshot-based analyzers. Versioned WorkKeys include
analyzer semantic version, project/scope identity, and complete declared input
fingerprints. Trigger event payload and global revision do not change the key;
they schedule work, while reusable analyzers explicitly promise to depend only
on declared inputs. A bounded 256-entry in-memory cache remembers only
successful complete read-only results with no diagnostics, outputs, dynamic
hypothesis reads, or undeclared partitions. The cache retains no analysis
payloads and never reuses mutation or hypothesis proposals.

The project session releases its commit lane while native scheduler work is
running. After reacquisition the coordinator captures a fresh pinned query,
checks output read sets, and refreshes committed history for up to two native
scheduler retries when a declared input changed. The project retry regression
injects a function-state event during the unlocked callback and verifies the
first attempt receives an empty function collection while the second sees the
new function and publishes successfully.

Focused validation passed for `HypothesisIdentity.Sha256DigestMatchesKnownVectors`,
`PeLoaderServiceMemoryIdentity.FingerprintsSourceBytesAndMappingDeterministically`,
`SleighServiceConfiguration.FingerprintTracksCompiledLanguageBytesWithoutUsingPath`,
`SleighServiceConfiguration.RuntimeCacheRejectsChangedBytesWithRestoredTimestamp`,
both `RuntimeExternalInputCurrentnessTest` cases,
`AnalysisSchedulerInputContract.MaterializesAndReusesExactReadOnlyWorkKeys`,
and `AnalysisCoordinatorRetry.RefreshesNativeInputsAndRestartsFullProfileAfterUnlockedProjectChanges`.
The full project suite is still reserved for final validation per the user.

This checkpoint advances the runtime integration path but does not complete the
whole plan. Retry currently reruns all native analyzers instead of one stale
work item; in-flight WorkKey coalescing and durable cache are pending. The
legacy compatibility profile still runs while the commit lane is held.
Post-commit delta scheduling, generated reference producer state, the
remaining F00–F28 cases, and overall scale/replay/RPC/frontend gates remain
open. See [INC-24–INC-26](HYPOTHESIS_SYSTEM_TEST_PLAN.md#native-input-currentness-integration-checkpoints-2026-10-09),
[checkpoint 58 in the integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#native-hypothesis-input-integration-checkpoint-2026-10-09-utc),
and the current [execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 59. Bounded read-only in-flight WorkKey coalescing (2026-10-09)

`AnalysisScheduler` now admits one active leader per WorkKey for explicitly
reusable read-only analyzers. The bounded in-flight table retains at most 256
keys and only shared completion signals. Followers wait outside the worker
pool and cancel their own wait without cancelling the leader. The scheduler
marks a key reusable only after complete-result, exact-partition, no-output,
and no-diagnostic validation. Failed, cancelled, partial, extra-read,
diagnostic-bearing, or output-bearing results release the key as unsafe;
waiting callers retry as new leaders. Cache hits and in-flight joins have
separate bounded telemetry attributes and aggregate counts.

Focused coverage verifies concurrent duplicate coalescing, retry after a
failed leader, and follower-only cancellation. The command
`cmd /c build.bat runtime --test
--gtest_filter=AnalysisSchedulerInputContract.*` passed all four selected
GoogleTests; CTest reported 1/1 target in 0.39 seconds. The first compile
failed at MSVC C1128 in the consolidated runtime test module. Adding `/bigobj`
to the runtime test target resolved the section limit, and the focused build
then passed. Runtime test target documentation records the option.

The previous complete build/test pass, before this checkpoint, passed 59/59
CTest targets. No full suite was run after the coalescing change; the final
full suite remains reserved for the end of the integration work.

This checkpoint closes only read-only in-flight coalescing. Output-bearing
work is deliberately not shared. Durable work-cache entries, per-work-item
stale retries, post-commit delta scheduling, generated reference producer
state, moving the legacy compatibility pass out of the commit lane, and the
remaining F00–F28 plus replay/RPC/frontend/scale acceptance gates remain open.
The overall hypothesis integration goal is incomplete. See [INC-27](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-27-in-flight-coalescing-for-reusable-read-only-work),
[checkpoint 59 in the integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#in-flight-read-only-workkey-coalescing-checkpoint-2026-10-09-utc),
and the [execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 60. Listing-derived reference materialization (2026-10-09)

The production software-model reducer now materializes direct conditional and unconditional jumps, direct calls, and fallthrough edges from committed ListingStateChanged rows. Updating an instruction replaces only its generated flow-reference rows; rows from other producers are preserved. The same deterministic materialization runs during replay. Populated references_from tokens now change when an instruction's outgoing control flow changes and return to the same value after history rebuild.

SoftwareModelReferenceProjection.ListingFlowReferencesUpdateAndReplayDeterministically covers these row mappings, source-local replacement, another source's preserved edges, duplicate application, negative-to-populated reference partition currentness, and replay fingerprint equality. The clean focused project build/test passed; the incremental run after adding fingerprint assertions passed in 12.7 seconds, with CTest reporting 1/1 target in 0.20 seconds. The target graph changed for the new module, so the first command used build.bat project --clean; that clean build completed successfully and ran the initial focused case.

This closes listing-derived direct flow currentness only. Data/scalar references inferred by analyzer contexts are not committed into the software model, and scheduler-driven post-commit delta work remains open. No full suite has run after INC-27; final all-mode validation remains pending. See INC-28 in the test plan, the listing-reference checkpoint in the integration plan, the test ledger, and the current execution report.
## 61. Unlocked legacy compatibility analysis (2026-10-09)

AnalysisCoordinator now releases the ProjectSession commit lane around LegacyAnalysisAdapter::run. The adapter reads the pinned hypothesis view but has not declared typed semantic read sets, so the coordinator captures the input revision before releasing the lane and rejects the combined result if any event advances the revision before return. Concurrent project mutations remain available during this potentially long pass, but no compatibility output is committed from a stale revision. Closed-project and cancellation outcomes discard the result; adapter exceptions are contained; a stale compatibility result returns a conflict and leaves the project ready for a retry. ProjectSession also prevents a second analyze call from overlapping an active run.

AnalysisCoordinatorRetry.RefreshesNativeInputsAndRestartsFullProfileAfterUnlockedProjectChanges proves the native stale retry still observes function counts [0, 1], then injects a second function update while the legacy adapter is unlocked and verifies the coordinator reports conflict without a second publication. cmd /c build.bat project --test --gtest_filter=AnalysisCoordinatorRetry.* passed; CTest passed 1/1 target in 8.99 seconds.

This checkpoint uses a conservative whole-revision fence because legacy analyzers have no typed read declarations: even an unrelated event requires a new full analysis attempt. Per-analyzer legacy currentness and retry, post-commit deltas, output-bearing scheduler publication sets, remaining F00-F28 scenarios, and broad replay/RPC/frontend/scale validation remain open. The overlapping-analyze guard still needs a session-level concurrency regression. See INC-29 in the test plan, the integration plan checkpoint, the test ledger, and the execution report.

## 62. Native producer-set publication through the coordinator (2026-10-09)

The project coordinator test now carries a real native scheduler result containing an immutable hypothesis, exact derivation, and completed producer/scope publication set. The analyzer derives the set fingerprint from its complete declared function-enumeration partition. A concurrent function commit during native work makes the first result stale; the scheduler is retried from a fresh project query, and only the second output is accepted. The coordinator then validates the output read set again after reacquiring the commit lane, and the test publisher serializes the typed events alongside the completed output. A later mutation during the unlocked legacy profile rejects the combined output, while a third current analysis replaces the same producer/scope with the same stable output activation and a fresh read-set fingerprint. A projection rebuilt from the append-only event log recovers the output as eligible with one active producer activation.

`AnalysisCoordinatorRetry.RefreshesNativeInputsAndRestartsFullProfileAfterUnlockedProjectChanges` passed with `cmd /c build.bat project --test --gtest_filter=AnalysisCoordinatorRetry.*`; CTest passed one target in 8.54 seconds. The test first exposed that a completed producer set installs its activation itself, so the fixture no longer sends a separate activation event for a new output. An earlier compile attempt also caught misuse of `HypothesisRecord::create`, which returns the record directly; both issues were corrected before the passing run.

This closes a tested typed-output bridge from a descriptor-aware native analyzer through read-set validation, coordinator publication, replacement, and replay. No production native analyzer currently emits such a semantic set, and automatic post-commit scheduling, data/scalar reference producers, selected-layout materialization, selective per-item retry, and the remaining F00-F28/RPC/frontend/scale gates remain open. The full suite remains reserved for the end of implementation. See INC-30 in the [test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md), the corresponding [integration-plan checkpoint](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#native-producer-set-publication-through-the-coordinator-checkpoint-2026-10-09-utc), the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the [execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 63. Explicit aggregate-to-canonical-type materialization (2026-10-09)

An explicit aggregate candidate can now be materialized through the hypothesis RPC service into the canonical data-type event model and the existing generated C++ header. The user supplies the object extent and alignment, chooses supported meanings or explicit byte-array storage for unknown meanings, and groups every overlapping slot into a union. This delivers useful source and decompiler type integration without inventing object bounds or inferring a union from overlap.

Before writing, the project service revalidates each selected field's producer support against the latest query. A complete candidate also checks its field-enumeration token. Unrelated project writes after the viewer built its candidate are allowed only after this revalidation; the new canonical types commit at the latest pinned revision. If a selected member has gone stale, currentness reports stale and materialization conflicts. The project test covers both the unrelated type commit and selected-support withdrawal/retry; replay recovers the atomic canonical type batch.

The RPC integration now traverses candidate currentness, materialization, `type/get`, generated-header inspection, and an idempotent retry using a real same-offset native union fixture. Its first rerun failed after adding header-content assertions because the test retained a Windows input-file handle across the retry's replacement. Closing the stream fixed the test. `cmd /c build.bat rpc --test --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` then passed; CTest reported 3/3 registered entries in 24.43 seconds (the selected RPC integration target and two supporting patch-runtime entries). Core, project, and frontend focused checks also passed earlier in this slice.

This closes a selected-layout consumer path, not automatic layout inference. Vector/span evidence, production native semantic output sets, arbitrary post-commit refresh, remaining F00-F28 cases, broader replay/RPC/frontend/scale gates, and the final all-mode suite remain open. Full tests are still reserved for the end of implementation. See INC-31 in the test plan, the selected-layout checkpoint in the integration plan, the test ledger, and the execution report.

## 64. Typed currentness for promoted legacy output (2026-10-09)

The legacy adapter now returns a canonical `AnalyzerReadSet` for its promoted primary PE and Sleigh decoder inputs. The coordinator computes the source digest and size from the immutable `PeImage` already owned by the project session. The compatibility adapter reloads that path independently and rejects the run if its exact bytes or project artifact metadata differ; its legacy `AnalysisContext` also verifies its own loaded SLA digest matches the project's loaded decoder. The coordinator validates the returned typed partitions against a fresh project query and the original immutable providers before it merges legacy mutations or the complete candidate publication. The conservative project-revision fence remains active.

Completed candidate publication now stores `analyzer-readset-sha256-v1` and uses producer semantic version 2, bound to the effective options, completed analyzer set, and loaded decoder identity. The primary F01 integration case checks those version markers. A new replacement regression appends a parseable PE overlay after project load and confirms analysis returns a conflict with no completed producer activation. The `AnalysisContextDecoderIdentity` case checks loaded-byte provenance.

Focused validation: `cmd /c build.bat analyzer --test --gtest_filter=AnalysisContextDecoderIdentity.*` passed (build/test wall time 59.6 seconds, CTest 1.37 seconds across 31 filtered analyzer targets). `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` passed after temporary LF normalization of its CRLF checkout golden (19.9 seconds total, CTest 11.78 seconds); the original golden was restored and checked byte-for-byte. `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.LegacyCandidatePromotionRejectsReplacedPrimaryArtifact` passed (24.0 seconds total, CTest 1.47 seconds). `git diff --check` passes after removing one pre-existing trailing space exposed by the check.

This profile read set does not represent optional PDB/data-archive contents, split currentness by analyzer, or selectively retry stale legacy work. The global revision fence still rejects unrelated concurrent writes. The full suite has not been rerun after INC-27; optional external file inputs, production native semantic producer sets, automatic post-commit scheduling, remaining F00-F28 cases, and broader replay/RPC/frontend/scale gates remain open. See INC-32 in the test plan, the integration-plan checkpoint, the test ledger, and the execution report.

## 65. Automatic post-commit native delta scheduling (2026-10-09)

`ProjectSession` now installs a weak-capture EventBus subscription after durable replay and legacy import, building one stable trigger index from the registered native analyzer descriptors. Matching event envelopes enter a mailbox bounded by 4,096 events and 32 MiB of payload. Mailbox overflow discards the retained envelope copies and requests a full native refresh, keeping the recovery input bounded without losing causal coverage. Only one automatic worker drains the mailbox at a time; it coalesces up to eight native-only delta waves, and automatic run-state markers do not recursively trigger the current descriptor set. The coordinator passes a delta's original committed event batch rather than rereading complete history, and stale retry loads only events after the trigger watermark using the append log's sequence-indexed suffix read.

Worker queue saturation no longer makes commit callbacks wait or ordinarily drop the automatic task. The WorkerPool now accepts one additional bounded deferred lane, ordered by priority/sequence and promoted as main-queue slots open. Failed delta causes remain in the session mailbox. A newer matching trigger arriving during a failed wave schedules one follow-up attempt; a repeated failure without new cause does not spin. Hitting the eight-wave limit schedules the retained tail as a new bounded worker task. If both worker lanes are full, a warning is emitted and the next matching commit or successful manual full analysis retries the mailbox.

`ProjectRuntimeTest.CommittedTriggerEventsScheduleNativeDeltaAnalysisOnly` and `AnalysisCoordinatorRetry.*` passed after the deferred worker-lane change (1 project CTest entry, 13.46 seconds). Four focused runtime cases covering deferred promotion, capacity waiters, shutdown drain, and sequence-tail filtering passed (1 runtime CTest entry, 0.18 seconds). `git diff --check` passed with only the repository's expected CRLF conversion advisories. The current registered production analyzer is the read-only entry-materialization check: actual semantic graph/field producers remain explicit decompilation publications, and automatic deltas do not run the legacy compatibility profile. The full suite remains reserved for final implementation validation. Production native output-set migration, optional legacy artifact inputs, the remaining F00-F28 scenarios, and broader replay/RPC/frontend/scale gates remain open. See [INC-33 in the test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-33-post-commit-native-delta-scheduling), [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and [execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 66. Durable analyzer-owned reference sets (2026-10-09)

Successful complete promoted legacy profiles now publish their analyzer-
discovered data, scalar, stack, and external references as one typed event.
Each row preserves source/target spaces, kind, read/write access, operand,
stack displacement, flow override, and provenance. The set is bounded,
content-fingerprinted against the exact PE/Sleigh inputs, scoped to one stable
resource and producer, and carries a semantic version for the full analyzer
profile. A complete empty result explicitly withdraws only that owner's prior
rows; selected partial runs cannot retire or replace the completed set.

The software-model reducer applies the event as a scope-local replacement,
preserving listing-derived flow references and independent producers. Access
direction participates in reference currentness. SQLite now migrates prior
four-column reference tables additively and replaces the scope's materialized
rows in one transaction. Event history shows a bounded count and sample.

Focused validation passed:

- `cmd /c build.bat runtime --clean --test --gtest_filter=RuntimeInfrastructureTest.AnalyzerReferenceSetsMigrateAndMaterializeInSqlite` — one selected runtime test, 0.60 seconds CTest.
- `cmd /c build.bat project --test --gtest_filter=SoftwareModelReferenceProjection.AnalyzerReferenceSetsReplaceReplayAndFingerprintExactRows` — one selected project test, 0.18 seconds CTest.
- `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` — one selected PE integration test, 12.02 seconds CTest.

The first clean runtime build exposed an MSVC module-interface issue; moving
the codec implementation into a module implementation unit and directly
importing the signature types fixed compilation. Project testing found that
the post-load native delta must quiesce before the explicit legacy complete
profile starts. The golden mismatch was only Git's Windows CRLF checkout
conversion; the comparison now reads the reviewed Markdown in text mode, so
the full report content is checked without rewriting the baseline.

This checkpoint makes promoted legacy reference results durable and queryable;
native scheduler reference publication, optional PDB/data-archive inputs,
per-analyzer legacy partitioning, selective stale-work retry, broader F00-F28
acceptance, replay/RPC/frontend/scale gates, and the final full suite remain
open. See [INC-34](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-34-durable-analyzer-reference-set-publication), [integration checkpoint](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#durable-analyzer-reference-publication-checkpoint-2026-10-09-utc), the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the [task report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 67. Optional external-file currentness for promoted legacy profiles (2026-10-09)

The analysis snapshot now includes exact identities for external files explicitly
consumed by the compatibility profile: an enabled adjacent/configured PDB and
caller-configured data archives. Runtime-only file locations are used to verify
the same bytes remain present before publication, while stable resource IDs,
byte sizes, and streaming SHA-256 digests form the typed read-set entries.
Legacy analyzers receive private staged copies whose content hash must match the
captured snapshot; the copies are removed when the adapter exits.

The runtime external-input test passes same-size replacement and missing-file
checks. The project integration starts with a copied PE and no sidecar, runs a
complete profile, adds the checked-in fixture PDB next to the PE, runs again,
and proves the analyzer-reference read-set changed. It also confirms the source
PDB remained intact and the operation's temporary staging directory was
removed. A no-PDB F01 profile test continues to pass.

Focused validation passed:

- `cmd /c build.bat runtime --test --gtest_filter=RuntimeExternalInputCurrentnessTest.*` — 3 selected GoogleTests; one runtime CTest target passed in 0.19 seconds, 24.4 seconds command time.
- `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` — one project target passed; CTest 12.33 seconds, command time about 52.5 seconds after the module export error was corrected.
- `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.OptionalPdbBytesChangeDurableLegacyReadSetAndCleanupStaging` — one project target passed; CTest 9.99 seconds, command time 30.3 seconds after correcting a test diagnostic enum.

The first project compile rejected a helper declared in an exported anonymous
namespace; moving it to module-private scope fixed the MSVC linkage error. The
first new test compile used a non-existent `DiagnosticCode::not_found`; it now
uses `resource_unavailable`. These were compile/test-fixture defects; no runtime
behavior assertion failed. This checkpoint does not yet split the 34-analyzer
legacy run into per-analyzer input sets, track installed/default FID databases
or analyzer model files, or retry only stale legacy work. The final full-suite
run remains reserved for the end. See INC-35 in the test plan, the [integration
checkpoint](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#optional-legacy-artifact-currentness-checkpoint-2026-10-09-utc), the [ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the [task report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 68. Bounded full-profile retry after stale compatibility input (2026-10-09)

When an unlocked compatibility run sees a project revision change or fails typed currentness because an external input changed, the coordinator writes a durable `superseded` state for that incomplete run and restarts the full native and compatibility profile from fresh project history and resource identities. This prevents combining stale native output with refreshed legacy output and incorporates events committed during the unlocked phase. Adapter conflicts use the same path. Two restarts are allowed; continued churn returns a conflict with stale runs explicitly closed. Cancellation, project closure, and malformed read-set failures remain fail-closed.

`AnalysisCoordinatorRetry.RefreshesNativeInputsAndRestartsFullProfileAfterUnlockedProjectChanges` injects a function write during compatibility analysis and verifies the full restart reruns native input materialization for both functions before publishing and replaying one current completed set. It then mutates the function collection during each repeated legacy attempt, verifies the two-restart limit, and checks that the unfinished run publishes nothing. The final `cmd /c build.bat project --test --gtest_filter=AnalysisCoordinatorRetry.*` passed (one CTest target, 8.31 seconds; command wall time 23.2 seconds).

This does not partition compatibility execution per analyzer or avoid rerunning unaffected full-profile work. Data/model/FID resource discovery, the remaining F00-F28 contract catalogue, broader RPC/replay/frontend/scale gates, and the final full suite remain open. See [INC-36](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-36-bounded-full-profile-restart-after-stale-compatibility-inputs), the [integration checkpoint](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#bounded-complete-profile-stale-input-retry-checkpoint-2026-10-09-utc), the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the [task report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 69. PE/PDB identity validation (2026-10-09)

PDB Universal now checks the parsed PDB identity against the loaded PE's valid
CodeView records before it changes analysis state. RSDS requires exact GUID
bytes and age; NB10 requires exact timestamp signature and age. Missing,
malformed, unsupported, and mismatched evidence stops application before
symbols or bookmarks are written. PDB MSDIA now gives the loaded image's same
identity tuple to DIA's `loadAndValidateDataFromPdb` API before opening a
session and enumerating symbols.

Focused Universal tests cover RSDS, NB10, malformed/unsupported entries, real
matching fixture application, and a different PE/PDB pair with no
pre-validation mutation; all ten selected cases passed. Focused MSDIA tests cover a matching fixture and provider-side
mismatch rejection, but both provider cases were skipped because this host
returned `0x80040154` (DIA COM class not registered); the platform-boundary
case passed. Both focused build/test wrappers passed; an initial compile
rejected a const GUID pointer because the DIA SDK declares that parameter
mutable. Passing a local GUID copy resolved it and leaves decoded identity
immutable.

This closes identity binding for native PDB Universal and MSDIA. Ghidra can
offer an interactive legacy mismatch override; the native analyzers have no
such interaction and therefore reject strictly. General PDB type/signature
application, installed FID/model resources, per-analyzer compatibility
partitions, production semantic producer sets, remaining F00-F28 contracts,
and broad API/replay/frontend/scale checks remain unfinished. See [INC-37 in
the test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-37-bind-pdb-application-to-the-loaded-pe-codeview-identity),
the [integration checkpoint](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#pe-pdb-identity-validation-checkpoint-2026-10-09-utc),
the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the [task
report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 70. Durable terminal analysis-run outcomes (2026-10-09)

The analysis coordinator now closes a durably started run on every later exit
that does not already commit `completed` or `superseded`. An RAII guard writes
`failed` or `cancelled`. Project close requests cancellation and waits for the
coordinator before closing the event log; during that window the commit lane
permits only the cancelled terminal marker. This prevents scheduler, adapter,
validation, publication, completion, and shutdown paths from leaving run
history indefinitely at `started`.

`AnalysisCoordinatorRetry.FailedCompletionMarkerClosesStartedRun` injects a
conflict on `completed` and verifies durable `started` -> `failed` ordering,
preserved error result, and restored ready state. The focused project wrapper
passed. `AnalysisCoordinatorRetry.ClosingProjectClosesStartedRunAsCancelled`
verifies cancellation during the unlocked window leaves a durable cancelled
marker and preserves `closing` status. The full focused
`AnalysisCoordinatorRetry.*` wrapper passed; direct execution passed both new
cases (24 ms combined GoogleTest time).

Fallback persistence is necessarily best effort when the underlying commit
lane rejects the terminal event too. A threaded session-close race test,
production semantic producer migration, remaining F00-F28 cases, broader
RPC/replay/frontend/scale checks, and the final full-suite pass remain open.
See [INC-38](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-38-close-durable-analysis-runs-on-post-start-exits), [integration checkpoint](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#durable-terminal-analysis-run-checkpoint-2026-10-09-utc), the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the [task report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 71. Endpoint indexed-address evidence in the Hypothesis List (2026-10-09)

ABI endpoint inspection now pages exact callee LOAD/STORE access observations and renders their affine expressions from the same pinned DFG snapshot. The inspector separates fixed offsets from addresses with additional affine terms, provides direct navigation to the exact operation, and reports unresolved/incomplete evidence. For `p+0x20+i*4`, it shows the extra term as possible indexing or pointer arithmetic and explicitly leaves scalar field identity, element type, and array extent unknown. This reuses the existing backend endpoint-access RPC; no new durable hypothesis kind or wire field was introduced.

Validation passed: focused backend `AbiCallEndpointFieldAccess.*` (1/1), frontend `hypothesisListNavigation.test.ts` and `hypothesisListViewer.test.tsx` (22/22), and `pnpm --filter @recode/webview typecheck`. One initial UI test failed because it asserted before the asynchronous inspector query had completed; the loading state and assertion were corrected, then the focused pair passed. A follow-up review corrected unresolved-address wording because that counter is graph-wide and those rows cannot be assigned to the selected endpoint; budget exhaustion is now separately visible so discarded partial rows are not presented as an empty success. The follow-up frontend tests and typecheck passed. Full F03 still requires a durable array/member hypothesis kind, extent/element interpretation rules, multi-index and negative/zero stride variants, function-entry-only producer coverage, and path guards. This is an evidence-inspection slice, not completion of the F03 array semantics or remaining integration plan.

See [F03 in the test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md), [integration checkpoint](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#f03-endpoint-affine-address-evidence-checkpoint-2026-10-09-utc), and [execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 72. Primary artifact identity from the exact loaded PE (2026-10-09)

Real-ready startup on the path-only project descriptor exposed a production
integration failure: the complete legacy profile treated the unchanged PE as
stale because `ProjectConfig.primary_artifact.sha256` stayed empty even though
the session held the parsed bytes. Grafana recorded repeated
`source_identity_mismatch` results and exhausted the bounded retry. The source
identity guard was correct to require byte identity; project loading had failed
to bind that identity at its boundary.

`PeLoaderService` now returns the parser-owned bytes' SHA-256 and size in the
artifact row, verifies any caller-supplied digest or byte count, and fails
closed when either assertion is false. `PrimaryBinaryLoader` compares its
separately opened retained image against those facts before committing PE
events, then uses the verified artifact in project state and analysis read
sets. The new loader tests and path-only complete-profile project regression
passed in focused builds. A post-fix real-ready profile later reached
`analysisStatus=ready`; RPC confirmed the project open and complete, and Tempo
contained the completed initialize operation before the project was closed.
The selected Loki query returned no matching rows, so log coverage was not
confirmed through that query.

This only repairs primary-artifact identity binding. Remaining F00-F28
semantics, production semantic analyzer migration, broader replay/API/frontend
coverage, scale gates, and the final full suite remain open. See [INC-39 in the
test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-39-bind-project-analysis-to-exact-primary-pe-bytes),
the [integration checkpoint](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#primary-pe-identity-binding-checkpoint-2026-10-09-utc),
the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and [the
execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 73. Bounded constant indirect call-target publication (2026-10-09)

The exact raw/High `CALLIND` association can carry a bounded, revalidated High
SSA constant without treating it as a storage intersection. When the target
matches an already known same-resource body candidate,
`CallTargetHypothesis.v1` publishes the indirect relation and can later publish
the same ABI argument and return endpoints used by direct calls. Ambiguous phi
values, unsupported or cyclic expressions, and missing body candidates remain
unresolved. RPC represents this evidence as `highConstantValue`, with no
matched storage pieces and a decimal-safe `resolvedConstantValue`; the
frontend validates that distinction.

Core focused tests passed for expression evaluation, graph-summary
revalidation, codec round trip, call-target validation, and negative cases.
The RPC serializer case passed, including the exact decimal string for
`8192`, and the production `FunctionAndDecompilerQueriesExposeNativeFacts`
integration passed through the actual graph page and its payload assertions.
The shared broad profile fixture now excludes optional `pdb-msdia`, whose DIA
COM registration is covered by dedicated provider tests. Its graph overlay
expectation was corrected to `v3`; subsequent page reads pin the snapshot
because a post-publication event may advance project revision while graph IDs
stay stable. Frontend contract validation passed 36/36 and extension typecheck
passed. The focused late-callee project test passed, including indirect
argument/return endpoints and replay. The post-fix real-ready profile for
INC-39 reached `analysisStatus=ready` and its Tempo initialize operation
completed; the selected Loki query returned no matching rows. Remaining
F00-F28 semantics, production native semantic producer migration, scale gates,
and the final full suite remain open.

## 74. Durable endpoint-scoped indexed-member hypotheses (2026-10-09)

F03 now has a durable endpoint-scoped proposition for address expressions of
the form `p + constant + index * signedStride`. The candidate is keyed by the
stable ABI pointee subject and retains exact pointer/access widths, a
nonnegative byte displacement, canonical signed strides, unknown extents, and
the exact endpoint context. It does not claim a scalar field, element type,
array bound, or unconditional type declaration.

The project publisher stages array candidates and one independent operation
recipe per matching access in the same bounded endpoint publication. It
revalidates the candidate and each recipe against the retained endpoint and
callee DFG before append. The hypothesis store checks the same invariants on
insertion and replay. Support withdrawal changes eligibility without deleting
the proposition; reopen restores the recorded activation state. A second
caller endpoint on the same subject remains context-distinct.

Focused `ArrayFieldHypothesis.*:AbiCallEndpointArrayField.*` core tests passed.
The focused late-callee project test passed candidate publication, two
independent access recipes, forged offset and missing-premise rejection before
append, independent support withdrawal, a distinct second endpoint context,
and replay. The first two project attempts exposed outdated test expectations
for ABI alternative and subject-page counts after the fixture added another
register input; the assertions now select the intended slot/context and the
third run passed. The Hypothesis List now loads durable candidates through a
bounded, snapshot-pinned endpoint RPC page and shows eligibility, displacement,
pointer/access widths, signed strides, unknown extents, support counts, and
links to exact supporting DFG operations. Core derivation coverage includes
scale-one dimensions, negative strides, and rejection of a forged pointer
width. Focused UI/client tests and the webview typecheck passed. A positive
production RPC fixture now also publishes and reads an actual persisted array
row. The function-entry-only array producer, path-sensitive guards,
independently justified extents, and broader migration/scale gates remain
open. See INC-42/INC-43 in the test plan, the integration checkpoint, the test
ledger, and the execution report.

## 75. Production residual-index array candidates and positive RPC response (2026-10-09)

The real no-PDB PE fixture now provides an independent F03 caller/callee pair.
The production High DFG represents the width-changing index expression as an
opaque residual SSA term but retains its exact outer coefficient of four.
`ArrayFieldHypothesis.v1` accepts residual terms as possible affine dimensions
when endpoint, access, pointer-width, and pointee SameType checks pass. The
candidate keeps the residual meaning and extent unknown. Since the source
constant is folded inside that opaque operation, the trusted byte displacement
is zero; the implementation does not split out or assert the source-level
`+0x20` displacement without graph evidence.

The production project publisher durably records one candidate with two
independent LOAD/STORE support recipes. `hypothesis/endpoint/array-fields`
returns the candidate through the actual service integration, and the test
cross-checks both endpoint access rows, the residual coefficient, offset,
pointer/access widths, stride, extent, eligibility, and recipe count. This
closes the earlier positive-response gap between candidate persistence and
the array RPC/UI path.

Focused validation passed `cmd /c build.bat core --test
--gtest_filter=ArrayFieldHypothesis.*:AbiCallEndpointArrayField.*` (one CTest
target, 0.13 seconds) and `cmd /c build.bat rpc --test
--gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination`
(three selected CTest entries, 23.67 seconds total; RPC integration case
23.52 seconds). The latter required three corrections recorded in the task
report: the Hypothesis List page-size cap is 48; opaque residual terms had to
retain exact outer coefficients; and their embedded constant must not be
reported as a known base displacement. Function-entry-only array production,
path guards, extents, and broader F00-F28 acceptance remain open.

## 76. Durable function-entry array candidates (2026-10-09)

Uncalled functions with a complete pointer-width entry ABI slot now produce
durable `ArrayFieldHypothesis.v1` candidates when the exact affine LOAD/STORE
uses that slot as an unscaled base in the function-entry CFG block. Each access
has its own body+DFG recipe. Duplicate ABI observations of one logical profile
slot collapse to the same subject; distinct profile interpretations remain
separate. The producer preserves the nonnegative displacement, pointer/access
widths, signed strides, and unknown extents/type. Unsupported roots, unresolved
rooted accesses, and non-entry CFG sites cannot publish an unguarded candidate.

The project test decompiles the source-built uncalled F04 export, checks its
indexed LOAD/STORE pair produces one eligible row and two recipes, then reopens
the event-backed project and verifies support replay. The production RPC
integration also pages the candidate through the exact function-body
Hypothesis List. The UI reads body+DFG identities from the canonical context,
shows candidate dimensions and unknown extent/type, and opens the exact support
operations from the pinned recipe page. Core coverage verifies competing ABI
profile interpretations remain alternatives and non-entry accesses are
excluded.

Focused validation passed: the core array filter (1 CTest target; 0.14 seconds
on the final run), the uncalled-entry project filter (1 target; 14.09 seconds),
the function-scoped positive RPC integration (3 targets; RPC case 24.44
seconds), 29 focused frontend tests across navigation/presentation/viewer, and
the webview typecheck. The frontend suite's first run and typecheck exposed a
component-scope placement error; moving the summary computation into the
component body resolved both. Earlier project runs showed zero candidates
because distinct raw-use rows for the same ABI slot were mistaken for an
ambiguous slot; logical-slot grouping fixed publication without relaxing exact
storage validation.

This completes the direct entry-slot array producer and its durable UI
visibility. Arrays outside the exact entry CFG block still need branch/path
guards; independently justified extents and element types remain unknown.
Broader F00-F28 acceptance, production semantic producer migration, scale
gates, and final full-suite validation remain open. See [INC-44 in the test
plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-44-durable-function-entry-array-candidates),
the [integration checkpoint](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#f03-durable-function-entry-array-candidate-checkpoint-2026-10-09-utc),
the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the
[execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 77. Exact branch-path guards for function-entry arrays (2026-10-09)

Uncalled function-entry array candidates can now include exact indexed
LOAD/STORE sites outside the entry CFG block when the producer proves every
bounded entry-to-site route in an acyclic CFG and every relevant edge is a
complete exact CBRANCH. It normalizes edge polarity, combines conditions with
AND along each route and OR across routes, and persists the canonical Boolean
guard in ArrayField v2 payloads. Unguarded entry-block candidates retain their
v1 payload bytes and stable recipe identity.

Evidence is deliberately withheld when a relevant route includes an
unconditional, unknown, widened, unsupported switch/goto/loop-exit edge, a
cycle/backedge, an unreachable target, or exhausted block/path/guard limits.
No partial access inventory is committed. Array extents and element types
remain unknown, and path reasoning across unsupported edges or loops is still
pending.

The core test covers positive and inverse CBRANCH guards, recipe revalidation,
and unknown-polarity rejection. The source-built uncalled F04 project fixture
executes its indexed accesses under `index != 0U`, then verifies durable guard
publication and close/reopen replay. The existing production RPC integration
returns the guarded candidate in the function-scoped list. Focused frontend
presentation and viewer checks report exact captured-branch applicability and
preserve direct links to supporting operations.

Focused validation passed: core array tests (one selected CTest target, 27.92
seconds for the wrapper); the project source-backed publication/replay case
(one selected case, about 71.1 seconds including dependency rebuild); the
production hypothesis-list RPC filter (three selected CTest entries, about
63.5 seconds including dependency rebuild); focused frontend tests (21/21),
and webview typecheck. One initial UI assertion raced the asynchronous detail
load and was changed to wait for the fact to appear; the next focused run
passed. No full suite, formatter, or static analysis ran.

This closes exact guarded paths with CBRANCH-only route edges for the current
entry-array producer. Unconditional edge propagation, general join/path
simplification, cycles and loops, switches, extents and element types, wider
F00-F28 acceptance, producer migration, scale tests, and final full-suite
validation remain open. See [INC-45 in the test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-45-retain-exact-branch-path-guards-for-function-entry-arrays),
the [integration checkpoint](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#f03-exact-function-entry-array-path-guards-2026-10-09-utc),
the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the
[execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 78. Exact native phi-origin fields (2026-10-09)

The function-entry StructField producer now recognizes one bounded native
High-SSA shape: two complete pointer ABI inputs feed an exact two-input
`MULTIEQUAL`, and the merged pointer is the sole base of a fixed-width access.
It preserves the ordered operand-to-predecessor mapping, traces only bounded
width-preserving COPYs on each predecessor, and requires each origin to map to
one complete ABI slot and an exact entry CBRANCH guard. The result is two
separate type-unknown field propositions with inverse exact guards and a
DFG-scoped condition context. No pointer equality, type, or complete layout is
inferred.

The core test reexports an incomplete-polarity graph pair and verifies the
producer withholds candidates. The native no-PDB F04 project integration
proves the captured LOAD consumes the actual MULTIEQUAL output, validates the
exact CFG/DFG routes and ABI slot origins, checks that context-qualified
queries return the guarded rows while default queries exclude them, and
verifies publication/replay after reopen. The checked report is
[`f04-native-phi-field-origins.md`](../../runtime/project/tests/reports/f04-native-phi-field-origins.md).
The production function list carries both field rows; the Hypothesis List
labels them as exact branch-conditional observations and displays the guard
and context IDs.

Focused validation passed: the core phi filter (one CTest target, 0.19 s),
project publication/replay (one target, 16.93 s), RPC function-list integration
(three selected entries, 27.62 s), 23 focused Webview tests, and Webview
typecheck. The RPC wrapper spent about 101 seconds rebuilding the large
transitive module graph; no dependencies were installed. Earlier attempts
failed because the new project report golden had not yet been reviewed and a
core mutation changed CFG bytes without reexporting its paired DFG; the report
was reviewed and checked in, and the negative fixture was rebuilt as a valid
paired graph. These were validation setup issues, not producer failures.

General multi-block and nested phi splitting, loops, alias/equality inference,
source types, conditional aggregate layouts, broader F00–F28 acceptance, scale
gates, and the final full suite remain open. See [INC-46 in the test
plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-46-exact-native-phi-origin-struct-fields),
the [integration checkpoint](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#f04-exact-native-phi-origin-field-checkpoint-2026-10-09-utc),
the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the
[execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 79. Public pinned common struct-field query (2026-10-09)

The unified `IHypothesisQuery::struct_fields` operation is now reachable as a
read-only `hypothesis/struct-fields` RPC for tagged type-occurrence,
ABI-endpoint, and exact DFG-node roots. Its DTO preserves exact scope and
condition context, explicit context composition, bounded paging/traversal,
the snapshot lease, separate completeness/fingerprint state, active support
recipes, and ordered SameType routes with per-edge contexts and guards. The
Hypothesis List can start this query from a selected field's exact subject and
continue pages on the same snapshot while displaying returned guards and
support/route counts.

The production F04 RPC fixture now calls this endpoint for each native
phi-origin type subject under its captured DFG context, checks the exact field
ID, guard, support, route, revision, and fingerprints, then confirms the same
conditional identity is excluded when context is omitted. It also queries the
same pinned rows by ABI endpoint and exact DFG nodes, and rejects a DFG target
without `valueId` and an out-of-range page size. Extension and Webview
validators cover the nested route contract; the viewer's bounded second-page
request retains the same snapshot and fingerprints.

Focused validation passed: the RPC protocol/method-metadata and F04 production
integration filter (3/3 selected CTest entries; 32.94 seconds CTest time),
Webview RPC/viewer tests (43/43), extension backend DTO tests (37/37),
contracts build, and extension/Webview typechecks. One first native compile
failed because its test called nonexistent `JsonValue::is_bool`; the project
API is `is_boolean`, and the corrected focused run passed. One Webview rerun
first used an applicability-only locator for an unconditional test row; the
test now waits for the explicit query action and passes.

The public endpoint now covers target forms, snapshot identity, contextual
exclusion, bounded page arguments, and UI continuation. A production F05 RPC
case now starts at a root-to-middle endpoint, excludes the leaf field in
strict mode, and returns it only when `allowContextComposition` is explicitly
enabled. It checks the returned four-edge route retains two relation contexts
on the same pinned snapshot. A persisted F05 query now enumerates its field
candidates one at a time, retaining the snapshot ID and both page-independent
fingerprints on every offset. Only a forced 1 MiB response-overflow assertion
remains as a targeted public-boundary gap. Broad producer/UI acceptance, scale
checks, and the final full suite remain open.

## 80. Factor SameType route proofs before aggregate publication (2026-10-09)

The partial/complete aggregate publisher no longer constructs the Cartesian
product of independent SameType routes for every field. It creates a canonical
root/member SameType relation certificate for each cross-subject field
subject. Each missing relation stores its supported exact paths as separate
route derivations; the aggregate recipe refers to each relation proposition
once. Existing supported direct root/member relations remain base evidence so
the symmetry of SameType cannot make alternate certificates depend on one
another in a cycle. Route recipes are rederived both in the hypothesis-store
preflight and the project append preflight, including connectedness, exact
pointee level, scope, unconditional applicability, and endpoint coverage.

`ProjectRuntimeTest.ThreeFunctionAggregateRequiresSameTypeRouteAndReplays`
now retains two independent root→Y route derivations, rejects a forged
disconnected route without advancing the revision, and verifies replay. The
new `ProjectRuntimeTest.AggregateRouteProofsScaleWithoutRouteProductEnumeration`
has nine subjects with two independent paths apiece (512 combinations) and
asserts one aggregate recipe plus two proofs per relation. Focused regressions
also passed for final support withdrawal, new-member staleness, and complete
257-row enumeration across the query page boundary.

The route lifecycle was also checked directly: withdrawing one of the two
`root→Y` route activations leaves the aggregate eligible through the other,
the old query snapshot retains its captured activation, and reopening restores
the current one-route state and aggregate support.

After reopen, withdrawing the remaining route makes both the synthesized
root/member relation and dependent aggregate ineligible in current state;
the immutable reopened snapshot still sees the captured supported state.

The combined project filter selected five GoogleTests in one CTest executable
and passed (CTest 14.59 seconds; wrapper 36.6 seconds including incremental
build and setup). A preceding filter for three existing stale-support,
membership, and paging cases passed (CTest 12.49 seconds; wrapper 20.70
seconds). Three earlier iterations failed and were fixed: one compile error
from attaching route telemetry before its local count was declared (69.6 s),
one cyclic symmetric SameType certificate graph (~72 s), and one stress graph
whose shared bridges accidentally created extra simple routes (~70 s). The
final fixture uses per-member bridge nodes; no product expansion is used.

This closes only route-product growth for aggregate publication. Native
multi-caller aggregate construction, enrichment of an already-supported
direct relation with later alternate paths, incremental new-member refresh,
and large component bounds remain open. The public struct-field RPC/UI and
broader F00–F28 gates are also incomplete; the full test suite is reserved for
the final integration gate. See [F05 and INC-48 in the test
plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-48-factor-same-type-routes-before-aggregate-publication),
the [integration checkpoint](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#factored-f05-same-type-route-checkpoint-2026-10-09-utc),
the [ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the
[execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 81. Verify persisted struct-field RPC page continuity (2026-10-09)

The production F05 context-composition scenario now enumerates its persisted
struct-field candidates through `hypothesis/struct-fields` with `pageSize=1`
at every offset. Every response must retain the original snapshot ID, read-set
fingerprint, and enumeration fingerprint, and the concatenated pages must not
repeat field IDs. The focused RPC command passed all three selected CTest
entries (27.96 seconds total; the RPC integration entry took 27.72 seconds;
the wrapper took about 83.8 seconds, including the regenerated build timestamp
and incremental rebuild). This closes the persisted public-RPC pagination
coverage gap from INC-47. The forced response-byte overflow above 1 MiB
was then verified by `RuntimeRpcHypothesis.StructFieldPageRejectsEncodedResponseAboveOneMiB`,
which seeds 256 supported persisted candidates sharing a 4096-byte valid type
subject and requires the production RPC service to reject the encoded page
with `-32002`. The filtered RPC CTest run selected three entries; the main RPC
entry ran the one GoogleTest case successfully in 6.86 seconds, while two
adjacent targets ran zero cases under the same filter. The three CTest entries
took 7.27 seconds total and the incremental build wrapper took about 72.4
seconds. This closes the targeted INC-47 response-byte boundary. See [INC-47
in the test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-47-public-pinned-common-struct-field-query),
the [integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), the
[test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the
[execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## 82. Native constructor aggregate through scaled High Pcode (2026-10-12)

The user-supplied `test_analyzers_integration.exe` was analyzed without PDB
symbols. Its SHA-256 matches the checked-in no-PDB test fixture. The new
`ProjectRuntimeTest.NativeConstructorsAggregateScaledFieldsWithoutPdb` copies
only those PE bytes into an isolated project, analyzes the constructor pair at
`0x140001FA0` and `0x140001EB0`, and verifies the High `CALL` has no argument
inputs. A complete Microsoft x64 raw call-boundary slot now connects the
unchanged caller formal to the endpoint through exact caller-side SameType;
the helper pointer-use evidence supplies the second SameType edge. `PTRADD`
normalization yields width-four `+0x8` and width-eight `+0x10` fields, which
compose with the caller's `+0x0` and `+0x18` fields into one explicit partial
aggregate on the caller root. The payload and currentness query retain all four
selected field propositions and the ordered route proof.

The caller-side recipe advanced to `abi-call-endpoint-caller-pointee-preservation.v2`.
Raw-boundary derivation maps the complete entry-backed register slot to one
unique unchanged High SSA value and requires an independent unscaled address
use; ambiguous values remain inconclusive. A project regression additionally
checks an exact `tag-equals-two` guard, its exact precision and DFG context
survive partial aggregate publication. Complete candidates continue to reject
conditional fields. This preserves guard facts but does not implement
discriminator disjointness, default routes, or complete conditional variants;
LAYOUT-05/06 remain open.

Focused validation passed: the five-case constructor/F05/F10/guard/aggregate
project filter (one CTest entry, 26.67 seconds), eight core DFG/aggregate/ABI
cases (one CTest entry, 0.08 seconds), the selected aggregate RPC integration
(three CTest entries, 5.39 seconds), 18/18 Hypothesis List Webview tests, and
Webview typecheck. One earlier project build failed because diagnostic test
code passed a `FunctionBodyCandidate` where its payload was required; the
argument was corrected. Two no-PDB integration runs then exposed the genuine
missing caller-side SameType path and guided the v2 fix. Initial broad project
and RPC builds spent approximately 160 and 127 seconds compiling dependency
graphs. One RPC generator pass printed two nonfatal CMake module-location
disagreements for unrelated analyzer IFC modules, but completed and all three
selected CTest entries passed. The full F00-F28 matrix, full-project suite,
multi-caller aggregate refresh, and general guarded variant inference remain
open. See [INC-49](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-49-native-constructor-aggregation-through-scaled-high-pcode-and-omitted-call-arguments)
and the [task execution report](../../tasks/2026-10-12_02-41-40_hypothesis-system-integration.md).
