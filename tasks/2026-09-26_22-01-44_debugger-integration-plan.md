# Debugger Integration Plan

## Goal and Boundaries

Integrate the existing Windows live debugger and optional TTD replay contracts with the C++ runtime RPC service and the VS Code extension. Make launch, attach, process selection, multiple concurrent sessions, state inspection, execution control, and breakpoints usable from native VS Code debugging UI. Reuse the existing generated-source instruction maps and listing register hover. Do not run frontend real-E2E tests.

Work is isolated in the paired backend/frontend worktrees created by `scripts/create_agent_worktree.bat debugger`.

## Findings That Shape the Design

- `core/contracts/debugger.cppm` already separates live (`ILiveDebugSession`) and replay (`IReplayDebugSession`) operations. `win_dbg_eng` provides launch/attach, async continue/pause/step, process and thread inspection, registers, memory, modules, stack, breakpoints, watchpoints, and event callbacks. Each created DbgEng session has its own engine thread. TTD has read-only replay and reverse navigation, with an optional Microsoft runtime dependency.
- The backend currently constructs only `BackendService`; the runtime RPC target does not link the debugger adapters. HTTP and stdio share the same `Server` dispatcher. The stdio reader dispatches synchronously in request order, and `Transport::write` protects complete output frames with a mutex.
- The frontend has no DAP adapter. Its listing breakpoints are persisted listing metadata, and the register hover currently shows static register descriptions without live values. Generated source maps already provide instruction addresses and zero-based C++ ranges.
- `workspace/load.image.imageBase` currently comes from the first listing-row address. That value cannot be used as a PE preferred image base for ASLR translation.
- The original checkout contained unrelated staged edits to the backend source-map rename behavior. They remain untouched; the implementation branch starts from committed HEAD and will not depend on those edits.

## Proposed Implementation

### 1. Backend debugger session registry

Add a focused RPC-side session registry that owns the live and replay debugger factories and maps opaque RPC session IDs to independent core session objects. Keep registry synchronization separate from the existing project-service mutex. Expose typed RPC operations for:

- capability discovery and process enumeration;
- live launch and attach, session listing and lifecycle, detach and terminate;
- replay trace open/close, trace metadata, timeline position, seek, forward/backward stepping, and watchpoint search;
- session state, process/thread/module snapshots, thread selection, register descriptors/values, instruction pointer, stack, memory regions/read/write, and symbol resolution;
- continue, pause, instruction step-into/over/out, and session event retrieval;
- code and data breakpoints, including create, enable/disable, remove, and per-session state.

Keep all 64-bit addresses as canonical hex strings in JSON. Encode register bytes as hex and preserve width and byte order. Bound sizes, counts, operation timeouts, and memory reads; validate every ID and enum at the RPC boundary. Convert core diagnostics to structured JSON-RPC errors with actionable messages. Detaching is the default cleanup for attached targets; terminating is explicit.

`continue` will enqueue the core future and return promptly. The registry will retain the outstanding operation and consume its completion without blocking the stdio request loop. Core debug events will be queued per session for HTTP polling and published as a `debug/event` stdio notification for the active extension. The event publisher will be disconnected and sessions shut down before the `Server`/transport lifetime ends. DAP state transitions will be buffered until their matching DAP response has been sent to avoid a fast stop racing ahead of `continue` or `step` responses.

### 2. PE and source address mapping

Expose the PE preferred image base from the already parsed project image via `LoadSummary`, then add it to the shared `workspace/load` DTO. Keep the existing listing-bound `imageBase` meaning stable for current clients.

For the executable module that matches the active ReCode project, translate addresses only after validating module containment:

```text
RVA         = runtimeVA - loadedModuleBase
staticImageVA = preferredImageBase + RVA
```

Reject underflow, overflow, module mismatches, and out-of-range RVAs. When no matching PE/project exists, return the raw runtime VA with mapping status `unmapped`; never infer a C++ location from a nearby address. Resolve a mapped static instruction address through the existing `SourceInstructionMapping` ranges and return the generated `.cpp` path and one-based DAP line (the source-map contract itself remains zero-based). Preserve the raw runtime VA, static image VA, RVA, module path, and mapping outcome in debug state so the UI can explain what it is showing.

### 3. VS Code Debug Adapter Protocol integration

Contribute a native `recode` debugger type and launch/attach/trace configuration schema. Register an inline DAP adapter and configuration provider through the VS Code Debug API, using the standard Debug view, toolbar, Call Stack, Variables, Breakpoints, and native editor navigation. Use a native searchable Quick Pick for Windows process selection; do not add a process-picker webview.

