# Listing Open Latency Investigation

## Task Statement

Investigate the user's report that they opened Listing at approximately 22:55 local time and waited a long time. Determine from the live storage-scaling Extension Host traffic and Grafana traces whether Listing page retrieval, XREF/arrow requests, or function/get-triggered decompilation account for the delay. Inspect the frontend call paths and correlated backend spans/logs. Do not implement fixes. Record the evidence and limits in this English report.

## Test Plan

1. Confirm live backend worktree and effective TRACE logging.
2. Query Loki for RPC completions around 22:55 Asia/Yekaterinburg (17:55 UTC); identify the Listing and function calls.
3. Retrieve relevant Tempo traces and compare RPC, SQLite/reference, function/decompiler, and instruction spans.
4. Inspect frontend call sites to map edge requests and function selection to view loading.
5. Separate measured backend time from unmeasured frontend rendering and transport queue time. Do not edit code.

## Execution Timeline

- 2026-10-19 17:58:11 UTC — Created this report. User reported opening Listing at about 22:55 local time and suspects arrow rendering may issue slow DB calls, and function/get may trigger decompilation.
- 17:58 UTC — rpc-agent discovery showed a live backend in storage-scaling worktree. Workspace .env contains TRACE overrides. The existing process and startup TRACE setup are the same session used for the previous ready-mode investigation.
- 17:58–18:02 UTC — Queried 47 recent Loki RPC completion records from 17:53–17:59 UTC, then retrieved targeted Tempo traces for function/get, decompiler/get, Listing ranges/edges, and instructions/get around the reported time.
- 18:02 UTC — Inspected frontend selection, viewport, page, and edge-loading call paths. No test suite or stress test was run.
- 2026-10-19 18:04:55 UTC — Inspected the parent span tree for a slow function/get. Confirmed that decompiler.request is about 0.30 s of the 2.40 s handler, while most SQLite snapshot and event-read spans are direct handler children. No source changes or extra RPC calls were made.
- 2026-10-19 18:10:02 UTC — Traced signature recovery after the decompiler fallback and compared its call order with the SQLite spans. The 1,248 post-decompiler snapshots strongly match repeated data-type catalog lookups through a live unpinned query when the backend's pinned query is stale; the trace does not attribute each span to an entity. No code changes, tests, or additional RPC calls were made.

## Implementation Details

No source code or telemetry was changed. Current traces already expose the backend stages needed to distinguish the likely causes. The task report itself is the only new file.

Relevant code paths:
- [Frontend function selection](../../re-vscode/webview/src/state/store.ts) issues function/get, cfg/get, and decompiler/get together, then loads an instruction window.
- [Listing initialization and page loading](../../re-vscode/webview/src/state/store.ts) requests listing/info, then the first 64 rows and listing markers.
- [Listing viewport and arrows](../../re-vscode/webview/src/components/CodeDataListing.tsx) loads visible rows first; after they arrive, a background scheduler loads one neighbor and, when jump arrows are enabled, calls loadListingEdges.
- [Backend function signature fallback](../runtime/rpc/service/backend_source_rpc.cppm) synchronously waits for decompilation when the stored function signature is unavailable.
- [Listing edge RPC and SQLite trace implementation](../runtime/rpc/service/listing.cppm)
- [RPC dispatch locking](../runtime/rpc/backend_service.cppm)
- [Observability workflow](../docs/OBSERVABILITY.md)

The real frontend uses framed stdio. The inspected calls are from its live backend session, not rpc-agent HTTP calls. Client-visible click-to-render time is not directly available in these backend traces.

## Live Request and Trace Evidence

All timestamps below are UTC; add five hours for the user's Yekaterinburg local time. Loki returned 47 JSON-RPC completion records in the six-minute search window, with no truncation. The relevant events span 17:55:50–17:56:27 UTC (22:55:50–22:56:27 local). Selected slow function/get operations each had 38 correlated Loki lines; Listing RPCs had one completion line each. All listed Tempo traces were COMPLETE.

### Function Selection and Decompilation

Five independent function/get calls in this interval targeted fin$1 at 0x14000B856. Each took about 2.34–2.47 seconds in rpc.server and emitted 11,283 spans. The backend lock-wait span was below 0.03 ms each. Every request ran about 1,249 projection snapshot spans, 1,249 PRAGMA spans, and 1,259 event reads. Across each trace, projection snapshot durations summed to 1.26–1.35 s, PRAGMA spans to 1.04–1.10 s, and event reads to 0.48–0.51 s. Stage sums can overlap; they are not disjoint wall time.

