# RPC Performance Measurement Report

## Task Statement

Create a test plan and measure important ReCode use cases, especially Listing and related analysis, on the small PE image used by the real ready-mode extension session. Launch the integrated frontend, inspect frontend RPC call sites, exercise the corresponding backend methods through rpc-agent.bat, and correlate every successful response's operation ID and trace ID with Grafana logs and spans. Add narrowly scoped OpenTelemetry spans or structured logs if existing telemetry cannot show a needed stage. Do not make functional or performance fixes. Produce a detailed English Markdown report for follow-up work listing requests, durations, important spans, and evidence-based thoughts about delays.

## Test Plan

1. Confirm paired backend/frontend worktrees, RPC API, frontend call sites, Grafana workflow, and TRACE configuration.
2. Start one real ready-mode frontend session, reuse the existing backend build, and verify the selected instance and startup telemetry without exposing credentials.
3. Exercise a bounded, read-only matrix: project readiness; Global Search categories, queries, and paging; Listing info, address resolution, 64-row pages, XREFs, edges, bookmarks, breakpoints, settings; function metadata, CFG, decompiler, high P-code, instructions; type search/detail/source map.
4. Record each response method, sanitized request, outcome, client time, operation ID, and trace ID. Inspect its Loki logs and Tempo spans.
5. Run one small interaction-shaped concurrency sample to reveal ordering/queue effects. This is diagnostic sampling, not a load or stress test.
6. Add instrumentation only when an important runtime stage is otherwise invisible. Make no behavior/performance changes.
7. Summarize measured evidence, method limits, and follow-up questions.

| Scenario | Calls | Evidence |
|---|---|---|
| Startup | project/status, workspace/load, source/tree/status | Handler timing, response size, source state, startup logging source |
| Global Search | all and category filters, empty/name queries, keyset page | SQL/search spans, counts, duration |
| Listing | info, range, resolvePosition, edges | Rows/bytes, projection/reference work, backend duration |
| XREF/variables | listing/xrefs, function/get, highPcode/get | Lookup time, result size, cold/warm behavior |
| Function detail | cfg/get, decompiler/get, instructions/get | Worker/decompiler spans, cache, SQLite activity |
| Type detail | type search/get, source/map | Search time, result count, resolution outcome |

## Execution Timeline

- 2026-10-19 17:02:11 UTC — Created this report before repository inspection.
- 17:02–17:08 UTC — Initially inspected the main checkout by mistake. The user redirected the task to storage-scaling. An accidental ready-mode command from the main checkout was canceled before a VS Code window opened or any RPC was sent. Its frontend build took about 4.3 s; its backend build was canceled after about two minutes at approximately 396/461 Ninja steps. No test suite ran there.
- 17:08 UTC — Confirmed the paired storage-scaling branches, one existing backend build directory, and no separate frontend build directory. Existing staged source changes in the target checkout were left untouched.
- 17:08–17:15 UTC (approx.) — Reviewed the RPC API, Grafana workflow, TRACE settings, and paired frontend/backend call sites.
- 17:15–17:19 UTC (approx.) — Launched dev:extension:real:ready successfully in the correct frontend checkout. It reused the backend build and opened the real Extension Development Host. Startup telemetry reported dotenv as the logging source and TRACE as active. Selected the live storage-scaling backend instance; no discovery token was recorded.
- 17:19–17:31 UTC (approx.) — Ran 42 sequential successful read-only RPC calls via rpc-agent.bat; recorded IDs/times and retrieved correlated Loki logs and Tempo traces.
- 17:31–17:35 UTC (approx.) — Ran one six-call rpc-agent concurrency attempt: five calls reached the server; cfg/get failed the local health preflight before dispatch. Two supplemental six-call direct-HTTP batches followed because rpc-agent health probes staggered the requests. Their per-call stopwatches were invalid, so only trace timings are used.
- 17:35–17:39 UTC (approx.) — Ran a staged function/get then listing/range diagnostic, checked both traces and logs, and inspected the HTTP accept loop and backend dispatch lock.
- 17:39 UTC onward — Consolidated findings. No implementation changes or test suites were run.

## Implementation Details

No source implementation changed and no extra OpenTelemetry instrumentation was added. The expensive backend stages already have spans. The largest trace gap is missing parent spans in Grafana despite the spans existing in source; duplicate instrumentation would increase trace volume without fixing capture/linkage.

Reviewed call paths and references:

