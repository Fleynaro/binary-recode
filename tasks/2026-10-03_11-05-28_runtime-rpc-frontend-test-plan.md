# Runtime RPC and Frontend Test Plan

## Objective

Protect observable ReCode behavior while runtime/RPC and frontend internals are refactored. The plan prioritizes contract tests and workflows that cross component boundaries, then broadens into UI flows, real-backend workflows, race conditions, and performance checks. Every proposed test below includes the behavior it should establish and the reason it is valuable.

This is a proposal only. It does not claim that the suggested tests have been implemented or run.

## Evidence Reviewed

### Commit window and feature trends

The seven-day window is 2026-09-26 16:05:28 through 2026-10-03 16:05:28 in the client timezone (UTC+05:00), equivalent to 2026-09-26 11:05:28 through 2026-10-03 11:05:28 UTC. `git rev-list` found 93 backend commits (12 merge commits) and 72 frontend commits (11 merge commits) in that window. The proposals focus on runtime and user-visible feature commits; documentation-only and unrelated commits were not treated as new runtime behavior.

Backend changes with the most bearing on regression strategy:

- Runtime responsibilities and RPC endpoint groups were extracted in `cc49165`, `7d0defb`, `2b91716`, `a793408`, and `9332d9c`. These moves make seam-level behavior tests especially important: callers should not need to know which service owns a method.
- Native debugging, source-address mapping, decompiled variables, breakpoint workflows, and line stepping landed in `d92eb03`, `928b1d5`, `89a0ef4`, `4973fff`, `26acb95`, and `0f936cb`.
- High P-Code graph simplification and SSA edge metadata landed in `0c55a47`, `3f9ee3e`, and `a039032`; CFG leader recovery was corrected in `1806740`.
- Offline TTD replay and call-aware stepping landed in `db906f4`, `3a3de8c`, and `4ce88f3`.
- Structure bitfields and RPC editing support landed in `5d83081` and `5628474`, with analyzer fixtures and layout-validation changes in `7f1da90`, `a45c590`, and `57b66c0`.
- Provider-neutral trace recording was added in `f286035`, followed by sidecar/PID-zero handling in `1c7e06b`.
- Runtime patch injection and PDB-backed debugging landed in `ba53e52` and `27c29f3`; generated-source conventions and lazy trampoline aliases changed in `3c29d0a`, `053f0b4`, `5e5be89`, and `73e567b`.

Frontend changes with the most bearing on regression strategy:

- Native VS Code debugging and listing integration began in `6964705`; runtime-image mapping, scopes, coverage, and named/one-shot/memory breakpoints followed in `6781c60`, `5e0a21f`, `c97ce97`, and `3a5858a`.
- Source breakpoint mapping, owner synchronization, duplicate rejection, and listing/editor refresh changed in `b907faa`, `bf5aaa6`, `cadd5eb`, `6745b9d`, and `490edc5`.
- Trace recording UI and provider plumbing landed in `609af4c`, with global shortcut support in `2e19b84`.
- Offline TTD controls and call-aware stepping landed in `72ace53`, `2a50252`, `71cab88`, and `2273279`.
- High P-Code graph focus, selection mapping, subgraph tabs, search, and pan interactions changed in `c86f41d`, `bc8261c`, `2b5a3da`, `007aa82`, `1bb6c89`, `e9ca72d`, and `6ce5340`.
- Type and prototype editors, including bitfield-width editing and generated-header actions, changed in `d16b6d0`, `56890be`, `c12073e`, `f62df33`, `d2bfe1d`, and `588c25a`.
- Editable runtime patches, build tasks, source navigation, and original trampoline access changed in `d6b23a0`, `de5b5ca`, `c4c4584`, `cb06c23`, `986fe3f`, and related commits.
- PDB source/variable handling and launch output changed in `39717f5` and `503d524`.
- Real-backend UI coverage was expanded in `960b2f2`, including isolated F12 navigation and registration of seven real scenarios.

### Task reports and recorded failures

