# Telemetry Transparency Findings: Real Ready RPC Audit

## Task Statement

In a separate backend/frontend worktree pair, launch the frontend using the real ready-mode command and interact with the real backend through JSON HTTP RPC. Perform representative state-changing operations, including renaming a function parameter and creating a type. Inspect each operation's traces and logs by its returned operation ID and trace ID, with the expanded decompiler diagnostics described in the 2026-09-24 decompiler tracing task enabled. Assess verbosity, completeness and relevance, including whether the resulting decompilation of an affected function is visible. Provide a detailed operation-to-telemetry report that identifies what helps explain each operation and what is missing.

## Executive Summary

The opt-in decompiler TRACE instrumentation is detailed and relevant when a real decompilation occurs. The parameter rename generated a 15-span decompiler pipeline and 60 correlated Loki records, including bounded P-code, CFG, AST, C and markup snapshots plus successful action/rule records.

The rename's own C snapshot still contained the old name. The final source with leftOperand appeared only in a later decompiler/get response, whose trace had a single rpc.server span and no matching log records. Thus the final operation result cannot be understood from its mutation trace alone.

A struct type creation produced a 56-function batch summary and 4,776 Loki records distributed over 51 trace IDs. Tempo search by operation ID returned no trace. The outer trace contained only four per-function chains, even though the batch reported 56 completed functions. Two fallback functions had retrievable separate traces showing native flow recovery failures and bounded fallback. The data is available, but reconstructing a project-wide operation is manual and fragmented.

Main gaps: the operation ID is absent from observed Tempo spans despite being set in source and documented as a search key; asynchronous batch context is fragmented; mutation traces do not summarize final generated output or the changed entity; and fallback success/failure levels are ambiguous.

## Setup and Method

- Created a paired backend/frontend worktree with scripts/create_agent_worktree.bat telemetry-transparency. Both worktrees were at commit 0592ee6253e635e7efab34f21ed2d4f8d1a8ccbb.
- In the paired frontend checkout, ran pnpm install --frozen-lockfile and pnpm run dev:extension:real:ready with RECODE_LOG_LEVELS=decompiler=TRACE.
- The launcher used the worktree frontend and fixture. Since the task backend worktree had no built executable, it used the same-commit executable from the main backend checkout. This validates the real-ready scenario but not a worktree-local native binary.
- Selected the live real backend explicitly with runtime/rpc/rpc-agent.bat discover, then issued project/setup reads, parameter rename, type creates, and follow-up reads.
- Queried Loki by exact operation ID, searched Tempo by operation ID and RPC method, inspected returned trace IDs, and fetched both traces corresponding to fallback warnings.
- UI automation reported no available app/browser surfaces; startup was confirmed through launcher output and live RPC discovery, but visual window inspection was unavailable.

## Operation-by-Operation Evidence

### Parameter rename: add parameter param_2 to leftOperand

Target: function add at 0x140001070; entity function-5368713328.parameter.1.

| RPC call | Operation ID | Trace ID | Observed result |
|---|---|---|---|
| Baseline function/get | op_1cc6807601e448c98efac56752b4592e | 5b81223fdc6842bda074dec771376ceb | Confirmed parameter entity and original name. |
| Baseline decompiler/get | op_87fe349611164ff4b35c56ac622d0df7 | fc5f7338922f4e3e90a36ff3f5191186 | Pre-edit C output; one rpc.server span, no exact Loki records. |
| source/renameSymbol | op_bcd04bab66b0486991856a97d358a40b | b0dd4627da6a4dc9a5223bb7fa438b92 | Returned the target entity and changed .cpp/.h paths. |
| Follow-up function/get | op_1bc81d02501b47f991e127fe3941c0e2 | 2a4e71fbfbbb44a6aab6050df88ac26f | Confirmed the parameter name became leftOperand. |
| Follow-up decompiler/get | op_50d3d30e071b4649a8ff0060c3b3747c | 95da448db24d45acb8173073f728da2f | Returned final C with leftOperand; one rpc.server span and no exact Loki records. |

The mutation trace had 15 spans: rpc.server; project.decompile.batch/prepare; decompiler.queue; worker.submit/execute; decompiler.request/native; decode_bodies; flow_recovery; raw_pcode.capture; native_action_pipeline; graph_ast_provenance; c_render; markup_render. Loki returned 60 records: 57 TRACE, 2 DEBUG and 1 INFO. The records contained Low/High P-code, CFG, AST, C-source and markup snapshots, plus changed-action and successful-rule records. The C snapshot was 134 bytes and not truncated; markup was 2,331 bytes / 68 nodes. This is substantial, relevant detail about the native decompiler's work.

But the C-source snapshot still used param_2. The final response with leftOperand was in a separate decompiler/get operation; that read did not record decompiler stages or source in logs. An investigator must know to issue a second read and correlate a new pair of IDs. The mutation trace itself did not record the parameter entity or explicit old/new names in a concise operation summary; those were in the RPC payload/result.

