# Plan: Full Offline TTD Debugging

## Goal and acceptance criteria

Implement an offline replay session for Windows TTD traces that uses the existing ReCode debugger UI and backend JSON-RPC architecture. The trace workflow should reuse the live DAP adapter, source-address mapping, decompiler storage evaluation, thread/register/memory views, and breakpoint ownership where their contracts fit. A trace launch must support forward and reverse navigation, useful continue/step semantics, a call stack, source and instruction breakpoints, register and decompiled-variable inspection, and trace memory inspection.

The VS Code workflow must:

- Contribute a ReCode trace launch configuration that searches .run trace files recursively under the selected user workspace's recode/traces directory through the native searchable Quick Pick.
- Add a ReCode command to the VS Code Explorer context menu for a selected .run trace.
- Create a recode/traces directory and record services/analyzers/tests/data/test_analyzers_integration.exe only for dev:extension:real:ready. The ready project's trace must be present in that directory on every fresh launch. Other ready/onboarding profiles must not incur recording.
- Keep trace selection and launch compatible with nested directories and multiple workspace folders.
- Add focused backend and extension unit/integration coverage. Do not add or run e2e tests.
- Validate actual runtime behavior through runtime/rpc/rpc-agent.bat using its JSON-RPC protocol.

## Existing architecture and evidence

The paired backend and frontend worktrees were created with scripts/create_agent_worktree.bat and initialized with scripts/setup_multi_workspace.bat.

Recent commit review:

- Backend commit d92eb03, feat(debugger): integrate live and trace debugging with RPC sessions, added session ownership, JSON-RPC routing, TTD open/position/step/watchpoint routes, live debugger workers, and the API contract.
- Backend commit 0f936cb added bounded source-line stepping for live sessions. Its current RPC line-step route explicitly rejects replay sessions.
- Frontend commit 6964705 introduced the native DAP adapter; subsequent commits added breakpoint synchronization, decompiled variables, register formatting, and line-granularity stepping. The current adapter already recognizes tracePath and uses shared thread, register, memory, module, address mapping, hover, and variable code in several request paths.
- The existing launcher tools/launch-real-extension.mjs creates a fresh temporary ready project around test_analyzers_integration.exe; dev:extension:real:ready is the only package command that runs this launcher without onboarding mode.

Current gaps established from source:

- services/debugger/win_ttd/win_ttd.cppm implements replay navigation, current-position thread/register/memory/module snapshots, and ad hoc memory or execute watchpoint searches. Its stack_trace and resolve_symbol methods explicitly return unsupported errors.
- core/contracts/debugger.cppm places code/data breakpoint mutation only on ILiveDebugSession. IReplayDebugSession currently exposes position, seek, forward/back step, and a one-shot watchpoint search.
- runtime/rpc/debugger_sessions.cppm rejects trace breakpoint groups and routes the common stack-trace method into the unsupported TTD implementation. Trace-specific seek/watchpoint RPCs exist, but there is no trace continue-to-boundary-or-breakpoint operation.
- extension/src/debugAdapter.ts opens a trace and enables DAP stepBack capability after launch. Single Step Back is routed to TTD. However, continue and reverse-continue each move by one replay step, trace source breakpoints are marked unverified, and Step Over/Out do not preserve their live semantics. Initial capabilities advertise step-back as false and trace launch later publishes the change.
- extension/src/debugConfiguration.ts currently opens an arbitrary OS file dialog for a trace. It does not search the project's recode/traces tree. The generated default .vscode/launch.json does not include the trace launch entry, although the extension manifest contributes one. The Explorer menu has no trace action.
- The trace replay integration test is opt-in through TTD_TEST_TRACE. The requested analyzer integration executable and TTD Replay API/runtime inputs are available in the backend checkout. The WindowsApps `ttd.exe` alias resolved to TTD 1.01.11 x64, its help command succeeded, and an initial real `.run` recording opened and passed the focused replay tests.
- The current TTD adapter exposes only a subset of x64 registers. TTD's pinned IReplayEngine.h exposes multiple memory watchpoints and replay callbacks, including call/return callbacks with thread-local state; these can support instruction breakpoints and stack reconstruction without sending raw trace data through RPC.
- The real-ready launch creates a temporary workspace on each run, so the trace fixture should be created under that workspace's recode/traces and recorded on each ready launch. The onboarding branch returns without preparing a ready workspace, which provides a clean mode boundary.

