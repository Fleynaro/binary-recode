# Python RPC API Reference

This file is generated from the synchronized TypeScript RPC contract. The complete backend behavior, validation limits, side effects, and cost notes are also in [`runtime/rpc/API.md`](../../API.md).

Use `client.rpc.<category>.<method>(params)` for one explicit request. Empty request objects do not require a params argument. Request and result DTOs are exported by `recode_rpc_client.models`.

## `notifications/next`

Python call: `client.rpc.notifications.next(...)`.

**Parameters.** Optional `afterSequence` (unsigned decimal-string cursor), `waitMs` (`0..500`, default `0`), and `limit` (`1..64`, default `64`).

**Result and behavior.** `{ events, nextSequence, timedOut, gap, oldestAvailableSequence }`. One event is `{ sequence, method, params }` and uses the matching `RpcNotifications` payload. Without a cursor the call returns an immediate tail checkpoint and no old events. With a cursor, the HTTP request waits at most 500 ms for newer events. Retention is bounded to 2,048 events and 8 MiB; one notification is capped at 512 KiB and one response at 1 MiB. `gap` is true when requested sequences were evicted or an oversized event was dropped. Each instance has its own monotonically increasing sequence. The listener admits at most eight simultaneous HTTP requests, including pollers.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/capabilities`

Python call: `client.rpc.debug.capabilities(...)`.

**Parameters.** `{}`

**Result and behavior.** `DebugCapabilities`: live/trace availability and diagnostics, registry limit, and maximum memory-read size.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/processes`

Python call: `client.rpc.debug.processes(...)`.

**Parameters.** `{}`

**Result and behavior.** `DebugProcess[]`: visible local process ID and image path for native attach pickers. Command line is empty when the platform cannot provide it; the process state is `unknown` until a debugger session observes it.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/sessions`

Python call: `client.rpc.debug.sessions(...)`.

**Parameters.** `{}`

**Result and behavior.** `DebugSession[]`: all backend-owned live and trace sessions.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/launch`

Python call: `client.rpc.debug.launch(...)`.

**Parameters.** `DebugLaunchRequest`: `program`; optional `workingDirectory`, `arguments`, `environment`, `inheritEnvironment`, target description, first-chance exception policy, operation timeout, and opt-in `runtimePatchPath`.

**Result and behavior.** `DebugSessionCreated`: new isolated session plus process identity. With `runtimePatchPath`, the x64 DLL is loaded after the launched image reaches its PE entry point and the optional `ReCodePatchInitialize` export completes before launch returns; `runtimeLibrary` contains the load result.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/pcodeSnapshot/launch`

Python call: `client.rpc.debug.pcode_snapshot_launch(...)`.

**Parameters.** { functionId, snapshotPath }; snapshotPath must be a regular JSON file directly inside the selected function build/tests/snapshots directory and must match functionId.

**Result and behavior.** DebugSessionCreated: starts the selected snapshot as an isolated VM-backed live session at its first P-Code operation. The linked recording schema is validated before the common debugger session registry adopts it; this does not launch or attach to a native process.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `pcodeSnapshot/test`

Python call: `client.rpc.pcode_snapshot.test(...)`.

**Parameters.** { functionId, snapshotPath }; snapshotPath must be a regular JSON file directly inside that function's build/tests/snapshots directory and must not be a symbolic link or path escape.

**Result and behavior.** PcodeSnapshotTestResult: passed, mismatchCount, sanitized mismatch descriptions, operationsExecuted, and warningCount. Executes without a debugger and compares supported return/register bindings and captured memory expectations. Oracle mismatches are a successful comparison result with passed=false; execution or schema errors are RPC errors. Undefined-memory reads return zero and are included in warningCount.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/attach`

Python call: `client.rpc.debug.attach(...)`.

**Parameters.** `DebugAttachRequest`: decimal-string `processId`; optional target description, first-chance exception policy, operation timeout, and opt-in `runtimePatchPath`.

**Result and behavior.** `DebugSessionCreated`: new isolated session plus attached process identity; an optional runtime library is loaded and initialized before attach returns.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/trace/open`

Python call: `client.rpc.debug.trace_open(...)`.

**Parameters.** `{ tracePath }`

**Result and behavior.** `{ session, trace }`: creates a read-only replay session and returns trace bounds, process metadata, and thread/module/exception counts.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/close`

Python call: `client.rpc.debug.session_close(...)`.

**Parameters.** `{ sessionId, action? }`; live actions are `detach` or `terminate`; trace action is `close`.

**Result and behavior.** `DebugOperationResult`. Closes only the named session. Without `action`, an attached target is detached and a launched target is terminated; trace sessions are closed.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/library/load`

Python call: `client.rpc.debug.session_library_load(...)`.

**Parameters.** `RuntimeLibraryLoadRequest`: `sessionId`, `libraryPath`, optional `initializerSymbol` (defaults to `ReCodePatchInitialize`).

**Result and behavior.** `RuntimeLibraryLoadResult`: target `moduleBase`, `alreadyLoaded`, and `initialized`; initializer status `1` means installed, `2` means already initialized. Loader/initializer failures include `runtimeLibraryFailureCode` and remediation in `error.data`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/state`

Python call: `client.rpc.debug.session_state(...)`.

**Parameters.** { sessionId }

**Result and behavior.** Session state, continuation flag, process metadata, current thread, current instruction pointer, and optional full-width trace position. VM-backed snapshot sessions also return optional pcodeInstructionAddress, pcodeOperationIndex, pcodeSourcePath, and one-based pcodeSourceLine for the current operation.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/threads`

Python call: `client.rpc.debug.session_threads(...)`.

**Parameters.** `{ sessionId }`

**Result and behavior.** `DebugThread[]`: per-thread state and current instruction pointer.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/thread/select`

Python call: `client.rpc.debug.session_thread_select(...)`.

**Parameters.** `{ sessionId, threadId }`

**Result and behavior.** `{ threadId, selected }`; changes the thread used by register, stack, and step operations.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/registers`

Python call: `client.rpc.debug.session_registers(...)`.

**Parameters.** `{ sessionId, threadId? }`

**Result and behavior.** `DebugRegister[]`: architecture metadata, raw `hexBytes`, and explicit byte order for sampled values.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/stackTrace`

Python call: `client.rpc.debug.session_stack_trace(...)`.

**Parameters.** `{ sessionId, threadId?, maximumFrames? }`

**Result and behavior.** `DebugStackFrame[]`: runtime instruction, stack/frame pointers, function, module identity, and per-frame PDB path/line when available.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/source/resolve`

Python call: `client.rpc.debug.session_source_resolve(...)`.

**Parameters.** `{ sessionId, path, line, moduleBase? }`; `line` is one-based and optional `moduleBase` disambiguates identical source paths.

**Result and behavior.** All `DebugNativeSourceAddress[]` returned by DbgEng for the PDB line, including runtime instruction and module identity. A missing or unloaded PDB source resolves to an empty array so the client can retain a pending breakpoint.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/frame/variables`

Python call: `client.rpc.debug.session_frame_variables(...)`.

**Parameters.** `{ sessionId, threadId, frameLevel, scope?, expression? }`; scope is `locals`, `arguments`, or `children`, with `expression` required for children.

**Result and behavior.** `DebugNativeVariable[]` for the requested thread and zero-based stack frame. Values are sampled from DbgEng's current PDB scope and do not retain native symbol handles.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/frame/evaluate`

Python call: `client.rpc.debug.session_frame_evaluate(...)`.

**Parameters.** `{ sessionId, threadId, frameLevel, expression }`

**Result and behavior.** One `DebugNativeVariable` evaluated by DbgEng in the selected native PDB frame, with type, value, child count, and optional storage address.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/memory/regions`

Python call: `client.rpc.debug.session_memory_regions(...)`.

**Parameters.** `{ sessionId }`

**Result and behavior.** `DebugMemoryRegion[]`: readable/writable/executable target ranges.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/memory/read`

Python call: `client.rpc.debug.session_memory_read(...)`.

**Parameters.** `{ sessionId, address, size }`

**Result and behavior.** `DebugMemoryRead`: requested/transferred lengths, completion flag, and lowercase hexadecimal `hexBytes` prefixed with `0x`. Reads are bounded by `maximumMemoryRead`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/memory/write`

Python call: `client.rpc.debug.session_memory_write(...)`.

**Parameters.** `{ sessionId, address, hexBytes }`

**Result and behavior.** Live-only `DebugOperationResult` with `writtenSize`; replay sessions return an unsupported/read-only error.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/modules`

Python call: `client.rpc.debug.session_modules(...)`.

**Parameters.** `{ sessionId }`

**Result and behavior.** `DebugModule[]`: full path, runtime base, size, and symbol-load state.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/symbol/resolve`

Python call: `client.rpc.debug.session_symbol_resolve(...)`.

**Parameters.** `{ sessionId, name }`

**Result and behavior.** `{ name, address }` for a name resolved in that session's process.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/events`

Python call: `client.rpc.debug.session_events(...)`.

**Parameters.** `{ sessionId, maximumEvents? }`

**Result and behavior.** Ordered `DebugSessionEvent[]`; HTTP clients poll this queue because HTTP is request/response only.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/continue`

Python call: `client.rpc.debug.session_continue(...)`.

**Parameters.** `{ sessionId }`

**Result and behavior.** `DebugOperationResult` immediately acknowledges the nonblocking continuation. Completion arrives later through `debug/event` on stdio or as an `operationCompleted` entry from `debug/session/events`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/pause`

Python call: `client.rpc.debug.session_pause(...)`.

**Parameters.** `{ sessionId }`

**Result and behavior.** `DebugStopReason` after the target has stopped.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/step`

Python call: `client.rpc.debug.session_step(...)`.

**Parameters.** { sessionId, action?, count?, sourceLevel?, granularity? }; action is into, over, out, forward, or back. For VM-backed sessions, granularity may be operation, instruction, or sourceLine; the default is instruction. A VM operation is one Low P-Code operation, instruction completes the current original machine instruction group, and sourceLine runs until the supplied VM source location changes (or advances one instruction when no source mapping exists). For live native PDB frames, sourceLevel: true retains DbgEng source-line stepping; other native live steps retain their existing behavior. Replay over/out behavior is unchanged.

**Result and behavior.** Live sessions return DebugStopReason; replay sessions return DebugTraceStepResult for supported actions. Reverse stepping is unsupported by P-Code snapshot sessions.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/stepLine`

Python call: `client.rpc.debug.session_step_line(...)`.

**Parameters.** `{ sessionId, addresses, maximumInstructions? }`; `addresses` is the bounded set (maximum 65,536) of runtime instruction VAs mapped to the current generated C line. `maximumInstructions` is 1-256 and defaults to 32.

**Result and behavior.** `DebugLineStepResult`: last stop reason, instructions executed, and whether the actual instruction pointer left the supplied line address set. Live-only; Step Over is applied between each address check. Intermediate `stepComplete` notifications are suppressed for the batch; the result is authoritative.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/breakpoints`

Python call: `client.rpc.debug.session_breakpoints(...)`.

**Parameters.** `{ sessionId }`

**Result and behavior.** `DebugBreakpoint[]`, including enabled state, hit count, and all owner groups. Replay code breakpoints are logical session entries installed as temporary TTD execute watchpoints during directional continue.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/breakpoints/set`

Python call: `client.rpc.debug.session_breakpoints_set(...)`.

**Parameters.** `DebugBreakpointGroupRequest`: `sessionId`, `groupId`, and exactly one full replacement list: legacy `addresses`, or `breakpoints` entries with `address` and optional `oneShot`. A persisted listing owner may update the one-shot setting of its shared native breakpoint, and that setting applies to every owner.