- Supplemental historical context just outside the exact window (about 63 minutes before its start): the backend [test-suite report](2026-09-26_10-02-46_backend-frontend-test-suites.md) records an RPC suite order dependency: an analysis test left partial project state behind, causing later High P-Code cases to fail. Closing and reopening the project fixed the shared-fixture leak. It is included because it directly informs how new tests should isolate state during refactors.
- Backend [combined E2E report](2026-09-29_13-49-39_run-all-tests-e2e.md) records a mock-vs-production contract gap: source-breakpoint synchronization called `source/resolveAddress`, which the mock did not implement, and the UI rolled the breakpoint back. Model and process-level coverage fixed it; all ten mock E2E cases and all seven registered real E2E scenarios subsequently passed. The report also records one non-reproduced native access violation during a real-backend run, so process-crash diagnostics and retry-free reproduction matter.
- Frontend [runtime-patch navigation report](../../re-vscode/tasks/2026-10-02_20-06-58_runtime-patch-navigation-original-trampoline.md) records focused transform tests, generated DLL compilation, SDK runtime coverage, and eight Extension Host tests; browser E2E was not run for that change.
- Frontend [read-only runtime-patch header report](../../re-vscode/tasks/2026-10-02_21-18-54_runtime-patch-readonly-header.md) records transform/build and Extension Host checks, again without browser E2E.
- Backend [trace-recorder report](2026-10-02_00-15-31_execution-trace-recorder.md) and follow-up [launch/sidecar report](2026-10-02_10-39-45_trace-recorder-followup.md) document provider lifecycle, launch failures, PID filtering, diagnostic files, and path collision behavior.
- Backend [runtime-patch reports](2026-10-02_00-24-28_runtime-patch.md), [mixed debugging report](2026-10-02_22-49-52_mixed-runtime-patch-debugging.md), and [PDB breakpoint report](2026-10-03_09-08-00_runtime-patch-pdb-breakpoints.md) cover injection, launch/attach, cross-module symbols, and source breakpoints.
- Backend [TTD plan](2026-09-29_20-25-21_ttd_offline_debugging_plan.md) and [full test report](2026-09-29_13-49-39_run-all-tests-e2e.md) identify external trace/runtime prerequisites; the full-test report says trace-dependent cases are skipped when the TTD fixture is absent.

### Existing test layers

- Native backend tests live under [`runtime/rpc/tests/`](../runtime/rpc/tests/). `rpc_tests.cppm` covers JSON, protocol, framing, dispatch metadata, error mapping, write notifications, and selected source-cache helpers. `backend_service_integration_tests.cppm` exercises real PE analysis, listings, generated source, mutations, types, debugger sessions, runtime patches, and trace RPC. `trace_recording_tests.cppm` covers duration/manual stop, idempotent races, name collisions, startup failure, shutdown races, and unsafe names. TTD cases require Windows TTD fixtures/runtime.
- Frontend unit tests are in [`extension/tests/`](../../re-vscode/extension/tests/) and [`webview/tests/`](../../re-vscode/webview/tests/). The existing set already has focused coverage for address mapping, breakpoints, DAP sessions, PDB, trace UI, High P-Code, type editing, runtime-patch source transforms, and RPC decoding.
- [`extension/test/extensionHost.test.ts`](../../re-vscode/extension/test/extensionHost.test.ts) tests VS Code extension commands and providers inside an Extension Host.
- [`extension/tests/backend.integration.ts`](../../re-vscode/extension/tests/backend.integration.ts) exercises the mock backend process. [`backend.real.integration.ts`](../../re-vscode/extension/tests/backend.real.integration.ts) launches the production backend directly and currently verifies readiness and a real PE listing, but is not a full UI workflow.
- Browser E2E uses WebdriverIO in [`e2e/`](../../re-vscode/e2e/). The mock suite covers VS Code, listing, navigation, search, editor, and type flows. The registered real suite in [`run-real-e2e-suite.mjs`](../../re-vscode/tools/run-real-e2e-suite.mjs) currently has seven isolated scenarios: listing/analysis, type actions, typedef changes, type editor, damage editing, generated-source navigation, and pointer/array expressions.

## Priority Definitions

- **P0 — Behavior guard:** required before substantial runtime/RPC or frontend refactors. These should be deterministic and run in the normal pull-request validation path wherever their platform permits.
- **P1 — Feature workflow:** required for the affected feature and in the full integration gate. Some Windows debugger cases can run in a dedicated Windows job if the standard job lacks DbgEng.
- **P2 — Resilience and depth:** valuable broader edge, stress, fault-injection, and compatibility coverage. Run nightly, on demand, or before releases when execution cost or external tooling is high.

The labels rank user impact and refactor risk. They do not imply that lower-priority tests are optional forever.

## P0 — Behavior Guards

### Runtime RPC and backend contracts

1. **RPC-P0-01 — Method-registry, dispatcher, API, and frontend parity.** Build a table from the method registry and assert that each advertised method has one backend route, a request/result contract, and a frontend client mapping; include notifications and write classifications. **Why:** endpoint extraction can leave the public method name intact while disconnecting a service route, and the recorded missing `source/resolveAddress` mock method already caused a user-visible breakpoint rollback. A shared fixture or generated parity check makes this class of drift fail before UI tests.

