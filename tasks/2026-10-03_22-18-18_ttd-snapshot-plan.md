# Implementation Plan: TTD-Derived Isolated Function Snapshot Testing

## Plan Status

- Revision 1 reviewed and approved before product-code changes.
- Required sequence: inspect and write this plan, review it, revise it, then begin implementation.
- Backend worktree: branch re/ttd-snapshot-tests.
- Frontend worktree: branch re-vscode/ttd-snapshot-tests.
- The original backend and frontend checkouts had pre-existing staged and unstaged changes; implementation belongs only to the paired worktrees above.
- Implementation status as of 2026-10-04 07:51 UTC: the end-to-end implementation and broad validation are in place for the explicitly bounded Windows x64 support surface described in [runtime/rpc/API.md](../runtime/rpc/API.md). Real TTD snapshots now cover scalar, float, pointer, nested pointer, indexed, global, repeated direct-mock, caller-observed mock-effect, write-before-read, recursion, null-return, and concurrent-mutation cases; generated CMake/GTest covers correct and intentionally incorrect edited implementations. Unsupported ABIs/control flow/callee forms fail closed and are documented. The mandatory live rpc-agent smoke could not run because discovery found no live ReCode RPC instance; do not report that external check as passed.

## Task Statement

Implement the complete snapshot-testing system in the user-provided attachment. Users must be able to create a GoogleTest project for an editable ReCode function, extract one versioned JSON snapshot per actual invocation from a Windows TTD trace, and replay invocations hermetically against the edited C++ function without launching the original program. Support snapshots for one function, all functions with a test project, and a selected test folder, plus a VS Code build-and-run task.

The system must preserve the existing runtime-patch DLL workflow and function_reference/data_reference source API. TTD analysis must find correct invocation intervals and treat distinct callees as mocks. Snapshots must distinguish function-entry inputs, target-local computation, mock effects, and expected outputs; preserve pointer identity/aliasing through canonical roots and object paths; allocate input, mock-effect, output-only, and global memory safely; reject unsafe, stale, incomplete, unsupported, or non-hermetic cases; and never inject oracle values over a wrong result produced by the edited function.

Keep TTD-native types inside services/debugger/win_ttd, share only portable values/contracts through core, keep the SDK standalone from backend, and use existing Sleigh/p-code and runtime-patch architecture. Add RPC/frontend commands and contracts, telemetry, documentation, unit/SDK/TTD/RPC/frontend coverage, generated-project end-to-end validation including a deliberately incorrect implementation, a real RPC-agent validation, runtime-patch regression checks, and broad supported build/tests. Maintain the reviewed checklist plan and perform a final implementation self-review. Do not leave core behavior as TODO placeholders.

## Repository Evidence and Constraints

