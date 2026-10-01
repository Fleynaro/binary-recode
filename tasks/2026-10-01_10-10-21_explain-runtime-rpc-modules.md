# Explain Runtime RPC Module Responsibilities

## Task Statement

Explain the responsibilities of `runtime/rpc/backend_service.cppm`, `runtime/rpc/debugger_sessions.cppm`, and `runtime/rpc/high_pcode_simplifier.cppm`. Determine whether they contain complex domain logic, whether that logic belongs in the RPC boundary, and which parts merit extraction. Base the explanation on the actual modules and their dependencies. Do not refactor production code unless separately requested.

## Execution Timeline

- 2026-10-01 10:10:21 UTC: began read-only inspection of the three named modules and their callers.
- 2026-10-01 10:12–10:16 UTC (approx.): traced the RPC entry path, class state and responsibilities, CMake ownership, API contract, and existing simplifier tests; checked the current `REFACTOR.md` proposals against the user's thin-RPC-boundary question.
- 2026-10-01 10:18 UTC: confirmed file sizes and source references, then completed this report and the architectural explanation. Total elapsed wall-clock time: approximately 8 minutes 21 seconds.

## Implementation Details

No production files were changed. The work was source inspection to distinguish protocol-edge concerns from application, lifecycle, and graph-transformation logic.

- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm): inspected `BackendService`'s exported role, `handle` dispatch, debug-session delegation, endpoint groups, high-P-Code endpoint, and mutable state. The module is 7,721 lines. Its class owns project/runtime state, process-local listing indexes and markers, P-Code caches, bookmarks/breakpoints/settings, generated-source artifacts and overlays, and request synchronization in addition to JSON method dispatch.
- [`runtime/rpc/debugger_sessions.cppm`](../runtime/rpc/debugger_sessions.cppm): inspected `DebugSessionRegistry` and its session records and collaborators. The module is 2,270 lines. It combines JSON method handling with live/recorded session orchestration, worker routing, lifecycle, breakpoint/watchpoint state, event synchronization, and thread/stop behavior.
- [`runtime/rpc/high_pcode_simplifier.cppm`](../runtime/rpc/high_pcode_simplifier.cppm): inspected the 411-line graph rewrite. It is a focused transformation that contracts safe single-use COPY chains while retaining semantic boundaries, provenance, and stable surviving identities. Its public function currently takes and returns `JsonValue`, coupling a pure algorithm to the RPC DTO representation.
- [`runtime/rpc/API.md`](../runtime/rpc/API.md): checked the documented `highPcode/get` wire behavior and compatibility contract.
- [`runtime/rpc/CMakeLists.txt`](../runtime/rpc/CMakeLists.txt) and [`runtime/rpc/tests/CMakeLists.txt`](../runtime/rpc/tests/CMakeLists.txt): confirmed all three implementation modules are built in the RPC library and that the RPC test executable combines service integration coverage and simplifier cases.
- [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm): inspected endpoint contract tests and the eight `HighPcodeSimplifierTest` cases, which cover copy contraction, fan-out, semantic boundaries, constants, named storage, loop-carried/indirect memory dependencies, and edge-only values.
- [`REFACTOR.md`](../REFACTOR.md): compared the current plan. It proposes endpoint handler classes under `runtime/rpc/service/` and currently keeps `high_pcode_simplifier.cppm` as an RPC module. This is a reasonable first file-size decomposition, but it does not fully achieve a thin RPC edge because most use-case handlers would still be owned by the RPC package and the simplifier would still consume JSON.

Architectural conclusion: `runtime/rpc` should own transport/protocol concerns such as method dispatch, request validation, DTO conversion, protocol error mapping, and notification framing. `BackendService` currently goes well beyond that boundary. The debugger registry is a stateful application/session coordinator, not a simple adapter. The High-P-Code simplifier is already cohesive and should not be subdivided, but should be moved behind a transport-neutral graph representation if the goal is to make the RPC package a thin edge. Keep the existing wire contract stable while extracting these responsibilities incrementally.

## Problems and Resolutions

- An initial broad symbol search returned too much output to use efficiently. Follow-up inspection was narrowed to class declarations, entry points, collaborators, CMake target membership, API documentation, and relevant test cases.
- One exploratory read used an incorrect path for the core decompilation module and another used an incorrect frontend-relative path; those lookups returned file-not-found errors. The core source was then located at `core/domain/decompilation.cppm`; the frontend contract was not needed to answer this architectural question. No source or test failure occurred.
- Some batched output was truncated. Targeted reads and `Select-String` checks recovered the needed responsibilities, sizes, test coverage, and plan details.
- There is a layering decision not resolved by this inspection: whether the High-P-Code transformation belongs in a runtime graph-view/presentation package or a decompiler service. The latter should only be chosen if a transport-neutral graph type can be introduced without importing RPC JSON or creating a target cycle. This remains a design choice for the implementation plan, not a blocker to the recommendation that the algorithm leave the RPC boundary.

## Validation

- Manually inspected the named source modules, their CMake target membership, the `highPcode/get` API entry, the relevant existing tests, and the current refactoring plan.
- Confirmed source sizes with PowerShell line counts: `backend_service.cppm` 7,721 lines; `debugger_sessions.cppm` 2,270 lines; `high_pcode_simplifier.cppm` 411 lines.
- No build or test command was run. This task requested architectural analysis only and made no production-code changes; the existing test suite was inspected to identify behavioral contracts that any later extraction must preserve.
- No formatting or static-analysis command was run because no C++ source was modified.
- Final response links point to the inspected modules and tests.

## Performance and Process Reflection

- Total wall-clock duration: approximately 8 minutes 21 seconds, from 10:10:21 to 10:18:42 UTC.
- Time allocation (approximate): 6 minutes investigating source, dependencies, tests, and the existing plan; 1 minute composing this report and response; about 1 minute for command/tool overhead and recovering from the incorrect paths/truncated output.
- Source-inspection command batches were short, generally 0.1–0.5 seconds each. One path lookup failed and was immediately corrected; it cost less than a second of command time, with the larger cost being a few minutes of elapsed investigation/context switching overall.
- Builds/tests: 0 runs, 0 duration. A build would not validate the architectural judgment and was intentionally skipped; relevant test behavior was read directly.
- Parallel agents/worktrees: none; there were no conflicts, rebases, blocked files, or duplicated implementation work.
- For a similar task, starting with the three module entry points and focused dependency/test searches would avoid the initial broad scan and incorrect-path detour.

## Final Outcome

- Completed the requested explanation based on actual source and test evidence.
- No production code or `REFACTOR.md` was changed. The user asked for an assessment, not a plan rewrite or implementation.
- Main follow-up, if the user wants the written refactoring plan aligned with this architectural boundary: revise it so endpoint validation/serialization remains under `runtime/rpc`, stateful debugger coordination and project/source use cases move to transport-neutral service/runtime packages, and the High-P-Code simplifier operates on a typed graph DTO outside the RPC package.
- Risks for later work: preserve endpoint JSON/API behavior, request and session serialization guarantees, worker/replay lifecycle ordering, event delivery, error mapping, graph provenance and ID stability, and run the existing focused and full test suite after implementation.