2. **RPC-P0-02 — Representative JSON wire-contract fixtures.** Round-trip stable request/result JSON for workspace lifecycle, listing ranges, source maps, type mutations, trace status, debugger events, PDB symbols, and errors. Assert exact required keys, optional-field omission, `null` semantics, and decimal-string encoding for addresses/64-bit values. **Why:** TypeScript interfaces and C++ DTO serializers can both compile while disagreeing over the wire; small fixture tests preserve compatibility through DTO and service refactors.

3. **RPC-P0-03 — Parameter-validation matrix for every method family.** Table-test absent params, `null`, wrong JSON type, missing required fields, invalid enums, zero/negative/out-of-range limits, malformed addresses, and extra fields where behavior is intentional. Assert the JSON-RPC code and stable diagnostic class. **Why:** recent APIs added optional debugger, trace, bitfield, and mutation fields; validation must reject unsafe inputs consistently rather than failing later in unrelated implementation code.

4. **RPC-P0-04 — JSON-RPC success/error/notification envelope contract.** Cover valid request, notification without ID, unknown method, parse error, invalid request, invalid params, backend failure, and duplicate or unusual IDs. Verify the response ID is preserved and notifications produce no response body. **Why:** protocol changes can break every frontend capability at once even when each endpoint's business logic still works.

5. **RPC-P0-05 — Write completion and source-change publication.** For every successful write method, assert exactly one `rpc/writeCompleted`; for source/prototype/type edits assert one `source/changed` with correct changed, removed, invalidated files and monotonically advanced version. Failed writes must publish neither event; notifications without IDs must still publish completion. **Why:** editor refresh and project state depend on these events, and extraction can accidentally publish before a mutation commits or omit publication on a newly routed endpoint.

6. **RPC-P0-06 — Source mutation cache and regeneration contract.** Warm generated-source cache; rename a parameter/global, change a type or comment, refresh, then query source tree/map and function headers again. Assert stable entity IDs, updated text/ranges, invalidated dependent files, and no stale artifact. **Why:** recent parameter rename, type editor, and source-mutation work all rely on reconciling canonical model state with generated source; this is a key invariant to retain when builder/cache ownership moves.

7. **RPC-P0-07 — Project/session lifecycle and error cleanup.** Exercise readiness before initialization, initialize/load, duplicate initialize, close, reopen, and failures during analyzer/project setup. Assert state snapshots and that a failure leaves the service retryable. **Why:** several new tests and integrations share a backend process/project. A clean lifecycle contract prevents leaked state and makes failures recoverable instead of poisoning later RPC calls.

8. **RPC-P0-08 — Hermetic fixture and test-order independence.** Give each service integration test a fresh project or deterministic reset fixture; run the RPC cases in shuffled order and repeat the suite in one process. Assert identical results and no state leakage. **Why:** the September test report reproduced failures only after a prior test's partial analysis contaminated shared state. Refactoring will add more shared services and make such accidental ordering dependencies harder to see.

9. **RPC-P0-09 — Stdio framing under real stream boundaries.** Send one request split across arbitrary chunks, several concatenated requests, an empty payload, a malformed/truncated final frame, and an orderly EOF. Confirm response framing, ID correlation, stderr-only diagnostics, and deterministic exit. **Why:** unit serialization does not validate actual pipe behavior; frontend and worker clients depend on exact framing, and debug events can share the same process channel.

10. **RPC-P0-10 — HTTP and stdio route parity.** Send equivalent read, write, notification, invalid-parameter, and failure requests through both transports and compare result/error semantics. Include bearer authentication success, missing token, wrong token, and malformed HTTP heads. **Why:** the server intentionally shares request processing across transports, but HTTP parsing and auth are distinct edges that can regress independently.

11. **RPC-P0-11 — Runtime context propagation and redaction.** Capture spans/log records for one successful and one failing operation over stdio and HTTP, including a worker-backed debugger call. Assert stable operation/trace IDs cross service/worker boundaries and that raw bytes, bearer tokens, and full payloads are absent. **Why:** runtime refactors change async and RPC boundaries; broken context makes production failures difficult to diagnose, while over-logging risks exposing binary or credential data.

### Frontend unit and Extension Host integration

12. **FE-P0-01 — Backend client decoder compatibility matrix.** For each newly used debugger, trace, source-map, High P-Code, and mutation DTO, test valid minimal/full responses, optional fields omitted, `null`, unknown enum values, malformed addresses, oversized numbers, and backend error envelopes. **Why:** these decoders protect the UI from mismatched or older backend responses; static TypeScript types do not validate runtime JSON.

13. **FE-P0-02 — Address and source-coordinate mapping invariants.** Use table/property-style cases for ASLR relocation, full-width 64-bit VA/RVA arithmetic, module path normalization, adjacent source ranges, missing line maps, and invalid function-body lines. **Why:** source/listing breakpoints and F12 depend on correct address translation; a one-instruction error can silently stop at the wrong code.