**Result and behavior.** `DebugBreakpointLocation[]`; repeated addresses from different groups share the session breakpoint until the last owner removes it. One-shot entries are retired from all session groups when hit.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/breakpoint/enable`

Python call: `client.rpc.debug.session_breakpoint_enable(...)`.

**Parameters.** `{ sessionId, breakpointId, enabled }`

**Result and behavior.** Updated breakpoint ID and enabled state. Replay sessions apply the change to the logical breakpoint registry used by continue and reverse-continue.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/breakpoint/remove`

Python call: `client.rpc.debug.session_breakpoint_remove(...)`.

**Parameters.** `{ sessionId, breakpointId }`

**Result and behavior.** Breakpoint ID and whether it was removed.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/watchpoints`

Python call: `client.rpc.debug.session_watchpoints(...)`.

**Parameters.** `{ sessionId }`

**Result and behavior.** `DebugWatchpoint[]`, including optional user name, access mode, and hit count.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/watchpoint/add`

Python call: `client.rpc.debug.session_watchpoint_add(...)`.

**Parameters.** `{ sessionId, address, size?, access?, name? }`; size is one through eight bytes; access is `read`, `write`, or `readWrite` for DbgEng memory breakpoints.

**Result and behavior.** Named `DebugWatchpoint` created by the live engine.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/watchpoint/enable`

Python call: `client.rpc.debug.session_watchpoint_enable(...)`.

**Parameters.** `{ sessionId, watchpointId, enabled }`

**Result and behavior.** Updated watchpoint ID and enabled state.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/watchpoint/remove`

Python call: `client.rpc.debug.session_watchpoint_remove(...)`.

**Parameters.** `{ sessionId, watchpointId }`

**Result and behavior.** Watchpoint ID and whether it was removed.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/trace/info`

Python call: `client.rpc.debug.session_trace_info(...)`.

**Parameters.** `{ sessionId }`

**Result and behavior.** `DebugTraceInfo`; trace positions are decimal strings to preserve unsigned 64-bit values.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/trace/position`

Python call: `client.rpc.debug.session_trace_position(...)`.

**Parameters.** `{ sessionId }`

**Result and behavior.** Current `DebugTracePosition` using exact decimal strings.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/trace/seek`

Python call: `client.rpc.debug.session_trace_seek(...)`.

**Parameters.** `{ sessionId, sequence, steps }`; `sequence` and `steps` are decimal strings.

**Result and behavior.** New `DebugTracePosition`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/trace/step`

Python call: `client.rpc.debug.session_trace_step(...)`.

**Parameters.** `{ sessionId, direction?, count? }`; direction is `forward` or `backward`.

**Result and behavior.** `DebugTraceStepResult` with the new cursor and stop category.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/trace/continue`

Python call: `client.rpc.debug.session_trace_continue(...)`.

**Parameters.** `{ sessionId, direction? }`; direction is `forward` or `backward`.

**Result and behavior.** `DebugTraceStepResult`; replay runs to the nearest enabled code breakpoint, recorded exception, or trace boundary. A breakpoint at the current cursor is passed before searching to prevent a repeat stop.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `debug/session/trace/watchpoint`

Python call: `client.rpc.debug.session_trace_watchpoint(...)`.

**Parameters.** `{ sessionId, address, size?, access? }`

**Result and behavior.** `DebugTraceStepResult` after replaying to the matching access or trace boundary.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `workspace/initialize`

Python call: `client.rpc.workspace.initialize(...)`.

**Parameters.** `WorkspaceInitializeRequest`: required `rootPath`; optional `project: ProjectDescriptor`.

**Result and behavior.** `GeneratedSourceTree`: generated `recode` root, source version, and generation progress. Initializes/reconnects the workspace and publishes shared source headers; it never queues function decompilation. Function inventory and files remain deferred for unanalyzed projects until analysis completes. Large catalogs (more than 4,096 generated source files, functions, or type descriptors) return a lightweight tree summary so opening the project does not hydrate an unbounded inventory; canonical entities and generated-source navigation remain available through indexed Search/type/listing/source-map RPCs. Use `taskQueue/startDecompileAll` to opt in to project-wide function work or open one function to queue it interactively.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `workspace/load`

Python call: `client.rpc.workspace.load(...)`.

**Parameters.** `{ functionOffset?, functionLimit? }`; offset is nonnegative, limit is from 0 through 4,096, and the default limit is 512.

**Result and behavior.** `WorkspaceSnapshot`: image identity/range/architecture, a bounded `functions[]` page, total `functionCount`, `functionOffset`, `functionsComplete` (true only when this response contains the full catalog), optional `initialFunction` (first body-backed function summary), backend version/build timestamp, and optional project/generated-source state. Page through the catalog with `functionOffset`; set `functionLimit: 0` for image/project metadata only. This keeps workspace initialization bounded for large projects while preserving access to every function.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `project/status`

Python call: `client.rpc.project.status(...)`.

**Parameters.** `{}`

**Result and behavior.** `ProjectStatus`: `state` (`closed`/`open`), `analysisStatus` (`not-analyzed`/`ready`), and optional project descriptor.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `project/create`

Python call: `client.rpc.project.create(...)`.

**Parameters.** `{ project: ProjectDescriptor }`; descriptor fields: `id`, `name`, `rootPath`, `binaryPath`, `architecture`, `compiler`, optional `analysisComplete`, and optional `fixtureProfile: "test-analyzers-integration"`.

**Result and behavior.** `ProjectStatus`. Opens/loads the described binary project. The first successful load captures `binaryPath` into the portable project object store; later opens restore the pinned bytes if that original path is missing and reject changed bytes when it still exists. The descriptor path remains informational. The fixture profile is an explicit opt-in used by `dev:extension:analysis` and runtime RPC integration tests; ordinary onboarding seeds generic primitives only.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `project/migrationFormats`

Python call: `client.rpc.project.migration_formats(...)`.

**Parameters.** `{}`

**Result and behavior.** `{ formats: ProjectMigrationFormat[] }`: currently advertises `ghidra.gzf` (`Ghidra (GZF)`) with `.gzf` file hints. The common provider contract also permits directory sources for formats that accept them.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `project/migrate`

Python call: `client.rpc.project.migrate(...)`.

**Parameters.** `{ formatId, sourcePath, destinationPath, projectName? }`

**Result and behavior.** `ProjectMigrationResult`: validates the selected source, then overlaps entity extraction with batched normalization and writes to the ordinary event log, SQLite projection, and listing chunks through a backpressure-bounded stream. The stream queue holds at most 64 MiB of payloads and at most 8,192 entities (one oversized entity may occupy the otherwise-empty queue); no project-sized normalized NDJSON file is created. For compatibility, `storage.snapshotBytes` reports entity-stream bytes passed to normalization and `snapshotStoredBytes` is zero. Returns final entity counts plus event-log, projection, object-store, and total project sizes. Before returning, it publishes the initial `recode/` source tree and stages the Patch SDK; it does not queue function decompilation. Start optional project-wide work with `taskQueue/startDecompileAll`, or open individual functions to request them interactively. It creates and opens a new project and rejects unsupported formats or destinations that already contain `.recode` metadata or a generated `recode/` tree.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `project/close`

Python call: `client.rpc.project.close(...)`.

**Parameters.** `{}`

**Result and behavior.** `ProjectStatus`. Closes the active project and clears its process-local generated-source and listing state.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `analysis/catalog`

Python call: `client.rpc.analysis.catalog(...)`.

**Parameters.** `{}`

**Result and behavior.** `AnalyzerDefinition[]`, including settings/defaults exposed by each analyzer.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `analysis/start`

Python call: `client.rpc.analysis.start(...)`.

**Parameters.** `AnalysisStartRequest`: `analyzerIds: string[]`, `settings: Record<string, Record<string, boolean \