- [RPC API](../runtime/rpc/API.md), [stdio server](../runtime/rpc/server.cppm), [HTTP server](../runtime/rpc/http_server.cppm), [backend dispatch](../runtime/rpc/backend_service.cppm)
- [Function signature fallback](../runtime/rpc/service/backend_source_rpc.cppm), [high-P-code RPC](../runtime/rpc/service/functions.cppm), [observability workflow](../docs/OBSERVABILITY.md)
- [Frontend store/function selection](../../re-vscode/webview/src/state/store.ts), [Listing requests](../../re-vscode/webview/src/components/CodeDataListing.tsx), [Global Search selection](../../re-vscode/extension/src/globalSearchView.ts), [frontend backend transport](../../re-vscode/extension/src/backendClient.ts)

Frontend selection requests function metadata, CFG, and decompiler data together; function-variable disclosure requests function metadata and high P-code together. Listing initializes a 64-row visible page and separately requests address resolution and Listing metadata. The real frontend talks to the backend over framed stdio; rpc-agent.bat uses authenticated local HTTP. They are different transports.

### Measurement Method

- The primary sample consists of 42 sequential successful rpc-agent.bat calls. Client time includes a separate local agent invocation and HTTP round trip; it is not a VS Code click stopwatch or pure backend time.
- Backend time is the matching Tempo rpc.server span. Cold fin$1 highPcode/get has no rpc.server span, so its backend duration is unavailable.
- Loki matched every primary response operation ID (42/42, without truncation). All primary response traces were retrieved. The highPcode/get trace has missing parent spans despite Tempo reporting COMPLETE.
- Supplemental HTTP batch client timers were stopped only after Task.WhenAll; those individual timings are invalid and omitted. Per-call trace durations remain valid.
- No mutating RPC, full test suite, or stress test was run.

### Primary Measurements

Times are milliseconds. Client = rpc-agent.bat wall time. RPC = Tempo rpc.server duration. Span/log counts are for the correlated trace and Loki entries.

#### Startup

| Method/request | Result | Client | RPC | Spans/logs | Operation ID | Trace ID |
|---|---|---:|---:|---:|---|---|
| project/status, empty | Ready | 546.356 | 0.1153 | 4/1 | op_69182f7ea2f64c129ef84bf514cb2d06 | 3016782c97defc6acada29222f6822e8 |
| workspace/load, empty | Ready; 85,141-byte response | 578.991 | 3.7373 | 4/1 | op_e1fd064b5a124fb8b0b46f96fbf2cd75 | 0aacfd1e92979a6929b8e9a810ae5bd3 |
| source/tree/status, empty | Idle | 1,389.334 | 0.7266 | 4/1 | op_a409a24b8200498fb4537788418c70dc | 38e1451bf2524a46c367a7bd41cc32b5 |

The large client time for source/tree/status is not present in its sub-millisecond backend span.

#### Global Search