| Completion (UTC) | Method/result | RPC ms | Decompiler request ms | Spans/logs | Operation ID | Trace ID |
|---|---|---:|---:|---:|---|---|
| 17:56:15.415 | function/get, no decompile fallback visible | 6.6357 | — | 27/1 | op_4b904eb5-a9fc-465a-bb64-2dd20d48868c | 3d8ebf685ef47930ca0613aea9e7548a |
| 17:56:17.972 | function/get, fin$1 / 0x14000B856 | 2,404.7905 | 303.3301 | 11,283/38 | op_c22d55a6-7b06-43e6-a98f-b8e870ff594c | dccd0d7f99daf3fec08d456ba1f74698 |
| 17:56:20.438 | function/get, fin$1 / 0x14000B856 | 2,465.1290 | 255.9255 | 11,283/38 | op_22a70a60-ff3d-4f9a-b5cd-b5709fbb6006 | 3cc888e9f8776ed0ecd365a275865ef1 |
| 17:56:22.891 | function/get, fin$1 / 0x14000B856 | 2,453.0315 | 223.0642 | 11,283/38 | op_680e2055-0c9b-4689-bf43-1ac9c9dfbe11 | a72abc0ca90610c1448485065c40fc80 |
| 17:56:25.319 | function/get, fin$1 / 0x14000B856 | 2,343.1207 | 239.9327 | 11,283/38 | op_37d6b7d1-c237-4088-a4ad-6c1ef4975616 | 54e98cdc56af42b9504322e583da792c |
| 17:56:27.664 | function/get, fin$1 / 0x14000B856 | 2,344.6504 | 222.7835 | 11,283/38 | op_2ddc9876-0874-4b8e-90fd-d7ad83712ba0 | e0cf7906cb9a984c644c9cfb5008b9ae |

The first function/get in that sequence was only 6.64 ms and had three snapshot/PRAGMA/event-read sets; the expensive behavior is specific to fin$1. In each slow trace, worker execution was about 223–303 ms with reported worker capacity wait of 0 ms. The larger RPC wall time is accompanied by thousands of SQLite projection reads, not worker queue waiting. A parent-tree inspection of op_c22d... showed rpc.backend.handler at 2,404.69 ms and decompiler.request at 303.33 ms. Of 1,249 storage.sqlite_projection.query_snapshot spans, 1,247 were direct children of rpc.backend.handler; all 1,249 PRAGMA spans were children of those snapshots. Likewise, 1,247 of 1,259 event_store.read_event spans were direct handler children. These SQLite spans therefore surround the fallback within the handler rather than all being nested inside decompiler.request. Their aggregate durations overlap and must not be added as disjoint wall time.

Source inspection gives a likely explanation for the SQLite tail. [effective_function_signature](../runtime/rpc/service/backend_source_rpc.cppm) waits for decompilation, then [function_signature_for_source](../runtime/rpc/service/backend_source_rpc.cppm) walks the project data-type catalog and resolves a source spelling for each type. Those resolutions use the backend's type lookup query; if its pinned model revision is behind the live query, [SoftwareModelProjection::data_type](../runtime/projections/software_model_projection.cppm) has no pinned entity reader and opens a new SQLite query snapshot for a lookup. In trace op_c22d..., only one of the 1,249 storage.sqlite_projection.query_snapshot spans began before decompiler.request ended; 1,248 began after it. This timing and call chain strongly implicate signature recovery's per-type lookup as the repeated snapshot source, rather than 1,249 snapshots being required to assemble the decompiler input. The trace does not include type IDs, so an exact one-span-per-type mapping remains unproven; pointer/array type expansion can add lookups. The decompiler itself receives a revision-pinned project query for its function and providers, as shown in [ProjectSession::decompile](../runtime/project/project_session.cppm).

The same frontend selection sequence also issued decompiler/get. Those standalone requests completed in under 0.20 ms at rpc.server, so they were warm by the time they ran:

| Completion (UTC) | RPC ms | Spans/logs | Operation ID | Trace ID |
|---|---:|---:|---|---|
| 17:56:15.415 | 0.1657 | 7/1 | op_241fe766-e6da-49f2-92b1-6a9d71545201 | e467a3ce2e73c4ee70400ebb284d1a32 |
| 17:56:17.973 | 0.1240 | 7/1 | op_05076f69-6c1a-49d4-bd82-40f0af9fd050 | 749cd265bddeb1816ef32bbc9fad7fe6 |
| 17:56:20.438 | 0.0879 | 7/1 | op_4e001823-da9c-45f4-8063-48281bab5a9e | 8be6f99d70069c5b3ddc970c1faeaa24 |
| 17:56:22.892 | 0.0926 | 7/1 | op_fefff202-b70a-410f-a9b5-32330d6f92fd | fefa1b4cb82b8d7d20968ad163c50f89 |
| 17:56:25.319 | 0.1033 | 7/1 | op_ec228a6b-87de-464d-bfcc-3c1c206782af | 42545a901931eaa9af8455f2628cfda7 |
| 17:56:27.665 | 0.1965 | 7/1 | op_9a503a2b-0754-4497-850f-b1bd18b1f392 | c3a1847989724cbed168b606159339ab |

This matches the frontend contract: selectFunction awaits function/get, cfg/get, and decompiler/get before it completes selection and requests the initial instruction window. Therefore function/get's synchronous signature fallback can hold up visible function selection even though the separate decompiler/get request is fast.

### Listing Pages, Reference Arrows, and Instructions

| Completion (UTC) | Method/range | RPC ms | Database/reference evidence | Operation ID | Trace ID |
|---|---|---:|---|---|---|
| 17:56:15.416 | listing/info | 0.1256 | Handler 0.0529 ms | op_c6597687-cf13-4c18-8485-b47f07a47b3f | 6056bced85bf12cf5bf5bb6a835f6f15 |
| 17:56:15.416 | listing/resolvePosition | 0.1010 | Handler 0.0450 ms | op_f9838163-8c3e-43a8-b79b-24e1a61d8626 | a32c36c0798ce89dd23728eebbea18db |
| 17:56:15.523 | listing/range 11,520–11,584 (64 rows) | 5.7643 | Reference query 0.8757 ms; batched 60 XREF addresses | op_ffb79924-415c-440c-a18a-a40eef138e8d | bcb90840d753b7e18981c7e03e4f66e7 |
| 17:56:15.536 | listing/range 11,584–11,648 (64 rows) | 12.6900 | Reference query 4.1848 ms; batched 58 XREF addresses | op_16d2e869-e5b8-4fa0-897a-90c85608cc5a | b47c4f84fdc2809d3496ddd716d6afc0 |
| 17:56:22.914 | listing/range 11,648–11,712 (64 rows) | 22.6447 | Reference query 20.3640 ms; batched 64 XREF addresses | op_5ea6968d-db79-4d55-9915-c35048ac95b0 | d5ed634d6ca10d495daaea6e3c218958 |
| 17:56:22.975 | listing/edges 11,264–11,776 (512 positions) | 60.4564 | 61 candidates; 457 reference scans; three SQLite reference queries: 46.9588, 10.0122, 1.8291 ms | op_2e9cb571-59c4-46c2-9d2b-26bc707ab438 | 5cb8e858b9a96842dc3b51028dcd0f58 |
| 17:56:27.724 | listing/range 0–64 (64 rows) | 61.7071 | 240 total spans: 33 projection snapshots, 33 PRAGMA, 66 SELECT, 33 event reads; reference query 2.4945 ms | op_9d9f73c0-0858-47b2-8061-ec661c681936 | f561d59881ee33ead40b937094aa948b |

The edge query did hit SQLite, as suspected, and its three reference queries account for most of that 60 ms server time. It is a visible cost but not a multi-second request. A 64-row range also triggers repeated projection snapshot/PRAGMA/event-read stages; the observed first-page request was about 62 ms total, not seconds. These costs may be worth optimizing later, but they do not explain a 5+ second wait in this sample.

The two relevant instruction-window calls were 0.6195 ms (operation op_bbca0be6-bffc-4c4c-a899-f5f822cebeb2, trace b969f6a8200a3c27c7553ac1c11637ab) and 98.2602 ms (operation op_3970f116-acbc-4a28-bfd0-142247f51350, trace e76fbfb5938868b50c2ddac0b20b216c). Neither approached the function/get durations.

## Findings and Interpretation