The rename trace was discoverable by rpc.method, but Tempo TraceQL search on recode.operation_id returned no trace. The retrieved spans did not expose that attribute, despite its being set by the constructor in [runtime/telemetry.cppm](../runtime/telemetry.cppm). The rpc.server span had an external parent span absent from Tempo.

### Struct type creation: TraceAuditRecord

Request: struct, size 8/alignment 4, fields of uint32 at offsets 0 and 4, generated path types/trace_audit_record.h.

| RPC call | Operation ID | Trace ID | Observed result |
|---|---|---|---|
| type/create | op_936bb720656941538847ad79d27a4e9d | d9e84a8abcbc4a9dafbc13ec6d0a13cf | Created type.TraceAuditRecord.2; revision/sourceVersion 801; changed/invalidated file types/trace_audit_record.h. |

Tempo returned 55 spans, including rpc.server, project.event_commit and project.decompile.batch. The batch said 56 functions completed, wave_size 15, but the trace contained only four per-function decompile chains. The batch span was a sibling of rpc.server under a missing external parent.

Loki returned 4,776 records: TRACE=4,663, DEBUG=110, INFO=1, WARN=2. Of these, 188 had the response trace ID and 4,588 had other trace IDs; altogether, the operation's records had 51 distinct trace IDs while retaining the operation ID in Loki structured metadata. A focused snapshot query found 54 C-source/high-P-code snapshots across 53 function names and 51 trace IDs. Tempo operation-ID search still returned no traces.

The two WARN records said native analysis failed and a listing fallback was used, for function-5368713872 / invoke_callback and function-5368714384 / FUN_140001490. Their detached Tempo trace IDs were 09f21fec29908e6fa97a2cdd232b1132 and dc8001ec0d01291e1f1f5999f342c9e4. Each contained nine spans, showing worker/decompiler request, successful bounded body decode, failed native flow recovery and the message “Native decompiler failed; bounded fallback was used.” This accurately reveals degraded operation even though the batch completed.

There is an outcome ambiguity: each decompiler.request span had ERROR status and recode.result=true, while worker.execute reported result=ok. These values may describe native-stage failure versus usable fallback completion, but the span data does not explain the distinction.

The RPC response clearly identified the type and generated header. The telemetry did not have a comparably clear type-create summary linking entity ID, file path and the large projection batch.

### Pointer type creation: TraceAuditPlayerPtr

This additional edge case used request typeId=type.traceaudit.player_ptr, name TraceAuditPlayerPtr, pointer kind, target type.player, size/alignment 8, and path types/trace_audit_player_ptr.h.

| RPC call | Operation ID | Trace ID | Observed result |
|---|---|---|---|
| type/create | op_4ca2152723fc4f3998b11b6fdb01e221 | 7cb6c835ed54400d8caef02345935584 | Created type.TraceAuditPlayerPtr.1, ignored requested typeId; no changed/invalidated file. |
| Follow-up type/get | op_9f41c5d059b44af492f37f46919c1ee3 | 3515bed3c3314fa78b841e4b131999c3 | Confirmed the pointer type exists. |

No pointer header appeared in source/tree. This is not classified as a missing output defect: [runtime/rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm) excludes pointer and array types from standalone generated headers.

The type ID mismatch is confirmed: [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts) declares optional typeId for TypeCreateRequest, while backend parse_type_descriptor reads id. The backend generated type.TraceAuditPlayerPtr.1 instead of retaining the requested ID. No product fix was in scope for this investigation.

### Setup and supporting reads

| RPC call | Operation ID | Trace ID | Purpose |
|---|---|---|---|
| project/status | op_c7928d970c7b4f0ca1c212f7028240ac | 8ff858f7094044f891479166758b98ef | Confirmed project open and analysis ready. |
| workspace/load | op_9c71dd59bf704fffabce5296b504bd4d | 5e6d2ff597674d33be8f379390b7da30 | Located the ready-fixture add function. |
| source/tree | op_137439ad2c8945e29ef26693ec9b8033 | 6eeaf43eeed249fca73f30bdf9c0a607 | Located generated function source document. |
| source/map | op_77666ea4e1ae46e8b2917ad339bd6ecd | 5d9764b430cf4653ac9f89eda49ec579 | Mapped the parameter entity to source positions. |

These reads generally had one rpc.server span and no exact operation logs. Their JSON results provided the source/type details that were absent from trace data.

## Cross-Cutting Findings

### High — Tempo cannot find a trace by the documented operation ID

[runtime/rpc/API.md](../runtime/rpc/API.md) and [OBSERVABILITY.md](../docs/OBSERVABILITY.md) document operation ID as the key for Loki-to-Tempo correlation and a Tempo query on span.recode.operation_id. For inspected mutations, Loki structured metadata retained the operation ID, but retrieved Tempo spans did not, and the documented Tempo filter returned no results. Search by rpc.method and direct lookup by response trace ID worked.

