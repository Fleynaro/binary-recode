# Decompiler Observability Expansion Proposal

## Task Statement

In a separate worktree, produce a highly detailed English Markdown report proposing a large number of distinct ways to improve observability throughout services/decompiler. Cover all decompiler aspects with structured logs, spans, and readable attributes wherever practical. Every warning or error surfaced in decompiled output (including comments such as “WARNING: Function flows out of bounds”) must also be represented in logs at warning or error severity and correlated with spans. Include proposals for understanding which rules and transformations were applied, and for measuring performance through spans. Ground each proposal in repository source references, explain its rationale, and assign an importance score out of 10. Use the prior analyzer observability implementation report as a reference point. This task is report-only: do not modify decompiler behavior or implementation code.

## Execution Timeline

- 2026-10-10 18:31:26 UTC — Started the task and inspected the repository’s paired-worktree instructions.
- 2026-10-10 18:31:26–18:31:31 UTC — Ran scripts/create_agent_worktree.bat decompiler-observability; the script created the backend and frontend worktrees successfully.
- 2026-10-10 18:31 UTC — Created this report in the new backend worktree before source investigation.
- 2026-10-10 18:31–18:35 UTC — Read the analyzer/PE implementation report, the decompiler observability design, and decompiler module documentation. Inventoried current telemetry call sites and traced diagnostic, request, provider, action, output, and performance boundaries.
- 2026-10-10 18:35–18:40 UTC — Wrote the proposal catalog, cross-cutting attribute guidance, priority order, and validation recommendations.
- 2026-10-10 18:40–18:43 UTC — Wrote the report in bounded chunks, audited links/anchors and whitespace, corrected references, and confirmed the report is the only untracked file.
- 2026-10-10 18:44 UTC — Recorded final duration and process reflection after the 187-link audit.

## Implementation Details

### Worktree and investigation scope