14. **FE-P0-03 — Source breakpoint ownership/reconciliation state machine.** Cover add/remove from editor and listing, two source owners on one listing instruction, conditional/one-shot changes, duplicate requests, rejected lines, line remapping, and remove-then-add. Assert that the backend breakpoint is removed only after its last owner disappears. **Why:** recent fixes specifically address duplicate breakpoint routing and cross-owner removal. This model-level coverage is fast and protects behavior that is easy to break when synchronizer state is reorganized.

15. **FE-P0-04 — DAP session lifecycle and event ordering.** With a fake backend, test initialize/launch/attach, initialized/stopped/continued/exited/terminated sequences, backend failure, pause while continuing, close, and two concurrent sessions. **Why:** DAP clients rely on ordered events and session isolation; a stale or duplicated event leaves the VS Code Debug view in a misleading state.

16. **FE-P0-05 — Native source-breakpoint module lifecycle.** Test pending breakpoints before a matching module loads, resolution after load, invalidation on unload, re-resolution at a new base, no matching source record, and multiple matching addresses. **Why:** the new PDB flow must track symbols whose module is not yet loaded and avoid retaining addresses from the old image base.

17. **FE-P0-06 — Variable/scope conversion and frame identity.** Cover arguments, locals, nested aggregates, pointer dereference, register-backed and stack-backed locations, unknown-width values, optimized-out variables, invalid memory, and evaluation after frame selection changes. **Why:** variables can appear plausible while being read from the wrong frame/register slice. These cases protect the distinction between decompiler storage and PDB native storage.

18. **FE-P0-07 — Runtime patch transform/build source contract.** Table-test generated include order, canonical read-only header use, alias naming, address-backed references, original trampoline opt-in, duplicate names, ambiguous callees, legacy migration, and generated-file safety. Assert diagnostics for missing headers and unsupported transformations. **Why:** runtime-patch transforms are source-to-source code generation; small ordering or mapping changes can create DLLs that compile against the wrong declarations or navigate to the wrong canonical source.

19. **FE-P0-08 — Extension Host command/provider registration by document URI.** Activate the extension and invoke definition/declaration/type-definition/implementation/references on generated files, editable patch copies, multiple simultaneous documents, and non-generated documents. Verify the target URI and cursor mapping. **Why:** recent task reports found activation, stale compiled output, blank-line mapping, and context-menu URI issues in the harness and behavior. Host-level tests catch VS Code API wiring errors that helper tests cannot.

20. **FE-P0-09 — Webview state refresh and stale-request handling.** Resolve an RPC request slowly, deliver a newer source-change/write-completed event, then complete the old request; assert fresh state wins and open target-specific drafts remain associated with the correct entity. **Why:** background refresh is common during editor mutations. Without an ordering contract a stale result can overwrite the latest source or user draft.

## P1 — Core Feature Workflows

### Runtime RPC unit and integration tests

21. **RPC-P1-01 — Extracted endpoint service contract tests.** Add focused tests for analysis, project, function, listing, search, type, and source services using fake/narrow callback contexts. Cover successful mapping and each collaborator failure. **Why:** current integration coverage is broad, but a monolithic project fixture gives weak fault localization and can miss a service that only works because `BackendService` supplies accidental shared state. Narrow fakes let future owners move or replace one service without reconstructing a full PE project for every branch.

22. **RPC-P1-02 — Generated artifact path/cache lifecycle.** Test deterministic paths across display-name changes, refresh after deletion, file-system write failure, stale-file removal, and safe path normalization. **Why:** source generation and mutation were extracted into a repository/builder. These tests preserve stable editor URIs and ensure failed writes do not delete valid generated source.

23. **RPC-P1-03 — Type/prototype validation boundary suite.** Cover alignment, size, overlap, union offsets, dependency cycles, unknown-width parameters, stable parameter IDs, convention omission, enum signed bounds, and each invalid bitfield range. **Why:** new type/prototype workflows generate compilable C/C++; rejecting invalid layouts at the RPC boundary prevents corrupting canonical model state and reduces compiler errors that otherwise appear far from the edit.

24. **RPC-P1-04 — Generated-header ABI compile/runtime samples.** For representative MSVC x64 layouts, compile generated headers and execute reads/writes of ordinary fields and bitfields against a known binary fixture. **Why:** static metadata assertions cannot establish compiler bit allocation for every bitfield. A small compiled consumer catches a mismatch between stored bit offsets, generated declarations, and the ABI actually used by the patch DLL.

25. **RPC-P1-05 — Listing, CFG, and instruction ownership invariants.** Assert every returned instruction belongs to exactly one basic block, branch targets/fallthrough edges are consistent, range pages are monotonic and non-overlapping, and address resolution returns the same row as range enumeration. Include older snapshots without stored block IDs. **Why:** the recent CFG fix changes leaders and ownership; visual listing and debugger address maps rely on a single consistent canonical partition.