## Implementation sequence

### 1. Make the trace library launchable from VS Code

1. Add a trace catalog helper that enumerates workspace folders' recode/traces directories recursively, selects finalized .run files, ignores index files, and returns stable workspace-relative display paths.
2. Replace the OS file dialog in pickTrace with a native searchable Quick Pick over that catalog. Handle no workspace, no traces, cancellation, nested paths, and multi-root selection with actionable messages.
3. Include the trace configuration in the generated default .vscode/launch.json as well as the manifest's contributed configuration. Use the same command variable and ReCode DAP type.
4. Add a command accepting an Explorer URI, validate that it identifies a .run file, resolve its owning workspace, and call vscode.debug.startDebugging with a tracePath configuration. Contribute it only for .run Explorer items.
5. Add focused tests for recursive catalog order/filtering, picker behavior, default configuration, context-menu launch, and multi-root ownership. Do not use the Extension Host/browser E2E suite.

### 2. Complete replay primitives and backend JSON-RPC

1. Extend the replay contract with bounded continue/reverse-continue and replay breakpoint operations. Preserve the opaque 128-bit TTD position contract and avoid arithmetic over invalid position gaps.
2. In the TTD adapter, implement persistent execute/data watchpoint ownership on a replay cursor. Use multiple native memory watchpoints and event masks so the TTD engine stops at the next matching hit in either direction. Advance past a breakpoint already at the current cursor before continuing to avoid an immediate repeat-stop loop. Keep the existing ad hoc seek query as a wrapper or shared helper.
3. Implement replay call-stack snapshots. Use TTD call/return callbacks or a Windows stack unwinder driven by the current TTD register and memory snapshots, and verify the choice against the pinned API. Return frames with stack/frame pointers and instruction addresses compatible with the existing DAP projection. Provide symbol/module names where the trace metadata or available PDBs can resolve them; do not fabricate names when resolution is unavailable.
4. Expand the x64 register surface to the supported general-purpose/control registers so the same register scope and hover paths can resolve R8-R15 and common aliases.
5. Route replay breakpoint creation, replacement, enable, removal, thread selection, continue, and reverse-continue through the existing session registry while retaining its owner-group and one-shot behavior. Preserve explicit read-only behavior for writes and document truly unsupported watchpoint filters.
6. Keep telemetry at replay open, navigation, breakpoint-search, and stack-snapshot operation boundaries. Reuse operation IDs and sanitized result/failure categories; do not log trace file contents, expressions, raw register values, or memory payloads.
7. Update runtime/rpc/API.md, runtime/rpc/README.md, services/debugger/README.md, services/debugger/win_ttd/README.md, and GHIDRA_PORT.md only where behavior or port status changes. This work does not add a new C++ module, so no new module README is expected.

### 3. Reuse the DAP adapter for trace sessions

1. Add the missing DAP capability/event and request routing for read-only trace sessions. Keep write-memory and live-process-only actions disabled.
2. Route source and instruction breakpoints through the same source-to-runtime mapping and logical breakpoint groups for both session kinds. For trace continue, stop at the nearest forward/reverse hit or a trace boundary and report breakpoint/end-of-trace reasons accurately.
3. Implement trace Step Into, Step Over, and Step Out using TTD cursor movement plus reconstructed frames; preserve instruction/line granularity rather than forcing instruction mode for all traces.
4. Use the common call-stack projection so a mapped frame carries functionId, static instruction address, stack pointer, and frame pointer. This lets the existing High P-Code variable reader show locals/globals and register/memory hover values for the active trace frame.
5. Invalidate DAP stacks, scopes, variables, and UI state after every cursor movement. Preserve DAP response-before-stopped-event ordering used by the live adapter.
6. Add focused debug-adapter tests for trace launch, capabilities, one-step reverse, continue to a breakpoint/boundary, source/instruction breakpoint projection, stack/scopes, cancellation, and read-only behavior.