| Method/request | Result | Client | RPC | Spans/logs | Operation ID | Trace ID |
|---|---|---:|---:|---:|---|---|
| search/global all, empty, limit 5 | 3,180 total; 20 returned | 960.892 | 40.6209 | 57/2 | op_8bc2a0e16d27477cab8a26b7881ce056 | ddf4740bf3f7264dc27d713322e7f003 |
| search/global types, empty | 2,554 total; 41 returned | 568.052 | 23.9571 | 78/2 | op_7b0121c70a314dc295fd43f91fc6217c | d63fc0ee9781aaecda46857f4eaa4f71 |
| search/global types, PdbSignaturePointer | 17 total; 5 returned | 575.480 | 26.3738 | 17/2 | op_e32bd44c570e4b7785d5e10a0ddd0c05 | cbc8a5f99a9b11d06d8964406a921a8a |
| search/global functions, filler_engine_a | 2/2 | 661.708 | 5.9789 | 14/2 | op_6b4249f1cdee4dbcb5a2952c6d1eb809 | ea128d22c1c5ebae7d032cdeed8e1ab0 |
| search/global types, PdbSignaturePointer repeat | 17 total; 5 returned | 593.421 | 31.6103 | 17/2 | op_797aa148848a40dfafad6cf80aff4a15 | 163b103597208d984d1277897090ad93 |
| search/global functions, fin$1 | 2/2 | 535.319 | 7.3077 | 15/2 | op_4b764f2356354db985bb1910efb73c52 | 6830a47874d0a70ded2238ab3ea8c0f7 |
| search/global globals, empty | 166 total; 5 returned | 483.924 | 1.9359 | 11/2 | op_c110422f028248898c864cf42087340c | c00bd3a105d84f5526954e3f77315c6c |
| search/global fields, empty | 1,710 total; 5 returned | 466.232 | 12.0014 | 43/2 | op_5fa78a5c5c884874895c0b6edc6601ac | 36a0b4cb4d26f16409c4fc497f399aa4 |
| search/global strings, empty | 0 | 484.038 | 1.4550 | 11/2 | op_31f14bcab34a47e891c7972d5893f261 | e7656e730e759ccfb8e27525be033e45 |
| search/global bookmarks, empty | 0 | 508.191 | 1.3306 | 10/2 | op_f576b8c7a57a43ed8cbd0ad256b81e36 | 7883b16b60a60255c7ef007457082872 |
| search/global breakpoints, empty | 0 | 481.428 | 1.4028 | 10/2 | op_ec8a8b166921439c9a1868a717e811ef | 3d4c39105ee48ce836091459832ef28f |
| search/global types/struct, first page limit 5 | 323 total; 5 returned | 506.269 | 13.0945 | 17/2 | op_3fe8cba1e0a34183a562780b319f4a94 | 53e3b480159358ffef3a13650460f793 |
| search/global types/struct, keyset page limit 30 | 323 total; 30 returned | 474.808 | 9.5490 | 42/2 | op_1b238a25f3004947b4fffac33bd4fd39 | a60ce97db0fc8b04e8cf010ae13f6d88 |

The all-category search's type-text span was 25.97 ms; function and symbol subqueries were 0.88 ms and 1.78 ms. Empty types search had a 17.73 ms type-text span. Backend spans for these fixture searches were 1.3–40.6 ms.

#### Listing and XREF

| Method/request | Result | Client | RPC | Spans/logs | Operation ID | Trace ID |
|---|---|---:|---:|---:|---|---|
| listing/info | 11,877 rows | 554.413 | 0.6238 | 4/1 | op_b770804d924143c196ccbabbf3a5dff9 | a8fc289622accb7c7641aee67d27e3a4 |
| listing/range start 0, count 64 | 64 rows; 90,913-byte body | 675.743 | 57.4452 | 239/1 | op_1fcf84cf543a441fb4679b032ea1fd8c | 905f7f62947e9c28f7710eaf90b439c0 |
| listing/range start 64, count 64 | 64 rows; 114,018-byte body | 683.327 | 24.4565 | 70/1 | op_a35f9403ca584f1a8c5c142141108470 | 2de52ca117192e43486fd06af97e58f8 |
| listing/resolvePosition base 0x140001000 | Position 1 | 492.745 | 0.1014 | 5/1 | op_6a349fb28908413e8535046e8d531169 | 8414c96c30af6d16f221587e6c05b7fb |
| listing/xrefs base 0x140001000 | 2 references | 502.970 | 0.5436 | 8/1 | op_6cf20f739c864f7b870b5728a16a59c7 | 1437f75367c530d586ff1bce625df0af |
| listing/edges positions 0–64 | 11 edges | 510.315 | 3.7346 | 9/1 | op_ce3d84a6ba56459396cfbb48fc8e4fdd | 05c3ece61cc68b48ff5320379c2fd019 |
| listing/resolvePosition fin$1, 0x14000B856 | Position 11,558 | 529.663 | 0.1109 | 5/1 | op_c41310e8f7724d9a845039761997a994 | c4ab74875c676f2676c9b56b969fd51e |
| listing/range start 11,520, count 64 | 64 rows; 111,892-byte body | 653.378 | 16.4367 | 7/1 | op_3cfd7de33bd0436e853846f063b3ef4e | 3ca5877e851e3b193a5403d8fe1d1191 |
| listing/bookmarks | Empty | 476.728 | 0.1197 | 4/1 | op_eb6bdf015dc64c2eb89cf5c60c900ce9 | 8ae1f0c17cf3075e5c5cb14e431664e9 |
| listing/breakpoints | Empty | 450.900 | 0.0845 | 4/1 | op_a7919543613340088a7d626f25507a38 | 42ef2ea26ba8fcb3ca0a370978a76fdd |
| listing/settings/get | Settings returned | 483.567 | 0.1225 | 4/1 | op_af6afc54dcf14c13a956d148a45fe64d | c37b6483b971c9dccd06a3b1a9794cf3 |