**Result and behavior.** number \ | string>>`. | `AnalysisResult`: analysis ID, completed status, terminal events for actual native analyzer stages (completed, skipped, or disabled). While the synchronous request runs, the real backend publishes analysis/progress snapshots over stdio and the notifications/next HTTP replay window. After successful analysis, the backend starts deferred function-source generation in a bounded background worker.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `events/facets`

Python call: `client.rpc.events.facets(...)`.

**Parameters.** `{}`

**Result and behavior.** `{ kinds, sources, targetKinds }`, each derived from the complete indexed project history rather than the currently loaded page.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `events/list`

Python call: `client.rpc.events.list(...)`.

**Parameters.** Optional `query` (up to 256 UTF-8 bytes), exact `kind`, `source`, `targetKind`, `targetId`, `operationId`, inclusive `fromMilliseconds`, exclusive `toMilliseconds`, `snapshotSequence`, `beforeSequence`, and `pageSize` (`1..100`, default `50`). Sequence and timestamp values are unsigned decimal strings. Search terms are matched as literal substrings across readable event facts.

**Result and behavior.** `{ items, snapshotSequence, nextSequence, pageSize }`. Returns readable newest-first summaries with a detailed `description` of each event's project-state effect, from backend trigram FTS search and exact filters. The first page pins a high-water sequence; pass it with `nextSequence` as `beforeSequence` to continue that same view.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `events/get`

Python call: `client.rpc.events.get(...)`.

**Parameters.** `{ eventId, snapshotSequence }` from a list result.

**Result and behavior.** The selected summary, including the same detailed project-state `description`, bounded schema-decoded field samples when supported, and technical event/aggregate/correlation/causation/idempotency/checksum provenance. `rawPayload` contains the complete canonical payload loaded on demand from authoritative storage; `payloadBytes` reports its exact byte length, `payloadEncoding` identifies the event schema, `payloadTransferEncoding` is `utf8` or `base64`, and `detailsAvailability` is `available` or `unsupported`. Stale selections return `null`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `function/get`

Python call: `client.rpc.function.get(...)`.

**Parameters.** `{ functionId }`

**Result and behavior.** `FunctionMetadata`: summary plus any projected or already-durable signature, stable `namespaceId`, current `namespaceName`, parameters, and locals. This metadata read does not start decompilation or rebuild project-wide source/type metadata; use `decompiler/get` to enqueue missing source through the durable queue.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `function/reports/generate`

Python call: `client.rpc.function.reports_generate(...)`.

**Parameters.** `{ functionIds?, cursor?, limit? }`; omit both `functionIds` and `cursor` to read the first catalog page (default 16, maximum 64). Continue with the exclusive `{ entryAddress, functionId }` cursor returned by the preceding page; a cursor cannot be combined with `functionIds`. Explicit IDs remain a non-empty unique array of at most 64 local functions; `limit` caps that selected set.

**Result and behavior.** `{ imageId, totalLocalFunctionCount, totalFunctionCount, generatedFunctionCount, limit, hasMore, nextCursor, functionOrder, reports }`; `totalLocalFunctionCount` is null when the exact local count is not available from the bounded resident catalog, while `totalFunctionCount` is read from the indexed projection. Each report contains `functionId`, `name`, `entryAddress`, original instruction and low-P-Code operation counts, and complete Ghidra-oracle-style Markdown. When the complete catalog fits the existing 512-function resident snapshot, pages sort only that bounded working set; larger projects seek `function_current_by_entry` by address space, entry address, and function ID and read at most `limit + 1` indexed rows. Both paths resolve only the selected page's relationships, types, and report bodies. Cost grows with the requested page and its referenced rows; the small-project compatibility path has a documented 512-function ceiling. External functions are skipped while the cursor still advances through the global order. Markdown includes function information, a collapsible caller/callee section with address-named Markdown links, intersecting memory blocks, collapsible low P-code, a `Types` table linking current return, parameter, and variable type names under the sibling `types/` directory, and generated C source. The `Types` table does not display stable type IDs; pointer and array types are shown without report links because they have no standalone Markdown page. Native call relationships include resolved local direct calls and unconditional branches from one function body to a different local function entry as tail-call relationships; intra-body branches and unresolved indirect calls are omitted.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `function/prototype/set`

Python call: `client.rpc.function.prototype_set(...)`.

**Parameters.** `SetFunctionPrototypeRequest`: `functionId`, complete `prototype`.

**Result and behavior.** `MutationResponse`; assigns the ordinary function's canonical core signature and reports regenerated source files.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `function/prototype/search`

Python call: `client.rpc.function.prototype_search(...)`.

**Parameters.** `PrototypeSearchRequest`: `query`, optional `limit`.

**Result and behavior.** `PrototypeSearchResponse`: ranked existing function/signature-type matches, maximum 50, and `hasMore`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `function/resolveAddress`

Python call: `client.rpc.function.resolve_address(...)`.

**Parameters.** `{ imageId, address }`

**Result and behavior.** `FunctionSummary` or `null` when no function owns the address. Address strings accept the contract's canonical address form.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `cfg/get`

Python call: `client.rpc.cfg.get(...)`.

**Parameters.** `{ functionId }`

**Result and behavior.** `ControlFlowGraph`: entry block, basic blocks, typed edges, and version. The backend derives leaders and branch/fallthrough edges from decoded instruction flow when an older or initial function snapshot has no stored blocks. Conditional taken and fallthrough edges are returned as `conditional-true` and `conditional-false`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `highPcode/get`

Python call: `client.rpc.high_pcode.get(...)`.

**Parameters.** `{ functionId, mode? }`, where `mode` is `full` (default) or `simplified`

**Result and behavior.** `HighPcodeGraph`: operations, SSA values/uses, recovered `localVariables` with storage pieces, instruction mapping, rendered text, version, and the selected graph mode. Full mode preserves the exact High P-Code/SSA projection. Simplified mode conservatively contracts single-use temporary/register COPY chains in the native backend, including transparent copies directly before RETURN while retaining the return operation. It emits optional `edgeOnlyValueIds` for verified, unnamed unique-space temporaries and register-backed values with surviving producers and consumers. Such values remain in the SSA payload with their provenance, while the viewer draws one labeled operation-to-operation edge per input use, including fan-out. The simplifier does not remove PHI/merge, control, call, memory, or cast operations; named/addressable values, dead outputs, and values with inconsistent or incomplete def-use data remain visible as nodes. Simplified operations, values, and rewritten input edges include original operation/value provenance; rewritten input edges also retain bypassed operation addresses for source-address search. Addressable source variables also carry optional `symbolId`, current `symbolName`, and `displayType`; register-backed values include an optional language-resolved `registerName`, while each value's `space`, `offset`, and `size` describe its RAM, register, or stack storage for debugger inspection. Each recovered local variable includes its stable function-scoped `id`, name, type, optional first-use scope, and all mapped stack/register storage pieces; storage pieces include `registerName` when the project language resolves one. RAM offsets are preferred-image addresses and must be mapped through the exact loaded image before a process-memory read. Older backends may omit these optional additions.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `instructions/get`

Python call: `client.rpc.instructions.get(...)`.

**Parameters.** `InstructionRangeRequest`: `imageId`, `startAddress`, `endAddress`, optional `maxInstructions` (at most 512).

**Result and behavior.** `InstructionRangeResponse`: instructions, range boundary flags, owning `blockId`/`isBlockEntry`, and version. Each instruction's block ownership uses its containing block; older blockless snapshots use the same decoded-flow CFG recovery as `cfg/get`. The request visits only indexed Listing scopes intersecting the address range, caps returned instructions at 512, reads scopes through the 32 MiB bounded-transient reserve, and releases each temporary scope after the response is assembled; cost depends on scopes intersecting the requested range rather than unrelated project entities.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `decompiler/get`

Python call: `client.rpc.decompiler.get(...)`.

**Parameters.** `{ functionId }`

**Result and behavior.** `DecompilerDocument`: C source text and source version. If no artifact exists, the function is admitted to the durable interactive-priority queue and the method returns `status: "queued"` with an empty `source`; this is a pending result, not an RPC failure.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `instruction/delete`

Python call: `client.rpc.instruction.delete(...)`.

**Parameters.** `DeleteInstructionRequest`: `imageId`, `functionId`, and `address`.

**Result and behavior.** `DeleteInstructionResponse`: deleted address, updated function metadata, instruction version, and CFG.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `instruction/override`

Python call: `client.rpc.instruction.override(...)`.

**Parameters.** `InstructionOverrideRequest`: `imageId`, `operation`, and for edits `address`; optional edit fields are `bytes`, `instructionMask`, `context`, `overrideId`, and `expectedRevision`. History toggles require `targetOverrideId`.

**Result and behavior.** `InstructionOverrideResponse`: stable override identity, operation, address when applicable, and committed revision. Operations are `replace`, `undefine`, `set_mask`, `set_context`, `revert`, and `restore`; replacement bytes must decode to one instruction. Edits apply to the sole active instruction at the address and reject stale revisions.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/info`

Python call: `client.rpc.listing.info(...)`.

**Parameters.** `{ imageId }`

**Result and behavior.** `ListingInfoResponse`: listing identity/count/address bounds/version, current `ListingSettings`, and a compact `segments` catalog with one stable section identity, canonical header position, inclusive address bounds, and inclusive final row position per loader-owned PE region. This catalog is available before any `listing/range` page is loaded so the frontend can identify the active section after arbitrary scrolling. The count includes one semantic header for each loader-owned PE memory region and, by default, one row for every mapped byte not already represented by a code instruction or known symbol. Address bounds cover the first through last mapped byte.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/range`

Python call: `client.rpc.listing.range(...)`.

**Parameters.** `ListingRangeRequest`: `imageId`, `startPosition`, `count`, optional `requestToken`, optional `debugSessionId`, optional `includePCode` (boolean).

**Result and behavior.** `ListingRangeResponse`: bounded page entries and listing version. Function owners for the at most 512 instruction rows are resolved in one set-oriented query through `function_current_by_range_address` and `function_current_by_entry`; the RPC does not retain an instruction-to-function array or issue one query per row. Bookmark markers are fetched for at most the page's 512 distinct addresses in one set-oriented lookup through `listing_bookmarks_by_address`; each row includes its newest bookmark, when present. `includePCode: true` requests derived P-Code only for this bounded response, independent of the global display preference; its work is proportional to the requested instructions and their decoded operation counts. PE images include `segment-header` entries in the same canonical address-sorted stream as functions, code, and data; each carries the PE region name, start `address`, inclusive `endAddress`, and `segmentEndPosition`. These rows come from loader-owned PE regions and do not include debugger TTD memory. Unknown mapped bytes are returned one byte per `padding` row by default, with the actual byte value and `??` marker; `showUnknownBytes: false` folds each contiguous unknown run into one compact row. Decoding is limited to executable PE regions; uncovered bytes in non-executable regions are presented as data or read-only data according to permissions. Data rows resolve selected data-object roots through one bounded exact-address batch query against the existing range index and resolve typed data symbols at their exact addresses. Typed data entries preserve the raw symbol label as optional `symbolName` when the underlying Listing row has one, so type decoration does not replace the name with the decoded static value. When a generated global declaration is available, the row includes its exact generated-source `globalId` (the canonical project-symbol ID when available); clicking the typed global row uses the existing indexed source-map lookup for that one ID. Array rows include `dataTypeElementCount`. A selected zero-sized descriptor, including imported pointers with architecture-defined width, still receives a rendered `dataTypeName` and `dataTypeKind`; display spelling is resolved from the pinned SQLite query by type ID, with repeated IDs cached for the page. Imported arrays whose descriptor has zero byte size infer a readable extent from their explicit element count and known element size, bounded to a 64 KiB whole-element prefix. This adds work only for distinct zero-sized types present in the bounded page and uses the `data_type` identity index. Typed roots carry declared byte length, static bytes/value, field comments, and a depth- and response-bounded nested field tree; one-byte rows inside a rendered typed range set `coveredByDataType` so the frontend can collapse their visual height without changing canonical positions. Arrays expose up to 128 elements per node, nesting is limited to eight levels, field trees are capped at 512 nodes per page, each primary-image read at 64 KiB, and aggregate type-data reads at 256 KiB per page. Code and data entries include up to eight incoming XREFs read from the destination-address index, their full reference kind, origin, location subtype, access, and operand metadata. The SQLite batch requests one additional indexed row to detect a truncated preview without scanning every reference to high-fan-in addresses; in this range response, `xrefCount` is exact when `xrefCountIsLowerBound` is false and otherwise is the lower bound of eight. `listing/xrefs` returns the exact total when the user opens XREF details. `xrefsTruncated` indicates that more references exist than the preview contains. The backend deduplicates destination addresses for the page and performs bounded set-oriented preview reads rather than one reference query per row. Function metadata includes the same bounded caller XREF list. If the optional XREF batch is unavailable or malformed, listing rows still return with empty XREF arrays and `xrefCount` omitted; the backend records a warning and reports the unavailable batch in the listing trace. Without `debugSessionId`, rows come from the analyzed image. When supplied, it must identify a stopped live or TTD trace session containing the analyzed image; the backend overlays memory at that session's current stop or trace cursor, re-decodes instruction bytes and refreshes typed data fields, then echoes the same ID in `debugSessionId`. Before resolving selected data objects, `listing/range` reconciles each bounded data or padding row with the pinned SQLite memory-region query. If the current projection identifies executable memory, the row remains a one-byte `padding` entry with region `CODE`; analyzer-created opaque data objects are not allowed to replace executable fill bytes. This adds one indexed memory-region range lookup per address space represented in the at-most-512-row page, then the existing batched object and symbol lookups run only for non-executable rows. Runtime overlay therefore does not expand the byte into a multi-byte `undefined` value. Other typed values and zero-sized pointer rows retain bounded declared-width reads. Instruction rows whose complete runtime decode window is zero retain their analyzed PE instruction and set both `zeroMemoryFallback` and `runtimeOverlay`, allowing the frontend to replace the static row and identify the offline decode. Other runtime rows that cannot be decoded or formatted retain their current bytes as `DB` or hexadecimal fallback values; successfully decoded rows use their re-decoded instruction bytes. Invalid identities return `-32602`; a running or image-mismatched session returns `-32002`; memory-read failures preserve their debugger RPC error. The request cost is bounded by the requested page, the address-range owner index, and the per-page XREF/data/bookmark batch limits; it does not grow with unrelated function bodies for owner lookup.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/data/setType`

Python call: `client.rpc.listing.data_set_type(...)`.

**Parameters.** `SetListingDataTypeRequest`: `imageId`, mapped non-executable `address`, and canonical `typeId`.

**Result and behavior.** `MutationResponse`: persists a selected `DataObject` at the requested address through the project event log, with the selected type's inclusive byte range, alignment, and mapped-region read-only state. The type must have a concrete valid layout and fit entirely inside the mapped PE region. The backend refreshes listing state after commit; subsequent `listing/range` calls return the typed root and bounded field data. Invalid images, executable/out-of-image addresses, or incompatible types return `-32602`; project command failures return `-32001`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/resolvePosition`