26. **RPC-P1-06 — High P-Code simplification graph invariants.** Generate deterministic graphs containing copy chains, multiple consumers, loops, indirect memory, constants, return boundaries, and named aliases. Assert semantic operation/value provenance survives contraction and no cycle or edge points at a removed node. **Why:** tests currently cover representative copy contraction; graph rewrites have many interacting topology cases, and visual correctness depends on provenance remaining stable for selection and debugger values.

27. **RPC-P1-07 — Stable paged search under mutation.** Page each search category with a cursor, insert/delete or rename items between pages, and check no duplicate/omitted IDs beyond the documented consistency model. **Why:** category counts, keyset cursors, and mutations cross service/cache boundaries; this catches pagination regressions that ordinary first-page tests miss.

28. **RPC-P1-08 — Trace recording coordinator fault matrix.** Extend fake-provider tests to cover start timeout, provider event ordering, invalid PID, process exit during recording, repeated status/stop, sidecar permission errors, output collision, disk write failure, and shutdown during finalization. **Why:** the coordinator centralizes provider-independent lifecycle behavior. Fault injection separates its guarantees from nondeterministic TTD executable behavior and protects diagnostic files from accidental deletion.

29. **RPC-P1-09 — Recorder/provider and replay hand-off integration.** Record a short fixture trace, verify metadata and sidecars, open it through trace RPC, then query events, registers, memory, stack, and continue to a boundary. **Why:** coordinator unit tests do not prove the on-disk output is consumable by replay. The hand-off is the value of the recorder feature and must remain intact across provider implementations.

30. **RPC-P1-10 — Debugger worker protocol and failure recovery.** Exercise worker startup, response correlation, async event forwarding, session-ID remapping, malformed worker output, unexpected worker exit, cleanup, and a second worker starting after the first fails. **Why:** workers isolate DbgEng's process-global state; mapping errors or one dead worker must not corrupt unrelated sessions or hang RPC shutdown.

31. **RPC-P1-11 — Debugger async continue/pause and event backpressure.** Start a target that runs long enough to pause, issue concurrent inspection and stop requests, drain events via polling and stdio, and test queue limits. **Why:** execution is asynchronous specifically so the client can inspect or interrupt it. These timing-sensitive semantics are not guaranteed by synchronous happy-path debugger tests.

32. **RPC-P1-12 — Breakpoint behavior across relocation and ownership.** Cover software/hardware or memory breakpoints where supported, names, conditions, one-shot removal, duplicate addresses, disabled breakpoints, image mismatch, and reloaded modules. **Why:** mapping an analyzed PE VA into a runtime image and keeping source/listing owners synchronized is central to debugger correctness; stale mappings can produce false stops or leave breakpoints behind.

33. **RPC-P1-13 — PDB symbol and storage matrix.** Use small EXE/DLL fixtures to test source-line-to-address multiplicity, inline/nested scopes, arguments/locals, register slices, stack offsets, unavailable/optimized-out symbols, malformed or absent PDB, and module load/unload. **Why:** PDB support spans symbol lookup, DbgEng, and RPC DTO mapping; fixture-based cases let the team change those internals while preserving the UI-facing contract.

34. **RPC-P1-14 — TTD replay navigation matrix.** With the checked-in/configured trace, test forward/reverse continue, step-into/over/out, caller-boundary behavior, breakpoints, nested stacks, end/start boundaries, and full-width timeline positions. Assert replay memory remains read-only. **Why:** replay semantics differ from a live target and are prone to off-by-one/call-depth errors. The existing report notes some trace cases are skipped without external fixtures, so explicitly report their execution state.

35. **RPC-P1-15 — Runtime-patch launch/attach lifecycle matrix.** Verify injection before first target call, attach to an existing process, initializer success/failure/retry, missing module/export, target exit during injection, and preservation of arguments, environment, working directory, and process output. **Why:** current tests prove representative launch and attach behavior, but the new path introduces multiple failure points before normal debugger control begins.

36. **RPC-P1-16 — Mock/production executable conformance corpus.** Run the same selected contract cases against mock and production executables and compare status/error/source invalidation semantics where the mock claims parity. **Why:** the prior `source/resolveAddress` omission escaped model tests and appeared only in E2E. Shared executable-level cases keep the mock useful as a fast front-end test double.

### Frontend unit and integration tests

37. **FE-P1-01 — Line-step boundedness and progress.** Test line stepping when the backend returns the same PC, a callee PC, a trampoline PC, an unmapped instruction, an empty mapped set, and the step limit. Assert the adapter stops safely and does not loop forever. **Why:** source-line stepping batches instruction steps; a non-progressing backend response can otherwise hang the Debug Adapter Protocol request.