The first range trace contained 33 projection snapshots (about 29.8 ms summed), 33 PRAGMA spans (about 24.4 ms), and 33 event reads (about 6 ms). The reference query was 1.81 ms. Stage sums may overlap and must not be added as disjoint wall time. The end page included an XREF batch for 60 addresses.

#### Function, decompiler, instructions, and types

| Method/request | Result | Client | RPC | Spans/logs | Operation ID | Trace ID |
|---|---|---:|---:|---:|---|---|
| function/get filler_engine function-5368713216 | Metadata | 515.698 | 5.0061 | 25/1 | op_9a54e1f7d7f94c288f286ca2dd803b8c | 73095462efba8e9110efb22946aaa454 |
| cfg/get same filler_engine function | 3 blocks/3 edges | 575.328 | 1.5354 | 4/1 | op_0352c45aacd04380a176d4829b1680f1 | 355b3c8fe31f6e8dd2e967b06406f0e5 |
| decompiler/get filler_engine, cold | 89-byte source; 4 P-code ops | 914.238 | 368.6856 | 4,063/24 | op_b5937fa8220b4844b4a674cb155bcebb | b9272e3115b972365223d482650a3999 |
| highPcode/get filler_engine | 4 ops/6 values; 673-byte body | 632.390 | 0.4477 | 5/1 | op_74bf9283fd6a4bb49a61d72e1bf356c2 | 539c5aa01209a519516bb95ebc287bde |
| instructions/get 0x140001000–0x140001020 | 5 instructions | 537.312 | 35.5972 | 10/1 | op_88e68139dba747cea3b84646879f7134 | c6c78a7a17dc0cef9021950ba9ca6d2f |
| decompiler/get filler_engine, warm | Cache hit | 534.989 | 0.1263 | 5/2 | op_42220fec8fc44b10b01fa37b8cd88f1a | e04e8eb26e6a1e629019f5fbfa29abb1 |
| type/get PdbSignaturePointer | 0 fields | 485.312 | 5.3345 | 16/1 | op_cff96f0cdbe048eda7dcbd258da70cfe | cb6f4d201892326cf22fa067a6246b08 |
| function/get fin$1, function-5368756310 | 34-byte body; 11 instructions | 2,976.837 | 2,484.9000 | 11,281/38 | op_80104641c1dd4f598f385183bdfc6969 | ca7ee35b11ff7d59c4813519b8f3a3fa |
| cfg/get fin$1 | 3 blocks/3 edges | 560.247 | 0.1943 | 4/1 | op_9fd74cec754f49648471dc7297ee2d9f | cd36629c1120e98e03ab2df286fed6d3 |
| highPcode/get fin$1, cold | 11 ops/19 values/1 local | 2,929.907 | unavailable | 11,639/38 | op_779b001193f944b8b88a31894736afae | 9ac5d5130303eb7ae06d443d0901fe0b |
| decompiler/get fin$1, warm | 325-byte source; cache hit | 498.021 | 0.1673 | 5/2 | op_b7d16061cf23486c8247bf0497fe4e87 | fd804d450246349a295b08f89d7e2180 |
| function/get fin$1, repeat | Metadata | 3,079.995 | 2,540.4900 | 11,281/38 | op_cbbcb5f3d04145cb86362edf0ec982f6 | a487357f805e8ec19a13906f3484905c |
| highPcode/get fin$1, warm | 11 ops/19 values/1 local | 525.508 | 0.3793 | 5/1 | op_4bb7eb46ab694c13b91b8fc9fb991ffd | 2202acde73a59628bcc48d95a34df281 |
| type/get PdbSignaturePointer, repeat | Type details | 472.641 | 5.0204 | 16/1 | op_afdfdb3d67e14110b46e2d9e8b691b94 | cb4aa182fb5ac57578ae409dc3a2a8ef |
| source/map selected type path | Success; 0 mappings, type_file_not_found | 517.630 | 2.5569 | 10/1 | op_bffea1d1c118437fa91cc20930f4b198 | 90899c4801c0eb188817fea0d8244c80 |

Cold filler_engine decompiler worker.execute was 222.7 ms and architecture preparation 178.3 ms; type snapshot was 77.7 ms. Warm decompiler/get took 0.126 ms at the RPC boundary.