Python call: `client.rpc.listing.resolve_position(...)`.

**Parameters.** `ListingPositionRequest`: `imageId`, `address`.

**Result and behavior.** `ListingPositionResponse`: position, entry ID, and canonical address.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/resolvePositions`

Python call: `client.rpc.listing.resolve_positions(...)`.

**Parameters.** `ListingPositionsRequest`: `imageId` and up to 512 ordered addresses.

**Result and behavior.** `ListingPositionsResponse`: one canonical address and nullable exact/containing Listing position per input, preserving order. It resolves all target scopes through one batched rank-prefix query and reads only the distinct requested 16 KiB scopes; cost is proportional to the bounded input and touched scopes, not unrelated project entities. Invalid images, malformed addresses, or more than 512 addresses return `-32602`; storage/query failures return `-32001`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/edges`

Python call: `client.rpc.listing.edges(...)`.

**Parameters.** `ListingEdgesRequest`: `imageId`, `startPosition`, `endPosition`.

**Result and behavior.** `ListingEdgesResponse`: visible jump/call edges and listing version. Edges come from the canonical reference projection. Listing edge reads use the partial source/target flow indexes to exclude data references in SQLite before ranking, then read only buckets touching the requested rows; the service scans at most 8,192 flow-reference rows and returns at most 512 edges. The webview requests 64-row aligned windows to keep scroll work bounded. `sourceMnemonic` is included when the source instruction is in the materialized window; it is omitted for off-window sources while their typed flow metadata and addresses remain available. If a reference batch is unavailable or malformed, the service returns an empty edge page and records a warning so optional flow lines do not fail the listing operation.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/xrefs`

Python call: `client.rpc.listing.xrefs(...)`.

**Parameters.** `ListingXRefsRequest`: `imageId`, `address`, non-negative `offset`, positive `limit`.

**Result and behavior.** `ListingXRefsResponse`: a page of typed references from the canonical target-to-source index, `totalCount`, `hasMore`, `nextOffset`, and listing version. The service caps each response at 64 references; use `nextOffset` to continue. XREF detail pages keep the listing-range payload bounded while allowing the UI to reveal every incoming reference. Invalid parameters return `-32602`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/bookmarks`

Python call: `client.rpc.listing.bookmarks(...)`.

**Parameters.** `ListingBookmarkPageRequest`: `limit` from 1 through 512 and optional exclusive keyset `cursor: { lastModified, id }`.

**Result and behavior.** `ListingBookmarkPageResponse`: at most `limit` current bookmark snapshots in recent-first order, `hasMore`, and `nextCursor`. Uses `listing_bookmarks_by_recent` with a keyset predicate and one additional indexed row to detect continuation; it does not count or materialize the full collection. Each item includes `id`, `entryId`, `address`, `color`, `comment`, and optional `name`, `category`, `source`, and `lastModified`. Imported GZF and analyzer bookmarks share this collection. Cost is O(L log N) for requested page size L, independent of unrelated bookmark rows apart from the B-tree seek.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/bookmark/get`

Python call: `client.rpc.listing.bookmark_get(...)`.

**Parameters.** `{ bookmarkId }`

**Result and behavior.** One current bookmark snapshot read by the `(project_id, bookmark_id)` primary-key index. Missing IDs return `-32602`. Used only when the user opens an edit dialog from a search result.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/bookmark/create`

Python call: `client.rpc.listing.bookmark_create(...)`.

**Parameters.** `BookmarkCreateRequest`: `entryId`, `address`, `color` (`blue`, `green`, `yellow`, `red`, `purple`), `comment`.

**Result and behavior.** The created `Bookmark`; commits `BookmarkStateChanged` to `events.log` and its SQLite reducer before returning. Cost is one indexed Listing entry validation and one affected bookmark row.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/bookmark/update`

Python call: `client.rpc.listing.bookmark_update(...)`.

**Parameters.** `BookmarkUpdateRequest`: `bookmarkId`, `color`, `comment`.

**Result and behavior.** The updated `Bookmark`; loads by the `(project_id, bookmark_id)` primary key and commits a complete `BookmarkStateChanged` snapshot. Cost is one affected row.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/bookmark/delete`

Python call: `client.rpc.listing.bookmark_delete(...)`.

**Parameters.** `{ bookmarkId }`

**Result and behavior.** `{ bookmarkId }` for the removed bookmark; commits `BookmarkRemoved`, which deletes that row and its FTS posting. Cost is one primary-key lookup and one affected row.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/breakpoints`

Python call: `client.rpc.listing.breakpoints(...)`.

**Parameters.** `{}`

**Result and behavior.** `Breakpoint[]`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/breakpoint/set`

Python call: `client.rpc.listing.breakpoint_set(...)`.

**Parameters.** `BreakpointRequest`: `entryId`, `address`, `enabled`, optional `name` (1-128 characters), and optional `oneShot`.

**Result and behavior.** Named `Breakpoint` with its one-shot setting, or `null` when disabling/removing it. The name is indexed by Global Search.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/settings/get`

Python call: `client.rpc.listing.settings_get(...)`.

**Parameters.** `{}`

**Result and behavior.** `ListingSettings`: visibility flags (including `showUnknownBytes`, which defaults to `true`), `maxPCodeLines`, and address/bytes/code column widths.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `listing/settings/set`

Python call: `client.rpc.listing.settings_set(...)`.

**Parameters.** Full `ListingSettings` object.

**Result and behavior.** The accepted `ListingSettings`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/tree`

Python call: `client.rpc.source.tree(...)`.

**Parameters.** `{ backgroundGeneration?: boolean }`; `backgroundGeneration: true` requests nonblocking shared-header publication.

**Result and behavior.** `GeneratedSourceTree`: canonical type/global/function file inventory and current file status. Use `taskQueue/startDecompileAll` to opt in to bulk decompilation. `decompile_function` writes only the native artifact and dependency snapshot; the `source_refresh` coordinator waits for the required functions, then regenerates each affected physical file once.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/tree/status`

Python call: `client.rpc.source.tree_status(...)`.

**Parameters.** `{}`

**Result and behavior.** `SourceTreeGenerationStatus`: `idle`, `queued`, `running`, `complete`, or `partial`, completed/total function count, and per-function failures. Counts include only function snapshots with saved body ranges that can be decompiled; bodyless external API declarations remain available in workspace/search results without creating false decompilation failures. Poll this lightweight endpoint while generation is queued/running; if queued after a prior job is cancelled, refresh `source/tree` to start the replacement job.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/file/search`

Python call: `client.rpc.source.file_search(...)`.

**Parameters.** `GeneratedSourceFileSearchRequest`: optional literal path prefix, exclusive `afterPath`, `header`/`implementation` filter, and limit 1вЂ“100 (default 30).

**Result and behavior.** One indexed SQLite path page with at most 100 file summaries and a continuation cursor. Expected work is O(log F + page size), where F is the number of registered generated files.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/file/get`

Python call: `client.rpc.source.file_get(...)`.

**Parameters.** `fileId` or exact `relativePath`.

**Result and behavior.** One indexed file lookup and only that file's ordered member rows, including automatic/manual order and namespace grouping owned by the file.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/file/layout/set`

Python call: `client.rpc.source.file_layout_set(...)`.

**Parameters.** `fileId`; optional `expectedRevision`, `orderMode`, `sortKey: "name"`, `groupByNamespace`, `namespaceOrder`, and a complete optional `memberOrder`.

**Result and behavior.** Persists one file's layout synchronously. Event work is proportional to that file's current members and does not traverse unrelated project entities.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/entity/location/set`

Python call: `client.rpc.source.entity_location_set(...)`.

**Parameters.** `{ entityKind: "type"

**Result and behavior.** "function" | "global", entityId, role, relativePath }`; types and globals support declaration, functions support declaration/definition. For a function declaration only, an empty `relativePath` removes the declaration binding and keeps the function definition. | Synchronously moves one entity role, publishes the new and remaining old layouts, updates only affected include dependents, then removes an emptied old file. Removing a function declaration preserves the definition owner as the durable definition-only marker; function source regeneration omits its declaration header and self-include, while definition refresh remains at the assigned `.cpp`. Function declaration moves or removal refresh the function and callers; definition moves refresh that function. Type moves refresh indexed function declaration headers. Global moves refresh affected function implementations from durable decompilation-index builder inputs, without native decompilation. Global moves merge current-revision decompilation-index users, including known users in incomplete coverage, with exact target-indexed reference pages; function moves use those pages when dependency coverage is incomplete or stale. These indexed queries and batched function-body ownership lookups do not scan the project. The synchronous work is bounded to 50,000 references and (for globals) 4,096 target bytes when reference fallback applies; the operation rejects before ownership changes if those bounds are exceeded or if it would update more than 10,000 functions, 256 files, or 10,000 affected file members. Redecompilation refresh uses current stored owners and leaves old paths untouched.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/collectStructureMethods`

Python call: `client.rpc.source.collect_structure_methods(...)`.

**Parameters.** `{ typeId, relativePath? }`; optional `relativePath` is a `.h` path relative to generated `recode/`.

**Result and behavior.** Uses the indexed type-use reverse lookup, checks candidate first parameters in bounded function-snapshot batches, and moves eligible declarations plus the selected structure into `relativePath` (or the historical `functions/structures/<namespace>/<Structure>.h` default), with the matching `.cpp` beside it when the destination has implementation members. The native frontend input displays a workspace-root-relative `recode/classes/<Structure>/<Structure>.h` path, requires the `recode/` prefix, and strips that prefix when invoking this RPC. Candidates without a current native source artifact are skipped and reported in `candidateFunctionCount`/`skippedFunctionCount`; the target header is preflighted before ownership changes, and both target layouts are committed with automatic ordering and namespace grouping even when an existing layout is reused. If no method definitions are assigned, the operation publishes only the structure header and removes any stale empty implementation layout instead of failing while materializing an empty `.cpp`. It synchronously republishes target and affected old files. Function type-use edges come from current signatures even when unrelated body-derived dependency extraction is partial; `indexCoverage` reports `complete`, `partial`, or `unknown` and does not treat incomplete coverage as proof that a structure has no methods. Expected work grows with the selected type's reverse-index candidates (at most 10,000), their function snapshots, unique first-parameter type descriptors, source artifacts, members of at most 256 affected file layouts, and bounded destination-path resolution. Candidate discovery uses the indexed type-use reverse lookup; function snapshots, type descriptors, member owners, and affected files use batched identity/owner lookups, so unrelated project entities are not scanned. Requests exceeding 10000 candidates, 256 affected files, 9000 eligible functions, 4096 path bytes, or 128 path components are rejected before ownership changes. The destination is weakly canonicalized before mutation to reject symlink paths that escape the generated `recode/` root. The `source.structure_methods.collect` span records bounded phase start/completion/failure events, revisions, coverage, and candidate counts. Failures add a required structured `source` log with the operation ID, stage, RPC code, type ID, and path-redacted diagnostic message.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `global/get`

Python call: `client.rpc.global_.get(...)`.

**Parameters.** `{ globalId }`.

**Result and behavior.** Returns the selected global's editable name, effective type ID, and assigned generated header path using exact symbol and member-owner lookups. Cost is independent of unrelated project entities.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/map`

Python call: `client.rpc.source.map(...)`.

**Parameters.** `SourceMapRequest`: `documentPath`; optional `includeHighPcodeSourceNodes` boolean; optional indexed `generatedFileRelativePath` to resolve one selected type header; optional `functionId` to resolve one selected function outside the bounded workspace page; optional `globalId` to resolve one selected declaration in `globals/default.h`; with `globalId`, optional `globalLine` (zero-based) and `globalDeclarationText` (one bounded line) let an open editor supply the selected declaration without scanning preceding globals.