The span constructor in [runtime/telemetry.cppm](../runtime/telemetry.cppm) sets recode.operation_id. [observability/collector/config.yaml](../observability/collector/config.yaml) has memory_limiter and batch processors and no explicit attribute-removal processor. The point where the attribute disappears remains unproven; this is an observed export/query discrepancy, not a confirmed root cause.

### High — asynchronous type projection is fragmented and under-explained

One type-create operation produced 51 trace IDs. The 56-function batch summary had only four per-function chains in its outer Tempo trace, while two additional fallback chains were separately retrieved from IDs found through Loki. The type-create code path returns type_mutation_result, which calls source_tree; this makes source projection a plausible explanation for the batch, but does not explain why its spans use many traces or why the batch is a sibling of rpc.server. Root cause was not established.

### Medium — mutation telemetry lacks a concise final-outcome record

The rename's detailed snapshot represented pre-rename C. No concise mutation record stated the target symbol, before/after names, final source revision and projection result. Type-create likewise exposed its full outcome mainly through JSON-RPC, not a type-specific span/log. Separate reads prove success but use new operation IDs.

### Medium — detail mode produces volume without an operation-level view

The rename's 60 records were manageable. Each type creation produced approximately 4,776 records across 51 traces. Snapshots are bounded per record, and TRACE was intentionally enabled, so high volume is expected; the problem is that the material is not assembled into a navigable per-operation/per-function report. It takes more effort to understand the operation as a whole than to inspect any individual snapshot.

### Medium — fallback completion and native failure are conflated

Fallback traces correctly show native flow-recovery failure and fallback warning, but decompiler.request reports ERROR and recode.result=true while the worker reports ok. Model an explicit outcome such as native_failed_fallback_used to distinguish a usable fallback from native-stage success.

### Low — inconsistent function address types

Some spans encode recode.function.address as a number, some as a decimal string. RPC/source-map values use hexadecimal addresses. Stable function IDs mitigate this, but mixed types/formats hinder cross-tool filtering.

### Low — RPC success log is hidden at the selected level

[runtime/rpc/server.cppm](../runtime/rpc/server.cppm) emits “JSON-RPC request completed” at DEBUG. The audit enabled decompiler=TRACE, leaving rpc at default INFO, so that success log did not appear for the rename. This is expected by configuration, but decompiler verbosity alone does not provide a complete operation-level event log.

## Recommendations

1. Make recode.operation_id searchable on every exported Tempo span; verify with an HTTP RPC integration check.
2. Keep batch work under an operation trace using child or linked spans. If separate trace roots are intentional, emit an operation summary containing affected function IDs, trace IDs, cache outcomes, fallback outcomes and failure counts.
3. Add low-volume mutation summaries with target identity, before/after names or type ID, changed paths, source revision, and final projection result. Keep raw source/IR only in explicit bounded TRACE snapshots.
4. Connect final artifact verification to the mutation operation, or log a final source digest/revision and whether the changed symbol appears in the generated artifact.
5. Clarify native-stage versus fallback outcome semantics and normalize function-address encoding.
6. Align TypeCreateRequest.typeId with the backend's accepted JSON key or document/remove the unsupported property.

These are audit recommendations; no code was changed.

## Limitations and Query Caveats

- The native executable came from the same-commit main checkout because the task worktree had not been built.
- Visual VS Code inspection was unavailable; launch output and live RPC discovery confirmed startup.
- Calls were made directly through HTTP from rpc-agent. No matching recode-vscode Loki logs were found, so this sample mainly measures backend telemetry.
- Loki index-level statistics returned zero entries in a window where direct filtered queries returned logs. The reason is unknown; exact operation queries and trace retrieval worked.
- TRACE snapshots contain binary-derived text. The policy describes the 64 KiB per-record cap and trust implications in [OBSERVABILITY.md](../docs/OBSERVABILITY.md).
- No automated tests were run because this was an investigation-only task and no code changed. The real-ready launch/build completed successfully.

## Source References

- [Expanded decompiler trace task](2026-09-24_16-27-00_decompiler-trace-internals.md)
- [RPC API](../runtime/rpc/API.md), [RPC server](../runtime/rpc/server.cppm), [RPC backend service](../runtime/rpc/backend_service.cppm)
- [Telemetry implementation](../runtime/telemetry.cppm), [observability policy](../docs/OBSERVABILITY.md), [collector configuration](../observability/collector/config.yaml)
- [Decompiler stage instrumentation](../services/decompiler/src/decompiler_impl.cppm), [action/rule instrumentation](../services/decompiler/src/interface_runtime.cppm)
- [Frontend RPC contract](../../re-vscode/contracts/src/index.ts), [real-ready script](../../re-vscode/package.json)