Repeated fin$1 function/get stayed at about 2.5 seconds. Each trace contained 1,249 SQLite projection snapshots, 1,249 PRAGMA spans, 1,259 event reads, and 2,553 SELECT spans. Summed duration was about 1.40 s in snapshots, 1.15 s in PRAGMAs, 0.51 s in event reads, and 0.12 s in SELECTs. These can overlap. The decompiler.request span itself was about 199 ms and worker queue wait about 0.10 ms. Source inspection found effective_function_signature() falls back to synchronous facade->decompile(function.key).get() when no stored signature exists; function metadata requests that effective signature. This is a strong candidate cause, but a focused profile is still needed to attribute exact cost inside the repeated storage path.

Cold fin$1 highPcode/get returned successfully and Loki had 38 correlated lines. Its 11,639-span Tempo trace lacks rpc.server and rpc.backend.handler parents; more than 6,500 descendants reference an absent parent. It also contains 1,135 projection snapshots and PRAGMA spans. Exact backend duration and critical path are therefore unavailable.

### Supplemental Concurrency Samples

The first six-call rpc-agent.bat concurrency attempt had five successful RPCs. cfg/get failed the discovery health preflight before dispatch, so there is no operation ID/trace for it.

| Method | Agent elapsed | RPC | Spans/logs | Operation ID | Trace ID |
|---|---:|---:|---:|---|---|
| function/get fin$1 | 3,163.3 | 2,600.4661 | 11,281/38 | op_715ed99de1c64a9b891c468e728b32fb | bec87f6f73b740758615d2c87d047d4f |
| decompiler/get fin$1 warm | 580.8 | 0.2549 | 5/2 | op_f76484817d4e41ec958a7974375bc63a | 9804eef7f77676c2f441f32b508396d0 |
| highPcode/get fin$1 | 652.3 | 0.5963 | 5/1 | op_bf171f6f043448fab0f9570c1d46384a | 0e22916d911e51fd2b82e93973fe5403 |
| listing/range 64 rows | 732.0 | 8.6431 | 7/1 | op_61d73179a4504d479b5a1e94a11a52ec | 478d31115a4a17c4d32bee0bd44fc756 |
| listing/xrefs | 1,786.2 | 0.9459 | 8/1 | op_53b91e49ac1c46319c18a7cdc953710e | b91ba421d7e2b37b750e90d329d3d496 |

Agent health probes staggered this sample; it is not a clean frontend concurrency timing.

Two six-call direct-HTTP batches were also run. Batch wall time was about 5.57 s and 3.60 s. Both completed all six requests. A stopwatch bug stopped each per-call timer only after Task.WhenAll, so per-call client timings are invalid and omitted; the following backend spans are valid:

| Batch | Method | RPC | Spans/logs | Operation ID | Trace ID |
|---|---|---:|---:|---|---|
| HTTP 1 | function/get fin$1 | 3,708.331 | 9,412/38 | op_85865e1328b5490793ddf61638fb7998 | 483ce68d0badba751b652b4efc2d21b5 |
| HTTP 1 | cfg/get fin$1 | 0.3310 | 4/1 | op_d292a9f9a06b4a089b50ddc280f1f35a | b67031e0d7d4e3c91ee5ee6ed0ddf1ce |
| HTTP 1 | decompiler/get fin$1 | 0.1980 | 5/2 | op_d9a757172ca243e2b0697e30c7944988 | 12c8f5b4a41e4d0041a95a0223e3551f |
| HTTP 1 | highPcode/get fin$1 | 0.8427 | 5/1 | op_6d1e9625cc324388bff999f2bffb384b | b2cf803e0585f7a407df07b0e60fb782 |
| HTTP 1 | listing/range 64 rows | 23.3618 | 7/1 | op_f63f9021cdf44ceaaaae6961f9df73b2 | 9656b10d67a36ffdda000f1c5fff6a0e |
| HTTP 1 | listing/xrefs | 0.9689 | 8/1 | op_dda7c4a7b1804beaa3f004cccdbcd1fb | 92b6174eabad5cf2ec6a15e95cd2a8ae |
| HTTP 2 | function/get fin$1 | 2,653.563 | 11,281/38 | op_e18aac2f912f402faff6c3c6792b8dd7 | c8b97c459f407e5e1894ffeed44bae79 |
| HTTP 2 | cfg/get fin$1 | 0.0949 | 4/1 | op_da70b9a925a04669aa26fa2a56a20571 | a3e8ea370ba87682c2f94fb370ec7995 |
| HTTP 2 | decompiler/get fin$1 | 0.2196 | 5/2 | op_614a4e137dda47b886581092de3b6c98 | 8696218646c471f0217c5c21852bf006 |
| HTTP 2 | highPcode/get fin$1 | 2.6010 | 5/1 | op_6a72fded07ba491784867fb48e341ff9 | d0d618697b06326698639a9f36521b3d |
| HTTP 2 | listing/range 64 rows | 6.3460 | 7/1 | op_19892a0e338543f68ec968d143fd73b8 | 03dde64723f6f1836f3cc55b084fa97a |
| HTTP 2 | listing/xrefs | 0.6732 | 8/1 | op_abd52750abdb4a8eaed4c8cf40bdbb23 | 81d576e090f34d9e61ae34990ae94e61 |