**Result and behavior.** `SourceMapDocument`: source entity ranges, semantic instruction mappings, and (for generated function sources) separate debugger-only instruction coverage mappings. Semantic mappings include direct Clang provenance and SSA data-flow predecessors; coverage mappings associate otherwise-unmapped instructions with a nearby source statement, or a function declaration when no statement markup exists, and are not source-breakpoint candidates. When requested for a generated function `.cpp`, `highPcodeSourceNodes` maps native markup ranges to primary and statement-level P-Code operation IDs, SSA value IDs, and the markup tree parent. The VS Code C editor uses these ranges to resolve a selection before requesting an isolated High P-Code subgraph. Global Search defers source mapping until a result is opened and supplies its indexed header path so the backend resolves only that file through SQLite instead of copying the complete source-file catalog; a missing selected file is materialized from its generic membership record. Listing navigation supplies `functionId` so address reveal can map a function even when the large-project tree omits its full inventory. For a singular `functionId` in a grouped generated `.h`, the map also returns namespace-token ranges for that selected function's emitted namespace wrappers; this bounded lookup uses the selected function and exact generated header rather than enumerating project functions. Global Search supplies `globalId` so the backend returns one exact declaration range from the stable marker in `globals/default.h` rather than mapping every global. Interactive global navigation also supplies its current line and declaration text, so map work does not depend on the number of preceding globals. A selected global type entry preserves the complete wrapper `typeId` and may carry `definitionTypeId` and its SQLite-indexed `definitionTypePath` for direct F12 navigation. Editable type-use ranges include every contiguous emitted namespace component and the type name, so F2 at any part of a qualified spelling such as `engine::entities::Ped_` resolves the same canonical type identity. Function local declaration names, leading type/pointer tokens, and trailing array or pointer-to-array declarator suffixes map to the same stable local ID; all declared type ranges use `editTarget: type`, so F2 and Change Type work on every array dimension while the name remains an ordinary rename target. Function and parameter comment lines use `editTarget: comment` and carry the current comment value. Type headers also map comment text for each data type, field, enum member, and function-signature parameter as a separate comment range; empty comments display `No comment` but resolve to an empty string. Structure-field comments remain visible in byte-overlay layouts. Generated structure bit-field width literals use `editTarget: bit-size` and carry their current `bitSize`. Forward-declared struct/union/enum identifiers map to the owning stable type ID, and emitted function calling-convention tokens use `editTarget: calling-convention`. `globals/default.h` maps both the global name (`editTarget: name`) and declared type (`editTarget: type`) to the stable global ID. For a selected generated file, only its bounded member dependency closure is mapped; work grows with its emitted source bytes and mapped tokens and is capped by source and entry budgets. Each enum member contributes distinct exact name and signed-decimal value ranges.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/resolveAddress`

Python call: `client.rpc.source.resolve_address(...)`.

**Parameters.** `{ address }`: preferred-image instruction VA.

**Result and behavior.** `SourceAddressResolution` or `null`: generated document path, function ID, address, and zero-based C++ source range/line. Exact semantic mappings are preferred; debugger-only coverage is used when no semantic mapping exists.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/resolveSymbol`

Python call: `client.rpc.source.resolve_symbol(...)`.

**Parameters.** `ResolveSymbolRequest`: `documentPath`, zero-based `line`, zero-based `character`; optional `globalId` and one-line `globalDeclarationText` let the open editor identify a global without a full-header scan. Optional `functionId` selects one function inside a shared generated C++ file; it uses one function-identity lookup and one reverse generated-file owner lookup, avoiding a project-wide function-path scan.

**Result and behavior.**

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/renameSymbol`

Python call: `client.rpc.source.rename_symbol(...)`.

**Parameters.** `RenameSymbolRequest`: `symbolId`, `newName`; type-member edits also supply `ownerTypeId` from `source/resolveSymbol`.

**Result and behavior.** `MutationResponse`: entity ID, changed/removed/invalidated files, new source version, and optional `publicationPending`. Function/type/global identities use direct indexed lookup. A field, enum value, or signature parameter is resolved only inside its supplied owner descriptor; the request does not enumerate the project type catalog. Type-member renames enqueue the exact owner header for durable regeneration and return before rendering it; global renames enqueue their exact generated header as well. The source-change notification follows publication. Cost is O(log N + selected owner members) plus one bounded mutation and one queued file seed.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/renameNamespace`

Python call: `client.rpc.source.rename_namespace(...)`.

**Parameters.** `RenameNamespaceRequest`: stable `namespaceId`, `newName`, and selected generated `.h` `documentPath`; optional `functionId` identifies a declaration in a grouped header.

**Result and behavior.** `MutationResponse`: namespace ID as `entityId`; persists one `NamespaceRenamed` event and queues bounded source refresh for dependent IDs and the selected header. Descendant IDs retain identity as their paths change. The old path is reusable by a distinct namespace ID. Header validation uses the indexed generic generated-file owner and maps only the bounded selected header.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/setSymbolType`

Python call: `client.rpc.source.set_symbol_type(...)`.

**Parameters.** `SetSymbolTypeRequest`: `symbolId`, `typeId`; `ownerTypeId` is required for type fields, signature members, parameters, typedefs, and returns; `targetKind` may be `field`, `parameter`, `local`, `return-type`, `typedef`, or `global`.

**Result and behavior.** `MutationResponse`. For `targetKind: global`, `symbolId` is the stable global ID; the selected type is applied to its declaration in `globals/default.h` and the header is invalidated. For a mapped single-storage `targetKind: local`, `symbolId` is a function-scoped local ID derived from storage and first use; the selected variable facts are committed, then the owning function's source is regenerated and published by the durable task queue. The RPC returns invalidation paths without waiting for decompilation or file publication. Mapped locals in `unique` space are supported when their stable mapped identity includes a first-use address. Dynamic-only and split-storage local type assignments are rejected because their storage cannot be represented by the native variable provider. Global and local source presentation overlays are process-local. Use `source/resolveSymbol` to get the exact editable entity ID and owner.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/setEnumValue`

Python call: `client.rpc.source.set_enum_value(...)`.

**Parameters.** `SetEnumValueRequest`: `symbolId`, signed 64-bit enum `value` encoded as a decimal string, and `ownerTypeId` from `source/resolveSymbol`.

**Result and behavior.** `MutationResponse`. Loads and validates only the selected enum descriptor, commits its mutation, and queues its exact owner header. Work is O(log N + selected enum members); publication does not block the RPC.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/setBitFieldSize`

Python call: `client.rpc.source.set_bit_field_size(...)`.

**Parameters.** `SetBitFieldSizeRequest`: `symbolId`, positive integer `bitSize`, and `ownerTypeId` from `source/resolveSymbol`.

**Result and behavior.** `MutationResponse`. Loads only the selected structure, rejecting ordinary fields, widths that exceed the field's integer storage, and invalid overlapping layouts; commits the descriptor and queues its exact owner header. Work is O(log N + selected structure fields); publication does not block the RPC.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/setComment`

Python call: `client.rpc.source.set_comment(...)`.

**Parameters.** `SetSymbolCommentRequest`: `symbolId`, `comment`; optional `ownerTypeId`.