Implement launch, attach, process list, threads, stack frames, scopes/registers, continue, pause, next, step-in, step-out, terminate, disconnect, source breakpoints, and status/error reporting. Keep session IDs local to each adapter instance so multiple VS Code sessions can debug the same executable concurrently. For trace sessions, advertise only the capabilities supported by `IReplayDebugSession`; map step-back/reverse-continue where the standard DAP client supports them and retain timeline seek/watchpoint access in the typed RPC contract.

Source breakpoints resolve file/line locations through `source/map`, preserve requested source lines until a target is available, and replace only the owning source's address set when updated. The adapter reports DAP verified/pending/error status truthfully. Continue and stop events are delivered from RPC notifications rather than a high-rate polling loop.

### 4. Listing breakpoint and live register presentation

Connect existing listing breakpoint mutations to the runtime registry. Persist the project's listing breakpoint records as today. A listing toggle is installed into the currently active ReCode DAP session; each newly created ReCode session restores the enabled persisted listing markers before execution. Store session-local engine breakpoint IDs separately from stable frontend breakpoint IDs. Keep source breakpoints and listing breakpoints in independent replacement groups while deduplicating identical runtime instruction addresses per session.

Publish a typed debug-state event to the extension host and listing panel. Include session/process/thread identity, execution state, raw and mapped IP, source file/line when resolved, and bounded register snapshots. `CodeDataListing.tsx` will highlight the matching instruction row in red and reveal it when stopped. Reuse the existing delayed-close register popup and show the current raw hex, unsigned/signed decimal, and IEEE-754 interpretations where the register width and byte order make them valid. Keep the raw representation visible and label interpretations so no unknown register type is silently guessed. Preserve ordinary listing selection and behavior when there is no active mapped stop.

### 5. Contracts, documentation, telemetry, and validation

Update the RPC API reference, backend RPC module documentation, frontend RPC contract and notification types, backend write-method registry, extension debugger contribution, and webview message/state types in the same changes. Add lifecycle spans/logs at session creation, launch/attach, execution operations, stop/error completion, and disposal; correlate asynchronous callbacks with the captured operation context and log only bounded IDs/status/error categories.

Add focused tests for the address formulas and guards, DTO serialization/validation, multiple session isolation, lifecycle and core-operation forwarding, breakpoints (including source and listing groups), notifications and shutdown, DAP request/response/event flow, process picking, source-to-PC mapping, active-row reveal/highlight, and register-format display. Run focused C++ debugger/RPC checks, TypeScript typecheck/lint/unit tests, webview tests, and formatting/static checks for changed C++. Do not run `test:e2e:real` or any other real frontend E2E suite.

## Critical Review Before Implementation

The first draft risked a blocking `continue` RPC, which would make pause impossible because the stdio server dispatches each request synchronously. The implementation must retain the core future and return immediately; the stop callback must complete it and publish an asynchronous event. The registry must route debugger methods outside the project-wide backend mutex, otherwise a waiting execution task would serialize unrelated project methods.

The first draft also needed explicit lifetime and ordering rules. The event publisher can run from a DbgEng engine thread, so transport writes must remain frame-serialized and publisher teardown must precede server destruction. DAP stop notifications can race with a quick continue response; queue them inside the adapter until it has emitted the corresponding response and `continued` event. Tests will cover these orderings and the shutdown path.

The address plan now treats preferred image base and loaded module base as separate facts. It will read the former from the existing parsed `PeImage`, validate the latter using module range and executable identity, and preserve an unmapped result when the relationship is not provable. This avoids using the current listing-bound `imageBase` field or silently highlighting a false source line.

Breakpoint ownership also needs to span the existing persisted listing UI and DAP source breakpoints. The registry will keep separate logical owners but deduplicate engine breakpoints by resolved runtime address; replacing/removing one owner's set will not remove another owner's breakpoint. Launch/attach will synchronize pending listing breakpoints after module discovery.

Replay is intentionally not represented as a live process. Trace sessions will advertise only operations actually implemented by the TTD core, and optional-runtime failures will be surfaced as unsupported errors. The adapter will not claim data evaluation, conditional breakpoints, or arbitrary expression evaluation until the core exposes those contracts.

The plan is implementation-ready: ownership, concurrency, protocol shape, mapping invariants, DAP timing, source breakpoints, TTD limits, lifecycle, and test exclusions are all accounted for. Proceed to implementation after this review.

## Critical Architecture Reassessment: Isolated Live Debugger Workers

The first concurrent-session integration test disproved one central assumption in the reviewed plan. One `ILiveDebugSession` launches successfully, but a second independent WinDbgEng session in the same backend process blocks inside DbgEng while launching another target. Setting the core operation timeout does not bound this call because the synchronous `CreateProcess` call is made before the wait watchdog is armed. This makes the original in-process registry design unsafe for the user's explicit parallel-process requirement.