38. **FE-P1-02 — Debug output stream parser boundaries.** Split lines between stdout chunks, combine multiple lines, include CRLF, final unterminated output, large output, stderr, and child exit. **Why:** the latest changes forward launched process output through debug events. Chunk boundaries are arbitrary, so tests must establish that no text is lost, duplicated, or mistaken for protocol output.

39. **FE-P1-03 — Trace file discovery and sidecar pairing.** Cover trace plus diagnostic sidecar, sidecar without trace, similarly named trace files, stale partial file, access denied, and deletion/replacement while the catalog is open. **Why:** recorder follow-ups changed sidecar naming and cleanup; incorrect discovery can show phantom traces or hide the trace users need to replay.

40. **FE-P1-04 — Trace Recorder UI state-transition suite.** Exercise unavailable providers, request validation, idle/starting/recording/stopping/error/completed states, repeated start/stop, duration limits, and surfaced diagnostics. **Why:** provider capability varies by environment; the UI must not show a false active recording or discard the recovery message when the backend fails.

41. **FE-P1-05 — Type-editor draft isolation and mutation round trips.** Open two type/prototype targets, edit one, switch/reopen, fail a save, and refresh from `source/changed`; include enums, bitfields, function signatures, pointer/array expressions, and unknown-width parameters. **Why:** recent editor redesigns preserve target-specific panels and dirty drafts. These tests guard against saving one entity's values into another or losing edits during asynchronous refresh.

42. **FE-P1-06 — High P-Code component interaction matrix.** Test focus modes, search, pan gestures, selected node preservation, subgraph extraction, edge labels, zoom, and empty/error states against representative graph fixtures. **Why:** the graph had multiple rapid follow-up fixes where search shifted the viewport or controls disappeared. Component tests should assert semantic selection and graph membership, not fragile pixel positions.

43. **FE-P1-07 — Extension Host write-to-Webview refresh flow.** Trigger a local source/type/prototype edit and a remote write notification; verify only affected panels refresh and errors do not erase current content. **Why:** the extension owns notification routing and Webview refresh. A correct backend event can still fail to update the user's open view if the host bridge routes it to the wrong panel.

44. **FE-P1-08 — Mock backend capability contract.** Assert mock endpoint inventory and representative behavior against the shared contract corpus, especially `source/resolveAddress`, breakpoints, P-Code, and source mutation metadata. **Why:** existing mock E2E once failed because a production-backed frontend path called a missing mock method. This is cheaper and more diagnostic than waiting for a full browser run.

## P1 — Mock-Backend Browser E2E

45. **E2E-P1-01 — Project onboarding and recovery.** Start VS Code in onboarding mode, create/open a project, analyze the fixture, close/reopen, and recover from a missing/corrupt workspace. **Why:** it verifies command wiring, extension activation, backend lifecycle, Webview initialization, and persistence together—the seams most likely to break when project ownership moves.

46. **E2E-P1-02 — Listing-to-generated-source round trip.** Open a listing row, navigate to its generated C statement, use F12/CodeLens/reference actions, and return to the same listing address. **Why:** individual listing and provider tests cannot prove the real editor URI, selection coordinates, and backend source map all agree.

47. **E2E-P1-03 — Source/listing breakpoint round trip.** Set a breakpoint from source, observe it in listing, remove it there, then set it again from source; include two source lines mapping to one instruction. **Why:** this reproduces the multi-owner lifecycle through the UI and would catch rollback/duplicate issues like the reported missing mock resolver.

48. **E2E-P1-04 — Type and bitfield edit with visible regeneration.** Create a struct and enum, edit an ordinary field and a bitfield width, save, reopen the generated header, and verify dependent function source changes while unrelated types remain unchanged. **Why:** it validates the actual Webview event flow and generated-file refresh, not just the request/response payload.

49. **E2E-P1-05 — High P-Code selection/subgraph interaction.** Select a symbol/statement in generated C, open the corresponding High P-Code subgraph, search/focus a node, pan without losing selection, and return to C. **Why:** recent mapping and graph UX changes cross extension selection mapping, backend node IDs, Webview layout, and editor tabs; no single layer test covers this path.

50. **E2E-P1-06 — Error and reconnect UX.** Stop or restart the mock backend during an open listing/editor session; assert a clear error, a recoverable reconnect, and no stale success indicator. **Why:** process boundaries are common during development and refactoring; failure recovery is part of keeping the program usable, not only a deployment concern.

## P0/P1 — Real-Backend End-to-End Scenarios

These scenarios should launch the production backend executable and the packaged VS Code extension against a controlled real PE/debuggee fixture. Keep a small pull-request smoke set and run the costly Windows debugger/TTD cases in dedicated integration jobs. Do not mark a required scenario as passed when its prerequisite is absent; report it as skipped with the missing capability.