**Result and behavior.** `MutationResponse`. Updates data-type, address-backed global-symbol, ordinary function, or function-parameter comments using their stable entity/source-map IDs. Global-symbol edits resolve one symbol through the indexed identity lookup and append one symbol-state event; they do not scan the symbol catalog or rebuild generated source. An empty comment clears the comment.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/refreshEntity`

Python call: `client.rpc.source.refresh_entity(...)`.

**Parameters.** `RefreshEntityRequest`: `entityId`; optional `ensureOnly`.

**Result and behavior.** `MutationResponse` immediately after queueing an analyzed function through the `source_refresh(scope=impact)` coordinator. With `ensureOnly: true`, an existing generated `.cpp` and `.h` pair is preserved and no task is requeued; if either file is missing, the selected function is refreshed at interactive priority. The response invalidates the function's current owner paths; it does not wait for decompilation or file regeneration. Other entity kinds retain the existing source-refresh behavior.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `types/get`

Python call: `client.rpc.types.get(...)`.

**Parameters.** `{ offset?, limit? }`; `offset` defaults to `0`, `limit` defaults to `64` and must be from `1` through `64`. Or pass `typeIds` with at most 128 IDs, without paging fields.

**Result and behavior.** One stable-ID-ordered `TypeSummary[]` page, or summaries for the exact existing IDs in request order. Continue at `offset + returnedCount` while a full page is returned. Both modes use the indexed type projection and one batched timestamp set; use `type/get` for one full descriptor. Page work is O(log N + P + F), with P at most 64; selected-ID work is proportional to at most 128 requested IDs plus their summary fields.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `types/reports/generate`

Python call: `client.rpc.types.reports_generate(...)`.

**Parameters.** `{ offset?, limit? }`; `offset` defaults to `0`, `limit` defaults to `64`, and `limit` must be from `1` through `64`.

**Result and behavior.** `{ offset, limit, totalTypeCount, generatedTypeCount, nextOffset, hasMore, reports }`; `totalTypeCount` and offsets count all current type descriptors, while each bounded page's `reports` omit pointer and array wrappers. `generatedTypeCount` counts reportable descriptors in that page and equals `reports.length`. Each report contains an RPC type identity, display name, kind, lowercase filename derived from the display name, and Markdown rendered through the generated-source type renderer. Markdown omits revision and the `Referenced types` section; type uses show names without IDs, and the final `Generated C++` section uses the same C++ type-header logic as source artifacts. Multiple descriptors may resolve to one filename after sanitization; consumers that write files should combine their Markdown into that shared file. Pages are ordered by stable type ID and use indexed project-model enumeration plus batched indexed lookups for referenced type names. Expected work is proportional to the requested type page and its referenced type names; advance with `nextOffset` while `hasMore` is true.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `type/get`

Python call: `client.rpc.type.get(...)`.

**Parameters.** `TypeGetRequest`: `typeId`; optional `revision`.

**Result and behavior.** Full `TypeDetail` at the requested/current revision, including its generic `sourceFile` location when assigned. The selected type and file owner use indexed identity lookups; the request does not enumerate source files. The last-modified timestamp uses one aggregate-kind-qualified indexed lookup (`event_history_target_recent`) for the selected type, so work does not scan unrelated project history.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `type/create`

Python call: `client.rpc.type.create(...)`.

**Parameters.** `TypeCreateRequest`: required `name`, `kind`; optional `typeId`, `namespaceName`, `path`, `category`, `size`, `alignment`, `signed`, `elementTypeId`, `elementCount`, `targetTypeId`, `fields`, `enumValues`, `functionSignature`, `declaration`, `comment`, and archive/UID/priority metadata. Each field may include `bitOffset` and `bitSize`; `bitSize: 0` describes an ordinary member, while a positive `bitSize` creates a structure bit-field whose offset is measured from the least-significant bit of its storage. Bit-fields must use integer, boolean, enum, or integer-typedef types and may share storage when their bit ranges do not overlap.

**Result and behavior.** `TypeMutationResponse`: source changes, entity ID, revision, optional resulting `type`, generic `sourceFile`, and `impact`. Create the type first, then assign its declaration to any managed file with `source/entity/location/set`. File publication and indexed dependent refresh use the same file membership model as functions and globals.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `type/update`

Python call: `client.rpc.type.update(...)`.

**Parameters.** `TypeUpdateRequest`: required `typeId`; optional `expectedRevision` and editable type fields from `TypeCreateRequest`, including field bit ranges.

**Result and behavior.** `TypeMutationResponse`. `expectedRevision` enables optimistic concurrency. Physical file ownership is managed independently through `source/entity/location/set`. Updating an assigned type queues its exact declaration header and returns before materialization; the worker sends the source-change notification after publication. The write cost is the selected descriptor plus bounded dependency invalidation and one file seed, independent of unrelated project types or files.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `type/delete`

Python call: `client.rpc.type.delete(...)`.

**Parameters.** `TypeDeleteRequest`: `typeId`; optional `expectedRevision`, `dependencyPolicy` (`reject` or `replace-with-undefined`).

**Result and behavior.** `TypeMutationResponse`; type dependents are checked with one reverse-index page instead of enumerating the full type catalog. The type's current declaration membership is removed from its owning file, and affected function work is queued.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `type/impact`

Python call: `client.rpc.type.impact(...)`.

**Parameters.** `TypeImpactRequest`: `typeId`; optional `expectedRevision`, proposed `change: TypeUpdateRequest`, `limit` (default 200, maximum 1,000), `typeCursor`, and `functionCursor`.

**Result and behavior.**

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `search/global`

Python call: `client.rpc.search.global_(...)`.

**Parameters.** `SearchRequest`: `query`, `filter` (`all`, `functions`, `globals`, `types`, `fields`, `strings`, `bookmarks`, `breakpoints`, `namespaces`), `requestId`; optional category filter, page category, keyset `cursor: { lastModified, id }`, and `limit`.

**Result and behavior.** `SearchResponse`: echoed request ID, bounded result page, completion flag, total count, and category counts. Current functions, imports/exports, durable data symbols, types, fields, namespaces, and string-valued data objects use indexed SQLite search paths and hydrate only selected rows. Function, global, and type names contain their current namespace when present. Entity names and qualified namespace paths use ASCII case-insensitive matching; qualified paths resolve through the current namespace catalog so renames are reflected immediately. Namespace queries use a case-insensitive full-path prefix or final-component prefix, page by stable namespace identity, and read current paths so renames are reflected immediately. Selecting a namespace result scopes the next Global Search query beneath that namespace. Native-function details include the entry address. Function and global rows include a comment only when one is stored. Exact symbol/type/namespace totals read indexed projection tables; current-event joins and generated-file-path lookups are limited to result-page rows. Empty type/field queries read exact totals from the fixed-size `data_type_search_category_counts` summary (at most 16 categories) and fetch each selected category through the `data_type_search_page_by_recent` index with a per-category SQL limit; work is O(C log N + CВ·L log(CВ·L)) for C в‰¤ 16 categories and requested limit L, with O(CВ·L) bounded candidates and no full-document scan. Type and field rows in this sidecar are maintained with their canonical events; migration rebuilds exact counts and the ordering index once after bulk import. Empty-query global pages skip the process-local generated-global overlay; nonempty global text searches may merge matching declarations from the budgeted generated-global cache, resolving event timestamps and comments in batches of at most 500 identities. The cache keeps at most 4 million trigram postings and 32 MiB of auxiliary index within a 64 MiB shared resident-cache category; queries shorter than three bytes scan at most 50,000 cached declarations, and longer queries select at most 50,000 trigram candidates. If an index or candidate bound prevents a complete overlay search, the response completion flag is false while the canonical SQLite result counts and pages remain exact. String search uses the external-content trigram index on typed-data display/value columns and returns at most one bounded page. Page size is bounded by the backend (maximum 30 per result group). Each result includes its ID/kind/name/detail and a type-appropriate navigation target. Global-variable results also include an address-backed `dependencyEntityId` for reverse-index lookup; their ordinary `id` remains the search/navigation identity. Type and field source targets carry the stable entity ID and indexed file path; the extension fetches the exact line mapping only after the user opens that result.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `search/delete`

Python call: `client.rpc.search.delete(...)`.

**Parameters.** `SearchDeleteRequest`: `id`, concrete `kind` (not `all`).

**Result and behavior.** `{ deletedId }`; immutable/native entities may reject deletion.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `function/dependencies`

Python call: `client.rpc.function.dependencies(...)`.

**Parameters.** `{ functionId }`

**Result and behavior.** `FunctionId[]` for direct function dependencies.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `function/dependents`

Python call: `client.rpc.function.dependents(...)`.

**Parameters.** `{ entityKind, entityId?

**Result and behavior.** entityName?, facet?, afterFunctionId?, limit? }`; provide exactly one of `entityId` or `entityName`. `entityName` accepts an exact current namespace path for `namespaceId`, or an exact case-sensitive current entity name, optionally namespace-qualified with `::`, for `function`, `globalSymbol`, and `dataType`. Unqualified names are accepted only when unique across namespaces; ambiguous names return `-32602` and require a current namespace-qualified name or stable ID. The backend resolves names through the pinned project query and returns the canonical stable identity in `entityId`. Other entity categories require `entityId`. `limit` defaults to 100 and is bounded to 500. | `{ entityKind, entityId, functions, functionDetails, nextCursor, coverage, indexedRevision, complete }`. `functions` remains a bounded page of stable IDs. `functionDetails` is an optional map keyed by those IDs, with each entry containing `name` and optional `namespaceName`; clients can fall back to the ID when metadata is unavailable. The reverse-index page query is bounded by `limit`; display metadata is fetched only for returned IDs through the indexed function-identity query, in batches of at most 64 IDs (at most 8 batches for the 500-row maximum). Name resolution uses exact indexed namespace/type/function/symbol lookups and costs in proportion to same-name candidates, not unrelated project entities. Cost of the dependency page grows with the requested page, not with unrelated project functions. A `namespaceId` lookup accepts its stable identity or exact current path and covers qualified function identities, direct and nested function-type signatures, return/parameter/local/global types, resolved globals and callees; descendant namespaces are indexed by their own IDs. An address-backed `globalSymbol` lookup also includes unresolved memory-reference edges at the same address. Global Search results include `dependencyEntityId` when their search identity differs from the reverse-index identity; pass that value to this method for global-variable results. `coverage` is `complete`, `partial`, or `unknown`. Clients must treat `complete: false` as potentially incomplete and not infer that an empty page proves there are no users.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `source/dependents`

Python call: `client.rpc.source.dependents(...)`.

**Parameters.** `{ entityKind, entityId?

**Result and behavior.** entityName?, facet?, afterSourceFile?, limit? }`; provide exactly one of `entityId` or `entityName` for semantic entities, using the same name-resolution rules as `function/dependents`. `includeFile` requires `entityId` with an exact project-relative source path. `afterSourceFile` is `{ fileId }` from the preceding response; `limit` defaults to 100 and is bounded to 500. | `{ entityKind, entityId, sourceFiles, nextCursor, pendingSourceFiles, incompleteSourceFiles }`. For semantic entities, `entityId` is the canonical stable dependency identity resolved by the backend. Each source file contains its generic file record identity and current project-relative path. Semantic lookups query the source-file entity reverse index; `includeFile` resolves generic file IDs at the path through `source_file_state_path_lookup` and queries direct include edges in one bounded set-oriented lookup. The file page then uses one set-oriented snapshot query for at most 500 returned identities, with no per-file RPC or query. Cost grows with the requested page and path-owner count, not with unrelated project files. `pendingSourceFiles` and `incompleteSourceFiles` summarize publication state so the UI can show that indexed source coverage is still settling.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programAnalysis/build`

Python call: `client.rpc.program_analysis.build(...)`.

**Parameters.** `{ products? }`; `products` is a nonempty unique subset of `global_dfg` and `program_semantic_model`, omitted to request Global DFG only. Requesting PSM automatically includes its DFG prerequisite.

**Result and behavior.** Admits or coalesces the durable program-analysis task and returns `{ taskId, coalesced, newRun, products }` with the effective product set. Building and publication run asynchronously; use `programAnalysis/status` and task queue controls for progress and lifecycle.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programAnalysis/status`

Python call: `client.rpc.program_analysis.status(...)`.

**Parameters.** `{}`

**Result and behavior.** O(1) active DFG/PSM generation summaries, bundle identity, current/stale freshness and the durable build attempt (`state`, `taskId`, phase, progress, pause state and last error). It does not enumerate functions or hydrate graph/model contents.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programAnalysis/dfg/functions`

Python call: `client.rpc.program_analysis.dfg_functions(...)`.

**Parameters.** `{ generationId, afterFunctionKey?, pageSize?, readerPin? }`; page size defaults to 64 and is bounded to 128.

**Result and behavior.** A keyset page of generation membership rows with built/external/unavailable state and graph/body revisions. `nextFunctionKey` is exclusive for the next request.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programAnalysis/dfg/functionForId`

Python call: `client.rpc.program_analysis.dfg_function_for_id(...)`.

**Parameters.** `{ generationId, functionId }`

**Result and behavior.** Exact project function metadata and its stable membership key in the active fresh generation. The function identity lookup and generation membership are indexed point reads; no membership scan is performed.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programAnalysis/dfg/functionSummary`

Python call: `client.rpc.program_analysis.dfg_function_summary(...)`.

**Parameters.** `{ generationId, functionKey }`

**Result and behavior.** Exact graph identity/revision and bounded renderer counts/completeness flags. The generation must be the active fresh generation.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programAnalysis/dfg/functionPage`

Python call: `client.rpc.program_analysis.dfg_function_page(...)`.

**Parameters.** `{ generationId, functionKey, section, offset?, pageSize?, readerPin? }`; page size defaults to 64 and is bounded to 128. Sections are `blocks`, `cfgEdges`, `operations`, `values`, `memoryAccesses`, and `callBoundaries`.

**Result and behavior.** A stable-offset page of one immutable local graph section with total count, graph revision, and `nextOffset` when more rows remain, capped to 1 MiB serialized JSON. Each row retains local IDs and explicit adjacency/operand references; storage ranges and addresses use structured values. The runtime verifies the active generation, source revision, and function membership, then reads the overlapping 64-row ObjectStore page objects through the SQLite section directory; it does not lease or restore the whole graph body for this endpoint. Stored objects are capped at 8 MiB and their checksum/integrity is verified by ObjectStore. A generation built before durable section pages were introduced must be rebuilt if its page directory is absent; the endpoint does not fall back to whole-body serialization. Invalid section paging arguments return `-32602`; stale generation, missing page, and corrupt object errors remain server-side product errors.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programAnalysis/dfg/valueFlowPage`

Python call: `client.rpc.program_analysis.dfg_value_flow_page(...)`.

**Parameters.** `{ generationId, functionKey, valueId, direction?, ranges?, limit?, workItems? }` to start, or `{ generationId, functionKey, cursor, direction?, limit?, workItems? }` to continue. Direction is `forward` or `backward`; limits are capped at 256 returned rows, 512 expanded work items, and 1 MiB serialized JSON per request.