1. The strongest match for the long wait is function/get for fin$1. Five back-to-back requests each spent 2.34–2.47 seconds inside rpc.server. Their function body is small; each triggers an approximately 0.22–0.30 s decompiler request and thousands of SQLite projection operations. The backend source confirms function metadata synchronously decompiles to obtain a signature when none is stored.
2. The explicit decompiler/get request in each selection group is fast (0.09–0.20 ms). The expensive work is the function/get signature fallback, not the standalone decompiler/get path once it is warm.
3. Listing arrows do query SQLite. The sampled 512-position listing/edges call took 60.46 ms, mostly in three reference queries. The visible listing/range pages took 5.76–61.71 ms. This is not zero cost and merits follow-up optimization, but it does not account for seconds of waiting.
4. The frontend schedules edge loading in the background after visible rows arrive, so arrow work should not gate the first visible range under this call path. Actual paint timing is not recorded, so the precise user's click-to-visible sequence cannot be established from backend traces alone.
5. The repetition is noteworthy: five slow function/get requests target the same fin$1 address in about ten seconds. The traces establish the repeated RPC work but do not identify why the UI initiated five selections. Inspect the event/UI trigger path during the next repro; avoid optimizing only a single call if it is being issued repeatedly.
6. The backend handler lock-wait spans for the slow function/get requests are all below 0.03 ms. The request duration is handler work, not waiting to acquire the backend mutex. A UI transport queue can still wait outside a per-request span because the stdio server processes frames synchronously.
7. Loki contained 38 records for each slow function/get and one completion record for each sampled Listing operation. All relevant traces were COMPLETE and had the expected RPC parent spans; no telemetry additions were needed for these observations.
8. Therefore: function/get's repeated synchronous decompilation/projection work is the primary optimization target; Listing arrow/edge DB work is a secondary tens-of-milliseconds target; page-size changes are not supported by this specific evidence as a fix for seconds-long loading.

## Problems and Resolutions

- The reported time was local. Converted 22:55 Asia/Yekaterinburg to 17:55 UTC and queried a narrow nearby window; the relevant activity occurred between 17:55:50 and 17:56:27 UTC.
- Backend traces do not include a frontend click-to-paint timer. The report distinguishes method-level measurements from user-perceived latency.
- No implementation fix was requested. Existing spans and logs were sufficient to identify the expensive RPC; no code change was made.

## Validation

- Confirmed one live backend instance in the storage-scaling worktree and TRACE overrides in its workspace environment.
- Queried Loki for 47 RPC completion records from 17:53–17:59 UTC; query was not truncated. Exact operation IDs for the five slow function/get calls had 38 Loki records each; selected Listing operations had one completion record each.
- Retrieved the relevant Tempo traces for six function/get calls, six decompiler/get calls, Listing info/position/range/edges, and two instruction-window calls. All listed traces reported COMPLETE.
- Inspected frontend call paths for function selection, Listing page load, viewport scheduling, and edge fetching.
- No backend/frontend test suite, stress test, or mutating RPC was run. No code changed.

## Performance and Process Reflection

- Elapsed wall time: 4 minutes 16 seconds from report start at 17:58:11 UTC to final report update at 18:02:27 UTC.
- Estimated work split: under one minute for worktree/session checks; about two minutes for Grafana Loki/Tempo queries and trace aggregation; about one minute for frontend call-path inspection and report update.
- The targeted Tempo fetches completed in under three seconds per small batch; no build or test command ran. One large trace summary output was truncated at the tool-output layer because it included every SQLite span; the trace was re-queried in aggregate form to capture concise totals.
- No retries that sent extra RPCs, no stress load, no source edits, and no worktree conflicts. The investigation used the user's already open real session and did not launch or rebuild another frontend.
- A follow-up with browser-side click-to-render timestamps and a single user action marker would make the attribution from RPC activity to the exact visible stall more precise.

## Final Outcome

- Confirmed that Listing arrow rendering performs SQLite reference lookups; the sampled 512-position arrow query took about 60 ms.
- Confirmed five repeated fin$1 function/get calls taking 2.34–2.47 s each. Each carries a decompilation fallback and extensive repeated SQLite projection activity. Their standalone decompiler/get requests were under 0.20 ms.
- Listing pages and instruction windows in the same interval were under 100 ms at the backend, so neither alone explains the reported multi-second wait.
- No fixes, telemetry edits, test suites, or stress tests were run. Next work should trace why the frontend issued fin$1 function/get five times and optimize that repeated fallback, while separately evaluating the edge-reference query.
- Final report update: 2026-10-19 18:02:27 UTC.