51. **REAL-E2E-P0-01 — Production-backend UI smoke.** Launch the real extension/backend, create a clean project for the analyzer PE, wait for analysis, open listing and generated source, resolve a real address, and close cleanly. **Why:** `backend.real.integration.ts` currently proves readiness and listing over direct RPC, while a real UI smoke is needed to establish that production process selection, Extension Host startup, Webview, and RPC contracts work together.

52. **REAL-E2E-P0-02 — Native PDB launch, breakpoint, variables, and step.** Launch the PDB-enabled fixture through the VS Code Run and Debug view; stop at a source breakpoint, inspect arguments/locals and a nested value, step over/out, verify output, then observe exit/termination. **Why:** it is the smallest real user journey that exercises new PDB parsing, DbgEng, debugger-session RPC, DAP translation, source mapping, and native UI state in one scenario.

53. **REAL-E2E-P0-03 — Runtime-patch behavior changes the real target.** Edit a generated replacement, build the DLL through the contributed task, launch the matching target with injection, and assert a deterministic output/marker proves the replacement ran. Repeat with an opt-in original-trampoline call and assert the baseline result is preserved. **Why:** transform unit tests and DLL compile tests cannot prove that the built module is injected at the correct time and actually changes target behavior.

54. **REAL-E2E-P1-01 — Cross-module PDB debugging of an injected patch.** Set a breakpoint in the patch DLL, inspect source variables, step into the original EXE function, then step back across the module boundary. **Why:** the latest backend test crosses this boundary at RPC level, but the frontend must also associate the right source/PDB/module and frame when the call crosses between generated patch and original code.

55. **REAL-E2E-P1-02 — Source/listing breakpoint sync against a live process.** Set/remove breakpoints from both generated editor and listing, verify actual stop addresses, and repeat after module reload/rebase and a rejected source line. **Why:** unit and mock UI tests can validate ownership bookkeeping but cannot establish that the native provider installs and removes the intended runtime breakpoint.

56. **REAL-E2E-P1-03 — Real type/prototype mutation plus reopen.** Rename a real function parameter or edit a type/bitfield in the real project, verify generated headers/source and dependent function signatures, close/reopen the project, and check the documented persistence boundary. **Why:** current real E2E already covers type actions, typedefs, type editing, and damage editing, but the deeper contract is that a mutation updates every dependent generated artifact and survives the intended lifecycle.

57. **REAL-E2E-P1-04 — Real High P-Code/source selection.** Open a real analyzed function, select a generated C expression, inspect the mapped operations and SSA edges, then open/focus a subgraph and verify the selected operation is still present. **Why:** mock fixture graphs can validate interaction but not whether the production decompiler emits the source-node provenance that drives selection.

58. **REAL-E2E-P1-05 — Real trace replay through VS Code.** Open a known trace, navigate timeline positions, inspect nested stack/register state, set a breakpoint, run forward and reverse, and step over/out across a nested call. **Why:** backend replay contracts alone do not test DAP controls, frame selection, or event/UI synchronization. Use a pinned trace fixture so this remains deterministic.

59. **REAL-E2E-P1-06 — Record then replay a short real trace.** Start a bounded capture on a controlled fixture, stop it, confirm the trace and diagnostic sidecar are present, then open the trace in the replay UI. **Why:** this validates that provider output, coordinator path/sidecar policy, catalog discovery, and replay agree on the actual files users receive.

60. **REAL-E2E-P1-07 — Real generated-source navigation/provider matrix.** From canonical and editable patch sources, exercise definition, declaration, type definition, implementation, references, CodeLens, and F12 on a call expression. **Why:** the recent isolated F12 scenario verifies one route, while provider-specific URI/coordinate bugs may affect other editor commands or transformed copies independently.

## P2 — Resilience, Compatibility, and Scale

61. **RPC-P2-01 — Seeded protocol/property tests.** Generate bounded JSON values and arbitrary Content-Length chunk boundaries with a recorded seed; assert parse/serialize stability or a documented rejection. **Why:** hand-picked protocol cases are necessary but do not cover the combinatorial interaction of Unicode, nesting, duplicate keys, and chunking. A fixed seed keeps failures reproducible without requiring a new property-testing dependency.

62. **RPC-P2-02 — Sanitizer and fault-injection runs for service boundaries.** Run focused RPC/service tests under available address/undefined-behavior sanitizers or inject allocation/filesystem/provider failures at narrow interfaces. **Why:** recent endpoint extraction creates many ownership and callback boundaries; these checks catch lifetime errors and partial-write bugs that output assertions cannot reveal.

