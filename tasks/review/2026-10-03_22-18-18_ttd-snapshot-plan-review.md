# Pre-Implementation Plan Review: TTD-Derived Function Snapshots

## Scope

Review the implementation plan for completeness, sequencing, dependency direction, TTD event assumptions, mock-effect semantics, test-mode isolation, schema safety, generated-project migration, and validation coverage before any product-code changes. The plan is reviewed against the user-provided task attachment and the current backend/frontend repository state.

## Date, Reviewer, and Review Status

- Review date: 2026-10-03 UTC.
- Reviewer: Codex primary agent.
- Status: Approved for implementation after Revision 1. The findings below were addressed in the plan before this approval; they remain implementation acceptance criteria, not claims of implemented behavior.
- Required ordering followed: draft plan -> review -> plan revision -> this report -> implementation may begin.

## Reviewed Commit and Diff

- Backend base: commit 70a8e71.
- Frontend base: commit c3892ef.
- Reviewed artifact: initial draft and Revision 1 of [the implementation plan](../2026-10-03_22-18-18_ttd-snapshot-plan.md).
- The backend and frontend main checkouts had pre-existing working-tree changes. The dedicated paired worktrees were created with the repository script and contain the plan/report only at this review gate.

## Assumptions

- Windows TTD SDK 0.9.5 remains the build-time API baseline in the repository; the pinned header is authoritative for installed declarations.
- Fixture-dependent TTD callback semantics still require a real deterministic trace during implementation. Header inspection alone is not sufficient evidence to emit snapshots.
- The task expects test-mode references to execute without the original target process. Any path that can resolve an original target address or trampoline is therefore a test isolation defect.
- The review covers plan completeness and source/API assumptions, not the correctness of a future implementation.

## Inspected Source and Tests

- User attachment: sections on call recording, callee effects, observation boundaries, provenance/read-before-definition, relative paths, oracle-repair prevention, stack locals, concurrency, acceptance tests, and Definition of Done.
- Backend architecture: [PROJECT_OVERVIEW.md](../../PROJECT_OVERVIEW.md), [core/contracts/project_query.cppm](../../core/contracts/project_query.cppm), [core/domain/trace_analysis.cppm](../../core/domain/trace_analysis.cppm), and [win_ttd README](../../services/debugger/win_ttd/README.md).
- TTD API and analysis: [pinned IReplayEngine.h](../../services/debugger/win_ttd/dependencies/Microsoft.TimeTravelDebugging.Apis.0.9.5/sdk/include/TTD/IReplayEngine.h), [function_call_analyzer.cppm](../../services/debugger/win_ttd/analysis/function_call_analyzer.cppm), and [function_call_analysis_tests.cppm](../../services/debugger/win_ttd/analysis/tests/function_call_analysis_tests.cppm).
- Runtime patch: [patch_runtime.cppm](../../sdk/patch/patch_runtime.cppm), [runtime_patch_project.cmake.in](../../sdk/patch/runtime_patch_project.cmake.in), and [SDK README](../../sdk/patch/README.md).
- RPC and frontend contracts: [runtime/rpc/AGENTS.md](../../runtime/rpc/AGENTS.md), [runtime/rpc/API.md](../../runtime/rpc/API.md), and the frontend instructions and source paths cited by the plan.
- Current Microsoft TTD replay/callback documentation and the repository's setup/build/worktree scripts were checked during plan authoring.

## Validation Performed

- Inspected the pinned CallReturnCallback declaration and adjacent comments. It supplies guest instruction address, fall-through instruction address, and callback-scoped IThreadView; it does not pass a direct callee identity or a dedicated event-kind value. The comments also disallow ICursorView access from callbacks.
- Inspected FunctionReference conversion and confirmed that native function-pointer conversion currently resolves to the original executable target; original_reference separately requests a hook trampoline.
- Reviewed the full task acceptance criteria against the plan's model, extraction, SDK, generation, RPC, frontend, tests, telemetry, docs, and Definition of Done sections. Added explicit constraints for effect provenance, fail-closed reference routing, callback decoding/pairing, call-argument roots, completion classification, concurrency, schema compatibility, generated source auditing, and exact validation modes.
- Checked worktree status; no product source or test files were changed.
- No build/test commands were run: this gate reviews a plan before implementation, and the plan has no executable product changes.

## Findings

### Critical

- None.

### High