**Result and behavior.** One page of canonical nodes, transparent source-to-destination value-flow transitions, half-open bit-range mappings, operation witnesses, guards, call chains and structured frontiers. `nextCursor` is process-local service state wrapped with generation/root identity and a durable reader pin for its exact published DFG/PSM bundle; pass it back unchanged. The pin lease lasts five minutes and is renewed on each continuation. Exact copies, computed influence and unresolved relations remain separately labeled. Traversal is delegated to the existing Global DFG `value_flow_page` implementation. On a new cursorless request, runtime uses the generation-local indexed entry-address catalog and the pinned bundle's PSM dispatch index to restore direct and resolved indirect callees up to 128 graphs, 256 unique target-entry lookups, 4096 call boundaries, and depth 8 before pinning the traversal snapshot; cursor continuations do not repeat this expansion. If one of those bounds is reached, runtime passes a `call_target_expansion_limit` query-preparation reason into Global DFG; every cursor page is marked incomplete and carries a structured frontier for that omitted call-graph coverage. A process restart or bounded-cache eviction expires the process-local cursor; its durable reader pin is released explicitly, on terminal continuation, or after its lease expires.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programAnalysis/dfg/valueFlowReleaseCursor`

Python call: `client.rpc.program_analysis.dfg_value_flow_release_cursor(...)`.

**Parameters.** `{ cursor }`, using the exact cursor returned by `valueFlowPage`.

**Result and behavior.** Idempotently discards the cursor's retained service-local worklist/result buffer and releases the durable reader pin for the exact bundle. The response reports `releasedOrAlreadyExpired`; process restart and bounded-cache eviction still expire continuations, while an abandoned pin becomes reclaimable after its five-minute lease. This endpoint does not change persisted analysis products.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/functionGroups`

Python call: `client.rpc.program_semantics.function_groups(...)`.

**Parameters.** `{ psmGenerationId, functionKey, afterGroupId?, limit?, readerPin? }`; limit defaults to 64 and is bounded to 128.

**Result and behavior.** A keyset page of semantic object-group summaries contributed by one function. Reads the normalized SQLite PSM index under the immutable generation key; it does not deserialize the whole snapshot. Group rows include root/field counts, related groups, incompleteness, stack ambiguity, layout shape, and abstract region.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/nodeViews`

Python call: `client.rpc.program_semantics.node_views(...)`.

**Parameters.** `{ psmGenerationId, functionKey, nodeKind, localId, afterGroupId?, limit?, readerPin? }`; `nodeKind` is `value`, `operation`, `global_memory`, or `implicit_entry_port`; `localId` is either a nonnegative JavaScript-safe integer or a canonical decimal uint64 string, required for IDs above `2^53-1`; `afterGroupId` is an exclusive unsigned-32-bit keyset cursor; `limit` defaults to 64 and is bounded to 128.

**Result and behavior.** Finds semantic object groups where this exact full-width local DFG identity is a group root or a directly observed field operation/content endpoint. The response echoes `localId` as a JSON number when exact in JavaScript and otherwise as its canonical decimal string. The normalized posting table stores the exact uint64 identity as decimal text in `(psmGenerationId,functionKey,nodeKind,localId,groupId)`; equality lookup remains a composite primary-key seek and group continuation is keyset bounded. Other response and publication semantics are unchanged: the endpoint does not deserialize the PSM snapshot, and a generation without sealed node-view postings returns rebuild-required.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/group`

Python call: `client.rpc.program_semantics.group(...)`.

**Parameters.** `{ psmGenerationId, groupId, afterFunctionKey?, limit?, readerPin? }`; limit defaults to 32 and is bounded to 32.

**Result and behavior.** One persisted group summary plus a keyset page of contributing function identities and per-function root counts. The header is read by `(generation, group)` primary key; contributors use the covering `(generation, group, function)` index. It does not deserialize the PSM snapshot or enumerate unrelated groups/functions. A 32-row cap keeps the response under 1 MiB even when function keys approach their maximum stored size.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/context`

Python call: `client.rpc.program_semantics.context(...)`.

**Parameters.** `{ psmGenerationId, contextId }`.

**Result and behavior.** One deduplicated context record containing caller alternatives, conjunctive context references, stable operand anchors, typed branch predicates, bit widths/masks, and route-specific AND/OR guards. The lookup uses `(generation, context)` primary key and is available only after both the context projection and PSM query index are sealed. Contexts are projected once from the model during publication; the request never loads the PSM snapshot. The response is capped at 1 MiB.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/frontiers`

Python call: `client.rpc.program_semantics.frontiers(...)`.

**Parameters.** `{ psmGenerationId, functionKey?, groupId?, reason?, afterFrontierIndex?, limit?, readerPin? }`; choose at most one selector.

**Result and behavior.** Keyset page of unresolved PSM prerequisites with reason, explanation, stable occurrence anchor, optional object group/context and exact bit interval. Uses the generation primary key or one of the `(generation,function,frontier)`, `(generation,group,frontier)`, `(generation,reason,frontier)` indexes; `limit` is 1–128 and the response is capped at 1 MiB. The query reads only the selected PSM generation and returns the continuation index when more matching rows remain.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/groupFields`

Python call: `client.rpc.program_semantics.group_fields(...)`.

**Parameters.** `{ psmGenerationId, groupId, afterFieldIndex?, limit?, readerPin? }`; limit defaults to 64 and is bounded to 128.

**Result and behavior.** A keyset page of byte/bit field observations for one semantic object group, including packed-bit source/destination mappings, array stride terms, guards, evidence strength, context ID, and stable Global DFG operation/content anchors. Responses are capped at 1 MiB.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/fieldEvidence`

Python call: `client.rpc.program_semantics.field_evidence(...)`.

**Parameters.** `{ psmGenerationId, anchorKind, stableAnchor, cursor?, limit?, readerPin? }`; `anchorKind` is `operation` or `content`; `cursor` is `{ groupId, fieldIndex }`; limit defaults to 64 and is bounded to 128.

**Result and behavior.** Reverse lookup from one stable Low P-code operation or value anchor to every matching field observation, without requiring a group ID. Results are ordered by `(groupId, fieldIndex)` and use a dedicated generation/anchor composite index for each anchor kind. The response preserves byte/bit ranges, guards, evidence strength, contexts, and both provenance anchors; `nextCursor` carries the composite continuation key. Responses are capped at 1 MiB.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/groupRelations`

Python call: `client.rpc.program_semantics.group_relations(...)`.

**Parameters.** `{ psmGenerationId, groupId, afterRelatedGroupId?, limit?, readerPin? }`; limit defaults to 64 and is bounded to 128.

**Result and behavior.** A keyset page of outgoing semantic object-group relation targets. The normalized SQLite index stores each directed edge once; callers can follow a target by requesting its own group page. Responses are capped at 1 MiB.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/relations`

Python call: `client.rpc.program_semantics.relations(...)`.

**Parameters.** `{ psmGenerationId, functionKey, nodeKind, localId, direction, relationKind?, afterCursor?, limit?, readerPin? }`; `localId` follows the exact safe-integer/decimal-uint64 rule used by `nodeViews`; direction is `incoming` or `outgoing`, relationKind is a supported semantic relation name, and limit defaults to 8 with a maximum of 16.

**Result and behavior.** Reads typed relations adjacent to one exact function-local DFG node. Rows retain full-width source/destination identities, stable anchors, exact bit ranges, boundary/context, certainty, guard, transformation and a proof-item count. SQLite stores endpoint local IDs as decimal text and seeks the composite `(generation,function,nodeKind,localId,relationKind,relationIndex)` source/destination indexes by exact equality. Large endpoint local IDs and proof occurrence local IDs cross JSON as canonical decimal strings; safe ones remain numbers. `afterCursor` carries `{ relationKind, relationIndex }`. Publication remains generation-pinned and sealed; responses are capped at 1 MiB.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/proofs`

Python call: `client.rpc.program_semantics.proofs(...)`.

**Parameters.** `{ psmGenerationId, relationIndex, afterProofIndex?, limit?, readerPin? }`; the proof cursor is the last returned zero-based `proofIndex`; `limit` defaults to 8 and is bounded to 16.

**Result and behavior.** Reads one keyset page of proof-DAG items for exactly one semantic relation, including support occurrences, rule/composition headers, provenance and premises. The query seeks by `(generation,relationIndex,proofIndex)` and never materializes neighboring relations. Proof items are stored separately from compact relation rows; each item is capped at 8 KiB and a response at 1 MiB. Missing relation identities return an empty page, while an unsealed generation is not readable.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/explain`

Python call: `client.rpc.program_semantics.explain(...)`.

**Parameters.** `{ psmGenerationId, relationIndex, afterProofIndex?, limit?, readerPin? }`; limit defaults to 8 and is bounded to 16.