### 4. Prepare a ready-only recorded trace fixture

1. Add a helper used only from tools/launch-real-extension.mjs in ready mode. It creates workspace/recode/traces and records the exact analyzer integration executable to a deterministic .run name using the existing TTD command contract.
2. Resolve the recorder through the existing TTD_EXE override or PATH. Verify that a non-empty generated .run exists before launching VS Code; report a clear remediation message if recorder setup fails. The catalog selects finalized .run files and does not require a separate .idx sidecar.
3. Keep the onboarding path and automation launchers unchanged. Add a focused Node test with injected filesystem/process adapters or an exported preparation helper proving that ready mode creates the trace while onboarding and unrelated launch modes do not.
4. Add TTD_EXE to the environment table if the existing recorder override is exercised by this new workflow. Do not check a large trace binary into Git; the requirement is met by preparing it inside every fresh real-ready project.
5. Export the generated trace path through the normal ready workspace rather than hard-coding a machine-specific workspace location.

### 5. Runtime RPC verification and validation

1. Run the focused native TTD replay and runtime RPC tests with a real generated trace required. Build through build.bat feature selectors and format/tidy wrappers for changed C++ modules.
2. Run the frontend's focused debugger/catalog/launcher tests, contract build, TypeScript typecheck, lint, and formatter checks. Run the existing complete non-e2e unit/integration checks appropriate to both projects at the final milestone.
3. Start dev:extension:real:ready, use runtime/rpc/rpc-agent.bat discover to select the worktree instanceId, then call debug/trace/open and verify state, threads, registers, stackTrace, modules, forward/reverse stepping, breakpoint continue, and close. Never print discovery bearer tokens. Capture trace_id and operation_id for any failed RPC result.
4. Do not run any e2e suite. Record all validation commands, run counts, durations, skipped checks, and environment/setup limits in the execution report.
5. Review the final diff for user-path assumptions, trace size/artifacts, accidental mode broadening, missing comments, generated files, and documentation consistency.

## Plan review and revisions before implementation

I checked this sequence against the current contracts and source rather than assuming TTD already matches DbgEng. The first draft treated backend run control as if existing trace step/watchpoint calls were enough. Review found that this would still make F5 stop after one instruction and would reject ordinary code breakpoints. The plan now adds replay-owned breakpoints and directional continue-to-hit/boundary behavior as core deliverables.

I also found that a TTD call stack cannot be claimed from the existing adapter: it explicitly returns unsupported, so variable scopes would not have the frame storage needed by the shared DAP code. The plan now requires verified frame reconstruction and uses the existing variable projection only after stack and storage metadata are available. Symbol names remain optional where no symbol source exists; the implementation must report actual metadata and must not claim complete variable coverage for frames that cannot be mapped.

The fixture requirement applies only to dev:extension:real:ready. The launcher creates a fresh temporary project, which means a checked-in trace would be both unnecessarily large and in the wrong user-project location. The plan therefore records it in that temporary project's recode/traces directory when the ready project is prepared, and explicitly tests the recorder helper's output and failure behavior. A real TTD executable is available here, so the real fixture and runtime RPC checks remain planned validation steps rather than an environment limitation.

No implementation has started before this plan review.

## Second plan review during implementation

The implementation review added two correctness details before expanding validation: ordinary TTD `StepCount` completion must map to a completed step rather than a trace boundary, and continuing while stopped exactly on a breakpoint must move one recorded instruction first to avoid an immediate repeat hit. The stack unwinder also calls back into the replay cursor while the session lock is held, so its guest-memory callback must read the cursor directly; all DbgHelp access is serialized across trace sessions because DbgHelp maintains process-global state. The real recorded trace confirms that `.run` is sufficient for Replay to load this fixture; the TTD recorder also writes a separate `.out` diagnostic file, so an `.idx` artifact is not part of the ready trace success contract. A runtime RPC check exposed that TTD's default current thread must be marked explicitly when no DAP thread has been selected; the cursor's thread identity is now used and covered by replay and RPC tests.