63. **RPC-P2-03 — Concurrent multi-session stress.** Repeatedly launch/attach independent debug sessions while querying project/listing endpoints and stopping one worker; assert no cross-session IDs/events and bounded shutdown. **Why:** per-session worker isolation is intended to contain DbgEng state, and concurrency can violate that invariant even when all single-session tests pass.

64. **RPC-P2-04 — Large listing/graph/trace payload limits.** Query large pages, graphs with many edges, and event bursts; assert bounded memory, response limits, cancellation, and useful errors when limits are exceeded. **Why:** listing and trace traffic can be large; a refactor that buffers all requests/events may remain functionally correct on fixtures but fail on real binaries.

65. **FE-P2-01 — DAP race/stress suite.** Randomize stop/continue/pause/close timing using a deterministic fake clock and assert each session reaches one terminal state with no duplicate events. **Why:** timers and asynchronous worker notifications create race windows that example-based happy paths rarely hit.

66. **FE-P2-02 — Webview out-of-order RPC and tab stress.** Open multiple editors, issue overlapping search/range requests, switch active functions, and deliver results in reverse order. **Why:** recent graph and type-editor work retains target-specific state; this ensures a late response cannot repaint a different tab.

67. **E2E-P2-01 — Listing/CFG/High P-Code large-binary responsiveness.** Use a large fixture to jump to distant addresses, pan a large graph, and search without shifting the viewport; record latency budgets and loading completion. **Why:** a UI can be behaviorally correct on small fixtures and still appear broken on a production binary if paging or graph virtualization regresses.

68. **REAL-E2E-P2-01 — Full Windows TTD record/replay job.** On a runner with the supported TTD runtime and recorder, capture and replay a pinned nested-call fixture including reverse controls and diagnostics. **Why:** external TTD requirements make this unsuitable as an unconditional local test, but omitting it from all automation would leave the newest Windows-only provider path unverified.

69. **REAL-E2E-P2-02 — Repeat real smoke after backend restart and cleanup.** Run the real smoke twice in separate temporary workspaces, force one mid-run backend exit, and verify logs/artifacts identify the failed process and all normal temporary files are cleaned. **Why:** the E2E task report recorded a non-reproduced native access violation; repeatability and retained crash context help distinguish a one-off environment problem from a process lifecycle regression.

## Suggested Test Organization and CI Order

1. **Fast backend gate:** focused pure RPC/protocol/service tests, including P0 contract, lifecycle, and isolation tests. Run through the repository wrapper (for example, `build.bat rpc --test`); preserve a focused `--gtest_filter` path for local diagnosis.
2. **Fast frontend gate:** `pnpm test:unit`, typecheck, lint/format checks, and the mock process integration test. Keep RPC decoder/contract parity tests in this tier so the earlier mock method gap is detected before browser startup.
3. **Extension Host gate:** `pnpm test:integration:vscode` for provider registration, document URI, command, and notification-routing behavior.
4. **Mock browser E2E gate:** `pnpm test:e2e` for onboarding, listing, search, editor, breakpoint presentation, and High P-Code interactions. Use stable state assertions and keep screenshots/logs on failure.
5. **Short real-backend gate:** `pnpm test:integration:real` plus the production-backend UI smoke and one native PDB scenario on a Windows runner. This should be a smaller gate than the full real suite.
6. **Nightly/full integration:** `pnpm test:e2e:real` with all seven existing real scenarios plus the new debugger, runtime-patch, High P-Code, and replay workflows. Separate TTD cases by capability and report explicit skips.
7. **Nightly resilience:** seeded protocol, repeated-order tests, DAP race tests, multi-session stress, and large-fixture performance budgets.

The current full real suite has seven scenarios and historical task evidence puts it at roughly 21 minutes for a successful aggregate. Keep that comprehensive suite, but add a short PR tier rather than making every refactor wait for every slow provider-dependent scenario. Preserve per-scenario logs and include backend trace/operation IDs when an RPC failure occurs.

## Refactor-Readiness Acceptance Criteria

- Public RPC method names, DTO shapes, error codes, notification rules, and source invalidation behavior have executable contract coverage independent of service class layout.
- Endpoint services can be tested with narrow collaborators, and the real project fixture proves end-to-end behavior without being the only place that behavior is tested.
- Tests can run in a different order and repeatedly without cross-test state contamination.
- Every debugger/trace/runtime-patch workflow has at least one deterministic unit or integration test and one user-path test at the appropriate priority.
- The mock implements every RPC method exercised by the frontend test flows, with a parity test that makes missing routes obvious.
- Real-backend scenarios launch the production executable, identify their external prerequisites, retain actionable artifacts on failure, and never silently count a skip as a pass.
- New code can be moved across modules or rewritten while the contract and workflow tests continue to pass unchanged.