The alternative of putting all targets into one DbgEng target session was rejected for independent VS Code sessions: Microsoft's DbgEng documentation says multiple live user-mode targets can share one engine session, but execution commands such as `g` execute all targets together. That would make one DAP session's continue/step affect another session. (See Microsoft's [Debugging Multiple Targets](https://learn.microsoft.com/en-us/windows-hardware/drivers/debugger/debugging-multiple-targets) and [Debugging Session and Execution Model](https://learn.microsoft.com/en-us/windows-hardware/drivers/debugger/debugging-session-and-execution-model).)

The implementation is therefore amended to isolate each live DbgEng session in a private worker process. The main `recode-backend.exe` remains the single RPC/HTTP owner and keeps the public `debug/*` API unchanged. It starts one local `recode-debugger-worker.exe` per live launch/attach, proxies that session's RPC calls over the existing framed stdio JSON-RPC protocol, remaps session IDs, forwards child `debug/event` notifications, and closes the worker through clean stdin EOF so its normal debugger shutdown runs. This preserves independent target execution contexts while avoiding a listener, discovery entry, or public API for workers. Trace sessions remain in the parent process because they do not use live DbgEng execution control.

The worker transport itself needs review for framing, concurrent response/event reads, child process lifetime, failure cleanup, path discovery, and event/session ID ownership. Focused integration coverage must prove that two launches of the same executable plus a third attached process all remain separately selectable and that stepping/closing one session does not stop or invalidate the others. The helper executable must be built and published beside the backend. Until this test passes, the multi-session requirement is not complete.

This reassessment also finds that the plan overstates launch option support: the current WinDbgEng adapter rejects non-default working directory and environment requests. The implementation must either add the supported wide DbgEng process-creation path with validated Unicode environment serialization, or have the DAP adapter reject unsupported options before launch with an actionable message; it must never acknowledge settings and silently ignore them.

## Planned Validation Commands

- Backend focused builds/tests: `build.bat debugger` and `build.bat rpc` (plus any narrower new targets if available).
- Frontend: focused extension test file selectors, webview Vitest test file selector, `pnpm --filter @recode/extension typecheck`, `pnpm --filter @recode/contracts typecheck`, and relevant lint/format checks.
- C++ formatting and static analysis: `format.bat rpc` and `tidy.bat rpc --check`, using the repository wrappers.
- Explicitly omitted: real frontend E2E tests, per user instruction.

## Implementation Decisions and Completion Record

The first concurrent launch experiment exposed that creating a second DbgEng target in the backend process can block in DbgEng and that a shared engine session would couple execution commands across targets. The implementation therefore uses one private worker process per live launch or attach. The backend remains the HTTP/RPC owner and proxies each live session over framed child-process stdio. Offline TTD sessions remain in the backend process. This isolates continue/step/close and lets one backend host multiple sessions for the same executable.

A listing toggle is persisted with the project and applied to every open live ReCode DAP session whose loaded module matches the analyzed executable. Sessions attached to another executable keep the marker as project metadata but skip process installation. New ReCode sessions restore enabled markers before execution. If installation fails in any matching live session, already-applied sessions and the persisted record are rolled back. Source breakpoints, listing breakpoints, and direct instruction breakpoints keep independent owner groups; the RPC layer deduplicates equal target addresses.

The inline DAP adapter uses the native VS Code Debug view and process Quick Pick. Runtime virtual addresses are translated through the exact loaded executable module to the PE preferred image base, then resolved through the existing assembly-to-generated-C++ source map. If any identity or bounds check fails, the adapter leaves the location unmapped instead of guessing. The listing shows stopped state and highlights only a mapped instruction. Register hover interpretations remain labeled and preserve raw hexadecimal bytes.

Implementation is complete in the paired worktrees. A final critical review found that the attach picker was asking an unattached DbgEng session for its current targets, which produced no operating-system process choices. The RPC now enumerates local Windows processes with Toolhelp32, queries executable paths where permitted, returns an honest unknown state, and has an HTTP-dispatcher regression check for the backend PID. A live smoke started the real backend HTTP listener and used `rpc-agent.bat` for process discovery, launch/close, attach/detach, and session cleanup. Backend integration tests cover process discovery, launch/attach isolation, worker failure cleanup, events, state, stepping, breakpoints, detachment, and process termination. Frontend unit tests cover address/source mapping, register formatting, DAP routing, and listing presentation. The final full C++ build and test pass completed 56/56; frontend typecheck, build, unit tests, lint, and formatting checks passed. No real frontend E2E suite was run, as requested.