- [x] **HIGH S1-01 — Mock effects could be mistaken for an expected post-call memory image.** The initial plan allowed reconciling caller-observed memory at a mock boundary, but did not state how actual callee writes would be distinguished from pre-existing target-local bytes or what to do when attribution is ambiguous. The task explicitly requires read-before-definition provenance and forbids an oracle from repairing local logic. Without a write-provenance constraint, a fixture such as a target-local 72 followed by an observed 75 could be serialized as an effect and conceal the bug. Root cause: effect timing was described, but effect origin/range was underspecified. Revision 1 SR-1 requires evidence of callee-written ranges, path mapping to call arguments/globals, application only during the corresponding mock dispatch, and rejection when attribution is unclear. Regression risk: conservative rejection may reduce supported traces; the 72-versus-75 negative test and local-write/mock-boundary overlap tests must validate both soundness and accepted cases.
- [x] **HIGH S1-02 — Function references can escape the dispatcher and reach the original program.** [FunctionReference conversion](../../sdk/patch/patch_runtime.cppm) currently returns a native pointer resolved from the original target address; [OriginalFunctionReference](../../sdk/patch/patch_runtime.cppm) invokes a hook trampoline. A direct-call-only plan would leave those paths able to violate isolated execution. A missing thread-local context on an asynchronous worker could also otherwise fall back to ordinary runtime resolution. Revision 1 SR-2 requires fail-closed behavior for conversion/trampoline and missing thread context while a test scope is active, preserving runtime fallback only outside test mode. It specifies a synchronized active-scope indicator without storing a global current snapshot, plus tests that prove the original address is never called through escape paths. Regression risk: existing generated code that takes function addresses or invokes original_reference may become explicitly unsupported in test projects; ordinary injected-DLL behavior must remain covered.
- [x] **HIGH S1-03 — TTD callback name does not establish call target or event kind.** The initial plan said to verify callback fields but could still invite assuming the callback identifies the callee. The pinned [IReplayEngine.h](../../services/debugger/win_ttd/dependencies/Microsoft.TimeTravelDebugging.Apis.0.9.5/sdk/include/TTD/IReplayEngine.h) reports instruction and fall-through addresses plus a thread view, not target identity or a call/return enum. Wrong pairing would corrupt invocation boundaries and mock records. Revision 1 SR-3 requires fixture verification, Sleigh/p-code decoding for direct/indirect targets, verified return-edge pairing, per-thread nested frames, and explicit rejection when unique pairing is not established. Regression risk: some tail, unwind, exception, or indirect-call forms may be rejected until modeled; the existing TTD fixture must establish practical coverage before broad extraction.

### Medium

- [x] **MEDIUM S1-04 — Stack-passed memory, completion kinds, and asynchronous mutation lacked concrete replay contracts.** The initial roots description excluded target stack locals but did not explain how a pointer to a local passed to an external call can carry a mock effect without serializing the original stack address. Exception/non-returning behavior and scope use from another thread also needed a closed policy. Revision 1 SR-4 adds call-argument object paths, explicit normal/supported-exception/unsupported completion, and rejection of unmodeled concurrent mutation or context escape. Validation must include pointer-to-local mock effects, normal completion, a modeled exception if supported, and explicit unsupported outcomes.
- [x] **MEDIUM S1-05 — Snapshot forward compatibility and source-level escape auditing were underspecified.** The initial schema plan named schema v1 but not unknown-field/capability behavior, and it did not require proving generated function references avoid raw target calls. Revision 1 SR-5 defines required/optional compatibility rules, one invocation per deterministic JSON file, sanitized provenance without replay dependence on absolute paths/ASLR/stack addresses, an SDK managed-copy hash rule, and an audit for unsupported raw calls or pointer escapes. Regression risk: strict required-capability checks can make old tests require regeneration; diagnostics must identify stale schema/prototype/SDK content and regeneration path.
- [x] **MEDIUM S1-06 — Validation could be reported without an exact repository mode or actual endpoint.** The draft called for focused checks, broad tests, frontend checks, and rpc-agent but did not list the native selectors or distinguish endpoint unavailability from a passing smoke test. Revision 1 SR-6 names focused core/services/runtime/rpc modes, TTD mode, final all --test, frontend suites, and the live rpc-agent requirement; absent infrastructure must be reported as unverified, not passed. No command was run at the plan gate.

### Low

- None.

## Verified Strengths

- [x] Paired backend/frontend worktrees are required and were created using the repository's prescribed setup scripts.
- [x] The plan keeps native TTD types out of core and JSON parsing out of the backend core contract.
- [x] Existing aggregate function-call statistics are to remain compatible while invocation indexing is added.
- [x] The plan separates generated GTest execution from DLL injection initialization and preserves the existing runtime-patch workflow as a required regression.
- [x] It covers one-trace catalog scanning, bulk filtering, cancellation/progress, telemetry, frontend flows, documentation, unsupported cases, and a positive plus deliberately incorrect generated-project fixture.
- [x] Plan revisions are explicit and distinguish planned acceptance criteria from implemented status.

## Areas Not Inspected

- No implementation exists yet, so no generated CMake graph, schema parser, adapter ABI, or TTD extraction algorithm could be reviewed.
- No real TTD fixture callback values, new traces, generated test project, frontend test run, or live RPC instance was executed at the planning gate.
- Detailed build performance and available local TTD/RPC infrastructure remain to be established during implementation.

## Residual Risks and Unresolved Questions

- Real fixture replay must determine whether the pinned callback can support reliable nested CALL/RET interval pairing and which tail/unwind/exception forms need explicit rejection.
- TTD write provenance and p-code origin propagation may not distinguish all indirect or aliased effects; ambiguous cases must fail closed.
- The supported native ABI surface must be proved by generated compile-time adapters and tests rather than inferred from type metadata alone.
- A local live backend and compatible .run trace may not be available for the required rpc-agent smoke test; if absent, document the exact unverified portion and retain fixture-backed coverage.

## Review Decision

Revision 1 resolves the plan's blocking design gaps and is sufficiently concrete to begin implementation. The implementation must keep SR-1 through SR-6 as acceptance constraints, update the plan and execution report as behavior is learned, and stop claiming hermeticity wherever TTD evidence or ABI/reference routing is ambiguous. No unresolved plan finding blocks implementation.