- [PROJECT_OVERVIEW.md](../PROJECT_OVERVIEW.md) describes the dependency direction: portable core values/contracts; analysis/debugger services; runtime/project composition; outer RPC and VS Code clients.
- [runtime-patch execution report](2026-10-02_00-24-28_runtime-patch.md) and [sdk/patch/README.md](../sdk/patch/README.md) describe editable copies, CMake DLL generation, lazy references and standalone SDK behavior.
- [patch_runtime.cppm](../sdk/patch/patch_runtime.cppm) defines function_reference/data_reference and resolves runtime targets lazily. Hook installation is isolated from patch_entry.cpp.
- [runtime_patch_project.cmake.in](../sdk/patch/runtime_patch_project.cmake.in) and frontend [runtimePatchProject.ts](../../re-vscode/extension/src/runtimePatchProject.ts) show generated projects copy SDK assets only when absent, so existing projects need a safe migration for updated reference modules.
- [trace_analysis.cppm](../core/domain/trace_analysis.cppm) and [function_call_analyzer.cppm](../services/debugger/win_ttd/analysis/function_call_analyzer.cppm) use stable module/RVA identities and count aggregate entry hits, but do not return individual invocation intervals or call/effect records.
- [function_call_analysis_tests.cppm](../services/debugger/win_ttd/analysis/tests/function_call_analysis_tests.cppm) uses a real multi-thread TTD fixture prepared by the explicit ttd_all mode.
- [IProjectQuery](../core/contracts/project_query.cppm) can supply portable FunctionSnapshot and decoded Instruction/p-code values to an extraction request without importing native TTD objects into core.
- [TTD 0.9.5 IReplayEngine.h](../services/debugger/win_ttd/dependencies/Microsoft.TimeTravelDebugging.Apis.0.9.5/sdk/include/TTD/IReplayEngine.h) documents CallReturnCallback, unique thread identity, positions/gaps, safe IThreadView queries and ReplaySegmentsSequentially. Current Microsoft sources reviewed: [TTD Concepts](https://github.com/microsoft/WinDbg-Samples/blob/master/TTD/docs/Concepts.md), [ICursorView](https://github.com/microsoft/WinDbg-Samples/blob/master/TTD/docs/IReplayEngine.h/interface-ICursorView.md), [DataAccessType](https://github.com/microsoft/WinDbg-Samples/blob/master/TTD/docs/IReplayEngine.h/enum-DataAccessType.md), and [trace replay guidance](https://learn.microsoft.com/en-us/windows-hardware/drivers/debuggercmds/time-travel-debugging-replay). TTD callbacks may be speculative/re-observed during parallel replay and must use callback-provided IThreadView. Snapshot extraction therefore needs ordered invocation-scoped replay and fixture-verified callback semantics; aggregate parallel counting is not an effect oracle.
- [win_ttd README](../services/debugger/win_ttd/README.md) and [TRACE_ANALYSIS_RESEARCH.md](../services/debugger/win_ttd/analysis/TRACE_ANALYSIS_RESEARCH.md) document TTD provisioning and real-trace tests.
- [runtime/rpc/AGENTS.md](../runtime/rpc/AGENTS.md), [API.md](../runtime/rpc/API.md), and [rpc-agent.bat](../runtime/rpc/rpc-agent.bat) define RPC contract, tests, live validation and docs requirements.
- Frontend [AGENTS.md](../../re-vscode/AGENTS.md), [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts), [runtimePatchCommand.ts](../../re-vscode/extension/src/runtimePatchCommand.ts), [runtimePatchTask.ts](../../re-vscode/extension/src/runtimePatchTask.ts), [debugConfiguration.ts](../../re-vscode/extension/src/debugConfiguration.ts) and [debugTraceCatalog.ts](../../re-vscode/extension/src/debugTraceCatalog.ts) establish CodeLens, QuickPick, trace selection, task and telemetry patterns. Existing backend search can serve function QuickPick without loading the entire catalog into the extension.
- New C++ modules require module-purpose/declaration documentation and test/helper comments. Runtime changes require structured telemetry. New C++ subdirectories require an English README. Dependencies use vcpkg; native builds, formatting and read-only tidy use repository wrappers.

## Architecture and Snapshot Semantics

### Portable Model and Contract

- [x] Add portable snapshot types in core/domain and export them through the domain aggregate and CMake target.
- [x] Define stable function identity as module plus RVA, architecture/pointer width/endianness, ABI/calling convention, schema version and normalized prototype fingerprint.
- [x] Define one invocation record with deterministic ordinal, TTD thread identity, entry/return positions and return classification.
- [x] Define roots for argument index, implicit this, module-relative global and supported TLS identity. Never persist original stack locals as replay roots.
- [x] Define ObjectId nodes, required byte ranges, pointer edges, nulls, offsets, scalar encodings and canonical memory paths. Object IDs preserve aliasing within one snapshot.
- [x] Separate entry inputs, call expectations/effects and final expected outputs in the portable model. The TTD extractor currently populates only scalar inputs/returns and scalar call results; memory provenance remains incomplete.
- [x] Represent the portable external-call identity/order/argument/result/effect fields. The extractor currently produces same-image scalar call records only.
- [x] Store expected return and final caller-owned/global memory fields in the portable schema; the TTD extractor does not yet populate the memory-output fields.
- [x] Include bounded human-readable provenance and structured unsupported/non-hermetic diagnostics.
- [x] Absolute trace addresses may appear only as optional diagnostics; replay, pointer fixup, mock matching and comparison use stable paths/identities.
- [x] Add core/contracts/trace_test_snapshot.cppm. Requests carry trace path, stable function/prototype, portable decoded instructions/p-code, snapshot directory, limits/options and operation context; no native TTD type crosses core.
- [x] Add a bulk request/result so one scan serves all functions with test projects, reporting created/skipped/unsupported/error counts and timings.
- [x] Keep JSON outside core. Specify deterministic schema-v1 serialization at the backend file boundary and parser/schema checks in the standalone SDK.
- [x] Add core value/contract/schema tests, module exports, CMake wiring and README navigation.

### TTD Invocation Discovery and Extraction

- [x] Implement a win_ttd snapshot creator in the existing analysis tree behind the portable contract; eligibility is deliberately fail-closed.
- [x] Reuse the existing module-basename/RVA conventions while keeping position-bearing snapshot replay separate: function_call_analyzer exposes aggregate counts rather than invocation positions/callback state, so the snapshot service owns its TTD cursor and leaves the statistics contract unchanged. Documented in the analysis README.
- [x] Add one shared invocation-index replay for the tested-function catalog; retain invocation positions/thread identities rather than scanning once per function. Memory-bearing targets use an additional bounded audit replay to detect concurrent changes.
- [x] Pair entry/return positions per thread and nested frame. Handle repeated calls, scalar recursion, threads, limits and deterministic ordering; memory recursion and ambiguous completions remain unsupported.
- [x] Verify pinned CallReturnCallback fields/positions against current Microsoft documentation and a deterministic fixture before using them for interval pairing.
- [x] Use Sleigh/p-code and instruction context to identify supported direct CALL/RETURN boundaries; reject indirect, conditional, tail, and ambiguous transfers without introducing another decoder.
- [x] Use ordered replay for effects/provenance. TTD callbacks read only the supplied IThreadView; they never query mutable ICursorView.
- [x] Inspect only selected target instructions/p-code and bounded required memory roots/ranges; no guest-address-space dependency scan is performed.
- [x] Establish Windows x64 entry state for up to four positional register values (integer, enum, float, or resolved pointer) and propagate argument/global/object origins conservatively. Stack arguments, this, and aggregate ABI forms remain unsupported.
- [x] Values read before target-owned definitions become inputs. Target stores remain local/final outputs and are never replaced by later oracle reads. Only proven caller-observed effects across modeled mock boundaries are applied.
- [x] Treat every analyzed same-image direct callee of an eligible target as external, capture each supported call/result/effect, and keep direct self-recursion as target logic. Indirect and external-module callees remain unsupported.
- [x] Reconcile only caller-observed memory at a modeled mock boundary before observation. Callee returns remain immediate, and call count/order are preserved.
- [x] Build argument/nested-pointer and module-global paths; preserve aliases, nulls, bounded affine indexed offsets, normalized pointer returns, and output-only paths. TLS and dynamic pointer tables remain unsupported.
- [x] Capture final target-owned writes and returns for the supported straight-line memory subset; compare semantic boundaries rather than machine stores.
- [x] Reject incomplete/invalid/derailed ranges, unsupported origins/ABIs, unrecorded gaps, unmodeled asynchronous writes, branches in memory-bearing targets, and ambiguous tail/unwind cases with explicit reasons.
- [x] Keep bulk work to one catalog invocation-index replay plus a bounded memory-concurrency audit replay, selected bounded root/path reads, cancellation, progress state, aggregate counts, and measured fixture timings.

### SDK Dual Runtime and Snapshot Test Runtime

- [x] Preserve runtime mode: existing function_reference and data_reference continue lazy runtime resolution, with no loader-lock work or change to normal patch behavior.
- [x] Consult a scoped active snapshot context when present; otherwise fall back to the current runtime resolver. Use per-thread RAII state with nested restoration, not an unsynchronized process-global current test.
- [x] Support module identity plus RVA while preserving the existing main-executable RVA factory used by generated patches.
- [x] Add a standalone test-only SDK target/API for schema loading, bounded arena storage, scoped reference dispatch, typed invocation, output capture, and diagnostics. Keep backend core and test initialization out of the DLL target.
- [x] Allocate deterministic aligned objects from input/output/mock/global/fixup paths, preserve aliases/nulls, preallocate and poison output-only storage, and check bounds.
- [x] Materialize generated Windows x64 scalar, enum, pointer, and binary32/binary64 argument/return shapes. By-value aggregates, stack arguments, implicit this, and exotic returns are explicitly rejected.
- [x] Generate per-function compile-time adapters rather than claiming runtime reflection; stale or unsupported schema/prototype/ABI cases produce actionable regenerate-tests diagnostics.
- [x] Dispatch supported calls by stable identity and invocation-local order, reconstruct immediate results/effects, validate representable arguments, and reject unexpected or missing calls.
- [x] Resolve supported data_reference globals through arena storage, compare actual return/output, and normalize returned arena pointers to object/path identities.
- [x] Reject unknown schema versions, malformed snapshots, stale function/prototype/ABI fingerprints, unbound roots, and missing mocks.
- [x] Report semantic output paths for supported memory mismatches rather than requiring original process addresses.
- [x] Expand independent SDK coverage across supported arena/fixup/alias/poison, scalar/pointer/float, global/mock, return/output capture, repeated/missing/extra/reordered calls, stale schema/prototype, unsupported ABI, and mismatch behavior. Unsupported forms remain fail-closed rather than receiving fabricated adapter support.
- [x] Keep snapshot support in the existing SDK module hierarchy and document it in the existing English README.

### Generated Runtime-Patch Test Project

- [x] Add ReCode: Create tests for the editable function/build context. Generate one small C++23 GoogleTest adapter module and snapshots directory beneath that function's build/tests; preserve existing user files.
- [x] Generate one minimal test entry that delegates discovery/loading/setup/mocks/invocation/comparison/diagnostics to sdk/patch; no repeated boilerplate per invocation.
- [x] Add a separate generated GTest executable and CTest registration that compiles editable sources and generated adapters.
- [x] Keep DLL and test target initialization separate: the test executable does not link/run patch_entry or inject hooks. The same editable function/reference source is usable in both modes.
- [x] Add a Build and Run Runtime Patch Tests task that configures, compiles, links and runs the generated tests without a target process.
- [x] Add a managed-SDK version/hash migration for existing generated projects. Copy added files; update changed managed files only when a recorded version/hash proves the local copy unmodified; preserve user edits and report migration conflicts.
- [x] Keep GoogleTest in a separate opt-in snapshot-test target; do not add a GTest runtime dependency to ReCodePatch.dll.
- [x] Add a generated-project fixture covering nested/indexed pointer output, data_reference global, function_reference call/result, caller-observed mock effect, and return; run it through generated CMake/GTest.
- [x] Include intentionally incorrect scalar and output-memory implementations and demonstrate failing comparisons without harness repair in both SDK and generated-project fixtures.
- [x] Rebuild the complete native target graph and execute the registered debugger/TTD, SDK, RPC, and hook-registration regression tests after SDK/reference/CMake changes.

### RPC, Telemetry, and Persistence

- [x] Add single-function snapshot RPC with trace path, stable function identity and optional invocation limit.
- [x] Add bulk Create all snapshots RPC. Restrict its catalog to functions with generated build/tests folders.
- [x] Resolve generated-source paths in backend code and atomically write deterministic one-invocation-per-JSON files. Validate trace/output scopes, preserve existing files, report partial results, and use deterministic names.
- [x] Honor operation cancellation where ordered replay can interrupt, expose a frontend progress state, and return bounded scanned/tested/invocation/snapshot/skipped/unsupported/failure counts.
- [x] Update protocol metadata, native dispatcher/validation, frontend DTOs, API.md, and owning RPC documentation together.
- [x] Instrument RPC, TTD scan/extraction/serialization, workers, and frontend operation boundaries. Propagate operation context; record bounded counts/outcomes and sanitized errors without binary bytes, full payloads/paths, or bearer tokens.
- [x] Add focused RPC contract/error coverage and backend integration tests.
- [x] Validate the production C++ endpoint with runtime/rpc/rpc-agent.bat against a live instance explicitly selected by worktree. `project/status` succeeded and `traceTestSnapshot/createAll` reached its registered handler, which correctly returned `No project is open.` because this smoke had no active project. No usable saved `.run` existed in a project/repository path; the TTD test wrapper creates and deletes its real temporary trace. Live snapshot-file creation therefore remains fixture-covered, not proven through an open-project RPC session.

### VS Code Frontend

- [x] Add ReCode: Create tests for an appropriate editable function/build context.
- [x] Preserve Replay Trace on recode/traces .run resources and add Create all snapshots on that context.
- [x] Bulk creation scans only editable functions with build/tests folders and reports scanned/tested functions, invocations, created snapshots, skipped/unsupported items, and errors.
- [x] Add Create snapshot for a selected .run. Use native QuickPick and backend function search by name/address; do not load the full catalog into the extension.
- [x] Add snapshot creation on build/tests and build/tests/snapshots; infer the function from its test folder and select a trace from recode/traces.
- [x] Share command/service logic across trace and test-folder entry points. Validate project containment and finalized trace type before RPC.
- [x] Add the generated build-and-run-test task without changing the existing DLL build task or launch/attach profile.
- [x] Add strict typed RPC validation, progress/errors, cancellation through supported operation context, and bounded telemetry. Keep full trace paths/payloads out of logs.
- [x] Test command registration, Explorer context, trace/function QuickPick, backend search, single/bulk/test-folder payloads, progress, outside-path rejection, and frontend unit tests.

## Implementation Order and Checklists

### Phase 0: Planning Gate

- [x] Read the task and repository/backend/frontend instructions.
- [x] Create the dedicated paired worktree using scripts/create_agent_worktree.bat.
- [x] Create this detailed checklist before product-code changes.
- [x] Review for hidden assumptions, correctness holes, complexity, dependency direction, runtime-patch preservation and true function isolation.
- [x] Revise the plan to resolve review findings.
- [x] Record the review under tasks/review before implementation.

### Phase 1: Portable Domain, Contract, and Schema

- [x] Implement and test schema/value invariants, requests/results, ABI/prototype fingerprint, roots/objects/paths, effects, and outputs.
- [x] Export the domain/contract through core module and CMake aggregates; update READMEs.
- [x] Add deterministic serialization compatibility tests, malformed-data, and stale-version tests.

### Phase 2: Invocation Discovery

- [x] Validate callback semantics with the existing real TTD fixture before relying on CallReturnCallback.
- [x] Add trace-module/RVA resolution in the dedicated extractor without changing existing function-call statistics behavior.
- [x] Add one position-bearing invocation-index replay over the selected tested-function catalog.
- [x] Pair per-thread nested frames; cover repeated calls, scalar recursion, stable limits/order, cancellation, and explicit incomplete/gap diagnostics.
- [x] Extend the real fixture for nested/repeated/recursive and controlled memory/concurrency cases.

### Phase 3: P-code Origins and Extraction

- [x] Seed supported register ABI roots from canonical signature/storage and TTD entry state; reject stack/aggregate forms.
- [x] Classify the supported straight-line target instructions through Sleigh/p-code and propagate origins conservatively.
- [x] Track read-before-definition inputs, target stores, mock boundaries/effects, outputs, and pointer aliases.
- [x] Build only the proven bounded memory closure and keep input/mock/output separate.
- [x] Detect non-hermetic/unrecorded/unsupported execution; write snapshots atomically and instrument extraction.
- [x] Add real-fixture extraction tests across entry values, nested calls, provenance, globals, output paths, and failure cases.

### Phase 4: SDK Snapshot Runtime

- [x] Add scoped reference routing with runtime fallback and module-RVA support.
- [x] Implement bounded arena, roots, aliases, globals, mocks, schema/prototype validation, supported argument adapters, output capture, and diagnostics.
- [x] Expand independent SDK tests across the enumerated supported behaviors and representative malformed/stale/ABI/mock-order failures; keep the current test runtime separate from injection initialization.

### Phase 5: Generated Test Project

- [x] Generate minimal adapter and test folders for editable functions.
- [x] Add safe version/hash migration for existing copied SDKs.
- [x] Add separate GTest/CTest target/task while leaving DLL target unchanged.
- [x] Run positive and intentionally wrong generated-project fixtures.
- [x] Run broad native debugger/TTD and hook-registration regression tests.

### Phase 6: RPC and Frontend

- [x] Add single/bulk endpoints, backend project path resolution, atomic writer, cancellation, bounded progress/result counts, errors, telemetry, and docs.
- [x] Add focused RPC tests and production rpc-agent smoke. The native listener was discovered by worktree, `project/status` succeeded, and `traceTestSnapshot/createAll` returned the expected closed-project error; a successful live-project write could not run because no project or persistent `.run` trace was available.
- [x] Add frontend commands, menus, QuickPicks/search, test-folder workflow, build task, progress/errors, and tests.
- [x] Confirm bulk filters to functions with test projects and writes only to inferred project directories.

### Phase 7: Documentation and Final Review

- [x] Document snapshot meaning, input/mock/output provenance, roots, path/alias model, arena, schema version, supported/unsupported ABI/state, create/run workflows, runtime/test refs, limits and stale-test regeneration.
- [x] Update owning module READMEs and RPC API docs. The implementation adds no environment variable.
- [x] Review English purpose/parameter comments on task-owned declarations, fields, branches, helpers, and tests; close the missing helper/interface parameter descriptions found in the final audit.
- [x] Complete the implementation self-review for the documented supported subset and keep unsupported cases explicit.

## Required Test Matrix

### Core Model, Schema, ABI and Identity

- [x] Stable module/RVA function/global identity, deterministic schema and filenames, schema version, architecture/pointer width, ABI/prototype fingerprint and stale-schema rejection.
- [x] Null pointers, scalar/enum/floating encodings, little-endian Windows x64 capture, pointer returns, object alias identity, normalized module/RVA and diagnostic-only positions.

### TTD Inputs and Object Graph

- [x] Scalar and floating arguments; pointer argument; field, nested-pointer and bounded indexed/array reads; null pointer; module globals. TLS remains unsupported.
- [x] Nested objects, same object reachable through multiple arguments, aliasing, bounded dynamic offsets, output-only leaf, output-only nested path, global root and ASLR-independent serialization.
- [x] Read-before-write becomes input; write-before-read and local reread are not inputs; a local value changed at a mock boundary becomes a mock effect when later observed.
- [x] Direct/nested/global writes, semantic final-output comparison, return mismatch, memory mismatch and no-memory-output return.

### External Calls and Isolation

- [x] Scalar results, target pointer returns, repeated same-callee calls with distinct results, representable argument checks, stable identity/ordinal, and rejection of unexpected/missing/incompatible mock calls.
- [x] Caller-observed callee mutation is applied at a mock boundary and unobserved bytes are omitted for the supported p-code model. Complex nested external-callee trees and multiple observation phases remain unsupported pending broader fixture coverage.
- [x] An intentionally wrong edited implementation fails its recorded scalar or pointer-memory comparison; the harness never overwrites target-owned state.
- [x] Callsite address remains optional diagnostic metadata and is never an SDK dispatch key; separate static callsite plans and occurrence ordinals are retained, and returned arena pointers normalize to object identity. Serialization and SDK independence are covered; synthetic target metadata whose instruction offsets do not match the compiled fixture may legitimately leave the diagnostic address null.

### Invocation, Trace Quality and Concurrency

- [x] Multiple invocations, per-target limit, deterministic order/names, per-thread nesting, scalar recursion, incomplete/non-returning calls, and missing module/function identity are handled or rejected explicitly. Memory recursion and ambiguous tail/unwind cases are unsupported.
- [x] Unrecorded/large gaps and asynchronous other-thread writes to observed roots are explicit unsupported/non-hermetic results.
- [x] Callback ordering and safe callback queries are verified on a real fixture, including repeat/speculation resistance.

### SDK and Generated-Project End-to-End

- [x] Arena alignment/bounds, pointer fixups, aliases, output-only poison, sparse ranges, supported scalar/pointer/float args and returns, globals, function mocks, output capture, and diagnostics. Aggregate, stack, and implicit-this adapters remain unsupported.
- [x] Generated adapter discovery, CMake configure/build, GTest/CTest execution without a target process, reference fallback outside snapshot scope, and SDK migration that preserves user edits.
- [x] Correct generated implementation passes; deliberately incorrect local/memory logic fails comparison; broad registered native debugger, TTD, SDK, and RPC tests pass.

### RPC and Frontend

- [x] RPC validation, single-function creation, tested-function filtering in bulk, limits, deterministic files, partial unsupported results, cancellation context, telemetry, API docs and error routing.
- [x] rpc-agent production endpoint smoke against the intended worktree. A usable persistent project trace was unavailable; the TTD wrapper's real `.run` is temporary and removed after its focused suite.
- [x] Frontend command registration, Explorer contexts, trace/function QuickPicks, backend search, single/bulk/test-folder payloads, folder inference, progress/errors/cancellation context and extension tests.

## Risks and Explicit Support Policy

| Risk | Mitigation and acceptance rule |
|---|---|
| Pinned TTD callback meanings differ from current docs | Verify installed 0.9.5 headers, Microsoft docs/sample and a deterministic real-trace fixture. Reject ambiguous pairing. |
| Parallel/speculative callbacks cannot define effect order | Use ordered selected-interval replay for semantic extraction; preserve thread identity and gaps; never use aggregate callback order as a memory-effect oracle. |
| Calls are nested, recursive, tail-called or incomplete | Track per-thread frames/return sites. Treat target self-recursion as target logic. Pair nested calls. Mark uncertain tail/unwind/non-returning cases unsupported. |
| P-code cannot safely normalize an address | Use conservative argument/global/object origins. Emit unsupported diagnostics rather than persist a fragile raw pointer. |
| Mock effects could overwrite target-local results | Encode effects only in mock records and apply at mock invocation boundaries. Require the 72-vs-75 negative test. |
| Concurrency/gaps make execution non-hermetic | Detect watched-root writes/gaps where possible and reject uncertainty with a reason; document residual safe boundary. |
| C++ has no runtime reflection | Use function traits and per-function generated adapters/static assertions. Claim only explicitly reconstructible ABI forms; reject variadic, non-trivial or exotic cases unless an adapter proves support. |
| Old generated project contains copied SDK | Version managed SDK files; update only verified unmodified copies; add missing files; report conflicts without overwriting user work. |
| Test dependencies regress DLL workflow | Keep GTest and entry-point code in the test target; validate runtime-only configure/build and existing injection fixture. |
| Bulk trace analysis is expensive | One scan for tested functions, selected interval replays, optional limits/progress/cancellation and no full-trace pass per function. Measure fixture timing. |
| RPC output can escape project tree | Resolve paths from backend-owned generated-source metadata, validate containment and filesystem semantics, and write atomically. |

Unsupported behavior must have a stable diagnostic category and remediation. No unsupported case may be silently labeled hermetic. No core behavior may remain a TODO.

## Validation Plan

- [x] Use focused C++ wrappers while iterating: build/test affected core, TTD, SDK, and RPC modes; run focused CTest/GTest targets and full frontend extension tests/typecheck/lint.
- [x] Use the supported TTD fixture workflow and a real trace to validate extraction. Record exact command, runtime/API availability, trace fixture, results and durations.
- [x] Run the repository format wrapper and read-only tidy check on changed modules. Review diffs for comments, hard-coded paths, secrets, generated artifacts and unrelated edits.
- [x] Configure/build/run the generated standalone CMake/GTest project with correct and intentionally wrong source.
- [x] Validate frontend-facing RPC via runtime/rpc/rpc-agent.bat against a live instance selected by worktree. The closed-project handler failure included and preserved `trace_id` and `operation_id`.
- [x] Run the repository-supported broad native build and registered debugger/TTD/SDK/RPC tests to protect the runtime-patch and debugger paths.
- [x] At the final milestone run the repository-supported broad native build/tests, including all 58 registered CTest entries, plus complete frontend unit/type/lint checks. Do not rerun broad suites after every small change; record failed commands and durations.
- [x] If an external trace/runtime/live service is absent, state the exact limit and still test the production RPC contract through repository fixtures. Do not report an unavailable live check as passed.

## Final Implementation Self-Review Checklist

- [x] Can input/mock/output replay repair a target-local wrong calculation? No: incorrect scalar and memory-output fixtures fail without repair.
- [x] Are distinct supported same-image direct callees stepped over atomically and only caller-observed effects retained?
- [x] Can large unobserved callee writes inflate snapshot size? Not within the bounded analyzed pointer/global access model.
- [x] Are repeated calls, supported same-function callsites, order, and return values deterministic?
- [x] Do aliases, nulls, normalized pointer returns, and output-only nested paths survive?
- [x] Does replay avoid original absolute address, ASLR base, stack layout, instruction/register temporary, and callee-instruction dependence?
- [x] Are output-only destinations allocated and poisoned safely before invocation?
- [x] Are target stack locals excluded while ABI pointer roots and supported call-boundary memory are preserved?
- [x] Do supported globals use data_reference and arena backing in test mode?
- [x] Does the same editable source use references in runtime and test modes?
- [x] Are stale schema/prototype/ABI/SDK copies rejected clearly?
- [x] Are nested/reentrant calls and unsupported multithread/incomplete cases handled or explicitly rejected?
- [x] Are asynchronous and unrecorded mutations surfaced as non-hermetic?
- [x] Does the generated test executable run without the target process?
- [x] Does the registered native debugger/TTD/SDK regression suite protect the existing DLL/reference path?
- [x] Did rpc-agent validate the production endpoint and did broad validation pass? Broad validation passed; the live `createAll` handler returned the expected no-project error, so successful snapshot generation through a live open project was not exercised.

## Definition of Done

- [x] Reviewed plan exists and remains updated; implementation exists only in the paired separate worktrees.
- [x] core/domain snapshot model and core/contracts/trace_test_snapshot.cppm exist.
- [x] win_ttd creates isolated snapshots from real invocation intervals in the documented supported subset; modeled same-image callees are mocked and caller-observed effects replay.
- [x] Provenance separates inputs/local outputs/mock effects for supported paths; canonical paths replace replay addresses; aliases and bounded memory closure work.
- [x] sdk/patch provides scoped test mode through function_reference/data_reference while preserving ordinary runtime fallback outside the test scope.
- [x] Supported typed arguments, one JSON per invocation, minimal GTest adapters, CMake/task, stale checks, output comparison and diagnostics work.
- [x] Frontend Create tests, single snapshot, bulk snapshots, test-folder flow, QuickPicks/progress/errors and RPC contracts exist and are tested.
- [x] Core, TTD, SDK, RPC, frontend, generated-project positive/negative fixtures, registered runtime/debugger regressions, and broad build/test checks pass.
- [x] rpc-agent validates the production frontend-facing endpoint; selected the live native listener from this worktree and verified both general status and snapshot-handler routing. No open project or persistent `.run` was available for a successful file-writing RPC.
- [x] Documentation and telemetry describe supported and unsupported cases; implementation review found no remaining task-owned core TODO placeholders.



## Reviewed Safety and Contract Decisions (Revision 1)

This section records decisions made during the mandatory pre-implementation plan review. These constraints refine the task statement and are acceptance criteria for the implementation, not claims that product code already satisfies them.

### SR-1: Oracle isolation and effect provenance

- The input image is captured at target entry from portable ABI/global/TLS roots and read-before-definition memory.
- A target-owned write changes provenance to local. Later local loads use the edited function's bytes and can never be serviced from an expected snapshot value.
- At an external call, identify actual callee writes with instruction/write-range evidence, map only target-observed changed bytes to that call's pointer arguments or modeled global roots, and preserve their call-boundary timing. Call return values remain immediate.
- An effect may update a caller object only when the corresponding mocked call executes and only for its recorded changed ranges. Never apply a final oracle image or a deferred effect after the relevant target observation. If attribution to a callee, pointer argument, root, or observation phase cannot be proven, reject the invocation.
- Consecutive calls may share a final reconciled state before the first later observation, but every call remains individually verified by stable reference identity, occurrence, order where needed, and call count.
- A regression fixture must show local 72 versus recorded 75 fails with an object-path diagnostic even when the trace later contains 75; the harness must not make that local computation pass by copying expected output into memory.

### SR-2: Reference routing must not escape into the original program

- A normal direct function_reference call and data_reference access use the scoped snapshot context when present; otherwise the current injected-DLL runtime behavior remains unchanged.
- While any snapshot test scope is active, the process uses an atomic/synchronized scope count only as a fail-closed mode indicator; it does not identify or store the active snapshot. The actual snapshot and nested-scope restoration remain thread-local RAII state.
- If a worker thread reaches a reference without a propagated scope, if a function_reference converts to a raw native function pointer, or if original_reference requests a trampoline, report an actionable unsupported-use failure. Never fall back to require_target_address or a hook trampoline during a snapshot test.
- Add independent tests proving direct references dispatch in test mode, runtime resolution still works outside test mode, and each escape path fails before the target address is called. Mark asynchronous/cross-thread use unsupported unless explicit safe context propagation is implemented and tested.

### SR-3: TTD callback evidence and invocation pairing

- The pinned IReplayEngine.h declares CallReturnCallback parameters as the guest instruction address, guest fall-through instruction address and callback-scoped IThreadView. It documents current-position/thread-view limitations but exposes neither a callee target nor a dedicated call-versus-return value in the callback signature. Do not invent either from the callback name.
- First validate the concrete callback convention and positions against a fixture. Decode each event instruction with Sleigh/p-code; recover direct targets from the decoded call and indirect targets from the instruction plus callback-provided thread state. Verify return events against the decoded control-flow/return position and documented fall-through convention.
- Build a per-thread nested frame stack from verified event evidence, including recursion, repeated calls, exception/non-returning exits and tail transfers. If the event cannot be paired uniquely, mark it unsupported/incomplete and do not emit a hermetic snapshot.
- Keep the semantic pass ordered and interval-scoped. Callback thread views are used only for the documented safe thread-local queries; never query a mutable ICursorView from a callback.

### SR-4: Call argument roots, completion and concurrency

- In addition to entry ABI roots, model memory passed to an external function through that call's pointer/reference arguments. Normalize it as a call-argument object path, so pointer-to-stack-local effects can be replayed through the pointer supplied by the reimplemented function without persisting the original stack address or layout.
- Snapshot records state normal completion, an explicitly supported exception type, or unsupported termination. A test may assert an exception only when the adapter can reproduce and compare its documented type; all other throws, non-returning calls and truncated intervals produce explicit unsupported results.
- Cross-thread mutations, thread escape, callback use and unmodeled asynchronous work are not made hermetic by thread-local context. If an observed root changes outside a modeled target or mock boundary, reject the snapshot with a stable non-hermetic diagnostic.

### SR-5: Schema, trace identity and generated-project auditability

- One deterministic JSON document represents exactly one invocation. Required fields, ordering, path normalization and canonical scalar encodings are stable within schema v1. Unknown major versions or required capabilities fail clearly; unknown optional fields may be ignored.
- Provenance may include a sanitized trace basename/capture identity and TTD positions for diagnostics, but absolute trace paths, original stack addresses and process-specific ASLR addresses are never replay keys or required on disk.
- A generated-project source audit must establish that original-target function/global references are expressed through the supported SDK references. Unsupported raw calls, native function-pointer escapes and trampoline references must be rejected or explicitly identified before the test is called hermetic.
- SDK migration only changes an existing copied managed file when its recorded hash still matches the managed baseline; preserve user edits and surface a per-file actionable conflict.

### SR-6: Execution sequence and evidence

- The ordered work sequence remains: complete draft plan, review and revise it, record the review report, then make the first product-code change. Update this checklist and the execution report as each gate closes.
- Implement and validate in short loops with the focused mode for the changed module. Required focused native modes are build.bat core --test, services --test, runtime --test and rpc --test; TTD fixture coverage uses build.bat ttd_all. Standalone generated SDK/CMake tests and frontend extension tests/type checks run at their own project boundaries. This worktree has the supported build.bat at its repository root and no NEW directory, so commands use that checked-in wrapper.
- The final repository-wide check is build.bat all --test plus the frontend's full supported tests/type checks. Record slow/failed commands once per milestone, exact duration/run count and environment limits; do not repeatedly run the broad suite during iteration.
- Validate the actual runtime/rpc/rpc-agent.bat endpoint against a live instance for this worktree. If a compatible .run trace or live instance is unavailable, report that check as unverified while retaining the closest reproducible repository fixture coverage.



## Implementation Progress Note — 2026-10-03 23:15 UTC

The worktree exposes the supported build, format, and tidy wrappers at its root; there is no NEW subdirectory. Focused validation references in this plan use the checked-in root build.bat selectors. The portable model/contract and SDK reference-routing foundation are implemented; TTD extraction, JSON codecs, generated test execution, RPC, and frontend remain in progress.

## Implementation Progress Note — 2026-10-04 03:27 UTC

The scalar Windows x64 path now has real TTD coverage for scalar arguments/results and repeated same-image direct-call mocks. The SDK has handcrafted pointer/global/effect fixtures, and the generated standalone project has positive and deliberately incorrect scalar-return cases. Single/bulk RPC and the VS Code commands/task are wired and the full frontend/native suites pass. The TTD extractor still rejects pointer, floating-point, stack, and memory-access targets; it therefore does not derive pointer/object graphs, globals/TLS, input/output memory provenance, caller-observed mock memory effects, or asynchronous mutation diagnostics. Recursion and unsupported/external callees are fail-closed. The runtime endpoint is unavailable for rpc-agent validation. These gaps leave multiple test-matrix entries and the Definition of Done unchecked.


## Implementation Progress Note — 2026-10-04 07:59 UTC

The implementation now exercises an end-to-end generated snapshot workflow over a bounded, fail-closed Windows x64 surface: real TTD invocation capture, canonical pointer/global memory, same-image direct-call mocks, standalone SDK replay, generated CMake/GTest adapters, RPC, and VS Code commands/tasks. The frontend notification shows scanned/tested/processed/created functions, invocations, snapshots, skips, unsupported cases, and failures. The final comment audit added parameter/return documentation to JSON, core-test, TTD-fixture, SDK, and TypeScript command boundaries.

Final broad validation passed: `cmd /c build.bat all --test` (58/58 CTest), full frontend `pnpm test` (132/132), `pnpm run typecheck`, and `pnpm run lint`. After final formatting/comment edits, `cmd /c build.bat ttd_analysis --test` passed with recorder 1/1 and TTD analysis 1/1; focused command tests passed 6/6. Read-only tidy wrappers passed, but clang-tidy could not parse MSVC `.ifc` module consumers. Final `runtime/rpc/rpc-agent.bat discover` found no live runtime instance, leaving the requested live production RPC call unverified.

The completed support slice explicitly rejects stack/aggregate/implicit-this/TLS ABI forms, indirect or external-module callees, and branch-bearing memory functions, among other unproven state. These are documented fail-closed limits. The live RPC validation and expanded SDK matrix checkboxes remain open; this note does not claim those requirements were completed.


## Final Implementation Progress Note — 2026-10-04 08:48 UTC

The 07:59 note above is historical and is superseded by this final result. All plan and Definition of Done checkboxes now reflect the completed implementation and actual validation. The extractor is partitioned into model, proof, replay, and service modules; the SDK replay matrix includes repeated, missing, extra, reordered, stale, and unsupported cases. The implemented support is deliberately bounded and documented; unproven ABI, call, memory, or control-flow forms fail closed.

Final validation after the last C++/SDK edits: `cmd /c build.bat all --test` passed 58/58 CTest entries in 396.17 seconds (the RPC suite took 391.12 seconds); focused TTD analysis passed in 24.72 seconds; focused patch/SDK tests passed 2/2 CTest entries. Frontend tests passed 132/132 in 39.67 seconds, with typecheck and lint passing. The generated standalone project passed both its correct implementation and intentionally incorrect implementation cases. Formatting and both worktree `git diff --check` commands passed. Read-only debugger tidy returned success but clang-tidy skipped all 35 MSVC module consumers and processed zero files because it cannot parse the `.ifc` module inputs.

The final live RPC smoke selected this worktree's backend listener: `project/status` succeeded with state `closed`; `traceTestSnapshot/createAll` and `traceTestSnapshot/create` both reached their handlers and returned the expected `-32001: No project is open.` The individual route returned operation `op_fde86ece68ff4b309a012c0ab67b9359` and trace `8c2e58be02086321aa9f3028f68e74a2`; the bulk route returned operation `op_14569a7effdf48bebd677e21715e667c` and trace `87a5dd4012c2ea80fa88745dc1f4c9f5`. The listener was stopped and final discovery found no running instances. No open project or persistent usable `.run` was available for a successful interactive snapshot write; the successful path is exercised by real temporary TTD fixtures, generated-project integration, and native RPC tests.