- The requested paired worktree group is decompiler-observability. The backend report is being written in that worktree only. No source implementation or behavior has been changed.
- The comparison reference is [the analyzer and PE loader observability implementation report](2026-10-09_13-26-53_analyzer-pe-observability-implementation.md). It demonstrates a useful broad pattern: instrument shared request/registry lifecycle, then decision-heavy algorithms and stage outcomes; aggregate hot loops; keep success summaries readable; and reserve bounded details for TRACE.
- The current decompiler design contract is documented in [OBSERVABILITY.md](../docs/OBSERVABILITY.md#L143). It already names desired decompiler phases including body decode, flow recovery, action pipeline, graph/AST/provenance, C output, markup, and bounded TRACE rule details. This report compares that target with actual source call sites and proposes concrete additions.
- Source inventory showed telemetry calls in only three decompiler implementation files: [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm), [decompiler_impl.cppm](../services/decompiler/src/decompiler_impl.cppm), and [interface_runtime.cppm](../services/decompiler/src/interface_runtime.cppm). Most native algorithm modules, including [jumptable.cppm](../services/decompiler/src/jumptable.cppm), [varmap.cppm](../services/decompiler/src/varmap.cppm), [type.cppm](../services/decompiler/src/type.cppm), [merge.cppm](../services/decompiler/src/merge.cppm), [blockaction.cppm](../services/decompiler/src/blockaction.cppm), and [override.cppm](../services/decompiler/src/override.cppm), have no direct telemetry calls.
- Current phase coverage is real and useful: the service has queued request, completion, failure/fallback, and output-count signals in [decompiler_service.cppm:537](../services/decompiler/decompiler_service.cppm#L537) and [decompiler_service.cppm:603](../services/decompiler/decompiler_service.cppm#L603). The native frontend records spans for body decode, flow recovery, raw p-code capture, signature normalization, the native action pipeline, graph/AST/provenance capture, C rendering, and markup rendering in [decompiler_impl.cppm:2902](../services/decompiler/src/decompiler_impl.cppm#L2902), [decompiler_impl.cppm:3034](../services/decompiler/src/decompiler_impl.cppm#L3034), [decompiler_impl.cppm:3368](../services/decompiler/src/decompiler_impl.cppm#L3368), and [decompiler_impl.cppm:3715](../services/decompiler/src/decompiler_impl.cppm#L3715)–[decompiler_impl.cppm:3798](../services/decompiler/src/decompiler_impl.cppm#L3798). Successful leaf-action and successful p-code rule details are captured at optional TRACE in [interface_runtime.cppm:20941](../services/decompiler/src/interface_runtime.cppm#L20941) and [interface_runtime.cppm:21354](../services/decompiler/src/interface_runtime.cppm#L21354).
- The clearest correctness gap is warning parity: [Funcdata::warning() and Funcdata::warningHeader()](../services/decompiler/src/interface_runtime.cppm#L13217) prefix visible warning text and add it to CommentDatabase, but do not emit structured logs or span events. [FlowInfo::handleOutOfBounds()](../services/decompiler/src/interface_runtime.cppm#L6248) is a concrete example: a per-address warning and a header warning can be placed into output while no corresponding WARN telemetry is emitted there.
- The runtime facade already supports typed event attributes and structured logs through [Span::event(name, attributes)](../runtime/telemetry.cppm#L224) and [telemetry::log](../runtime/telemetry.cppm#L1647). The logger checks the configured severity filter before emitting, and [telemetry::enabled()](../runtime/telemetry.cppm#L1735) applies the global/component minimum; strict warning parity therefore needs a WARN floor or a mandatory diagnostic path. Runtime operation count and duration metrics already exist in [runtime/telemetry.cppm:534](../runtime/telemetry.cppm#L534) and [runtime/telemetry.cppm:1380](../runtime/telemetry.cppm#L1380), so a decompiler stage histogram would extend existing metric support.
- Scores use a 10-point scale: 10 means required for warning/error correctness or essential end-to-end diagnosis; 9 means high-value for identifying material quality, fallback, or performance problems; 7–8 means meaningful algorithm transparency or useful secondary diagnostics; lower-priority items are still listed where they fill a specific visibility gap.

### Shared conventions recommended for all proposals

1. Keep a nested trace rooted at the decompiler request and the logical operation ID. Function-specific spans should inherit the request context, and each span should carry the same readable function identity. Existing [telemetry context snapshots and Span](../runtime/telemetry.cppm#L58) support correlated asynchronous work; the worker pool already measures submit and execute boundaries.
2. Prefer stable, readable values over native enum integers. Examples include processor/language name, endianness, pointer width in bytes, calling-convention name, action name, rule name, recovery result name, and diagnostic code name. Where an exact address is needed, include a space-aware form such as ram:0x401000 and a separate exact hexadecimal offset. Avoid converting an arbitrary uint64 address to signed int64 without an exact string companion.
3. Use common fields: recode.function.id, recode.function.address, recode.function.address_space, recode.function.address_offset_hex, recode.decompiler.stage, recode.decompiler.result, recode.decompiler.failure_stage, recode.decompiler.diagnostic.code, recode.decompiler.diagnostic.severity, recode.decompiler.diagnostic.origin, recode.decompiler.diagnostic.message, and recode.decompiler.diagnostic.address. Keep IDs and addresses as trace/log attributes, not metric dimensions.
4. Emit INFO only for one concise request completion summary; emit DEBUG for bounded stage and decision summaries; emit TRACE for optional successful transformation detail and bounded IR snapshots; emit WARN for every emitted decompiler warning; emit ERROR for a failed operation or unexpected exception. Warning/error visibility must not depend on TRACE or be silently removed by a decompiler verbosity override; enforce a diagnostic floor or provide a mandatory diagnostics path if the configured minimum would suppress WARN.
5. Never log binary bytes, full p-code, complete C output, or arbitrary provider payloads in ordinary records. Warning text itself must remain human-readable and bounded. Emit the exact user-visible warning text in the WARN record by default, bounded only by the telemetry facade’s message cap and accompanied by its truncation flag when needed. Do not make warning text TRACE-only or suppress it under a decompiler-level verbosity override; keep stable code/location fields even when a message must be clipped.
6. Avoid one span or log per instruction, varnode, rule attempt, or graph edge. Put aggregate counts and elapsed time on meaningful phase/action spans. Successful per-rule detail already uses bounded JSONL at TRACE. Warning and error diagnostics are a special correctness path and should retain one structured WARN/ERROR record and a typed span event for each diagnostic represented in output.

### Detailed proposal catalog

#### A. Make emitted diagnostics complete and searchable

##### O-01 — Mirror every output warning into a structured WARN log and span event — 10/10

- Insertion point: centralize at [Funcdata::warning() and Funcdata::warningHeader()](../services/decompiler/src/interface_runtime.cppm#L13217), where all native warning comments are prefixed and registered.
- Record the same readable warning text shown in output, plus stable code, warning scope (instruction or function header), phase, function identity, readable address, origin (flow, jumptable, type, variable map, action, or printer), and whether the warning comment was emitted. Add a typed decompiler.diagnostic event to the current phase span and increment root diagnostic counters.
- Argument: this is the one point that sees the warning before it is rendered into C. Instrumenting only the C formatter would require parsing comments after the fact and would lose source location and semantic origin. It also closes the most serious discrepancy in the current implementation.
- Keep the output comment text and deduplication semantics unchanged. If CommentDatabase deduplicates repeated comments, make the telemetry record identify the repeated occurrence or the unique rendered diagnostic explicitly so the log cannot falsely imply that multiple distinct comments exist. The normal telemetry facade applies severity filters, so the implementation must enforce a WARN floor for output diagnostics or use a mandatory diagnostic emit path when a component override is set to ERROR.

##### O-02 — Give out-of-bounds control flow a first-class warning record — 10/10

- Insertion point: [FlowInfo::handleOutOfBounds()](../services/decompiler/src/interface_runtime.cppm#L6248), immediately before the call to warning() and the branch that throws when out-of-bounds flow is configured as an error.
- Emit a WARN record/event with source and destination address-space names and hex offsets, flow relation, whether the edge is ignored, retained, or causes failure, and whether the user-visible header warning was added. Preserve the exact “Function flows out of bounds” warning text in the diagnostic.
- Argument: this warning changes the understood function boundary and can make a listing look complete while reachable control flow lies outside it. The phase result should distinguish recovered-with-warning from hard failure; a bare result=ok would conceal a material quality limitation.
- Also record the number of out-of-bounds edges on the flow-recovery and native spans, so callers can find affected functions without searching only log bodies.

##### O-03 — Report bad, unimplemented, and truncated instruction handling — 10/10

- Insertion point: [FlowInfo::processInstruction()](../services/decompiler/src/interface_runtime.cppm#L6118), around the UnimplError and BadDataError catches and instruction-limit truncation branches.
- Emit per-diagnostic WARN records for warnings placed into output and include readable instruction address, opcode/decode category where available, recovery action (skip, artificial halt, truncate, ignore, or throw), and configured limit. Add aggregate counts for unimplemented instructions, bad instruction data, instruction-limit hits, and maximum reached body address to the flow span.
- Argument: the engine deliberately converts several translation failures into warnings and synthetic halts. Without recording the recovery decision, downstream users cannot distinguish a fully decoded function from one that only produced C after flow truncation.
- Keep the per-instruction traversal free of routine logs; only exceptional diagnostics create records, while normal instruction totals remain aggregate attributes.

##### O-04 — Normalize every fatal and recoverable native error at its owning boundary — 10/10

- Insertion point: native phase catch points and the outer service catches in [Decompiler::decompile()](../services/decompiler/src/decompiler_impl.cppm#L2900) and [DecompilerService::decompile_now()](../services/decompiler/decompiler_service.cppm#L603).
- For each exception caught or converted into a fallback, record error severity, stable error code/category, exception class, stage, recoverability, selected recovery, and sanitized message. Map LowlevelError, DecoderError, BadDataError, RecovError, standard exceptions, provider errors, and unknown exceptions to readable names. Preserve exact domain diagnostic codes where a core::Error exists.
- Argument: current service telemetry distinguishes decoder/native/fallback stage at a high level, but inner functions can catch and continue, and different native exceptions can collapse into one final failure_stage. A common diagnostic envelope makes every failure queryable while avoiding redundant logs at every throw site.
- Emit one ERROR record at the boundary that owns a terminal failure, and one WARN record if a recoverable error is turned into a visible warning or degraded result. Add exception span events only in actual catch blocks.

##### O-05 — Trace switch and jump-table failures as output diagnostics — 9.5/10

- Insertion points: [Funcdata::stageJumpTable()](../services/decompiler/src/interface_runtime.cppm#L14737), [Funcdata::recoverJumpTable()](../services/decompiler/src/interface_runtime.cppm#L14881), and warning sites in [jumptable.cppm:1465](../services/decompiler/src/jumptable.cppm#L1465), [jumptable.cppm:1478](../services/decompiler/src/jumptable.cppm#L1478), and [jumptable.cppm:2224](../services/decompiler/src/jumptable.cppm#L2224).
- Represent recovery modes as readable results such as recovered, partial, manual_override, failed_normalization, failed_emulation, truncated_table, bad_case, dead_code, or thunk. For each emitted warning include the branch address, recovered case count, default-target presence, table length before/after sanity checking, and whether C output used switch syntax or an indirect branch.
- Argument: switch recovery has many intentional partial and failure returns, some of which still produce plausible-looking output. The existing warning path should report them at WARN, while the recovery span explains which algorithm stage failed.

##### O-06 — Capture type-system warnings and invalid type descriptions — 9/10

- Insertion points: [TypeFactory::insertWarning()](../services/decompiler/src/type.cppm#L4048), structure/union field decoding at [type.cppm:2126](../services/decompiler/src/type.cppm#L2126) and [type.cppm:2344](../services/decompiler/src/type.cppm#L2344), and provider type installation in [decompiler_impl.cppm:1981](../services/decompiler/src/decompiler_impl.cppm#L1981).
- Emit a WARN diagnostic whenever a type warning will be surfaced in output. For rejected type descriptions, emit ERROR if the decompilation fails; if the type is safely downgraded or omitted, emit WARN with type kind, bounded name, field count, reason category, and fallback type.
- Argument: type warnings can affect every expression rendered with a type and can make generated C misleading even when the native pass completes. A global warning cache otherwise makes the diagnostic’s first/last use difficult to identify.
- Add counters for types accepted, reused, downgraded, warning-bearing, and rejected.

##### O-07 — Instrument variable-map, symbol-map, and merge warnings — 9/10

- Insertion points: [ScopeLocal::restructure() and its warning sites](../services/decompiler/src/varmap.cppm#L1357), [varmap.cppm:1512](../services/decompiler/src/varmap.cppm#L1512), and forced-merge errors/warnings in [merge.cppm:254](../services/decompiler/src/merge.cppm#L254) and [merge.cppm:960](../services/decompiler/src/merge.cppm#L960).
- Record warning/error category, storage space and hex range, symbol/type identity when safe, local/parameter/global scope, merge strategy, and the resulting choice (kept, remapped, left unmapped, or rejected).
- Argument: variable identity, aliasing, and forced type decisions directly determine source readability. Current warning comments can be the only indication that an input symbol did not map to a recovered variable or that a merge was rejected.
- Keep names bounded and avoid storing arbitrary symbol names in metric labels.

##### O-08 — Make display-only printer warnings searchable too — 8.5/10

- Insertion points: action warning dispatch in [Action::issueWarning()](../services/decompiler/src/interface_runtime.cppm#L20533) and display-warning comments generated by [PrintC::docFunction()](../services/decompiler/src/interface_runtime.cppm#L28412), including the “type casts are not being printed” header comment near line 29019.
- Record these as WARN with diagnostic.scope=display and diagnostic.affects_output=true. Include the disabled/active output option, and whether the warning changes rendered syntax or only adds explanatory prose.
- Argument: a display warning can hide casts or other semantic information from the emitted source even though the analysis result is complete. Treating it as TRACE because it originated in printing would misstate user-visible impact.

##### O-09 — Reconcile diagnostics in the final result summary — 10/10

- Insertion point: after C and markup rendering in [Decompiler::decompile()](../services/decompiler/src/decompiler_impl.cppm#L3752)–[decompiler_impl.cppm:3831](../services/decompiler/src/decompiler_impl.cppm#L3831), and when the service materializes the native result at [decompiler_service.cppm:834](../services/decompiler/decompiler_service.cppm#L834).
- Add total warning/error counts, unique output-comment counts, counts by stable diagnostic code and scope, and a boolean indicating whether output contains warnings. Ensure every output warning has a correlated WARN record/event and every fatal error has an ERROR record/span status. Report any count mismatch as an internal telemetry consistency error.
- Argument: this creates a simple completeness check without returning full warning text through every API. It is especially useful for testing the mandatory output-to-log invariant and for dashboards.
- Keep full detail in structured diagnostic records; span attributes should be counts and bounded category summaries.

#### B. Make request inputs, provider behavior, and applied metadata transparent

##### O-10 — Expand the request span into a readable decompilation contract — 9.5/10

- Insertion point: [DecompilerService::decompile_now()](../services/decompiler/decompiler_service.cppm#L603), where immutable request, provider, architecture, and output choices are assembled.
- Add request mode (ordinary or candidate-body), text/control-flow/provenance/signature options, input body range count, body byte count, instruction-start count, override count, prototype/type/symbol/function/flow provider presence, and requested artifact types. Represent absent/unsupported options with an explicit reason rather than omitting the field.
- Argument: the current request span exposes the function ID/address and some output totals, but not why two decompilations of the same function took different paths or returned different artifact sets.

##### O-11 — Make architecture and address attributes readable and exact — 9/10

- Insertion points: architecture selection in [decompiler_service.cppm:681](../services/decompiler/decompiler_service.cppm#L681) and function identity setup in [decompiler_impl.cppm:2902](../services/decompiler/src/decompiler_impl.cppm#L2902).
- Record processor/language name, default code/data space names, endianness, pointer width, addressable unit width, compiler-spec identity, calling-convention name, and exact hexadecimal body endpoints. Add a canonical address formatter that pairs the readable address with exact offset hex.
- Argument: current function addresses are sometimes converted to signed int64; high-bit offsets can appear negative, and several current fields use decimal text. Readable exact architecture identity is essential for comparing decompilation quality and performance across targets.
- Keep absolute file paths and SLA installation paths out of telemetry; a stable filename or digest is enough.

##### O-12 — Measure native architecture/compiler setup separately — 9/10

- Insertion points: provider architecture construction at [Decompiler::State::State](../services/decompiler/src/decompiler_impl.cppm#L2768), architecture setup and build calls near [decompiler_impl.cppm:1882](../services/decompiler/src/decompiler_impl.cppm#L1882), and per-request native construction at [decompiler_service.cppm:681](../services/decompiler/decompiler_service.cppm#L681).
- Add decompiler.architecture.prepare and decompiler.architecture.initialize spans with result, elapsed time, language/compiler model, number of address spaces/registers, core types, action groups, and whether the default or provider-supplied architecture was selected.
- Argument: setup work currently contributes to the parent request time but is not separately attributable. If architecture state is built per function, this can dominate small-function workloads; if it is cached, the same span can expose cache hit and initialization amortization.

##### O-13 — Distinguish project p-code reuse from decoder fallback — 9.5/10

- Insertion point: [ContractPcodeProvider::decode()](../services/decompiler/decompiler_service.cppm#L83), which checks captured project instructions, then reads memory and invokes the shared decoder.
- Count project p-code hits, missing/empty p-code rows, memory reads, decoder fallbacks, successful decodes, and failures. Add provider.source values such as project_snapshot, shared_decoder, or candidate_evidence_rejected.
- Argument: the path silently changes from project evidence to live decoding. That changes latency and can explain differences between a stable analyzed snapshot and a newly decoded candidate.
- Aggregate counts on decode_bodies; do not add a span per instruction.

##### O-14 — Turn provider contract failures into addressable diagnostics — 9/10

- Insertion points: instruction validation and error logging in [decompiler_impl.cppm:2928](../services/decompiler/src/decompiler_impl.cppm#L2928), [decompiler_impl.cppm:2956](../services/decompiler/src/decompiler_impl.cppm#L2956), and [decompiler_impl.cppm:3040](../services/decompiler/src/decompiler_impl.cppm#L3040).
- For invalid ranges, addresses, opcodes, p-code arity, storage, duplicate bodies, and root conflicts, attach the offending readable address, opcode name, expected/actual arity or range, provider category, and stable error code. Preserve the existing guard that rejects malformed input before native emission.
- Argument: the current logs usefully identify several provider failures but are not yet a uniform error schema and do not expose all validated contract dimensions.

##### O-15 — Describe exact candidate-body evidence and gaps — 8.5/10

- Insertion points: candidate interval preparation in [decompiler_service.cppm:666](../services/decompiler/decompiler_service.cppm#L666) and body decoding in [decompiler_impl.cppm:2920](../services/decompiler/src/decompiler_impl.cppm#L2920).
- Record interval count, total bytes, instruction-start count, gap count, out-of-range request count, cross-interval decode rejection count, and whether the requested range was exact evidence or a legacy contiguous bound.
- Argument: the candidate adapter deliberately refuses to borrow instructions from neighboring bodies. A failure due to missing exact evidence should be distinguishable from a decoder bug or malformed p-code.

##### O-16 — Explain direct-callee discovery filters — 8.5/10

- Insertion point: [QueryFunctionProvider::functions()](../services/decompiler/decompiler_service.cppm#L150), where callees are collected and several safety filters skip candidates.
- Aggregate direct call targets seen, candidates found, duplicate targets, indirect calls/branches skipped, empty child bodies, root recursion skipped, conflicting instruction evidence skipped, and child bodies rejected for unsafe ranges.
- Argument: nested function bodies influence call/prototype analysis; silent filtering makes it difficult to explain why a callee stayed unresolved.
- Attach only bounded counts and a few opt-in TRACE samples of readable addresses.

##### O-17 — Summarize provider symbols, prototypes, types, and flow metadata — 8.5/10

- Insertion points: provider inventory and installation around [decompiler_impl.cppm:3104](../services/decompiler/src/decompiler_impl.cppm#L3104), [decompiler_impl.cppm:3153](../services/decompiler/src/decompiler_impl.cppm#L3153), [decompiler_impl.cppm:3326](../services/decompiler/src/decompiler_impl.cppm#L3326), and [decompiler_impl.cppm:3341](../services/decompiler/src/decompiler_impl.cppm#L3341).
- Emit one metadata-installation span with counts by symbol/type/prototype/flow category, accepted/reused/rejected/renamed totals, prototype source, external function count, and conflict category. Add DEBUG records for meaningful conflicts and successful remaps.
- Argument: current trace messages state that inventories and metadata were captured or installed, but the default trace does not tell whether an empty or partial provider was expected.

##### O-18 — Record override and user-supplied rule provenance — 9/10

- Insertion points: provider override materialization in [decompiler_impl.cppm:2735](../services/decompiler/src/decompiler_impl.cppm#L2735) and parsing/application code in [override.cppm:344](../services/decompiler/src/override.cppm#L344).
- For flow, destination, no-return, jump-table, call prototype, constant-format, and forced-variable-type overrides, expose origin (provider, project metadata, manual, or default), target address, accepted/rejected result, precedence winner, and which native action or pass consumed it.
- Argument: OTel should show not just which rule ran, but which caller-provided or inferred assumption selected it. This is needed to reproduce output that differs after a metadata change.
- Keep raw constant values and arbitrary source payloads out of ordinary logs; record type, width, hash/identity, and address.

##### O-19 — Attribute memory and volatile-range fallback behavior — 8/10

- Insertion points: [LegacyMemoryProvider::read() and volatile_ranges()](../services/decompiler/decompiler_service.cppm#L28), and native load-fill handling in [interface_runtime.cppm:17480](../services/decompiler/src/interface_runtime.cppm#L17480).
- Summarize requested read count/bytes, failures by category, volatile range count/bytes, failed constant propagation from unavailable memory, and resulting choice (retain load, mark writable, or substitute a constant).
- Argument: memory-backed constant folding and volatile ranges can change later rule behavior; today successful reads and some unavailable reads are quiet.
- No per-read span is needed: aggregate provider counters and a WARN only when a visible diagnostic is generated.

#### C. Make flow recovery, control transfer, and switch recovery explainable

##### O-20 — Add flow-recovery result and complexity summaries — 9/10

- Insertion points: [Funcdata::startProcessing()](../services/decompiler/src/interface_runtime.cppm#L13244), [Funcdata::followFlow()](../services/decompiler/src/interface_runtime.cppm#L16004), and the current flow span in [decompiler_impl.cppm:3368](../services/decompiler/src/decompiler_impl.cppm#L3368).
- Add visited instruction count, p-code operation count, basic block count, edge count, branch/call/return totals, loop/cycle count, visited address span, and counts for each terminal or early-stop reason.
- Argument: the current flow span has body and instruction totals, but not the CFG shape that determines downstream data-flow and structuring cost.

##### O-21 — Preserve branch and artificial-flow decisions as bounded events — 9/10

- Insertion point: [FlowInfo::processInstruction()](../services/decompiler/src/interface_runtime.cppm#L6118) and control-flow classification in [interface_runtime.cppm:6362](../services/decompiler/src/interface_runtime.cppm#L6362).
- Emit DEBUG events for unusual flow decisions: indirect jump treated as return/call, no-return call, offcut call, delay-slot decision, artificial halt, or flow override. Include instruction address, edge kind, target address if known, evidence source, and outcome.
- Argument: these decisions redirect flow and may be much more important than a later generic “native analysis failed” message.
- Keep ordinary direct fallthrough silent and summarize all edge categories on the phase span.

##### O-22 — Report bounded-flow safeguards and threshold proximity — 8.5/10

- Insertion points: instruction limit and bad-data budget handling in [FlowInfo::processInstruction()](../services/decompiler/src/interface_runtime.cppm#L6118) and [FlowInfo::countBadData()](../services/decompiler/src/interface_runtime.cppm#L6268).
- Record configured instruction and bad-data limits, amount consumed, threshold-hit boolean, and whether processing ended exactly at a limit. Emit WARN if output is truncated or an instruction budget is exhausted.
- Argument: a limit just below exhaustion and a function cut off by a limit are materially different outcomes. The attributes enable capacity tuning without recording each instruction.

##### O-23 — Explain call-spec construction and inline decisions — 8.5/10

- Insertion points: call-spec sorting and construction during [Funcdata::startProcessing()](../services/decompiler/src/interface_runtime.cppm#L13244), call/inline logic near [interface_runtime.cppm:6821](../services/decompiler/src/interface_runtime.cppm#L6821), and function metadata installation at [decompiler_impl.cppm:3326](../services/decompiler/src/decompiler_impl.cppm#L3326).
- Aggregate calls resolved/unresolved, indirect, no-return, inlined, injected, blocked from inlining, and missing-prototype totals. Emit DEBUG for each decision category and WARN only when a visible warning comment is created.
- Argument: call modeling affects signatures, data flow, and source quality. The current code emits some warning comments such as inability to inline but has no decision summary.

##### O-24 — Separate low-p-code generation from raw-p-code serialization — 8/10

- Insertion points: [FlowInfo::processInstruction()](../services/decompiler/src/interface_runtime.cppm#L6118), raw p-code capture at [decompiler_impl.cppm:3420](../services/decompiler/src/decompiler_impl.cppm#L3420), and [decompiler_impl.cppm:3426](../services/decompiler/src/decompiler_impl.cppm#L3426).
- Keep translation time, raw p-code traversal/formatting time, and snapshot byte count as distinct stages. Add opcode-family counts and emitted operation count; preserve the bounded snapshot as opt-in TRACE only.
- Argument: current raw_pcode.capture duration measures printing/capture, not the time to create p-code. Without this distinction, a slow decoder and a slow formatter can look identical.

##### O-25 — Add one jump-table child span per recovered indirect branch — 9/10

- Insertion points: [Funcdata::recoverJumpTable()](../services/decompiler/src/interface_runtime.cppm#L14881), [JumpTable::recoverAddresses()](../services/decompiler/src/jumptable.cppm#L2486), and [JumpTable::recoverMultistage()](../services/decompiler/src/jumptable.cppm#L2513).
- Record branch address, recovery strategy/model name, stages attempted, input p-code size, recovered case count, default edge, termination outcome, and elapsed time.
- Argument: switches are complex and often dominate difficult functions. One span per table is a meaningful algorithm boundary; one span per candidate label would be excessive.

##### O-26 — Distinguish switch recovery warnings from normal partial results — 9/10

- Insertion points: warning calls in [jumptable.cppm:1465](../services/decompiler/src/jumptable.cppm#L1465), [jumptable.cppm:1916](../services/decompiler/src/jumptable.cppm#L1916), [jumptable.cppm:2224](../services/decompiler/src/jumptable.cppm#L2224), and [jumptable.cppm:2524](../services/decompiler/src/jumptable.cppm#L2524).
- Record why a case was omitted, whether sanity checking truncated an address table, whether a manual override was applied, and how many cases remain in output. Every warning text emitted through Funcdata should follow O-01 at WARN.
- Argument: a recovered switch with some failed labels is not equivalent to a failed switch or a clean result; use explicit partial status and counts.

##### O-27 — Instrument jump-table emulation and jump-assist failures — 8/10

- Insertion points: emulation and index/address calculation in [jumptable.cppm:119](../services/decompiler/src/jumptable.cppm#L119), [jumptable.cppm:202](../services/decompiler/src/jumptable.cppm#L202), and [jumptable.cppm:2042](../services/decompiler/src/jumptable.cppm#L2042).
- Emit a substage span for assisted-table emulation with the user-op name, index width, table-size result, failure category, and returned recovery mode. Log typed errors where emulation is caught and converted into a visible warning.
- Argument: these failures otherwise collapse into the generic recovery error even though the engine knows whether emulation, sizing, normalization, or label recovery failed.

#### D. Explain SSA, type recovery, and variable identity decisions

##### O-28 — Measure heritage and SSA construction as a separate phase — 9/10

- Insertion points: function setup at [Funcdata::startProcessing()](../services/decompiler/src/interface_runtime.cppm#L13244) and phase orchestration around [decompiler_impl.cppm:3522](../services/decompiler/src/decompiler_impl.cppm#L3522).
- Add subspans for heritage build, input discovery, stack/local mapping, and SSA completion. Record varnode count before/after, phi/MULTIEQUAL count, heritage retries, unresolved reads, and type-lock conflicts.
- Argument: SSA and heritage can dominate high-p-code functions, while the current action-pipeline duration is one aggregate. This breakdown makes performance bottlenecks actionable.

##### O-29 — Add readable Low/High P-code and graph shape counters — 8.5/10

- Insertion points: existing raw capture at [decompiler_impl.cppm:3420](../services/decompiler/src/decompiler_impl.cppm#L3420), High P-code/CFG/AST capture at [decompiler_impl.cppm:3715](../services/decompiler/src/decompiler_impl.cppm#L3715), and provider output totals at [decompiler_service.cppm:834](../services/decompiler/decompiler_service.cppm#L834).
- Record low/high operation counts, live/dead operations, varnodes, blocks, edges, phi nodes, AST nodes, and size in bytes. Add explicit names for IR stage: provider_pcode, low_pcode_after_flow, post_action_low_pcode, high_pcode, and structured_ast.
- Argument: byte counts alone are poor predictors of graph cost and cannot show whether a pass removed or expanded operations.

##### O-30 — Summarize merge, split, and intersection resolution — 8/10

- Insertion points: forced merge decisions in [merge.cppm:254](../services/decompiler/src/merge.cppm#L254), range merging near [merge.cppm:770](../services/decompiler/src/merge.cppm#L770), and varnode lifecycle in [varnode.cppm](../services/decompiler/src/varnode.cppm).
- Aggregate merge attempts by cause (same storage, forced, cover/alias, parameter, phi), successful merges, splits, rejected intersections, and affected high-variable counts. Emit WARN/ERROR only for visible diagnostics or invariant violations.
- Argument: merging controls recovered variable count and naming. Aggregate statistics expose excessive merging or an unexpectedly fragmented result without logging every varnode.

##### O-31 — Explain type propagation, cast insertion, and type-lock outcomes — 9/10

- Insertion points: [typeop.cppm](../services/decompiler/src/typeop.cppm), cast reasoning in [cast.cppm](../services/decompiler/src/cast.cppm), and C-expression emission in [interface_runtime.cppm:28191](../services/decompiler/src/interface_runtime.cppm#L28191).
- Record inferred/locked/unknown type counts, pointer arithmetic decisions, inserted and suppressed casts, conflicting constraints, union/structure resolution result, and fallback type. Use readable metatype and width labels.
- Argument: type inference is central to producing readable lifted code. Output that compiles can still be misleading when many expressions remain unknown or casts are omitted.

##### O-32 — Explain local and stack variable mapping — 8.5/10

- Insertion points: [ScopeLocal::restructure()](../services/decompiler/src/varmap.cppm#L1357), range initialization at [varmap.cppm:1138](../services/decompiler/src/varmap.cppm#L1138), and mapping warning at [varmap.cppm:588](../services/decompiler/src/varmap.cppm#L588).
- Add mapping outcomes for parameters, locals, stack slots, aliases, unmapped ranges, dynamic symbols, and name recommendations. Record stack range count/bytes and remapping reason categories.
- Argument: this reveals whether recovered source names correspond to input debug/symbol information or were synthesized, and why some storage remained anonymous.

##### O-33 — Summarize global symbol resolution and collision handling — 8/10

- Insertion points: global symbol inventory and installation at [decompiler_impl.cppm:3153](../services/decompiler/src/decompiler_impl.cppm#L3153), [decompiler_impl.cppm:3214](../services/decompiler/src/decompiler_impl.cppm#L3214), and collision warning at [interface_runtime.cppm:18590](../services/decompiler/src/interface_runtime.cppm#L18590).
- Count data/function symbols installed, reused, synthesized, aliased, collision-renamed, and rejected. Include readable address, symbol origin, namespace kind, and collision resolution.
- Argument: names and data types are an important input to the lifting result, and collisions can change C readability even when the native decompilation succeeds.

##### O-34 — Record recovered prototype and parameter-storage decisions — 9/10

- Insertion points: provider prototype materialization in [apply_provider_prototype()](../services/decompiler/src/decompiler_impl.cppm#L2529), recovered signature capture around [decompiler_impl.cppm:3560](../services/decompiler/src/decompiler_impl.cppm#L3560), and [ParamIDAnalysis](../services/decompiler/src/paramid.cppm).
- Record calling convention, return type/storage, parameter count, hidden-return handling, this/variadic/no-return flags, inferred vs supplied provenance, storage class, and parameter measurement count. Log any optional measurement-capture failure at WARN as today, but attach the active function span and operation ID.
- Argument: prototypes define call boundaries and return semantics. The final prototype alone does not explain which parts were supplied, inferred, or unavailable.

##### O-35 — Make signature-generation outcomes comparable — 7.5/10

- Insertion point: the existing [signature.normalize span](../services/decompiler/src/decompiler_impl.cppm#L3440) and graph feature capture around [decompiler_impl.cppm:3486](../services/decompiler/src/decompiler_impl.cppm#L3486).
- Record normalization changes, feature count, direct-call count, unimplemented/bad-data flags, hash availability, and previous/current action selection. Add a bounded outcome for disabled, complete, partial, or failed signature generation.
- Argument: the current signature span already captures several counts; consistent readable result categories and duration summaries would make this optional path easier to compare.

#### E. Make rule and transformation application visible without flooding telemetry

##### O-36 — Decompose the native action pipeline by named action groups — 10/10

- Insertion point: [Decompiler::decompile() action pipeline](../services/decompiler/src/decompiler_impl.cppm#L3522) and [ActionGroup::apply()](../services/decompiler/src/interface_runtime.cppm#L20941).
- Create spans or aggregated span events for named groups such as normalization, type recovery, parameter recovery, jump-table recovery, control-flow structuring, and final cleanup. Record started/skipped/completed result, elapsed time, pass/restart count, changes, and dominant stop reason.
- Argument: the current native_action_pipeline span reports aggregate changes and test/apply counts but does not identify which group consumed time or where a pass stopped.

##### O-37 — Emit per-action aggregate timing and change summaries — 9.5/10

- Insertion point: the leaf-action execution branch in [ActionGroup::apply()](../services/decompiler/src/interface_runtime.cppm#L20941).
- Aggregate elapsed time, invocation count, completed count, partial count, total changes, and p-code operation count before/after by action name. Flush one bounded DEBUG/TRACE summary per action group or native function rather than emitting on every call.
- Argument: Action names are stable and meaningful. This gives enough detail to locate slow or ineffective actions while keeping the hot traversal quiet.

##### O-38 — Preserve applied rule identity at aggregate and opt-in detail levels — 10/10

- Insertion point: [ActionPool::processOp()](../services/decompiler/src/interface_runtime.cppm#L21354), and bounded bundle emission in [ActionPool::flushTelemetryRuleEvents()](../services/decompiler/src/interface_runtime.cppm#L21313).
- The existing TRACE JSONL bundle already records successful rewrites, rule/action names, before/after opcode, address, change count, and apply count. Add per-rule aggregate attempt/success/change counts on action-pool spans, plus a readable top-N applied-rule summary and truncation/suppression counts. Keep unsuccessful rule attempts out of default logs.
- Argument: this directly answers which rules were applied at both normal query verbosity and detailed opt-in verbosity. Attempt totals are useful to diagnose an expensive rule pool, but individual failed attempts should remain TRACE-only or be omitted.
- Record bundle sequence and partial-pass state on the span, so exported logs can be joined to exact pass completion.

##### O-39 — Report restart groups, recovery restarts, and restart-budget exhaustion — 9/10

- Insertion point: [ActionRestartGroup::apply()](../services/decompiler/src/interface_runtime.cppm#L21016) and the “Exceeded maximum restarts” warning at [interface_runtime.cppm:21033](../services/decompiler/src/interface_runtime.cppm#L21033).
- Record restart count, maximum, pending-restart count, whether a jump-table-recovery guard deferred restart, and final complete/partial/exhausted result. Emit WARN for the output warning and attach it to the action span.
- Argument: restarts repeat expensive passes and can determine whether a function reaches a stable result. The current output comment is otherwise the only clue when the restart cap is reached.

##### O-40 — Distinguish partial completion, breakpoint, skip, and failure — 9/10

- Insertion point: partial results and breakpoints in [ActionGroup::apply()](../services/decompiler/src/interface_runtime.cppm#L20941), [ActionPool::apply()](../services/decompiler/src/interface_runtime.cppm#L21431), and stop state in [decompiler_impl.cppm:3536](../services/decompiler/src/decompiler_impl.cppm#L3536).
- Use a finite result vocabulary: complete, partial, stopped_at_breakpoint, skipped, restart_pending, failed. Record action/rule name and whether remaining work will resume later.
- Argument: several native APIs use negative values for partial completion or breakpoint behavior. A boolean success status makes it too easy to read an intentional pause as either complete success or an exception.

##### O-41 — Capture rule-warning and action-side effect decisions — 8/10

- Insertion points: [Rule::issueWarning()](../services/decompiler/src/interface_runtime.cppm#L21093) and [Action::issueWarning()](../services/decompiler/src/interface_runtime.cppm#L20533).
- Record stable rule/action identity, warning code and whether a warning is architecture-level, function-level, or output-only. Add counters for warnings issued by rule and warnings consumed/suppressed by output options.
- Argument: the rule trace currently captures only successful IR changes. Some rules can also change the eventual diagnostics without changing operation counts, so diagnostic side effects need their own path.

#### F. Make CFG structuring and provenance outcomes measurable

##### O-42 — Report control-flow graph shape before and after structuring — 8.5/10

- Insertion points: graph construction and loop structuring in [graph.cppm](../services/decompiler/src/graph.cppm), [blockaction.cppm:1031](../services/decompiler/src/blockaction.cppm#L1031), and [decompiler_impl.cppm:3715](../services/decompiler/src/decompiler_impl.cppm#L3715).
- Record block/edge counts, loop count, irreducible edge count, goto edge count, loop-exit count, switch-default edges, and unreachable blocks before/after transformations.
- Argument: the final AST/source shape depends on structuring. These attributes let performance and readability be compared without exporting full CFG text.

##### O-43 — Explain structuring failures and goto fallbacks — 9/10

- Insertion points: [CollapseStructure::selectGoto()](../services/decompiler/src/blockaction.cppm#L1196), failure at [blockaction.cppm:1210](../services/decompiler/src/blockaction.cppm#L1210), and goto-marking at [blockaction.cppm:1031](../services/decompiler/src/blockaction.cppm#L1031).
- Emit failure-stage/category and number of edges forced into goto form. If a LowlevelError prevents structuring, record whether the C printer still emits a fallback graph and whether source status remains complete, partial, or failed.
- Argument: high goto count and failed collapse explain readable-but-unstructured output and should be searchable without requiring a C snapshot.

##### O-44 — Measure provenance and debugger-source coverage quality — 8.5/10

- Insertion points: graph/AST/provenance span at [decompiler_impl.cppm:3715](../services/decompiler/src/decompiler_impl.cppm#L3715), markup indexing around [decompiler_impl.cppm:529](../services/decompiler/src/decompiler_impl.cppm#L529), and materialization at [decompiler_service.cppm:768](../services/decompiler/decompiler_service.cppm#L768).
- Add mapped/unmapped p-code operations, varnodes with/without markup nodes, instruction-to-source anchors, ambiguous anchors, optimized-away instructions, and unknown CFG predecessor relations.
- Argument: provenance artifacts are part of the service contract, and a successful response with sparse mappings is materially different for users debugging or reviewing a lift.

##### O-45 — Keep IR snapshots optional but report their capture cost and truncation — 7.5/10

- Insertion points: [trace_stage_snapshot()](../services/decompiler/src/decompiler_impl.cppm#L32), per-action snapshots in [ActionPool::apply()](../services/decompiler/src/interface_runtime.cppm#L21431), and [OBSERVABILITY.md TRACE policy](../docs/OBSERVABILITY.md#L139).
- Record snapshot stage, source IR size, captured bytes, truncation, serialization duration, and disabled reason. Keep Low/High P-code, CFG, AST, C, and markup bodies behind explicit decompiler TRACE and the documented cap.
- Argument: snapshots are binary-derived and can be large. Their exact time/allocation overhead must be visible so performance tests do not accidentally compare different telemetry settings.

#### G. Make source output and result materialization transparent

##### O-46 — Add C rendering quality and complexity summaries — 8.5/10

- Insertion point: [C rendering span](../services/decompiler/src/decompiler_impl.cppm#L3752), printer entry at [PrintC::docFunction()](../services/decompiler/src/interface_runtime.cppm#L28412), and output aggregation at [decompiler_service.cppm:842](../services/decompiler/decompiler_service.cppm#L842).
- Record output bytes/lines, statements, declarations, labels/gotos, switch cases, call sites, unknown/undefined types, casts, comments, and warning comments. Keep counts in attributes; do not store the complete C source outside explicit TRACE snapshot capture.
- Argument: output byte count alone does not say whether the function is mostly meaningful structured C or a large fallback with many gotos and unknowns.

##### O-47 — Verify output-warning parity after final source emission — 10/10

- Insertion points: comment emission in [PrintC::emitCommentGroup()](../services/decompiler/src/interface_runtime.cppm#L28944), header emission in [PrintC::emitCommentFuncHeader()](../services/decompiler/src/interface_runtime.cppm#L28985), and final C completion in [decompiler_impl.cppm:3775](../services/decompiler/src/decompiler_impl.cppm#L3775).
- Count visible warning comments and compare them with diagnostic sink records. Add a final structured WARN if a warning was rendered without telemetry, plus a span event naming the mismatch category. Preserve exact comment text in the individual O-01 record.
- Argument: central instrumentation can regress when a new printer or comment path bypasses Funcdata warning helpers. Final reconciliation provides a second guard at the actual output boundary.

##### O-48 — Instrument Clang markup parse failures and node-quality categories — 8/10

- Insertion point: XML parse and markup capture in [collect_markup_tree()](../services/decompiler/src/decompiler_impl.cppm#L529) and markup conversion around [decompiler_impl.cppm:583](../services/decompiler/src/decompiler_impl.cppm#L583), under [the markup span](../services/decompiler/src/decompiler_impl.cppm#L3798).
- Record parse result, element counts by bounded element kind, selectable node count, parent/statement completeness, missing opref/varref counts, duplicate IDs, and provenance capture failure stage. Parse failure must produce ERROR with XML parser category and function identity.
- Argument: the service can generate valid C but fail to supply navigation mappings; this should not be hidden inside one markup byte count.

##### O-49 — Time result materialization separately from native analysis — 8.5/10

- Insertion point: post-native conversion loops in [DecompilerService::decompile_now()](../services/decompiler/decompiler_service.cppm#L731) through [decompiler_service.cppm:834](../services/decompiler/decompiler_service.cppm#L834).
- Add child spans for raw instruction conversion, markup-node conversion, provenance conversion, CFG/edge conversion, and final result assembly. Record input/output counts and bytes plus conversion failures.
- Argument: these loops can be substantial for large provenance results. Today all conversion time is hidden inside the request span and can be mistaken for native analysis or rendering cost.

##### O-50 — Separate native failure, listing fallback, and completion-handler outcomes — 9/10

- Insertion points: [fallback_after_native_failure](../services/decompiler/decompiler_service.cppm#L614), [decompiler completion span](../services/decompiler/decompiler_service.cppm#L572), and [completion-handler failure](../services/decompiler/decompiler_service.cppm#L583).
- Keep distinct outcomes for native_complete, native_failed_with_listing_fallback, both_failed, completion_cancelled, and completion_rejected. Attach original native stage/code to the outer result even when listing fallback returns a value.
- Argument: fallback is a degraded result, not ordinary success. It should remain visible to batch aggregation, clients, and performance queries.

#### H. Make performance comparisons useful and safe

##### O-51 — Add service preparation and queue-wait attribution to the trace — 9/10

- Insertion points: [decompiler queue span](../services/decompiler/decompiler_service.cppm#L549), [request preparation](../services/decompiler/decompiler_service.cppm#L603), and existing worker-pool queue/execute spans in [worker_pool.cppm](../runtime/workers/worker_pool.cppm).
- Join request, worker submit/queue delay, service preparation, architecture setup, native phases, materialization, and completion with parent context. Record queue wait separately from CPU-bound decompiler phases.
- Argument: the user-visible latency includes time before native execution and after it; a single request duration cannot identify queue pressure or adapter overhead.

##### O-52 — Add decompiler stage-duration metrics with bounded dimensions — 9.5/10

- Extend metric support in [runtime/telemetry.cppm:534](../runtime/telemetry.cppm#L534) and [runtime/telemetry.cppm:1380](../runtime/telemetry.cppm#L1380) with function completion count and a stage-duration histogram. Suggested bounded dimensions are stage, result, processor family, and an input-size bucket.
- Suggested measurements: decompiler.function.duration, decompiler.stage.duration, decompiler.functions.completed, and decompiler.output.bytes. Avoid function ID, operation ID, full architecture string, or address as metric labels.
- Argument: spans are the source of truth for one execution and waterfall analysis; histograms are needed to compare p50/p95/p99 across functions and releases without querying every trace.

##### O-53 — Normalize stage time by function complexity — 8.5/10

- Insertion point: stage summary construction in [decompiler_impl.cppm:3059](../services/decompiler/src/decompiler_impl.cppm#L3059), [decompiler_impl.cppm:3390](../services/decompiler/src/decompiler_impl.cppm#L3390), and [decompiler_impl.cppm:3734](../services/decompiler/src/decompiler_impl.cppm#L3734).
- Record instruction, operation, block, edge, varnode, and body-byte counts so dashboards can calculate milliseconds per instruction or operation. Use size buckets on histograms rather than a floating-point ratio as a metric dimension.
- Argument: absolute timings of tiny and very large functions are not comparable. Complexity denominators make regressions interpretable and help identify pathological algorithm scaling.

##### O-54 — Record high-cost outliers and repeated-pass amplification — 8/10

- Insertion points: action/restart summaries in [ActionRestartGroup::apply()](../services/decompiler/src/interface_runtime.cppm#L21016), rule pool in [ActionPool::apply()](../services/decompiler/src/interface_runtime.cppm#L21431), and top-level native span in [decompiler_impl.cppm:2902](../services/decompiler/src/decompiler_impl.cppm#L2902).
- Attach pass count, operation revisit count, restart amplification ratio, and threshold category when a stage crosses a configurable diagnostic threshold. Emit a bounded WARN only for a configured pathological limit; otherwise retain duration on the span.
- Argument: an unexpectedly slow function is often caused by repeated analysis, not one slow function of large size. A thresholded diagnostic aids triage without creating routine warning logs.

##### O-55 — Record cancellation at the stage where work stops — 8.5/10

- Insertion points: service worker and completion in [decompiler_service.cppm:549](../services/decompiler/decompiler_service.cppm#L549) and [decompiler_service.cppm:572](../services/decompiler/decompiler_service.cppm#L572), plus long-running native stage boundaries in [decompiler_impl.cppm:3368](../services/decompiler/src/decompiler_impl.cppm#L3368).
- Record cancellation requested, observed stage, elapsed time before stop, completed stages, and whether partial artifacts were retained. Use result=cancelled rather than an exception unless a true failure occurred.
- Argument: cancelled and failed operations need different operational meanings; without cancellation checkpoints, slow requests can appear to have vanished.

##### O-56 — Measure telemetry overhead, truncation, and lost diagnostic detail — 8/10

- Insertion points: optional successful-rule capture in [interface_runtime.cppm:21381](../services/decompiler/src/interface_runtime.cppm#L21381), bounded log fields in [runtime/telemetry.cppm:1642](../runtime/telemetry.cppm#L1642), and snapshot helpers in [decompiler_impl.cppm:32](../services/decompiler/src/decompiler_impl.cppm#L32).
- Count attempted/captured/truncated rule bundles, omitted attributes, clipped diagnostic messages, snapshot serialization duration, and telemetry-capture exceptions. Never allow optional TRACE allocation to interrupt native processing; mandatory warning/error record failure should be surfaced through a fallback diagnostic path.
- Argument: a fully observed run can still lose detail due to configured caps or collector failure. Suppression/truncation state must be queryable, not silent.

##### O-57 — Add batch-level decompilation aggregation — 8/10

- Insertion point: callers that schedule multiple function requests through [DecompilerService::decompile()](../services/decompiler/decompiler_service.cppm#L537) and the shared operation context.
- Add a batch parent span with requested/completed/partial/fallback/failed/cancelled counts, total output bytes, warning/error counts, and slowest function duration. Keep one child request span per function.
- Argument: a batch RPC can complete while individual functions return degraded output. Parent totals make that mixed result visible without flattening function identities into metric labels.

##### O-58 — Report completion-handler publication cost and result outcome — 8/10

- Insertion point: [decompiler completion span](../services/decompiler/decompiler_service.cppm#L572) and the callback invocation immediately before it resolves.
- Record handler elapsed time, candidate/hypothesis result, publication accepted/rejected/cancelled, and artifact counts passed to the handler. Keep publication errors separate from native analysis errors.
- Argument: some decompilation work is followed by project-owned candidate graph publication. When that step is slow or rejected, users need to know that native lifting completed but the overall task did not.

#### I. Validate observability as a contract

##### O-59 — Add a warning-to-log-and-span parity test harness — 10/10

- Test insertion points: extend [decompiler_test_support.cppm](../services/decompiler/tests/decompiler_test_support.cppm), [decompiler_integration_tests.cppm](../services/decompiler/tests/decompiler_integration_tests.cppm), and the existing jump-table fixtures in [decompiler_datatests.cppm:3394](../services/decompiler/tests/decompiler_datatests.cppm#L3394). Use the runtime telemetry test pattern in [runtime_tests.cppm:2687](../runtime/tests/runtime_tests.cppm#L2687).
- Exercise out-of-bounds flow, unimplemented/bad instruction, truncated flow, bad switch case/table truncation, unmapped variable, and printer warning paths. Assert exact output warning text, WARN severity, stable code, function/address fields, span event, and final warning count.
- Argument: this is the core acceptance criterion from the request. An in-memory exporter makes the test deterministic and avoids relying on a live Collector.

##### O-60 — Verify typed failures and recovery outcomes at each boundary — 9/10

- Extend [provider_contract_tests.cppm](../services/decompiler/tests/provider_contract_tests.cppm), [decompiler_service_provider_tests.cppm](../services/decompiler/tests/decompiler_service_provider_tests.cppm), and architecture tests in [decompiler_architecture_tests.cppm](../services/decompiler/tests/decompiler_architecture_tests.cppm).
- Inject invalid provider range/p-code, unavailable memory, failed architecture setup, malformed markup, jump-table recovery failure, native exception, listing fallback, callback rejection, and cancellation. Assert stable error/result categories, correct span status, and no duplicate ERROR for one propagated exception.
- Argument: error logs must identify the failing stage and recovery outcome without converting recoverable failures into false operation failures.

##### O-61 — Add focused performance coverage for stage spans — 8.5/10

- Use the standalone CLI route documented in [the decompiler CLI README](../services/decompiler/cli/README.md) and representative fixtures in [decompiler_integration_tests.cppm](../services/decompiler/tests/decompiler_integration_tests.cppm). The current [coverage reassessment](../services/decompiler/tests/TEST_COVERAGE_REASSESSMENT.md) notes that signature generation is opt-in and real non-x86 full decompilation is limited.
- Select one small straight-line function, one switch-heavy function, one irreducible/goto-heavy function, one type-heavy function, and one non-x86 case. Assert stage presence and count consistency; record performance baselines separately rather than making timing-sensitive unit tests.
- Argument: spans are only useful for performance work if they have realistic algorithm shapes and consistent input-size denominators.

##### O-62 — Keep documentation and telemetry schema synchronized — 8/10

- Update [OBSERVABILITY.md](../docs/OBSERVABILITY.md), [services/decompiler/README.md](../services/decompiler/README.md), and [services/decompiler/src/README.md](../services/decompiler/src/README.md) when implementation is later authorized.
- Document stable diagnostic codes, result vocabulary, stage names, attribute names, cardinality policy, TRACE caps, and which failures are WARN versus ERROR. State explicitly that output diagnostics are always WARN/ERROR and are not TRACE-only.
- Argument: a large observability surface becomes hard to query if attribute spelling and semantics drift across modules or between documentation and emitted telemetry.

### Recommended rollout order

1. First establish O-01 through O-09. This is the correctness floor: output diagnostics, especially warnings and errors, must always have correlated structured severity and span evidence.
2. Add O-10 through O-19 for request inputs and provider decisions so traces can explain what evidence the engine received.
3. Add O-20 through O-35 for flow, switch recovery, SSA, type, symbol, and prototype decisions.
4. Add O-36 through O-45 for transformation identity, action costs, graph structure, and provenance coverage.
5. Add O-46 through O-58 for output quality, materialization, performance metrics, queueing, cancellation, and batch outcomes.
6. Lock down O-59 through O-62 with test and documentation coverage before considering the instrumentation complete.

### Proposed acceptance checks for the future implementation

- Every warning comment that appears in C output has at least one correlated WARN structured log and a typed event on the active function/stage span. The exact warning text or a clearly marked bounded version is present in the log, never only in a TRACE record.
- Every fatal error has an ERROR record, stable error category/code, readable function/address identity where available, an owning failed span, and one unambiguous failure stage.
- Recoverable warnings, partial output, listing fallback, cancellation, and terminal failure use distinct result categories.
- Rule summaries identify successful applied transformations by readable action/rule names; detailed successful rewrites remain bounded and opt-in.
- Every time-consuming phase has a span or aggregate timing field. No telemetry span/log is emitted per normal instruction, varnode, CFG edge, or failed rule attempt.
- Function size and graph complexity counts accompany timings; metrics use bounded dimensions only.
- Required WARN/ERROR diagnostics are emitted even when decompiler TRACE is disabled. The mandatory diagnostic path must preserve WARN/ERROR severity and must not silently drop output diagnostics when a component override is set above WARN.

## Problems and Resolutions

- One exploratory PowerShell query passed an unexpanded wildcard path to ripgrep and returned Windows path error 123. It did not alter files. Subsequent searches used explicit paths, Select-String, or rg file listing and completed.
- The first report-write attempt had a JavaScript template syntax error because Markdown backticks were not escaped. It failed before the write command ran; the content was re-encoded without template delimiters.
- The next report-write attempt exceeded the Windows process command-line length and failed with OS error 206 before creating a process. The report was then written successfully in seven bounded chunks; neither failed attempt changed the report file.
- A follow-up PowerShell edit failed to parse because an apostrophe in a single-quoted replacement closed the literal (exit code 1, 0.08 seconds, no file change). Retrying with double-quoted PowerShell strings succeeded.
- A later functions.exec wrapper had a JavaScript template parse error (Unexpected identifier 'n') before launching PowerShell; removing the nested delimiter fixed it. It made no file change and took under one second.
- Several broad search outputs were truncated because they combined multiple modules and warning/error matches. The investigation was narrowed to individual source files and line-numbered call sites. An initial PowerShell line-count check also reported false anchor failures because its counts disagreed with ripgrep on the source files; rechecking with rg --count confirmed the anchors were in range. No conclusions in this report rely on a truncated result where a targeted read was available.
- The native engine is partly concentrated in the large interface_runtime.cppm module. Proposal references use named functions and line anchors so that the location remains findable despite the module’s size.
- No implementation blockers remain for producing the requested report.

## Validation

- Worktree setup: cmd /c scripts\create_agent_worktree.bat decompiler-observability — passed once; created the paired backend/frontend worktrees at C:\RE\wt\decompiler-observability\re and C:\RE\wt\decompiler-observability\re-vscode (4.6 seconds).
- Read-only source inventory: rg --files services/decompiler; telemetry searches in services/decompiler; targeted Select-String/Get-Content reads across decompiler, runtime telemetry, observability docs, and tests — completed.
- Markdown link/anchor and trailing-whitespace audit — passed: 187 links checked, zero missing targets, zero out-of-file line anchors, and zero trailing-whitespace lines. The anchor audit used rg line counts because PowerShell Measure-Object -Line produced false positives for these source files.
- No build, CTest, GoogleTest, formatting, or static analysis was run. This deliverable changes only Markdown and the user requested a report rather than implementation verification.

## Performance and Process Reflection

- Task start: 2026-10-10 18:31:26 UTC; final link/whitespace validation completed at 2026-10-10 18:43:53 UTC and the final report update was made at 18:44:04 UTC. Total wall-clock duration was about 12 minutes 38 seconds.
- Paired worktree creation via cmd /c scripts\create_agent_worktree.bat decompiler-observability took 4.6 seconds. Read-only searches used rg --files, targeted rg -n/rg --count, and Select-String/Get-Content commands. Most calls completed in under two seconds; the first anchor audit took about 8.2 seconds because it repeatedly read source files through PowerShell. Per-command durations for the batched source queries were not retained. The wildcard-path failure, two report-write attempts, and two later wrapper/edit retries each failed in under one second, based on their enclosing tool results.
- Estimated time allocation across the 12m38s wall-clock task: about 5m40s investigating sources and comparison material, 5m56s drafting/editing the report, 5s creating the worktree, 20s in final report/link/whitespace checks, and about 37s on tool/setup retries. These are estimates from the UTC start/end timestamps and measured command durations; categories are rounded.
- Build/test duration and count: zero builds and zero tests. This is intentional because no implementation changed and the request is report-only. No full or focused build was applicable.
- The successful report write used seven sequential chunks and took 2.1 seconds. The initial Markdown audit took 8.2 seconds and used an unsuitable PowerShell line count; the corrected rg-backed audit took 0.41 seconds. There were no parallel agents, worktree conflicts, rebases, blocked files, or duplicated implementation work. Independent read-only source queries were batched; broad-output truncation caused targeted reruns.
- Process improvement for a similar audit: extract a file-by-file telemetry inventory and a warning sink map first, then write the report from that inventory; constrain rg output on the first pass to avoid truncation. A command-duration ledger would improve per-query timing precision.

## Final Outcome

- Completed the report with 62 independently scoped recommendations, all with source insertion points, rationale, and importance score.
- Highest-priority requirement: central warning parity at Funcdata warning registration, reinforced by a final output reconciliation check, with WARN logs and span events for every visible warning; fatal errors receive ERROR severity and typed failure context.
- The report includes provider evidence/fallbacks, architecture and options, flow, switch recovery, SSA/types/variables/prototypes, action groups and individual rules, CFG structuring, C/markup/provenance, result conversion, cancellation, performance histograms, bounded dimensions, focused tests, and documentation.
- No decompiler code, tests, or product behavior were changed. The only deliverable is this report file.
- Remaining work is implementation and validation of the recommendations if authorized in a later task.