**Result and behavior.** Reads one indexed relation claim and one keyset page of its proof DAG in a single catalog operation. Each proof item has an explicit parent reference to the relation or a relation-local support bundle, so clients can render the AND/OR structure without guessing links from item order. `nextCursor` continues the proof stream; this is a bounded single-relation explanation and does not recursively expand arbitrary related claims. The relation row uses `(generation,relationIndex)` and proof rows use `(generation,relationIndex,proofIndex)`; only the requested claim and at most 16 proof items are read. Large local IDs preserve the canonical decimal uint64 wire representation; responses are capped at 1 MiB. Missing relation identities return `relation: null` with an empty proof page; an unsealed generation is not readable.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/dispatch`

Python call: `client.rpc.program_semantics.dispatch(...)`.

**Parameters.** `{ psmGenerationId, functionKey, callsiteAnchor?

**Result and behavior.** afterCallsiteAnchor?, limit?, readerPin? }`; choose at most one selector; limit defaults to 32 and is bounded to 128. | Reads one function-scoped keyset page of CALLIND target facts with candidate functions/entries, image reads, relocation resolution, value-flow witnesses and explicit residual uncertainty. Address-space offsets preserve uint64 exactly: safe values are JSON numbers and larger offsets are decimal strings. The `(generation,function,callsite)` primary key supports exact lookup and continuation. Facts are projected during PSM publication, hidden until the generation seals, and returned without decoding the PSM snapshot; response cap is 1 MiB.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `programSemantics/tags`

Python call: `client.rpc.program_semantics.tags(...)`.

**Parameters.** `{ psmGenerationId, tag?, afterAssignmentIndex?, limit?, readerPin? }`; `tag` is an exact optional filter, `afterAssignmentIndex` is a safe integer or canonical uint64 decimal string, and `limit` defaults to 64 (maximum 128).

**Result and behavior.** Reads persisted semantic-tag assignments that belong to the immutable PSM snapshot, returning tag, semantic domain, context, and MUST/MAY/HYPOTHESIS/UNKNOWN strength. This is not a user-seeded `TagOverlay`: responses state `source: "psm_generation"` and `overlayId: null`. Rows are projected during PSM publication and read from `(generation, assignment)` or the `(generation, tag, assignment)` index after sealing. The keyset cursor is exact uint64 and the response cap is 1 MiB.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `taskQueue/status`

Python call: `client.rpc.task_queue.status(...)`.

**Parameters.** `{}`

**Result and behavior.** `{ queue, enabled, concurrencyLimit, activeWorkers, queueRevision, backfill, decompilationWork, projectDecompilationTask, counts }`. `backfill` reports the bounded function-indexing barrier; `decompilationWork` returns the indexed eligible and still-missing-current-artifact internal-function totals plus project/index revisions. `ready` is true only after complete current-revision enumeration and a coverage reconciliation whose eligible-function total matches the registry total. Artifact readiness is tracked separately from dependency-extraction coverage and is updated after native artifact publication; generated source readiness follows in the coordinator file phase. `projectDecompilationTask` describes the stable project-wide task and bounded progress when one exists. Backfill indexes functions but never queues decompilation. Counts include pending, running, retry-wait, completed, failed, cancelled, superseded, and paused rows. A task identity hashes its queue, handler kind, and canonical explicit `parameters`; mutable project inputs (fingerprint, revision, execution payload) are stored separately and create runs under the same task ID.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `taskQueue/startDecompileAll`

Python call: `client.rpc.task_queue.start_decompile_all(...)`.

**Parameters.** `{}`

**Result and behavior.** Starts or reuses the stable project-wide internal-function coordinator and returns `{ queue, taskId, coalesced, newRun }`. The coordinator selects indexed, body-backed internal functions with missing or stale artifacts, admits at most 2,000 children per page, and waits for the page before advancing. It is a durable task that can be paused, resumed, stopped, or restarted through `taskQueue/control`. It does not load the complete function set into RAM.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `taskQueue/control`

Python call: `client.rpc.task_queue.control(...)`.

**Parameters.** `{ taskId, action }`; `action` is `pause`, `resume`, `stop`, or `restart`.

**Result and behavior.** Updated stable-task lifecycle and progress. Restart creates a new execution run beneath the same task row. The `source_refresh` coordinator runs the required `decompile_function` phase first, then regenerates deduplicated physical files. A retry preserves failed file identities and reuses completed same-generation file tasks. Function failures produce a partial result and prevent stale dependent source from being published.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `taskQueue/runs`

Python call: `client.rpc.task_queue.runs(...)`.

**Parameters.** `{ taskId, limit? }`; limit defaults to 20 and is bounded to 50.

**Result and behavior.** `{ taskId, runs }`: bounded execution history with input fingerprint and project revision, status, attempt count, timestamps, operation ID, result, and bounded error. The queue retains at most the latest 20 run records per logical task.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `taskQueue/enqueueFunctions`

Python call: `client.rpc.task_queue.enqueue_functions(...)`.

**Parameters.** `{ functionIds: string[], forceNativeDecompilation?: boolean, republishGeneratedSource?: boolean }`; `functionIds` must be a non-empty array of at most 500 stable function identities, each a non-empty string up to 4,096 bytes. Duplicate IDs are collapsed. `forceNativeDecompilation` defaults to `false`; set it to `true` to recompute native artifacts even when current artifacts already exist. `republishGeneratedSource` defaults to `false`; set it to `true` to retry failed work and regenerate the selected functions' current physical files. The two flags cannot both be `true`.

**Result and behavior.** `{ queue, acceptedCount, skippedExternalCount, unknownFunctionCount }`; resolves the requested IDs in one bounded identity batch, skips external/imported functions, and admits one `source_refresh(scope=impact)` coordinator at interactive priority. The coordinator completes required artifact tasks before regenerating deduplicated owner files. Admission is proportional to the requested IDs, uses the indexed function-identity query and one bounded queue request, and does not enumerate unrelated project functions. This write publishes `rpc/writeCompleted`; source-change notification follows the resulting worker publications.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `taskQueue/list`

Python call: `client.rpc.task_queue.list(...)`.

**Parameters.** `{ afterTaskId?, limit?, status?, taskKind?, functionIdPrefix?, query? }`; `taskKind` may be `decompile_function`, `source_refresh`, or `regenerate_source_file`. `afterTaskId` defaults to 0 and `limit` defaults to 100, maximum 500. State, exact task-kind, identity-prefix, and literal task-name/metadata substring filters are applied in SQLite before descending keyset paging. The `(queue_name,task_id DESC)` index serves unfiltered queue history pages; the task-kind index serves pages constrained to one handler kind. Text search uses the durable FTS5 trigram index over persisted task names and metadata. Each request returns at most `limit` tasks and has one `nextCursor` keyset based on stable task IDs. The task-page query gets the newest logical run from `runtime_task_runs` through `runtime_tasks.current_run_id`; the join uses the run ID primary key and adds at most one indexed lookup per returned task. Task names are written when a logical task is first created and refreshed when an existing deduplicated task is requested again; changing the display name does not change the task identity. Legacy rows are not backfilled on open, so synthesized display titles become name-searchable when the task is next enqueued. `taskKind` is limited to 128 bytes and `query` to 256 UTF-8 bytes.

**Result and behavior.** `{ queue, tasks, nextCursor }`; each task includes stable ID, `taskName` (persisted, or synthesized for a legacy row), optional per-task `operationId` for opening telemetry scoped to that task (absent on legacy rows without task-level correlation), optional resource identity/display metadata, handler kind, lifecycle status, stage, worker lane while running, attempt count, requested revision, optional input fingerprint, timestamps, lease expiry, compact result key, and an optional bounded error. The additive `lastRunStatus`, `lastRunStartedAtMs`, and `lastRunCompletedAtMs` Unix-millisecond fields identify the newest logical run for displaying its duration. Handler payloads and source/graph contents are not returned.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `symbol/references`

Python call: `client.rpc.symbol.references(...)`.

**Parameters.** `SymbolReferencesRequest`: `symbolId`.

**Result and behavior.** `SourceLocationReference[]`, each containing document path, exact range, entity type/ID, name, and `isDeclaration`. Results are gathered from generated source maps. Exact function names, global names, owned type/field declarations, and earliest local/parameter tokens are marked as declarations; global declaration type tokens are excluded from variable references.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `traceRecorder/providers`

Python call: `client.rpc.trace_recorder.providers(...)`.

**Parameters.** Optional `{ providerConfiguration: Record<string, string> }`

**Result and behavior.** `{ provider }`: provider label, artifact extension, optional `diagnosticLogExtension`, health/diagnostic, and data-driven capabilities. The Windows provider accepts `executablePath`; an empty value uses the system `PATH`.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `traceRecorder/targets`

Python call: `client.rpc.trace_recorder.targets(...)`.

**Parameters.** `{}`

**Result and behavior.** `{ targets, defaultOutputDirectory }`: project executable candidates and the project's `recode/traces` destination when a workspace is open.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `traceRecorder/processes`

Python call: `client.rpc.trace_recorder.processes(...)`.

**Parameters.** `{}`

**Result and behavior.** `{ processes }`: attachable processes with positive PID, name, executable, architecture, and optional elevation state. Non-attachable PID-zero system entries are omitted.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `traceRecorder/validate`

Python call: `client.rpc.trace_recorder.validate(...)`.

**Parameters.** `{ request }`

**Result and behavior.** `{ valid, outputTrace }` or a domain error. Validates target/options/provider health, output directory, safe name, and collision policy without starting a process.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `traceRecorder/start`

Python call: `client.rpc.trace_recorder.start(...)`.

**Parameters.** `{ request }`

**Result and behavior.** `TraceRecordingSnapshot`: reserves a session and returns its initial lifecycle state. The request carries a launch/attach target, output directory/name/naming strategy, optional `keepDiagnosticLog` (defaults to false), full/rolling retention, optional duration and byte limits, child-process choice, module filters, and opaque provider configuration.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `traceRecorder/stop`

Python call: `client.rpc.trace_recorder.stop(...)`.

**Parameters.** `{ sessionId }`

**Result and behavior.** `TraceRecordingSnapshot`: requests provider stop for that session. It never terminates a target process.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `traceRecorder/status`

Python call: `client.rpc.trace_recorder.status(...)`.

**Parameters.** Optional `{ sessionId }`

**Result and behavior.** The named or current `TraceRecordingSnapshot`, including state, target, elapsed time, sampled file size, limits, completion reason, child traces, and bounded diagnostics.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `traceAnalysis/collect`

Python call: `client.rpc.trace_analysis.collect(...)`.

**Parameters.** `{ tracePath, granularity }`; `tracePath` is an absolute or project-relative finalized `.run` file under `<project>/recode/traces`; `granularity` is `function` or `bb`

**Result and behavior.** Queued task snapshot. Requires an analyzed PE project. The worker pages the function and executable-region catalog, resolves the recorded image base, scans the TTD trace, and writes compact `stats-<granularity>-<trace-stem>.json` beside the trace. The result uses the generic standalone set schema `{"v":1,"i":"<sha256>","r":[[rva,count],...]}`. Admission is O(1) after request validation; background work is O(F+B+E) for F function rows, B block leaders, and E executed instruction events, with bounded catalog pages and provider batches.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `traceAnalysis/executePlan`

Python call: `client.rpc.trace_analysis.execute_plan(...)`.

**Parameters.** `{ planPath }`; an absolute or plan-relative `.trace-ast.json` JSON plan path

**Result and behavior.** Queued task snapshot; a loaded project is not required. AST parsing, input path expansion, JSON set loading, Boolean evaluation, and output commit all run in `services/trace_analysis`. Output uses the plan's optional `out` value or defaults to `stats-result-<plan-stem>.json` beside the plan. Admission is O(1); background work is proportional to expanded input files and their address/count rows.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `traceAnalysis/task`

Python call: `client.rpc.trace_analysis.task(...)`.

**Parameters.** `{ taskId }`

**Result and behavior.** One task snapshot: `{ taskId, kind, state }` plus `outputPath` and `entryCount` on completion or `message` on failure/cancellation. Lookup is O(log 256), independent of project size.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `traceTestSnapshot/create`

Python call: `client.rpc.trace_test_snapshot.create(...)`.

**Parameters.** `{ tracePath, functionId, limit?, schemaFile? }` for one function, or `{ tracePath, functionIds: string[], limit? }` for a selected batch. The ID forms are mutually exclusive; the batch must be non-empty and contain unique IDs. `limit` is an optional per-target invocation bound. `schemaFile` is accepted only for one `functionId`, must be a direct-child `.json` filename under that function's `build/tests/snapshots/schemas` directory, and selects a parsed `recode.snapshot_recording_schema` version 1 document. Omit it to prepare full High-P-Code SSA and known-callee schemas, then record through Windows TTD. If a required target or direct-callee graph is not durable yet, the target returns a `failed` result with a queued-decompilation diagnostic and writes no snapshot; retry after the named function task completes. Identical generated schema content reuses the existing content-addressed file.

**Result and behavior.** Aggregate counts and one result per selected target, including status, scanned/created invocation counts, snapshot file paths, and bounded diagnostics. Snapshot files are written under `build/tests/snapshots`; linked schema artifacts live under `build/tests/snapshots/schemas` and are referenced by a relative `schemas/<filename>` path. A single selected function's snapshot directory is created by this method; batch capture only visits functions with an existing generated test project and always uses automatic High-Pcode schemas.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `traceTestSnapshot/createAll`

Python call: `client.rpc.trace_test_snapshot.create_all(...)`.

**Parameters.** `{ tracePath, limit? }`

**Result and behavior.** The same result shape for every function that already has a generated test project. Each target is prepared before TTD replay, and its High-Pcode graph supplies memory access paths, call sites, and return boundaries to the provider-independent recorder. A target that needs an unfinished direct-callee graph returns a `failed` result with a queued-decompilation diagnostic and writes no snapshot; retry after the named function task completes.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `runtimePatch/editFunction`

Python call: `client.rpc.runtime_patch.edit_function(...)`.

**Parameters.** `RuntimePatchEditFunctionRequest`: `functionId`; optional `implementation` (`replacement` or `hook-only`).

**Result and behavior.** `RuntimePatchEditFunctionResult`: `implementation-required`, `existing`, or `created` status; isolated editable `.cpp` and `.h` paths; and per-file created flags. This prepares a function-only pair for later SDK compilation; it does not build, load, or invoke the patch.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.

## `runtimePatch/createTests`

Python call: `client.rpc.runtime_patch.create_tests(...)`.

**Parameters.** `RuntimePatchCreateTestsRequest`: `functionId`.

**Result and behavior.** `RuntimePatchCreateTestsResult`: editable implementation source and test-adapter paths, plus `createdSource` and `createdAdapter` flags indicating whether each file was created or preserved.

See [`API.md` method details](../../API.md) for the authoritative runtime contract.
