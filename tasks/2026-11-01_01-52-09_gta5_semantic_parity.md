# GTA5 Semantic Parity Execution Report

## Task Statement

Continue the GTA V decompilation and Ghidra comparison work described in [`2026-10-30_01-38-59_gta5_full_decompilation_and_comparison.md`](2026-10-30_01-38-59_gta5_full_decompilation_and_comparison.md) and [`2026-10-31_13-32-36_finalize_gta5_comparison_tool.md`](2026-10-31_13-32-36_finalize_gta5_comparison_tool.md), but perform all new work in a separate paired backend/frontend worktree created with `scripts/create_agent_worktree.bat`.

Run the Python comparison tool against Ghidra oracle functions stored as `tests/ghidra_analysis_oracle/data/report/gta5/FUN_{address}.md` and the corresponding generated C++ functions. Treat its percentage as an approximate triage signal, not proof of equivalence: inspect low-scoring pairs manually and prioritize semantic behavior over 1:1 text. Verify globals, child calls, data types, body ranges, instruction selection, and the data passed through runtime/RPC into the decompiler; classify spelling or formatting differences as cosmetic only when behavior is equivalent. Correct root causes in `services/decompiler`, `runtime/rpc`, or the responsible layer, use Grafana traces to follow migration/decompilation operations, run `pnpm run dev:extension:real:migration:gta5`, and re-decompile affected functions after fixes. Add focused regression coverage for every behavior fix, especially decompiler unit tests and unusual boundary cases. The target is at least 70% semantic similarity for every function with a usable Ghidra oracle; report oracle failures and any remaining non-comparable functions explicitly rather than claiming coverage.

The earlier full-decompilation task covers approximately 169,485 internal functions, requires low-overhead bounded input preparation, continuation past isolated queue failures, Grafana/resource monitoring, and disk cleanup for disposable generated outputs. Its prior clarification exempts functions Ghidra itself failed to decompile. The follow-up task already generalized and tested the comparator, documented it, consolidated generated analysis artifacts, and passed the backend suite; preserve that work rather than repeating its cleanup. This continuation supersedes the earlier pause and focuses on measured semantic parity and targeted regeneration.

The user also attached a task-queue screenshot showing 168,737 of 169,485 functions still needing current generated source and seven failed tasks. The selected failed task reported `Native decompiler failure: Explicit provider structure requires a positive size and alignment`; this is an initial queue symptom, not an assumed explanation for the current low-similarity population.

## Execution Timeline

- 2026-11-01 01:52:09 UTC - Resumed the parity objective as a persistent goal. Read both referenced task reports before changing files.
- 2026-11-01 01:52 UTC - Confirmed the main backend checkout has unrelated staged, unstaged, and untracked changes, and the main frontend checkout also has local modifications. Left both untouched. The GTA5 project directory exists; C: had 76.06 GB free before worktree creation.
- 2026-11-01 01:53 UTC (approx.) - Created the paired worktree with `scripts/create_agent_worktree.bat gta5-semantic-parity`. Backend branch `re/gta5-semantic-parity` starts at `f0bfe5b9`; frontend branch `re-vscode/gta5-semantic-parity` starts at `eb79a3f`. Both new checkouts reported clean status. C: had 75.89 GB free afterward.
- 2026-11-01 01:54 UTC (approx.) - Started this execution report before comparator/runtime investigation or implementation changes.
- 2026-11-01 01:54 UTC - The generic comparator's focused Python suite passed 32/32 tests in 0.248 s. RPC discovery found no live backend, and the GTA5 report export state is `completed` for all 169,485 oracle functions.
- 2026-11-01 01:55-02:35 UTC (approx.) - Ran a fresh all-report comparison using the generic comparator with progress every 10,000 reports. It indexed 169,483 generated sources in 14.72 s, then the finite 2,400-second command timeout stopped it at 90,000/169,485 reports (37 MB JSONL, around 38 reports/s); no final totals were emitted. C: free space decreased from 75.89 to 74.88 GB. The partial JSONL is retained under the new worktree's ignored `build/gta5-analysis-artifacts/` for evidence, not as a full result.
- 2026-11-01 02:35-02:42 UTC (approx.) - Validated saved full-scan artifacts and rechecked the earlier low-score set. A complete pre-final-normalizer four-shard scan covers all 169,485 oracle reports (164,809 scored, 23,350 numeric fast scores below 70). A separate current generic recheck of 23,594 older sub-70 addresses took 366.632 s and found 22,806 current scores below 70; these historical candidate sets are triage inputs, not final proof.
- 2026-11-01 02:42-03:08 UTC (approx.) - Ran `pnpm run dev:extension:real:migration:gta5` from the paired frontend worktree with `CMAKE_BUILD_PARALLEL_LEVEL=2`. The shell wrapper returned `Unknown: ChildProcess.kill`, but RPC discovery proved the isolated backend host started at build revision `f0bfe5b92ab4`; `project/status` reported open/ready. The existing project marker selected reopen mode, so the 226,845,847-byte archive was not re-imported. C: had 71.57 GB free afterward.
- 2026-11-01 03:08 UTC (approx.) - Loki startup evidence from the first host reported global/component logging sources `dotenv`, minimum `TRACE`, and one accepted unknown `hypothesis=TRACE` override. Tempo traces for `project/status` and `workspace/load` measured 0.093 ms and 116.8 ms; the latter read one metadata row plus a 64-row page, not all functions. Queue status was ready for 169,485 eligible functions, no active workers, and one pending function.
- 2026-11-01 03:08-03:09 UTC (approx.) - Runtime RPC confirmed `FUN_143BAF5FF` owns five instructions `[0x143BAF5FF, 0x143BAF614]`. Its terminal jump reaches unowned code at `0x14179935C`, which sets arguments and jumps to `FUN_1407B1FB8`; that helper issues `CALL [RAX+0xA0]` then jumps to `0x143B8F13A`. `instructions/get` returned the exact five input instructions. `function/resolveAddress` returned null for the stub but resolved the helper. `highPcode/get` returned a one-operation graph at the stub, and `function/reports/generate` rejected the same valid function ID with `-32602`.
- 2026-11-01 03:24-03:31 UTC (approx.) - Force-regenerated `FUN_143BAF5FF`, `FUN_1407B1FB8`, and `FUN_143B8F13A`. Native regeneration refreshed durable source, but the root `.cpp` stayed stale until a separate `republishGeneratedSource=true` request. The file changed from 573 bytes with `halt_missing()` to 417 bytes with the shared-epilogue call and return; precise similarity rose from 72.29% to 73.57%.
- 2026-11-01 03:32-04:11 UTC (approx.) - Exercised out-of-body tail recovery with a synthetic decompiler regression. A recursive body-expansion attempt removed some halts but inlined exact callees and lowered scores to 27.18-27.29% while emitting `UNRECOVERED_JUMPTABLE`; that approach was rejected. The fix was redesigned to preserve exact child boundaries.
- 2026-11-01 04:11-05:22 UTC (approx.) - Added the direct tail-call override path and a multi-stub unit test. The root now expands only unowned setup blocks and rewrites their terminal JMP to an exact local function as `CALL_RETURN`. Closed only the task-owned private VS Code/GTA5 instance through `project/close` and `CloseMainWindow` before relinking; the user's primary Code process remained untouched.
- 2026-11-01 05:22-05:48 UTC (approx.) - Relinked and launched the direct-tail backend, then force-regenerated and republished `FUN_143BAF5FF`, `FUN_1407B1FB8`, `FUN_143B8F13A`, and `FUN_143C0C2F7`. Precise scores were 98.55%, 100%, 71.11%, and 95.73%, respectively. The `FUN_143B8F13A` raw instruction/global evidence showed an equivalent negative-vs-nonnegative branch, imported `CoUninitialize` IAT, and direct child call.
- 2026-11-01 05:48-06:22 UTC (approx.) - Found the prior committed XMM0 return-storage fix was not reflected in the old GTA5 artifact. The focused `DecompilerExamples.X64ProviderPrototypeRecoversImplicitXmmReturnStorage` test passed; runtime confirmed the exact 17-instruction body `[0x140374108,0x14037415A]`. Native regeneration restored the vector/dot-product/predicate result and `CONCAT44` return; after source republishing, precise similarity was 77.38% and fast score 70.04%.
- 2026-11-01 06:22-07:21 UTC (approx.) - Added evidence-gated comparator normalizers for exact function-address aliases, signed-zero branch polarity backed by `TEST EAX,EAX`+`JS/JNS`, verified 16-byte XMM global stores, mixed 32/64-bit vector stack lanes, and typed `this+index` returns backed by generated `sizeof` assertions plus oracle LEA. The Python comparator suite passed 39/39. Targeted scores became 100% (`FUN_14057E250`, `FUN_140525214`), 91.73% (`FUN_1402D40C4`), and 71.11% (`FUN_143B8F13A`).
- 2026-11-01 07:21-07:48 UTC (approx.) - Rechecked the current low-score address set with the semantic-aware comparator. Of 23,350 historical candidates, 23,098 fast scores remained numerically below 70; four token-balanced precise shards rechecked all 23,098 and found 7,313 precise scores below 70 (1,110 below 50). The exact set's mean was about 74.5% and median about 76%.
- 2026-11-01 10:13-10:22 UTC - Continued in this paired worktree. Watched the exact 7,313-address precise recheck advance from 4,264 to 5,770 rows; its earlier interrupted run and initial uncached slowdown are recorded above. It remains active and was not treated as a final total.
- 2026-11-01 10:14-10:17 UTC - Inspected the persisted body and exact decoded instructions for low-scoring stack-dispatch functions. Three examples enter unowned tail thunks ending in `JMP qword ptr [RSP-8]`; the recovery walker rejected every `indirect_branch`, which explains the durable `halt_missing()` output. The short-body and direct-tail overrides do not cover this cross-edge form.
- 2026-11-01 10:17-10:19 UTC - Added bounded recognition for the exact adjacent x64 `LEA RSP,[RSP+8]; JMP qword ptr [RSP-8]` sequence. Accepted stack-relay sites now receive a root-scoped `CALL_RETURN`; arbitrary indirect branches remain rejected. Extended the existing projection-backed tail-stub regression with a recovered indirect stack-relay root and a telemetry count assertion.
- 2026-11-01 10:19 UTC - `build.bat decompiler --test --gtest_filter=DecompilerServiceProvider.PreservesExactChildCallAcrossTailStubs` passed after recompiling the service and test executable; the selected integration case passed and all six registered decompiler CTest targets completed (the other executables had no matching filtered case). The wrapper took about 33 seconds, including CMake/vcpkg setup; the selected test took 0.27 seconds.
- 2026-11-01 10:20 UTC - The generic comparator suite passed 45/45 tests in 0.520 seconds; `git diff --check` passed. A streamed `rg` scan found 1,352 generated `.cpp` files still containing `halt_missing()`. Their Ghidra reports all exist; 1,351 have C code and one report (`FUN_14069A0B0`) explicitly says Ghidra failed to decompile. Prepared three bounded force-native batches (500, 500, 351) excluding only that oracle failure.
- 2026-11-01 10:21 UTC - Closed the task-owned GTA5 project and private VS Code process gracefully so the executable could be relinked. Started `pnpm run dev:extension:real:migration:gta5` in the paired frontend worktree; at report update time its frontend build had passed and the backend RPC build was still compiling (172/197 build steps observed). Runtime reopen and targeted force-regeneration are pending this build.
- 2026-11-01 12:06-12:16 UTC - Resumed the root-cause investigation for `FUN_1413AC610` and `FUN_1413AC72C`. A current-host force-native run and its Grafana Tempo trace showed both roots had one recovered conditional child and a bounded 38-instruction nested scan, but zero direct tail-call sites and zero nested targets. The corresponding children are exact functions; their direct JMP to `FUN_141398B44`/`FUN_141398AB4` occurs before the end of the child body range, which the nested scan previously did not classify as a call.
- 2026-11-01 12:10-12:16 UTC - Changed nested exact-child scanning in `decompiler_service.cppm` to recognize any no-fallthrough direct branch from the bounded child snapshot when it targets an exact local function outside both the root and child bodies. It records a root-scoped `CALL_RETURN` at that branch site. Recovery still runs only after an initial `halt_missing()` and retains the 256-instruction per-child and 512-instruction aggregate scan budgets.
- 2026-11-01 12:10-12:15 UTC - Added a projection-backed decompiler regression whose root reaches an exact child through an unowned conditional stub, whose discontiguous child enters an offcut block, and whose local direct tail call is followed by another body instruction. Four early fixture runs failed while shaping the scenario (an undecoded range byte, recovery not being triggered, then an unreachable offcut); after connecting the child entry to its offcut, the final focused regression passed.
- 2026-11-01 12:16 UTC - Closed the task-owned GTA5 project and its isolated `[Extension Development Host] ... gta5-semantic-parity` VS Code process gracefully after confirming its worktree-specific window. C: had 59.1 GiB free. The `build.bat rpc` relink and post-fix migration launch are next.
- 2026-11-01 15:42 UTC - Launched the rebuilt migration extension host in the paired worktree; it opened the existing GTA5 project at revision `956158` without re-importing the archive. The initial discovery ran before startup completed; the next discovery found the live host.
- 2026-11-01 15:43 UTC - Queue status showed 169,485 eligible functions, completed coordinator run `219100`, 5 historical failed tasks, no queued/running work, and 1 function still missing current generated source. This is queue completion evidence, not a claim that every function already has a current source artifact.
- 2026-11-01 15:44-15:50 UTC - Investigated `_local_unwind` (`0x14171F5B0`) and its imported thunk (`0x141753776`) using exact oracle reports, live RPC, and Tempo. The root body is 8 instructions / 36 bytes; the thunk is one indirect-JMP instruction. `type/get` proved the canonical void-pointer alias resolves to `winnt.h::PVOID`, while the prior alias namespace prevented source parsing.
- 2026-11-01 15:50 UTC - Corrected the project type alias from `WinDef.h::PVOID` to `winnt.h::PVOID` and added a unit assertion. Force-native child run `224961` completed. Its Tempo trace `ca961b1aacf5a6ab0543f051f84707db` confirms the root received one six-parameter callee prototype; the root C output now has two parameters and forwards all six call arguments. The run used 8 instructions / 36 body bytes, took 361.8 ms in native decompilation and 500.3 ms end-to-end, with 41.0 ms input preparation. The import catalog miss cost 230.6 ms and was cached for subsequent work.
- 2026-11-01 15:52-16:04 UTC - Added conservative comparator handling for dotted source-header namespaces, the canonical `void_pointer` identity, source-level entrypoint-name differences, and a generated call through a verified one-instruction imported thunk. The thunk rewrite requires the oracle call-relationship edge, matching thunk address/name, exact indirect-JMP form, a generated wrapper that forwards every parameter unchanged, and matching caller argument counts. Tests reject wrappers with side effects or mismatched arity.
- 2026-11-01 16:00-16:06 UTC - Rechecked both affected functions in precise mode. `_local_unwind` scores 80.76% after verified thunk expansion; `FUN_141753776` scores 93.09% after entrypoint/type normalization and remains flagged for Ghidra's indirect-jump recovery warning. Manual review confirmed the root passes both original arguments, three zero values, and the stack context address represented as `axStackY_4d8`.
- 2026-11-01 16:06 UTC - Revisited `FUN_14053D338`, the lowest historical candidate at 13.69%. Oracle C types its vector input pointers as `float*`/`uint*`; generated C uses `undefined4` lanes. The saved High-Pcode response identifies the lane comparisons as `FLOAT_LESS` (`opcodeValue=43`), while the generated primitive alias is `std::uint32_t`. The matching High-Pcode action was present, but provider architecture setup omitted the processor-spec lane metadata needed to run it on 16-byte XMM values.
- 2026-11-01 16:22-16:32 UTC - Compared the target function's provider P-code and Ghidra High-Pcode. ReCode receives a 16-byte `LOAD`/`COPY` for `MOVAPS`, while Ghidra exposes four 4-byte loads and scalar float operations. Verified `x86-64.pspec` declares `vector_lane_sizes="1,2,4,8"` for XMM registers, `Architecture::decodeRegisterData` converts those into size-grouped lane masks, and the existing native `ActionLaneDivide` is already installed. The missing input was architecture metadata, not body-range coverage or action implementation.
- 2026-11-01 16:33-16:40 UTC - Added `RegisterDescription::vector_lane_sizes` for XMM0–XMM15 and applied grouped masks directly to native `Architecture::lanerecords` (no synthesized XML or project query). Added tests for declared XMM widths, malformed widths, and a MOVAPS→ADDSS integration case that compares High-Pcode with lane metadata enabled/disabled. Updated the decompiler README and Ghidra port evidence. Three incremental `build.bat decompiler --test --gtest_filter=...` invocations passed; all six registered CTest executables passed each time. Exact target regeneration and comparison remain pending until the rebuilt backend is launched.

- 2026-11-01 16:40-16:47 UTC - Rebuilt and relaunched the real migration host against the existing GTA5 project, then force-native regenerated `FUN_14053D338` and `FUN_1413F8054`. The generic precise comparator scored them 86.22% and 100.00%, respectively. Tempo confirmed XMM architecture preparation took 0.021/0.028 ms; native action pipelines took 15.1/9.6 ms and task execution took 686/297 ms.
- 2026-11-01 17:59-18:00 UTC - Investigated the 20.17% textual score for `FUN_1412B6590`. Parsed the Ghidra switch and generated target switch, read the selector/target tables from the explicit `GTA5.exe` program, and compared return values for inputs 0 through 100. All 101 values matched; inputs above 99 are rejected by the generated guard. This is a comparator blind spot for the lowered switch shape, not a confirmed behavior mismatch.

- 2026-11-01 18:02-18:20 UTC - Rechecked the 23,098-address historical low-score candidate set with the comparator version that preceded the newest normalizers. It processed 23,098 reports in 1,059.557 seconds (21.8 reports/s): 23,097 scored pairs, one separately classified expanded thunk, and no missing source or oracle C. Exact float scores put 19,618 below 70 and 3,220 below 50; these are a baseline only because the new normalizers were added during this scan.
- 2026-11-01 18:08-18:15 UTC - Added evidence-gated vtable-slot and conditional XMM-copy normalizers with negative tests. For `FUN_14049AC10`, exact `MOVAPS` load/store evidence and matching vtable slot offsets raised the precise score from 59.50% to 97.38%. The comparator unit suite passed 89 tests.
- 2026-11-01 18:18-18:24 UTC - Fixed expanded-thunk comparison to use the target's Ghidra report only when normalized oracle C tokens match the original thunk report. Added a Low-P-code-verified global-pointer initializer normalizer for label/import names versus numeric addresses. `FUN_141707558` rose from 57.71% to 100.00%; the comparator unit suite passed 92 tests.
- 2026-11-01 20:09-20:40 UTC - Started a fresh all-report comparator pass while force-regenerating the current sub-70 candidates. The pass reached 29,235/169,483 reports (17.3%) at the last snapshot, with 2,896 provisional sub-70 rows and one stale/missing-source row; the scan is not a final measurement because generated `.cpp` files are changing concurrently. Queue status showed 14 active workers and 724 pending tasks after 2,786 below-70 candidates had been admitted in bounded force-native batches. Three manually examined stale-artifact cases improved to 83.24%, 79.00%, and 100.00%.
- 2026-11-01 20:25-20:40 UTC - Grafana Tempo showed a 173-byte GTA5 body taking 7.33 s in `decompiler.request`, including 6.92 s in native metadata installation. One trace contained 45 serialized function-index lookups and 44 individual event reads (about 6.15 s total, with individual reads reaching 253 ms); the indexed SQLite selects themselves were under 1 ms. This measured queue bottleneck justified a bounded function-prototype batch query: expected to replace tens of per-function event hydrations with one indexed, at-most-64-entry event read, reducing this metadata stage by an estimated 4-12x based on existing 64-event batch traces. It retains only 64 compact prototype records plus the existing bounded event batch, adds no project-wide RAM index or persistent disk data, and uses the existing `(project_id, space, entry_key, entity_id)` entry index.
- 2026-11-01 20:34 UTC - The current failed-task page exposed a new force-native failure for `FUN_14014F2A4`: after three attempts the native `signmod2nopt` action exceeded its time budget. Its generated source was last modified on 2026-10-31, while the Ghidra report has a successful 785-instruction decompilation. A precise comparison of that stale source scored 64.64%; this is not the known function both tools fail to decompile and remains an open case.
- 2026-11-01 20:37-20:40 UTC - Implemented the bounded prototype metadata query and decompiler prefetch hook in the current worktree, with focused projection/provider test coverage. The 64-entry queue batches were accepted in nine sequential RPC calls (32 IDs each, final call 20; 12.9 s total). C: retained about 63.7 GB free. Build and focused validation are pending.

#### Continuation update — 2026-11-01 21:15 UTC

- The project-wide queue restart completed run 227761 after admitting 168 child attempts. It continued after per-function failures, then recorded an incomplete-source result. Two current-source functions remain missing; seven function tasks are failed.
- Force-native regeneration and explicit source republishing corrected FUN_140A30259. Its 4-byte body is one stack-indirect JMP, while its old disk artifact contained the 235-byte body of FUN_140CF2F10. The refreshed source forwards to that Ghidra-declared thunk target.
- The full scan is still in progress and has processed 69,443 of 169,483 oracle reports (41.0%). In that mixed-time prefix, 5,846/69,437 numeric comparisons are below 70%; one source is missing and one oracle is unscoreable. This is not a final score distribution.

- 2026-11-01 21:15-21:29 UTC - The full scan advanced to 78,424/169,483 reports (46.3%); its old-code prefix has 6,605/78,418 scores below 70%. Loki confirms `FUN_14014F2A4` hit the 120-second native deadline during `earlyremoval`; the associated Tempo payload lacks a span covering that interval. Force-regenerating four more tiny thunks corrected their stale source and raised their current scores above 70%.

- 2026-11-01 21:29-21:33 UTC - The mixed-time full scan advanced to 85,143/169,483 reports (50.2%); 7,662/85,137 scored rows are below 70. A bounded scan of its low-score rows identified 28 short Ghidra thunks whose old generated files were over 300 bytes. Force-native regeneration accepted all 28 IDs; a fresh precise comparison now scores all 28 at least 71.81% (mean 82.45%). The top three were manually checked against Ghidra's one-instruction `JMP [RSP-8]` body and indirect call; remaining token differences are argument/local naming and the generated `UNRECOVERED_JUMPTABLE` marker. The all-report scan still predates these publications and is not a final distribution.

- 2026-11-01 22:15 UTC - The active fast comparator pass reached 138,538/169,483 reports (81.7%). Of 138,516 scored rows, 14,917 are below 70%; 22 rows are currently unscored. The scan started while sources were being republished, so this is mixed-time triage only. C: had 70.87 GB free and the runner retained about 87 MB of working memory.
- 2026-11-01 22:16 UTC - Added experimental provider behavior for GZF roots whose return signature is absent: use an architecture-width unknown return hint and leave inputs open for native inference. Also treat a recovered generated `void` signature as a prior guess for callees. Added provider/assumption tests and began focused validation; no live regeneration has yet tested this change.

## Implementation Details

- The bounded stale-thunk candidate file at [`stale_tiny_thunk_refresh_candidates.jsonl`](../build/gta5-analysis-artifacts/stale_tiny_thunk_refresh_candidates.jsonl) yielded 28 candidate addresses. `taskQueue/enqueueFunctions` accepted all 28 with `forceNativeDecompilation=true` (0 unknown, 0 external); the precise comparator run [`refreshed_tiny_thunk_comparison.jsonl`](../build/gta5-analysis-artifacts/refreshed_tiny_thunk_comparison.jsonl) matched all 28, with no missing source or Ghidra failure and no score below 70. Three lowest-score cases (71.81%, 75.81%, 75.81%) share Ghidra low-P-code `BRANCHIND` from `RSP-8` and generated indirect-call output, while differing in signatures and placeholder/local names.

- The five stale tiny thunks `FUN_140CCEAAF`, `FUN_140D090E8`, `FUN_140CD8E35`, `FUN_140CB3110`, and `FUN_140A64B88` were force-regenerated through the durable queue. Their old `.cpp` files were 348-988 bytes despite 3-4 byte Ghidra thunk bodies; refreshed wrappers are 154-176 bytes. A read-only `function_current_by_entry(project_id, space, entry_key, entity_id)` lookup resolved `FUN_140CCEAAF` through the existing primary-key index with no project-wide scan.

- Created the isolated paired backend/frontend worktree under the repository's shared `wt/` root. The original dirty checkouts remain untouched; the frontend worktree has no source edits. Generated GTA5 function sources were intentionally refreshed in the external project.
- Updated [`decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm) so a direct terminal JMP discovered inside an unowned out-of-body block can be reported to the root `QueryFlowProvider` as `CALL_RETURN` when its target is an exact local function. The callee body is not inlined; the native pass preserves the direct child call while only adding bounded setup-stub instructions. Direct root branches continue to use the existing root-flow override; conditional transfers retain their branch/body semantics. `decompiler.cross_edge.recovery` records candidate, decoded-block, direct-tail-site, and budget counts.
- Added [`decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm) regression coverage for `root JMP -> unowned stub -> second unowned stub -> exact multi-range helper`. The test verifies one direct tail-call override, a direct helper call, no helper-body inlining, `return`, and no `halt_missing()`.
- The branch's existing implicit-XMM0 return-storage fix was validated and applied to the stale GTA5 artifact by force-native regeneration plus separate `republishGeneratedSource=true`.
- Updated [`compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py) with narrowly gated semantic normalizers: address-based `FUN_`/`func_0x` callee aliases; signed-zero branch inversion only with raw EAX sign-test evidence and terminating bodies; global 16-byte XMM stores only when oracle MOVAPS source/destination pairs match both C representations; mixed raw64/vector stack lanes; and typed pointer-return offsets only when a generated type header's `sizeof` assertion and the oracle LEA prove the same byte address.
- Updated [`data/README.md`](../tests/ghidra_analysis_oracle/data/README.md) to document the evidence requirements and conservative limits of these normalizers.
- Added `RecoveredStackRelayCallSite` and exact-byte stack-relay recognition in [`decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm). The cross-edge walker completes only when the immediately preceding decoded instruction is `48 8D 64 24 08` (`LEA RSP,[RSP+8]`) and the terminal indirect branch is `FF 64 24 F8` (`JMP qword ptr [RSP-8]`). It records that branch for a root-scoped call-return override and emits a bounded site-count attribute in the existing recovery span. This avoids converting unrelated `BRANCHIND` edges.
- Extended [`decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm) so one integration case covers both the existing nested direct tail-call chain and an unowned stack-relay indirect tail call. The latter asserts complete output without `halt_missing()` and verifies exactly one recognized stack-relay site.
- Captured disposable halt-source and queue request artifacts under ignored `build/gta5-analysis-artifacts/`; the three force-native request payloads are capped at the RPC limit of 500 IDs. Each ID was derived from the generated `FUN_{address}.cpp` path and checked against its corresponding Ghidra report before admission.
- Extended nested cross-edge recovery so a direct JMP to an exact local function remains a call even when it is not the final instruction in its recovered child's declared body range. Detection uses the already loaded, size-capped exact-child instruction snapshot; it adds no project-wide scan and runs only after the initial output contains `halt_missing()`.
- Extended the existing tail-stub integration test with a discontiguous child offcut, a later instruction in the same range, an unowned conditional continuation, and an exact local callee. The test asserts that the callee call survives, `halt_missing()` is absent, and telemetry reports one recovered direct tail-call site.
- Updated [`type_rendering.cppm`](../runtime/rpc/service/source/type_rendering.cppm) so the exact native canonical token `type.pdb.primitive.void_pointer` renders as the imported project type `winnt.h::PVOID`; the corresponding RPC unit test checks this identity.
- Added comparator normalizers and focused regressions in [`compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py) and [`test_compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py). They ignore only paired function-entry names and proven namespace/type spelling, and expand a local call only when its imported thunk and argument-forwarding body are independently verified by the matching Ghidra reports and generated source.
- The `_local_unwind` runtime fix is not a Ghidra-specific signature patch: the native child prototype was recovered from the durable generated thunk artifact after the source type alias became resolvable. Tempo confirms the root query supplied six callee parameters with one bounded callee lookup.
- Added preferred x86-64 SIMD lane sizes to [`decompiler.cppm`](../services/decompiler/src/decompiler.cppm) and mapped them to the native lane mask in [`decompiler_impl.cppm`](../services/decompiler/src/decompiler_impl.cppm). The path groups only the architecture's bounded register inventory; it bypasses XML parsing and adds no database scan or persistent output. Tests in [`decompiler_architecture_tests.cppm`](../services/decompiler/tests/decompiler_architecture_tests.cppm) cover XMM lane declarations and invalid values; [`decompiler_integration_tests.cppm`](../services/decompiler/tests/decompiler_integration_tests.cppm) proves High-Pcode changes when lane metadata is enabled and retains the scalar float inputs. README and Ghidra source compatibility evidence are updated.

- Added `normalize_verified_virtual_call_slot_aliases` and `normalize_verified_conditional_vector_copy_pair` to [`compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py). They require ordered slot matches, equal arguments, exact two-branch lane maps, and raw `MOVAPS` load/store evidence. Added positive and negative coverage in [`test_compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py); `FUN_14049AC10` now scores 97.38% precisely.
- Added target-report pairing for verified forwarded thunks and `normalize_verified_global_pointer_initializers`. The paired target report is accepted only when its normalized C body matches the original report; Low P-code must prove every pointer-table destination/value before label/import names can align with generated numeric addresses. This raises `FUN_141707558` from 57.71% to 100.00% without changing its generated source.
- Added `normalize_verified_forwarded_vector_pointer_call` to [`compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py). It follows exactly one local call-report link, reads only the linked signature, changes caller pointer types only for directly forwarded parameters whose child formals are pointers, and rewrites the first oracle call argument only when the caller passes a stack slot but generated source forwards parameter 1 and Low P-code proves RCX stays unmodified through the exact call. It retains at most 256 compact child signatures. The vector-lane normalizer now accepts both pointer-to-array declarator placements, explicit vector-pointer loads/call casts, and stack vectors used as child out-parameters; vector-pointer returns can align with either 4-byte or 8-byte oracle pointee types because the returned address is preserved.
- Added `generated_member_method_forwarder_matches_target` for expanded direct-JMP thunks whose generated wrapper uses a qualified `__thiscall` method name. It follows the address-derived target only when the wrapper is exactly `Owner::method(this); return;`, receiver owner, target method name, calling convention, and return type agree, and both source reads are at most 256 KiB. The existing source/report token-pair gate still requires the expanded Ghidra body to match the target report.
- Added positive and negative unit coverage for those declarators, casted loads, 8-byte pointer returns, evidence-backed child pointer inference, and RCX-clobber rejection in [`test_compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py). Updated the comparator [`README.md`](../tests/ghidra_analysis_oracle/data/README.md) with the evidence gates and the fixed signature-cache bound.
- Updated the comparator [`README.md`](../tests/ghidra_analysis_oracle/data/README.md) with the new evidence gates and limits.
- Added bounded [`FunctionPrototypeMetadata`](../core/contracts/project_query.cppm) lookup by exact entry address. The SQLite projection selects at most 64 entries in one address space through `function_current_by_entry`, hydrates them with `read_verified_events`, and returns only identity/name/namespace/external/no-return/signature fields. `QueryPrototypeProvider::prefetch` retains at most the current 64-entry page; `decompiler_impl.cppm` prefetches each page immediately before applying its prototypes, so large native-function sets do not accumulate in memory. Providers without the batch API retain the existing point-query fallback. Projection coverage checks duplicate entries, missing entries, deterministic same-entry selection, mixed address spaces, and the 64-entry bound; a provider regression exercises prefetched and recovered callee signatures.

- Extended the generic oracle comparator in [compare_decompilation.py](../tests/ghidra_analysis_oracle/data/compare_decompilation.py) to pair an exact generated forwarding thunk with its explicitly named Ghidra target when Ghidra's C output is only an unrecovered one-instruction stack-indirect jump stub. Pairing requires the reported Thunk flag, exact JMP [RSP-8] evidence, a stub-only Ghidra body, and a generated wrapper that forwards all parameters unchanged. It compares the target oracle/generated bodies and retains the unrecovered-control-flow flag for triage.
- Added positive and negative tests for this normalization in [test_compare_decompilation.py](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py). Positive coverage verifies the real comparison path selects the target report/source; negative coverage rejects a wrapper with an extra side effect.
- Re-decompiled and republished FUN_140A30259 in the live GTA5 project. Current instruction retrieval and the Grafana trace both show one 4-byte root instruction; the refreshed source is a direct call to FUN_140CF2F10. The comparator now scores this evidence-verified target pairing at 97.05%.

## Problems and Resolutions

- One direct `rpc-agent call` for `taskQueue/list` failed locally with `Invalid JSON primitive` because nested JSON quotes were stripped by PowerShell. The payload was moved to a UTF-8 file and the same request succeeded with `call-file`; no queue-service defect was involved.

- Loki logs place `FUN_14014F2A4` native-decompilation start and deadline failure 121.3 seconds apart and report 754,028,288 deadline polls; `earlyremoval` was active at `0x14014FB0A` (`CPUI_INDIRECT`). Tempo trace `37763d70d56097e65d349c8b0591fa63` has action spans totaling 2.87 seconds and no span covering the long interval. The timeout is confirmed, but its computational cause and the missing long-span telemetry remain unresolved.

- The old full-scan prefix reports stale scores for the five refreshed thunks because that process started before the sources were regenerated and loaded the older comparator. The current targeted run reports 100.00% (`140CCEAAF`), 98.54% (`140D090E8`), 89.60% (`140CD8E35`), 100.00% (`140CB3110`), and 83.18% (`140A64B88`). Refresh affected rows before using aggregate results.

- Both main checkouts contained pre-existing local modifications. The required worktree script created new branches from committed heads and did not copy those code changes; they remain untouched. No secrets are recorded.
- The fresh all-report generic comparator timed out after 2,400 seconds at 90,000/169,485 reports (about 38 reports/s). It was stopped by the configured timeout, not by a comparator exception; the partial 37 MB JSONL is retained under ignored `build/gta5-analysis-artifacts/`.
- The complete 12:28 fast-scan artifact and 12:38 exact-under-65 data predate final comparator changes. Current bounded rechecks cover only the historically low-score candidate set; high historical fast scores were not all rechecked under the final scorer.
- The launcher shell wrapper repeatedly returned `Unknown: ChildProcess.kill` even though the new host started. Each launch was verified by RPC discovery/status; the project marker selected reopen mode, so there was no second import. The task-created VS Code windows were closed gracefully before executable relinks; no user-owned Code window was closed.
- `function/reports/generate` still returns `-32602` (`functionIds must identify local functions in the active project`) for a function that `function/get` and `function/resolveAddress` resolve. `highPcode/get` previously returned an inconsistent one-operation graph for the tail root; this endpoint has not been revalidated after the final direct-call build.
- The cross-edge recursive-body experiment worsened textual scores and exposed jump-table artifacts; it was replaced with exact tail-call overrides. This avoided unbounded callee expansion and recovered direct calls.
- Historical precise low scores included vector functions whose generated types depended on XMM lane metadata. After adding the provider lane records and regenerating two examples, `FUN_14053D338` scores 86.22% and `FUN_1413F8054` scores 100%; `FUN_141533EAC` has not yet been rechecked under the updated build/scorer.
- `FUN_1412B6590` still scores 20.17% textually because ReCode emits the compiler-lowered selector/target-table switch while Ghidra emits a source-level switch on the input. I read both tables from the GTA5 program and mapped every input class: the generated function and oracle agree for inputs 0 through 100, and all inputs above 99 take the generated guard default. This is evidence of a comparator blind spot for this function, not a confirmed decompiler semantic defect; a general normalizer remains unimplemented.
- `FUN_143B8F13A` now scores 71.11%, with raw `TEST EAX,EAX`/`JS` proving the inverted signed branch and listing data symbol `DAT_141786C50` labeled `CoUninitialize`. The comparator normalization uses that raw-instruction evidence; the code's two return branches are kept intact.
- A comparator lane-bound regression was caught when the raw64 vector normalizer tried to access a nonexistent third 64-bit lane. The normalizer now bounds lane reads and leaves unsupported mixed-width cases unchanged; a unit test covers the fallback.
- An `rpc` relink initially failed in 0.293 s with Windows access-denied errors because a task-created backend still held `recode-backend.exe` and `abseil_dll.dll`. Closing the project and its private VS Code window released the handles; the next relink passed.
- Earlier tests exposed and resolved PowerShell relative-path usage, `PcodeSequence.operations`, a C++ storage-address conversion, and fixture memory/range assumptions. The final direct-tail and XMM tests pass.
- The first cross-edge implementation could not recover stack-based indirect continuation thunks because it rejected all `indirect_branch` instructions. The exact GTA5 examples share a verifiable adjacent stack-restore/stack-indirect-jump encoding. Recovery now accepts only that byte-proven terminal pattern; the new focused integration test passed. Runtime regeneration of representative GTA5 roots has not yet run against the rebuilt host.
- The generated GTA5 tree still contains 1,352 `halt_missing()` sources after earlier batches. Oracle inspection found usable Ghidra C for 1,351 and one explicit Ghidra decompilation failure (`FUN_14069A0B0`). All 1,351 usable-oracle functions are staged for fresh force-native attempts after the current runtime rebuild; until those finish, the scan count is not evidence that they are still failing under the new fix.
- Four early runs of the expanded nested-call regression did not pass. The first fixture had a body byte with no decoder case. Later versions either emitted no initial `halt_missing()` (so the deliberately gated recovery correctly did not run) or placed the tail-call block in an unreachable offcut. Connecting the root through an unowned conditional stub and the exact child entry to its offcut produced the reachable cross-edge scenario; the fifth focused run passed.
- Grafana Tempo correlated the two current GTA5 runs with recovery spans: entries `0x1413AC610` and `0x1413AC72C` each reported `initial_missing_halt=true`, one attempted/recovered root target, one nested function scan (38 instructions), zero nested-function edges, zero direct-tail-call sites, and zero unresolved edges. This isolated the missed non-terminal child JMP rather than an RPC body-range omission.
- The `PVOID` alias issue was a namespace lookup mismatch: the live descriptor places `PVOID` in `winnt.h`, not `WinDef.h`. Correcting this made the persisted imported thunk signature resolvable by the root provider. The remaining `_local_unwind` score gap is mostly stack-storage spelling and narrowed pointer types; no argument or call-target mismatch remained on manual review.
- Grafana identified repeated serialized per-address function-event hydration inside prototype installation as a multi-second decompilation cost. The bounded batch query/prefetch fix is implemented but not yet compiled or measured on the live GTA5 backend. A separate candidate, `FUN_14014F2A4`, repeatedly exceeded the `signmod2nopt` action time budget even though Ghidra's report contains a complete decompilation; its stale source still scores 64.64% and requires a focused retry/root-cause investigation.
- `FUN_14053D338` is not safe to normalize as a cosmetic vector difference. Its generated source compares 32-bit `undefined4`/`std::uint32_t` lanes, while its High-PCode contains `FLOAT_LESS` operations and Ghidra uses float lanes. A focused reproduction, decompiler fix, and regression test are still outstanding.

- `FUN_14049AC10` and `FUN_141707558` looked severely different under token scoring, but their lowered vector/vtable form and expanded-thunk/global-pointer spelling were representation differences. Raw instruction and Low-P-code checks proved the corresponding operations, and conservative normalizers raised their scores to 97.38% and 100.00%. The remaining `FUN_1412B6590` low score is still not normalized because current reports do not include its table bytes.
- One candidate-summary helper initially attempted to compare an unscored `None` thunk score with 70 and raised `TypeError`; filtering unscored statuses fixed the count. An exploratory token-dump command exceeded its 10-second shell yield without usable output and was replaced with a bounded canonical-token inspection. PowerShell-only command errors (`Get-Date -AsUTC` and piping to `tail`) were rerun using the UTC clock tool and `Select-Object`; no source state was affected.

- The first whole-scan progress snapshot used the pre-update comparator and pre-republish source for FUN_140A30259. Keep that JSONL as mixed-time evidence; its score for this function is obsolete and a final/targeted refresh is required.
- Ghidra decompilation failures are not limited to the previously recorded FUN_14069A0B0. FUN_1411E39A4 also has a Ghidra failure report and no generated source. FUN_14069A0B0 has only Ghidra's “Flow exceeded maximum allowable instructions” error and its ReCode source contains 23 halt_missing() calls. The stated single exception is therefore ambiguous until these two cases are classified against the user's intent; neither contributes a usable oracle score.
- Four persistent function-task failures (FUN_14133CDE3, FUN_14133AEAD, FUN_14133AE9C, FUN_14133AAD4) have usable Ghidra C but only short generated stubs after body-range recovery/constructor errors. They remain required fixes.
- A new force-native attempt for FUN_14014F2A4 failed again after about 122 seconds, this time during earlyremoval (previous runs failed during termorder). The body range itself is complete: 785 instructions across 3,104 bytes. All 13 local call targets match between oracle and generated C, but precise similarity is 64.64%, so the remaining issue requires statement-level review rather than a cosmetic type rewrite.

## Validation

- Live `taskQueue/status` reported 169,485 eligible functions, 2 still missing current source, 7 failed tasks, and zero active/pending workers after the 28-ID refresh admission. A targeted `taskQueue/list` check confirmed the first refreshed task completed. The first direct CLI attempt failed before backend handling because PowerShell stripped embedded JSON quotes; retrying with `call-file` succeeded.
- `python tests/ghidra_analysis_oracle/data/compare_decompilation.py --reports-root C:\RE\re\tests\ghidra_analysis_oracle\data\report\gta5 --source-root C:\RE\projects\gta5\recode --addresses-file build/gta5-analysis-artifacts/refreshed_thunk_addresses.txt --precise --top 40 --show-diff 0 --progress-every 0 --output-jsonl build/gta5-analysis-artifacts/refreshed_tiny_thunk_comparison.jsonl` - passed for 28/28; 8.665 s comparator elapsed (9.212 s command wrapper), mean 82.45%, minimum 71.81%. A precise top-three manual review took 9.072 s comparator elapsed (9.680 s wrapper).
- The full older scan JSONL reached 85,143/169,483 rows (50.2%), with 7,662/85,137 scored rows below 70 and one missing source/one Ghidra failure in the prefix. The scan was started before these refreshes and remains a mixed-time measurement.
- No backend source was changed in this continuation, so no build or backend unit suite was repeated; targeted Ghidra comparisons and live queue state were used to validate the source refresh. C: had approximately 58.2 GiB free.

- `git diff --check` passed with standard LF-to-CRLF notices. The ongoing scan JSONL is 30.52 MiB; C: had 58.3 GiB free at the latest check.

- `taskQueue/enqueueFunctions` accepted and completed force-native regeneration for five functions. `function/resolveAddress` confirmed `FUN_140CCEAAF` owns the 4-byte thunk body and maps to Ghidra target `FUN_140cdc41c`. The current comparator scored the five refreshed functions 83.18-100.00%; `FUN_140CCEAAF` rose from the mixed-time score of 4.43% to 100.00%.

- `scripts\show_project_paths.bat` - passed; reported the expected backend and sibling frontend checkouts.
- `scripts\create_agent_worktree.bat gta5-semantic-parity` - created the backend/frontend pair. Both new checkouts were clean at creation.
- `python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py` - final run passed 39/39 tests in 0.178 s.
- The fresh all-report comparator with `--progress-every 10000` timed out after 2,400 s at 90,000/169,485 reports; the output is incomplete and not used as final coverage.
- The current fast candidate recheck covered 23,350 historical sub-70 addresses; 23,098 were numerically below 70, with no missing source/oracle rows in that address set.
- Four token-balanced precise shards covered all 23,098 current fast-low candidates. They returned 23,098 matched rows; 7,313 precise scores were below 70 and 1,110 below 50. The unscoreable fast-high set was not rechecked precisely.
- Targeted precise results after force-native regeneration and source republishing: `FUN_143BAF5FF` 98.55%, `FUN_143C0C2F7` 95.73%, `FUN_1407B1FB8` 100%, `FUN_143B8F13A` 71.11%, and `FUN_140374108` 77.38%. Semantic normalizer spot results: `FUN_14057E250` 100%, `FUN_140525214` 100%, `FUN_1402D40C4` 91.73%; `FUN_1413F8054` now scores 100.00% after regeneration; `FUN_14053D338` now scores 86.22%; `FUN_1412B6590` remains 20.17% textually but has a verified equivalent table-dispatch mapping.
- `.[0mbuild.bat decompiler --test --gtest_filter=DecompilerServiceProvider.PreservesExactChildCallAcrossTailStubs` - passed; final direct-tail wrapper 26.09 s, selected case 0.15 s, all six CTest entries passed (other five executables had no matching test cases).
- `.[0mbuild.bat decompiler --test --gtest_filter=DecompilerExamples.X64ProviderPrototypeRecoversImplicitXmmReturnStorage` - passed; selected test 2.45 s.
- `.[0mbuild.bat rpc` - final backend relink passed in 130.42 s with `CMAKE_BUILD_PARALLEL_LEVEL=2`.
- `pnpm run dev:extension:real:migration:gta5` was run after the final backend build; the shell wrapper again returned `Unknown: ChildProcess.kill`. RPC discovery and `project/status` confirmed the new host opened the existing GTA5 project and was ready.
- Grafana Tempo searches on the final direct-tail runs found `decompiler.cross_edge.recovery` spans with one direct tail-call site for root, epilogue, and discontiguous child. Their correlated trace is `de95b8e7f0d007c8b9c5efecbb5943a1`; span durations were approximately 90.7, 116.8, and 140.5 ms.
- Loki's first host startup record reported `global_level_source=dotenv`, `component_levels_source=dotenv`, and minimum `TRACE`. The rebuilt executable-adjacent `.env` also contains `RECODE_LOG_LEVEL=TRACE`, `RECODE_DISABLE_TELEMETRY=0`, and TRACE component overrides; current RPC/Tempo operations remain visible.
- Runtime `instructions/get` confirmed the exact five-instruction `FUN_143BAF5FF` body and exact 17-instruction `FUN_140374108` body. The latter's regenerated high-Pcode includes the XMM0 return path rather than the stale pointer return.
- Raw Ghidra reads of `FUN_1412B6590`'s 100-byte selector table and 24-entry target table, combined with parsed oracle/generated return cases, checked all 101 input values from 0 through 100 with zero mismatches; inputs >99 are rejected by the generated unsigned guard. The generic comparator still under-scores this source-level-vs-lowered-switch pattern.
- `build.bat decompiler --test --gtest_filter=DecompilerServiceProvider.PreservesExactChildCallAcrossTailStubs` - passed after the stack-relay change; focused GoogleTest case passed in 0.27 s. CTest launched six registered executables, all passed; only the filtered decompiler integration test matched.
- `python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py` - passed 45/45 in 0.520 s after the nested-offset, indexed-vector, and global-table evidence normalizers.
- `rg -l 'halt_missing\(\)' C:\RE\projects\gta5\recode --glob '*.cpp'` - completed in about 30 s and found 1,352 source files. Matching Ghidra reports were checked; 1,351 contain usable decompiled C and one is the known Ghidra failure. Three force-native JSON batches were prepared; admission/republish awaits the running backend build.
- `pnpm run dev:extension:real:migration:gta5` - in progress at this report update. Its frontend build passed in 1.81 s. Its backend RPC rebuild had reached 172/197 steps after roughly two minutes; no runtime-ready claim is made yet.
- `git diff --check` passed with only Git's standard LF-to-CRLF warning. No format/static-analysis tool or full project test suite was run.
- `taskQueue/enqueueFunctions` admitted force-native reruns for `function-5389338128` (`0x1413AC610`) and `function-5389338412` (`0x1413AC72C`): accepted 2, unknown 0, external skipped 0. This was before the just-added nested direct-JMP fix and is baseline evidence, not post-fix validation. Tempo trace `ebf629cfe9d93b2c8cf64632e3f13fdd` shows both `decompiler.cross_edge.recovery` spans at about 127 ms; each nested scan covered 38 instructions. Worker spans report about 1.2 s native decompilation per function and 0.41 s source publication.
- `build.bat decompiler --test --gtest_filter=DecompilerServiceProvider.PreservesExactChildCallAcrossTailStubs` - run 5 times while shaping the regression; the first 4 failed on fixture setup as detailed above, and the fifth passed. Final wrapper duration was 15.11 s; the selected test passed in 0.09 s and all six registered CTest executables passed (only the filtered integration case matched in `decompiler_tests`).
- `CMAKE_BUILD_PARALLEL_LEVEL=2 .\build.bat rpc --test --gtest_filter=RuntimeRpcTypeRendering.ResolvesCanonicalTypeIdentityTokensFromSource` - first attempt failed in about 2.5 minutes with `LNK1104` while a parallel Windows module object was still being produced; the retry passed all 3 registered CTest executables in about 3.5 minutes. Existing module-location/C4834 warnings were non-fatal.
- `pnpm run dev:extension:real:migration:gta5` - the later rebuild/launch succeeded; RPC discovery confirmed the ready host. It reopened the existing project rather than importing the archive again.
- Runtime `type/get` for `ghidra.type.360287970189639718` identified `PVOID` in `winnt.h`, with a pointer-to-void target. Runtime `decompiler/get` returned the regenerated `_local_unwind` body with 2 parameters and a 6-argument thunk call.
- `taskQueue/runs` confirmed force-native child run `224961` completed for `_local_unwind`. Tempo trace `ca961b1aacf5a6ab0543f051f84707db` correlates its `taskQueue/enqueueFunctions` admission; native child spans use operation ID `op_3016383a2c18e487810f2fa44ea556d9`. It reports `instruction_count=8`, `body_byte_count=36`, `callee_query_count=1`, `supplied_count=1`, `parameter_count=6`, `input_prepare_elapsed_us=41047`, and `native_decompilation_elapsed_us=361811`.
- `python -m unittest discover -s tests\ghidra_analysis_oracle\data -p test_compare_decompilation.py` - passed 85/85 tests in 0.390 s after the new namespace, canonical pointer, entrypoint-name, and imported-thunk cases.
- Precise comparison with the generic comparator and oracle reports in the main checkout: `FUN_14171F5B0` 80.76% (41 oracle / 43 generated tokens), and `FUN_141753776` 93.09% (Ghidra warning: indirect-jump control flow not recovered). Each targeted precise run took about 7.5 s. These two checks do not constitute a fresh full-project scan.
- The historical semantic candidate data still covers 23,098 previously fast-low functions, with 7,313 below 70% and 1,110 below 50% in the last complete precise shard set. Those scores predate the newest generic normalizers and the latest targeted fixes; a new 169,485-function scan has not yet been completed.
- `build.bat decompiler --test --gtest_filter=ArchitectureContexts.DeclaresX64XmmLaneWidths:DecompilerExamples.X64ProviderArchitectureSplitsPackedLoadForScalarFloatUse` - passed in about 79 s on the first build and 15.0 s on the incremental rerun; all six registered CTest executables passed both times. The exact filtered MOVAPS/ADDSS GoogleTest was then run directly and passed 1/1 in 0.112 s; it asserts High-Pcode differs when lane metadata is removed.
- `build.bat decompiler --test --gtest_filter=ArchitectureProviders.RejectsInvalidVectorLaneWidths` - passed in about 30 s including incremental frontend/test build; all six CTest executables passed. It rejects zero-, full-width-, and oversized-lane descriptions.
- The native lane fix was validated on fresh GTA5 artifacts: `FUN_14053D338` scored 86.22% and `FUN_1413F8054` scored 100.00%. Grafana Tempo for both runs showed correct 16-byte XMM provider setup, 46/28 instructions respectively, native action pipeline times of 15.1/9.6 ms, and end-to-end task times of 686/297 ms. The migration reused the existing project; no large outputs were generated.
- `git diff --check` passed after the current edits. C: had about 54.4 GiB free; no disposable task artifacts were deleted during this continuation.

- `python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py` - final run passed 92/92 in 0.417 s after the vtable, XMM-copy, target-report, and pointer-initializer normalizers.
- Precise comparison of `FUN_14049AC10` - passed at 97.38% (193 oracle / 224 generated raw tokens before pair normalization); `FUN_141707558` - passed at 100.00% after verified target-report pairing and Low-P-code pointer initialization normalization. Their CLI summaries were rechecked after fixing top-diff output to use the same effective target report as the score.
- Candidate recheck `build/gta5-analysis-artifacts/2026-11-01_1802_semantic_candidate_recheck.jsonl` - 23,098 requested reports, 23,097 scored, one `ghidra_thunk_expanded` (`0x140406D60`), no missing source/oracle rows, 19,618 strict float scores below 70 and 3,220 below 50. It ran before the latest normalizers and is not current final coverage.
- `git diff --check` passed before the latest global-pointer normalizer edits; rerun after those edits is pending. The C: volume had about 64.5 GiB free after the scan; retained scan output is about 9 MiB.
- `python -m unittest test_compare_decompilation.VectorLaneNormalizationTest.test_name_after_array_declarator_and_casted_vector_load_match_scalar_pointer test_compare_decompilation.VectorLaneNormalizationTest.test_vector_pointer_return_matches_eight_byte_oracle_pointer test_compare_decompilation.VerifiedForwardedVectorPointerCallNormalizationTest` - final focused run passed 4/4 in 0.018 s. An earlier run failed one assertion because the expected score was 95% while the safe normalization scored 80.47%; the assertion was corrected to a 75% regression floor, with pointer return type also asserted directly.
- `python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py` - passed 96/96 in 0.398 s after the forwarded-vector and declarator changes.
- Exact comparison of `FUN_141244FF4` began at 29.46%. After following its linked callee prototype and caller Low-P-code evidence, the comparator normalized the stale Ghidra call argument/types and flattened generated vector lanes; adding the matching pointer-return spelling brought precise similarity to 73.11% (243 oracle / 219 generated tokens). Manual body review confirms the four-lane sum is passed to the helper and all four output lanes subtract the matching product; this is no longer a below-70 candidate.
- Exact comparisons of the freshly regenerated stack-relay functions remain `FUN_143BF4789` 86.50% and `FUN_142FF25D4` 80.89%; their outputs contain no `halt_missing()` and their Grafana traces show 4 and 2 verified root stack-relay overrides, respectively.
- Started a fresh fast-shingle pass over all 23,098 historical low-score candidate addresses using `build/gta5-analysis-artifacts/2026-11-02_post_forwarding_candidate_addresses.txt`; the comparator indexed 23,098 sources in 2.40 s and the per-address JSONL result is still running at this report update. C: had 63.85 GiB free before the pass. This is a bounded candidate recheck, not the required fresh 169,485-function pass.
- `git diff --check` passed after the new comparator and tests; output contained only Git's standard LF-to-CRLF warnings.
- `python -m unittest test_compare_decompilation.GeneratedMemberThunkExpansionTest` - passed 1/1 in 0.052 s. The full comparator suite then passed 97/97 in 0.922 s after all thunk-forwarding additions.
- Precise comparison of `FUN_140406D60` changed from `ghidra_thunk_expanded` with no score to 72.91% after the comparator proved its member-method forwarding call matched the address-derived target. The target report's expanded C body matches the original thunk report; the target generated function has 116 oracle / 80 generated tokens and the same 72.91% precise score.
- The historical 23,098-address pass reached 20,000/23,098 at 21.0 reports/s after 953.7 seconds (19:27:22 UTC); all processed reports matched generated sources and usable Ghidra C, with zero missing rows. This pass loaded the older comparator revision and remains a fast shortlist only.
- Exact comparison showed the fast scorer can produce false low outliers when a precise-only semantic proof is skipped: `FUN_1408C2E58` scored 13.60% in fast mode but 100.00% with the verified copy-loop proof. The bounded Low-P-code-checked copy proof is now also available to fast scans; its regression test confirms fast and precise views share the same canonical byte-copy result.
- `FUN_14034B6F0` now scores 76.57% precise after report-verified SIMD/global-lane normalization. `FUN_1412AE334` scored 27.05% precise initially; matching 16-byte generated vector-pointer indexes to the oracle's 8-byte pointer stride raised it to 47.53%. Manual review found its major parameter offsets and helper-call targets match by byte address, while vector locals/calls remain unnormalized. It is an outstanding comparator case, not yet a confirmed decompiler behavior bug.
- `python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py` - passed 102/102 in 0.731 s after the fast copy proof and vector-pointer stride coverage. `git diff --check` passed; only standard Git LF-to-CRLF warnings were emitted.
- Added `normalize_verified_vector_pointer_stack_layout` to the generic comparator. It requires complete Low-P-code, a MOVAPS load through the matching argument register, and complete oracle stack-slot coverage before rewriting 16-byte vector stack transfers and vector-array strides into byte-addressed scalar slots. The regression covers a parameter vector load, pointer alias, helper-call address, and vector store; the rejection test checks missing instruction coverage and the wrong argument register.
- Exact `FUN_1412AE334` rose from 27.05% to 89.51% after the vector stack-layout proof. The normalized pair has 1,717 oracle tokens and 1,656 generated tokens. The prior manual review confirmed the oracle's qword indexing and generated 16-byte indexing resolve to the same byte addresses.
- The historical fast shortlist completed 23,098 requested addresses in 1,133.107 s (20.38 reports/s), with 23,097 matched, one Ghidra-expanded thunk without a numeric score, and zero missing sources or Ghidra C. Its mean fast score was 63.77%; this is a screening score, not current exact parity coverage.
- A new 23,098-address fast pass using the latest copy and vector-layout normalizers started at 19:34:18 UTC and writes to `build/gta5-analysis-artifacts/2026-11-02_post_vector_layout_candidate_recheck.jsonl`. It is ongoing at this report update.
- `python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py` - passed 104/104 in 0.730 s after the vector stack-layout normalizer. `git diff --check` passed with only standard Git LF-to-CRLF warnings.

Additional validation at 19:45 UTC:

- `python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py` - passed 106/106 in 0.783 s after the verified `this`-vector lane/stack normalizer.
- Precise comparison of `FUN_140657C98` is now 100.00% (77/77 normalized tokens). The report's MOVAPS/SUBPS operands and asserted `phBoundCylinder::phBound_data` field layout match the generated lane reads and stack writes; focused positive/rejection regressions cover the proof gates.
- `FUN_140D513A4` still scores 38.09% precisely. Its report lists the complete byte-selector comparisons and global MOVAPS loads. Source review shows the same selector-to-global groups for inputs 0–31, the same 16-byte default copy, and the same output-pointer return. This is likely scalar-versus-vector/CFG comparison noise, pending an exhaustive check; it is not counted as resolved yet.
- The updated fast pass `build/gta5-analysis-artifacts/2026-11-02_post_vector_layout_candidate_recheck.jsonl` was still running; at the final read it had 17,656 complete rows, all `compared`, with no missing source or Ghidra code. The runner had emitted 15,000 rows at 24.7 reports/s. This is only the historical low-score shortlist, not the full 169,485-function validation.
- `git diff --check` remains to be rerun after the current turn's report update.

Current continuation validation at 20:40 UTC:

- Full comparator command: `python tests/ghidra_analysis_oracle/data/compare_decompilation.py --reports-root C:\RE\re\tests\ghidra_analysis_oracle\data\report\gta5 --source-root C:\RE\projects\gta5\recode --top 250 --show-diff 0 --progress-every 5000 --output-jsonl build/gta5-analysis-artifacts/2026-11-02_full_gta5_similarity_recheck.jsonl`; ongoing at 29,235 rows. The live source tree changes during this run, so restart a clean full scan after the queue settles.
- `taskQueue/status` at 20:39 UTC reports 14 active workers, 724 pending and 14 running; the project-wide coordinator itself remains completed and the selected force-native reruns are draining.
- `taskQueue/list` with `{"status":"failed","limit":20}` exposed the `FUN_14014F2A4` timeout; precise comparison with `--addresses-file build/gta5-analysis-artifacts/single_failed_address.txt --precise --show-diff 20` completed in 24.624 s and scored its current stale `.cpp` at 64.64% (5,967 oracle vs. 4,169 generated tokens).
- `taskQueue/enqueueFunctions` accepted nine sequential batches totaling 276 additional low-score candidates; no ID was reported unknown or external. Total admitted force-native candidates are 2,786 (2,510 first pass plus 276 new scan deltas), excluding the three manual sample reruns.
- `git diff --check` passed after the batched-prototype edits; only standard Git LF-to-CRLF warnings were emitted. C++ build/tests and live performance validation are pending.

- Focused comparator regression: python test_compare_decompilation.py -k VerifiedUnrecoveredIndirectThunkComparisonTest — 2/2 passed; test execution took 0.236 s.
- Python syntax validation: python -m py_compile compare_decompilation.py test_compare_decompilation.py — passed.
- Full comparator suite: python test_compare_decompilation.py — 115/115 passed in 0.834 s.
- Targeted FUN_140A30259 comparison before correction scored 2.61%; after force-native generation, source republishing, and verified thunk-target pairing it scored 97.05%. Results are under build/gta5-analysis-artifacts/.
- Targeted FUN_14014F2A4 results before retry: fast 68.09%; precise 64.64% (5,967 Ghidra tokens versus 4,169 generated). The retry failed at earlyremoval, so these scores still describe the older materialized source.
- Grafana Tempo trace c42e98420ef9ccc5916a0c98cdcbe73b for FUN_140A30259 reports a 4-byte/one-instruction root body, a 235-byte/52-instruction child body for FUN_140CF2F10, and successful source publication. This confirms the body-range input and target relationship used by the comparator.
- Live taskQueue/status after coordinator run 227761: 169,485 eligible, 2 pending-current-source functions, 7 failed tasks, zero active workers; the coordinator itself completed with scan_complete_with_incomplete_functions. The subsequently re-enqueued FUN_14014F2A4 task failed again, with the last error naming earlyremoval.
- The full comparator JSONL 2026-11-02_full_gta5_similarity_recheck.jsonl was at 69,443/169,483 rows (41.0%) at 21:14 UTC. It began before the latest source/comparator changes, so its prefix is mixed-time and cannot certify the updated 70% target.
- git diff --check passed; only standard LF-to-CRLF warnings were emitted.

## Performance and Process Reflection

- From 21:29 to 21:33 UTC, this continuation used about 3 minutes wall time. Candidate parsing and queue admission took under 2 seconds; the 28-function precise comparator took 9.212 seconds end-to-end and the top-three precise recheck took 9.680 seconds. Read-only SQLite schema/event lookups and progress counting took under 3 seconds combined. Manual review/report work used an estimated 1 minute; the full scan ran concurrently. One malformed direct RPC CLI request failed in under 1 second and was corrected with `call-file`. No code edits, backend build, or tests were needed in this source-refresh-only slice; no agents/worktree conflicts occurred.

- From 21:15 to 21:29 UTC, this continuation used about 14 minutes wall time. The all-report scan overlapped the interval and advanced by 8,981 reports (about 13.6 reports/s), growing about 3.5 MiB. Five force-native thunk refreshes took a few seconds of RPC time; their targeted comparison took 9.359 s. The focused two-test comparator run took 0.131 s; its first 10-second tool yield returned partial output, so it was rerun synchronously with a 30-second bound. Manual review and Grafana correlation used an estimated 7 minutes, report/status work and indexed SQLite query-plan inspection about 3 minutes. No source code changed in this slice, so no backend build or C++ tests were repeated. The read-only SQLite lookup used the existing composite entry index and retained no data in memory. No worktree conflicts or parallel agents occurred.

From 19:34:48 to 19:45:17 UTC, this continuation used about 10 minutes 29 seconds wall time. The updated 23,098-address fast pass continued concurrently; at the final check its JSONL file contained 17,656 complete rows, all `compared`, with no missing generated source or Ghidra C. The runner's latest printed milestone was 15,000 rows at 607.2 seconds. The 106-test comparator suite took 0.783 seconds; precise comparisons took 7.607 seconds for `FUN_140D513A4` and about 7.6 seconds for `FUN_140657C98`. About 4 minutes went to reviewing the new low-score function and its report/Low-P-code, about 2 minutes to status/report maintenance, and the remaining foreground time overlapped with the candidate pass and short command/tool coordination. Three ephemeral harness setup attempts failed in under one second each: a Python dynamic-import registration issue, a `%`-formatted template issue, and a C++ stub mismatch with Ghidra's overlapping aliases/vector-pointer output. The temporary harness directory was automatically removed. No backend rebuild, migration, or backend suite was run because the latest code changes remain comparator-only.

At 2026-11-01 18:24:47 UTC, 16 h 32 min 38 s of wall time had elapsed since the recorded task start; this is not hands-on time. From 18:02 to 18:20 UTC the bounded 23,098-address scan consumed 1,059.557 seconds at 21.8 reports/s. It ran concurrently with investigation and code edits, so exact hands-on time is unavailable. Precise candidate comparisons took 7.4 seconds each. The final 92-test comparator suite took 0.417 seconds of test time (0.69 seconds wrapper time). A prior 89-test run took 0.699 seconds.

The first candidate summary failed in under one second because a thunk status had no numeric score; the corrected status-aware summary succeeded. An exploratory token-dump command did not return usable output within the default 10-second yield; the narrowed canonical inspection completed in under one second. No full backend suite or migration was needed in this comparator-only slice. No agents, worktree conflicts, or frontend edits occurred. The scan retained about 9 MiB of JSONL under ignored `build/`; C: had about 63.6 GiB free at the latest check. The fast candidate CLI comparison took 9.15 seconds and confirmed the verified copy normalizer raises `FUN_1408C2E58` from a false low to 100%; two precise runs of `FUN_1412AE334` took 8.24 and 8.55 seconds and raised it from 27.05% to 47.53% after the vector-index stride edit. The full Python suite took 0.731 seconds. Next, finish the historical shortlist, normalize the remaining vector-stack representation for real candidates, and rerun the affected comparisons.

From the 19:02 UTC status request to the 19:11 UTC report update, this continuation used about 9 minutes wall time (estimate: 4 minutes manual/source investigation, 3 minutes editing, less than 1 minute on Python validation, and about 30 seconds waiting for the candidate scan to initialize; the remainder was report and status work). The final 96-test Python suite took 0.398 s. The latest precise candidate comparison took 7.376 s; one earlier three-test run took 0.017 s and failed only because its expected threshold was too high. No backend build was repeated because the new edits are limited to the offline Python comparator and its tests. The new candidate scan is running asynchronously because the Windows command runner returns a session after its 30-second synchronous yield; its output is bounded to one JSONL row per requested address.

By 19:16:59 UTC, the same continuation had used about 14 minutes 27 seconds total wall time. The 23,098-candidate pass was at 5,000 rows after 246.5 seconds (20.3 reports/s); this elapsed time overlaps manual investigation and implementation, so it is not additional hands-on time. The exact comparison commands took 7.376 s for `FUN_141244FF4` and 12.44 s for expanded `FUN_140406D60`; the complete 97-test suite took 0.922 s. Investigation and source edits took an estimated 8 minutes combined, test/CLI waiting about 20 seconds excluding the overlapping background pass, and the remaining time was report/status/tool coordination. No backend build was needed because the latest edits are comparator-only.

The 169,485-function scan and full backend suite remain outstanding. Historical below-70 precise counts are not current after the new normalizers. `FUN_1412B6590` remains a documented comparator blind spot until the dispatch table values are available in reusable report evidence or another bounded evidence source.

From 19:16:59 to 19:34:48 UTC, this continuation used 17 minutes 49 seconds wall time. The older 23,098-candidate scan completed in 1,133 seconds while manual review, edits, and short validations overlapped; it was not hands-on time. The new vector-layout helper and tests took an estimated 8 minutes of investigation/editing, the full 104-test suite took 0.730 seconds, and the exact `FUN_1412AE334` comparison took 7.599 seconds. A new updated fast pass was started asynchronously because its expected duration is about 19 minutes; it writes one bounded JSONL result per address and is meant to run alongside continued candidate review. No backend tests or migration were run in this comparator-only update.

From 19:45 to 20:40 UTC, this continuation used about 55 minutes wall time. The all-report comparator overlapped most of that duration and reached 29,235/169,483 rows at about 18 reports/s; it is not hands-on time. Queue-throughput and Tempo investigation took an estimated 12 minutes, the bounded prototype-query implementation and two focused test additions took an estimated 15 minutes, and the precise `FUN_14014F2A4` comparison took 24.624 s. Nine sequential 32-ID RPC admissions took 12.9 s total; no RPC exceeded the agent shell's 30-second command cap. A focused backend build/test and any migration/restart were intentionally deferred to avoid interrupting the active 14-worker force-native queue. The performance estimate is based on 44 single-event reads totaling 6.15 s versus existing 64-event batch reads taking approximately 0.08-0.50 s; the code change has not yet been validated. C: had about 63.7 GB free and the mixed-time scan JSONL remained about 12 MB under ignored `build/`. No subagents, worktree conflicts, or frontend edits occurred.
- From 20:40 to 21:15 UTC, this continuation used about 35 minutes wall time. The all-report scan ran concurrently for nearly the full interval and advanced from 29,235 to 69,443 rows; this is elapsed time, not hands-on time. Queue recovery checks, the stale-thunk investigation, and the Tempo trace review used an estimated 12 minutes; the comparator edit and tests used about 7 minutes; targeted comparisons took 16.5 seconds for FUN_140A30259 and 16.3 seconds for precise FUN_14014F2A4. The targeted native retry used roughly 122 seconds before failing and was not repeated again in this interval. The scan JSONL grew from about 12 MiB to 27 MiB; C: still had about 63 GB free. No backend relink or full backend suite was repeated because this slice changed only the offline comparator; the already rebuilt live backend was used for bounded runtime checks.

### 2026-11-01 23:00 UTC continuation

#### Execution Timeline

- The focused SQLite query-plan test passed, then the RPC target was rebuilt and the paired GTA5 migration VS Code profile was relaunched against the existing project. This validated the bounded prototype lookup on the live backend without reimporting GTA5.
- Three force-native retries regenerated stale `.cpp` files for `FUN_1417AE7F1`, `FUN_1417A1F29`, and `FUN_143ED8199`. A precise comparator pass now scores them at 94.29%, 94.29%, and 76.18%.
- Manual inspection and Grafana evidence verified that the 13-, 13-, and 4-byte function bodies were the native inputs. The old source bodies had hundreds of unrelated tokens; the refreshed outputs now represent the short indirect tail wrappers.
- The generic comparator gained a proof-gated normalization for static typed vtable calls. It uses the oracle’s exact table address and machine slot plus an `offsetof` assertion in generated type headers. A second narrow rule accounts for the untouched incoming `RDX`, `R8`, and `R9` registers only for an exact three-instruction tail relay.
- A 23,098-address refreshed candidate pass was started, then stopped after 2,681 rows when its per-row normalization overhead was higher than the prior scan. A cheap prefilter was added before extraction/type-index work, and the fresh pass was restarted to `build/gta5-analysis-artifacts/2026-11-02_post_global_vtable_candidate_recheck_fresh.jsonl`; it was still running at this update.

#### Implementation Details

- [`runtime/storage/sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm) now constrains prototype lookup to the requested function identities in addition to the bounded address interval. This prevents the outer query from scanning the full function table for a handful of selected prototypes.
- [`runtime/tests/event_projection_runtime_tests.cppm`](../runtime/tests/event_projection_runtime_tests.cppm) now asserts that SQLite’s query plan searches the selected identity index and does not scan all selected functions.
- [`tests/ghidra_analysis_oracle/data/compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py) now indexes asserted vtable member offsets and aligns only a generated typed call whose class slot, receiver address, raw Low-P-code slot, and call target all agree. Argument expressions remain in the normalized pair. The fast path exits before type-header indexing when either side lacks the relevant vtable spelling.
- [`tests/ghidra_analysis_oracle/data/test_compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py) covers exact slot acceptance, wrong slot/address/argument rejection, and the narrowly verified incoming-register relay.

#### Problems and Resolutions

- The previous full 169,485-report comparison completed while source files were being regenerated. Its 21,317 scores below 70 and 2 missing sources are historical mixed-time observations, not a current certification. The previously missing `FUN_1401BC007` now has a current task result and a precise score of 87.20%.
- The queue still has 7 terminal failed tasks and 2 functions missing current generated source, with no active workers. Four of the failed-task functions currently compare above 70% (`FUN_14133CDE3`, `FUN_14133AEAD`, `FUN_14133AE9C`, `FUN_14133AAD4`); `FUN_14014F2A4` and `FUN_143B34C38` remain below target, and `FUN_1411E39A4` remains the known no-source exception.
- Loki for `FUN_14014F2A4` reports an `earlyremoval` action deadline after about 120 seconds, 754,028,288 deadline polls, and active Low-P-code opcode 61 (`CPUI_INDIRECT`) at `0x14014FB0A`. This confirms an extreme action-pipeline loop but does not yet identify the rewrite cycle. The latest fast score is 68.09%; the old precise result was 64.64% and still reflects stale source.
- Loki for `FUN_143B34C38` shows 1,611,254 provider body bytes for a 139-address reported body, repeated decode rejection at out-of-range address `0x143B34E52`, and listing-cache admission failures requesting up to about 29.6 MB. The reported body ends at `0x143B34CAB`, and `function/resolveAddress` returns no owning function for `0x143B34E52`. The current source contains `halt_missing()` for an external function target, while Ghidra renders an unrecovered indirect call. This remains a real semantic issue, not comparator noise.
- One candidate scan initially used a stale/nonexistent address-list filename and failed in under one second; `rg --files` found the existing 23,098-address list. A broad type-tree `rg` emitted an unusably large result; subsequent checks were restricted to the exact generated vtable header. A Python test invocation exposed one indentation error immediately; it was corrected before rerunning.

#### Validation

- `$env:CMAKE_BUILD_PARALLEL_LEVEL='4'; .\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.SqliteProjectionProvidesAddressOrderedEntityIndexes` passed the focused runtime test (1/1; the direct test took 0.187 s; the incremental build took about 84 s).
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='4'; .\build.bat rpc` rebuilt the RPC backend successfully in about 125 s; the GTA5 migration profile then launched successfully in 19.25 s and reused the existing project.
- `python -m unittest test_compare_decompilation.VerifiedGlobalVtableCallNormalizationTest` passed 3/3 in 0.031 s. `python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py` passed 118/118, first in 1.084 s and again after the fast-path guard in 1.216 s.
- `python -m py_compile tests/ghidra_analysis_oracle/data/compare_decompilation.py tests/ghidra_analysis_oracle/data/test_compare_decompilation.py` passed; `git diff --check` passed with only Git’s standard LF-to-CRLF warnings.
- Precise scores after current refresh/normalization: `FUN_1417AE7F1` 94.29%, `FUN_1417A1F29` 94.29%, `FUN_143ED8199` 76.18%, `FUN_140FAFB98` 84.68%, `FUN_140D3D944` 76.49%, and `FUN_1401BC007` 87.20%. `FUN_143B34C38` scores 68.83% precise; `FUN_14014F2A4` scores 68.09% in the fast shortlist and still times out.
- The completed mixed-time full scan contains 169,485 reports: 169,461 scored, mean 90.63%, median 99.13%, 21,317 below 70, 3,002 below 50, 2 missing sources, and 6 Ghidra decompilation failures. The fresh 23,098-candidate pass is not yet complete. The full backend test suite has not been run because parity remains unresolved; only the focused runtime test and comparator suite were run in this continuation.

#### Performance and Process Reflection

- The overall task has taken about 21 hours 8 minutes of wall-clock time since the report timestamp; this includes long candidate and full-report scans and is not hands-on time. The latest focused implementation/investigation segment took about 15 minutes, estimated from UTC tool timestamps: about 6 minutes of comparator edits and review, about 4 minutes of failure/Grafana investigation, under 2 seconds of actual Python test execution, and the remainder in targeted comparisons and report/status work.
- The comparator suite was run twice after code edits to catch the initial indentation error and validate the final fast-path change. The focused runtime C++ test was run once after the SQL query change; a backend-wide suite was deliberately deferred until current decompilation coverage is fixed.
- A first 23,098-row candidate scan was stopped after 2,681 rows (about six minutes, estimated from JSONL timestamps) because the new normalizer added per-row overhead. A cheap spelling prefilter now avoids type-index and function-extraction work for ordinary functions; the restarted scan measures that fix. The wrong list filename and broad type-tree search each cost under a second of command time but produced no usable validation data.
- No agents or worktree conflicts occurred. Disk availability was about 71 GB free before the scan; partial and active JSONL results are bounded task artifacts under ignored `build/`.

## Final Outcome

In progress. The project-wide coordinator has enumerated all 169,485 eligible internal functions and completed its run while continuing after individual failures. The live queue currently has no active or pending task rows, 7 failed task rows, and 2 functions still missing current generated source. The user-designated exception `FUN_1411E39A4` remains without generated source. `FUN_1401BC007` has since been republished at the current revision and now compares at 87.20%.

The completed full comparator scan is mixed-time because it overlapped source refreshes: 169,485 reports, 169,461 numeric scores, mean 90.63%, median 99.13%, and 21,317 below 70. A new scan over the historical 23,098-function low-score shortlist is running after the vtable normalizer fast-path change. Six current targeted functions now compare above 70%, including the two vtable call cases after evidence-backed normalization. The threshold remains unproven across all functions.

Two important current outliers remain. `FUN_14014F2A4` scores 68.09% fast and times out in `earlyremoval`; Loki reports 754 million action deadline polls at an indirect P-code op. `FUN_143B34C38` scores 68.83% precise; its stale output contains `halt_missing()` for an external function target, and Loki shows provider decode rejection outside the reported body plus a large sequential listing-cache admission. Five other failed queue tasks currently have generated sources scoring above 70%; their terminal queue failures still need source-freshness reconciliation. `FUN_14069A0B0` has Ghidra decompilation failure and 23 ReCode `halt_missing()` calls; it remains unresolved pending a decision based on function-level semantic evidence. The 70% target and full backend test suite remain outstanding.

### 2026-11-02 02:49 UTC continuation

#### Execution Timeline

- The RPC backend build first encountered a file lock from the running backend. The project was closed, its backend process stopped, and `build.bat rpc` then completed successfully in about 79 seconds across the initial yield and two waits. A direct CMake build attempt outside the Visual Studio developer environment failed in about 2 seconds with missing standard-header setup; the repository build wrapper supplied the required environment.
- `pnpm run dev:extension:real:migration:gta5` rebuilt the paired extension and backend and launched the VS Code Extension Development Host in about 31 seconds. It reused the existing GTA5 project; this launch did not re-import the GZF archive or start another project-wide run. After startup, `project/status` and `taskQueue/status` both succeeded.
- Grafana Loki/Tempo for the new run showed one startup `taskQueue/status` request fail with generic `-32001` (`RPC method handler threw before returning`, trace `92630040902257ca617868bb13eaa586`). Later status calls succeeded once the project was ready. Startup telemetry confirmed `.env` supplied TRACE logging (`dotenv` source).
- `FUN_14177E280` was force-native re-decompiled through `taskQueue/enqueueFunctions`; its durable task completed. The fast and precise oracle comparisons were rerun against the resulting source.

#### Implementation Details

- The new `alloca_probe` call-fixup in [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm) reproduces the Windows x64 compiler-spec P-Code `RSP = RSP + 8` for the exact `_alloca_probe`, `_alloca_probe2`, `__chkstk`, `__chkstk2`, and `___chkstk_ms` targets. Registration is gated on Windows x64 and an exact eight-byte `RSP`. The provider and integration regressions are in [`decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm) and [`decompiler_datatests.cppm`](../services/decompiler/tests/decompiler_datatests.cppm); the parity and partial-port status are documented in [`README.md`](../services/decompiler/README.md) and [`GHIDRA_PORT.md`](../services/decompiler/GHIDRA_PORT.md).
- Manual source review of `FUN_14177E280` confirmed the same stack-frame allocation, global canary access, loop bounds, branch structure, and byte writes as the Ghidra C output. ReCode emits nine explicit arguments at two calls to `FUN_14177E830`, while the parent Ghidra C prints four; the child Ghidra C uses parameters 5–9 and the parent's Low-Pcode shows `R9` and outgoing stack setup before the calls, so the extra generated arguments reflect observable ABI state. The parent Ghidra C returns zero and ReCode emits `return;`, but the three oracle-listed callers ignore its result. The remaining differences are therefore reviewed signature/call-rendering differences rather than the former stack-frame/control-flow mismatch; the emitted call arity still deserves a focused follow-up against call-site P-Code.

#### Problems and Resolutions

- Loki for the earlier `FUN_14177E280` attempt showed 248 instructions and 1,007 provider P-Code operations, but only 805 operations reached the native decompiler. Ghidra's oracle report marked `__chkstk` as replaced by `alloca_probe`; our synthetic Windows provider had omitted that compiler-spec fix-up, leaving raw stack arithmetic and the helper call in the generated C. Registering the exact fix-up removed that structural mismatch.
- A fresh 169,484-source full comparator pass was started, but after about 347 reports it was progressing at only a few reports per second; the extrapolated runtime was roughly half a day or longer. It was stopped to avoid a long duplicate scan, and its partial JSONL was removed after verifying the exact task-generated path. The completed full pass remains mixed-time; the newer low-score shortlist plus targeted checks is used for the current triage.

#### Validation

- `build.bat decompiler --test --gtest_filter=DecompilerServicePrototypeProvider.BuildsAllocaProbePcodeOnlyForWindowsX64Rsp:DecompilerServicePrototypeProvider.AppliesAllocaProbeFixupToExactWindowsTargets:DecompilerDatatests.WindowsAllocaProbeFixupPreservesStackAllocation` passed after correcting one test expectation for the intrinsic helper prototype.
- `build.bat decompiler --test` passed the full decompiler suite: 7/7 registered CTest targets, with the decompiler test executable taking 19.65 seconds.
- `python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py` passed all 127 tests in 1.279 seconds.
- `build.bat rpc` completed successfully. The migration launch reused the existing project, and live read-only `project/status`/`taskQueue/status` checks succeeded. Queue state: 171,331 completed task rows, 7 failed, 0 active workers, and 2 functions still missing current generated source.
- Targeted fast comparison of `FUN_14177E280` rose from 15.92% in the prior candidate file to 89.39%; precise comparison is 92.46%. The comparator run took 6.7–6.9 seconds for this function. The previous 23,098-address shortlist scan completed with mean 66.54%, 17,766 scores below 70%, and 2,252 below 50%; it predates this one source regeneration and remains a triage baseline.

#### Performance and Process Reflection

- About 24 hours 57 minutes of wall time have elapsed since the task report timestamp; this includes long scans and idle time. This continuation used roughly 20 minutes wall time by estimate. About 79 seconds went to the RPC build, 31 seconds to the migration launcher/build, 19.7 seconds to the full decompiler test command, 1.3 seconds to comparator unit tests, and about 14.3 seconds to the two targeted comparisons. The remainder was code review, Grafana/RPC investigation, documentation, and reporting.
- The full comparator retry indexed 169,484 generated source files in 38.41 seconds, then reached only about 347 reports before being stopped; the estimate of at least 12 hours came from that observed throughput. It retained about 180 MiB working set at the observed point and wrote a small partial JSONL, which was removed. Available disk space was about 60 GB. The already-completed 23,098 candidate scan is a much narrower follow-up than another full pass.
- The focused decompiler test required one correction to its expected intrinsic prototype flag; the first attempt failed for that assertion, then the focused run and full suite passed. The ordinary PowerShell CMake build failed once because it lacked the Visual Studio environment; `build.bat` was used afterward. No agent or worktree conflicts occurred.

#### Final Outcome

The stack-probe mismatch is fixed and regression-tested. `FUN_14177E280` is now above the 70% threshold under both comparator modes, and manual review found its control flow and data operations aligned with Ghidra. The overall ≥70% requirement is still unproven: the previous complete full scan was mixed-time, the low-score candidate set still contains many large token differences, 7 queue failures remain, and 2 current generated sources are missing. Continue by reconciling the missing sources, examining the largest semantic outliers, applying narrow fixes with decompiler tests, and rerunning the changed-function comparisons. The full backend suite remains deferred until the decompilation target is met.


#### Continuation update (2026-11-02 03:36 UTC)

##### Execution Timeline

- Resumed live verification of the recovered prototype for `FUN_14177E280` and its caller `FUN_14177E730`. The caller now recovers five Windows x64 stack arguments from the durable callee artifact.
- Compared the caller with its Ghidra report and found the remaining return-value loss: `XOR EAX,EAX` precedes `__security_check_cookie`, which Ghidra replaces through a compiler-spec call-fixup.
- Added the corresponding Windows x64 fixup and regression tests, rebuilt decompiler and RPC targets, relaunched the GTA5 extension session, and forced a fresh caller decompilation without re-importing the project.

##### Implementation Details

- Added exact stack-cookie call-fixup registration and trace attributes in [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm). It mirrors Ghidra's `security_check_cookie` fixup, preserving RAX across the call.
- Added provider checks for the P-Code, architecture and exact target in [`services/decompiler/tests/decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm), plus an executable return-value fixture in [`services/decompiler/tests/decompiler_datatests.cppm`](../services/decompiler/tests/decompiler_datatests.cppm).
- The earlier prototype recovery fix maps `void_t` and `void_t*` to canonical `void` and `PVOID` identities in [`runtime/rpc/service/source/type_rendering.cppm`](../runtime/rpc/service/source/type_rendering.cppm) and [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm); [`runtime/rpc/tests/unit/type_rendering_tests.cppm`](../runtime/rpc/tests/unit/type_rendering_tests.cppm) covers the aliases.
- Tempo trace `9d72b228b51574c59533bffdeaba6af1` confirms `call_fixup_present=true` for `__security_check_cookie`. The new caller artifact returns `undefined8` and `0`, and emits recovered stack arguments for both helper calls.

##### Problems and Resolutions

- The previous ordinary-call model clobbered the caller's zero result. Ghidra's `Ghidra/Processors/x86/data/languages/x86-64-win.cspec` defines an inert `tmpzero:4 = 0` call-fixup; mirroring it preserves the earlier EAX value.
- The latest precise text comparator score is 68.31%. Manual inspection shows the generated extra arguments correspond to stack-slot values that Ghidra represents as local stores and omits from its four-argument call. This is a representation difference. Width-only versus signed types and local stack naming also lower the text score. This single result is manually classified as semantically aligned; the score is not evidence that the global 70% goal is met.
- The bounded caller query for `__security_check_cookie` reports unknown dependency coverage, so it does not establish the full set of functions affected by this fix.

##### Validation

- `build.bat decompiler --test --gtest_filter=DecompilerServicePrototypeProvider.BuildsSecurityCookiePcodeOnlyForWindowsX64:DecompilerServicePrototypeProvider.AppliesSecurityCookieFixupToExactWindowsTarget:DecompilerDatatests.WindowsSecurityCookieFixupPreservesPriorReturnValue` passed. All six CTest-registered decompiler executables passed; the decompiler test executable applied the supplied GTest filter. Build plus tests took about 44 seconds; CTest took 0.69 seconds.
- `build.bat rpc --test --gtest_filter=RuntimeRpcTypeRendering.ResolvesNativeVoidAliasesForRecoveredPrototypes` passed all three CTest-registered RPC/SDK targets. Build plus tests took about 181 seconds; CTest took 0.15 seconds.
- `pnpm run dev:extension:real:migration:gta5` succeeded, rebuilt the backend, reused the existing GTA5 project, and launched the extension host. No GZF re-import occurred.
- The targeted precise comparator command for `FUN_14177E730` reported 68.31% in 6.57 seconds. `git diff --check` found no whitespace errors; only line-ending warnings appeared.
- Final live queue status: 171,331 completed task rows, 7 failed, 0 active workers, 0 pending/retry rows, 169,485 eligible functions, and 2 functions still missing current source. No full comparator scan or full backend suite was run in this continuation.

##### Performance and Process Reflection

- This continuation used approximately 45 minutes of wall time (estimate from the first progress query to this report update). Long command time was about 44 seconds for the decompiler build/test, 181 seconds for RPC build/test, and 174 seconds for the migration launcher/build. The focused comparator took 6.57 seconds; native decompilation took about 0.42 seconds, within a 12.30-second queue/runtime trace.
- RPC rebuilt hundreds of modules to place the call-fixup in the live backend; it was not repeated. The integrated launcher performed one incremental backend build. A full comparison was intentionally skipped because previous measured throughput projects it to many hours and would not isolate this targeted fix.
- Available disk space was about 63.5 GB. No large task artifacts were generated or retained. No agents, worktree conflicts, or rebases occurred.

##### Final Outcome

- `FUN_14177E730` now retains the oracle's zero return and its outgoing stack arguments; `FUN_14177E280` remains at 92.46% precise similarity from the prior comparison.
- The all-functions 70% objective remains open. The latest broad results are stale/mixed-time, the 23,098-function shortlist previously had 17,766 scores below 70%, 7 queue failures remain, and 2 functions lack current generated source. Continue by verifying known representation gaps, triaging high-impact outliers, reconciling missing sources, and revisiting failed tasks.

### Continuation update — 2026-11-02 04:02 UTC

##### Execution Timeline

- Rechecked the prior low-score shortlist against the current durable generated sources using precise alignment. `FUN_14177E280` scored 92.46%, `FUN_14126ED84` 94.53%, `FUN_14105159C` 85.01%, `FUN_1413F5B2C` 91.51%, and `FUN_14026DA64` 71.11% (its fast shingle score is 66.02%). These replace stale candidate scores for those functions.
- Manually inspected `FUN_140FED954`, queried its current `function/get` metadata, and added a verified template-layout normalization plus a regression test. The exact comparison now scores 100% after proving the receiver class stride and matching all three stores.
- Queried the live queue and Loki for `FUN_14014F2A4`. The native provider supplied the same 3,104-byte body, 785 instructions, and 5,349 P-Code operations recorded by the Ghidra report. Its current exact score is 64.55%; the latest retry exceeded the 120-second action budget in `collapseconstants`.
- Started a replacement full fast comparison after the comparator fixes. At 04:01:14 UTC it had emitted 4,048 of about 169,485 report rows. It remains running and has not produced a final distribution.

##### Implementation Details

- `verified_this_class_layout` now resolves simple integer-template spellings such as `netSyncData_Static_NoBuffers<32,110,0>` to the generated type whose name encodes those arguments. The lookup uses size and offset evidence already verified from generated headers.
- Added a two-root LRU index containing only verified `*_data` member offsets. This removes a whole class-member-table scan from each per-function comparison while retaining a bounded cache.
- Canonicalization now handles template-bearing C++ namespace qualifiers and integer-zero casts to pointer types. The fixture verifies equal behavior for the typed Ghidra receiver and ReCode's implicit `__thiscall` receiver, and verifies that a nonzero pointer cast is not erased.
- Added the regression in [`test_compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py) and the implementation in [`compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py).
- Live metadata for `FUN_140FED954` identifies namespace `rage::netSyncData_Static_NoBuffers<32,110,0>` and `__thiscall`, while its projected ordinary parameter list is empty. The emitted body writes the same verified offsets as Ghidra; explicit receiver-type rendering remains a source-type fidelity follow-up.

##### Problems and Resolutions

- The previous `FUN_140FED954` score of 39.08% was mostly a template-name and scaled-index representation mismatch. Applying the verified 8-byte class stride maps Ghidra's indexed `vftablePtr` stores to ReCode's byte offsets; stripping only the proven template namespace and null-pointer casts then yields 100% token alignment. No decompiler change was needed for its body.
- `FUN_14014F2A4` remains a real unresolved case. Loki shows a valid body range and exact instruction/P-Code counts, but earlier attempts timed out in `signmod2nopt`, `termorder`, `earlyremoval`, and `stackstall`, and the latest attempt timed out in `collapseconstants`. Ghidra has a decompiled C report for this function, so it is not the agreed exception.
- The seven latest failed task rows are: two timeouts (`FUN_1411E39A4`, `FUN_14014F2A4`); two provider instructions outside their declared function ranges (`FUN_14133CDE3`, `FUN_14133AAD4`); and three unresolved constructors (`FUN_14133AEAD`, `FUN_14133AE9C`, `FUN_143B34C38`). Ghidra's report also marks `FUN_1411E39A4` as failed, confirming it is the one known mutual failure. The remaining six still require triage.
- Loki returned correlated stage evidence for `FUN_14014F2A4` under trace `989384e1c80379bf4dc59561506ce511`; a direct Tempo lookup returned no trace for that time range, so the action counters below come from Loki logs rather than hydrated Tempo spans.
- The first template-layout unit run failed because the expected token spelling used `0x2960` while canonicalization emits `INT:10592`; the assertion was corrected. The first full 128-test run then exposed a regression for class members without a `sizeof` assertion; the lookup was changed to preserve independently verified member offsets, after which the full suite passed.
- A comparison command using a report path relative to the worktree failed because the oracle data lives in the main checkout; retrying with the absolute oracle path succeeded. An initial TraceQL filter used the wrong pipeline position and was corrected; the corrected Tempo query returned no traces. A first performance-sampling one-liner failed PowerShell argument parsing and was replaced with a working bounded sample.
- Two attempts to remove the task-generated partial scan JSONL were rejected by automatic command review. The partial JSONL is under ignored `build/gta5-analysis-artifacts` and is under 1 MiB; it remains alongside a tiny temporary address list. No recursive delete or project data was targeted.

##### Validation

- `python -m unittest test_compare_decompilation.SimilarityScoringTest.test_verified_this_class_layout_resolves_integer_template_type_names` passed after correcting the expected canonical integer token.
- `python -m unittest test_compare_decompilation` passed all 128 tests in 1.318 seconds on the final run. An earlier run took 16.125 seconds and had one failure, which was fixed as described above.
- Precise comparison scores: `FUN_140FED954` 100.00%; `FUN_14014F2A4` 64.55%; `FUN_14026DA64` 71.11%; `FUN_14177E280` 92.46%; `FUN_14126ED84` 94.53%; `FUN_14105159C` 85.01%; and `FUN_1413F5B2C` 91.51%.
- A 100-pair warm-path timing sample took 8.6 seconds total (median 35.1 ms, p95 87.4 ms); the cold first pair took 4.84 seconds while verified type metadata was built. The full scan currently runs the all-report fast mode, not precise alignment.
- `git diff --check` reported no whitespace errors; only the repository's LF-to-CRLF warnings appeared. C: had about 64.0 GiB free. No backend build, full backend test suite, or migration was run in this comparator-focused update because six queue failures remain and the full comparison is still in progress.

##### Performance and Process Reflection

- This continuation had approximately 23 minutes of elapsed wall time by 04:02 UTC. The replacement full scan began at about 03:55 UTC and reached 4,048 rows by 04:01:14 UTC, approximately 11.4 reports/s. At that rate the remaining scan is a multi-hour job; its current Python working set is about 190 MiB and its JSONL output is about 1.6 MiB. The scan is left running while function triage continues.
- The final 128-test command took 2.8 seconds wall time; the precise comparison for `FUN_140FED954` took 9.1 seconds, the one for `FUN_14014F2A4` took 14.2 seconds, and the five-address shortlist recheck took 9.0 seconds. The 100-pair sample took 8.9 seconds wall time including process startup.
- The task-specific comparator throughput is lower than desired. The measured two-root cache avoids repeatedly filtering the full verified member table, but the current full scan still needs several hours. Continue measuring warm-path stages before adding broader parallelism, since each comparator process retains roughly 190 MiB and source/report I/O may dominate.
- No agents, worktree conflicts, rebases, or frontend edits occurred.

##### Final Outcome

- The comparator false positive for `FUN_140FED954` is corrected and covered by a regression test; several previously low stale scores were rechecked and are now above 70%.
- The ≥70% objective remains open: `FUN_14014F2A4` is currently at 64.55%, the full scan is only 4,048/169,485 rows, and six failed tasks besides the mutually undecompilable `FUN_1411E39A4` remain to investigate. No full backend suite is claimed as passed.

### Continuation update — 2026-11-02 04:16 UTC

##### Execution Timeline

- Rechecked the full-scan low-score cluster against exact generated sources and oracle C bodies. Three `CReplayInterface` methods had matching call order and receiver addresses but scored 28.90% in the fast mode because the comparison missed their template type and local pointer representation.
- Corrected verified type-name resolution for simple type-template arguments, inlined only direct local aliases of verified `this` pointers, and normalized generated receiver-relative call addresses. The three focused functions then scored 100% each under precise alignment.
- Investigated the next low-score constructor, `FUN_14015DBAC`. The struct-pointer normalizer had treated the hidden `this` pointer as an ordinary struct parameter and moved its nested fields. Excluding `this` from that normalizer restored the layout-aware comparison; the precise score is now 98.77%.
- Rechecked five large fast-scan outliers after the receiver fix: scores are 52.71%, 74.83%, 92.28%, 98.37%, and 98.77%. Manually reviewed `FUN_14001EB28`; its call sequence, early-return boundary, `.exe`/`.EXE` searches, quoted-path adjustment, zeroed `SHELLEXECUTEINFOA` storage, field offsets, and `ShellExecuteExA` call align with the oracle. Its remaining 52.71% is a text-shape mismatch involving stack aliases, type spellings, and an inverted equivalent guard; it is manually classified as semantically aligned, not as a confirmed decompiler defect.
- Stopped two earlier full scans after comparator rules changed: the first had emitted 10,000 rows in 859.7 seconds; the second was interrupted before its first progress checkpoint. Started a fresh scan with the latest rules at 04:15 UTC. It indexed 169,484 generated source files in 26.39 seconds; its first 5,000-report progress checkpoint has not yet arrived.

##### Implementation Details

- In [`compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py), template type names with simple identifier arguments (for example `CReplayInterface<CObject>`) now resolve to a generated type only when that corresponding verified layout exists. Ghidra's `field_0xNN` spelling can use a matching generated `offset_0xNN` layout entry only when that offset was verified.
- Verified `this` pointer additions in call arguments and single-assignment local pointer aliases are canonicalized to the same `PTR(this, offset)` form. The alias rewrite is limited to variables initialized once from that verified pointer and used only as direct call arguments.
- The class-field subaccess normalizer now accepts the pointer-address form it produces itself, so a field address plus a proven scalar offset maps to the same byte address. The generic struct-pointer normalizer skips the implicit `this` parameter; class members continue through the dedicated `this` layout path.
- Added regressions for identifier-template resolution, field-name aliases, verified receiver-address arguments, bounded pointer-alias inlining, pointer subaccess arithmetic, and preventing the ordinary struct-pointer path from rewriting `this`.

##### Problems and Resolutions

- The first `this`-field alias test passed but did not improve the three real scores because one class-data field had no emitted field-offset assertion. The verified enclosing class member offset plus the oracle field offset, backed by the raw `LEA`, supplied the needed address evidence; simple type-template resolution enabled that existing layout rule.
- `FUN_14015DBAC` remained at 45.05% after the pointer-subaccess change. A trace through `load_pair` showed the earlier struct-pointer normalizer was rewriting the receiver before the dedicated class-layout pass. Excluding only the parameter named `this` fixed the conflict while preserving ordinary pointer-parameter normalization.
- A focused test initially failed only because the helper returns an extracted function without the caller's trailing newline. The assertion now compares the extracted form. One comparator invocation also used an unsupported `reports_root` keyword while debugging; it was retried with the actual `load_pair` signature. These were test/debug invocation errors, not backend failures.
- `FUN_14001EB28` remains below the numeric threshold. Its raw instruction listing reports 46 instructions and confirms both oracle search-string addresses, the same local helper and system calls, and the 0x70-byte output buffer. Manual control-flow and stack-field review found no missing behavior, so no decompiler fix was made for this pair.

##### Validation

- `python -m unittest test_compare_decompilation` passed all 135 tests in 1.389 seconds. The five newly focused receiver/layout tests and the pointer-subaccess checks also passed independently.
- Precise comparison raised `FUN_14014458C`, `FUN_1401445C8`, and `FUN_140144604` from 49.94% before receiver-address normalization to 100% each. The targeted five-outlier rerun reports `FUN_14001EB28` 52.71% (manual semantic match), `FUN_14015C890` 74.83%, `FUN_14015C7B4` 92.28%, `FUN_14015E944` 98.37%, and `FUN_14015DBAC` 98.77%.
- `git diff --check` reported no whitespace errors; Git emitted only its existing LF-to-CRLF notices.
- No backend source changed in this comparator-focused continuation, so no backend build, backend test suite, migration, or function regeneration was run. The last live queue snapshot remains 7 failed rows and no active workers; `FUN_14014F2A4` is the known current-source case below 70% at 64.55%, and its action timed out in `collapseconstants` despite the provider sending the same body range and P-Code counts as Ghidra.

##### Performance and Process Reflection

- This continuation ran from approximately 03:36 UTC through 04:16 UTC (about 40 minutes). Editing and unit validation were short; most elapsed time went to report/source inspection, type-layout indexing, precise comparisons, and measuring/restarting the full scanner after its normalization rules changed.
- The full comparator unit suite ran once after the final code edits (1.389 seconds). The focused comparison of three receiver-layout functions took 10.16 seconds before the final refinements; the five-outlier precise comparison took 5.26 seconds after the receiver fix. The full generated-source index took 26.39 seconds for 169,484 files.
- The first streaming scan was intentionally stopped after 10,000 rows so it would not publish a mixed-rule result. The next scan was also intentionally stopped after comparator behavior changed; its exact partial row count was not checkpointed. Both generated only small JSONL files under ignored `build/gta5-analysis-artifacts`. The current scan uses about 184 MiB working set at startup, with approximately 58.7 GiB free on C:; prior measured throughput was 11.6 reports/second, implying a multi-hour pass.
- One unsupported debug keyword and one newline-only test assertion were corrected immediately. No agent, worktree, rebase, or frontend conflicts occurred. The focused regression set now protects the receiver normalization path that caused the large false-low cluster.

##### Final Outcome

- Comparator regressions now cover the verified receiver/type-layout normalization, and four manually reviewed low-score functions moved above 70% (three to 100%, one to 98.77%). Another reviewed function is 74.83%; `FUN_14001EB28` remains numerically 52.71% but its behavior matches the oracle under manual inspection.
- The overall goal is still open. The current full scan has not reached its first checkpoint; `FUN_14014F2A4` remains a real unresolved mismatch at 64.55% and times out during decompilation, six additional failed queue rows need triage, and the backend suite has not been run in this continuation.

### 2026-11-02 follow-up

#### Execution Timeline

- Comparator normalization was extended for hexadecimal Ghidra array indexes. The focused comparator suite then passed 138 tests, and `FUN_140161A48` rose from 54.13% to 80.69% after matching `0xb` with the equivalent generated offset.
- Added bounded exact-edge prototype lookup for local tail wrappers and projection coverage for `thunk_target`. Focused decompiler and runtime tests passed; the backend RPC build and GTA real-migration launch also completed successfully.
- Grafana traces for the caller `FUN_140245A8C` showed that its 345-byte/77-instruction body and 297 P-code operations were present. The first caller retry raced the wrapper retry: caller prototype prefetch returned four rows and reported zero forwarded thunk targets, while the wrapper still lacked its published ABI at that moment.
- After the wrapper had a three-parameter signature, the caller's live `decompiler/get` source included the third argument `2`. The first forced retry still materialized the earlier 1,765-byte presentation; a targeted `republishGeneratedSource=true` retry then wrote the 1,823-byte current source to disk. Its Tempo trace reported `source_bytes=1823` and `published_to_disk`.
- The updated on-disk function scores 65.08% in the precise comparator, lower than the old version's 67.21%. Manual inspection shows that this metric is dominated by representation differences: Ghidra's 32-bit array indexing versus ReCode's 64-bit stack-array accesses, 16-byte stack aggregates split into four 32-bit fields versus two 64-bit fields, local signedness/temporary names, the explicitly passed zero third hash argument, and the synthetic alloca return-address local. One global is also spelled `PTR_DAT_141ce49e8` in the oracle and `DAT_141ce49e8` in generated code; its exact type/identity still needs verification.
- The streaming full comparator reached 32,058 of 169,485 eligible reports (18.9%) at 05:14 UTC. It was started before the hexadecimal-index normalizer changed and is therefore a provisional broad ranking; disk space was about 58.1 GiB free.

#### Implementation Details

- Hexadecimal array-index parsing and normalization live in [`compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py), with regression coverage in [`test_compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py).
- The direct-tail-target prototype transport spans [`project_query.cppm`](../core/contracts/project_query.cppm), [`software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm), and [`decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm). Unit coverage is in [`decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm), with projection transport coverage in [`event_projection_runtime_tests.cppm`](../runtime/tests/event_projection_runtime_tests.cppm).
- The provider lookup uses bounded metadata pages and one bounded exact-target batch. Its purpose is to let a local thunk's call sites inherit the direct target ABI when the wrapper snapshot still has only a provisional empty signature.

#### Problems and Resolutions

- The initial low caller score was partly a task-order race: independently queued wrapper and caller tasks ran concurrently, so the caller could be decompiled before the wrapper's signature was current. A later RPC artifact includes argument `2`; however, the file used by the comparator has not caught up despite a trace reporting `published_to_disk`. The actual materialization path and its observed file content must be reconciled before considering this mismatch fixed.
- `FUN_140245A8C` scores 65.08% on the refreshed materialized file, still below the numeric 70% target. Its low score needs conservative comparator treatment of verified stack-layout/type presentation differences and continued checking of the global pointer identity; no semantic decompiler mismatch beyond the now-restored argument `2` has been established yet.
- The queue remains idle with 171,331 completed, 7 failed, and 13 superseded tasks. Two eligible functions still lack current generated source. No full backend test suite has been run in this follow-up.

#### Validation

- `python -m unittest test_compare_decompilation` passed 138 tests in 1.441 seconds.
- `build.bat decompiler --test` with the focused `DecompilerServicePrototypeProvider` filters passed all six decompiler test executables; build wall time was about 130 seconds and CTest time was under one second.
- `build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.SqliteEntityPagesStayPinnedAndHydrateTypedProjectRows` passed; build wall time was about 57 seconds and the focused test took under one second.
- `build.bat rpc` completed successfully in about 121 seconds. `pnpm run dev:extension:real:migration:gta5` launched the integrated real-project session successfully in about 33 seconds.
- The targeted precise comparison command for the refreshed `FUN_140245A8C` completed in 6.7 seconds and reported 65.08% weighted similarity (63.64% structure, 70.86% logic/operators, 72.73% token multiset, 59.38% local-name identity).
- Grafana Tempo confirmed the forced retry and the follow-up source publication. The follow-up publication wrote 1,823 source bytes, after which the `.cpp` contained the third call argument `2`.

#### Performance and Process Reflection

- This follow-up spans approximately 58 minutes from the prior report checkpoint at 04:16 UTC through the 05:14 UTC status check; the focused scanner/file check itself took only seconds. Most elapsed work was investigating the live caller/wrapper task ordering and rebuilding the touched backend layers.
- The comparator suite ran once after its last edit (1.441 seconds). Focused decompiler, runtime, RPC build, and integrated-launch commands each ran once. No full backend test suite was run because the current priority was to validate the prototype handoff and its live materialization; the broad parity pass is still running.
- The full scan has processed about 14 reports/second at this point and retains roughly 13 MiB of JSONL output. At that rate, a complete pass is expected to take several hours. The scan uses the previous comparator code, so a fresh full pass may be needed after it completes if the normalization affects a material portion of the corpus.
- No parallel-agent or worktree conflicts occurred. The first targeted Loki query used an overly restrictive filter and returned no lines; the correlated Tempo trace provided the useful evidence. One attempted shell cleanup command was rejected before execution, so it made no filesystem changes.

#### Final Outcome

- The hexadecimal array-index false-low is covered and one known pair is above threshold. The provider-level direct-thunk path is implemented and covered by focused tests; the live caller RPC artifact now contains its missing third argument.
- The goal remains incomplete: the refreshed caller still scores 65.08% numerically although the missing argument is now present; representation differences and the global pointer identity need further review. The broad scan is only 18.9% complete; 7 queue tasks failed; 2 functions lack current source; and full backend tests and the ≥70% review of all functions remain outstanding.

### Continuation Update — 2026-11-02 06:24 UTC

#### Execution Timeline

- The real-migration VS Code session initially exposed an unresponsive backend manifest while its process was still starting. The same process recovered and answered RPC normally; its queue remained idle with the project-wide coordinator completed.
- Enqueued forced native retries for `FUN_1411db7e4` and its caller `FUN_1403AB5A0` in target-before-caller order. Both durable artifacts were published; Grafana traces show the target task completed in about 174 ms and the caller task completed without native errors.
- Compared the refreshed caller against the Ghidra report. The first score was 51.97%; inspection showed that the dominant differences were canonical field-address spelling, a read-only constant fold, and a negative array member expression. Added evidence-gated root-field normalization to the generic comparator and reran the precise comparison at 86.67%.
- A full comparator test run caught that broadening `verified_this_class_layout` changed its existing `*_data`-only return contract. Kept that API unchanged and introduced a separate asserted root-member offset helper; the complete comparator suite then passed.
- At 06:24 UTC, the existing full scan had processed 76,898 of 169,485 reports (about 45.4%) and retained a 31.2 MB JSONL result. It predates the latest root-field normalization and remains a provisional ranking. C: had about 51.5 GiB free at the last disk check.

#### Implementation Details

- [`type_rendering.cppm`](../runtime/rpc/service/source/type_rendering.cppm) now maps native primitive aliases to stable builtin type IDs and accepts pointer markers attached directly to parameter names. [`backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm) recovers builtin pointer identities without requiring project typedef rows and can recover signatures from the root durable native source when no nested RPC presentation exists.
- Recovered generated-source signatures are tagged and permit native input inference when scalar parameters are `undefined1/2/4/8`. The target trace shows `infer_inputs=true`; the refreshed target High-Pcode maps `param_2` to `XMM1_Da` (4 bytes), resolving the suspected XMM-versus-GPR mismatch in the native ABI model.
- The generic [`compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py) now uses statically asserted root-class field offsets where available. For synthetic direct `field_0xNN` members absent from the root layout, it requires the field suffix to agree with both a raw oracle memory operand and generated `this + offset` arithmetic before normalizing. Negative `this[-1].field_0xNN` expressions use the verified class stride and the same evidence gate. Existing `verified_this_class_layout` semantics remain unchanged.
- Added comparator regressions in [`test_compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py) for direct root fields, asserted offsets, negative array indexes, required raw-instruction/generated-source agreement, and refusing unverified fields.
- The global `DAT_14183d5b4` difference was checked against the GTA5 image: address `0x14183D5B4` is in `.rdata`, and its bytes `6f 12 83 3a` equal `0x3a83126f`. ReCode's literal is the read-only load value used by the oracle, not a lost mutable global write.

#### Problems and Resolutions

- The first parser regression showed that `int8 *param_1` was not accepted when `*` touched the name; the parser was corrected and its focused RPC tests passed.
- The first direct-field regex consumed a caller's closing parenthesis, and the focused test exposed the malformed token sequence. The regex now consumes only the supported unparenthesized Ghidra form; signed offsets are emitted as valid `-0xNN` tokens. The focused tests pass.
- The initial root-layout change broke two existing tests because `verified_this_class_layout` had callers expecting only `*_data` members. A separate `verified_this_root_member_offsets` helper resolved the compatibility issue; the full suite is green.
- `FUN_1403AB5A0` remains below 100% text similarity, but its 23 decoded instructions, body extent, child calls, raw field offsets, and data flow match the oracle. The remaining score loss is concentrated in the local/global constant presentation, a base-class cast, and one vector-width store spelling; the function now exceeds the 70% threshold and no behavior mismatch has been established.
- The full scan is still running with the comparator revision from before the latest field normalization. Its ranking is provisional; a final whole-corpus run with the current comparator remains necessary.

#### Validation

- `python -m unittest test_compare_decompilation.VerifiedRootThisFieldNormalizationTest` passed 3 focused tests (0.052 seconds on the successful run). An earlier focused run failed on the first regex attempt; that failure was fixed.
- `python -m unittest test_compare_decompilation` passed all 142 tests in 0.969 seconds. A prior run reported two failures after the temporary API broadening; those failures were fixed by preserving the old API. The preceding syntax-error invocation was also corrected before the successful runs.
- `python tests\ghidra_analysis_oracle\data\compare_decompilation.py --reports-root C:\RE\re\tests\ghidra_analysis_oracle\data\report\gta5 --source-root C:\RE\projects\gta5\recode --address 1403AB5A0 --precise --show-diff 25` reported 86.67% weighted similarity (87.29% structure, 84.21% logic/operators, 90.68% token multiset, 87.29% local-name identity). The targeted run took 6.9 seconds after final comparator changes.
- Grafana Tempo trace `c4e21b12fd797fd2ced3fa7815f3d1b2` confirms the target's forced retry and prototype inference; trace `d337b28ab1841f87000fcc40c3b8e453` confirms the caller input range was exactly 110 bytes and 23 instructions, with no warnings or decompilation errors. A subsequent `highPcode/get` read confirmed `param_2` storage at `XMM1_Da`.
- Live `taskQueue/status` after both targeted retries: 171,331 completed, 7 failed, 13 superseded, no active workers, 169,485 eligible functions, and 2 functions still missing current generated source. The project coordinator remains completed.
- `git diff --check` passed; Git printed only existing LF-to-CRLF notices. The full backend test suite was not run in this comparator-focused continuation; earlier focused RPC/decompiler tests remain the available backend validation.

#### Performance and Process Reflection

- This review started at approximately 06:07 UTC and reached this checkpoint at 06:24 UTC, about 17 minutes wall time. Most time went to tracing the live retry, inspecting oracle C/P-code and verified type layouts, implementing conservative comparator normalization, and rerunning focused/full comparator tests.
- Successful focused comparator tests took 0.052 seconds; the complete 142-test comparator suite took 0.969 seconds. The precise one-function comparison took 6.9 seconds after final changes. One 30-second comparator invocation overlapped the full scanner and returned no captured output; it was not repeated until a later focused run completed in 6.9 seconds.
- The old full scan advanced from 72,972 to 76,898 rows during this checkpoint, approximately 6.5 reports/second over the observed interval (the longer historical average remains about 11 reports/second). This lower instantaneous rate occurred while focused comparisons and type-header reads shared CPU with the scanner. The scan uses one long-lived Python process and about 31 MB of disk output; available disk remains over 50 GiB.
- Focused backend test commands from the earlier part of this continuation each ran once after their relevant edits; they rebuilt the native targets and took on the order of minutes, while CTest phases remained around one second. No full backend suite was repeated because this checkpoint's final change was isolated to Python comparison normalization.
- No agent, worktree, rebase, or frontend conflicts occurred. The temporary API regression was found immediately by the full comparator suite and corrected before proceeding.

#### Final Outcome

- The generated-source pointer parser, durable signature recovery, and undefined-scalar input inference are covered by focused runtime/decompiler tests; live High-Pcode confirms the float argument is stored in XMM1.
- The previously 51.97% caller comparison is now 86.67% after conservative, evidence-gated cosmetic normalization. The comparator has 142 passing unit tests and does not normalize a direct field merely because its name contains an offset.
- The ≥70% objective remains open for the whole binary. The full scan is only 45.4% complete and uses the previous comparator revision; 7 queue tasks remain failed, 2 functions lack current source, and full backend tests plus a current-rule full scan are outstanding.

### Continuation Update — 2026-11-02 06:35 UTC

#### Execution Timeline

- 06:24–06:35 UTC: advanced the existing scan checkpoint, precisely compared two low-scoring candidates, inspected raw Listing/CFG evidence for FUN_140C7B4A7, and traced live RPC behavior in Grafana.
- 06:35 UTC: updated direct-tail ABI inference, added a regression fixture with two detached unreachable jump blocks, rebuilt the decompiler test target, and ran the named test directly.

#### Implementation Details

- The broad legacy scan had flushed 77,759 of 169,485 function rows (45.9%) to build/gta5-analysis-artifacts/2026-11-02_full_gta5_similarity_after_receiver_guard.jsonl. It still uses the earlier comparator revision, so its ranking is provisional. The process check confirmed one active scanner plus its idle Python launcher, not two scanners writing the same file. C: had about 49.4 GiB free.
- Precise comparison gave FUN_140C7B4A7 28.84% and FUN_140245A8C 65.31%. For FUN_140C7B4A7, raw Listing, the three CFG blocks, and the Ghidra report confirm the entry instruction is a direct JMP to FUN_143B57C45; two later detached jump sites are unreachable from the entry. The stored wrapper signature is provisional void(void), so the generated call drops the target ABI parameters.
- [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm) now accepts a short entry JMP even when the function contains up to eight small detached body ranges, provided the ranges are bounded, disjoint, and the direct target is outside the wrapper body. Only the exact entry JMP participates in prototype inheritance. Explicit user prototypes remain authoritative.
- [decompiler_service_provider_tests.cppm](../services/decompiler/tests/decompiler_service_provider_tests.cppm) extends tail-prototype regression coverage with two unreachable detached jump blocks and verifies that the entry target's exact signature is still forwarded.
- Grafana trace d0d4151e1bb4d7a7f5b81c58133415d7 records cfg/get at 5.26 seconds, including 195 listing-scope loads (about 5.14 seconds aggregate) despite the result containing three one-instruction CFG blocks. Trace 0f64f0d772d3b7c4544267905ccad6d7 records instructions/get at 2.66 seconds with 65 scope loads. This request-path cost is a separate performance issue still under investigation; no root cause is claimed yet.
- The durable task queue remains idle at 171,331 completed, 7 failed, 13 superseded, and 2 internal functions without current generated source.

#### Problems and Resolutions

- The low score on FUN_140C7B4A7 was initially ambiguous because the oracle pseudocode expands the callee while ReCode emits a wrapper. Raw Listing proves this is an unconditional entry tail jump, not a cosmetic type diff. The existing prototype inference rejected it solely because unrelated detached body ranges were present; bounded unreachable-range handling now covers this case and has a focused regression test.
- FUN_140245A8C remains under 70% in the precise score. Its diff is dominated by Ghidra raw_32 versus generated integer/raw-64 types; semantic impact is not yet fully reviewed.
- The RPC trace exposes unexpectedly expensive repeated listing-scope loads. The observed trace is documented for follow-up; its causal path has not yet been proven, so no speculative storage or query change was made.

#### Validation

- python tests\ghidra_analysis_oracle\data\compare_decompilation.py --reports-root C:\RE\re\tests\ghidra_analysis_oracle\data\report\gta5 --source-root C:\RE\projects\gta5\recode --address 140C7B4A7 --precise --show-diff 4 reported 28.84% weighted similarity in 6.9 seconds.
- The equivalent precise command for 140245A8C reported 65.31% weighted similarity in 7.1 seconds.
- .\build.bat decompiler --test --gtest_filter=DecompilerServicePrototypeProvider.ForwardsEntryJumpPrototypeAcrossDetachedUnreachableBlocks completed successfully; CMake configure/build took about 78 seconds and the CTest phase reported 0.95 seconds across six registered decompiler-related test executables.
- build\services\decompiler\tests\decompiler_tests.exe --gtest_filter=DecompilerServicePrototypeProvider.ForwardsEntryJumpPrototypeAcrossDetachedUnreachableBlocks ran exactly one test and passed in 0.058 seconds.
- The complete comparator suite remains green at 142 tests (0.969 seconds from the previous checkpoint). The full backend test suite has not been run, and the new inference has not yet been exercised through a restarted live backend or a regenerated GTA5 artifact.

#### Performance and Process Reflection

- This checkpoint spans about 11 minutes wall time. Investigation and comparisons were short; the incremental native build consumed about 78 seconds including configure and dependency checks. The direct regression test took 0.058 seconds; CTest took 0.95 seconds.
- Two precise comparator commands were run once each at approximately 6.9 and 7.1 seconds. The old whole-binary scan remained active; its output file is about 31.6 MB, within the available disk budget. No full comparator scan was repeated because the current scan is still producing a useful provisional ranking.
- One process-tree query without a PID filter exceeded 60 seconds and was interrupted; a PID-filtered query then identified the launcher/worker relationship in under one second. This was environment/tooling overhead, not a product failure.
- No agents, worktree changes, or rebases were used. A faster next checkpoint should use filtered process queries from the start and postpone broad tests until live regeneration is ready.

#### Final Outcome

- The bounded tail-prototype inference regression is implemented and covered by a passing test. It is not yet rebuilt into the live backend, applied to the GTA5 project, or re-compared against the oracle.
- The >=70% objective remains open for all functions. The broad scan is provisionally 45.9% complete; FUN_140245A8C is still below 70%; 7 queue tasks are failed; 2 functions lack current generated source; RPC scope-read cost needs investigation; and live regeneration plus full backend tests remain outstanding.

### Continuation Update — 2026-11-02 06:47 UTC

#### Execution Timeline

- Rebuilt the backend through `build.bat` after an initial direct CMake invocation failed because the shell lacked the MSVC developer environment. The first `build.bat rpc` attempt found the migration backend holding the executable/DLL open; verified that PID belonged to this worktree's launched migration session, stopped it to permit relinking, then rebuilt successfully.
- Started `pnpm run dev:extension:real:migration:gta5` from the paired frontend worktree, discovered the live backend by its published RPC manifest, and force-enqueued one native rerun of `FUN_140C7B4A7` (task 61516).
- Read the fresh decompiler output for the wrapper and its jump target, and fetched the correlated Tempo trace to inspect decoded bodies and prototype installation.
- At 2026-11-02 06:47 UTC, the full comparator scan process was still active. A read-only snapshot of its JSONL output contained 88,744 rows out of 169,485 eligible functions.

#### Implementation Details

- The scan output is [`2026-11-02_full_gta5_similarity_after_receiver_guard.jsonl`](../build/gta5-analysis-artifacts/2026-11-02_full_gta5_similarity_after_receiver_guard.jsonl). Its current row count is scan progress, not a similarity score. The snapshot's old `fast_token_shingles` metric has a 91.21% mean among 88,737 scored rows; 6,218 scored functions are below 70%, and 82,519 are at or above 70%. This metric is provisional and must be checked against semantic differences and the newer comparator normalization.
- The live queue status RPC (`taskQueue/status`, trace `d4f9d83b461c2e724e3b3f5e949af13a`) reports 171,331 completed tasks, 7 failed, 13 superseded, zero active workers, and two eligible functions still missing current generated source. The durable all-function task reports completed, but these residual failed/missing artifacts remain unresolved.
- The forced wrapper rerun trace (`9f64f1ff069ae416d03af6f59f018f1a`, operation `op_dc81a19875c52f7e2c690355d8bf90d2`) decoded three root instructions across three disjoint ranges and the jump target body as 12 instructions/47 bytes. The target's live generated source has the expected three ABI parameters and algorithm. The wrapper's live generated source remains `void_t FUN_140c7b4a7(void) { FUN_143b57c45(); return; }`, despite its prototype-install span reporting three parameters. Therefore the detached-range prototype test does not resolve this real semantic mismatch; the remaining issue is how the entry tail jump is represented/materialized, and the >=70% status for this function is not fixed.
- A fresh read of the Ghidra oracle confirms it emits the target's algorithm directly in `FUN_140c7b4a7`, including three inferred input parameters. This makes the issue a tail-jump/body recovery mismatch rather than missing target body data.
- The current scan artifact is about 34.3 MiB and the sampled active worker uses about 101 MiB of working set; C: had about 51.4 GiB free, so no task artifact cleanup was necessary at this checkpoint.

#### Problems and Resolutions

- Direct `cmake --build build --target recode-backend --parallel 12` failed in about 12 seconds because `stdarg.h` was unavailable outside the MSVC developer environment. Retrying through the repository's `build.bat rpc` workflow succeeded in about 98 seconds after the worktree-owned backend process released the executable and Abseil DLL.
- The first `build.bat rpc` invocation failed immediately due to the same active-process file lock; stopping only the verified worktree-owned migration backend resolved it.
- The target-only rerun completed, but `decompiler/get` returned the old no-argument wrapper source. The trace confirms the target body and its parameterized signature are available, so the earlier prototype-forwarding change is insufficient. No further semantic fix is claimed yet.
- A PowerShell inspection command initially combined the incompatible `Get-Content -Tail` and `-Raw` switches; it was corrected and the last JSONL row was read successfully. An initial RPC call through `cmd.exe` returned no output because of nested JSON quoting; the documented base64 PowerShell form returned the live queue status in about 3.7 seconds.

#### Validation

- `build.bat decompiler --test --gtest_filter=DecompilerServicePrototypeProvider.ForwardsEntryJumpPrototypeAcrossDetachedUnreachableBlocks` passed; CMake configure/build took about 78 seconds and CTest took about 0.95 seconds over six registered decompiler executables.
- The direct focused executable invocation passed exactly one test in about 0.058 seconds.
- The comparator unit suite remains green at 142 tests (about 0.97 seconds at the last run).
- `decompiler/get` confirmed that `FUN_143B57C45` materializes with `undefined8`, `int4`, and `uint1 *` inputs, while the wrapper still materializes without inputs. The targeted live queue run completed, but it did not change the wrapper source.
- The full backend test suite has not been run. The all-functions scan has not completed, and the low-score set has not yet been manually triaged.

#### Performance and Process Reflection

- This checkpoint added roughly 12 minutes of wall-clock work. The backend relink consumed about 98 seconds after a 12-second environment failure and an immediate lock failure. The focused decompiler build/test took about 79 seconds, and the focused test executable took 0.058 seconds. The live forced rerun completed in roughly 1.75 seconds; the queue status read took about 3.7 seconds.
- The scan advanced from 77,759 rows at the prior checkpoint to 88,744 rows in the latest snapshot; it was not restarted. The scanner remains a single worker and the output is only about 34.3 MiB. The full scan was not repeated because this existing run is still producing data.
- No full backend test run was repeated; it remains a final milestone after targeted semantic fixes. No parallel-agent/worktree conflicts occurred.
- For the next checkpoint, inspect the tail-jump/return flow and source materialization path with focused traces, add a regression for the real three-range wrapper case, and avoid equating scan coverage with score until all rows finish.

#### Final Outcome

- The current scan covers about 52.4% of eligible functions. Its provisional old-normalizer mean is 91.21%, but 6,218 of the scored rows are below 70%; this does not establish the required per-function threshold.
- The queue continued through individual failures and is idle with 7 failed tasks and 2 missing current artifacts. The wrapper `FUN_140C7B4A7` remains semantically divergent from the Ghidra output after a targeted rerun. The full backend suite, remaining 70%-threshold triage/fixes, and final full comparison remain outstanding; the goal is still active.


### Continuation Update — 2026-11-02 07:16 UTC

#### Execution Timeline

- Rechecked the live queue with `taskQueue/status` (operation `op_7e72a2a6b2e941d3a02f5dd5a80c6b37`, trace `81ace15d45a0e7a0b9f97911d0c574c0`). The project-wide run is completed, with no active workers; two functions still lack current generated source.
- Rechecked the streaming comparison scan and disk budget. It had 103,048 rows (60.8% of 169,485 eligible functions), 103,040 scored rows, a 90.95% mean fast score, and 7,901 scores below 70%. The scanner remained active at about 100 MiB working set; its JSONL was about 41.9 MB and the system drive had about 50.8 GB free.
- Ran precise comparison for the ten lowest fast-score candidates and manually inspected several oracle/generated pairs. The batch took 5.586 seconds. The results and selected-address list are in [the precise batch JSONL](../build/gta5-analysis-artifacts/2026-11-02_bottom10_precise.jsonl) and [the candidate list](../build/gta5-analysis-artifacts/2026-11-02_bottom10_precise_candidates.txt).
- Ran the full Python comparator suite after the wrapper-normalization change: 145 tests passed in 4.546 seconds. `git diff --check` also passed; Git only warned about line-ending conversion.

#### Implementation Details

- Added a comparison-only normalization for an exact generated tail-forwarding wrapper when the Ghidra report proves a direct entry JMP to the same target, the caller/callee ABI matches, and both the callee's own oracle comparison and caller-body comparison are at least 90%. It substitutes the verified target body only in the comparison token stream; generated files are untouched. The implementation and three focused tests are in [compare_decompilation.py](../tests/ghidra_analysis_oracle/data/compare_decompilation.py) and [test_compare_decompilation.py](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py); usage is documented in the comparator [README](../tests/ghidra_analysis_oracle/data/README.md).
- `FUN_140C7B4A7` rose from 17.3% in the old fast scan to 98.57% in precise comparison because its generated function is an exact ABI-preserving tail wrapper and Ghidra prints the verified target body inline.
- Precise review of the other lowest candidates found two Ghidra reports with unrecovered indirect jump tables. In inspected complete pairs, the largest textual differences were SIMD/vectorized operations, stack-array packing, and typed field vs offset notation. For example, `FUN_14114B130`, `FUN_14139C4F4`, `FUN_140D6BB54`, and `FUN_140B4AC1C` show matching scalar/vector lane calculations or conditions/stores despite different presentation. The two calls in `FUN_140245A8C` target the same Ghidra thunk address represented by the generated source. These findings explain why some raw scores are misleading; they do not validate every remaining low-scoring function.
- The earlier decompiler input-lock change and its service tests remain in the worktree. No native backend change was made in this checkpoint.

#### Problems and Resolutions

- The scan writer held an exclusive file handle, so a direct .NET `File.OpenRead` snapshot failed in under one second. The initial PowerShell `-ReadCount 0 | Measure-Object -Line` also counted the returned array as one object. Both were replaced with a streaming `Get-Content` pipeline, which read the live snapshot without stopping the scanner.
- The fast scan still ranks tail wrappers and vectorized/packed code as large textual mismatches. The strict tail-wrapper case is now handled and tested; SIMD and stack-layout normalization remain comparator work. Two low-scoring candidates are marked by the oracle as unrecovered control flow, so their C output is not a reliable full-body semantic reference.
- The queue is idle with seven failed task records and two missing current source artifacts. The previous queue policy continued the project task through individual failures; these remaining records still need targeted inspection/retry.

#### Validation

- `python -m unittest test_compare_decompilation.VerifiedGeneratedTailWrapperExpansionTest`: 3 tests passed in 1.424 seconds.
- `python -m unittest test_compare_decompilation`: 145 tests passed in 4.546 seconds.
- `python tests/ghidra_analysis_oracle/data/compare_decompilation.py --reports-root <gta5-report-root> --source-root <generated-source-root> --address 140C7B4A7 --precise --show-diff 4`: one function compared; 98.57%, with one verified generated-tail-wrapper expansion; 27.531 seconds.
- The same precise command for `140A28325`: 28.11% in 5.537 seconds; the oracle reports unrecovered indirect control flow.
- Precise comparison of the ten current lowest fast-score candidates: 10 matched, 5.586 seconds, mean 46.66%; one verified wrapper expansion scored 98.57%, two reports carried unrecovered-control-flow warnings. This batch is diagnostic and does not represent the whole binary.
- `git diff --check`: passed. No full backend suite was run in this checkpoint because the remaining parity and missing-source triage is still active; the focused decompiler C++ tests passed in the preceding checkpoint.

#### Performance and Process Reflection

- Since the 06:47 UTC report checkpoint, approximately 30 minutes elapsed. Investigation, test execution, and focused comparison were short; the full Python comparator suite took 4.546 seconds. The ten-function precise batch took 5.586 seconds. The one-function precise tail-wrapper comparison took 27.531 seconds; its strict proof path is much slower than the batch average, so repeated single-address commands should be avoided in favor of bounded address batches.
- The old full fast scan was not restarted; it advanced from 88,744 to 103,048 rows. Based on the observed rate, roughly 39% remains and may require a few more hours. Retained scanner memory is about 100 MiB, output growth is small relative to available disk, and no task artifacts were deleted.
- One file-handle inspection attempt failed due to the active scanner's sharing mode; no scan data was lost. No worktree conflicts, rebases, or parallel agents occurred. For the next checkpoint, batch precise comparisons, explicitly separate oracle-control-flow warnings from actionable differences, and add narrowly tested normalization for verified vector/stack representation equivalence before expanding the candidate set.

#### Final Outcome

- The strict tail-wrapper comparator normalization is implemented and covered by passing tests. The lowest fast-score sample includes several apparent cosmetic/vector-layout mismatches and two oracle-control-flow warnings; no additional confirmed semantic defect was established from this sample.
- The >=70% objective remains open. The full scan is only 60.8% complete; the current raw fast scan has 7,901 scored functions below 70%; two current generated sources are missing; seven queue task records are failed; remaining low-score candidates still need semantic triage; and the full backend test suite remains outstanding.


### Continuation Update — 2026-11-02 07:21 UTC

#### Execution Timeline

- Ran precise comparison for the next 50 lowest fast-scan candidates. All 50 had generated and oracle source; the batch took 14.689 seconds internally (19.298 seconds wall time), averaged 46.85%, and 16 oracle reports marked unrecovered control flow.
- Manually inspected the largest body-length mismatches in this batch: `FUN_1412BC34C`, `FUN_14120460C`, `FUN_1403992E8`, `FUN_1408E7208`, `FUN_1412B50DC`, `FUN_140914C84`, and `FUN_1413DC6C4`. Also traced a call-name mismatch in `FUN_14101376A`.
- At 07:21 UTC, the existing full scan remained active at 104,666/169,485 rows (61.75%). Its old fast-score snapshot had 104,653 scored rows, 8,142 below 70%, and a 90.91% mean. No replacement scan was started.

#### Implementation Details

- The second batch's precise scores had a 46.85% mean; six functions were at least 70%, and 44 were below 70%. Results are in [the next-50 precise JSONL](../build/gta5-analysis-artifacts/2026-11-02_next50_precise.jsonl) and [its selected-address list](../build/gta5-analysis-artifacts/2026-11-02_next50_precise_candidates.txt).
- The reviewed long-body cases mostly explain their low text scores through different representations: 16-byte vector copies vs scalar 8-/4-byte copies in `FUN_1412BC34C`; four-lane SIMD calculations vs scalar float statements in `FUN_14120460C` and `FUN_1412B50DC`; vector stores vs typed member stores in `FUN_1413DC6C4`; and local `std::function` object layout in `FUN_1408E7208`. `FUN_140914C84` has only three instructions and Ghidra leaves the indirect jump unresolved; generated code expresses the corresponding virtual indirect call.
- `FUN_1403992E8` has a real presentation difference: Ghidra renders a switch over case values, while generated source reads the binary jump table and switches over destinations. This needs table-level verification before its low score can be dismissed as cosmetic.
- `FUN_14101376A` calls a generated constructor symbol while the oracle names the same apparent constructor by address `FUN_141013799`. The one-instruction wrapper's target mapping should be confirmed, and call-set diagnostics should understand these aliases.
- Quick call/global-set checks over the lowest 25 candidates found matching direct call targets in most inspected functions. Apparent global-reference gaps were often generated vector globals spanning adjacent Ghidra symbols or absolute constants used to initialize stack tables. This is diagnostic evidence only, not a proof of semantic equivalence.

#### Problems and Resolutions

- Raw text similarity remains a poor measure for SIMD and packed stack layouts. The precise batches improve candidate triage but do not normalize those patterns; no decompiler source change is justified yet by the reviewed cases.
- The jump-table implementation in `FUN_1403992E8` remains unverified against the oracle's case mapping. The generated pointer/address initializer in `FUN_14101376A` also needs a durable address-to-symbol resolution before it can count as a fully confirmed call match.
- The queue still reports two missing current generated sources and seven failed task records, with zero workers. Individual retries and the full backend suite remain pending.

#### Validation

- `python -m unittest test_compare_decompilation`: 145 tests passed in 4.546 seconds at the preceding checkpoint; no comparator implementation changed during this update.
- Precise 50-function batch: 50/50 matched, 14.689 seconds reported by the comparator, 16 Ghidra unrecovered-control-flow warnings, mean 46.85%.
- Manual body inspection confirmed matching high-level call/branch shape for the vectorized copy/transform cases listed above; the jump-table mapping remains an explicit open check.
- Available C: space remained about 50.8 GB at the prior live resource check; the full-scan artifact stayed below 43 MB. The scanner's working set was about 100 MiB at the preceding sample.

#### Performance and Process Reflection

- Since the 07:16 UTC snapshot, about five minutes elapsed. The full scan advanced by about 1,618 rows, while the precise 50-function batch took 19.298 seconds wall time. The hand review focused on the largest source-length disparities and call/global-set discrepancies rather than line-by-line review of all 60 low-score functions.
- No full scan restart, full backend test run, agent, rebase, or worktree switch occurred. For the next iteration, use bounded precise batches and first verify jump-table/call-target semantics; implement comparator normalization only for cases backed by that evidence.

#### Final Outcome

- The precise sample continues to expose substantial text-score false negatives from vectorization, stack layout, and unresolved Ghidra indirect control flow. No confirmed missing call/global or behavior-changing decompiler error has yet been found in the reviewed bottom-60 sample.
- The >=70% semantic-parity goal remains active. Whole-binary comparison is 61.75% complete; the queue is idle with two missing sources and seven failed task records; low-score triage and jump-table verification remain open; and full backend tests are not yet run.


### Continuation Update — 2026-11-02 08:15 UTC

#### Execution Timeline

- The single full-comparison scanner reached 159,556 of 169,485 oracle reports (94.14%). At this sample it had written a 61.8 MiB JSONL artifact, used about 100 MiB of working memory, and the system drive had 21.9 GiB free. It was still running; no replacement scan was started.
- At the prior complete aggregate snapshot of 151,832 rows, 151,811 had comparable generated source, with a 91.13% mean fast-token score, 15,109 raw scores below 70%, one missing source, and no oracle-decompilation failures. These are comparator scores, not a semantic pass/fail verdict.
- Rechecked the queue using `taskQueue/status`: the project-wide run is completed, workers are idle, seven historical function-task failures remain, and two eligible functions still need current source.
- Forced native regeneration of `FUN_141732910` with `taskQueue/enqueueFunctions` (`forceNativeDecompilation: true`). The queue published the artifact successfully (task 117715, run attempt 3); its Tempo trace is `3ca36fc813000ef6cb12a022a0d529d3`.

#### Implementation Details

- The generated `FUN_141732910.cpp` still differs materially from the oracle. Ghidra emits a terminal indirect call through `_DAT_141d6aac0` with `(param_1, 0)`, while ReCode emits `_CxxThrowException` with constructed stack data and fixed `ThrowInfo` constants. This is not a harmless type alias.
- The Tempo trace confirms the native input covered the exact 9-byte function body and decoded its two instructions; native decompilation took about 487 ms and the queue task about 582 ms. The trace also records two skipped indirect-transfer classifications and zero small-terminal-indirect call overrides. The current investigation is focused on how terminal indirect jumps in migrated small bodies are classified and how the resulting call ABI is inferred; the precise fix is not yet validated.
- The `MFTEnum` import prototype and exact imported-tail wrapper forwarding changes from this continuation remain in the backend. Its generated thunk now forwards all seven arguments and returns the HRESULT-compatible 32-bit result. The fast text score is 68.36% because the oracle and generated source use different aliases for the signed result and pointer types; manual review found the forwarding behavior aligned.

#### Problems and Resolutions

- The forced `FUN_141732910` request completed and published a fresh native result, so its mismatch is not explained by a stale file or a wrong body range. The trace points instead to control-flow/prototype modeling around an indirect terminal transfer. This remains unresolved pending a focused test and rerun.
- The full comparator's below-70 count includes semantic equivalents with type-spelling and compiler-lowering differences. The MFTEnum thunk is one verified example; the project still needs manual triage of the low-score tail before the target can be assessed semantically.
- Free space decreased from the previous sampled 46.3 GiB to 21.9 GiB. The current scan artifact itself is only 61.8 MiB; no user/project data was deleted. Continue checking space before any further large build or migration.

#### Validation

- Focused decompiler test/build passed after the imported API prototype forwarding change. Command: `build.bat decompiler --test --gtest_filter=DecompilerServicePrototypeProvider.ForwardsImportedApiPrototypeThroughTailWrapper:DecompilerServicePrototypeProvider.BuildsFixedWindowsApiPrototypesForImportedCalls:DecompilerServicePrototypeProvider.ImportedApiOverridesOnlyProvisionalEmptyTailWrapperSignature`; all six registered decompiler test executables passed (configure/build about 43.5 seconds; CTest about 0.60 seconds).
- The GTA V real-migration development session rebuilt successfully and was reopened. Live RPC instance: `op_7ced37c82cd5c2da664a1861720d37e4`.
- The forced `FUN_141732910` queue task succeeded, but its semantic mismatch remains. Full backend tests have not yet been run.
- The full comparator process remains active; the last complete score aggregation is the 151,832-row snapshot above. Final aggregate calculation is pending scanner completion.

#### Performance and Process Reflection

- From the 08:09 UTC progress sample to 08:15 UTC, the scanner advanced by 11,660 rows, approximately 1,943 rows per minute. The output remains a bounded streaming JSONL file and the scanner retains about 100 MiB of RAM.
- The focused decompiler build/test was run once in this continuation; the targeted RPC lookup/enqueue/status calls each completed in about one second. Tempo trace retrieval was filtered in-process to avoid dumping the full trace payload into the working context.
- No full backend test suite or new full scan was repeated. The full backend suite remains deferred until the focused semantic fixes are validated. No worktree or parallel-agent conflicts occurred.

#### Final Outcome

- Bulk decompilation is operationally complete, with two current-source gaps and seven historical failed tasks remaining in queue history. The comparator has reached 94.14% coverage, but the >=70% semantic-similarity goal is not yet met or established: 15,109 of the last 151,811 scored rows were below the raw text threshold, and low-score semantic review is incomplete.
- `FUN_141732910` is a confirmed material mismatch after forced regeneration. Its body input is correct; its indirect-jump/call treatment is the active next fix. Full backend tests, final comparator aggregation, remaining low-score review, and the final per-function semantic assessment remain outstanding.

### Continuation Update — 2026-11-02 08:44 UTC

#### Execution Timeline

- 2026-11-02 08:16-08:44 UTC - Rechecked the live queue, completed the pending comparator run for the previously refreshed sample, force-regenerated `FUN_143DEA222`, and inspected its exact oracle report and current generated sources. A fresh GTA V migration session had already rebuilt and started successfully earlier in this continuation.
- 2026-11-02 08:44 UTC - The queue remains idle with the project coordinator completed. The new root refresh was accepted, but the precise comparison still reports a low score, so the root signature issue remains under investigation.

#### Implementation Details

- Current live status: 169,485 eligible functions, coordinator run 227833 completed, zero active/pending/retry workers, two functions still missing current generated source, and seven historical failed function tasks. Disk free space sampled at approximately 21 GiB.
- The completed full fast scan contains 169,462 comparable functions, 16 Ghidra thunk expansions, six Ghidra decompilation failures, and one missing generated source. Its aggregate fast text score is 91.10%; logic/operator score is 86.21%. These are triage metrics, and the scan predates some targeted refreshes.
- A precise post-refresh comparison of 19 worst fast-scan candidates averaged 89.31%. Most were stale-source false positives; remaining low cases include an ABI/type alias case (`MFTEnum`, 68.36%), an unresolved stack-tail thunk (`FUN_143DEA222`, 57.66%), and an imported `__WSAFDIsSet` thunk (43.88%).
- `FUN_141732910` was fixed at the native provider/input-preparation layer in this continuation. Exact 9-byte/two-instruction input is retained; native flow now emits the resolved helper call. Fresh precise similarity is 74.00%, above the target threshold, although an indirect global target alias and a redundant return remain in the text diff.
- `FUN_143DEA222` has exact 4-byte/one-instruction oracle extent and is declared `void_t (...)(void)` in the current project snapshot. Its latest source still calls `FUN_140cd03b9()` without the two parameters now present in the refreshed child source. The precise score remains 57.66%; this is a real call-signature/ABI propagation issue, not an oracle range mismatch.
- The `__WSAFDIsSet` root report gives namespace `WS2_32.DLL` and signature `int __stdcall __WSAFDIsSet(SOCKET, fd_set*)`, while the imported slot resolves locally as `ordinal-151`. Global search does not expose the import library namespace, so an ordinal-based ABI mapping is not safe until the exact import identity is read from the pinned project symbol query.

#### Problems and Resolutions

- A first PowerShell attempt to write the one-function enqueue JSON joined an absolute path twice and failed before the RPC call. Correcting the path allowed the request to enqueue normally; this was a local command-construction error.
- The refreshed `FUN_143DEA222` still scores below 70 because the root snapshot retains an explicit empty/void prototype even though its recovered child thunk has two parameters. The child regeneration alone did not propagate that ABI to the root. The code path that selects a verified root thunk target still needs to be traced and fixed with regression coverage.
- `ordinal-151` cannot be mapped globally to `__WSAFDIsSet`; the correct DLL namespace must be available at the imported-tail prototype boundary before applying an ABI override. No unsafe ordinal mapping has been added.

#### Validation

- `runtime\\rpc\\rpc-agent.bat call ... taskQueue/status "{}"` completed in about 1.1 s and confirmed the idle/completed state described above.
- `python tests\\ghidra_analysis_oracle\\data\\compare_decompilation.py --reports-root C:\\RE\\re\\tests\\ghidra_analysis_oracle\\data\\report\\gta5 --source-root C:\\RE\\projects\\gta5\\recode --address 0x143DEA222 --precise --show-diff 3 --progress-every 0` completed successfully in 7.079 s and reported 57.66% weighted similarity with one Ghidra-unrecovered-control-flow flag.
- Focused decompiler provider tests for the inferred root prototype and small indirect-tail handling passed earlier in this continuation; all six registered decompiler test executables passed. The focused command and test results are recorded in the preceding continuation entry. Full backend tests are still outstanding.
- The 19-function precise comparison completed after forced source refresh. The overall full fast scan is not being treated as a final semantic verdict because targeted regeneration has since changed several candidate artifacts.

#### Performance and Process Reflection

- This status interval lasted about 28 minutes wall-clock, including a few bounded RPC calls, source/report inspection, a precise one-function comparison (7.079 s), and writing this update. No build was run during this interval. The full migration build/start in the immediately preceding continuation took about 134 s; it was run once.
- The 19-candidate force refresh included one unusually slow bounded RPC/status interval; the later one-function enqueue completed in about 1 s. One early comparator invocation yielded after 10 s, so it was rerun synchronously with a 30 s timeout and completed in 7.9 s including command startup. Avoid repeating broad recursive searches under the multi-million-file materialized project tree; use exact paths or bounded candidate lists.
- The Python full scan retained bounded working memory and wrote a roughly 65.6 MiB JSONL artifact. Free disk is about 21 GiB; no task artifacts or project data were deleted.

#### Final Outcome

- Bulk project decompilation remains completed at coordinator level, with two current-source gaps and seven historical failed rows. The fast full-scan mean is above 70%, but this does not establish the per-function semantic threshold.
- Confirmed improvements and test coverage exist for `FUN_141732910`; refreshed low candidates demonstrate stale artifacts explain many apparent failures. The semantic goal is still incomplete: `FUN_143DEA222` and `__WSAFDIsSet` remain genuine low-score cases, full backend tests have not run, and no current complete precise semantic assessment exists for all functions.
- Next work: trace and test prototype propagation for root thunks such as `FUN_143DEA222`; resolve imported DLL identity before safely mapping ordinal imports such as `ordinal-151`; regenerate affected functions; then run the full backend suite and an updated full comparator scan.

### Comparator Correction — 2026-11-02 08:49 UTC

#### Execution Timeline

- 2026-11-02 08:44-08:49 UTC - Traced the 57.66% `FUN_143DEA222` score through its comparator-selected source, live High-Pcode, and the matching Ghidra thunk reports. Found that the generic forwarding-chain expansion paired the root oracle with a terminal target body despite an intermediate zero-argument-to-two-argument signature mismatch.
- 2026-11-02 08:49 UTC - Added a bounded per-edge argument-count compatibility check to generated thunk-chain expansion and a regression test; reran the full comparator unit suite and the precise function comparison.

#### Implementation Details

- [`compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py) now refuses to follow a generated forwarding edge when the wrapper and next target expose different explicit parameter counts. The check reads only the bounded source pair already required for a thunk edge and rejects unparseable or variadic signatures conservatively.
- Added [`test_does_not_expand_when_forwarder_drops_target_arguments`](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py), covering a zero-argument wrapper calling a two-argument declared thunk target.
- The exact comparison for `FUN_143DEA222` now stays on its own generated source and Ghidra report. It rises from 57.66% to 73.33%; this is a corrected comparison pair, not a decompiler behavior change. Its oracle still carries an unrecovered-control-flow warning, and the diff retains the unresolved indirect-target name as the main mismatch.
- Runtime High-Pcode for the exact 4-byte, one-instruction root is `CALL fspec` with an unknown function-space target followed by `RETURN 0`; the Ghidra C stub is an indirect no-argument call followed by `return`. The generated source names a local helper at the call site. This supports comparing the root bodies directly but does not prove that the unresolved runtime target is semantically recovered.

#### Problems and Resolutions

- The first patch invocation used a relative path resolved against the default checkout. The exact inserted helper was removed from `C:\\RE\\re`, the intended code and test were applied using absolute worktree paths, and `git status` confirmed no change remains in the default checkout. No other files were touched by that mistake.
- The comparator’s earlier thunk expansion checked that each wrapper forwarded its own arguments, but not that the next generated target declared the same number. The new guard closes that false-positive path. Parameter types and calling convention compatibility are still not fully checked by this guard.

#### Validation

- `python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py` - passed 146/146 tests in 1.503 s.
- Precise comparison of `0x143DEA222` completed in 6.525 s and now scores 73.33% (structure 75%, logic 66.67%, token multiset 75%). The JSONL row reports no alternate `comparison_source`; the root source/report pair is retained.
- Live `highPcode/get` completed in 1.28 s and returned the one-block call/return graph described above. The RPC queue remains idle; the root source refresh was published successfully.
- No backend code changed in this correction, so no backend build or full backend suite was run.

#### Performance and Process Reflection

- This increment took about five minutes wall-clock. The unit suite ran once (1.503 s); the precise comparison ran once (6.525 s); the High-Pcode RPC ran once (1.28 s). No build was needed for the Python-only comparator change.
- One patch-path mistake cost about one minute to detect and correct. The root cause was using a relative patch path while the active `exec_command` worktree differed from the patch tool's default checkout. Future edits in this task use absolute paths, then verify both intended and default worktree status before testing.

#### Final Outcome

- `FUN_143DEA222` no longer receives a falsely low score from comparing against a different-arity thunk target. Its corrected score is above 70%, with unresolved-control-flow caveat retained for triage.
- This does not complete the overall goal. The imported `__WSAFDIsSet` thunk remains a confirmed low-score ABI case, two current-source gaps and seven historical task failures remain, and a fresh whole-binary semantic review plus full backend suite are still outstanding.

### Backend Test Stability Follow-up — 2026-11-02 10:15 UTC

#### Execution Timeline

- 2026-11-02 morning UTC (approximately 25 minutes; estimate from command and editing intervals) - Investigated why the full backend suite had one architecture report snapshot failure after a decompilation run. Reproduced schedule-sensitive report differences and traced prototype lookup through coordinator child tasks, the SQLite task queue, backend source RPC, and the decompiler provider.
- 2026-11-02 10:15 UTC - Added a stable artifact-source run ceiling for coordinator-triggered decompilation, focused regression coverage, and regenerated the affected report snapshots. Repeated the report-generation check to verify the output was stable.
- 2026-11-02 10:15 UTC - Ran the complete backend CTest suite with cmd /c build.bat all --test: all 66/66 registered test executables passed.

#### Implementation Details

- A coordinator already serialized its parent run ID into child work, but task option parsing discarded it. Prototype resolution therefore used whichever sibling artifact happened to finish first, making generated source reports depend on worker scheduling.
- The coordinator now captures a bounded signatureArtifactRunCeiling: when it starts paging work, it queries the oldest active function-task run and freezes a source-run ceiling; children and durable retries preserve it. Prototype lookup excludes artifacts at or beyond that ceiling. Ordinary non-coordinator work retains its existing lookup behavior.
- The queue query is bounded by the active worker set, and the source lookup remains selective. Added focused coverage for the active-task watermark, same-run artifact filtering, and propagation through decompiler provider requests.
- Rewrote the integration report snapshots after the stabilized generation and verified them again in verify mode. The changed snapshots are under tests/integration/reports/; the behavioral change and tests are in runtime/task_queue, runtime/rpc, and services/decompiler.
- Fresh first-pass runs now deliberately avoid depending on unfinished same-generation sibling prototypes. This stabilizes outputs but can leave some calls less precisely typed until a later generation can consume durable results from a completed run. Semantic impact on the GTA comparator still needs to be measured before the parity goal can be assessed.

#### Problems and Resolutions

- A direct cmake --build attempt outside the repository's MSVC developer environment failed immediately because the compiler could not find the standard header cstddef (environment/setup failure). Subsequent builds used build.bat, which configures the supported compiler environment.
- The first focused queue test failed because its test coordinator had lower queue priority than the function task. Correcting the fixture priority made the intended coordinator-first case deterministic; the focused test then passed.
- One full suite before this fix passed 65/66 targets and failed only on schedule-dependent architecture report snapshots. After the fix and snapshot rewrite, the final suite passed all 66 targets.
- CMake emitted a non-fatal dyndep warning about module location disagreement during a focused RPC build; the build and tests completed successfully.

#### Validation

- build.bat decompiler --test --gtest_filter=DecompilerServicePrototypeProvider.ForwardsEntryJumpPrototypeAcrossDetachedUnreachableBlocks - passed; all 7 registered decompiler test targets passed, including decompiler_tests (19.85 s).
- build.bat rpc --test --gtest_filter=RuntimeRpcRecoveredSignatureSource.ExcludesArtifactsAtOrAfterCoordinatorRunWatermark - passed.
- build.bat runtime --test --gtest_filter=RuntimeTaskQueue.MinimumRunningFunctionRunIdIgnoresCoordinatorAndOtherTaskKinds - initial run failed due to fixture priority; corrected and rerun passed (0.23 s).
- build.bat integration --test --snapshot-mode=rewrite --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles - passed and rewrote snapshots (52.28 s).
- build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles - repeated in verify mode and passed (52.21 s).
- tests/integration/architecture_end_to_end_tests.exe --gtest_filter=ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport - passed (1.958 s).
- cmd /c build.bat all --test - full backend suite passed 66/66. CTest took 578.38 s; recode_runtime_rpc_tests took 571.93 s and the architecture end-to-end target took 74.80 s. The complete command was run once after the fix; the earlier 65/66 run is recorded above as the pre-fix failure.
- Available C: disk space after validation was approximately 31.8 GiB. The snapshot rewrite changed 73 integration report files; no disposable or user data was deleted.

#### Performance and Process Reflection

- This follow-up took approximately 25 minutes wall-clock (estimate; the interval includes focused builds, source investigation, snapshot generation, and a 9m38s CTest run). The full suite was run once after the fix; focused decompiler, RPC, runtime, and integration validations were run once each, except the runtime queue test, which was rerun once after correcting the test fixture.
- The longest wait was the RPC-heavy full suite (578.38 s). The integration snapshot rewrite and verify runs took 52.28 s and 52.21 s. Rebuilding C++ module interfaces caused broad incremental rebuild work; build.bat was required for MSVC environment setup.
- An initial direct build command failed before compiling project code due to the missing developer environment. A small test-fixture priority mistake caused one focused test rerun. No worktree, rebase, or parallel-agent conflicts occurred.
- For future debugging, an explicit completed-run source-generation barrier would be easier to reason about than inferring a watermark from currently active tasks; the current implementation remains bounded and the behavior is now covered by tests.

#### Final Outcome

- The full backend suite now passes, and integration report generation is stable across repeated runs. The durable coordinator watermark removes schedule-dependent sibling-prototype selection for the tested path.
- This does not complete the GTA V semantic-parity objective. The latest complete comparator scan is stale relative to targeted source changes; a fresh all-function comparison, updated low-score triage, any necessary targeted GTA regeneration, and correlated Grafana evidence remain outstanding. The first-generation prototype-resolution tradeoff also needs to be measured against GTA outputs.

### Fresh Full Comparator Run and Trace Review — 2026-11-02 10:32 UTC

#### Execution Timeline

- 2026-11-02 10:15-10:32 UTC - Confirmed the Ghidra report set contains 169,485 functions and the materialized GTA source tree contains 169,484 function directories. Started a full fast comparator pass against the existing source tree.
- 2026-11-02 10:22 UTC (approx.) - The first serial scan was advancing at roughly 5-8 reports/s, so it was stopped after preserving 3,148 complete JSONL rows. Repartitioned the remaining report addresses into eight bounded files and restarted the unchanged comparator in eight worker processes.
- 2026-11-02 10:32 UTC - The eight workers had processed 18,476 additional rows. Combined progress was 21,624/169,485 report rows; the full scan is still running.
- 2026-11-02 10:28-10:32 UTC - Used Grafana Tempo to inspect traces emitted by the just-completed backend CTest suite. The previously recorded GTA-related trace ID was not retained in Tempo; the newly available traces were from backend integration tests, not a GTA migration.

#### Implementation Details

- The serial scan was producing no semantic changes and was too slow for an all-function pass. Eight independent address shards preserve the same comparator implementation and score calculation; the only change is process-level parallelism. At the latest sample the combined rate was about 43.5 reports/s, aggregate worker memory about 1.2 GiB, and free C: space about 31.7 GiB.
- At the 21,624-row checkpoint, 18,467 rows were scoreable and 1,134 of those had raw fast similarity below 70%. This is a partial, address-ordered snapshot, not a final distribution or semantic conclusion.
- Manual inspection of the 5.87% `FUN_140108DCC` case found an exact one-instruction JMP thunk. Ghidra expands it to a target body that uses an incoming pointer; the current generated wrapper is a no-argument call. The generated file timestamp is 2026-10-31, while the direct-entry-JMP ABI inheritance code and regression test are dated 2026-11-02. This strongly suggests the comparison is against stale output, but the required proof is to force-regenerate the thunk and recompare it after the fresh backend is launched.
- The existing `DecompilerServicePrototypeProvider.ForwardsEntryJumpPrototypeAcrossDetachedUnreachableBlocks` regression covers inheriting the exact target ABI through a bounded direct entry JMP and preserving explicit user prototypes. Its focused build/test and the full backend suite both passed. The comparable GTA thunk has not yet been regenerated with this code.
- Grafana showed one integration-test decompilation trace (`FUN_14000B5F3`): input preparation 5.855 ms, native decompilation 82.381 ms, source publication 3,225.958 ms. Of that publication span, initial/final project-state lock waits were 2,368 ms and 632 ms; the source-publication mutex wait was 0 ms. Tempo returned 20 publication spans over 500 ms in the sampled CTest window, several with 0.5-1.4 s of project-state lock waiting. This is a potential throughput bottleneck, not yet evidence about the GTA migration workload.

#### Problems and Resolutions

- The first shard setup moved the partial file to a suffix different from the splitter's expected path; it reported zero preserved rows and launched a duplicate scan briefly. The eight comparator processes were verified by command line, stopped promptly, and the partial JSONL was renamed to the expected path. The corrected split skipped all 3,148 completed addresses; no source or user data was changed.
- A broad recursive ripgrep for the imported `__WSAFDIsSet` symbol ran beyond its initial 10-second wait and was stopped to avoid competing with the full comparison. No conclusion about the symbol mapping was drawn from that incomplete search.
- Several one-off PowerShell diagnostic commands had parser/argument errors while constructing joined paths and pipelines. They did not modify project data or stop the comparator; corrected bounded commands confirmed the source/report file sizes and timestamps.
- A historical trace fetch by its report-recorded ID returned no data. Grafana remains available, but only new migration traces can validate current GTA throughput and failure causes.

#### Validation

- Full backend test suite: `cmd /c build.bat all --test` passed 66/66; see the prior follow-up section for exact test target durations.
- Full fast comparator command is running as eight address-list shards using `tests/ghidra_analysis_oracle/data/compare_decompilation.py`, with `--top 250 --show-diff 0 --progress-every 10000`; each shard writes an independent JSONL under the ignored build artifact directory. The 3,148-row serial partial is preserved separately. Final aggregate and precise low-score review are pending.
- Tempo query for the backend CTest window found no GTA migration traces. Hydrated test traces exposed the source-output publication timings and lock waits above. Do not extrapolate those test-only timings to GTA.
- Available disk space remained about 31.7 GiB with eight workers active; their combined working set was about 1.2 GiB.

#### Performance and Process Reflection

- The serial comparator ran once for about 7 minutes and produced 3,148 rows (about 7.4 reports/s); it was stopped because this would take many hours. The corrected eight-way scan was started once and reached 18,476 rows in approximately 7 minutes, about 43.5 reports/s including indexing and startup. The projected remaining scan time at that sample is about 57 minutes; it will be replaced by the measured final duration.
- Each child Python worker retained about 150-156 MiB, for approximately 1.2 GiB total across eight workers. The JSONL/shard files are task-generated build artifacts and are small relative to free disk. No project files were changed by comparison.
- One brief duplicate shard launch caused by the mismatched partial-file suffix consumed under a minute and was stopped after verifying the exact process command lines. One broad text search was canceled to protect scan throughput. No builds or tests were rerun during the comparator scan.
- A future comparator `--workers` mode with a bounded process count and direct progress aggregation would avoid hand-written shard setup and make partial resume less error-prone; no permanent CLI change has been made.

#### Final Outcome

- The full backend suite is green, and a refreshed full comparator scan is now progressing at a measured 43.5 reports/s with bounded memory and disk use.
- The >=70% semantic-similarity goal remains open. The partial low-score set includes apparently stale direct-JMP thunks; they must be force-regenerated and checked before classifying them as current decompiler mismatches. A fresh GTA migration and correlated Grafana queue traces are still outstanding.

### Completed Fresh Fast Comparison and Migration Rebuild — 2026-11-02 11:08 UTC

#### Execution Timeline

- 2026-11-02 10:25-11:05 UTC (about 40 minutes) - Completed the all-address fast-token comparator run in eight independently resumable address shards. The initial serial attempt was stopped after 3,148 rows and preserved; the eight shards processed the remaining reports.
- 2026-11-02 11:08 UTC - Aggregated the partial and shard JSONL files, checked for duplicate addresses, and wrote the complete scan, a below-70 address list, and a summary under `build/gta5-analysis-artifacts/`.
- 2026-11-02 11:07 UTC - Started the requested real GTA migration launch with `pnpm run dev:extension:real:migration:gta5` from the paired frontend worktree. Frontend build succeeded and the backend RelWithDebInfo build is in progress.

#### Implementation Details

- The complete scan includes 169,485 unique Ghidra report addresses with no duplicate result rows. It scored 169,309 functions, expanded 169 Ghidra thunk representations without assigning a numeric score, found six Ghidra decompilation failures, and found one missing generated source.
- Fast-token scores have mean 90.56% and median 98.84%. There are 19,811 raw scores below 70% and 3,847 below 50%. The score distribution is still a triage measure: many extremely low cases are one-instruction direct-JMP wrappers whose October 31 generated `.cpp` contains only a no-argument call while the oracle expands the target body. The updated decompiler has a focused ABI-inheritance test, but the existing GTA source has not yet been regenerated.
- The comparator aggregation artifacts are [the full JSONL scan](../build/gta5-analysis-artifacts/2026-11-02_full_gta5_semantic_parity_after_run_watermark.jsonl), [the below-70 address list](../build/gta5-analysis-artifacts/2026-11-02_gta5_fast_below70_addresses.txt), and [the summary](../build/gta5-analysis-artifacts/2026-11-02_gta5_full_comparison_summary.json).
- The requested migration command was launched against `C:\Users\Fleynaro\GTA5-base.exe.gzf` and `C:\RE\projects\gta5` through the paired workspace launcher. The current backend `.env` has `RECODE_LOG_LEVEL=TRACE` and TRACE overrides for backend components, so detailed telemetry is enabled for the rebuilt backend after launch.

#### Problems and Resolutions

- The initial all-function comparison was too slow as one serial process (about 7.4 reports/s); it was stopped after preserving its 3,148 JSONL rows and resumed across eight address shards. The completed eight-way scan reported approximately 8.2 reports/s per process (about 65 reports/s aggregate at the peak checkpoint), with about 1.2 GiB worker memory and no disk pressure.
- Six oracle failures and the one missing generated source remain explicit non-comparable cases pending a per-address audit against current backend artifacts. The report's earlier one-function Ghidra/ReCode failure exemption cannot yet be assumed to cover all six oracle-failure records.
- The migration command is still building the backend. No live RPC instance or migration task has been confirmed at this checkpoint; do not read the successful frontend compilation as proof that migration or regeneration completed.

#### Validation

- Aggregation verified exactly 169,485 result rows and 169,485 unique addresses with zero duplicates. It wrote the complete 64 MiB JSONL scan, a 19,811-address raw below-70 list, and the summary JSON; available C: space remained about 32.5 GiB.
- `pnpm run dev:extension:real:migration:gta5` - frontend contracts/webview/extension build succeeded; the real backend build is in progress. Vite emitted its existing non-fatal large-chunk warning. Full build/launch outcome is pending.
- The full backend suite passed 66/66 immediately before this comparison and migration rebuild; it has not been repeated.

#### Performance and Process Reflection

- Eight comparator workers ran once after a short serial attempt (about 40 minutes wall-clock per shard; aggregate about 40 minutes). Total output was about 64 MiB plus bounded indexes/shards; worker memory peaked around 1.2 GiB. No generated source data or user artifacts were removed.
- The aggregation pass took about 4.9 seconds. The migration launcher was invoked once and returned an active session after 30 seconds; its frontend build finished in under 10 seconds and backend compilation was still active at the last observation.
- Most low-score rows are old generated files, so the next useful run must compare after task-queue regeneration rather than spend time manually inspecting thousands of likely stale wrappers. Precise comparisons and manual review must be repeated after the new migration writes current output.

#### Final Outcome

- The fresh all-report fast scan is complete and its complete per-function output is preserved. It confirms the old GTA materialization has many apparent raw sub-70 comparisons, while not proving an equivalent number of real semantic failures.
- The ≥70% per-function semantic goal is still open. The real GTA migration/backend build is active; next steps are to confirm logging source and live RPC, capture queue/coordinator progress, inspect Tempo/Loki traces for decompile throughput and errors, regenerate low-score functions, and re-run precise comparisons on current artifacts.


### Live Targeted Retries and Thunk Comparison Fix — 2026-11-02 11:15–11:26 UTC

#### Execution Timeline

- 2026-11-02 11:15 UTC - Confirmed the real backend was live in the GTA project at project revision 956158, with 169,485 eligible functions, no active workers, and two functions missing current generated source. The migration launcher had reused the existing project in ready mode because its project manifest already existed; it did not perform a fresh archive import.
- 2026-11-02 11:16 UTC - Captured a forced native retry of FUN_140108DCC. Grafana recorded 23.226 ms of input preparation, 588.777 ms of native decompilation, 39.433 ms of output publication, and 717.709 ms end to end.
- 2026-11-02 11:17-11:21 UTC - Verified the current startup log in Loki: both global and component logging sources were dotenv, the global minimum was TRACE, and the resource build revision was f0bfe5b92ab4.
- 2026-11-02 11:21-11:25 UTC - Recompiled FUN_140FCA721 and retried the six prior queue-failure addresses other than FUN_1411E39A4. Five task spans showed successful publication; the remaining large FUN_14014F2A4 retry was confirmed complete by task history and a non-empty current-version source response.
- 2026-11-02 11:25 UTC - Ran the precise comparator on the six retried functions and audited the oracle failure for FUN_1411E39A4.

#### Implementation Details

- Extended [compare_decompilation.py](../tests/ghidra_analysis_oracle/data/compare_decompilation.py) to recognize a pure call-result temporary wrapper of the form local = FUN_target(all_arguments); return local;. The matcher still rejects extra effects, altered returns, or dropped arguments. This is the printer form emitted by the native decompiler after it correctly inherits the target ABI.
- Added acceptance and rejection regression coverage in [test_compare_decompilation.py](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py). The focused tests verify the verified thunk can be compared against the matching target oracle body and that an added side effect prevents expansion.
- Forced regeneration changed FUN_140108DCC from the prior no-argument wrapper to a typed wrapper that passes param_1 and returns the target result. Its precise comparison is now 97.07%; the generated target function independently compares at 97.07%. The previous raw score was 5.87% against stale output.
- Forced regeneration changed FUN_140FCA721 from a no-argument stub to a wrapper with the target's two 16-byte-array pointers and stride argument. Its expanded precise score is 38.34%. Manual inspection shows the oracle's unrolled 128-byte copy and the generated target's eight-vector loop perform corresponding copies and stride updates, but both reports also contain unresolved flow; the equivalence is not yet proven and this remains a priority review case.
- The six prior queue-error addresses were re-compared after retry. All had current generated sources and all scored at least 74.88%: FUN_14014F2A4 74.88%, FUN_14133AEAD 84.00%, FUN_143B34C38 93.10%, FUN_14133CDE3 93.85%, and FUN_14133AAD4/FUN_14133AE9C 100% each. The six-address precise run averaged 90.97%, with median 93%; one oracle report contains an unrecovered-control-flow warning.
- FUN_1411E39A4 remains the sole confirmed cross-tool failure exception: the Ghidra report says its process timed out, ReCode exhausted 21 attempts in collapseconstants, and no generated .cpp exists. This matches the user's prior decision to exclude that shared failure.

#### Problems and Resolutions

- The first precise comparison of FUN_140108DCC remained low because the comparator recognized only direct-return calls, while ReCode emitted a temporary local for the call result. The narrow three-statement matcher fixed that false mismatch without permitting wrappers with other effects.
- The initial RPC status snapshot was taken before six asynchronous retries finished and still showed zero active work. Subsequent task history and decompiler/get confirmed publication; one request returned status: queued while FUN_14014F2A4 was still being processed, and a follow-up returned its durable source.
- Existing coordinator child rows for old failures may remain in terminal history even after explicit force-native retries publish current sources. Current source coverage and the individual regenerated files are the comparison evidence; the terminal history count alone does not identify current missing artifacts.
- FUN_140FCA721 remains below the numeric threshold after regeneration. Its loop-versus-unrolled form and unresolved flow require manual semantic review before treating the score as a real failure or a comparator false negative.

#### Validation

- python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py -k GeneratedReturnTemporaryThunkExpansionTest - 2 tests passed in 0.043 s.
- python tests/ghidra_analysis_oracle/data/test_compare_decompilation.py - all 148 comparator tests passed in 1.034 s.
- Precise comparison of FUN_140108DCC passed at 97.07%; FUN_140FCA721 and FUN_14408D5C2 each remain at 38.34% pending manual semantic analysis.
- Precise comparison of the six retried failure addresses passed with the scores listed above; command elapsed 22.4 s end to end, with 14.605 s reported by the comparator.
- The full backend suite had already passed 66/66 in the preceding milestone and was not rerun because this milestone changed only the Python comparator and tests, plus runtime regeneration of existing GTA artifacts.
- git diff --check passed. Free C: space remained approximately 32.4 GiB; no task outputs were deleted.

#### Performance and Process Reflection

- This follow-up took about 11 minutes wall-clock (2026-11-02 11:15-11:26 UTC). Comparator implementation and test updates took about 2 minutes; RPC/Grafana inspection and targeted regeneration took about 5 minutes; precise comparisons took about 22 seconds end to end. Remaining time was spent auditing reports, queue history, and the loop/thunk pair.
- The focused comparator tests ran twice (two new tests, then the complete 148-test file). The full backend suite was intentionally not repeated because the change is Python-only and the full 66/66 suite had just passed in the previous milestone.
- The six-function retry batch produced five detailed Tempo decompilation spans in about 2.25 seconds of observed wall-clock span time; native stages ranged from 0.746 to 1.937 seconds and source publication from 0.046 to 0.154 seconds. This is too small and uneven a sample to claim the desired 20 functions/s; bulk throughput remains unmeasured.
- One patch application failed because its hunks were ordered opposite to the file. Reordering the hunks fixed it; the failed attempt took under one second. One source request waited about 10 seconds and returned queued before a completed source was available. No worktree conflicts, parallel edits, or large temporary outputs occurred.

#### Final Outcome

- Current evidence shows the direct-JMP prototype fix works, the comparator no longer penalizes the verified result-temporary thunk, and all six retryable prior queue failures now have generated source scoring at least 74.88%.
- The only confirmed shared decompilation failure is FUN_1411E39A4. The overall >=70% goal remains open: the 19,811-address low-score list has not yet been force-regenerated and re-compared, and FUN_140FCA721's 38.34% expanded comparison still needs semantic adjudication.

### Regeneration Batch Progress and Fresh Comparison - 2026-11-02 11:26-11:36 UTC

#### Execution Timeline

- 2026-11-02 11:30-11:34 UTC (approx.) - Submitted the remaining old below-70 addresses through 40 sequential `taskQueue/enqueueFunctions` RPC calls, with batches capped at 500.
- 2026-11-02 11:33-11:36 UTC - Checked queue counts and correlated enqueue and decompilation spans in Grafana Tempo.
- 2026-11-02 11:36 UTC - Precisely compared the first regenerated queue candidate, FUN_1407AE538, against its Ghidra report.

#### Implementation Details

- The full old scan had 19,811 unique below-70 addresses. Four of those had already been regenerated separately (FUN_140FCA721, FUN_140108DCC, FUN_14408D5C2, and FUN_14014F2A4), so the batch contained the remaining 19,807 addresses.
- All 40 enqueue calls completed: 19,807 requested and accepted, with zero unknown or skipped external functions. The batch log is [enqueue_below70_batches.log](../build/gta5-analysis-artifacts/enqueue_below70_batches.log).
- At 2026-11-02 11:35:54 UTC, queue status showed 14/14 workers active, 18,351 pending, 14 running, 152,967 completed, six retained failed records, and 13 superseded records. The project reports all 169,485 eligible functions indexed at revision 956158.
- Comparing queue status at approximately 11:33:15 and 11:35:54 showed 670 additional completions in 159 seconds, or about 4.2 queue tasks per second. At this observed rate, 18,351 pending tasks represent roughly 73 minutes of remaining work; this is an estimate, not a completion guarantee.
- The first regenerated low-score candidate, FUN_1407AE538, now compares at 100%. This confirms at least one old low score was caused by stale generated source. FUN_140FCA721 and FUN_14408D5C2 also compare at 97.76% after regenerating the target body, correcting the earlier 38.34% note in the preceding milestone.
- Tempo traces for sampled tasks show material duration variation: observed worker task spans ran from about 0.75 to 9.11 seconds, native decompilation from about 0.55 to 7.54 seconds, and source-output publication reached about 2.63 seconds in the slow sample. This evidence identifies expensive native calls and occasional publication time as contributors; it does not yet establish one universal bottleneck.
- Sampled 500-function enqueue RPCs took approximately 1.3 to 9.8 seconds. All requests succeeded, but the largest exceeded the backend's 3-second hard request target. No enqueue work remains, so this did not strand any batch.

#### Problems and Resolutions

- The 19,807 regeneration requests were accepted, but the queue's measured drain rate is about 4.2 tasks per second, below the desired 20 functions per second. The run remains active at full configured concurrency; no concurrency increase was made without memory and workload evidence.
- The persistent `failed=6` counter reflects old terminal task records. The six retryable addresses previously inspected now have current generated sources; FUN_1411E39A4 remains the confirmed shared Ghidra/ReCode timeout exception.
- The first source regeneration yielded a 100% precise match, showing the old below-70 list overstates current semantic mismatches. The complete comparator scan must be repeated after the queue drains before reporting the final below-70 count.
- Two report-append wrapper attempts failed before reaching PowerShell because the JavaScript environment lacked `btoa` and `TextEncoder`; neither made a filesystem change. The append was retried with a local ASCII/base64 encoder.

#### Validation

- `python tests/ghidra_analysis_oracle/data/test_compare_decompilation.py` - all 148 comparator tests passed in the preceding milestone; no comparator code changed in this interval.
- Precise single-address comparison of FUN_1407AE538 - matched source and oracle at 100.00%; the command took 9.15 seconds wall-clock.
- Queue RPC status confirmed 14 active workers, 18,351 pending tasks, and a current indexed project revision. The live backend remained discoverable.
- Grafana Tempo evidence was inspected for enqueue calls, task duration, native decompilation, and source publication stages. Free C: space was about 32.3 GiB.
- The full backend suite was not repeated; it had passed 66/66 in the preceding milestone, and this interval changed no backend source.

#### Performance and Process Reflection

- This milestone covered approximately 10 minutes wall-clock. About four minutes were spent on the sequential enqueue calls and status checks; about two minutes on Grafana trace inspection and queue-rate measurement; about 10 seconds on the precise comparison. The remainder was spent reconciling the earlier thunk result, checking the report, and recording evidence.
- The enqueue loop ran once with 40 RPC calls. Each accepted its full requested batch; Tempo showed batch calls ranging from about 1.3 to 9.8 seconds. The 500-item request size is too slow for the 3-second RPC target under the observed load, though all requested work was accepted.
- Queue throughput was measured once across two status snapshots rather than inferred from a short decompiler trace sample. The 159-second interval is long enough for a useful current estimate, but throughput can change with function complexity.
- A useful next optimization step is to capture a larger representative distribution of native and publication durations, identify repeated expensive setup across workers, and only then adjust concurrency or per-function input preparation. This avoids trading unknown RAM for speed.

#### Final Outcome

- All 19,807 remaining old below-70 candidates are now accepted by the existing task queue. The queue is draining, with 18,351 pending and 14 active at the latest observation.
- A regenerated queue candidate now matches Ghidra at 100%, and the previously suspicious thunk pair now matches at 97.76% after target regeneration. The low-score list contains stale-artifact false positives.
- The overall >=70% goal remains open. The queue rate is currently about 4.2 tasks per second, the full post-regeneration scan has not run, and the six old failed records still include the one shared timeout exception.


### Queue Sample, Failure Diagnosis, and Task Error Detail - 2026-11-02 11:36-11:49 UTC

#### Execution Timeline

- 2026-11-02 11:41 UTC - Queue failures rose from six to ten. Task history showed four recent failures with the same generic source-publication error.
- 2026-11-02 11:43-11:45 UTC - Queried task history, current source-file timestamps, the targeted Ghidra reports, and Tempo spans. The missing detail is in the task error serialization path.
- 2026-11-02 11:46 UTC - Updated the durable dispatcher to persist diagnostic remediation text alongside the primary failure message and added a runtime regression assertion.
- 2026-11-02 11:48 UTC - Focused runtime test passed. The GTA queue remains active on the already-running backend binary.

#### Implementation Details

- Checked the first 100 old below-70 addresses against generated-source write times. Fifteen sources had been updated; their fast-token comparison averaged 91.08%, with an approximate median of 97%. Fourteen scored at least 70%; one needed manual review.
- FUN_1407B175F scored 47.45% in precise mode. Its wrapper source was regenerated, but its target FUN_143BD55F2 was still pending in the queue (task 150016), and the target .cpp remained dated October 30. The target's old generated source omits Ghidra's byte read, arithmetic, indirect call and has a halt_missing path; this comparison is not current evidence about the target's next regeneration.
- The failed-task list contains five recent `Unable to publish generated function files` records with durable source result keys and six earlier terminal records. Four of the five recent functions still had older .cpp timestamps. The task DTO exposed only the generic message, preventing diagnosis of the underlying filesystem error.
- [dispatcher.cppm](../runtime/task_queue/dispatcher.cppm) now appends a non-empty `core::Error.remediation` to the message persisted in the task record. The source-publication path already passes the underlying `error.what()` as remediation, so subsequent failures after backend rebuild will retain the operating-system cause. A regression assertion was added to [task_queue_runtime_tests.cppm](../runtime/tests/task_queue_runtime_tests.cppm).
- The live backend was not restarted for this diagnostic improvement; it is still running the prior binary, so the change will apply to later runs after a controlled rebuild/restart. The durable queue continues processing in the meantime.

#### Problems and Resolutions

- At 2026-11-02 11:48:53 UTC, the queue had 14 active workers, 16,118 pending tasks, 155,195 completed records, 11 failed records, and 13 superseded records. The project reports 16,137 functions still missing current generated source out of 169,485 eligible functions.
- Comparing current-source-missing counts of 18,366 at 11:35:54 and 16,137 at 11:48:53 yields about 2.86 newly current sources per second over 779 seconds. At this pace, the remaining backlog is roughly 94 minutes; this estimate varies with function complexity.
- The task queue continues through individual failures. Its 11 failed records consist of the shared FUN_1411E39A4 timeout, five prior retry records whose functions now have sources, and five recent file-publication failures. No further failure was added between the 11:45 and 11:48 status snapshots.
- Tempo samples show native decompilation taking approximately 0.55-7.54 seconds and source publication up to 2.63 seconds for the sampled tasks. A 10-second process sample used 11.5 logical CPU cores on average (72.1% of 16); backend working set ended at 2.1 GiB and available system memory at 9.8 GiB. These are snapshots, not peak measurements.

#### Validation

- The 15-address fast comparison sample had zero missing sources. Mean similarity was 91.08%, the approximate median was 97%, and 14 of 15 updated functions scored at least 70%.
- Precise comparison of FUN_1407B175F returned 47.45%. Its target remains pending and must be compared again after regeneration.
- `cmd /c build.bat runtime --test --gtest_filter=RuntimeTaskQueueDispatcher.StableNativeFailureDoesNotRetryIdenticalInput` - build succeeded and the registered `recode_runtime_tests` CTest target passed (1/1, test body 0.31 s; command wall time about 37.5 s).
- `git diff --check` passed; Git reported existing LF-to-CRLF working-copy warnings for the Markdown and Python files. Free C: space was about 32.3 GiB.
- The full backend suite was not repeated. It passed 66/66 in the preceding milestone; this interval's C++ change received the focused task-queue test.

#### Performance and Process Reflection

- This interval lasted about 13 minutes. Approximately six minutes went to queue and trace investigation, two minutes to the 15-function comparator sample and manual report review, and 38 seconds to the focused build/test. The remainder was spent reconciling source timestamps and maintaining the report.
- The focused runtime test ran once after the dispatcher change; the full backend suite was intentionally skipped because it had just passed and the current change was isolated to queue error serialization.
- One Tempo query used the wrong intrinsic spelling and returned no results; checking TraceQL documentation corrected it to the `name` intrinsic. A PowerShell file-list expression and one repository path search also failed before touching files; both were corrected. One report-append wrapper rejected a Unicode dash before any file write; ASCII-safe conversion corrected it. These tool errors cost under a second each.
- Queue throughput remains well below the desired 20 functions per second. The backend is using most available CPU capacity, while native decompilation dominates several slow samples. Further speed work should target measured native stages and avoid an unmeasured concurrency increase.

#### Final Outcome

- The durable queue continues to process the 19,807 submitted candidates despite individual failures. At the latest status, 16,137 functions still lacked current generated source.
- The first updated-source sample is mostly above threshold, but it contains one low function whose target is still stale and pending. The full post-regeneration comparator scan has not run.
- Five current source-publication failures still need a retry after the diagnostic-enhanced backend is running. The >=70% all-functions objective remains open, the decompilation rate is about 2.9 per second over the latest measured window, and FUN_1411E39A4 remains the known shared timeout exception.

### Bounded Type Prefetch and Current Queue Snapshot - 2026-11-02 12:04-12:18 UTC

#### Execution Timeline

- 2026-11-02 12:04-12:05 UTC (approx.) - Inspected Tempo traces for slow nested prototype installation and added bounded type-dependency prefetch to the decompiler provider path.
- 2026-11-02 12:05-12:06 UTC - Added a real SQLite projection regression test, built the decompiler tests, and ran the complete decompiler test executable.
- 2026-11-02 12:08-12:18 UTC - Rechecked the live queue, task failures, startup logging, comparator shard outputs, disk space, and recent trace search results.
- 2026-11-02 12:14 UTC (approx.) - Started a fast re-comparison of 4,647 low-score functions whose generated source changed after the earlier shard scan. It was still running at 1,272/4,647 rows at 12:18 UTC.

#### Implementation Details

- Grafana showed one 13-instruction function spending 7.97 seconds in metadata installation; a nested two-parameter prototype took 5.26 seconds. The correlated trace contained 116 single-event reads. A broader recent search found 40 prototype-install spans above 500 ms across 20 traces. This points to repeated type metadata reads as a common preparation cost, although the measured cases do not prove the optimization's production speedup.
- [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm) now gathers the transitive type graph for root, forwarded, and batched function prototypes before native installation. It uses indexed batches of at most 64 identities, limits one request to 512 distinct dependencies, deduplicates traversed identities, and retains results within the existing 8 MiB / 4,096-descriptor cache.
- [decompiler_service_provider_tests.cppm](../services/decompiler/tests/decompiler_service_provider_tests.cppm) adds a nested-signature SQLite test. The fixture confirms three type descriptors are resolved through two indexed batches, no scalar `event_store.read_event` lookup occurs for those types, and the root-only provider path still prefetches its dependencies. [services/decompiler/README.md](../services/decompiler/README.md) documents the batch and cache bounds.
- Aggregating the eight existing comparator shard outputs took 1.69 seconds. They contain 166,337 rows (166,162 scored, 168 thunk-expanded, six Ghidra decompilation failures, and one source missing), with a 90.47% mean and 98.86% median among scored functions. The fast score is below 70% for 19,752 functions and below 50% for 3,837. The outputs fall 3,148 reports short of the 169,485-report oracle set, so they are not a complete parity result.
- Of the 19,752 low-scoring entries in that scan, 4,647 source files have since been rewritten. Those results are stale and have been selected for a new bounded comparison. Its output and address list are under [semantic-parity-shards](../build/gta5-analysis-artifacts/semantic-parity-shards/).
- The current backend process predates these source changes. Its startup log confirms TRACE logging with both global and component settings loaded from `dotenv`, but the live queue still uses the old executable. No live throughput benefit is claimed for type prefetch or the dispatcher error-detail change yet.

#### Problems and Resolutions

- Live progress remains far below the requested 20 functions per second. At 12:16:58 UTC the queue had 158,324 completed records, 14 active workers, 12,986 pending, no retry-wait records, 14 failed, and 13 superseded. The registry contains 169,485 eligible functions and 13,009 still lack current generated source (about 92.3% have current source). Comparing status at 12:11:03 and 12:16:58 gives 35 new queue completions in 355 seconds, about 0.10 per second; function complexity makes this a short-window estimate.
- The 14 visible terminal failures comprise eight source-publication failures, five earlier native provider/range failures, and the shared FUN_1411E39A4 timeout. The source-publication records still show only the generic message because the error-detail persistence change is not in the running executable.
- An initial candidate-list write encoded literal `\\n` separators. The comparator consequently indexed zero sources and returned no matching reports. The list was rewritten with actual line breaks and the bounded comparison restarted. The corrected comparison is slow enough that it is being left at below-normal process priority while the durable decompilation queue runs.
- The live queue continues processing despite these terminal records. No concurrency increase was attempted: the queue is already at its configured 14-worker limit, and the current evidence does not justify trading more memory for speed.

#### Validation

- `cmd /c build.bat decompiler --test --gtest_filter=DecompilerServiceTypeProvider.PrefetchesNestedSignatureTypeGraphInBoundedEventBatches` - focused registered target passed; direct focused executable passed 1/1.
- `build\services\decompiler\tests\decompiler_tests.exe --gtest_brief=1` - full decompiler suite passed 325/325 (about 20.24 seconds wall-clock, 4.69 seconds test-body time).
- One earlier attempt used `build.bat services --test` and selected `recode_service_tests`, which ran zero matching tests; the command took about 25.2 seconds. The correct decompiler target above was then built and run.
- The sharded-result aggregation read 166,337 rows in about 1.69 seconds. The corrected updated-source comparison has not finished; it had written 1,272 of 4,647 rows at the latest check.
- RPC status and task history were read from the live backend. Grafana Loki confirmed startup configuration provenance; Tempo supplied the prototype-install duration evidence. `git diff --check` passed with only existing LF-to-CRLF working-copy notices. Free C: space was approximately 34.2 GiB at 12:08 UTC.
- No full backend test suite or GTA migration was rerun in this interval. The full decompiler suite covered the type-prefetch change; the backend must be rebuilt and restarted before measuring it against the live queue.

#### Performance and Process Reflection

- This interval lasted about 14 minutes. Roughly five minutes went to Grafana and queue diagnosis, about four minutes to comparator artifact reconciliation and starting the updated subset scan, and about 51 seconds to the latest decompiler build/test work. The remaining time went to tracing source provenance and maintaining this report.
- The complete decompiler suite ran once after the final provider/test change; the focused test ran three build invocations and once directly. The wrong `services` test target ran once and was corrected. The full backend suite was intentionally skipped because the relevant regression is isolated to the decompiler provider and its full 325-test suite passed.
- The first corrected subset comparator is intentionally left running so its 4,647 updated candidates can finish without blocking the decompilation workers. Its current rate is substantially slower than the queue and it is below-normal priority; a complete scan after source regeneration remains necessary.
- A future throughput checkpoint should restart the backend with the tested batch-prefetch and diagnostic changes, then compare task counts over a sufficiently long interval. Do not infer a 20/s improvement until live queue telemetry confirms it.

#### Final Outcome

- Type dependency preparation now has bounded batching, a bounded retained cache, SQLite-backed unit coverage, and full decompiler-suite validation.
- The old comparator shards are useful for candidate ranking but are incomplete and stale for 4,647 low-score sources. The updated-source comparison is still running, and the remaining queue lacks 13,009 current `.cpp` artifacts.
- The live queue remains durable and active, but current measured throughput is about 0.10 functions per second and 14 task failures remain. The tested optimization is not live yet. The >=70% similarity requirement for every comparable function is still open; the complete post-regeneration comparison and targeted repair of any confirmed semantic mismatches remain outstanding.

### Progress Check — 2026-11-02 12:48 UTC

#### Task Statement

Continue the GTA V semantic-parity investigation in this worktree. Compare generated C++ against the Ghidra oracle, fix confirmed decompiler or runtime causes, add regression tests, use live queue and Grafana evidence, and work toward at least 70% semantic similarity for every comparable function except `FUN_1411E39A4`.

#### Execution Timeline

- 12:43:45–12:48:21 UTC: sampled the same live worktree queue twice. Completed task rows increased from 161,795 to 163,057 over 276 seconds; the current-source-missing count fell to 8,275.
- 12:48 UTC: verified the backend and GTA V project remain live, checked free disk space, and stopped the earlier broad generated-source search after confirming it had emitted no additional matches.
- 12:48 UTC: refreshed this report with current queue, comparator, test, and investigation status.

#### Implementation Details

- Fixed partial imported-prototype inference for signatures with an unknown calling convention and no compiler-spec identity. The change is in [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm), with coverage in [decompiler_service_provider_tests.cppm](../services/decompiler/tests/decompiler_service_provider_tests.cppm) and [decompiler_datatests.cppm](../services/decompiler/tests/decompiler_datatests.cppm).
- Regenerated `FUN_140A55000` on the live GTA V project. Its recovered parameter count is now three and its precise comparator score is 83.30%, up from 18.64% before the fix.
- The next severe candidate, `FUN_140D513A4`, still emits many global assignments that do not appear in the Ghidra C or low P-Code report. Its current precise score is 19.13%; the source has been force-regenerated, so the discrepancy is reproducible and remains under investigation.

#### Problems and Resolutions

- The queue remains below the requested 20 functions per second. Completed queue rows advanced at approximately 4.57 per second in this short interval; this is a queue-task rate, not a verified unique-function throughput benchmark. The current-source-missing count is 8,275 of 169,485 eligible functions (about 4.9%).
- The queue continues with 14 active workers while 22 tasks are failed, 8,245 are pending, and none are in retry wait. Failed rows have not halted the coordinator.
- A `function/reports/generate` diagnostic call using the queue's `function-5382673316` identifier was rejected with `-32602` because it was not accepted as a local function identity by that RPC. The function comparison is proceeding from the existing oracle report and generated source instead of repeating that invalid call.
- Free space on C: was approximately 32.0 GiB at this check. No large output was created in this status interval.

#### Validation

- `taskQueue/status` on the GTA V worktree backend returned 163,057 completed, 14 running, 8,245 pending, 22 failed, 8,275 functions missing current generated source, and 169,485 eligible functions.
- The focused inference tests passed 2/2; the full decompiler executable passed 327/327 in the preceding validation interval. `git diff --check` also passed for the changed decompiler files.
- The live exact comparison for `FUN_140A55000` passed the 70% target at 83.30%. The complete fresh comparator run has not finished; the available 166,162-function aggregate remains incomplete and stale for rewritten files.
- No tests or builds were run during this status-only interval.

#### Performance and Process Reflection

- This check-in took about two minutes wall-clock. The RPC status call and disk/status reads each completed in about one second; no build, test, migration, or backend restart was performed.
- No repeated test command or expensive validation was run in this interval. The earlier decompiler suite was run once after the fix; the status check relies on that recorded result.
- A broad `rg` session was stopped once it became clear it was continuing to scan generated sources without producing additional results. Narrow address-indexed artifact inspection is preferable while the queue is active.

#### Final Outcome

- One confirmed ABI/signature mismatch is fixed and now exceeds the parity threshold; its regression is covered by tests.
- The queue is healthy and progressing despite individual failures, with about 95.1% of eligible functions already having current generated source. Throughput is still below the desired 20 functions per second.
- The all-functions >=70% parity requirement remains open. `FUN_140D513A4` is the current high-priority semantic discrepancy; the full post-regeneration comparison and further targeted fixes are still required.

### Queue and FUN_140D513A4 update - 2026-11-02 13:02 UTC

#### Task Statement

Continue the GTA V parity work toward at least 70% semantic similarity for every comparable function except the one neither ReCode nor Ghidra can decompile. Keep the queue running, use the generic oracle comparator and Grafana evidence, fix confirmed decompiler/runtime causes, and add focused regression tests for fixes.

#### Execution Timeline

- 2026-11-02 12:46:35 UTC - The live queue snapshot showed 166,044 completed task rows and 5,288 functions without current generated source.
- 2026-11-02 12:46-13:02 UTC - Rechecked the queue, reran the precise comparison for FUN_140D513A4, inspected its generated source and Ghidra report, and extracted only the relevant spans and high-P-Code rows from Grafana/RPC results.
- 2026-11-02 13:02:46 UTC - The queue had reached 168,139 completed rows and 3,192 functions without current generated source; 14 workers remained active.

#### Implementation Details

- No code change was made in this investigation interval. The current read-only handling already exists in [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm) and [decompiler_impl.cppm](../services/decompiler/src/decompiler_impl.cppm).
- The fresh queue snapshot gives 166,293 of 169,485 functions with current generated source (about 98.12%). Comparing current-source progress from 12:46:35 to 13:02:46 UTC gives approximately 2.16 functions per second over 971 seconds. This is below the desired 20/s.
- The precise comparator still scores FUN_140D513A4 at 23.18% weighted similarity (structure 21.76%, logic/operators 28.88%, token multiset 48.47%). The Ghidra C has local temporaries and reads from global data; the generated C additionally emits assignments to many DAT_* globals.
- Grafana trace `8177cbd576553d2703f7905f7dc16de4` confirms the function body was fully supplied: 418 bytes, 100 decoded instructions, 475 raw P-Code operations, and no uncovered body gaps. The native request records 41 read-only ranges, `readonly_propagate=true`, and zero failed provider memory reads. This rules out a missing body range and an absent read-only option as the cause.
- The generated High-P-Code graph has 294 operations and six STORE operations, all to the output parameter. It also contains synthetic-looking copies at the RET address, for example `COPY 0x3F000000 -> DAT_14183d4e0`; the rendered C exposes these as writes to global data. The evidence localizes the mismatch to high-level dataflow/symbol handling, but the exact producing action is not yet identified.

#### Problems and Resolutions

- The earlier hypothesis that the GTA read-only ranges were missing was disproved by the correlated trace. Keep this as a rejected hypothesis, not as a root-cause claim.
- The low similarity is a real generated-source difference, not a body-range or comparator-only discrepancy: oracle output has no corresponding global writes, while generated C does. No repair has been applied yet.
- The queue continues despite 22 failed tasks; the snapshot reports 3,163 pending rows, 14 running, no retry-wait rows, and 3,192 functions still missing current source. Failed tasks remain for later targeted retry/review.

#### Validation

- `runtime\\rpc\\rpc-agent.bat call op_c32500c733bca6f5ed4809346bcbbc7d taskQueue/status "{}"` - live queue snapshot at 13:02:46 UTC; returned 168,139 completed, 14 running, 3,163 pending, 22 failed, and 3,192 functions missing current source.
- `python tests/ghidra_analysis_oracle/data/compare_decompilation.py --reports-root C:\\RE\\re\\tests\\ghidra_analysis_oracle\\data\\report\\gta5 --source-root C:\\RE\\projects\\gta5\\recode --address 140D513A4 --precise` - one report, 9.334 seconds, 23.18% weighted similarity.
- `highPcode/get` for `function-5382673316` - 294 operations, 532 values, six STORE operations; selected COPY rows confirm constant-to-global assignments in the high graph.
- Grafana Tempo trace `8177cbd576553d2703f7905f7dc16de4` - confirmed instruction counts, body coverage, read-only range count, propagation option, and provider read success. No build or tests were run because no code was changed in this interval.

#### Performance and Process Reflection

- This investigation interval took about four minutes wall-clock. Approximately two minutes went to trace extraction and source/P-Code inspection, one minute to comparator/RPC checks, and the remaining time to report maintenance. There was no build or test wait.
- The selected precise comparison ran once and took 9.334 seconds. The live queue status read completed in about one second. A full comparator scan and backend suite were intentionally not run during this status/investigation interval.
- One initial Tempo retrieval returned a multi-megabyte trace response; the follow-up parsed it in memory and printed only spans/attributes relevant to this function. Future trace inspection should keep filtering inside the tool orchestration to avoid large console output.

#### Final Outcome

- Overall generated-source coverage is about 98.12%; the measured recent queue progress is about 2.16 functions per second, with 22 failed task rows and no retry-wait rows.
- FUN_140D513A4 remains below target at 23.18%. Its instruction input, body range, read-only range count, and memory-read success are confirmed. The remaining work is to identify why the native high-level graph emits copies to global-address varnodes, add a regression test, fix it, regenerate the function, and compare again.
- The >=70% requirement for every comparable function remains open. The complete fresh comparator pass has not been run.

### Progress Update — 2026-11-02 13:26 UTC

#### Execution Timeline

- 13:02–13:05 UTC: checked the body range and compared the generated function and oracle against the live Ghidra program. The body is exactly 418 bytes with 100 instructions.
- 13:10–13:20 UTC: retrieved the live ReCode High-P-code graph, checked Ghidra memory-block permissions, and queried the correlated Grafana operation logs.
- 13:20–13:24 UTC: added a compact regression-control fixture using the same vector-selection instruction body and data values, relocated near the synthetic function address; built and ran the focused suite.
- 13:25 UTC: confirmed the queue coordinator has finished and listed remaining failed task rows.

#### Implementation Details

- Added [decompiler_datatests.cppm](../services/decompiler/tests/decompiler_datatests.cppm) coverage for the GTA V vector-selection instruction shape. The fixture uses a bounded image and read-only symbols; it is a control test, not yet a reproducer for the live mismatch.
- No production fix has been made. The remaining difference is present in the live native High-P-code graph before source rendering.

#### Problems and Resolutions

- The exact-body fixture passes and does not reproduce the live writes. The bug therefore depends on additional project/provider context not represented by the fixture.
- Disabling read-only propagation is not supported by current evidence: Ghidra's Java default enables it, Ghidra reports the relevant addresses in a non-writable `.rdata` block, and ReCode records read-only propagation as enabled.
- A context-free patch helper initially targeted the main checkout. I removed only that inserted block immediately and verified that the test is absent from the main checkout; the test exists only in this worktree.
- The first build invocation nested `cmd /c` inside a `cmd` shell and failed with a command-syntax error in 0.3 seconds. The corrected build command completed successfully.

#### Validation

- Ghidra `get_function_pcode`: 50 blocks, 167 operations, six STORE operations, and no RAM-space outputs.
- ReCode `highPcode/get`: 49 blocks, 294 operations, six STORE operations, and 132 RAM-space outputs. All 132 are COPY operations at `0x140D51545` (RET) targeting data addresses; the oracle graph has no corresponding writes.
- Grafana Loki for operation `op_64205cb60c3df30ec73ea8efe19b6c6e`: confirmed body size 418 bytes, 100 instructions, 475 input P-code operations, zero imported data symbols, zero local-variable descriptions, zero output errors, and zero output warnings. The native action pipeline reports 1,144 changes.
- A read-only Ghidra script confirmed the data references are in `.rdata` with `write=false`. It printed unrelated compile diagnostics for an existing Ghidra script, but the requested permission query completed.
- `build.bat decompiler --test --gtest_filter=DecompilerDatatests.GhidraReadonlyVectorDispatchDoesNotWriteBackConstants` — build plus six CTest executables passed; 13.1 seconds total.
- `build\\services\\decompiler\\tests\\decompiler_tests.exe --gtest_filter=DecompilerDatatests.GhidraReadonlyVectorDispatchDoesNotWriteBackConstants` — 1/1 passed in 130 ms.
- The latest full comparator artifact is from 11:09 UTC, before the subsequent targeted queue run. A fresh post-run comparison is still required.

#### Performance and Process Reflection

- About 24 minutes elapsed since the preceding report update. Estimated active time: 10 minutes comparing P-code/source and inspecting trace evidence, 4 minutes preparing and building the fixture, 4 minutes queue/report checks, and 6 minutes on tool setup and recovery.
- The focused build ran once and took 13.1 seconds; the test executable ran once and took 130 ms. The malformed command attempt took 0.3 seconds and did not run tests.
- One initial High-P-code RPC call printed a very large response. I redirected the next response to a temporary file and filtered operations before printing; future graph queries should use that approach.
- The test helper patch briefly landed in the wrong checkout, was removed immediately, and left no test change there. A worktree-explicit file edit avoided repeating that issue.

#### Final Outcome

- The durable coordinator is complete: 12,391/12,391 progress items, zero active or pending tasks, and 169,484 of 169,485 eligible functions have current generated source. The sole current missing-source failure is `FUN_1411E39A4`, the agreed exception; five older failed rows do not account for additional missing current source.
- `FUN_140D513A4` has a real native High-P-code mismatch, not a body-range or comparator-only issue. Its root cause and repair remain open.
- The >=70% requirement for every comparable function is still open. Next, run a fresh full fast comparison against the now-complete source set, then inspect the remaining low-score functions and reproduce the native writeback defect with production-equivalent provider context.

### Progress Update — 2026-11-02 13:33 UTC

#### Execution Timeline

- 13:29 UTC: started a fresh full fast-token comparison against all 169,485 Ghidra reports, using eight address shards and the current generated-source tree.
- 13:33 UTC: the shards have written 17,148 result rows (about 10.1%); eight active workers use about 1.2 GiB total working memory.

#### Implementation Details

- Created [aggregate_postqueue.py](../build/gta5-analysis-artifacts/2026-11-02_gta5_postqueue_full_scan/aggregate_postqueue.py) under ignored build artifacts. It will merge the shard results, reject duplicate addresses, and require exactly 169,485 rows before publishing a new summary.
- Confirmed that FUN_140D513A4 is at address-list position 9,082 in shard 02, so its fresh score is still pending.

#### Problems and Resolutions

- Attempted to remove four small temporary RPC diagnostic files from the system temp directory; the shell rejected the deletion command. These files are small and do not affect the available disk budget. The scan has 31.8 GiB free.

#### Validation

- Verified all eight address lists together contain 169,485 entries.
- The comparison processes are active and result files are growing. No shard has reported an error so far.

#### Performance and Process Reflection

- The fresh scan has run for about four minutes at this update. The current working set is about 154 MiB per active worker, or 1.2 GiB for eight workers. Disk use remains bounded to the eight streaming JSONL outputs and the address lists.
- The post-scan aggregator will be run once after all shards exit. The scan is not being restarted because the measured throughput is improving as filesystem caches warm.

#### Final Outcome

- The fresh full comparison and the >=70% per-function target remain in progress. FUN_140D513A4 remains a confirmed semantic mismatch pending root-cause repair; no speculative production change has been made.

### Progress Update — 2026-11-02 13:41 UTC

#### Execution Timeline

- 13:35-13:36 UTC: adjusted the D513 regression fixture to preserve the original function address and all 17 original RIP-relative data addresses; rebuilt and ran the filtered decompiler test suite.
- 13:41 UTC: confirmed all six CTest executable targets pass. The full comparison has written 51,117 of 169,485 rows (30.2%).

#### Implementation Details

- Updated [decompiler_datatests.cppm](../services/decompiler/tests/decompiler_datatests.cppm) so the fixture uses the original 418-byte body, original constant addresses, and read-only memory ranges without importing data symbols. The assertion now checks for actual DAT_* assignments.

#### Problems and Resolutions

- The production mismatch still does not reproduce in the exact-address fixture: it generates no DAT_* assignments. The difference is therefore not explained only by relocating the constant table or by the fixture's data-symbol imports. The production provider/action context remains the unresolved dimension.

#### Validation

- build.bat decompiler --test --gtest_filter=DecompilerDatatests.GhidraReadonlyVectorDispatchOriginalLayoutDoesNotWriteBackConstants — passed; rebuilt the affected test module and ran all six CTest executables in 54.4 seconds.
- The retained production High-P-code response shows 294 operations, including 132 RAM-space COPY outputs at the RET address. Those outputs target 66 unique global addresses and have no uses. The fresh comparator has not yet reached D513 (address-list position 9,082 in shard 02).

#### Performance and Process Reflection

- The fixture edit, rebuild, and validation added about one minute. The command ran once; it was limited to the decompiler target and its registered tests. The eight full-scan workers continue concurrently at about 154 MiB each.

#### Final Outcome

- The more realistic test is passing but is not a reproducer, so it does not validate a production fix. No production code changed. The full comparison and the >=70% target remain open.


### Progress Update ? 2026-11-02 14:59 UTC

#### Execution Timeline

- 14:52?14:54 UTC: checked the current live project and queue: GTA5 analysis is ready, coordinator progress is 12,391/12,391, there are no active/pending tasks, and the sole missing current source remains the agreed `FUN_1411E39A4` exception.
- 14:54?14:55 UTC: ran precise comparison for the 247 functions whose earlier fast score was below 70. It completed in 8.3 seconds.
- 14:55?14:57 UTC: force-decompiled `FUN_140A2F5D4` and `FUN_140CD1D7C` through the live task queue, then checked their published `.cpp`/`.h` files and exact comparisons.
- 14:57?14:59 UTC: inspected the correlated Loki/Tempo telemetry for the `FUN_140CD1D7C` task and began checking the independent low-score target `FUN_141232028` against its Ghidra report and ReCode High-P-Code graph.

#### Implementation Details

- No new source code was changed during this interval. The already-added `code*` signature recovery and its focused RPC unit coverage were exercised against the live GTA5 project.
- The precise scan reports 72.33% mean similarity for the selected 247 functions; 45 remain below 70, and 39 of those reports carry Ghidra's `ghidra_unrecovered_control_flow` warning. It reports zero missing source files and zero Ghidra body-extent mismatches.
- Re-decompiling `FUN_140CD1D7C` after its target signature was durable changed its generated wrapper from `void(void)` to a five-argument forwarding call including `code* UNRECOVERED_JUMPTABLE`. Its score changed from 33.78% to 100% while the oracle body remains a single 5-byte JMP. This confirms stale source caused by target/wrapper queue ordering for this case.
- Re-decompiling `FUN_140A2F5D4` recovered the target's `int` return and now emits `return FUN_143beea35();`. Its raw precise score remains 43.71% because Ghidra expands a multi-hop CRT `rand` thunk chain into the implementation body; the generated sources forward through aliases and ultimately call `rand()`. This requires a verified transitive comparison before classifying it as a real behavioral defect or a comparator blind spot.
- The independent ordinary function `FUN_141232028` remains a candidate for source/type investigation: Ghidra reports body `0x141232028?0x141232068` (65 bytes, 20 instructions, 78 low-P-Code operations), and ReCode's High-P-Code call at `0x141232035` explicitly carries `param_1`. The Ghidra C rendering omits that argument and ReCode materializes split `RAX` return pieces; the distinction needs instruction/register-level review before changing the decompiler.
- Available disk space was 30.89 GiB; no large task artifacts were removed or generated outside the ignored `build/gta5-analysis-artifacts` area.

#### Problems and Resolutions

- The first targeted Loki filter searched for the task operation ID as plain log text and returned no matches because this backend stores it as structured metadata. Filtering the existing stream by `recode_operation_id` exposed the task records and correlated trace; no instrumentation change was needed.
- The task list showed an old wrapper source at project revision 956158 even though the target prototype was now available. Forced native re-decompilation rebuilt and published the wrapper atomically; Grafana confirmed its artifact, dependency index, and two generated files completed.
- Multi-hop CRT alias expansion still leaves an artificially low raw token score for `FUN_140A2F5D4`; do not waive it until the generated chain is proven against the corresponding oracle reports.

#### Validation

- `python tests\ghidra_analysis_oracle\data\compare_decompilation.py --reports-root C:\RE\re\tests\ghidra_analysis_oracle\data\report\gta5 --source-root C:\RE\projects\gta5\recode --addresses-file build\gta5-analysis-artifacts\2026-11-02_gta5_postqueue_full_scan\thunk_below70_addresses.txt --precise --show-diff 0 --progress-every 50 --output-jsonl build\gta5-analysis-artifacts\2026-11-02_gta5_postqueue_full_scan\thunk_below70_precise.jsonl` ? passed, 247/247 matched, 8.3 seconds, mean 72.33%, 45 below 70.
- Precise single-function comparisons ? `FUN_140CD1D7C` improved 33.78%?100.00% after re-decompilation; `FUN_140A2F5D4` is currently 43.71% after its return type was fixed; `FUN_141232028` is 64.82% and has no body-extent mismatch.
- Live RPC `taskQueue/status` ? coordinator complete at 12,391/12,391, zero running/pending tasks, six historical failures, and one missing-current-source function.
- Grafana Loki for task operation `op_7761e47860d8b636cc1aae9c7e51f3b3` confirms `FUN_140CD1D7C` used one body range, 5 bytes, one instruction, zero output errors/warnings, one native action group, and published two files. Tempo reports about 495 ms total worker execution, including about 303 ms native decompilation, 67 ms input preparation, and 76 ms source publication.
- No build or test suite was run in this interval because no code changed; the preceding focused RPC build and CTest results are recorded above.

#### Performance and Process Reflection

- This continuation took about 7 minutes wall-clock. Estimated active investigation and comparison review took about 5 minutes; RPC and Grafana operations took under 1 minute combined; the precise 247-function comparison took 8.3 seconds. No build/test wait occurred.
- The initial single-function precise CLI calls each took about 4.5?6.0 seconds because process startup and report setup dominate these tiny comparisons. The batched 247-function precise run amortized that overhead and completed in 8.3 seconds (about 33 reports/second).
- The focused queue runs each completed in roughly 0.5 seconds according to task spans, so targeted source refresh is inexpensive relative to another full migration.
- The plain-text Loki query was an avoidable retry; filtering on the structured metadata field is the correct workflow. The full 169,485-function comparison has not been refreshed since the recent targeted re-decompilations, so the existing full-scan summary is stale.

#### Final Outcome

- The exact body range for `FUN_140D513A4` remains confirmed: `0x140D513A4?0x140D51545`, 418 bytes and 100 instructions. The current thunk discrepancies are separate source-signature/publication and comparison-expansion cases.
- The target of at least 70% for every comparable GTA5 function is not yet met or verified. Next, force-refresh the remaining stale thunk wrappers whose targets already have current prototypes, rerun the selected and full fast comparisons, and investigate the true precise-score outliers such as `FUN_141232028` with the matching instruction/High-P-Code evidence. The full backend test suite remains pending until production changes are made.

### Progress Update — 2026-11-02 15:24 UTC

#### Execution Timeline

- 15:00–15:04 UTC: compared the live `FUN_140D513A4` instruction input with its Ghidra report and verified the same address interval: Ghidra's inclusive end is `0x140D51545`, while ReCode's half-open end is `0x140D51546`; both cover 418 bytes and 100 instructions.
- 15:04–15:08 UTC: normalized the 475 live and oracle Low-P-Code operations, accounting for hexadecimal/decimal formatting, unique-space spelling, punctuation, and whitespace.
- 15:08–15:15 UTC: inspected the correlated Grafana Loki/Tempo trace and the live High-P-Code graph, including native action-group operation-count profiles.
- 15:15–15:22 UTC: rebuilt and ran the exact-layout decompiler fixture, temporarily captured its High-P-Code diagnostic text, and removed that temporary instrumentation from the test source.
- 15:22–15:24 UTC: confirmed the Ghidra C rendering uses selected globals as inputs and returns the output pointer; the current ReCode rendering instead contains writes to those globals.

#### Implementation Details

- No production fix has been made. The exact body and Low-P-Code checks rule out incorrect function bounds, missing instructions, or a textual Low-P-Code formatting difference as the cause of this function's source mismatch.
- The current test in [decompiler_datatests.cppm](../services/decompiler/tests/decompiler_datatests.cppm) still passes and does not reproduce the production High-P-Code global writes. The temporary `std::cerr` diagnostic line used to inspect that test result has been removed.
- The live High-P-Code API response shows 132 `COPY` operations to RAM-backed global values at the RET address. The generated C consequently writes global constants on switch paths, whereas the Ghidra C uses those globals as values and writes the selected result through `param_2`.
- Grafana's trace identifies the native action pipeline as the stage after the matched input: 418 body bytes, 100 instructions, 475 provider P-Code operations, zero provider memory-read failures, read-only propagation enabled across 41 ranges, and no native output errors or warnings. Its final High-P-Code graph has 294 operations and 532 values. The `universal` action completed in about 9.9 ms.

#### Problems and Resolutions

- The first Low-P-Code audit reported 60 text mismatches because the two renderers format integer constants and operations differently. A second canonicalization pass parsed hexadecimal constants and normalized unique-space names, punctuation, and whitespace; all 475 operations then matched, with zero semantic-token mismatches.
- The exact-layout unit fixture remains a control rather than a reproducer. It uses the same body bytes, original vector data addresses/values, prototype spellings, and explicit read-only ranges, but its C output has no DAT assignments. The difference in production provider/architecture context remains unresolved.
- The test diagnostic was emitted through stderr and PowerShell formatted it as `NativeCommandError` records in the temporary build log; the focused test itself exited successfully. No source instrumentation was retained.

#### Validation

- `build.bat decompiler --test --gtest_filter=DecompilerDatatests.GhidraReadonlyVectorDispatchOriginalLayoutDoesNotWriteBackConstants` — passed; six CTest targets passed, total test time 0.26 seconds, command wall time 12.5 seconds.
- `build\services\decompiler\tests\decompiler_tests.exe --gtest_filter=DecompilerDatatests.GhidraReadonlyVectorDispatchOriginalLayoutDoesNotWriteBackConstants` — passed once in about 0.6 seconds while the temporary diagnostic print was present; it confirmed the fixture High-P-Code does not emit the production DAT writes.
- A canonical Low-P-Code audit compared all 475 operations with zero semantic-token mismatches after normalization; the original formatted mismatch count was 60.
- `listing/info`, `listing/resolvePositions`, and two bounded `listing/range` requests completed against the live backend. They confirmed the relevant constants reside in the `.rdata`/`RODATA` mapped interval; these views do not expose the provider's exact read-only interval list.
- Grafana Loki operation `op_57421693fe8e76eccb84fdd0ee49ff1d` and Tempo trace `f7729454410c78c0a08feef9a588fbb7` were inspected. No source build or full backend suite was run because no production code changed.
- `git diff --check` completed with only existing line-ending conversion warnings. The C: volume had about 33.16 GB free; no large artifacts were deleted.

#### Performance and Process Reflection

- About 25 minutes elapsed since the previous report update. Estimated active investigation time was 15 minutes, with about 3 minutes spent on live RPC/Grafana and 13 seconds on the focused build; the test itself took under one second. Remaining time was spent parsing bounded artifacts and comparing inputs/outputs.
- The decompiler test command ran once and executed six registered CTest targets; the individual filtered test executable ran once. The full backend suite remains deferred until a production fix is identified.
- The first P-Code printout was overly large; subsequent inspection filtered fields and operation summaries before printing. The exact instruction/body artifacts were retained under ignored `build/gta5-analysis-artifacts` for reproducibility; disk space remains ample.
- A useful next step is to reproduce the live provider context in a service-level test or expose bounded read-only-range/action-stage evidence, then compare the first High-P-Code stage where the global definitions appear.

#### Final Outcome

- The user-facing body-range question is answered: Ghidra reports `0x140D513A4–0x140D51545` with an inclusive end, and ReCode uses `0x140D513A4–0x140D51546` with a half-open end. These are the same 418 bytes and 100 instructions. The Low-P-Code streams also match semantically.
- The remaining discrepancy is a genuine native High-P-Code/source-generation defect for this function, not a comparator-only score artifact. Its precise origin and fix remain open, and the >=70% requirement for every comparable function remains unmet.

### Progress Update — 2026-11-02 15:29 UTC

#### Execution Timeline

- 15:24–15:26 UTC: clarified inclusive Ghidra versus half-open ReCode end-address conventions and checked the Ghidra C excerpt against the generated `.cpp`.
- 15:26–15:27 UTC: attempted to capture test-side action-group telemetry profiles to compare with the live Tempo action profile.
- 15:27 UTC: the test-only instrumentation did not compile because the decompiler datatest target does not depend on `recode.observability.telemetry`; removed the diagnostic edits.
- 15:28–15:29 UTC: rebuilt and reran the focused suite from the restored fixture; all six CTest targets passed. Checked diff whitespace and remaining disk space.

#### Implementation Details

- No production source changes were made. The test file was restored after the temporary telemetry experiment; the exact-layout regression remains intact.
- Reconfirmed the live and oracle bodies are equivalent ranges: Ghidra inclusive end `0x140D51545`, ReCode exclusive end `0x140D51546`. The Ghidra source reads selected globals into local values and stores the chosen result through `param_2`; the ReCode source contains extra global assignments.

#### Problems and Resolutions

- The test target cannot import the telemetry capture module without a CMake dependency change. Since the desired action-group counts are already available from the live Grafana trace and this temporary instrumentation was exploratory, I removed it instead of expanding build configuration for a one-off dump.
- A first small JSONL inspection assumed every comparison row had `comparison_source` and raised `KeyError`; the retry used optional fields and listed the 45 below-70 thunk-scan rows. No comparison artifacts were changed.
- A bounded search for SQLite files under the generated project source and build tree returned none and took about 10 seconds; no repeat search was run.

#### Validation

- `build.bat decompiler --test --gtest_filter=DecompilerDatatests.GhidraReadonlyVectorDispatchOriginalLayoutDoesNotWriteBackConstants` — the exploratory version with temporary telemetry code failed during compilation after 7.4 seconds; MSVC reported that `telemetry` was not a namespace in this target because the module dependency is absent.
- After reverting the temporary instrumentation, the same command passed; all six CTest targets passed, total test time 0.41 seconds, command wall time 18.3 seconds.
- `git diff --check -- services/decompiler/tests/decompiler_datatests.cppm tasks/2026-11-01_01-52-09_gta5_semantic_parity.md` — passed with only existing LF-to-CRLF conversion warnings.
- C: had about 33.14 GB free. No artifacts were deleted.

#### Performance and Process Reflection

- About five minutes elapsed since the prior report update. Estimated active work was four minutes; the failed compile took 7.4 seconds and the successful focused build/test took 18.3 seconds. The JSONL listing retry took under one second; the SQLite file search took about 10 seconds.
- The exploratory test-side trace capture would have required a CMake module dependency solely for a temporary printout. Reusing Grafana's captured action profiles was less expensive and avoided a lasting test/build-system change.

#### Final Outcome

- The body-range question is fully resolved, including the end-exclusive representation detail. Instruction bytes and all 475 Low-P-Code operations also match after semantic normalization.
- The native High-P-Code global-write discrepancy remains unresolved; the exact fixture still does not reproduce it. The broader >=70% target remains open.

### Progress Update — 2026-11-02 15:42 UTC

#### Execution Timeline

- 15:30–15:32 UTC: traced production architecture selection. GTA5's PE loader architecture has no register inventory, so the service selects its complete built-in x86-64 description.
- 15:32–15:34 UTC: changed the exact-layout fixture to use that built-in x86-64 description and reran it; it passed in 15.7 seconds of command time, with 0.35 seconds total CTest time.
- 15:34–15:38 UTC: tested a guessed fixture containing 68 named read-only 32-bit data symbols. It passed without reproducing production writes; this guessed metadata was removed because it was not supported by runtime evidence and increased the test duration.
- 15:38–15:40 UTC: changed the fixture's immutable map to one whole `.rdata` interval and added the `undefined4` type used by the generated values; the focused suite passed twice (17.6 seconds and 12.1 seconds command time).
- 15:40–15:42 UTC: queried the live function and correlated Loki records for its decompilation operation. The live function prototype matches the fixture's parameter locations and types.

#### Implementation Details

- No production code was changed. The exact fixture in [decompiler_datatests.cppm](../services/decompiler/tests/decompiler_datatests.cppm) now uses the full production x86-64 fallback architecture, a PE-sized read-only `.rdata` interval, and an `undefined4` type.
- Live Loki evidence for `FUN_140D513A4` reports 418 body bytes, 100 instructions, 475 provider P-Code operations, 294 final High-P-Code operations, zero data symbols, one root function symbol, one prototype, zero flow metadata records, and zero provider local-variable descriptions. These facts narrow the discrepancy to project-backed provider/action context or an unrepresented input detail.
- The live `function/get` result contains the same three parameters and `undefined8*` return type as the regression fixture. Ghidra's inclusive body end `0x140D51545` and ReCode's exclusive end `0x140D51546` still represent the same 418 bytes.

#### Problems and Resolutions

- Replacing the fixture's sparse XMM description with the production architecture did not reproduce the false global assignments. Extending its read-only map to cover the full `.rdata` range and registering `undefined4` also did not reproduce them.
- A temporary approximation with 68 named read-only scalar symbols likewise did not reproduce the issue; it was removed rather than treating guessed project symbols as evidence. That test run took 27.5 seconds and raised the decompiler CTest duration to 4.2 seconds.
- The Tempo trace lookup returned no records for the known trace ID, while Loki returned the correlated operation and trace metadata. Further runtime evidence was taken from Loki and the bounded RPC queries instead.
- One `search/global` RPC attempt failed because PowerShell stripped nested JSON quotes; the base64 RPC form succeeded and returned zero matches. An initial listing-position request also used a truncated image ID; correcting the ID returned the two exact positions.

#### Validation

- `build.bat decompiler --test --gtest_filter=DecompilerDatatests.GhidraReadonlyVectorDispatchOriginalLayoutDoesNotWriteBackConstants` passed three times after fixture adjustments; command times were 15.7, 17.6, and 12.1 seconds, and CTest totals were 0.35, 0.37, and 0.26 seconds respectively. Each command rebuilt the single changed test module and ran the six registered decompiler CTest targets.
- The same focused test with 68 guessed scalar symbols passed once in 27.5 seconds, with 4.23 seconds spent in CTest; those symbol additions were then removed.
- Live RPC `function/get` confirmed the durable signature and exact three-parameter storage/types. `listing/resolvePositions` and bounded `listing/range` calls confirmed both sampled global addresses are bytes in `RODATA`; Loki confirmed the production decompilation counts and provider inventory above.
- Tempo lookups for the operation and trace returned empty results. No full backend suite was run because there is not yet a production change to validate.

#### Performance and Process Reflection

- About 13 minutes elapsed since the prior report update. Estimated active source/test investigation took about 9 minutes, while builds and test waits totaled about 73 seconds across four runs; one extra symbol-heavy exploratory run accounted for 27.5 seconds.
- The three retained focused validations rebuilt only the edited decompiler test module and ran the six registered test executables. No full suite was repeated.
- The symbol-heavy test was a low-value approximation: it did not reproduce the runtime issue and increased decompiler test execution by roughly 4 seconds. It was removed. Loki was more useful than the unavailable Tempo lookup for the production provider counts.

#### Final Outcome

- Body-range and Low-P-Code equality remain established. The production source mismatch is still real, and the exact fixture still does not reproduce the spurious global writes after matching architecture, `.rdata` coverage, prototype, and `undefined4` availability.
- The >=70% objective remains open. Next, isolate the remaining project-backed differences in a service-level regression or add bounded diagnostic evidence for type/data-access provider decisions before changing native decompiler behavior.

### Progress Update — 2026-11-02 15:47 UTC

#### Execution Timeline

- 15:42–15:43 UTC: rechecked the Ghidra report and the persisted function metadata after the user asked whether the body ranges match.
- 15:43–15:45 UTC: parsed the saved live High-P-Code response and grouped synthetic global COPY operations by block and address.
- 15:45–15:47 UTC: correlated the existing Loki operation and inspected the exact-layout fixture dump already saved under the ignored build artifacts.

#### Implementation Details

- No source changes were made. The Ghidra report gives the inclusive range `0x140D513A4–0x140D51545`; ReCode's native half-open range is `[0x140D513A4, 0x140D51546)`. Both cover 418 bytes, and the live provider decoded 100 instructions, matching the oracle.
- The saved live High-P-Code graph contains 132 global `COPY` outputs at `0x140D51545`, split evenly across blocks 43 and 48. These outputs carry constant inputs, have no uses, and are not explained by a mismatch in body bytes or Low-P-Code.
- The exact-layout unit fixture also marks the referenced mapped values as read-only and does not emit the spurious global assignments. The mismatch therefore remains specific to the production provider/action context; the exact cause is not established.

#### Problems and Resolutions

- The user's suspected body-range mismatch is ruled out for `FUN_140D513A4`; Ghidra's inclusive endpoint and ReCode's exclusive endpoint encode the same range.
- The test fixture is still a non-reproducer. No speculative change to the native pipeline was made without identifying why the live and fixture graphs differ.

#### Validation

- Parsed `highpcode_D513.json` and confirmed 294 operations, 532 values, and 132 global copies at the RET address; all 132 outputs have zero uses.
- Queried Grafana Loki for operation `op_57421693fe8e76eccb84fdd0ee49ff1d` / trace `f7729454410c78c0a08feef9a588fbb7`; its records confirm the 418-byte body, 100 input instructions, and 475 provider P-Code operations.
- Inspected the saved fixture dump and the oracle report. No build or test was run during this read-only investigation update.

#### Performance and Process Reflection

- About five minutes elapsed from the previous report update. Investigation and artifact inspection took about five minutes; no build/test wait or retry occurred. The local parsing and file queries each completed in under one second, and the bounded Grafana query returned promptly.
- The existing fixture dump and correlated telemetry avoided rerunning the decompiler test suite solely to answer the body-range question.

#### Final Outcome

- Confirmed the body ranges match exactly after normalizing inclusive versus half-open endpoint conventions. The serious generated-source discrepancy remains unresolved, and the overall 70% similarity objective is still open.


### Progress Update ? 2026-11-02 15:57 UTC

#### Execution Timeline

- 15:57 UTC: checked the RPC-to-native body-range conversion in `services/decompiler/decompiler_service.cppm` after confirming the oracle and persisted function ranges.

#### Implementation Details

- No code changed. The service takes each stored half-open range and passes `[start, end + 1)` to the native decompiler, after rejecting unrepresentable `UINT64_MAX` endpoints. This matches the core project's inclusive `AddressRange` end convention.

#### Problems and Resolutions

- None. The suspected range-boundary discrepancy is ruled out both in metadata and at the service/native boundary for `FUN_140D513A4`.

#### Validation

- Read-only inspection of `services/decompiler/decompiler_service.cppm` around `native_function_range_setup`; no test/build run was needed for this boundary check.

#### Performance and Process Reflection

- About one minute elapsed; investigation was a single bounded source read (<1 second), with no build/test wait or retry.

#### Final Outcome

- Confirmed that range endpoints are converted without changing the covered bytes: Ghidra inclusive `0x140D513A4?0x140D51545`, stored half-open `[0x140D513A4, 0x140D51546)`, and native half-open range all cover 418 bytes. The semantic comparison/debugging objective remains open.

### Progress Update — 2026-11-02 17:19 UTC

#### Execution Timeline

- 17:19 UTC: rechecked the generated function source against the oracle and decoded the saved production High-P-Code response. Confirmed the inclusive/exclusive range normalization still yields the same 418-byte body and 100 instructions.
- 17:19 UTC: temporarily instrumented the existing bounded regression to print its generated C source, built and ran the focused test, captured the source, then removed the temporary print from the test source.
- 17:19 UTC: queried Loki for the known decompilation operation and confirmed its provider/action counts and absence of provider data symbols, flow records, and local-variable descriptions.

#### Implementation Details

- No persistent implementation change was made. The generated production source assigns selected vector lanes to `DAT_141939120` and neighboring names in dispatch branches, while the Ghidra output carries those values in local `uVar2..uVar5` variables. The High-P-Code shows COPY/phi values at those branches and stores to the output parameter; the body-range mismatch hypothesis remains ruled out.
- The focused fixture emits local `xVar1..xVar4` variables and reads the same globals without assigning them. Its visible mapped-memory representation is a 16-byte `xunknown1` object, while the live High-P-Code exposes 4-byte `uint4` lanes. This is a concrete provider/type-context difference to investigate; it is not yet established as the root cause.
- The temporary source-printing line was removed from [decompiler_datatests.cppm](../services/decompiler/tests/decompiler_datatests.cppm). The existing fixture assertion still checks for assignments to `DAT_...` names; the fixture remains a non-reproducer for the production output.

#### Problems and Resolutions

- The saved High-P-Code RPC response is UTF-16LE and starts with two operation/trace metadata lines before its JSON body. An initial UTF-8 JSON parse failed immediately with `JSONDecodeError`; decoding as UTF-16 and skipping the metadata lines resolved the read-only inspection.
- Exact body bytes, prototype, and the prior fixture do not explain the production variable naming difference. No speculative native action-pipeline change was made; the provider/type mapping difference remains open.

#### Validation

- `cmd /c build.bat decompiler --test --gtest_filter=DecompilerDatatests.GhidraReadonlyVectorDispatchOriginalLayoutDoesNotWriteBackConstants` completed successfully in about 40.1 seconds. It rebuilt the changed test module and ran six registered decompiler CTest executables; all six passed (CTest total 0.59 seconds; the focused decompiler test took 0.22 seconds in CTest).
- Directly ran `build/services/decompiler/tests/decompiler_tests.exe --gtest_filter=DecompilerDatatests.GhidraReadonlyVectorDispatchOriginalLayoutDoesNotWriteBackConstants` against the temporarily instrumented build. It passed in 0.13 seconds and showed local `xVar` assignments with global reads. The temporary source instrumentation was then removed; no production source or test behavior was changed.
- Loki query `{service_name="recode-backend"} | recode_operation_id = "op_57421693fe8e76eccb84fdd0ee49ff1d"` returned nine records in 1.7 seconds, confirming 418 body bytes, 100 decoded instructions, 475 provider P-Code ops, 102 observed data-access ranges, zero installed data symbols, 294 final High-P-Code ops, and one applied action group with 1,144 changes. It scanned 2,305,256 stored lines; do not repeat this broad time-window query without narrowing the interval.
- The build emitted four existing MSVC C4834 warnings in `decompiler_integration_tests.cppm`; no test failed. No full backend suite was run because no production fix was made.

#### Performance and Process Reflection

- About 82 minutes elapsed between the previous report timestamp and this update; time spent actively investigating was not separately tracked. The focused build/test wait was measured at 40.1 seconds, the direct executable run at about 0.5 seconds, and the Loki query at 1.7 seconds. The first JSON parse retry cost under one second.
- The task has been open for about 39 hours 27 minutes since its recorded start; that elapsed duration includes time between user turns and is not active engineering time. The bounded fixture and existing operation trace were reused instead of rerunning a migration or full backend suite.
- Capturing the fixture's actual output exposed that the prior test's pass only describes the synthetic provider context. Next, compare the fixture and live per-address mapped types/access metadata, then add a regression that reproduces the live mapping before changing native analysis behavior.

#### Final Outcome

- Confirmed again that the body ranges match exactly; the current low similarity for `FUN_140D513A4` is not caused by omitted or extra body bytes. Manual source comparison found a real local-versus-global output difference, while the exact fix is still undetermined.
- The >=70% similarity goal remains open. No production fix, migration rerun, or full backend test run was completed in this update.

### Progress Update — 2026-11-02 17:56 UTC

#### Execution Timeline

- 17:20–17:31 UTC: inspected the live Ghidra program for `FUN_140D513A4`, decompiled it, checked its function body, and audited its global references. The live Ghidra body is still inclusive `0x140D513A4–0x140D51545`, matching ReCode's half-open `[0x140D513A4, 0x140D51546)` range.
- 17:31–17:45 UTC: upgraded the bounded regression to use the full x86-64 production architecture and tested provider-symbol variants. A namelocked `DAT_<address>` data symbol, with no explicit size/type or symbol-level read-only flag, prevents the false global assignments while read-only propagation remains enabled.
- 17:45–17:56 UTC: implemented access-scoped default data-label synthesis in the runtime symbol provider, added provider coverage, documented the mapping, and reran focused decompiler checks.

#### Implementation Details

- Ghidra's live decompilation matches the oracle report and emits local `uVar` lanes with no writes to the constant table. Its audit finds 17 referenced `DAT_...` globals; most are untyped labels with no materialized data length. The ReCode production trace for the same function had 102 observed accesses but returned zero data symbols. The remaining discrepancy is therefore missing symbol-name context, not the body range or machine bytes.
- [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm) now passes the already-derived read-only memory ranges into `QueryImportedTailCallProvider`. For each direct access wholly contained in one of those ranges, the provider adds a request-local `DAT_<lowercase-hex-address>` label only when no selected project data symbol covers it and no function symbol occupies that address. It uses the function's existing access list, performs no project-wide enumeration or per-address SQL lookup, and leaves size/type unset for native width inference. A bounded `decompiler.provider.symbols.synthesized_default_count` trace attribute reports the generated-label count.
- [`services/decompiler/tests/decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm) covers access containment, explicit-symbol precedence, out-of-range accesses, unresolved addresses, and lookup of a synthesized symbol. [`services/decompiler/tests/decompiler_datatests.cppm`](../services/decompiler/tests/decompiler_datatests.cppm) replays the GTA V instruction/data layout with the full production lane metadata and verifies no `DAT_...` assignments are emitted when Ghidra-style labels are present.
- Updated [`services/decompiler/README.md`](../services/decompiler/README.md) and [`services/decompiler/GHIDRA_PORT.md`](../services/decompiler/GHIDRA_PORT.md) to document the bounded behavior and its limits.

#### Problems and Resolutions

- The first attempt to patch the provider constructor used stale surrounding lines and was rejected without modifying the file (<1 second). Re-read the exact constructor and applied the change in smaller patches.
- The oracle `.md` file is not present in this worktree, so an initial local file read failed (<1 second). Used the connected live Ghidra program instead; its decompiler output and function-body query confirmed the same oracle behavior and range.
- An initial full-architecture test still failed because the fixture lacked data labels. Adding the exact untyped `DAT_...` labels made it pass without disabling read-only propagation. This corrects the earlier reduced-architecture fixture assumption recorded above.

#### Validation

- Focused decompiler build/test with explicit labels carrying `read_only=true` and size 16: passed all six registered decompiler CTest executables; total CTest time 0.47 seconds, build/run wall time about 31.6 seconds.
- Focused build/test with symbol-level `read_only=false` and size 16: passed all six CTest executables; total CTest time 1.95 seconds, wall time 17.7 seconds.
- Focused build/test with symbol size left unspecified and `read_only=false`: passed all six CTest executables; total CTest time 2.40 seconds, wall time about 59.9 seconds. This demonstrates the provider can leave type and extent unset as intended.
- After implementing the service provider, the focused provider/native regression command passed all six registered CTest executables; total CTest time 0.57 seconds, wall time about 84.7 seconds (the service module and provider test module were rescanned/rebuilt).
- After compacting temporary interval handling and adding the crossing-range case, the focused command passed all six registered CTest executables; total CTest time 0.28 seconds, wall time about 31.7 seconds.
- All test invocations used `cmd /c build.bat decompiler --test --gtest_filter=...`; the filter selected the target GoogleTests, while CTest also ran the five small registered native test executables. The full backend test suite, GTA5 migration, live RPC re-decompilation, and post-fix Grafana trace inspection remain pending.
- Available C: drive space before the latest build was 26,201,051,136 bytes (about 24.4 GiB). No temporary artifacts were created by this update.

#### Performance and Process Reflection

- About 37 minutes elapsed since the prior report update; active work was not separately instrumented. Investigation, source edits, and validation were interleaved. Build/test wall times and CTest durations are listed above; Ghidra checks were read-only and completed in under eight seconds.
- The parameterized fixture was run repeatedly to isolate whether the name, size, or read-only attribute mattered. This was useful because it avoided speculative service changes; the subsequent provider implementation adds only per-function vectors and interval checks proportional to that function's selected symbols/accesses and read-only section count. It adds no global scan, persistent storage, or per-address database query.
- No worktree or parallel-agent conflicts occurred. The next feedback step is the targeted live GTA5 re-decompilation followed by comparator and trace inspection; the full suite is deferred until that integration check because no backend-wide changes have yet been validated.

#### Final Outcome

- Implemented the bounded provider-side symbol fallback and focused native/provider tests. Focused decompiler checks pass, and Ghidra's source and function range are confirmed directly.
- The semantic parity target of at least 70% for every applicable function remains open. The production migration/re-decompilation must confirm the generated C for `FUN_140D513A4`; the broader comparator review and full backend tests remain follow-up work.
### Progress Update ? 2026-11-03 02:12 UTC

#### Execution Timeline

- 02:00?02:05 UTC (estimated): added cheap prechecks to the comparator's local-class and typed-struct pointer normalizers, then added regression coverage proving that unrelated functions do not load the generated type-layout indexes.
- 02:05 UTC: ran the comparator unit suite; all 154 tests passed in 0.83 seconds.
- 02:06?02:10 UTC: profiled comparator startup and a bounded 300-function sample. A cold type-layout index took 4.61 seconds; with that index warm, 300 pairs took 8.87 seconds (33.8 functions/second).
- 02:10 UTC: started a full GTA V oracle comparison using the optimized worktree script. It indexed 169,484 generated sources in 21.73 seconds and is still running. Per-function output is being streamed to ignored temporary file `build/semantic-parity/gta5-comparison-20261103T0210Z.jsonl` for later ranking; the output will be removed after extracting the results.
- 02:11 UTC: manually rechecked `FUN_140D513A4`. Ghidra's inclusive body range `0x140D513A4?0x140D51545` and ReCode's half-open range `[0x140D513A4, 0x140D51546)` cover the same 418 bytes and 100 instructions. The generated code reads the same base/qword values and the same vector constants for selector cases 0?31, and writes the selected 16-byte value only for those valid cases.

#### Implementation Details

- Added early source-pattern checks to `normalize_verified_local_class_pointer_accesses` and `normalize_verified_struct_pointer_accesses`. They now test for a matching Ghidra member access and generated raw-pointer expression before extracting/comment-stripping both bodies or consulting type headers.
- Added equivalent early guards to `verified_this_class_layout`, `verified_this_root_member_offsets`, and `verified_direct_this_field_offsets`. Functions without a `this` pointer or synthetic `this->field_0x...` accesses bypass unnecessary function parsing and layout work.
- Added four fast-path unit tests in `tests/ghidra_analysis_oracle/data/test_compare_decompilation.py`. Existing normalization fixtures remain covered by the same 154-test run.
- The full comparison uses the already-produced GTA V source tree at `C:\RE\projects\gta5\recode` and oracle reports from the main checkout. The temporary result file is ignored under `build/`; no source/oracle data is being moved or deleted.
- The target function's score remains 44.24% weighted (structure 42.28%, logic/operators 52.08%, token multiset 61.65%, local-name identity 36.65%). Manual review indicates the main difference is Ghidra's side-effecting short-circuit selector expression versus ReCode's equivalent nested branches and explicit gotos; the score alone does not establish a semantic bug. The earlier service fix removing automatic read-only propagation also eliminated the spurious writes of constants back to `DAT_*` globals.

#### Problems and Resolutions

- An initial patch used an overly broad `if source_root is None` context and temporarily placed the fast-path condition in `verified_this_member_field_offsets`, where its identifiers did not belong. Immediate source inspection found this before validation; the helper was restored and the guards were reapplied with function-specific context. No bad version was tested or left in the working tree.
- Initial benchmark rates varied because one run included cold type-index construction and another included profiler overhead. The reported 33.8 functions/second is the warmed, uninstrumented sample; cold startup and profiler timings are kept separate rather than presented as steady-state throughput.
- The full report set is large. A previous unoptimized scan reached only 10.8 reports/second and was stopped after its first 5,000 reports (464.6 seconds). The current prechecks reduce the warm bounded sample from that observed rate to 33.8/second; the complete run is now measuring the entire set.

#### Validation

- `python -m unittest test_compare_decompilation` from `tests/ghidra_analysis_oracle/data`: passed, 154 tests, 0.83 seconds.
- Warm comparator sample: 300 existing oracle/source pairs, 8.87 seconds, 33.8 pairs/second; cold type-layout index construction: 4.61 seconds.
- `compare_decompilation.py --reports-root C:\RE\re\tests\ghidra_analysis_oracle\data\report\gta5 --source-root C:\RE\projects\gta5\recode --address 140D513A4 --precise --show-diff 16`: completed in 9.58 seconds; confirms the 44.24% score and reports zero body-extent mismatches.
- Full scan command: `python .\tests\ghidra_analysis_oracle\data\compare_decompilation.py --reports-root 'C:\RE\re\tests\ghidra_analysis_oracle\data\report\gta5' --source-root 'C:\RE\projects\gta5\recode' --top 200 --show-diff 0 --progress-every 5000 --output-jsonl build\semantic-parity\gta5-comparison-20261103T0210Z.jsonl`. It is still running; final counts and low-score analysis are pending.
- C: had 31,763,251,200 bytes free immediately before the full scan. `build/` is ignored by Git. No full backend suite was run in this update.

#### Performance and Process Reflection

- About 20 minutes of active work elapsed since this continuation began (estimate from tool timestamps). Approximately 5 minutes went to source/test edits, 7 minutes to comparator profiling and bounded benchmarks, 4 minutes to manual function review, and 4 minutes to launching/reporting the full scan. The comparison process is still running, so its total duration is not yet known.
- The full scan is justified because the acceptance target applies across the entire GTA V function set. A single precise comparison is retained for manual review; the full sweep uses the script's faster shingle mode and streams bounded results to disk instead of retaining every comparison in RAM.
- No agents, extra worktrees, retries of tests, or project-output deletion were involved. The one patch-context error was caught immediately. A remaining improvement would be to profile and gate other unconditional per-function comparator normalizers after this full run, guided by measured hotspots and while preserving all existing semantic-normalization tests.

#### Final Outcome

- The decompiler's false global writeback for `FUN_140D513A4` is fixed and the targeted live regeneration already showed the intended read-only behavior; body ranges are confirmed equal.
- Comparator fast paths and regression tests are implemented and passing. The entire 169,484-function comparison is in progress.
- The >=70% goal is not yet achieved or claimed. Completion depends on the scan results, manual inspection of significant outliers, further fixes/tests, and targeted regeneration/comparison of affected functions.

#### Follow-up ? 2026-11-03 02:15 UTC

- The full comparison remains active. At the last measured checkpoint (02:13:56 UTC) it had written 1,909 rows; this is a partial checkpoint, not the final throughput or function count.
- An ad-hoc Python summary of the partial JSONL exited with `NameError` before printing a result (9.56 seconds); its f-string expression was malformed. It did not modify the scan output. The next result analysis will use a simpler expression after the full file or a bounded verified sample is available.
- Current C: free space remains approximately 31.7 GB at the last check, and the JSONL is under 1 MB. No task-generated artifacts have been removed because the full scan still needs its output.

### Progress Update — 2026-11-03 02:49 UTC

#### Execution Timeline

- 02:10–02:35 UTC: the prior full comparison stopped after approximately 20,000 reports when subsequent verified normalizers changed pair scores; the old partial JSONL is retained as historical data, not treated as a final result.
- 02:35–02:46 UTC (estimated): added two evidence-gated comparison normalizers and regression cases, then manually inspected the lowest-score candidates from the partial sample.
- 02:46:48 UTC: restarted the full comparison against all 169,484 generated sources, writing results and progress logs under `build/semantic-parity/`.
- 02:49 UTC: confirmed `FUN_140D513A4` still has no oracle body-extent mismatch. Manually inspected `FUN_1403A8A70`, another low-scoring candidate; its report has no body-extent mismatch, but the source-level field/layout differences still need a byte-offset audit.

#### Implementation Details

- Extended `compare_decompilation.py` with verified normalization for global indexed reads and nested class-data fields. Normalization requires matching generated accesses and supporting instruction/layout evidence; mismatched bases, widths, strides, or stores remain unnormalized.
- Added tests for matching and mismatching global-array base/index/stride cases, register clobbers, lvalue stores, and class-data offsets. The full comparator unit suite now passes 161 tests.
- The latest complete targeted comparison for `FUN_140D513A4` is 44.24%, with `ghidra_body_extent_mismatch: 0`. Ghidra's inclusive `[0x140D513A4, 0x140D51545]` and ReCode's half-open `[0x140D513A4, 0x140D51546)` ranges cover 418 bytes and 100 instructions. The low score comes from the oracle's side-effecting short-circuit selector expression versus generated nested branches; no missing/extra body bytes are indicated.
- `FUN_1403A8A70` scores 39.83% in precise mode with no body-extent mismatch. Its oracle signature uses `fwAudioEntity*`, while generated source uses raw `int8*` offsets and byte/word stores. I have not established a backend semantic defect for this function yet.
- The replacement full scan indexed 169,484 generated sources in 28.83 seconds. At 02:49 UTC it had emitted 1,070 JSONL rows (439,818 bytes); the scan is still running, so these counts and all aggregate scores are provisional. C: had 30.9 GB free at that checkpoint.

#### Problems and Resolutions

- A one-off Python import used to inspect normalization metadata initially failed because the dynamically loaded module was not inserted into `sys.modules` before `exec_module`; adding it fixed the diagnostic. This did not affect comparator code or scan results.
- An attempted filename search for a materialized `fwAudioEntity` type returned no matches. The type/layout source for this class has not yet been located, so offset normalization for this candidate remains evidence-limited.
- The previous full scan used a version of the comparator that has since changed. It is kept only to preserve its already-extracted candidate addresses and is not mixed into current statistics.

#### Validation

- `python -m unittest test_compare_decompilation` from `tests/ghidra_analysis_oracle/data`: passed, 161 tests in 1.249 seconds.
- Precise comparator for `FUN_140D513A4`: 1 report, 1 match, 0 body-extent mismatches, 44.24%; command duration 0.276 seconds.
- Precise comparator for `FUN_1403A8A70`: 1 report, 1 match, 0 body-extent mismatches, 39.83%; command duration 8.9 seconds (7.384 seconds reported by the comparator).
- Full scan command is running with progress every 5,000 reports and JSONL output at `build/semantic-parity/gta5-comparison-20261103T0247Z.jsonl`. No backend tests or migration rerun were performed in this update because no backend change was made.

#### Performance and Process Reflection

- About 34 minutes elapsed since the prior report checkpoint; active time is estimated at 30–34 minutes. Approximately 15 minutes went to comparator implementation and tests, 12 minutes to investigation of low-scoring functions, and the remainder to scan setup and validation; no native build was run. The Python test suite ran once in 1.249 seconds. The full scan has spent 28.83 seconds indexing sources and remains active.
- The first full comparison was stopped after a comparator change invalidated its score semantics. Starting a clean output file avoids mixing old and new results. The historical JSONL remains small (about 8.1 MB); the current output was under 0.5 MB, and free disk is ample.
- One failed module-import diagnostic and one unsuccessful filename lookup cost under 11 seconds total. No agent, worktree, or merge conflicts occurred. Continue the full scan while using precise comparisons only for candidates selected by the current result set.

#### Final Outcome

- Confirmed the queried function's body ranges match exactly; no range truncation explains its 44.24% comparator score.
- Added evidence-gated comparator normalizers and tests; all 161 comparator unit tests pass.
- The all-functions scan is running. The >=70% semantic-parity objective remains open; manual semantic triage of substantial outliers and any justified decompiler fixes/tests remain required.

### Progress Update — 2026-11-03 03:00 UTC

#### Execution Timeline

- 02:49–02:55 UTC: confirmed the low-score `FUN_1403A8A70` call-site discrepancy against both helper reports and generated headers, then implemented a comparison-only normalization for oracle calls with omitted argument lists.
- 02:55–02:56 UTC: ran the complete comparator tests after implementation; all 165 passed. The revised `FUN_1403A8A70` precise score rose from 39.83% to 40.67%.
- 02:55:53–03:00 UTC: an initial serial scan emitted 4,460 rows. I stopped it to partition the work into four independently bounded address lists; the serial JSONL is partial and not a final comparison.
- 03:00 UTC: started four concurrent scans covering all 169,485 oracle reports in address partitions of 42,369–42,372 reports each.

#### Implementation Details

- Added a bounded direct-call scanner and a 4,096-entry LRU cache for callee arity checks. It normalizes a call only when the Ghidra callee's decompiled prototype and generated header agree on a nonzero argument count, both caller sources contain the same number of calls, Ghidra omits every call's arguments, and generated calls consistently pass that verified count.
- The comparison substitutes an explicit `ORACLE_ARGUMENTS_UNRECOVERED_N` marker in both sources. It does not copy generated expressions into the oracle or assert that argument values are equal. JSONL metadata records targets, call sites, and the number of unknown values.
- For `FUN_1403A8A70`, Ghidra omits arguments to `FUN_14001C6F4` and `FUN_140E7DA5C` in four caller sites; both callees' decompiled oracle prototypes and generated headers declare two parameters. The normalization records four sites and eight unrecovered values. It changes only comparison tokens, never generated C++.
- Updated the comparator README with the exact evidence requirements and the unknown-argument marker.
- `FUN_140D513A4` remains at 44.24% with zero body-extent mismatches. `FUN_1403AA348` is 44.78% in precise mode, also with zero body-extent mismatches; its large typed-field/raw-offset difference still needs semantic triage.

#### Problems and Resolutions

- The first full run used one process and retained an index of all 169,484 generated source names. To reduce wall time and per-process retained memory, the scan was split into four address files and launched in four bounded workers. The serial attempt's 4,460 rows are retained only as a partial checkpoint.
- Four workers had indexed 42,369–42,372 source names each in 9.38–10.38 seconds. At the 03:00 checkpoint they had emitted 1,264 reports total; the scan remains active. Observed aggregate worker RSS was about 0.42 GiB at the last process sample, with 8.4 GiB system RAM free. C: had about 32.8 GB free.
- No backend change was made; call-site normalization addresses an oracle presentation inconsistency. A backend build, migration rerun, and backend suite are therefore not part of this checkpoint.

#### Validation

- Focused new call-normalizer tests: `python -m unittest test_compare_decompilation.VerifiedOracleCallArgumentNormalizationTest`; 4 passed in 0.083 seconds.
- Full comparator suite ran three times during this iteration: 165 passed in 1.455 seconds, 165 passed in 0.938 seconds, and 165 passed in 0.754 seconds. The final run includes the fast candidate precheck.
- Precise comparison `FUN_1403A8A70`: 40.67%, zero body-extent mismatches; command duration 6.3 seconds (5.292 seconds reported internally). Normalization metadata confirmed callees `FUN_14001C6F4` and `FUN_140E7DA5C`, four call sites, eight unscored argument values.
- Precise comparison `FUN_1403AA348`: 44.78%, zero body-extent mismatches; command duration 8.8 seconds (6.459 seconds reported internally).
- Four full-scan commands are running with `--addresses-file`, progress every 5,000 reports, and independent JSONL outputs under `build/semantic-parity/`. All 169,485 reports are covered; generated sources are checked per shard, so the known one-report/source difference remains measurable.

#### Performance and Process Reflection

- About 11 minutes elapsed since the prior checkpoint. Active time is estimated at 10–11 minutes: roughly 4 minutes for implementation/tests/docs, 4 minutes for targeted comparison and call-prototype investigation, and 2–3 minutes for scan partitioning and launch. No native build was run. Each full Python suite took under 1.5 seconds; two targeted precise comparisons took 8.8 and 6.3 seconds.
- The serial pass measured roughly 25 reports/second across its short checkpoint, which included concurrent targeted comparisons. Four shards now retain only their assigned source names rather than all 169,484 names; observed worker memory is bounded and system memory remains available. The address partitions are contiguous for better filesystem locality, though function complexity may make shard completion times uneven.
- No retries due to test failures, agent conflicts, or worktree conflicts occurred. Two earlier partial scans remain under `build/semantic-parity/`; they will be removed after the final aggregate has been extracted.

#### Final Outcome

- Added tests and documentation for verified missing-oracle-call-argument cases. The comparator marks those values as unknown instead of treating them as matching.
- Confirmed the user-asked body ranges for `FUN_140D513A4` match exactly; its low score is not explained by a body-range difference.
- The four-shard comparison is running. The all-functions 70% semantic-parity goal remains open; final ranking and manual review of substantial outliers are still required.

### Progress Update — 2026-11-03 03:39 UTC

#### Execution Timeline

- 03:26–03:31 UTC: sampled the four live comparison shards and selected the lowest fast-mode scores for precise review. The scan had passed 94,000 rows at the first checkpoint and 127,292 rows by 03:39 UTC; shard 4 completed, while shards 1–3 remained active.
- 03:31–03:34 UTC: confirmed in Grafana that the live backend loaded both `RECODE_LOG_LEVEL` and `RECODE_LOG_LEVELS` from `dotenv` at startup. A forced native run of `FUN_1413C4C64` traced exactly one 108-byte body range and 26 decoded instructions, matching the Ghidra report's inclusive 108-byte range.
- 03:34–03:36 UTC: force-regenerated `FUN_14133AED4`. Its previous 13-token, zero-argument source was stale. The fresh trace decoded the expected 5-byte one-instruction JMP body for both it and `FUN_144283A88`, installed a three-parameter prototype, and published a wrapper that forwards all three arguments.
- 03:37–03:39 UTC: force-regenerated five low-score functions and precisely compared the refreshed outputs. Four functions moved from low fast-mode scores to 93–100% precise similarity; the fifth (`FUN_1413C4C64`) retained its existing low-scoring source and remains under manual review.

#### Implementation Details

- No decompiler or comparator implementation was changed in this interval. The work exposed stale materialized source as a separate cause of apparent parity failures: the current backend can produce substantially better C++ for the same project revision when `forceNativeDecompilation` is requested.
- `FUN_14133AED4` now explicitly accepts and forwards the three arguments to `FUN_144283A88`. Its precise score changed from 14.38% to 81.67%. The Ghidra report marks the root as a 5-byte thunk but includes the terminal target's 120-token body; the generated wrapper is therefore compared through the verified forwarding chain. Both body extents match.
- Force-regenerated `FUN_1413FBC9C`, `FUN_140CE8C24`, `FUN_140CE8CE0`, and `FUN_14139C058`. Their fresh precise scores are 100.00%, 94.45%, 93.22%, and 99.65%, respectively. Their prior low scores came from stale `.cpp` files that omitted parameters, local copies, or calls. This is artifact refresh evidence, not evidence that the underlying function-body ranges changed.
- `FUN_1413C4C64` remains at 34.88% in precise mode. Ghidra reports `[0x1413C4C64, 0x1413C4CCF]` inclusive; the native trace reports `[0x1413C4C64, 0x1413C4CD0)` exclusive, with 108 bytes, 26 instructions, and no uncovered gaps. High P-Code shows an indirect call with four computed arguments but no explicit `this` or `param_1`; the oracle emits a two-argument vtable call and omits the computed bounds. This is a substantive indirect-call/prototype question, not a body-range mismatch, and needs an ABI-level fix or a documented oracle limitation.
- `FUN_143D90B73`'s fast-mode 8.06% is a false low: precise mode, including verified oracle-helper normalization, scores it 98.24%. The full scan is an approximate selector and low fast scores must be confirmed precisely.
- The partial fast scan currently contains 127,292 of 169,485 reports. Its current aggregate has 10,835 scores below 70% and 749 below 50%; these are provisional, and the stale-source findings mean they cannot be treated as final counts. C: had 28.77 GiB free at the latest sample; the four JSONL files were about 50 MiB total.

#### Problems and Resolutions

- Several low scores were measured against materialized `.cpp` files last written on 2026-10-30. A bounded force-native refresh corrected four sampled outputs without changing the project revision or the Ghidra body extents. The remaining risk is that more old artifacts may be present; determine this from the completed scan before deciding whether a broader refresh is needed.
- `FUN_14133AED4` initially appeared to be a decompiler argument-forwarding bug. The fresh native trace instead showed that current metadata already carried three arguments and the old source artifact was stale; re-decompilation resolved the discrepancy.
- `FUN_1413C4C64` has an unresolved indirect call through vtable offset `0x50`. Current High P-Code lists the target plus four generated data arguments, but not `this`/`param_1`; the Ghidra C uses `this`/`param_1` and omits the generated bounds. Both the body coverage and instruction decoding are complete, so changing body-range handling would be incorrect.
- Tooling-only failures were corrected: an early PowerShell/Python one-liner lost quoting and raised `SyntaxError`; one `rpc-agent call` command passed an unquoted function ID and failed JSON parsing; and an initial TraceQL query placed a span filter outside the braces and returned HTTP 400. Retried with PowerShell here-string input, `call-file`, and documented TraceQL syntax. None modified source or scan results.

#### Validation

- Existing comparator suite from the previous checkpoint: `python -m unittest test_compare_decompilation` passed 167 tests in 1.995 seconds; the focused tail-wrapper suite passed 5 tests in 0.229 seconds. Neither suite was rerun because this interval changed no comparator or backend source.
- Precise comparison batch before refresh: 4 reports, 4 matched, 0 body-extent mismatches; 13.292 seconds internal duration. After refreshing `FUN_14133AED4`, the same batch completed in 6.558 seconds with scores 81.67%, 30.68%, 34.88%, and 98.24%.
- Precise comparison of five newly sampled outliers: 5 reports, 5 matched, 0 body-extent mismatches; 5.040 seconds internal duration. After the five-function force-native batch, the refreshed subset scored 100.00%, 94.45%, 93.22%, 99.65%, and 81.67%, with zero body-extent mismatches; 0.199 seconds internal duration.
- Grafana verified startup configuration sources as `dotenv`. For `FUN_1413C4C64`, Tempo trace `88aa0ce0529bf63335662bfca6c6ce21` records the 108-byte input range and complete 26-instruction decode. For `FUN_14133AED4`, trace `e4474bb4367449178731078aad716490` records the 5-byte root and intermediary bodies plus the three-parameter prototype installation.
- Full native build, backend suite, and migration were not run: no backend source fix was made in this interval. The targeted live decompilations and comparator checks were used to validate the observed source refresh behavior.

#### Performance and Process Reflection

- Approximately 13 minutes elapsed from the 03:26 UTC scan checkpoint to this update. About 5 minutes went to comparator triage and manual C/P-Code inspection, 4 minutes to bounded RPC/Grafana checks, 3 minutes to forced native regeneration and precise comparisons, and 1 minute to report/progress accounting. The four-way full scan has run since 03:00 UTC and is still active; it is a bounded streaming comparison rather than a full precise pass.
- The five-function native refresh completed quickly enough for targeted diagnosis; its precise comparison took 0.199 seconds after the first import/index work warmed the comparator. No build or test command was repeated. The four-shard comparison currently uses about 50 MiB of disk, and C: free space remains ample at 28.77 GiB.
- Quoting and query-syntax retries cost roughly 1–12 seconds each and were tooling issues, not code failures. No worktree conflicts, parallel-agent activity, or generated artifact cleanup occurred. A complete scan should finish before any larger force-native batch is sized; refreshing a small set of confirmed stale artifacts first avoids generating project-wide durable history unnecessarily.

#### Final Outcome

- Body extents match for every manually checked candidate in this interval. Four previously low-scoring functions were confirmed to have stale generated files and now exceed 93% precise similarity; the thunk wrapper now scores 81.67% after refresh.
- `FUN_1413C4C64` is still unresolved at 34.88% and remains the next concrete decompiler/prototype investigation. The completed full scan and a measured stale-artifact sample are required before choosing a broader refresh.
- The full 169,485-function comparison, final low-score adjudication, any justified backend fix/tests, and the 70% all-function target remain open.

### Progress Update — 2026-11-03 04:42 UTC

#### Execution Timeline

- 04:30–04:35 UTC (estimated): checked the migration VS Code host logs and live RPC discovery. The backend was ready; an early `taskQueue/status` request overlapped `workspace/initialize` and failed temporarily, while subsequent queue status requests succeeded.
- 04:35 UTC: force-enqueued `function-5389438052` (`FUN_1413C4C64`) through `taskQueue/enqueueFunctions`. The worker completed the fresh source run in about 1.44 seconds.
- 04:37 UTC: fetched the durable artifact and verified that its body call now matches the oracle's virtual call. The precise comparator score increased from the stale-file score of 39.20% to 100.00% after publication.
- 04:38–04:42 UTC: confirmed that all four 03:00 UTC comparison shards had finished, aggregated their 169,485 JSONL rows, and retrieved the fresh function trace from Tempo.

#### Implementation Details

- No new source change was made in this checkpoint. It validates the already-built provider function-type/signature work against a fresh native run and documents the still-open full-binary parity work.
- Ghidra reports the inclusive body range `[0x1413C4C64, 0x1413C4CCF]`; ReCode reports `[0x1413C4C64, 0x1413C4CD0)` exclusive. Both represent 108 bytes and 26 instructions. Tempo confirms one complete 108-byte range, 26 decoded instructions, 87 provider P-Code operations, and zero uncovered body bytes.
- The newly materialized function body is `(*this->vftablePtr->vfunction11)(this, (ushort)param_1);`, matching the oracle at 100.00% across the comparator's weighted token measures. Its previous 39.20% result came from the older materialized source, which included extra bounds calculations and a four-argument call.
- The fresh trace still reports one indirect call with an unavailable callee prototype and zero resolved call targets. The output nevertheless matches the oracle. This telemetry discrepancy remains an investigation item; do not interpret the 100% comparator score as proof that every call-spec attribute is resolved.
- The completed fast-mode scan covers 169,485 reports: 169,310 scored sources, 168 Ghidra thunk-expanded records, six Ghidra decompilation failures, and one missing source. It recorded zero body-extent mismatches. Among scored sources, mean similarity is 92.10%, median is 99.29%, 13,426 are below 70%, and 1,113 are below 50%. These are triage numbers from fast token-shingle mode and include stale materialized sources; they are not final semantic-parity counts.

#### Problems and Resolutions

- Initial process inspection ran before the migration host had finished starting and suggested no backend was available. Reading the host log and rerunning discovery showed a live backend; the first queue-status RPC raced initialization, and later status calls succeeded.
- The comparator initially returned 39.20% for `FUN_1413C4C64`. The source was stale relative to the current backend; a forced native run republished the artifact and raised the precise score to 100.00% without changing the body extent.
- Tempo still marks the function's indirect call prototype as unavailable. Since the current C body matches the oracle, this counter has not yet been shown to cause a semantic discrepancy. Continue investigating it only alongside functions where the generated call behavior differs.
- An aggregate-analysis one-liner failed because PowerShell stripped nested Python quotes. Re-running the same read-only aggregation through a PowerShell here-string succeeded; no source or scan artifacts were affected.

#### Validation

- Fresh RPC decompilation: `taskQueue/enqueueFunctions` accepted one function; the latest run completed with `resultKey: source:104111`. `decompiler/get` returned the new durable C source.
- Precise target comparison: `python tests/ghidra_analysis_oracle/data/compare_decompilation.py --reports-root C:\RE\re\tests\ghidra_analysis_oracle\data\report\gta5 --source-root C:\RE\projects\gta5\recode --address 1413C4C64 --precise --show-diff 16`; 1 report matched, 0 body-extent mismatches, and 100.00% similarity. The invocation completed in 14.1 seconds wall time, including comparator startup/indexing.
- Four-shard fast scan aggregation: 169,485 rows and zero body-extent mismatches. The shard JSONL files total approximately 67 MiB; C: had about 27.8 GiB free. No task-generated scan file was deleted because the results are still needed to adjudicate low-score candidates.
- Tempo trace `44068e10b92e67d2e304762a5761b6ee` attributes the 1,440.6 ms task duration, 692.1 ms decompiler request, 360.2 ms native decompiler span, 292.9 ms symbol snapshot, 272.5 ms prototype prefetch, and 30.5 ms instruction snapshot. The body preparation and render work for this small function remain within the user's speed target.
- No tests were rerun in this checkpoint because no source code changed. The previously recorded focused decompiler tests and full `decompiler_tests` suite remain the applicable build/test validation for the implementation.

#### Performance and Process Reflection

- This checkpoint took about 10 minutes of active investigation and comparison work; exact command wall times are recorded above where available. The full four-shard scan was launched at 03:00 UTC and completed across shards in roughly 31–65 minutes wall time; each shard streamed results to disk rather than retaining the full comparison dataset in RAM.
- The small target's end-to-end queue execution took 1.44 seconds. The RPC call itself only admitted one requested function; the work and memory stayed bounded to the selected function, its 59 loaded type dependencies, and the existing bounded import-symbol catalog.
- The aggregate command required one retry after shell quoting stripped Python string literals; the retry used a here-string and took about 2.7 seconds. No build, backend test suite, migration, worktree operation, or artifact deletion was performed in this checkpoint.
- Next iteration should use the completed fast scan to choose bounded candidates, re-decompile only confirmed stale sources in batches, and then run precise comparisons on the refreshed outliers. Do not infer 13,426 backend defects from the approximate score threshold alone.

#### Final Outcome

- Confirmed that the queried function's body ranges match exactly under inclusive versus exclusive end conventions.
- Refreshed `FUN_1413C4C64`; its generated call now matches Ghidra and its precise weighted similarity is 100.00%.
- Completed the four-shard scan, but its low-score set still needs refresh-aware and semantic triage. The 70% minimum for every applicable function remains unachieved; the task stays open.

### Progress Update — 2026-11-03 04:57 UTC

#### Execution Timeline

- 04:47 UTC: checked the live migration queue. Fourteen workers were active; the project-wide run coordinator was complete, with 12,520 function tasks pending, 14 running, 158,798 completed, and six failed.
- 04:49–04:54 UTC: inspected recent Grafana Tempo traces for this backend. Five small 37-byte/11-instruction functions took 2.97–4.07 seconds in their native requests; each request had 37–64 `event_store.read_event` spans totalling 2.74–3.67 seconds. Prototype prefetch took 0.79–0.94 seconds and prototype installation 1.54–2.63 seconds. One exact type-name query took 0.14–0.21 seconds in these examples. This confirms a high-latency type/prototype path and repeated event reads; it does not yet establish that name lookup alone explains the full tail.
- 04:55–04:57 UTC: added a bounded alias lookup to the shared revision-local `ProjectTypeSnapshot`. Descriptors cached by identity now also register their unqualified global or fully qualified names, up to 4,096 aliases and 512 KiB of key/value text. `QueryTypeProvider` checks this cache before attempting an identity or name query. Extended the nested-prefetch unit case with global and namespaced names and an assertion that it performs no name queries after prefetch.

#### Implementation Details

- The new cache complements the existing eight-MiB descriptor and 4,096-type limits. It retains aliases only when their descriptor is already cached, leaves namespaced types qualified to avoid collisions, and uses the existing mutex shared by concurrent queue workers. This should remove redundant indexed name lookups for types already fetched in the same project revision; expected benefit is bounded to lookup/SQLite/event-log work avoided on those hits. Incremental memory cost is capped at 512 KiB of string payload plus at most 4,096 map entries.
- Changes are in [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm) and [`services/decompiler/tests/decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm). No frontend changes were made.
- Free space on C: was about 30.1 GiB at this checkpoint. The running migration queue was left intact.

#### Problems and Resolutions

- Slow traces showed a much larger repeated event-read cost than the single name lookup. The name-cache change is deliberately narrow and does not claim to fix the full 3–4 second tail. Further profiling must distinguish event-store I/O contention, prototype type construction, and other provider work.
- The Tempo trace contains 5,844 spans and about 6.2 MiB of JSON. It was parsed in memory by the analysis command and only summaries were emitted; no trace dump was written to disk.

#### Validation

- Grafana Tempo datasource `tempo` returned trace `45f4f726d96753229b5682cd06112cd6`, including operation `op_63605975df8e92b203e69649fb0a045f` for `0x1402adbdc` (4.07 s native request). The slow-function cluster included `0x1402adc04`, `0x1402adc2c`, `0x1402adca4`, and `0x1402adcc4` at 2.97–3.36 s.
- Queue status was read through `runtime\rpc\rpc-agent.bat call op_4920f5b316d3c5434a8cd3406bdf07b2 taskQueue/status "{}"`; the backend remained live on this worktree with detailed TRACE logging configured.
- The unit test change has not yet been built or run at this checkpoint. No backend or migration restart has been attempted.

#### Performance and Process Reflection

- This checkpoint used about 15 minutes of wall time, primarily inspecting Tempo and making a focused cache/test change. The status RPC took 1.62 seconds. Grafana retrieval and local parsing completed in under one second per request; no full trace was printed to the conversation.
- No build/test command has been rerun yet. The next validation is the focused provider test, followed by the full decompiler test executable if the focused case passes. Backend runtime validation needs an updated backend process; restarting it while 12,500 tasks are pending would temporarily interrupt workers, so the unit test and queue progress are being checked first.

#### Final Outcome

- Confirmed that recent decompiler traces have multi-second latency on very small functions and identified type-name lookup as a measurable, but partial, avoidable cost.
- Added bounded cached name resolution plus a regression test; validation and a fresh-runtime performance comparison remain outstanding. The 70% semantic-parity target remains open.

### Progress Update — 2026-11-03 05:15 UTC

#### Execution Timeline

- 05:01–05:10 UTC: extended the saturated type-descriptor cache with bounded LRU retention. Recent descriptor/name hits now refresh recency; eviction stays within the existing 4,096-entry and 8 MiB descriptor limits. Added regression coverage for recent-type retention after saturation.
- 05:10–05:13 UTC: inspected the current Grafana trace `3be93b516de8980739965ccdd8a9bdcc`. Seven recent requests took 1.52–4.89 seconds and each reported the 4,096-entry type cache full; repeated `event_store.read_event` spans accounted for roughly 1.11–4.05 seconds per request. The trace contains concurrent operations, so it does not prove the new cache improves live throughput; the running backend has not been rebuilt with this change.
- 05:13–05:15 UTC: checked `FUN_140D513A4` against the Ghidra report and live `function/get` metadata. Both represent the inclusive range `0x140D513A4–0x140D51545`, 418 bytes. The existing fast scan's 36.36% score is therefore not explained by a function-boundary mismatch.

#### Implementation Details

- The LRU and test changes are in [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm) and [`services/decompiler/tests/decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm). Descriptor payload remains capped at 8 MiB; the alias cache remains capped at 4,096 entries / 512 KiB of key and ID text. LRU metadata has bounded cardinality and no disk cost.
- The range comparison was read-only: oracle [`FUN_140D513A4.md`](../../tests/ghidra_analysis_oracle/data/report/gta5/FUN_140D513A4.md) reports `0x140D513A4-0x140D51545`; live `function/get` returned the same `entry` and `end`, with `listingStateStale: false`. The RPC operation was `op_c831118a915e4e3ab700dace6a4fe41e`, trace `c791072da7dd1159de4820434ae5b47d`.

#### Problems and Resolutions

- The fast comparator row for `FUN_140D513A4` has low similarity (36.36%), but the body range matches exactly. The cause of its content-level mismatch remains to be triaged manually; this check does not identify it.
- A first CMake build attempt targeted a nonexistent test target because the cached configuration had `BUILD_TESTING=0` (0.62 s). A direct build outside the MSVC developer environment then failed to find `cstddef` (0.73 s); the repository wrapper supplied the expected environment and built successfully. The computer-use helper could not initialize because kernel assets were unavailable, so no UI action or backend restart was attempted.

#### Validation

- Focused provider test through `.\\build.bat decompiler --test --gtest_filter=DecompilerServiceTypeProvider.PrefetchesNestedSignatureGraphAndRetainsRecentTypesWhenFull`: passed (CTest 6/6; focused test 0.33 s). Direct filtered GoogleTest run: 1/1 passed in 0.05 s.
- Full `build\\tests\\decompiler_tests.exe`: 333/333 passed; GoogleTest reported 5.148 s, command wall time 20.169 s. These runs include the LRU implementation.
- `git diff --check`: passed (line-ending warnings only).
- Live `function/get` returned `entry: 0x140D513A4`, `end: 0x140D51545`, `listingStateStale: false`; the matching oracle report gives the same inclusive range. No live decompilation refresh or performance claim was made.

#### Performance and Process Reflection

- This checkpoint took about 18 minutes wall time including profiler inspection, the focused cache change and tests, and the range check. The final `function/get` RPC completed in about 2.6 seconds. The full decompiler test executable was run once; the focused CTest wrapper and direct GoogleTest case were each run once. No full backend suite or migration restart was repeated.
- The additional cache costs are bounded: at most 8 MiB of descriptors, 512 KiB of alias text, and 4,096 LRU/index entries. It adds no disk storage. A fresh live throughput measurement still requires safely updating the running backend.

#### Final Outcome

- Confirmed exact body-range equality for `FUN_140D513A4`; the low comparator score reflects a content-level discrepancy or comparator sensitivity, not a differing range.
- The LRU optimization and regression tests pass, but live performance remains unverified because the migration backend is still the older executable. The 70% semantic-parity goal remains open.

### Progress Update — 2026-11-03 05:21 UTC

#### Execution Timeline

- 05:16 UTC: `decompiler/get` for `FUN_140D513A4` returned `status: queued` and an empty source. The current task row remains pending; its new run is 262189. The previous successful run 248748 completed at 01:49:28 UTC.
- 05:17–05:19 UTC: inspected the prior run's Loki records and the checked-out materialized `.cpp`. The run supplied one valid body range of 418 bytes / 100 instructions and published two function files; its generated C was 5,199 bytes. The file's last-write time matches that run. A fresh API lookup nevertheless did not find a durable artifact and enqueued another run, so the reason for the missing durable record remains under investigation.
- 05:18–05:21 UTC: refreshed precise comparisons for two additional low-score candidates using the shared generated-source tree. `FUN_140A1DF20` rose from an old fast-scan score of 26.19% to 89.99% on its 05:19 UTC generated source; `FUN_1403A8A70` scored 97.44% in precise mode. The former's Ghidra report carries an unrecovered-jump-table warning.

#### Implementation Details

- Manually enumerated `FUN_140D513A4`'s selector behavior for values `0x00–0x1f`: both listings choose the same 16-byte global record for each selector, write its four 32-bit words to the same destination offsets, preserve the initial two-qword copy for all other signed-byte values, and return the destination pointer. The source has no child calls or extra global writes. Its 44.24% precise score is primarily a control-shape penalty: Ghidra expresses the selection as a short-circuit OR with side-effecting temporary assignments; ReCode emits explicit conditional branches and gotos. The current `.cpp` is from the earlier successful task run; a fresh artifact is still pending.
- `FUN_140A1DF20` is a 5-byte tail transfer. ReCode emits a wrapper call to the decoded destination. Ghidra's report expands into an unresolved indirect-jump path and reports a jumptable-recovery warning; the new precise score is 89.99%, with no body-extent mismatch.
- No code changes were made. The backend task and comparison artifacts are under `build/semantic-parity`; the comparator remains [`tests/ghidra_analysis_oracle/data/compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py).

#### Problems and Resolutions

- The old comparator scan substantially under-scored `FUN_140A1DF20`; a post-refresh precise comparison is above target. This reinforces that the complete scan must use current `.cpp` artifacts rather than treating old JSONL rows as present-state results.
- `FUN_140D513A4` has repeated completed task runs and corresponding published files, but `decompiler/get` returned an empty queued result at the current revision. The latest targeted queue row is still pending. I have not forced another task or restarted the active backend; the existing queued retry is allowed to run.

#### Validation

- `compare_decompilation.py --reports-root C:\\RE\\re\\tests\\ghidra_analysis_oracle\\data\\report\\gta5 --source-root C:\\RE\\projects\\gta5\\recode --address 140D513A4 --precise --show-diff 20`: one report, 44.24%, zero body-extent mismatches; comparator elapsed 0.98 s.
- The same command for `140A1DF20 --precise --show-diff 18`: one report, 89.99%, one Ghidra unrecovered-control-flow warning, zero body-extent mismatches; comparator elapsed 0.095 s.
- The same command for `1403A8A70 --precise --show-diff 16`: one report, 97.44%, zero body-extent mismatches; comparator elapsed 16.341 s (cold type/layout index work).
- Target task `74757` is pending at project revision 956158; its current row still points to the previous `source:74757` result while the new run waits. Grafana Loki trace `d88de0e6a718cee0ffa9b46d34c43592` records the prior successful native pass: 418 body bytes, 100 input instructions, 475 provider P-Code operations, zero output errors/warning comments, and atomic publication of the C++/header pair.
- No tests/builds were run because this checkpoint made no source or test changes.

#### Performance and Process Reflection

- This checkpoint used approximately 10 minutes of wall time. The source reads, RPC calls, and queue-history lookup were each under four seconds. Precise comparator runs took 0.98 s for `FUN_140D513A4`, 0.095 s for `FUN_140A1DF20`, and 16.341 s for the cold `FUN_1403A8A70` case. Each candidate was compared once in this checkpoint; no suite was rerun.
- The queue was left running. The comparator's cold type/layout indexing dominates one-function runtime; subsequent precise comparisons in the same process are much faster. No temporary comparison output was written outside ignored build artifacts.

#### Final Outcome

- Manually confirmed that the current materialized `FUN_140D513A4` behavior matches Ghidra across its selector cases, while noting that its fresh durable artifact is pending and its comparator score remains low due to structural representation differences.
- Confirmed that at least two previously low scores were stale/normalization-sensitive: the refreshed `FUN_140A1DF20` is 89.99%, and `FUN_1403A8A70` is 97.44%. Full current-source coverage and the >=70% target for every comparable function remain unverified and incomplete.

### Progress Update — 2026-11-03 06:14 UTC

#### Execution Timeline

- 06:01–06:04 UTC: checked the current worktree changes, confirmed the active parity goal, ran the existing comparator suite, and rechecked `FUN_140D513A4` with precise scoring. Its Ghidra and generated-source body bounds remain exactly `0x140D513A4–0x140D51545` (418 bytes, inclusive).
- 06:04–06:08 UTC: queried the live task queue and Grafana. The queue reported 161,470 completed, 9 failed, 9,845 pending and 14 running; the project-wide coordinator is complete. Tempo trace `0b9bd395032f66336edb41092d4ebdeb` shows one representative queued source publication taking 1.763 s, with a 1.325 s initial project-state-lock wait, a 277 ms final-state-lock wait, 434 ms artifact preparation, and 38.6 ms native decompilation. The associated warning log confirms at least one 1 s wait on `initial_state_mutex`. This is evidence for that trace, not proof that every task has the same bottleneck. The live process still runs the older backend build, so the pending source-text artifact change has not yet been measured in production.
- 06:05–06:09 UTC: the initial whole-corpus `--fast-scan` attempt was stopped after about 218 s with 2,720 JSONL rows written. Its observed rate was too low for a 169k-function scan. The command was intentionally terminated; its incomplete output is retained under ignored `build/semantic-parity/` while validating the replacement path.
- 06:09–06:14 UTC: profiled 120 addresses, removed full-normalizer work from the bulk-ranking path and candidate-list output, added a CLI regression test, and reran the comparator suite. The revised 120-address sample scored at 145.35 reports/s (0.826 s inside the comparator); a full sequential scan at that sample rate would still take about 19.5 minutes, so the next scan will use four disjoint address partitions.

#### Implementation Details

- [`tests/ghidra_analysis_oracle/data/compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py) now has a separate lightweight `canonicalize_fast_scan` path. It strips directives/comments, extracts one function, normalizes function/parameter/local names and sized scalar aliases, then tokenizes. It avoids the full pointer/class-layout and verified source normalizers. The bulk CLI also skips thunk-chain expansion, and `--fast-scan` prints its lowest-score candidates directly instead of reopening them through the expensive full normalizer. Use precise per-address comparisons to validate candidates before assigning semantic meaning to a low score.
- [`tests/ghidra_analysis_oracle/data/test_compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py) now verifies that the fast path matches full canonicalization on a simple type/parameter-alias case and that CLI scanning plus candidate output do not invoke full normalization or thunk expansion.
- [`tests/ghidra_analysis_oracle/data/README.md`](../tests/ghidra_analysis_oracle/data/README.md) documents the fast-scan ranking semantics and the requirement to validate selected candidates precisely.
- The native source publication optimization and regression tests from this checkpoint remain in [`runtime/rpc/service/source/function_artifact_builder.cppm`](../runtime/rpc/service/source/function_artifact_builder.cppm), [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm), [`runtime/rpc/service/source/generated_function_artifact.cppm`](../runtime/rpc/service/source/generated_function_artifact.cppm), and [`runtime/rpc/tests/unit/generated_function_artifact_tests.cppm`](../runtime/rpc/tests/unit/generated_function_artifact_tests.cppm). Source-text mode omits graph-only DTO construction while preserving the generated C++ text; the separate complete artifact path remains available for debugger/navigation requests.

#### Problems and Resolutions

- The first fast path still called the general `canonicalize`, which performs comment/body extraction more than once and applies verified pointer-alias transforms. In addition, the CLI recomputed full normalized scores for the displayed top candidates. `cProfile` attributed most time in a top-10 sample to type-layout indexing during this second pass. The new dedicated tokenizer and fast-mode candidate display remove those costs from bulk ranking; precise scoring remains unchanged.
- The first Grafana TraceQL query used an invalid pipeline form and returned HTTP 400; TraceQL reference docs showed that both span filters belong inside the initial selector. The corrected search succeeded. A first Loki filter matched no log line despite the stream containing data; a bounded broader query located the project-lock wait warning. These were query mistakes, not backend failures.
- The earlier 169,485-report attempt was terminated intentionally after its measured rate implied a multi-hour scan. It wrote only a small ignored partial artifact. Four address partitions will keep the per-process source-name working set bounded and use several CPU cores without changing the backend queue.

#### Validation

- `python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py`: first 168/168 passed in 2.703 s; after the fast-pipeline regression was added, 169/169 passed in 3.334 s.
- `python -m py_compile tests/ghidra_analysis_oracle/data/compare_decompilation.py tests/ghidra_analysis_oracle/data/test_compare_decompilation.py`: passed.
- Fast-scan benchmark over 120 report/source pairs: 120 matched, 0 missing source, 0 missing oracle C, comparator-reported 0.826 s / 145.35 reports/s; command wall time 1.785 s. This is a small sample, so it is an estimate rather than a measured whole-corpus rate.
- Precise comparison of `FUN_140D513A4`: 44.24% token-structure score, zero body-extent mismatch. Manual review confirmed the same global-table selection, writes, return value, and no child calls; its low score is primarily a control-flow representation difference.
- Isolated C++ build `build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.*`: build completed successfully; the wrapper reported 3/3 CTest executables passing in 1.15 s. Direct `recode_runtime_rpc_tests.exe --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.*`: 13/13 tests passed in 0.013 s. The direct test confirms the new source-text artifact path compiles and preserves source output. This binary is isolated and has not replaced the live backend.
- `git diff --check`: passed; Git emitted only existing LF-to-CRLF working-copy notices.
- Current disk snapshot: about 23.76 GiB free on C: and 0.04 GiB on F:. New comparator outputs are confined to the ignored build directory; the active scan output is small, and no large temporary corpus copy was created.

#### Performance and Process Reflection

- This checkpoint covered approximately 13 minutes from 06:01 to 06:14 UTC. The 120-address CPU profiles took 19.4 s and 5.2 s including profiler overhead; the optimized non-profile benchmark took 1.785 s wall time. The first whole-corpus scan was run once and deliberately stopped after 218 s; it was not retried with the same slow path. Comparator unit tests were run twice (2.703 s and 3.334 s), and syntax compilation once. The isolated native build took 780.3 s; its focused CTest run took 1.15 s, and the direct filtered test 0.013 s.
- The backend queue remains live with 14 workers and was not restarted. Grafana queries were narrow and completed in under a second. The initial malformed TraceQL query and empty over-filtered Loki query cost under a second each. No subagents or additional worktrees were used.
- `--fast-scan` now removes repeated verified-normalizer work; four address partitions are expected to reduce the 120-sample full-scan estimate from about 19.5 minutes to roughly 5–8 minutes, at the cost of four small per-process name sets and four temporary JSONL parts. This is an estimate and will be replaced with measured wall time. The queue may still rewrite sources during the scan, so the result is a moving snapshot until the queue drains.

#### Final Outcome

- Confirmed exact body-range equality and semantic agreement for `FUN_140D513A4`; its low score is not caused by mismatched function extent.
- Added a fast bulk-ranking path that avoids the profiler-identified repeated normalizers, with 169 passing comparator tests. Full-corpus fast ranking and precise review of all low-scoring comparable functions remain outstanding; the >=70% parity target is still open.
- Grafana evidence points to project-state lock waits as one concrete source-publication cost in a representative live trace. The source-text artifact change compiled in an isolated build but has not yet been activated on the live process, so its queue throughput effect remains unmeasured.

### Progress Update — 2026-11-03 06:41 UTC

#### Execution Timeline

- 06:35–06:37 UTC: resumed the four partitioned fast scans and verified that all four Python workers and their Blender Python children were still running. The prior partial outputs cover 66,145 rows; the resumed outputs had added 30,405 rows by 06:40 UTC.
- 06:36–06:38 UTC: reviewed the previous `FUN_140D513A4` comparison and confirmed the body range is still exactly `0x140D513A4–0x140D51545` (418 bytes inclusive). Added a narrow fast-scan normalization for small named-global versus typed-pointer-literal returns, guarded by Low-P-code evidence.
- 06:38–06:40 UTC: added the normalization regression test and documented the constrained reload in the comparator README. Two initial full-suite runs exposed a test-fixture assumption about the fast reader retaining the first 4 KiB; the test was corrected to assert that the skipped instruction rows are absent, not that the section heading itself is absent.
- 06:40–06:41 UTC: the focused test and full 172-test suite passed. The real GTA V `FUN_140914E88` report/source pair scored 100% in fast mode and recorded `verified_constant_address_return` in the JSONL result.

#### Implementation Details

- [`tests/ghidra_analysis_oracle/data/compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/compare_decompilation.py): bulk scan now checks for the narrow symbolic-address-return / typed-pointer-literal shape before doing additional work. Only a candidate report at most 64 KiB is reloaded; normalization is applied only when the full Low-P-code proves a two-instruction `LEA RAX,[address]` / `RET`, the P-code copies the same address to `RAX`, Ghidra returns a named global address, and generated C++ returns that exact literal. Ordinary pairs retain the lightweight path.
- [`tests/ghidra_analysis_oracle/data/test_compare_decompilation.py`](../tests/ghidra_analysis_oracle/data/test_compare_decompilation.py): added a fast-path regression test with the Low-P-code instruction rows omitted from the excerpt, checking that the proof-gated normalization produces identical token streams.
- [`tests/ghidra_analysis_oracle/data/README.md`](../tests/ghidra_analysis_oracle/data/README.md): documents the 64 KiB cap and the instruction-evidence requirement.
- Real-function check output: [`fast-constant-address-verification.jsonl`](../build/semantic-parity/fast-constant-address-verification.jsonl) records 100.0% weighted similarity and the verified normalization for `FUN_140914E88`.

#### Problems and Resolutions

- The first full test run failed after 2.84 s because the synthetic report fit inside the fast reader's initial header buffer; the reader correctly returned the full report, invalidating the test's assumption. After adding a P-code middle section, the second run failed after 2.03 s because the excerpt intentionally keeps the Low-P-code heading in the header while omitting the instruction rows. The assertion now checks that the `LEA` evidence is absent from the excerpt. The focused test then passed.
- A read-only scan-status PowerShell command failed after 2.08 s because `Join-Path` received a concatenation operator as an extra argument. Corrected the log-path interpolation; the status query then reported all four output counts successfully. This was a command construction error, not a scan failure.
- The resumed scan is a moving snapshot because the source tree can still be updated by background decompilation. No backend process was restarted while its queue was active.

#### Validation

- `python -m unittest test_compare_decompilation.FastScanPipelineTest.test_fast_scan_verifies_small_constant_address_return_with_full_pcode`: 1/1 passed in 0.024 s.
- `python -m unittest discover -s tests/ghidra_analysis_oracle/data -p test_compare_decompilation.py`: first run failed (172 tests, 2.84 s), second run failed (172 tests, 2.03 s), final run passed (172 tests, 2.53 s). The two failures were the fixture assumptions described above.
- `python -m py_compile tests/ghidra_analysis_oracle/data/compare_decompilation.py tests/ghidra_analysis_oracle/data/test_compare_decompilation.py`: passed. `git diff --check`: passed; Git emitted only working-copy LF-to-CRLF notices.
- Real-pair CLI check for `FUN_140914E88` with `--fast-scan`: 100.0% weighted score; JSONL metadata confirms the verified constant-address normalization. Command wall time was 0.77 s without JSONL output and about 1 s with output capture.
- By 06:40 UTC, the four resumed JSONL parts contained 7,531, 7,592, 7,588, and 7,694 rows (30,405 total); with the validated prior partial prefixes, 96,550/169,485 reports had been ranked. Eight scan processes (four parent workers and four child interpreters) remained active. The earlier fast-scan output contains 66,078 compared functions, 66 expanded Ghidra thunks, and one Ghidra decompilation failure among its 66,145 rows; precise triage remains necessary.
- Disk snapshot: C: had approximately 24.41 GiB free; F: had approximately 0.04 GiB free. New reports and temporary scan parts remain under ignored `build/semantic-parity/` on C:.

#### Performance and Process Reflection

- This checkpoint took approximately 6 minutes of direct work (06:35–06:41 UTC). The focused test took 0.024 s; the final full comparator suite took 2.53 s; syntax validation plus `git diff --check` took 0.96 s. The two failing full-suite runs together consumed about 4.87 s of test time; one status-command construction error consumed 2.08 s. No build was run because this checkpoint changed only comparator Python, its tests, and documentation; the decompiler/backend work is unchanged.
- The normalization adds no per-function file reload for ordinary source pairs: cheap marker checks run first, and full report I/O is limited to shape-matching pairs under 64 KiB. The exact semantic proof remains bounded to one small report and does not change the scanner's RAM working set. Scan throughput is measured by four concurrent workers, but the source tree may move while they run; no claim about final corpus parity is made yet.
- No subagents or worktree coordination were involved. The main time costs were diagnosing the test reader boundary and fixing a PowerShell status query; both were corrected without touching generated project data.

#### Final Outcome

- Confirmed that `FUN_140D513A4` has identical Ghidra/generated body ranges. The low structural score is not an extent mismatch.
- Added a proof-gated fast-path normalization that prevents one verified cosmetic difference from producing a false-low rank, plus unit coverage and documentation. All 172 comparator unit tests pass.
- The full 169,485-report scan and the required ≥70% per-function semantic parity target remain in progress. The current candidate list still requires precise and manual semantic triage for large discrepancies.


### Progress Update - 2026-11-03 07:26 UTC

#### Execution Timeline

- 06:58-07:05 UTC: completed the four partitioned fast scans for all 169,485 GTA V oracle reports. The combined output contains 169,281 direct comparisons, 197 Ghidra-thunk-expanded rows, 6 Ghidra decompilation failures, and 1 report without a generated source.
- 07:05 UTC: reran precise comparisons for all 70 addresses previously recorded below 70%. Fifty-two remain below 70%, including 29 below 50%; the current minimum is 20.17%. None of these 70 precise results reports a body-extent mismatch. Twenty-five oracle reports carry Ghidra's unrecovered-control-flow warning.
- 07:19-07:26 UTC: investigated the low-scoring FUN_1408E7208, FUN_1403992E8, and FUN_14129F5D0 pairs; reconfirmed the FUN_140D513A4 range question; and checked the live _local_unwind source artifact and queue state through the running backend.

#### Implementation Details

- No code or test files changed in this checkpoint. The full scan and precise outputs remain in ignored build/semantic-parity files.
- FUN_1408E7208 remains at 34.41% in precise mode. Manual comparison found the same direct helper calls and the same active condition/global state, while Ghidra expands very large std::_Func_impl template declarations and ReCode represents their stack objects and virtual cleanup at a lower level. Its global differences are address presentation (DAT names versus the same numeric literals) and the _DAT prefix, not yet evidence of a missing global access.
- FUN_1403992E8 and FUN_14129F5D0 both show Ghidra's direct switch(input) beside ReCode's bounds check, lookup tables, and switch on branch-target offsets. This is a plausible representation mismatch, but the full data-table-to-output mapping has not yet been checked for every input, so neither is marked semantically equivalent yet.
- FUN_140D513A4 still has the exact inclusive body range 0x140D513A4-0x140D51545 (418 bytes). This confirms that its low token score is not a range mismatch; the prior manual review found the same selector outputs, global record reads, writes, and return value.
- Correction to earlier _local_unwind notes: the reported 80.76% result was from a live service response and did not prove that the materialized source was current. The .cpp read by the comparator still contains a zero-argument call and currently scores 30.74%. Its oracle range is 0x14171F5B0-0x14171F5D3 (36 bytes), matching the generated function's input body extent. Live decompiler/get returned status queued with no source; task 117481 / run 254470 is still pending at revision 956158. The materialized artifact has not yet incorporated the argument fix.

#### Problems and Resolutions

- A prior progress note conflated a live RPC decompilation response with the on-disk .cpp consumed by the comparator. Rechecking both independently exposed the stale materialized artifact; the parity result is now recorded as unresolved until the queued source is published and compared again.
- The first inline table-check helper failed because the isolated JavaScript runtime does not provide btoa; a follow-up runner exceeded the 10-second capture window and returned no summary. These were investigation-tool failures, not comparator or backend failures. No partial table-equivalence claim is based on them.
- One broad Loki filter for dotenv returned no rows after scanning 2,685,775 entries over 24 hours (17.2 s). A narrow startup-window query then confirmed the active backend's telemetry startup record reports both log-level sources as dotenv.

#### Validation

- python tests/ghidra_analysis_oracle/data/compare_decompilation.py --reports-root C:\\RE\\re\\tests\\ghidra_analysis_oracle\\data\\report\\gta5 --source-root C:\\RE\\projects\\gta5\\recode --address 14171F5B0 --precise --show-diff 20: completed in 1.9 s; one comparison, 30.74%, zero body-extent mismatches.
- The same precise command for 1408E7208 and 14129F5D0: 34.41% (0.528 s) and 38.50% (0.087 s), respectively; both report zero body-extent mismatches.
- Read-only Ghidra get_current_program_info identified the active GTA5.exe program. Read-only memory inspection returned the jump-table data for FUN_1403992E8; exhaustive table-to-output equivalence is still pending.
- Runtime SQLite read-only query showed 8,423 decompilation tasks pending, 14 running, 162,892 completed, 9 failed, and 13 superseded. decompiler/get returned a queued response for _local_unwind; no code was changed by the request.
- The startup telemetry record for the live backend reported recode_telemetry_global_level_source=dotenv and recode_telemetry_component_levels_source=dotenv, satisfying the TRACE-logging precondition before the RPC call.
- No tests or builds were run because this checkpoint made no source changes.

#### Performance and Process Reflection

- This checkpoint covered approximately 7 minutes of wall time (07:19-07:26 UTC): about 6 minutes of investigation, no editing, and no build or test time. Each precise comparator invocation took 0.087-1.9 seconds. The backend RPC took 2.6 seconds. The unsuccessful broad Loki query took 17.2 seconds; the narrow startup query took under one second. The table-analysis helper failed once before launching and once without capturing a result after its 10-second yield window.
- No full comparator scan was repeated; the existing completed scan was reused. No generated corpus was copied, and no temporary output was written outside the ignored build directory. Disk capacity was not remeasured because this checkpoint generated no large artifacts.
- A similar table verification should use a runner with an explicit 30-second timeout and retain the returned read-only byte arrays only in the current process. That avoids losing the result to a short yield window.

#### Final Outcome

- The body ranges for the questioned function FUN_140D513A4 match exactly. All 70 current precise candidate comparisons also report matching body extents.
- The active queue continues to process tasks, but the materialized _local_unwind source remains stale despite a live-service result previously appearing fixed. Its new queued run must publish before that case can be called resolved.
- The >=70% target remains incomplete: 52 of the 70 precisely rechecked candidates still score below 70%, and the full corpus has not been precisely reviewed. No fixes or tests were added in this checkpoint.


### Progress Update - 2026-11-03 07:55 UTC

#### Execution Timeline

- 07:41-07:45 UTC: inspected the previously prepared imported-Windows-API catalogue and checked the low-scoring IAT thunk reports against their declared signatures and Ghidra body ranges.
- 07:45-07:50 UTC: added 21 missing imported API prototypes to the fixed catalogue and added provider tests for every return type, argument count, and argument-width pattern in the new entries.
- 07:50-07:51 UTC: ran the focused provider tests; the build recompiled the decompiler service and provider-test module, then passed all six selected CTest targets.
- 07:51-07:52 UTC: ran the full decompiler test suite once, then strengthened the new assertions to verify each parameter width.
- 07:52-07:55 UTC: reran the full decompiler suite against the final test changes; all seven registered targets passed. Queried the live task queue read-only and confirmed it is still processing work.

#### Implementation Details

- [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm) now keeps supported fixed Windows API prototypes in a sorted compile-time table and uses `std::ranges::lower_bound` for lookup. Besides the existing mappings, it covers 21 APIs used by low-scoring GTA V import thunks: `EnumProcessModules`, both `GetFileVersionInfo` variants, three PSAPI module queries, six IMM32 APIs, four Media Foundation APIs, `SetEvent`, both `VerQueryValue` variants, `WinVerifyTrust`, and `WTHelperProvDataFromStateData`.
- [`services/decompiler/tests/decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm) checks that each new import retains its return type and full sequence of pointer, 32-bit unsigned, and 32-bit signed parameter types. The existing nine-argument `CoInitializeSecurity` and exact-tail-wrapper tests remain in place.
- The catalogue is a small fixed read-only table with logarithmic lookup; it adds only a few KiB of static metadata and no database query or per-function body-range scan. No performance benchmark was needed for this bounded lookup change; runtime speed impact has not been measured.
- Oracle inspection confirms the affected short functions are import thunks that jump through their IAT entries. They had the correct instruction body but were materialized with empty `void(void)` signatures. This change repairs their ABI input; it does not change instruction bytes or body ranges.

#### Problems and Resolutions

- The initial focused invocation exceeded the command runner's first 30-second output window while C++ modules were compiling. One continuation returned the normal test result; the command did not fail and no retry was needed.
- The final provider test also checks parameter widths, because count-only coverage could miss a wrong register/stack ABI classification. The final full suite passed after that strengthening.
- The live backend is still serving the queue with its previously built executable. It currently has 14 active workers, 7,723 pending tasks, 9 failed tasks, and 163,592 completed tasks. I did not restart or replace it while it was active, so the new prototypes have not yet been applied to the materialized GTA V source files.

#### Validation

- Focused command: `build.bat decompiler --test --gtest_filter=DecompilerServicePrototypeProvider.BuildsPrototypesForObservedGhidraImportThunks:DecompilerServicePrototypeProvider.BuildsCoInitializeSecurityPrototypeWithAllNineArguments`; build succeeded and all 6 selected CTest targets passed. The command took about 60 seconds across the runner's initial output window and one continuation; the CTest portion took 0.17 seconds.
- Full command: `build.bat decompiler --test` was run twice in this checkpoint, once before and once after strengthening the parameter-width assertions. Both runs passed all 7/7 targets. The final CTest run took 20.69 seconds; the full command took about 56 seconds across the runner's initial output window and one continuation.
- `git diff --check` passed in both invocations; Git emitted only line-ending conversion notices for the touched C++ module files.
- Read-only `taskQueue/status` RPC: 14 active workers, 7,723 pending, 163,592 completed, 9 failed, 13 superseded; the project coordinator run is complete, while remaining individual tasks continue in the queue.
- The earlier precise comparison still reports exact body-range equality for `FUN_140D513A4`; all 70 currently rechecked low candidates show no body-extent mismatch. The new import-thunk sources still need a fresh publication under the rebuilt backend before scoring the changed signatures.

#### Performance and Process Reflection

- This checkpoint took about 14 minutes of wall time from the 07:41 UTC live-queue snapshot to this report update. Roughly 8 minutes were spent inspecting signatures, implementing the table, and preparing coverage; native build and test execution took about 2 minutes in aggregate. Three validation invocations were run: one focused test command and two full decompiler-suite commands, all passing. There were no code failures or retries.
- The command runner returned two build commands after 30 seconds with an active session; each was completed with one continuation, not repeated polling. The first full decompiler test run took 24.5 seconds. Disk free space remained about 23.8 GiB at the last measured checkpoint; this change created no large artifacts.
- The new lookup is bounded by a 33-entry compile-time table and adds no project-sized RAM structure or disk output. A future backend restart should wait for the current worker batch to drain, then re-decompile the affected thunk addresses and compare their newly published `.cpp` files. That targeted refresh is still required to measure semantic-score improvement.

#### Final Outcome

- Added and tested 21 Windows API prototypes corresponding to import thunks identified among the low-scoring GTA V candidates. The body ranges already matched; the defect was missing ABI information.
- The full decompiler test suite passes 7/7, including checks for all new return types and parameter-width sequences.
- The live queue remains active on the old executable, so the generated source and comparator results have not yet confirmed the runtime effect. The >=70% target remains open, and the 52 previously identified sub-70 candidates still require targeted regeneration and semantic review.


### Progress Update - 2026-11-03 08:15 UTC

#### Execution Timeline

- 08:02-08:04 UTC: inspected the pending event-store optimization and current worktree changes; checked the live queue through `rpc-agent.bat` and confirmed the backend still has 14 active workers.
- 08:04-08:10 UTC: added a 2,048-member SQLite-checkpoint regression test for the lazy frame-member offset cache. The first test fixture failed because `HistoryRecordChanged` is not registered by the active runtime; replaced it with registered `ProjectCreated` events with varying idempotency-key lengths.
- 08:10 UTC: reran the focused runtime test successfully, then ran the complete runtime test target. All runtime tests passed in 56.08 seconds.
- 08:12-08:15 UTC: manually verified the low-scoring `FUN_1403992E8` output against the Ghidra oracle and GTA5 memory tables, including every selector value in the 144-entry range.

#### Implementation Details

- [`runtime/event_store/append_only_log.cppm`](../runtime/event_store/append_only_log.cppm) now lazily indexes member offsets only when an existing SQLite projection resolves a single event by sequence. A repeated lookup into the same immutable frame uses the direct offset instead of seeking through every preceding encoded event. Batched lookups retain their existing one-pass scan.
- The in-memory LRU is capped at 8 MiB and 32 frames; a complete frame contains at most the event-batch limit of 16,384 members (at most 256 KiB of two-`uint64_t` offsets). It is not built during project open, adds no persistent disk data, and is cleared when the event-log fingerprint changes externally. Different frame offsets use 64 striped build locks so concurrent first reads of the same frame share one scan.
- [`runtime/tests/event_store_runtime_tests.cppm`](../runtime/tests/event_store_runtime_tests.cppm) verifies a 2,048-event frame first indexes only the prefix through member 29, extends the prefix to the last member on demand, serves a later first-member lookup from cache, and rejects a frame modified externally after reopening from a SQLite checkpoint.
- `FUN_1403992E8` has an exact body-range match (`0x1403992E8–0x140399334`, 77 addresses). The comparator assigns only 28.98% because Ghidra renders the direct switch cases while ReCode renders a bounded indirect jump-table dispatch. Reading the 144 selector bytes at `0x140399350` and the six relative jump entries at `0x140399338` shows exact nonzero return sets: return 1 for `{1,4,7,81,90,99,108,109,116}`, return 2 for `{51,52,76,77,79,80,82,83,87,94,95,100,101,107,110,112,121,136}`, return 3 for `{17,22,23,29,31,32,41,72,86,88,89,102,104,114,120,122,123,124,135}`, and return 4 for `{20}`. All other values in `1..144` dispatch to the zero-return block; the generated unsigned range guard returns zero outside that range. This is a comparator false low, not a demonstrated decompiler semantic defect.
- The live backend remains on the old executable, so this offset-cache change has not yet been measured against the running migration. A cold lookup scans only the prefix up to its requested member; later reads below that high-water ordinal use direct offsets, and farther reads extend the prefix. No throughput improvement is claimed until a post-restart Grafana trace confirms it.

#### Problems and Resolutions

- The first fixture used an unregistered synthetic event type, so `SqliteProjectionStore::persist_batch` correctly rejected it. The failure was in the test data, not event-log indexing. Replacing it with the runtime's registered `ProjectCreated` event type resolved the fixture, and the focused test passed.
- A first offline switch-table comparison used relative branch offsets as absolute addresses and therefore produced a false mismatch. The Ghidra P-code explicitly adds the image base `0x140000000`; applying that relocation yielded exact switch output sets.
- No production queue restart was attempted. The live queue was still running, so replacing its backend would interrupt active work and prevent the required before/after runtime measurement.

#### Validation

- `build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.EventLogCachesFrameMemberOffsetsForSqliteSequenceLookups`: final run passed; CTest target duration 1.79 seconds, GoogleTest case 1.64 seconds. The build recompiled and linked the runtime test executable.
- The focused test was attempted three times. Attempt 1 took about 60 seconds and failed after 0.27 seconds because the unregistered synthetic `HistoryRecordChanged` type could not be projected. Attempt 2 took 27.43 seconds and exposed the same fixture error with its diagnostic. Attempt 3 took about 54.8 seconds, passed in 1.64 seconds, and verified cold-build then cache-hit behavior.
- `build.bat runtime --test`: passed the full `recode_runtime_tests` target, 56.08 seconds; Ninja reported no additional build work.
- `git diff --check -- runtime/event_store/append_only_log.cppm runtime/tests/event_store_runtime_tests.cppm`: passed with no output.
- Precise comparator command for `FUN_1403992E8`: 28.98%, zero body-range mismatches. Read-only Ghidra memory calls read 24 bytes at `0x140399338` and 144 bytes at `0x140399350`; program identity was confirmed as `GTA5.exe` before the reads.
- Live `taskQueue/status` RPC: 14 active workers, 2,027 pending, 169,288 completed, 9 failed, 13 superseded. This is still the old backend and the run remains active. Free space on `C:` was 24.82 GB after validation; no large task outputs were added.

#### Performance and Process Reflection

- This continuation covered approximately 13 minutes from the 08:02 UTC inspection through the 08:15 UTC report update. About 5 minutes were spent inspecting the frame-read path and tests, 3 minutes adding and correcting the regression fixture, 4 minutes in builds and tests, and 1 minute on manual Ghidra table verification. The two failed focused runs consumed approximately 87 seconds of build/runner time and 0.53 seconds of GoogleTest time; their errors were captured and corrected rather than hidden.
- The full runtime suite was run once because the change affects shared event-store behavior; the focused regression test was run three times to diagnose its test fixture and verify the final path. No build or test ran concurrently with another build. The live GTA5 queue continued independently on its existing executable.
- The regression test uses 2,048 records rather than a full 16,384-record frame to keep the suite fast while still exercising a late prefix extension, variable encoded event sizes, and fingerprint invalidation. Grafana measurement against the active queue remains pending because the rebuilt executable is not yet running.

#### Final Outcome

- The bounded lazy offset cache and regression test are implemented, and the full runtime suite passes.
- `FUN_1403992E8` is manually verified semantically equivalent despite its 28.98% comparator score; its low score comes from direct-switch versus indirect-jump-table form.
- The live decompilation run is still active at 169,288 completed, 2,027 pending, 9 failed, and 14 running. The cache has not been deployed to that process, and the >=70% per-function objective remains incomplete.


### Progress Update - 2026-11-03 08:22 UTC

#### Execution Timeline

- 08:15-08:17 UTC: inspected a second low-scoring switch-lowered function, `FUN_14129F5D0`, and matched its 40-entry selector table against the Ghidra switch cases.
- 08:17-08:19 UTC: read the recorded Tempo trace for task 117481 again and confirmed the repeated SQLite-index event reads were the dominant slow input-preparation stage. The queue completed its final active tasks by 08:21 UTC.
- 08:19-08:21 UTC: corrected the offset cache to index only the requested prefix; expanded the regression test to cover prefix extension and external file mutation; reran the focused test and the complete runtime suite.
- 08:21 UTC: verified the queue is idle and all durable task rows are terminal, then checked the frontend migration launcher behavior before deciding how to activate the rebuilt backend safely.

#### Implementation Details

- The frame-offset cache now builds only through the requested member ordinal. A request for ordinal 29 indexes 30 offsets rather than scanning the rest of a potentially large frame; a subsequent request near the frame end extends the same prefix under the same per-frame stripe lock. The LRU still retains at most 8 MiB across 32 frames.
- The final regression case checks three states (cold prefix, farther prefix extension, direct cache hit) and verifies that an external event-log mutation after those reads remains checksum-rejected.
- Tempo trace `f87b5144a7e00679c10e3e4b4890ae7c` showed sequence 109319 (448-byte payload, frame ordinal 10,589 of 16,384) taking 179.95 ms, 200.37 ms, and 192.24 ms across three stages for the same function. Nearby indexed reads at sequence 200228 took 0.64 ms, demonstrating that the SQLite row lookup itself is not the bottleneck. This is direct pre-fix evidence; no post-fix speedup is claimed yet.
- `FUN_14129F5D0` scores 38.50% with zero reported body-range mismatch. Ghidra's direct switch and ReCode's jump-table dispatch return identical values for every input in `0..39`: return `0x10` for `{1,3,17,19}`, `0x20` for `{2,4,5,6,8,9,18,24,25,27,29,39}`, `0x40` for `{7,11,12}`, `0x80` for `{10}`, `8` for `{13}`, and `0x28` for `{30,31}`; all remaining inputs and values at least 40 return zero. This second low score is also a representation mismatch, verified against the 40 selector bytes and seven relative branch targets in GTA5 memory.
- The frontend script `dev:extension:real:migration:gta5` targets the already migrated `C:\RE\projects\gta5` directory. Its launcher detects the existing project marker and switches to ready/open mode, avoiding a destructive second migration. The old backend can now be safely retired because its status is `activeWorkers=0`, `pending=0`, `running=0`; the run ended with 171,329 completed, 9 failed, and 13 superseded task rows, while four functions remain marked pending in the source-currentness index.

#### Problems and Resolutions

- The first offset-cache design scanned an entire frame even when the requested event was near its start. The pre-fix trace proved some such reads are already sub-millisecond, so full-frame scanning would have regressed them. The implementation and test now use prefix indexing, preserving the low-ordinal path while eliminating repeat scans.
- The 21 imported API prototype additions and the frame-cache implementation are not present in the old live backend process. The previous queue has drained, so the remaining task is to rebuild/relaunch through the existing frontend command and measure the new path before claiming the speedup.
- The `dev:extension:real:migration:gta5` launcher checks the destination marker and opens an existing project in ready mode. This keeps the existing project and event history intact; it does not rerun GZF import when that destination already exists.

#### Validation

- Final focused command `build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.EventLogCachesFrameMemberOffsetsForSqliteSequenceLookups`: passed, CTest duration 4.59 seconds, GoogleTest case 4.49 seconds. The build recompiled the event-store module and dependent runtime-test modules.
- Final complete command `build.bat runtime --test`: passed, 1/1 registered runtime target, 58.81 seconds. Ninja reported no additional build work.
- Before the prefix refinement, the same full runtime command passed once in 56.08 seconds; that result was repeated after the refinement and passed in 58.81 seconds.
- `git diff --check -- runtime/event_store/append_only_log.cppm runtime/tests/event_store_runtime_tests.cppm tasks/2026-11-01_01-52-09_gta5_semantic_parity.md`: passed; Git reported only the report's existing LF-to-CRLF worktree conversion warning.
- Read-only Grafana call `get_tempo_trace` retrieved the named trace; its relevant repeated event-read durations were extracted from the span payload. The new code was not live during that trace.
- `taskQueue/status` at the end of the prior run reported 0 active workers, 0 pending tasks, 171,329 completed, 9 failed, 13 superseded, and 4 source-currentness items still pending. Free space was 25.2 GB.

#### Performance and Process Reflection

- This update covered approximately 7 minutes (08:15-08:22 UTC), with about 2 minutes on the manual table proof, 2 minutes on the cache refinement, 2 minutes on focused/full validation, and under a minute on queue/launcher state checks. The longer validation time across the whole continuation (08:02-08:22, about 20 minutes) included roughly 5 minutes reviewing the old read path, 4 minutes editing/tests, 6 minutes compiling runtime modules across four focused attempts, and 2 minutes running two full runtime suites; remaining time was trace and semantic investigation. These are rounded estimates from command durations and timestamps.
- Six focused CTest invocations were made: four focused regression attempts (two fixture failures, then two passes) and two complete runtime-suite passes (one before and one after the final prefix refinement). The fixture failures took 0.27 and 0.26 seconds in GoogleTest and were resolved by using a registered event type. No final code failure remains in the runtime suite.
- The full runtime suite was rerun after the prefix correction because it changes frame recovery/read behavior. No full comparator scan was repeated; only the two targeted low-score comparisons and their bounded table-memory reads were run. The backend restart/performance comparison is next; no large migration output was generated during this update.

#### Final Outcome

- The event-offset cache now avoids both repeated linear scans and an unnecessary full-frame scan for early sequence lookups. Focused and full runtime tests pass on the final implementation.
- Two low-scoring switch-dispatch functions (`FUN_1403992E8` and `FUN_14129F5D0`) have exact manually proven behavior; their scores are comparator representation artifacts.
- The previous GTA5 queue completed with nine failed tasks and four source-currentness records pending. The rebuilt backend has not yet been launched, the generated-source corpus has not been regenerated with the new executable, and the >=70% objective remains incomplete.


### Finalization Continuation - 2026-11-03 12:48 UTC

#### Continuation Task Statement

Stop broad semantic-parity refinement and finish the current implementation in a working state with its essential tests passing. Commit the accumulated work in the `gta5-semantic-parity` worktree, merge it into the main checkout while resolving any conflicts, then run the complete backend test suite. Fix failures and rerun the affected tests. In particular, run `tests/integration/end_to_end_tests.cppm` and review generated Markdown report changes for material semantic failures such as missing halts; cosmetic report differences are acceptable.

#### Execution Timeline

- 2026-11-03 12:42-12:47 UTC (approx.) - Correlated a production RPC failure with Grafana Tempo. The prototype mutation durably advanced the project revision, then a nonresident function caused a full model-refresh fallback and the response builder failed to find the owner in the bounded in-memory snapshot.
- 2026-11-03 12:47-12:48 UTC - Changed the nonresident refresh path to update only the bounded query/revision state and an existing single-function cache entry. Changed mutation response construction to resolve the owner from the indexed project query. Added an integration regression using a 64-function resident working set.
- 2026-11-03 12:48 UTC - Rebuilt the isolated RPC test target and ran the new regression and the existing prototype replacement/restoration scenario; both passed. Reviewed report status/error markers and confirmed no `halt_missing`, `halt missing`, or `missing halt` marker in the changed integration reports.

#### Implementation Details

- The targeted RPC correction is in [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), [`runtime/rpc/backend_service_refresh.cppm`](../runtime/rpc/backend_service_refresh.cppm), and [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm). Nonresident scoped metadata edits no longer rebuild the model's bounded function page; mutation replies use the indexed query to resolve the edited function and its generated source paths.
- [`runtime/rpc/tests/integration/backend_service_type_edit_tests.cppm`](../runtime/rpc/tests/integration/backend_service_type_edit_tests.cppm) now covers an out-of-working-set function whose prototype mutation must return success after durable publication without invoking `refresh_model`.
- The generated report diffs include changed type spellings and control-flow structure. This checkpoint did not treat those diffs as proof of equivalence; the complete end-to-end test run and its report checks remain pending.

#### Problems and Resolutions

- A prototype mutation on a function outside the first 512 resident snapshots could persist successfully but return an RPC error. Grafana showed `full_refresh_fallback` followed by the response-owner lookup failure. The fix uses a targeted indexed lookup and keeps the existing bounded model working set. The dedicated regression exercises the out-of-set case.
- Earlier attempts to build beside the live backend hit executable/DLL file locks and an initial isolated test executable was stale. Validation moved to an isolated CMake build directory, which was reconfigured against the correct worktree and rebuilt before executing the focused tests. The live GTA5 backend was left running.

#### Validation

- Isolated CMake configure: `cmake -S C:\RE\wt\gta5-semantic-parity\re -B C:\RE\wt\gta5-semantic-parity\re\build\semantic-parity-isolated-rpc -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_TESTING=1 -DRECODE_TEST_SNAPSHOT_MODE=VERIFY -DRECODE_DISABLE_PDB=ON` - passed in 6.4 seconds.
- Isolated RPC test-target build: `cmake --build C:\RE\wt\gta5-semantic-parity\re\build\semantic-parity-isolated-rpc --target recode_runtime_rpc_tests --parallel 4` - passed after a 3-minute initial graph rebuild. CMake module dyndep emitted analyzer-module location disagreement diagnostics, but Ninja completed and linked the test executable successfully.
- `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.NonresidentFunctionPrototypeMutationUsesBoundedSnapshot` - passed (one test, 7.064 seconds; process 28.766 seconds).
- `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.OrdinaryFunctionPrototypeCanBeReplacedAndRestored` - passed (one test, 8.888 seconds; process 27.856 seconds).
- Report marker checks found no `halt_missing`, `halt missing`, `missing halt`, or native decompiler failure marker in the changed integration report set. Full backend and end-to-end test results will be appended after the main-checkout run.

#### Performance and Process Reflection

- This finalization checkpoint took approximately 6 minutes of wall time (12:42-12:48 UTC). Roughly 2 minutes went to trace and code-path review, 3 minutes to the isolated build, and 1 minute to focused tests and report checks. The focused test commands each ran once; the new regression required several earlier fixture corrections, documented in the ongoing work history above. The isolated build was used because the active production backend held the normal worktree binaries open.
- C: had approximately 18.8 GiB free at the checkpoint, down from about 24.7 GiB before the isolated build. The build output is ignored under `build/`; no large tracked or untracked artifacts were added. The full backend test suite and its duration are still pending.

#### Final Outcome

- The out-of-working-set mutation path has a regression test and both focused RPC tests pass. The accumulated work is ready for commit and merge into the main checkout.
- Full backend validation, final end-to-end semantic-report review, any necessary fixes, and the >=70% semantic-parity target remain outstanding. Broad parity refinement is paused per the user's updated direction.