The final staged HTTP diagnostic started function/get and scheduled listing/range 25 ms later. Loki returned 38 lines for function/get and one for Listing; both traces are COMPLETE:

| Method | RPC | Spans/logs | Operation ID | Trace ID |
|---|---:|---:|---|---|
| function/get fin$1 | 2,546.354 | 11,281/38 | op_e3fb1cbdb91f4b8e8a6e600b8d2eaaf1 | c39c605fe052d09160f829484217cd0f |
| listing/range 64 rows | 5.9209 | 7/1 | op_500b9c9ff69d4614aa5aa6c32582dd81 | bab478576f241a43d7a50acde5a6633a |

Backend lock_wait spans were 0.0279 ms and 0.0107 ms. listing/range rpc.server began after function/get ended. This only shows there was no wait inside BackendService's mutex; it does not reveal time spent before the next request entered the backend.

## Findings and Interpretation

1. Largest measured delay: fin$1 function/get repeatedly consumed 2.48–2.60 s in rpc.server despite a 34-byte body and 11 instructions. Source and traces point to synchronous missing-signature fallback plus repeated SQLite projection reads. This is the strongest measured bottleneck candidate.
2. Cold highPcode/get took 2.93 s client-observed and produced 11,639 spans, but missing RPC parent spans prevent exact backend timing.
3. Listing range itself did not reproduce multi-second backend latency. The primary 64-row samples took 16.4–57.4 ms; supplemental spans were 5.9–23.4 ms. Related XREF, edge, address, bookmark, breakpoint, and settings operations were sub-millisecond to 3.7 ms in primary calls.
4. Evidence does not support shrinking the 64-row page as the first response. It may reduce bytes, but no measured backend stall here was caused by the page size.
5. Global Search backend spans were 1.3–40.6 ms for up to 2,554 reported types and 1,710 fields. This does not reproduce the earlier UI delay entering Types; frontend rendering and stdio queue time were not timed.
6. Frontend function selection issues function/get, cfg/get, and decompiler/get together. The stdio server reads and dispatches synchronously, and BackendService also serializes handler work under a process-wide request mutex. A slow function/get can thus hold up other frontend calls even when listing/range itself is fast. This is a likely mechanism, not a click-to-render measurement.
7. HTTP serve() accepts and serves one request at a time. A later HTTP client can wait in the accept backlog before its rpc.http.request span starts. That delay is not covered by rpc.backend.lock_wait. Since VS Code uses stdio, the HTTP diagnostic cannot directly quantify UI queue latency.
8. rpc-agent client times for simple methods were often 450–680 ms while rpc.server took under 2 ms; client figures include local agent/process/HTTP overhead.
9. The type source/map call returned successfully but with zero mappings because the fixture could not resolve the type file. This is not a latency failure.
10. TRACE volume is high even for small operations: function/get emitted about 11,281 spans/38 Loki lines and the first 64-row Listing page emitted 239 spans. Consider this when later evaluating telemetry overhead and memory.

## Observability Gaps

- The cold highPcode/get trace is marked COMPLETE but has no rpc.server or rpc.backend.handler spans; over 6,500 descendants refer to a missing parent. Source already creates these spans, so no duplicate spans were added. Verify export/Tempo parent linkage.
- The rpc.http.request root has a different operation ID from the nested rpc.server but shares its trace ID. Search Loki by response operation ID for backend work, then follow the trace ID to the HTTP root.
- Stdio request queue/read timing and HTTP accept-backlog timing are not correlated durations in current traces. lock_wait begins only after a request reaches BackendService. A follow-up should measure frontend request-to-render and transport read/dispatch boundaries.
- No real VS Code click-to-render stopwatch was captured. The cause for the user-visible delay is inferred from code and backend traces, not directly timed.

