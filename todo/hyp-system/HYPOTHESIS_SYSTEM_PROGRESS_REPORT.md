# Hypothesis System Integration — Progress Report

**Report date:** 2026-10-05

**Overall status:** Implementation is active and incomplete.

**Latest broad validation:** All 59 registered CTest entries passed in the final `all --test` run. This confirms the current implementation builds and its registered tests pass; it does not mean the full integration or acceptance plans are finished.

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
3. Two distinct four-byte reads from the same fixed displacement, `+0x20`, in the callee DFG support one immutable `StructFieldHypothesis` with width four and **unknown field type**.
4. Each read has its own derivation and support activation. Withdrawing one activation leaves the field candidate eligible through the other. Reopen/replay retains both recipes and their exact activation states.
5. Forged offsets, missing evidence premises, and forged contextual relations/recipes are rejected before append; the test checks the project revision does not advance for rejected proposals.

The full deterministic BEFORE/AFTER/DELTA report is checked against [the F10 golden](../../runtime/project/tests/reports/f10-struct-field-hypothesis.md). The PE fixture is built into the build tree from [its source](../../services/analyzers/tests/data/hypothesis_f10_fixture.cpp); the test does not rely on a manually prepared executable.

This is a vertical slice for repeated evidence inside **one callee graph**. It does not yet collect fields across independent graph owners or callers, return a dedicated field-candidate page, infer the field's source type/name, or reconstruct/select a complete structure layout.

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

The final run on the current implementation passed **59/59 registered CTest entries**. CTest took 497.67 seconds; the complete wrapper/build command took roughly eight minutes. The RPC test target is the main time cost. If you only want to begin reviewing the new field slice, start with Steps 1 and 2; use this full command when you want the broad repository check.

## 4. What is not done yet, by importance

The order below reflects what is needed to turn the current demonstration into a dependable, usable hypothesis system. The detailed requirements and scenario-level expected results remain in the [integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md) and [test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md). The F00–F28 cases are an acceptance grid, not a claim that all those cases are implemented.

### Priority 1 — Make field evidence generally queryable and combine independent sources

This is the most direct next step from the current implementation.

- Add the planned endpoint/context-scoped field query that returns actual `StructFieldHypothesis` candidates, their supports and provenance, bounded paging, precision, and incomplete/budget status. The existing endpoint field-access page reports memory observations; it is not yet that semantic field-candidate API.
- Allow a stable subject to be nominated and reused outside this single hard-coded endpoint route.
- Combine separate accesses and separate DFG owners/callers into one proposition only when their subject and context actually agree. Keep per-access recipes independent, and test that withdrawing one graph owner removes only support that depends on it.
- Preserve caller-specific context so evidence from one invocation cannot silently become a fact about every use of a shared callee.

Until this is done, the current field candidate is inspectable in the test path but is not a general-purpose answer that other consumers can request and trust across functions.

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

- **Build and tests:** final `.\build.bat all --test` passed 59/59 CTest entries. The full project suite and focused core/project checks also passed.
- **Formatting and diff checks:** the core, runtime, and analyzer format wrappers passed; runtime format was rerun after test edits. `git diff --check` and the cached diff check passed.
- **Static analysis:** coverage is incomplete because the current clang-tidy wrapper cannot analyze many MSVC module consumers. The core tidy run failed to resolve an import from the StructField validation translation unit. Runtime tidy exited successfully after processing two ordinary translation units while skipping 200 module consumers. Analyzer tidy exited successfully but processed zero selected module/fixture files and skipped 172. These results must not be read as a full clean analysis of all modified C++.
- **Transient full-run anomaly:** a full run first hit a Windows file-in-use linker error before tests began. A subsequent run had one RPC test process crash while 58/59 entries passed; that RPC case passed alone, and the final untouched full rerun passed 59/59. The cause of the one parallel-run crash is unknown and it did not reproduce in isolation or the final full run.
- **Frontend:** contracts, typechecking, focused client tests, and formatting checks passed in the earlier RPC/frontend integration slices. The newest repeated-access change is in the C++ fixture, backend/domain logic, tests, and documentation; it does not add a UI for browsing StructField candidates.

## 6. Source documents and implementation trail

- [Integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md) — target architecture, migration boundaries, risks, and staged implementation decisions.
- [Test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md) — acceptance cases F00–F28 and expected positive/negative outcomes.
- [Initial idea](IDEA.md) — original motivations and broader product direction.
- [Active test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md) — implemented test slices and their exact remaining gaps.
- [Implementation journal](../../tasks/2026-10-03_14-54-24_hyp-system-integration.md) — commands, fixes, timings, retries, and validation history.
- [Current F10 project test](../../runtime/project/tests/project_tests.cppm) and [native fixture](../../services/analyzers/tests/data/hypothesis_f10_fixture.cpp).