## Problems and Resolutions

- Wrong initial worktree: canceled before a window or RPC; switched to storage-scaling as requested.
- Early PowerShell quoting and a helper script's missing btoa function prevented those commands from starting; neither sent RPC. Corrected the command construction.
- One rpc-agent concurrency call failed local health preflight before dispatch; no response ID exists.
- Two HTTP batch per-call client timers were invalid because they stopped after all requests completed. Those values were discarded while valid Tempo server durations were retained.
- One attempt to rewrite the whole report in one shell command exceeded the Windows command-line length limit (OS error 206). The report was then written in smaller chunks.
- The highPcode/get Tempo parent gap remains unresolved; source already has spans, so adding duplicates would not fix it.
- Selected type source/map returned no mappings because the ready fixture lacked the selected type file.

## Validation

- Correct checkout: dev:extension:real:ready launched successfully once and reused the existing backend build. VS Code opened. Vite issued a bundle advisory (about 830.61 kB against the 500 kB warning threshold), but launch succeeded.
- Incorrect checkout: one ready-mode launch canceled during backend compilation after about two minutes / 396 of 461 Ninja steps. Recorded as a setup failure, not validation.
- Startup telemetry confirmed revision c478c7f73c79, RelWithDebInfo, dotenv logging source, and TRACE.
- 61 successful read-only responses were correlated with Grafana: 42 sequential rpc-agent, 5 successful concurrent rpc-agent, 12 direct-HTTP batch, and 2 final staged HTTP calls. One health-preflight failure did not reach RPC dispatch.
- Loki returned all 42 primary operation IDs without truncation; all 17 earlier supplemental operation IDs were found; final staged calls separately returned 38 and 1 lines. Every successful response trace was retrieved; highPcode/get is the documented parent-link exception.
- No backend/frontend test suite or stress test ran. No code behavior changed, so runtime measurement and traces were the relevant validation. The successful ready launch reused the build.
- No source changes, standalone build, test, format, static-analysis, or commit were made. Existing staged files in the target worktree were not modified.

## Performance and Process Reflection

- Total wall clock: 41 minutes 34 seconds from 17:02:11 UTC through report finalization at 17:43:45 UTC.
- Estimated effort: about 18 minutes for worktree/runtime setup and source/API inspection; 13 minutes for RPC and Grafana measurements; 4 minutes reviewing transport queue boundaries; and 6 minutes writing/reviewing this report. Split is estimated from milestones, not instrumented.
- Builds/launches: wrong-worktree ready command ran once and was canceled after ~2 minutes; its frontend portion took ~4.3 s. Correct ready command ran once and succeeded with existing backend build; exact duration was not captured. No separate build or test suite ran.
- RPC validation: 42 primary calls; one six-call rpc-agent attempt (5 success, 1 preflight failure); two six-call direct HTTP batches; one staged two-call HTTP sequence. Total 61 successful responses. HTTP batches took ~5.57 s and ~3.60 s; their per-call stopwatch values were discarded.
- Grafana query outputs for TRACE decompiler snapshots can be large. Exact-operation and compact/grouped queries kept the review bounded.
- No command was repeated as a full test. No stress test ran. No agents, merges, or worktree conflicts occurred. Wrong-worktree setup and two helper construction errors cost approximately 2–3 minutes. The oversized report-write command failed in under a second and was retried in chunks.
- Faster next pass: assert the paired worktree before any build, use request-level timers stopped inside each concurrent task, and collect real frontend stdio request-to-render timings alongside backend traces.

## Final Outcome

- Measured the bounded ready-mode PE RPC matrix in storage-scaling and correlated all 61 successful calls with Grafana.
- Strongest bottleneck candidate is synchronous signature fallback/decompilation during fin$1 function/get with repeated SQLite projection activity (~2.5 s backend). Cold highPcode/get also looks expensive, but its trace parents are incomplete.
- Listing 64-row ranges measured 5.9–57.4 ms at rpc.server; current evidence does not implicate page size as the cause of multi-second UI delays.
- No functional/performance fixes or source telemetry changes were made. No full tests or stress tests were run.
- Follow-up: measure frontend click-to-render and stdio queue time; repair missing-parent trace capture; profile signature fallback and repeated projection queries before selecting a fix.
- Final report update: 2026-10-19 17:43:45 UTC.



