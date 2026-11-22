# Current Compiler Errors: test_analyzers_integration_no_pdb

## Task Statement

Perform verification only. Resolve the paired frontend checkout through `scripts\show_project_paths.bat` and invoke exactly `pnpm run dev:extension:test_analyzers_integration_no_pdb`. Force-redecompile all 343 internal functions, then regenerate all 717 generated paths only after the native batch is idle. Compile every file selected by the generated `materialized_sources.json`, using the existing build tree and round-eight procedure. Update this report with round-eight diagnostic totals, categories, exact generated-source locations, comparisons with prior rounds, runtime trace/operation IDs, and the complete compiler log. Preserve all round history and make no implementation/source changes. The source changes under verification correct three invalid C++ cast-type spellings and enable exact pointer-result assignment repair; record their compiler outcome without speculative fixes. The previously reported main PID 49896 is stopped; do not disturb the separate `materialized-global-init-plan` worktree backend. Check disk space, preserve project data, verify the actual no-PDB instance if the profile runner reports `Unknown: ChildProcess.kill`, minimize setup, and finish once this report is recorded.

## Round Eight: Latest Results

Round eight emitted **42 errors in 29 function translation units**, **zero header errors**, and **182 warning diagnostic lines**. The generated manifest selected all **717** source/header paths; compilation exited 1. This is **four fewer errors than round seven**, **11 fewer than round six**, **38 fewer than round four**, and **443 fewer than round five**. The full transcript is [no-pdb-round8-2026-11-22.log](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/no-pdb-round8-2026-11-22.log>).

### Round Eight Execution Timeline

- The task began at `2026-11-22T22:19:26Z`. [`scripts/show_project_paths.bat`](../scripts/show_project_paths.bat) resolved backend `C:\RE\re` and frontend `C:\RE\re-vscode`. The frontend checkout was clean. Existing backend/source modifications and the already-modified historical report were preserved. Initial C: free space was approximately **15.04 GiB**; F: had approximately **0.04 GiB**, so all builds and outputs remained on C:.
- Invoked the exact command `pnpm run dev:extension:test_analyzers_integration_no_pdb` once from `C:\RE\re-vscode`. The launcher returned `Unknown: ChildProcess.kill` without a shell exit status or duration. Independent runtime discovery found live main-checkout instance `op_5a06cb0258777eaf77eb66cd7ed15317`, PID **49424**, executable `C:\RE\re\build\recode-backend.exe`; the requested former PID 49896 was absent. The frontend backend output log confirmed project `migration-project-664758088251100` opened at `C:\RE\projects\test_analyzers_integration_no_pdb` using the no-PDB GZF source. A recursive project search found zero `.pdb` files. The other worktree backend was not operated on.
- Because the launcher result was ambiguous, checked the backend startup telemetry before using runtime RPC: Loki's `Structured logging configuration initialized` record for this backend reported `recode_telemetry_global_level_source=dotenv`, `recode_telemetry_component_levels_source=dotenv`, global minimum `TRACE`, and TRACE overrides for `decompiler`, `project`, `rpc`, `worker_pool`, and other backend components. This satisfied the RPC diagnostic prerequisite; no telemetry diagnosis was otherwise needed.
- `project/status` confirmed the intended project open and analysis-ready. A nested-JSON `workspace/load` call initially failed at the RPC wrapper's argument parser with `Usage` before dispatch. The corrected base64 `workspace/load` returned all **395** catalog functions. A first attempt to send all 395 IDs in one Windows command line failed with `The command line is too long` before enqueue dispatch. It was retried as five bounded requests; together they accepted **343/343 internal functions**, skipped **52 external functions**, and reported zero unknown IDs.
- After the forced-decompilation requests, `taskQueue/status` showed zero active workers, pending, running, retry-wait, or failed tasks. Only then were eight `taskQueue/enqueueSourceFilePage(limit=100)` requests submitted. They admitted **717/717** paths at project revision **4649**. The first post-refresh status showed active source-generation work (12 workers, 448 running tasks, 3 retry-wait), so compilation was deferred. After one fixed **90-second** wait, the queue was idle with zero active workers, pending, running, retry-wait, or failed tasks.
- The generated manifest remained `mode: all`, `includeAllHeaders: true`, with no path rules. From the generated project root, `cmd.exe /d /c recode\build\build_materialized_sources.bat` ran once with its complete output redirected to the round-eight transcript. It started at `2026-11-22T22:35:19.2669466Z`, ended at `2026-11-22T22:35:32.3078887Z`, took **13.041 seconds**, selected all **717** paths, and exited **1**. The log is **66,207 bytes**. C: had **16,101,023,744 bytes** free immediately before compilation and **16,100,302,848 bytes** afterward, a decrease of **720,896 bytes**.

Runtime operation and trace IDs for the profile and verification calls:

| RPC work | Operation ID | Trace ID |
| --- | --- | --- |
| Profile `workspace/load` | `op_34009dc9-fcca-47ca-a8c0-bdd65958b0e9` | `c64e2223619840bf8d17f34a0a0f834e` |
| Profile `project/status` | `op_34d5fce1-44e9-494c-9ec6-1c9b9dc1d649` | `72cd35664172f6ae9a219e16b0ce8cf8` |
| Profile `workspace/initialize` | `op_f74ddb21-ba73-45b0-9c30-36f68167bd76` | `8847c1eab6fd72c72b90b27719e3c390` |
| Verification `project/status` | `op_628b284bcae842a59b4a567482b36ea1` | `98f495cbeb2d155ee6f0549e3c379e48` |
| Profile/verification queue status | `op_fbb25b36f9754daa934f37f53bf20187` | `50854d00ed866afbfb412614d76c510b` |
| Initial full-catalog read during oversized enqueue attempt | `op_7ab23fa834594f44ae1e1c9cefb021a8` | `1c33c13c294a14c90ae50de1309175c3` |
| Full 395-function `workspace/load` | `op_da29103216dc4101911018e2e0a2caba` | `ca8807ad6fff8454fa53dab9ca3f13d3` |
| Force-decompile batch 1 (80 IDs; 28 internal, 52 external) | `op_6a87c56f7fda4b4086814ff2d19b0968` | `39e74d03fdc4abfb8d068b40e6919d15` |
| Force-decompile batch 2 (80 IDs) | `op_6e7475eccb234ffbbb624f245bd54693` | `b9cb58e4493697d634119a0d5c24a8b4` |
| Force-decompile batch 3 (80 IDs) | `op_b2d73ead4ade48368c6255c31049893e` | `b3d0b4804f332198d29642881672a077` |
| Force-decompile batch 4 (80 IDs) | `op_34f086a712ab43caa19b8c235aca0da7` | `0b16dad7fa5fbe65ddb99ecdd0503cc2` |
| Force-decompile batch 5 (75 IDs) | `op_242b29c4d5f64f4db5b100a84e0d06d8` | `8c14250ef7ae5f8dc69e5331d76363c8` |
| Idle check before source refresh | `op_a8e52992c9f24035bf06201d33750a0a` | `50826812ed5f4aa013778c0f2b9d0cdd` |
| Source refresh page 1 (100 paths) | `op_7f71a69032e64ed0b8f691f6f866367b` | `a688197ac771102c033b22719f6f855a` |
| Source refresh page 2 (100 paths) | `op_2957fb98dc5349abb9fb3e4b65ea410b` | `68960d1922a7753010b6c7e45045e100` |
| Source refresh page 3 (100 paths) | `op_66254160467f413d871ef223793680eb` | `78b8e2dc88f505b48ed1eff4b6318817` |
| Source refresh page 4 (100 paths) | `op_c995d900b8044609bbf3c6d67c08af43` | `1d72a5ff4a11274ad9a47f3c25621e37` |
| Source refresh page 5 (100 paths) | `op_919864cb7e834369beca270cf1c5bd3b` | `b104ed0186ad5ae8cb7f29907e91982a` |
| Source refresh page 6 (100 paths) | `op_f3de5e9afbb24dbbbccc075191d18016` | `77a5d9f94aa08a5434eb83a3bd39d7b4` |
| Source refresh page 7 (100 paths) | `op_2bea60cb35b64dbdba70d1873ad85f1e` | `a1155175d4fe719a73fa48d80f632f5b` |
| Source refresh page 8 (17 paths) | `op_67b4137db30241888f6dc9aaf792803f` | `91796c693a617ad1a633595878717c16` |
| Final idle queue status | `op_09c9ebc3cf844358b624fa90f698359e` | `0fa0898499d4c6d57cf187bc4871a388` |

### Round Eight Implementation Details

This round was verification and report maintenance only. No backend/frontend implementation, test, or manifest source files were edited. Existing source changes were left intact; regenerated artifacts and the compiler log were written only under `C:\RE\projects\test_analyzers_integration_no_pdb\recode`. The generated manifest matched [`materialized_sources.json.in`](../sdk/patch/materialized_sources.json.in), selecting all source and header files.

| Compiler code | Category | Round four | Round five | Round six | Round seven | Round eight | Delta vs. round seven |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| C2059 | Syntax error | 0 | 0 | 0 | 2 | 0 | -2 |
| C2061 | Syntax error | 0 | 0 | 0 | 1 | 0 | -1 |
| C2065 | Undeclared identifier | 3 | 3 | 3 | 3 | 3 | 0 |
| C2440 | Invalid conversion or cast | 40 | 12 | 38 | 32 | 30 | -2 |
| C2660 | Function argument-count mismatch | 29 | 4 | 5 | 5 | 5 | 0 |
| C2664 | Invalid function argument conversion | 8 | 2 | 7 | 3 | 4 | +1 |
| C3861 | Identifier not found | 0 | 464 | 0 | 0 | 0 | 0 |
| **Total errors** | | **80** | **485** | **53** | **46** | **42** | **-4** |
| Warning diagnostic lines | | 180 | 159 | 180 | 182 | 182 | 0 |
| Affected function `.cpp` units | | 49 | 180 | 38 | 31 | 29 | -2 |
| Header errors | | 0 | 0 | 0 | 0 | 0 | 0 |

Diagnostic identity comparison uses `(compiler code, relative generated source path, full compiler message)` and ignores line shifts. Against round seven, **31 groups / 41 instances** remain with all 41 at the same locations; **three groups / five instances** disappeared; and **one group / one instance** is new. The five removed instances are the two `C2059` syntax diagnostics at `functions/FUN_140003E08/FUN_140003E08.cpp(40,38)` and `(113,36)`, the `C2061` at `functions/FUN_14000396C/FUN_14000396C.cpp(27,86)`, and two `C2440` pointer-result assignments at `functions/FUN_140009708/FUN_140009708.cpp(33,31)` and `(37,33)`. The new diagnostic is a `C2664` at `functions/FUN_140001630/FUN_140001630.cpp(14,3)`, converting argument 1 from `int4 *` to `undefined1 *`. Thus the three syntax diagnostics and two pointer-assignment diagnostics are absent in the fresh output, while one argument-conversion error has reappeared.

Against round six, **32 groups / 42 instances** remain at the same locations, **nine groups / 11 instances** disappeared, and no new error identity appeared. The removed round-six instances are two `C2664` calls in `FUN_140003E08.cpp`, one `C2664` in `FUN_14000396C.cpp`, and eight `C2440` errors: one each in `FUN_1400063F4.cpp`, `FUN_140006420.cpp`, `FUN_140006484.cpp`, `FUN_140006550.cpp`, and `FUN_140006690.cpp`, plus two in `FUN_140009708.cpp`. Against round four, **32 groups / 42 instances** remain, **33 groups / 38 instances** disappeared, and no new error identity appeared. Against round five, **13 groups / 15 instances** remain, **344 groups / 470 instances** disappeared, and **19 groups / 27 instances** are new. All round-five `C3861` placeholder-name diagnostics remain absent.

Every round-eight error location follows. Paths are relative to the generated `recode/` directory; each function basename is under `functions/<basename-without-.cpp>/`.

| Code | Exact generated source locations (line:column) |
| --- | --- |
| C2065 (3) | `functions/FUN_140001500/FUN_140001500.cpp(24,3)`; `functions/FUN_140001550/FUN_140001550.cpp(27,3)`; `functions/FUN_1400015D0/FUN_1400015D0.cpp(10,3)`. |
| C2440 (30) | `FUN_140002B38.cpp(25,36)`; `FUN_140002E68.cpp(48,16)`; `FUN_140003C30.cpp(27,24)`; `FUN_140003CB0.cpp(30,26)`; `FUN_140004384.cpp(197,29)`; `FUN_1400046AC.cpp(26,14)`; `FUN_140004D44.cpp(55,24),(98,26)`; `FUN_140004FD0.cpp(17,26)`; `FUN_140005004.cpp(17,26)`; `FUN_1400052B0.cpp(18,26)`; `FUN_140005500.cpp(54,24),(95,26),(102,26),(142,32),(154,36),(161,34),(187,30)`; `FUN_140007104.cpp(32,14),(36,35),(39,59)`; `FUN_14000828C.cpp(49,12)`; `FUN_140008AD0.cpp(12,12)`; `FUN_140008B20.cpp(12,12)`; `FUN_140008B80.cpp(12,12)`; `FUN_140009170.cpp(31,30),(47,35),(53,30)`; `FUN_14000A1BC.cpp(222,26)`; `FUN_14000A874.cpp(65,26)`. |
| C2660 (5) | `functions/FUN_14000327C/FUN_14000327C.cpp(9,3)`; `functions/FUN_14000418C/FUN_14000418C.cpp(105,11),(108,11)`; `functions/FUN_1400076EC/FUN_1400076EC.cpp(217,11)`; `functions/FUN_140009828/FUN_140009828.cpp(25,3)`. |
| C2664 (4) | `functions/FUN_140001630/FUN_140001630.cpp(14,3)`; `functions/FUN_1400059D0/FUN_1400059D0.cpp(23,15)`; `functions/FUN_140007558/FUN_140007558.cpp(35,5)`; `functions/FUN_140009828/FUN_140009828.cpp(34,3)`. |

### Round Eight Problems and Resolutions

- The exact integrated profile returned `Unknown: ChildProcess.kill` without a shell status or duration. Independent discovery, the extension's backend output log, the ready project RPC, current main-checkout executable, complete forced-decompilation requests, source refresh, and compilation confirmed the intended no-PDB workflow. PID 49896 was absent; PID 49424 was the live main-checkout backend. The `materialized-global-init-plan` backend was not stopped, queried, or changed.
- The first nested-JSON RPC invocation was rejected by the command wrapper's argument parsing before dispatch. The next 395-ID enqueue exceeded the Windows command-line length before dispatch. Both attempts were retried safely: the workspace catalog was read successfully, and function IDs were submitted in five bounded batches. These command failures did not alter project state.
- A first local diagnostic-comparison command failed because the escaped regular expression was invalid in PowerShell/.NET; no project or repository files were affected. The corrected comparison parsed round-eight and historical compiler transcripts and produced the exact identity, category, and location deltas recorded above.
- A separate comparison-script revision used an invalid inline PowerShell `if` expression and emitted errors; those partial counts were discarded. An explicit-branch calculation completed the four prior-round comparisons recorded above.
- The first queue status after source-page submission showed live work and retry-wait tasks, so compilation did not begin. One fixed 90-second wait was followed by a queue status confirming idle and zero failed tasks; no telemetry investigation was needed.
- A best-effort `taskQueue/status` call after compilation failed before RPC dispatch because the backend instance was no longer discoverable. The pre-compilation idle result remains the validated queue barrier; the profile was not relaunched, preserving the exact-once command requirement.

### Round Eight Validation

- `scripts\show_project_paths.bat` — passed; resolved `C:\RE\re` and `C:\RE\re-vscode`.
- `pnpm run dev:extension:test_analyzers_integration_no_pdb` — invoked exactly once from the resolved frontend checkout; runner returned `Unknown: ChildProcess.kill`. Backend discovery and project verification confirmed the live target instance and project.
- `project/status` — intended project `migration-project-664758088251100` open and analysis-ready; operation `op_628b284bcae842a59b4a567482b36ea1`, trace `98f495cbeb2d155ee6f0549e3c379e48`.
- `workspace/load` — complete **395**-function catalog; five force-native batches accepted **343** internal IDs, skipped **52** external IDs, and returned zero unknown IDs. The five operation/trace pairs are recorded in the execution timeline table.
- `taskQueue/status` immediately before final source refresh — idle with zero active workers, pending, running, retry-wait, and failed tasks; operation `op_a8e52992c9f24035bf06201d33750a0a`, trace `50826812ed5f4aa013778c0f2b9d0cdd`.
- Eight `taskQueue/enqueueSourceFilePage(limit=100)` calls — accepted all **717** generated paths at revision **4649**. The follow-up queue was allowed to finish; final status had zero active workers, pending, running, retry-wait, and failed tasks; operation `op_09c9ebc3cf844358b624fa90f698359e`, trace `0fa0898499d4c6d57cf187bc4871a388`.
- `cmd.exe /d /c recode\build\build_materialized_sources.bat` from `C:\RE\projects\test_analyzers_integration_no_pdb` — selected all 717 manifest files and exited 1 with **42 errors**, zero header errors, and **182 warning diagnostic lines**. Compile duration was **13.041 seconds**. Full output: [no-pdb-round8-2026-11-22.log](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/no-pdb-round8-2026-11-22.log>).
- Post-compile `runtime\rpc\rpc-agent.bat call op_5a06cb0258777eaf77eb66cd7ed15317 taskQueue/status "{}"` — failed before dispatch with `Backend instance ... was not found`; no RPC operation or trace ID was created. The final idle check before compilation is recorded above.
- Recursive `*.pdb` search — zero files found under the generated no-PDB project. C: had approximately **15.04 GiB** free at the initial check, **16,101,023,744 bytes** immediately before compilation, and **16,100,302,848 bytes** after compilation. No cleanup or user-data deletion was performed.
- No unit suite or full repository build was run; this verification targeted the exact integrated profile and complete 717-file generated-source compile. No source changes were made.

### Round Eight Performance and Process Reflection

Elapsed wall time from the supplied task start (`2026-11-22T22:19:26Z`) through final repository validation (`22:48:01Z`) was approximately **28 minutes 35 seconds**. The exact profile runner exposed no duration or exit status; the main backend executable timestamp was `22:21:48Z`, about **2 minutes 22 seconds** after task start, which is only a build-timestamp estimate of setup time. The requested native/source queue wait was one **90-second** fixed wait. The manifest compile ran once for **13.041 seconds**. Runtime RPC and report-edit durations were not individually instrumented; remaining time was spent on independent launch verification, five bounded decompilation requests, eight source refresh pages, diagnostic comparison, and report preparation. The integrated profile command ran once, the full 717-file compiler ran once, and no broader test/build was repeated. Validation failures were the ambiguous launcher return, one wrapper JSON-argument rejection, one oversized command-line attempt, two corrected local comparison-script errors, and the unavailable post-compile status RPC; durations for the failures were not exposed. Each retry occurred before dispatch or was read-only, and neither the integrated profile nor compiler was rerun. There were no agent/worktree operations, merges, or rebases by this task; unrelated user changes were left untouched. Initial round setup is faster when nested JSON and large identifier sets are base64-encoded and chunked before calling the Windows RPC wrapper.

### Round Eight Final Outcome

The requested integrated profile was invoked exactly once. The live main-checkout no-PDB project was independently verified after the runner's `Unknown: ChildProcess.kill` result. All **343/343** internal functions were force-queued and all **717/717** generated paths were refreshed; the native batch was idle before final source refresh, and all source work was idle before compilation. The complete 717-file compile failed with **42 errors in 29 function translation units**, zero header errors, and **182 warning lines**. Five round-seven errors disappeared (three syntax diagnostics and two pointer-result assignments), while one `C2664` reappeared. The full locations, round comparisons, exact runtime IDs, disk measurements, and complete log are recorded above. Round history remains intact and no implementation/source changes were made.

## Latest Findings: Round Seven

Round seven emitted **46 errors in 31 function translation units**, **zero header errors**, and **182 warning diagnostic lines**. The generated manifest selected all **717** files, but the compiler exited 1. This is **7 fewer errors than round six**, **34 fewer than round four**, and **439 fewer than round five**. Against round six, 43 error instances retain the same `(compiler code, relative source path, full compiler message)` identity and exact location; 10 prior instances disappeared and three new syntax diagnostics appeared. The new diagnostics are two C2059 errors in `FUN_140003E08.cpp` and one C2061 in `FUN_14000396C.cpp`. [Full round-seven compiler log](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/no-pdb-round7-2026-11-22.log>).

## Round Seven Execution Timeline

- The verification began at `2026-11-22T21:43:40Z`. [`scripts/show_project_paths.bat`](../scripts/show_project_paths.bat) resolved backend `C:\RE\re` and frontend `C:\RE\re-vscode`. Initial C: free space was **16,679,923,712 bytes (15.53 GiB)**. The user-reported round-six PID 53628 was already stopped.
- Invoked the exact command `pnpm run dev:extension:test_analyzers_integration_no_pdb` once from `C:\RE\re-vscode`. The runner returned `Unknown: ChildProcess.kill` without shell exit status or duration. Independent discovery found the expected main-checkout backend instance `op_5ab044b51361205e0753c456892b3701`, PID **49896**, executable `C:\RE\re\build\recode-backend.exe`; a separate live backend in `C:\RE\wt\materialized-global-init-plan\re` (PID 41060) was not used or changed. The main executable was **19,554,304 bytes**, filesystem timestamp `2026-11-22T21:45:47Z`, and reported backend build timestamp `2026-11-22T21:44:12Z`. `project/status` confirmed project `migration-project-664758088251100` open and analysis-ready at `C:\RE\projects\test_analyzers_integration_no_pdb`. The main process's executable timestamp is newer than `decompiler_service.cppm` (`21:36:31Z`), `materialization_service.cppm` (`21:26:44Z`), and `source_text_rewriter.cppm` (`21:33:11Z`). A recursive project search found zero `.pdb` files.
- `workspace/load` returned all **395** catalog functions. Five bounded `taskQueue/enqueueFunctions(forceNativeDecompilation=true)` requests for 80, 80, 80, 80, and 23 IDs accepted **343/343 internal functions**, skipped no external IDs because only internal IDs were submitted, and reported zero unknown IDs. Eight `taskQueue/enqueueSourceFilePage(limit=100)` requests admitted **717/717** generated paths at project revision **4649**. After one fixed 90-second wait, `taskQueue/status` reported zero active workers, pending, running, retry-wait, or failed tasks; decompilation readiness was true and pending functions was zero.
- The generated [`materialized_sources.json`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/materialized_sources.json>) matched the preserved template: `mode: all`, `includeAllHeaders: true`, and no path rules. From the generated project root, `cmd.exe /d /c recode\build\build_materialized_sources.bat` ran once at `2026-11-22T22:02:20.9444344Z`, ended at `2026-11-22T22:02:32.7223863Z`, took **11.778 seconds**, selected all **717** paths, and exited **1**. The complete transcript is [`no-pdb-round7-2026-11-22.log`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/no-pdb-round7-2026-11-22.log>) (134,454 bytes; timestamp `2026-11-22T22:02:32.2387823Z`). C: had **16,089,309,184 bytes** free before compile and **16,087,941,120 bytes** afterward, a decrease of **1,368,064 bytes**. No cleanup or user-data deletion was performed.

The following real operation and trace IDs came from backend RPC responses. All source refresh pages were at revision 4649.

| RPC work | Operation ID | Trace ID |
| --- | --- | --- |
| `project/status` | `op_5c6f9a522d15437ab5ff43773a8cecbd` | `0e40069e5cce4221c66dec756bc39c2f` |
| `workspace/load` | `op_d61c0928bcb84e669fb509d31006bdc0` | `32f0fcfe519a91eb289bddd0ba3134ae` |
| Force-decompile batch 1 (80) | `op_a50fa0433e12425d96be24b93b2aceba` | `c1ad6f144d1112b69180fab99f1a0aaf` |
| Force-decompile batch 2 (80) | `op_f6158a80c4504ca69ab1dcb46fdf01be` | `13816613b5087dc126da56f7e400a618` |
| Force-decompile batch 3 (80) | `op_e7fb0723ae0445bd9174b38240b376de` | `53a37ab9c41043c63c213dbaac80734a` |
| Force-decompile batch 4 (80) | `op_7aae2099a76b4b55b4eb940f523078c9` | `388d763525387c68763ec228c18008ec` |
| Force-decompile batch 5 (23) | `op_67be27ae4188402e93c90b4ed6ce1756` | `a5e0028cda7b4eab4058cb3877afdae1` |
| Source refresh page 1 (100) | `op_2f564b650ae34b0e97389c4047896d77` | `9d6ea218b95cddafed7d95cef081c206` |
| Source refresh page 2 (100) | `op_3bca2ab0f92c4945aa16e005c538e998` | `1ae32e2a24ddce0e970c0dbfe7c0d427` |
| Source refresh page 3 (100) | `op_2d5ab1ef65b945e691a1aeb649321ac0` | `f1770a79dcc73ef2c7da5dea2e3c03ce` |
| Source refresh page 4 (100) | `op_12845f616c8d4c6d8e4065b1fb00efed` | `1b37031e383561a980f2b7bd98df3dfd` |
| Source refresh page 5 (100) | `op_96635b4157e7498eb8c0f767fb1152af` | `2279e246984c7be62b45d585dfca6cab` |
| Source refresh page 6 (100) | `op_cd74bbbac1e64d23bda7c9e1c3d485f1` | `3f6fcf2ed04673171509aeb9feb7c4b5` |
| Source refresh page 7 (100) | `op_e3f9c918d852483aa19922d8db95bfdd` | `1dfcfffeca3d690f23271307ac447049` |
| Source refresh page 8 (17) | `op_13e4c12c6e754281a3639dacd56a58bd` | `5750d5bca83620c1966e9e6ac375fd2b` |
| Final idle `taskQueue/status` | `op_05efa10124cc4a7e983dcb45166886fb` | `5b8a32dedcd839b6a4992a9d55214bb0` |

## Round Seven Implementation Details

This was verification and report maintenance only. No source, implementation, test, or project-manifest files were edited in the repository. The profile rebuilt/launched the backend; requested RPC work regenerated artifacts under `C:\RE\projects\test_analyzers_integration_no_pdb\recode`; the generated compiler log was added beside earlier round logs. Existing staged and unstaged source changes were left untouched.

Round-seven compiler diagnostics by code and category:

| Compiler code | Category | Round four | Round five | Round six | Round seven | Delta vs. round six |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| C2059 | Syntax error | 0 | 0 | 0 | 2 | +2 |
| C2061 | Syntax error | 0 | 0 | 0 | 1 | +1 |
| C2065 | Undeclared identifier | 3 | 3 | 3 | 3 | 0 |
| C2440 | Invalid conversion or cast | 40 | 12 | 38 | 32 | -6 |
| C2660 | Function argument-count mismatch | 29 | 4 | 5 | 5 | 0 |
| C2664 | Invalid function argument conversion | 8 | 2 | 7 | 3 | -4 |
| C3861 | Identifier not found | 0 | 464 | 0 | 0 | 0 |
| **Total errors** | | **80** | **485** | **53** | **46** | **-7** |
| Warning diagnostic lines | | 180 | 159 | 180 | 182 | +2 |
| Affected function `.cpp` units | | 49 | 180 | 38 | 31 | -7 |
| Header errors | | 0 | 0 | 0 | 0 | 0 |

Diagnostic identity comparison uses `(compiler code, relative generated source path, full compiler message)` and ignores line shifts when matching identities. Location equality is separately counted. Against round four, **32 groups / 43 instances** are retained (33 exact locations, ten moved), **33 groups / 37 instances** disappeared, and **two groups / three instances** are new. Against round five, **14 groups / 17 instances** are retained (15 exact locations, two moved), **343 groups / 468 instances** disappeared, and **20 groups / 29 instances** are new. All 464 round-five C3861 `_unnamed_symbol_*` diagnostics remain absent. Against round six, **32 groups / 43 instances** are retained at the same exact locations, **nine groups / ten instances** disappeared, and **two groups / three instances** are new. The removed round-six diagnostics are six C2440s (`FUN_140006484.cpp(26,24)`, `FUN_14000868C.cpp(21,24)`, `FUN_140006690.cpp(39,51)`, `FUN_140006550.cpp(25,24)`, `FUN_1400063F4.cpp(14,24)`, and `FUN_140006420.cpp(22,24)`) plus four C2664s (`FUN_140001630.cpp(14,3)`, `FUN_14000396C.cpp(27,15)`, and two `FUN_140003E08.cpp` calls at `(40,7)` and `(113,5)`). The new groups are the two C2059s and one C2061 listed below. No C2446 or C3861 diagnostic appeared.

Every round-seven error location follows. All paths are relative to the generated `recode/` directory; the linked transcript contains the complete MSVC messages and project-qualified file paths.

| Code | Exact generated source locations (line:column) |
| --- | --- |
| C2059 (2) | `functions/FUN_140003E08/FUN_140003E08.cpp(40,38)`; `(113,36)`. |
| C2061 (1) | `functions/FUN_14000396C/FUN_14000396C.cpp(27,86)`. |
| C2065 (3) | `functions/FUN_140001500/FUN_140001500.cpp(24,3)`; `functions/FUN_140001550/FUN_140001550.cpp(27,3)`; `functions/FUN_1400015D0/FUN_1400015D0.cpp(10,3)`. |
| C2440 (32) | `FUN_140002B38.cpp(25,36)`; `FUN_140002E68.cpp(48,16)`; `FUN_140003C30.cpp(27,24)`; `FUN_140003CB0.cpp(30,26)`; `FUN_140004384.cpp(197,29)`; `FUN_1400046AC.cpp(26,14)`; `FUN_140004D44.cpp(55,24),(98,26)`; `FUN_140004FD0.cpp(17,26)`; `FUN_140005004.cpp(17,26)`; `FUN_1400052B0.cpp(18,26)`; `FUN_140005500.cpp(54,24),(95,26),(102,26),(142,32),(154,36),(161,34),(187,30)`; `FUN_140007104.cpp(32,14),(36,35),(39,59)`; `FUN_14000828C.cpp(49,12)`; `FUN_140008AD0.cpp(12,12)`; `FUN_140008B20.cpp(12,12)`; `FUN_140008B80.cpp(12,12)`; `FUN_140009170.cpp(31,30),(47,35),(53,30)`; `FUN_140009708.cpp(33,31),(37,33)`; `FUN_14000A1BC.cpp(222,26)`; `FUN_14000A874.cpp(65,26)`. Each basename is under its matching `functions/<basename-without-.cpp>/` directory. |
| C2660 (5) | `functions/FUN_14000327C/FUN_14000327C.cpp(9,3)`; `functions/FUN_14000418C/FUN_14000418C.cpp(105,11),(108,11)`; `functions/FUN_1400076EC/FUN_1400076EC.cpp(217,11)`; `functions/FUN_140009828/FUN_140009828.cpp(25,3)`. |
| C2664 (3) | `functions/FUN_1400059D0/FUN_1400059D0.cpp(23,15)`; `functions/FUN_140007558/FUN_140007558.cpp(35,5)`; `functions/FUN_140009828/FUN_140009828.cpp(34,3)`. |

## Round Seven Problems and Resolutions

- The exact profile runner returned `Unknown: ChildProcess.kill`, so no shell exit status or profile duration was available. Discovery, project readiness, current binary/build metadata, forced decompilation, source refresh, and compilation independently verified the requested workflow; the runner message was not treated as proof that launch failed.
- An initial `workspace/load` attempt used command-line JSON quoting rejected by `rpc-agent.bat`; it returned usage without dispatch. The request was retried through `call-base64`. The first inline batch-analysis attempt also stopped at a PowerShell parser error before dispatch; the corrected bounded request completed all five batches. Neither failure modified project state.
- The first post-regeneration queue status showed 499 running tasks, one pending, and one retry-wait. After a single fixed 90-second wait, the queue was idle with zero failures. The compile then completed within the expected short run and required no retry.
- No failed backend RPC required telemetry diagnosis. Grafana/Tempo were not used, per the verification scope.

## Round Seven Validation

- `scripts\show_project_paths.bat` — passed; resolved `C:\RE\re` and `C:\RE\re-vscode`.
- `pnpm run dev:extension:test_analyzers_integration_no_pdb` — invoked exactly once from the resolved frontend checkout; runner returned `Unknown: ChildProcess.kill`. Independent backend/project verification passed as recorded above.
- `project/status` — intended project open and analysis-ready; operation `op_5c6f9a522d15437ab5ff43773a8cecbd`, trace `0e40069e5cce4221c66dec756bc39c2f`.
- `workspace/load` — complete **395**-function catalog; backend build timestamp `2026-11-22T21:44:12Z`; operation `op_d61c0928bcb84e669fb509d31006bdc0`, trace `32f0fcfe519a91eb289bddd0ba3134ae`.
- Five `taskQueue/enqueueFunctions(forceNativeDecompilation=true)` batches — accepted all **343 internal functions**, zero unknown IDs. Eight `taskQueue/enqueueSourceFilePage(limit=100)` pages — admitted **717/717** generated paths at revision **4649**. Final `taskQueue/status` had `activeWorkers=0`, `pending=0`, `running=0`, `retryWait=0`, and `failed=0`; operation `op_05efa10124cc4a7e983dcb45166886fb`, trace `5b8a32dedcd839b6a4992a9d55214bb0`.
- `cmd.exe /d /c recode\build\build_materialized_sources.bat` from `C:\RE\projects\test_analyzers_integration_no_pdb` — selected all **717** manifest paths, exited 1 with **46 errors**, zero header errors, and **182 warning diagnostic lines**. Compile time was **11.778 seconds**. Full output: [`no-pdb-round7-2026-11-22.log`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/no-pdb-round7-2026-11-22.log>).
- Recursive `*.pdb` search — zero files found in the generated test project. C: free space measured **16,679,923,712 bytes** at task start, **16,112,189,440 bytes** after profile launch, **16,089,309,184 bytes** before compilation, **16,087,941,120 bytes** after compilation, and **16,223,920,128 bytes** at final validation (`2026-11-22T22:05:39Z`). No cleanup or user-data deletion occurred.
- No unit suite or full repository build was run; the requested integrated profile and complete manifest-selected generated-source compile were the verification targets. No source edits were made.

## Round Seven Performance and Process Reflection

From the supplied `2026-11-22T21:43:40Z` start through final report validation at `22:05:39Z`, total wall time was **21 minutes 59 seconds**. The exact profile runner exposed no elapsed time or exit status. The source-refresh wait was **90 seconds**; the manifest compile ran once for **11.778 seconds**. Per-RPC durations were not exposed. By subtraction, investigation, queue requests, output analysis, and report work occupied about **20 minutes** combined; within that remainder, report editing and final review were approximately **3 minutes** and investigation/verification approximately **17 minutes** (estimates, not instrumented timings). The exact integrated profile command ran once; `scripts\show_project_paths.bat` and the full 717-file manifest compile each ran once; diagnostic comparison ran twice to verify aggregate deltas and changed identities; `git diff --check` ran twice during report review. Two preliminary command attempts failed before backend dispatch (malformed RPC quoting and a PowerShell interpolation parse error); each was corrected without retrying the integrated profile or compile. Disk remained above 15 GiB free after compilation and no cleanup was needed. No extra worktree, agent, merge, or source conflict occurred; existing user/source modifications were preserved. No full-project build or test suite was run because this task specifically required the integrated profile plus the generated 717-file compile.

## Round Seven Final Outcome

The exact requested profile was invoked, all **343/343** internal functions were force-decompiled, all **717/717** generated paths were refreshed, and all 717 manifest-selected files were compiled. Compilation failed with **46 errors in 31 function translation units**, zero header errors, and 182 warning lines. This round removed ten round-six diagnostic instances and added three syntax-error instances; exact locations, categorized totals, prior-round identity comparisons, actual runtime operation/trace IDs, disk measurements, and the full compiler log are recorded above. Previous round-six and earlier report history remains below. No implementation/source changes or speculative fixes were made.

## Round Six: Historical Verification

### Latest Findings

**53 errors / 38 function translation units / 180 warnings** remain; all 464 round-five placeholder-name C3861 errors are absent. The manifest selected all 717 files, but compilation exited 1. This is **27 fewer errors than round four** and **432 fewer than round five**. Exact location and identity deltas follow. [Full round-six compiler log](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/no-pdb-round6-2026-11-22.log>).

### Execution Timeline

- The round-six verification began at `2026-11-22T20:56:16Z`. `scripts\show_project_paths.bat` resolved backend `C:\RE\re` and frontend `C:\RE\re-vscode`. Before the profile, C: had **7,844,171,776 bytes** free (about 7.30 GiB). `rpc-agent.bat discover` found no live instance; PID 41816 was not running, so no process was terminated.
- Invoked the exact command `pnpm run dev:extension:test_analyzers_integration_no_pdb` once from `C:\RE\re-vscode`. As in round five, the command runner returned `Unknown: ChildProcess.kill` without a shell exit code or duration. Independent discovery found live backend instance `op_e083ab6d685d8030ad1f04da40427caa`, PID 53628, worktree `C:\RE\re`; its executable was 19,550,208 bytes with timestamp `2026-11-22T21:01:07.5247083Z`, newer than the observed frozen `decompiler_service.cppm` (`20:50:02Z`), `materialization_service.cppm` (`19:29:27Z`), and `source_text_rewriter.cppm` (`18:47:03Z`). `project/status` confirmed project `migration-project-664758088251100` open and analysis-ready at `C:\RE\projects\test_analyzers_integration_no_pdb`. Recursive search found zero `.pdb` files.
- `workspace/load` returned the complete 395-function catalog. Forced native decompilation used five bounded `taskQueue/enqueueFunctions(forceNativeDecompilation=true)` requests of 80, 80, 80, 80, and 75 IDs. The backend accepted **343 internal functions**, skipped **52 external functions**, and reported zero unknown IDs. Eight `taskQueue/enqueueSourceFilePage(limit=100)` requests admitted **717/717** paths at project revision **4649**. After one 90-second wait, `taskQueue/status` reported zero active workers and zero pending, running, retry-wait, or failed tasks; decompilation readiness was true and pending functions was zero.
- The preserved manifest selected `mode: all`, all headers, and no path rules. From the generated project root, `cmd.exe /d /c recode\build\build_materialized_sources.bat` ran once at `2026-11-22T21:11:03.6174067Z`, ended at `2026-11-22T21:11:16.3859810Z`, took **12.769 seconds**, selected all **717** paths, and exited **1**. The full transcript is [`no-pdb-round6-2026-11-22.log`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/no-pdb-round6-2026-11-22.log>) (138,324 bytes; timestamp `2026-11-22T21:11:15.8846246Z`). C: had **7,803,129,856 bytes** free before compilation and **7,490,850,816 bytes** after it; no cleanup or user-data deletion was performed.

### Implementation Details

This round changed no implementation, test, or generated source files in the source checkout. The profile rebuilt/launched the backend, the requested RPCs refreshed generated project artifacts under `C:\RE\projects\test_analyzers_integration_no_pdb\recode`, and the round-six compiler transcript was added beside the older round logs. Pre-existing staged and unstaged source changes were left untouched.

Round six emitted **53 errors in 38 function `.cpp` translation units**, zero header errors, and **180 warning diagnostic lines**. It has 41 exact `(compiler code, relative source path, full message)` error groups. Counts and deltas:

| Compiler code | Round four | Round five | Round six | Delta vs. round four | Delta vs. round five |
| --- | ---: | ---: | ---: | ---: | ---: |
| C2065 | 3 | 3 | 3 | 0 | 0 |
| C2440 | 40 | 12 | 38 | -2 | +26 |
| C2446 | 0 | 0 | 0 | 0 | 0 |
| C2660 | 29 | 4 | 5 | -24 | +1 |
| C2664 | 8 | 2 | 7 | -1 | +5 |
| C3861 | 0 | 464 | 0 | 0 | -464 |
| **Total errors** | **80** | **485** | **53** | **-27** | **-432** |
| Warning diagnostic lines | 180 | 159 | 180 | 0 | +21 |
| Affected function `.cpp` units | 49 | 180 | 38 | -11 | -142 |
| Header errors | 0 | 0 | 0 | 0 | 0 |

Exact identity comparison uses `(compiler code, relative source path, full compiler message)` and ignores line shifts. Against round four, **41 groups / 53 error instances** are retained, **24 groups / 27 instances** disappeared (two C2440, 24 C2660, and one C2664), and no new error identity appeared. Of the retained instances, 43 stayed at the same source location and ten moved. Against round five, **16 groups / 19 instances** are retained (17 exact locations and two moved); **341 groups / 466 instances** disappeared, comprising all 464 C3861 placeholder-name errors and two `_CallSettingFrame` C2660 errors; **25 new groups / 34 instances** appeared (26 C2440, three C2660, and five C2664). The two same-identity line shifts from round five are `FUN_140004384.cpp:194:29` to `:197:29` and `FUN_14000828C.cpp:51:12` to `:49:12`. No C3861 `_unnamed_symbol_*` error remains in round six.

Every round-six error location follows. The complete compiler message for each entry is in the linked log.

| Code | Complete generated source locations (line:column) |
| --- | --- |
| C2065 (3) | `functions/FUN_140001500/FUN_140001500.cpp(24,3)`; `functions/FUN_140001550/FUN_140001550.cpp(27,3)`; `functions/FUN_1400015D0/FUN_1400015D0.cpp(10,3)`. |
| C2440 (38) | `FUN_140002B38.cpp(25,36)`; `FUN_140002E68.cpp(48,16)`; `FUN_140003C30.cpp(27,24)`; `FUN_140003CB0.cpp(30,26)`; `FUN_140004384.cpp(197,29)`; `FUN_1400046AC.cpp(26,14)`; `FUN_140004D44.cpp(55,24),(98,26)`; `FUN_140004FD0.cpp(17,26)`; `FUN_140005004.cpp(17,26)`; `FUN_1400052B0.cpp(18,26)`; `FUN_140005500.cpp(54,24),(95,26),(102,26),(142,32),(154,36),(161,34),(187,30)`; `FUN_1400063F4.cpp(14,24)`; `FUN_140006420.cpp(22,24)`; `FUN_140006484.cpp(26,24)`; `FUN_140006550.cpp(25,24)`; `FUN_140006690.cpp(39,51)`; `FUN_140007104.cpp(32,14),(36,35),(39,59)`; `FUN_14000828C.cpp(49,12)`; `FUN_14000868C.cpp(21,24)`; `FUN_140008AD0.cpp(12,12)`; `FUN_140008B20.cpp(12,12)`; `FUN_140008B80.cpp(12,12)`; `FUN_140009170.cpp(31,30),(47,35),(53,30)`; `FUN_140009708.cpp(33,31),(37,33)`; `FUN_14000A1BC.cpp(222,26)`; `FUN_14000A874.cpp(65,26)`. Each basename is under its matching `functions/<basename-without-.cpp>/` directory. |
| C2660 (5) | `functions/FUN_14000327C/FUN_14000327C.cpp(9,3)`; `functions/FUN_14000418C/FUN_14000418C.cpp(105,11),(108,11)`; `functions/FUN_1400076EC/FUN_1400076EC.cpp(217,11)`; `functions/FUN_140009828/FUN_140009828.cpp(25,3)`. |
| C2664 (7) | `functions/FUN_140001630/FUN_140001630.cpp(14,3)`; `functions/FUN_14000396C/FUN_14000396C.cpp(27,15)`; `functions/FUN_140003E08/FUN_140003E08.cpp(40,7),(113,5)`; `functions/FUN_1400059D0/FUN_1400059D0.cpp(23,15)`; `functions/FUN_140007558/FUN_140007558.cpp(35,5)`; `functions/FUN_140009828/FUN_140009828.cpp(34,3)`. |

The 38 C2440 locations above are relative to the generated `recode/functions/` tree as well; the complete directory-qualified paths and exact diagnostics are preserved in the round-six transcript. Compiler messages remain symptoms only; this report does not infer a root cause or propose a fix.

### Problems and Resolutions

- The requested profile command returned `Unknown: ChildProcess.kill` without an exit status, so the command result remained ambiguous. A live RPC instance from the expected main-checkout executable, an open/ready intended project, fresh backend build timestamp, successful forced decompilation/source refresh, and manifest compilation independently verified the requested workflow. This is the same runner caveat documented in round five.
- A first attempt to send all 395 function IDs in one `call-base64` command exceeded the Windows command-line length before making an RPC request. It was retried as five bounded pages; all 343 internal functions were accepted with zero unknown IDs.
- The first diagnostic-comparison script used an invalid PowerShell `ForEach-Object path -Unique` form and emitted errors. The comparison was rerun with explicit path projection; the corrected result above reports exact groups, instances, and location shifts. These analysis-command failures did not alter the build or generated project data.
- The queue was still active at the first post-enqueue status check (50 running and three retry-wait tasks); after a fixed 90-second wait, a fresh status showed an idle queue and no failed work. No telemetry investigation was needed.

### Validation

- `scripts\show_project_paths.bat` — passed; resolved `C:\RE\re` and `C:\RE\re-vscode`.
- `pnpm run dev:extension:test_analyzers_integration_no_pdb` — invoked exactly once from `C:\RE\re-vscode`; command runner returned `Unknown: ChildProcess.kill`. Independent project/backend checks passed as described above.
- `project/status` — open and analysis-ready target project; operation `op_ad3d4ee3118044d39e480ddde9a7f773`, trace `7b9d01648c7583ec9f9b3418fe0241ca`.
- `workspace/load` and forced `taskQueue/enqueueFunctions` pages — complete 395-function catalog; 343 accepted internal functions, 52 external skips, zero unknown IDs. Final `taskQueue/status` had `activeWorkers=0`, `pending=0`, `running=0`, `retryWait=0`, and `failed=0`.
- Eight `taskQueue/enqueueSourceFilePage(limit=100)` pages — admitted all 717 paths at revision 4649; final queue status confirmed completion.
- `cmd.exe /d /c recode\build\build_materialized_sources.bat` from `C:\RE\projects\test_analyzers_integration_no_pdb` — selected all 717 manifest paths; exited 1 with 53 errors, zero header errors, and 180 warning diagnostic lines. Full output: [`no-pdb-round6-2026-11-22.log`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/no-pdb-round6-2026-11-22.log>).
- Recursive `*.pdb` search — zero files found in the target project. Disk checks recorded about 7.30 GiB free before the profile, 7.27 GiB before compilation, and 6.98 GiB after compilation.
- Grafana/Tempo were not used. No failed backend RPC or diagnostic blocker required telemetry analysis.

### Performance and Process Reflection

From the supplied task-start timestamp `20:56:16Z` through final report editing and validation, total wall time was **approximately 19 minutes**. Compilation completed at `21:11:16.386Z`, approximately **15 minutes** after task start. The profile runner exposed no command duration or exit code; the rebuilt backend executable timestamp was `21:01:07.525Z`, but that is not treated as the profile's exact duration. The forced-decompilation and source-refresh queue settled after one **90-second** fixed wait. The materialized-source compile ran once and took **12.769 seconds**. Exact durations for RPC calls, inspection, report comparison, and report editing were not exposed. The bulk-enqueue command-line-length failure and first comparison-script syntax failure returned without usable duration metrics. No tests beyond the requested integrated profile and generated-source compiler verification were run; no full-project build or test suite was appropriate. No parallel-agent/worktree conflicts or merges occurred, and no user data was deleted. For a repeat, chunk the function-ID request before invoking the Windows RPC wrapper and use property projection directly in the first comparison script.

### Final Outcome

The exact requested profile was invoked, all **343/343** internal functions were force-decompiled, all **717/717** generated paths were refreshed, and all 717 manifest-selected files were compiled. Compilation failed with **53 errors in 38 function translation units**, no header errors, and 180 warning lines. The report now contains the exact round-six locations, full-log link, and comparisons with both rounds four and five; prior histories are retained below. No implementation changes or speculative fixes were made.

### Original Round-Five Task Statement

Run the explicitly requested full no-PDB integrated verification without editing implementation or source files. Locate the paired frontend checkout with `scripts\show_project_paths.bat`, invoke exactly `pnpm run dev:extension:test_analyzers_integration_no_pdb`, redecompile and refresh all generated artifacts from the backend built in the main checkout, and compile every translation unit selected by the generated project's `materialized_sources.json` configured from [`materialized_sources.json.in`](../sdk/patch/materialized_sources.json.in). Update this existing compiler report, preserve its historical content and any staged/user changes, and distinguish the fresh result from the retained round-four snapshot. Record the exact commands and available timings, profile/setup outcomes, refresh status, complete compiler counts/categories and affected source locations, and any new trace/operation IDs. Do not use Grafana/Tempo absent a live diagnostic blocker.

## Round-Five Execution Timeline (Historical)

- The verification turn began at `2026-11-22T19:59:50Z`. [`scripts/show_project_paths.bat`](../scripts/show_project_paths.bat) resolved backend `C:\RE\re` and frontend `C:\RE\re-vscode`.
- Invoked `pnpm run dev:extension:test_analyzers_integration_no_pdb` once from `C:\RE\re-vscode`. The command runner returned `Unknown: ChildProcess.kill` without an exit code or elapsed time. Independent process/RPC checks found the newly launched no-PDB VS Code window, backend PID 41816 from `C:\RE\re\build\recode-backend.exe`, and the requested open, analysis-ready project `migration-project-664758088251100` at `C:\RE\projects\test_analyzers_integration_no_pdb`.
- `workspace/load` identified 395 catalog functions and backend build timestamp `2026-11-22T20:01:00Z`. The executable's filesystem timestamp was `2026-11-22 20:04:17Z`; the final `services/decompiler/decompiler_service.cppm` filesystem timestamp was `2026-11-22 20:03:48Z`. The executable timestamp is newer than that source revision. A recursive project glob found no `.pdb` files.
- Forced native decompilation admitted all **343/343** internal functions (zero skipped external, zero unknown). Eight bounded `taskQueue/enqueueSourceFilePage(limit=100)` requests refreshed **717/717** generated paths at project revision **4649**. The queue finished with zero active workers and zero pending, failed, retry-wait, or running work.
- The generated manifest and source template both select `mode: all`, all headers, and no path exclusions. One `cmd.exe /d /c recode\build\build_materialized_sources.bat` compile ran from the project root at `2026-11-22T20:35:55.1367428Z`, ended `2026-11-22T20:36:07.0644200Z`, took **11.923 seconds**, and exited **1**. It selected all **717** files and wrote the full transcript to [`no-pdb-round5-2026-11-22.log`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/no-pdb-round5-2026-11-22.log>) (185,585 bytes; timestamp `2026-11-22 20:36:06Z`).

## Round-Five Implementation Details (Historical)

This was verification/report maintenance only. No implementation, test, or source files were edited. Generated test-project artifacts and the new compiler log were refreshed under `C:\RE\projects\test_analyzers_integration_no_pdb\recode`; the existing round-four log and report section were retained. The complete transcript contains every diagnostic's generated source path, line, column, and compiler message.

The fresh round-five build emitted **485 errors in 180 function `.cpp` translation units**, no header errors, and **159 warning diagnostic lines**. Error categories are:

| Compiler code | Round five | Retained round four | Delta | Category |
| --- | ---: | ---: | ---: | --- |
| C2065 | 3 | 3 | 0 | Undeclared identifiers |
| C2440 | 12 | 40 | -28 | Invalid conversions/casts |
| C2446 | 0 | 0 | 0 | Invalid comparisons |
| C2660 | 4 | 29 | -25 | Function arity mismatch |
| C2664 | 2 | 8 | -6 | Invalid argument conversions |
| C3861 | 464 | 0 | +464 | Identifier not found |
| **Total errors** | **485** | **80** | **+405** | |
| Warnings | 159 | 180 | -21 | |
| Affected function `.cpp` units | 180 | 49 | +131 | |
| Header errors | 0 | 0 | 0 | |

All **464 C3861** diagnostics are unresolved `_unnamed_symbol_*` names. Their complete 464 source locations, including line and column, are in the linked transcript at its diagnostic lines 12-651; all error locations in the transcript are under generated function `.cpp` paths. The remaining locations are:

| Compiler code | Complete affected source locations |
| --- | --- |
| C2065 (3) | `FUN_140001500.cpp(24,3)`; `FUN_140001550.cpp(27,3)`; `FUN_1400015D0.cpp(10,3)`. |
| C2440 (12) | `FUN_140002B38.cpp(25,36)`; `FUN_140004384.cpp(194,29)`; `FUN_140006690.cpp(39,51)`; `FUN_140007104.cpp(32,14)`, `(36,35)`, `(39,59)`; `FUN_14000828C.cpp(51,12)`; `FUN_140008AD0.cpp(12,12)`; `FUN_140008B20.cpp(12,12)`; `FUN_140008B80.cpp(12,12)`; `FUN_140009708.cpp(33,31)`, `(37,33)`. |
| C2660 (4) | `FUN_14000418C.cpp(105,11)`, `(108,11)`; `FUN_14000828C.cpp(51,21)`; `FUN_140008500.cpp(60,7)`. |
| C2664 (2) | `FUN_14000396C.cpp(27,15)`; `FUN_1400059D0.cpp(23,15)`. |

The C2065 names are `heap_published_object`, `heap_graph_published`, and `output_only_global`. The C2660 messages are two four-argument `acrt::LCMapStringA` calls and two three-argument `_CallSettingFrame` calls. The C2664 messages are an argument-2 `uintptr_t`-to-`uint8_t **` mismatch and an argument-1 `int8`-to-`void *` mismatch. Compiler symptoms are recorded without assigning root causes. Round four remains a separate, retained snapshot and is not the fresh result for this backend revision.

## Round-Five Problems and Resolutions (Historical)

- The exact integrated profile's command runner returned `Unknown: ChildProcess.kill`, so its shell exit status and total duration are unavailable. The expected VS Code project window and a live backend from the main checkout were independently confirmed; fresh backend RPCs, decompilation, source refresh, and manifest compilation then completed as recorded above.
- The first UTC clock probe used unsupported Windows PowerShell 5.1 syntax (`Get-Date -AsUTC -Format o`). It failed immediately; timestamps thereafter used `[DateTime]::UtcNow`.
- A first log-counting script attempted `rg` from PowerShell, where `rg` was not available on `PATH`; it failed immediately. The diagnostic counts and grouped source locations were recomputed from the retained transcript with `Select-String` and regular-expression matching. No source or prior report content was reverted.

## Round-Five Validation (Historical)

- `scripts\show_project_paths.bat` — passed; resolved the paired checkouts.
- `pnpm run dev:extension:test_analyzers_integration_no_pdb` — invoked once from the frontend checkout; the runner returned the `Unknown: ChildProcess.kill` setup/exit ambiguity noted above, while independent checks confirmed the requested window, project readiness, and live main-checkout backend.
- Runtime `project/status`, `workspace/load`, and `taskQueue/status` — confirmed the intended open/ready project, current catalog, and idle queue. Forced decompilation accepted 343 internal functions; eight refresh pages admitted 717 generated files at revision 4649.
- `cmd.exe /d /c recode\build\build_materialized_sources.bat` — invoked once from the generated project root; all 717 configured files selected; failed compilation with 485 errors, zero header errors, and 159 warning diagnostic lines. Full output is retained in the linked round-five log.
- Recursive `**/*.pdb` glob in the generated project — no files found.
- Grafana/Tempo were not used because the live execution produced no diagnostic blocker requiring telemetry investigation. Newly observed RPC IDs were `op_85f23227536c473f8eedf4dfd8987bdc` / `39e950a7fe9e9b208f617ea3fa9ff6a1` (project status), `op_454474f61c4243e688f6ad3f900b4b88` / `5c94542cce0dfe81a891704849fb0a37` (queue status), `op_1abfc76598ba437795c2d71ca1b37276` / `9bf8d3cb2a25a0a3de06db84e850e41f` (workspace build metadata), and `op_cc5f65120ec64904bf2f8e0bf70ef3d7` / `780ebf147308e580996084f19b7abe3e` (final queue status). No failed RPC response required trace diagnosis.

## Round-Five Performance and Process Reflection (Historical)

The elapsed wall time from the supplied turn-start timestamp (`19:59:50Z`) to manifest compile completion (`20:36:07Z`) was approximately **36 minutes 17 seconds**. The integrated profile's own duration and exit code were not exposed by the command runner; its backend build completion time is inferred only from the executable's `20:04:17Z` filesystem timestamp. The forced native decompilation and source refresh proceeded asynchronously; an explicit **60-second** wait was used once before checking the final idle queue. The manifest compiler ran once and took **11.923 seconds**. Investigation and RPC verification occupied the remaining elapsed interval; exact per-RPC durations were not available. Report editing was limited to this existing report and its time was not separately measured. No focused unit or integration tests were run because this task requested full integrated/compiler verification only. The runner error and initial unavailable `rg` command were tooling limitations, not product-test failures. Concurrent backend source work was preserved; there were no merges, rebases, or source-file edits by this verification.

## Round-Five Final Outcome (Historical)

The exact requested integrated profile launched the expected no-PDB project/backend, and all 343 internal functions plus all 717 generated source paths were freshly decompiled/refreshed before compilation. The 717-file generated target did **not** compile: fresh round five has 485 errors across 180 function translation units, including a new dominant C3861 category. The old round-four record remains explicitly historical below. Only this report and generated project/build outputs were changed; implementation/source changes were intentionally omitted. No root-cause diagnosis or fixes were in scope.

## Prior Round-Five Scope and Result

The latest fresh round-five no-PDB run selected **717 artifacts** and emitted **485 errors across 180 function translation units**, zero header errors, and **159 warning diagnostic lines**. The build did not succeed. These are fresh-revision results from the executable observed in the main checkout; they do not replace or revise the retained round-four snapshot below. Earlier 80/49/180 (round four), 82/49/180 (round three), 115/56/180, 120/60/180, 131/67/177, 130/66, 132/67, 144/70, 187/89, 243/103, 260/110, and 328/120 inventories remain historical evidence, with 260/110 still labeled as the rejected IAT experiment.

The project has no PDB. The no-PDB Ghidra reports at [`tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb) are comparison evidence, not a requirement that oracle output itself compile. Error groups are compiler symptoms, not asserted root causes.

## Retained Round-Four Snapshot: 2026-11-22 19:12 UTC (Exact No-PDB Verification)

### Fresh Profile And Regeneration

At invocation, `runtime/rpc/rpc-agent.bat discover` returned no live ReCode instance and PID 25416 was absent; no process termination was needed. From `C:\RE\re-vscode`, the exact command `pnpm run dev:extension:test_analyzers_integration_no_pdb` was invoked once. Its wrapper returned `Unknown: ChildProcess.kill`; independent checks verified the rebuilt `C:\RE\re\build\recode-backend.exe` at **19,543,552 bytes**, timestamped **2026-11-22 18:59:25 UTC**, new PID 23964, and RPC instance `op_acf662b55ab705a70457c77067dba3b1` for worktree `C:\RE\re`. The binary is newer than frozen inputs `materialization_service.cppm` (18:35:59 UTC) and `source_text_rewriter.cppm` (18:47:03 UTC). The intended project `migration-project-664758088251100` was open/analysis-ready at `C:\RE\projects\test_analyzers_integration_no_pdb`; recursive project search found zero `.pdb` files.

Four bounded `workspace/load` pages returned 395 functions. Forced native decompilation accepted **343/343** unique internal functions (zero external skipped, zero unknown), and the latest task records verified all 343 completed after the new binary timestamp. Eight bounded `taskQueue/enqueueSourceFilePage(limit=100)` requests admitted all **717** generated paths at revision 4649 (seven pages of 100 and one of 17). All eight refresh coordinators completed, and the queue was idle.

The same project manifest [`materialized_sources.json`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/materialized_sources.json>) remained `mode: all`, `includeAllHeaders: true`, and without path rules. `cmd.exe /d /c recode\build\build_materialized_sources.bat` ran once from `C:\RE\projects\test_analyzers_integration_no_pdb`, selected all **717** manifest files, exited **1** in **12.770 seconds**, and wrote `C:\RE\projects\test_analyzers_integration_no_pdb\recode\build\no-pdb-round4-2026-11-22.log` (77,145 bytes, 19:12:29 UTC). The single disk check immediately before this build showed **24,107,941,888 bytes free on C:**. No files were cleaned; all prior round logs remain intact.

### Compiler Delta From Round Three

Round four reports **80 errors in 49 function `.cpp` translation units**, zero header errors, and **180 warnings**. Exact `(code,file,message)` groups are 65 versus round three's 66, with one added and two removed identities. Code counts:

| Compiler code | Round four | Round-three baseline | Delta |
| --- | ---: | ---: | ---: |
| C2065 | 3 | 3 | 0 |
| C2440 | 40 | 43 | -3 |
| C2446 | 0 | 0 | 0 |
| C2660 | 29 | 29 | 0 |
| C2664 | 8 | 7 | +1 |
| **Total errors** | **80** | **82** | **-2** |
| Warnings | 180 | 180 | 0 |
| Affected function `.cpp` units | 49 | 49 | 0 |
| Header errors | 0 | 0 | 0 |

The requested pointer-boundary changes are partial:

| Change | Round-three diagnostic | Round-four evidence |
| --- | --- | --- |
| `uintptr_t` to `re::array<undefined1,32> *` stores | Two `C2440`s at `FUN_140003E08.cpp:44:15` and `80:15`. | Both store `C2440`s disappeared. Two calls to `FUN_140005c80` in the same file still produce `C2664` because their first argument remains `uintptr_t`, not `re::array<undefined1,32> *`. |
| Reverse array to integer store | `C2440` converting `undefined8 [4]` to `uintptr_t` at `FUN_140008D50.cpp:54:21`. | No longer emitted. |
| `FUN_140006690` exception-record field | `C2440` assigning `re::subpiece::Result` to `excpt_h::EXCEPTION::RECORD *`. | Still present at `FUN_140006690.cpp:39:51`. |

The one new exact diagnostic is `C2664` at `FUN_140001630.cpp:14:3`: argument 1 is `int4 *`, but `FUN_140002200` expects `undefined1 *`. The two `re::array` store fixes plus the reverse array-to-integer fix remove **three `C2440` instances**; the unrelated new `C2664` leaves the total down by two. No `C2446` errors remain. The generated no-PDB project still does not compile, and no product source or manifest was modified by this verification.

### Round Log Index

| Evidence round | Errors / function units / warnings | Full compiler log |
| --- | --- | --- |
| Previous 131-error baseline | 131 / 67 / 177 | `no-pdb-baseline-2026-11-22.log` |
| Round one | 120 / 60 / 180 | `no-pdb-round1-2026-11-22.log` |
| Round two | 115 / 56 / 180 | `no-pdb-round2-2026-11-22.log` |
| Round three | 82 / 49 / 180 | `no-pdb-round3-2026-11-22.log` |
| Round four | 80 / 49 / 180 | `no-pdb-round4-2026-11-22.log` |
| Fresh round five | 485 / 180 / 159 | `no-pdb-round5-2026-11-22.log` |
| Fresh round six | 53 / 38 / 180 | `no-pdb-round6-2026-11-22.log` |

## Prior Verification: 2026-11-22 17:57 UTC (Round-Three Exact No-PDB Verification)

### Fresh Profile And Regeneration

The exact frontend command `pnpm run dev:extension:test_analyzers_integration_no_pdb` was invoked twice from `C:\RE\re-vscode`. Attempt one exited 1 because round-two PID 37696 held `C:\RE\re\build\recode-backend.exe` and `abseil_dll.dll`. After confirming PID 37696 still owned that exact path and served the round-two RPC instance, only that authorized process was stopped. The retry shell returned `Unknown: ChildProcess.kill`; independent verification confirmed new executable `C:\RE\re\build\recode-backend.exe` (19,541,504 bytes, 2026-11-22 17:42:53 UTC), PID 25416, and live RPC instance `op_bea92325cc80278bcdf6f6e980d49f01` on `C:\RE\re`. The separate materialized-global-init-plan worktree process was not changed. `project/status` reported the intended existing project open and analysis-ready, ID `migration-project-664758088251100`; recursive search found zero `.pdb` files.

The fresh executable is newer than the frozen round-three inputs: `materialization_service.cppm` and the two RPC artifact builder sources were timestamped 17:37:07 UTC, and `decompiler_service.cppm` was timestamped 17:32:03 UTC. The executable timestamp is 17:42:53 UTC. The executable confirmation was posted on the board.

Four bounded `workspace/load` pages returned 395 catalog functions. Force-native decompilation accepted **343/343** unique internal functions, skipped zero external functions, and returned zero unknown IDs; the task list verified all 343 completed after the executable timestamp. Eight bounded `taskQueue/enqueueSourceFilePage(limit=100)` requests admitted all **717** materialized source/header paths at revision 4649. All eight coordinators completed, with seven pages at 100/100 and the last at 17/17; the queue was idle with no pending, running, retry, or failed work.

The existing project manifest [`materialized_sources.json`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/materialized_sources.json>) remained `mode: all`, `includeAllHeaders: true`, and without path rules. C: had **11,161,542,656 bytes free** immediately before compilation, matching the user's approximately 10.5 GiB estimate. `cmd.exe /d /c recode\build\build_materialized_sources.bat` ran once from `C:\RE\projects\test_analyzers_integration_no_pdb`, selected all 717 files, exited **1** in **11.661 seconds**, and wrote the full round-three transcript to `C:\RE\projects\test_analyzers_integration_no_pdb\recode\build\no-pdb-round3-2026-11-22.log` (77,700 bytes, 17:57:02 UTC). Round-one, round-two, and earlier logs remain separate and unchanged.

### Compiler Delta From Round Two

Round three reports **82 errors in 49 function `.cpp` translation units**, zero header errors, and **180 warnings**. Exact `(code,file,message)` groups fell from 79 to 66: **zero added** and **13 removed** identities, accounting for 33 fewer error instances. By code:

| Compiler code | Round three | Round-two baseline | Delta |
| --- | ---: | ---: | ---: |
| C2065 | 3 | 3 | 0 |
| C2440 | 43 | 49 | -6 |
| C2446 | 0 | 19 | -19 |
| C2660 | 29 | 37 | -8 |
| C2664 | 7 | 7 | 0 |
| **Total errors** | **82** | **115** | **-33** |
| Warnings | 180 | 180 | 0 |
| Affected function `.cpp` units | 49 | 56 | -7 |
| Header errors | 0 | 0 | 0 |

All **19** round-two `C2446` pointer/integer comparisons are absent from round three: 1 in `FUN_140002DA0.cpp`, 13 in `FUN_1400049F0.cpp`, and 5 in `FUN_140004AFC.cpp`. The remaining `C2440` at `FUN_140006690.cpp:39:51` is unchanged: `re::subpiece::Result` cannot initialize `excpt_h::EXCEPTION::RECORD *` at `wStack_b8.ExceptionRecord`.

The 13 removed `(code,file,message)` identities represent these compiler-error instance counts:

| Count | Round-two diagnostic no longer emitted |
| ---: | --- |
| 1 | `C2440` void to `WinDef_h::DWORD` at `FUN_140001C30.cpp:93:36`. |
| 2 | `C2440` void to `WinDef_h::BOOL` at `FUN_140002CE8.cpp:28:24`, `32:28`. |
| 1 | `C2440` void to `winnt_h::PVOID` at `FUN_140002E24.cpp:24:27`. |
| 1 | `C2440` `static_cast` from void to `Demangler::acrt::ptd *` at `FUN_140002E68.cpp:33:16`. |
| 1 | `C2440` `static_cast` from void to `Demangler::acrt::ptd *` at `FUN_140002EF8.cpp:23:14`. |
| 19 | The three `C2446` groups in `FUN_140002DA0.cpp`, `FUN_1400049F0.cpp`, and `FUN_140004AFC.cpp`. |
| 4 | `C2660` `FUN_140003ca0` does not take 2 arguments; four calls in `FUN_140002CE8.cpp`. |
| 1 | `C2660` `FUN_140003c8c` does not take 1 argument in `FUN_140002E24.cpp`. |
| 1 | `C2660` `FUN_140003c8c` does not take 1 argument in `FUN_140002E68.cpp`. |
| 1 | `C2660` `FUN_140003c8c` does not take 1 argument in `FUN_140002EF8.cpp`. |
| 1 | `C2660` `FUN_140003ca8` does not take 3 arguments at `FUN_140009708.cpp:47:5`. |

### Migrated Wrappers And Consumers

| Wrapper/consumer | Fresh materialized output and compiler evidence |
| --- | --- |
| `FUN_140003C8C` / `FlsGetValue` | Declaration and definition now use `PVOID __stdcall FUN_140003c8c(DWORD)` and call `KERNEL32_DLL::FlsGetValue(dwFlsIndex)`. Consumers `FUN_140002E24`, `FUN_140002E68`, and `FUN_140002EF8` call it with the TLS index; the prior three `C2660` arity errors and associated `C2440` conversion errors are gone. |
| `FUN_140003CA0` / `FlsSetValue` | Declaration and definition now use `BOOL __stdcall FUN_140003ca0(DWORD, PVOID)` and call `KERNEL32_DLL::FlsSetValue(dwFlsIndex, lpFlsData)`. All four two-argument calls in `FUN_140002CE8` compile; its prior four `C2660` and two void-to-BOOL `C2440`s are gone. |
| `snapshot::kernel_api_tail` | `FUN_1400015C0` now declares/defines `DWORD __stdcall kernel_api_tail(void)` and calls `KERNEL32_DLL::GetCurrentProcessId()`. `FUN_140001C30` consumes the returned DWORD; the previous void-to-DWORD `C2440` is gone. |
| `FUN_140003CA8` / `InitializeCriticalSectionEx` | The generated wrapper now takes `LPCRITICAL_SECTION, DWORD, DWORD` and returns `BOOL`; `FUN_140009708` calls it with the critical-section address, spin count 4000, and flags 0. Its prior `C2660` is gone. |
| `FUN_140006690` | The `ExceptionRecord` `C2440` remains as described above; round-three does not claim this field boundary is fixed. |

Concise counters: **343/343** internal functions decompiled; **717/717** paths refreshed and selected; **33** error instances removed; **19/19** `C2446`s removed; **14** migrated-wrapper/consumer errors removed (six `C2440`, eight `C2660`); **0** new error identities; **1** `FUN_140006690` pointer-field `C2440` remains. The generated no-PDB project still does not compile. No application source or manifest was modified by this verification.

## Prior Verification: 2026-11-22 17:31 UTC (Round-Two Independent Verification)

### Fresh Profile And Source Snapshot

The exact frontend command `pnpm run dev:extension:test_analyzers_integration_no_pdb` was invoked twice from `C:\RE\re-vscode`. The first attempt exited 1 because prior round-one PID 52004 held `C:\RE\re\build\recode-backend.exe` and `abseil_dll.dll`; after rechecking that exact executable path and live RPC instance, only the explicitly authorized previous-profile PID was stopped. The retry's shell returned `Unknown: ChildProcess.kill`, so the wrapper result was treated as ambiguous. Independent checks confirmed the rebuilt 19,534,848-byte executable at `C:\RE\re\build\recode-backend.exe`, timestamped **2026-11-22 17:15:34 UTC**, new PID 37696, and live RPC instance `op_a3f42e407d00ea43772e46cd67eb356a` on `C:\RE\re`. The intended project was open/ready as `migration-project-664758088251100` at `C:\RE\projects\test_analyzers_integration_no_pdb`; a recursive project search found zero `.pdb` files.

At profile invocation, the latest frozen round-two source timestamp was approximately 17:03 UTC (`materialization_service.cppm` was 17:03:23 UTC); the executable is later. A post-launch inspection found `services/decompiler/decompiler_service.cppm` with a 17:20:43 UTC timestamp, later than the executable. That file change occurred after the round-two binary was produced and is outside the verified binary snapshot; the run proceeded on the built round-two executable without another relink. The executable confirmation was posted on the shared board immediately.

### Fresh Regeneration And Compile

Four bounded `workspace/load` pages returned **395** catalog functions. Forced native decompilation admitted **343/343** unique internal functions (zero external skipped, zero unknown IDs); latest task records verified all 343 completed after the executable timestamp. Eight bounded `taskQueue/enqueueSourceFilePage(limit=100)` requests admitted all **717** generated source/header paths at project revision 4649 (seven pages of 100 and one of 17). All eight coordinators completed and the queue was idle with zero pending/running/retry/failed tasks.

The preserved project manifest [`materialized_sources.json`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/materialized_sources.json>) remained `mode: all`, `includeAllHeaders: true`, and without path rules. From `C:\RE\projects\test_analyzers_integration_no_pdb`, `cmd.exe /d /c recode\build\build_materialized_sources.bat` exited **1** in **13.441 seconds**; CMake selected all **717** read-only source/header files. Full round-two MSVC output is retained at `C:\RE\projects\test_analyzers_integration_no_pdb\recode\build\no-pdb-round2-2026-11-22.log` (87,581 bytes, 17:31:47 UTC). Round-one `no-pdb-round1-2026-11-22.log` and earlier baseline logs remain separate and unchanged.

Round two reports **115 errors in 56 function `.cpp` translation units**, zero header errors, and **180 warnings**. Exact `(code,file,message)` groups fell from 84 to 79; five exact identities from round one are absent and no new identities were introduced. Counts by compiler code:

| Compiler code | Round two | Round-one baseline | Delta |
| --- | ---: | ---: | ---: |
| C2065 | 3 | 3 | 0 |
| C2440 | 49 | 50 | -1 |
| C2446 | 19 | 23 | -4 |
| C2660 | 37 | 37 | 0 |
| C2664 | 7 | 7 | 0 |
| **Total errors** | **115** | **120** | **-5** |
| Warnings | 180 | 180 | 0 |
| Affected function `.cpp` units | 56 | 60 | -4 |
| Header errors | 0 | 0 | 0 |

Exact round-one identities absent from the round-two compiler log:

| Count | Prior diagnostic no longer emitted |
| ---: | --- |
| 1 | `C2440` `'=': cannot convert from 'undefined8 *' to 'undefined8'` in `FUN_140006A70.cpp` (the same translation unit now compiles without a diagnostic). |
| 1 | `C2446` `'!='`: `winnt_h::HANDLE` to `uintptr_t` in `FUN_14000B21C.cpp`. |
| 1 | `C2446` `'=='`: `winnt_h::HANDLE` to `uintptr_t` in `FUN_14000B21C.cpp`. |
| 1 | `C2446` `'<'`: `winnt_h::HANDLE` to `uintptr_t` in `FUN_14000B270.cpp`. |
| 1 | `C2446` `'<'`: `winnt_h::HANDLE` to `uintptr_t` in `FUN_14000B28C.cpp`. |

The **19 remaining `C2446` errors** are pointer/integer comparison mismatches: 1 in `FUN_140002DA0.cpp`, 13 in `FUN_1400049F0.cpp`, and 5 in `FUN_140004AFC.cpp`, all comparing `uintptr_t` with `WinDef_h::LPVOID`. The requested `FUN_140006690.cpp:39:51` `C2440` also remains: `re::subpiece::Result` cannot initialize `excpt_h::EXCEPTION::RECORD *` at `wStack_b8.ExceptionRecord`.

### Switch-Case Stores And Counters

Fresh `FUN_140006A70.cpp` contains two switch statements with **25 case labels**: the first has 16 labels and **32 memory stores**, and the second has 9 labels and **9 memory stores**, for **41 switch-case stores** total. The previous `C2440` in this function is absent from the round-two transcript; the current generated translation unit is error-free. The materializer regression fixture [`DoesNotTreatDereferencedPointerStoresAsPointerAssignments`](../services/source_materialization/tests/source_text_rewriter_tests.cppm) separately encodes and asserts preservation of **two** dereferenced stores under `case 0` and `default`; this task did not rerun that unit test, while the user reports the focused E2E passed. The relevant rewrite guard treats a single colon as a label, not a qualified C++ type separator (`source_text_rewriter.cppm` around lines 5754-5775).

Concise round-two counters: **343/343** internal functions completed; **717/717** indexed source paths refreshed; **717** paths selected by the manifest compile; **5** errors removed; **4** `C2446` comparisons removed; **0** new exact diagnostics; **1** requested `FUN_140006690` field error remains; **41** case stores in the refreshed switch-heavy function. One optional Tempo search using the task operation ID returned no traces, so no runtime stack-store telemetry values are asserted here; compiler/task/source counters above are directly verified.

The generated no-PDB project still does not compile. No application code or manifest was changed by this verification.

## Prior Verification: 2026-11-22 17:04 UTC (Round-One Independent Verification)

### Fresh Profile And Source Generation

The exact frontend command `pnpm run dev:extension:test_analyzers_integration_no_pdb` was invoked twice from `C:\RE\re-vscode`. The first attempt exited 1 because PID 35620 locked `C:\RE\re\build\recode-backend.exe` and `abseil_dll.dll`; after rechecking its exact process image and live project RPC identity, only that explicitly authorized previous-profile PID was stopped. The retry's shell returned `Unknown: ChildProcess.kill`, so its exit status was not treated as authoritative. Independent checks established the rebuilt executable at `C:\RE\re\build\recode-backend.exe` (19,515,904 bytes; 2026-11-22 16:48:04 UTC), new PID 52004, live RPC instance `op_4db7f5843525a8fdb12617bda83430b0`, and the intended project open and analysis-ready at `C:\RE\projects\test_analyzers_integration_no_pdb`, ID `migration-project-664758088251100`. A recursive project search found zero `.pdb` files.

The executable timestamp was compared with source timestamps captured before the profile build: `services/decompiler/decompiler_service.cppm` was 16:37:47 UTC; the materialization sources [`materialization_service.cppm`](../services/source_materialization/src/materialization_service.cppm), [`source_text_rewriter.cppm`](../services/source_materialization/src/source_text_rewriter.cppm), and [`text_builder.cppm`](../services/source_materialization/src/text_builder.cppm) were 16:30 UTC. The executable is newer than all of those round-one source inputs. Subsequent 16:56/16:59 materializer edits were round-two work and occurred after this executable was produced; they are not part of this frozen round-one binary.

Four bounded `workspace/load` pages returned all **395** catalog functions. Forced native decompilation admitted **343/343** unique internal functions, skipped zero external functions, and reported zero unknown IDs. Task records verified all 343 latest runs completed after the new executable timestamp. `project/status` remained ready and the task queue was idle with zero pending/running/retry/failed work.

Eight bounded `taskQueue/enqueueSourceFilePage(limit=100)` requests admitted and refreshed all **717** generated source/header paths at project revision 4649 (seven pages of 100 and one of 17). All eight fresh coordinators completed, with 717/717 aggregate progress and no remaining queue work. The preserved project manifest [`materialized_sources.json`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/materialized_sources.json>) was `mode: all`, `includeAllHeaders: true`, and had no path rules; CMake confirmed **717 read-only source/header files** selected.

### Round-One Compile

From `C:\RE\projects\test_analyzers_integration_no_pdb`, `cmd.exe /d /c recode\build\build_materialized_sources.bat` ran once, exited **1** in **10.430 seconds**, and selected all 717 manifest paths. The full MSVC output is retained at `C:\RE\projects\test_analyzers_integration_no_pdb\recode\build\no-pdb-round1-2026-11-22.log` (89,078 bytes). The prior 131-error transcript `no-pdb-baseline-2026-11-22.log` (92,280 bytes, 16:37:56 UTC) remains separate and unchanged. Both logs and the build tree are on C:.

The fresh build has **120 errors in 60 function `.cpp` translation units**, zero header errors, and **180 warnings**. These are compiler-error counts, not unique message-group counts. The exact `(code,message)` group count is 49, versus 52 previously; exact `(code,file,message)` groups are 84, versus 92. Counts by code:

| Compiler code | Round one | 131-error baseline | Delta |
| --- | ---: | ---: | ---: |
| C2065 | 3 | 3 | 0 |
| C2440 | 50 | 55 | -5 |
| C2446 | 23 | 23 | 0 |
| C2660 | 37 | 35 | +2 |
| C2664 | 7 | 15 | -8 |
| **Total errors** | **120** | **131** | **-11** |
| Warnings | 180 | 177 | +3 |
| Affected function `.cpp` units | 60 | 67 | -7 |
| Header errors | 0 | 0 | 0 |

The exact diagnostic identity comparison uses `(compiler code, source file, full compiler message)` and ignores source line shifts. **111 error instances** retain their prior identity; **9** are new or reworded identities and **20** previously emitted identities are absent. This accounts for the 120-versus-131 total without treating every changed conversion target as a fixed error. The full current locations remain available in the round-one transcript; the 131-error grouped location inventory remains in the prior-verification section below.

New or reworded exact diagnostics:

| Count | Round-one diagnostic and location |
| ---: | --- |
| 1 | `C2440` void to `WinDef_h::DWORD`; `FUN_140001C30.cpp:93:36` (prior message at the same site said `undefined8`). |
| 2 | `C2440` void to `WinDef_h::BOOL`; `FUN_140002CE8.cpp:28:24`, `32:28` (prior messages at the corresponding sites said `undefined8`). |
| 1 | `C2440` void to `winnt_h::PVOID`; `FUN_140002E24.cpp:24:27` (prior message at this site said `int8`). |
| 1 | `C2440` `static_cast` from void to `Demangler::acrt::ptd *`; `FUN_140002E68.cpp:33:16` (reworded from `type cast`). |
| 1 | `C2440` `static_cast` from void to `Demangler::acrt::ptd *`; `FUN_140002EF8.cpp:23:14` (reworded from `type cast`). |
| 1 | `C2660` `FUN_140003c8c` does not take 1 argument; `FUN_140002E24.cpp:24:14`. |
| 1 | `C2660` `FUN_140003c8c` does not take 1 argument; `FUN_140002E68.cpp:33:51`. |
| 1 | `C2660` `FUN_140003c8c` does not take 1 argument; `FUN_140002EF8.cpp:23:49`. |

Prior exact diagnostics no longer present:

| Count | Baseline diagnostic/location absent from round one |
| ---: | --- |
| 1 | `C2440` void to `undefined8`; `FUN_140001C30.cpp:93:36` (same site now targets `DWORD`). |
| 2 | `C2440` void to `undefined8`; `FUN_140002CE8.cpp:27:24`, `31:28` (same assignments now target `BOOL`). |
| 1 | `C2440` void to `int8`; `FUN_140002E24.cpp:23:26` (same result path now targets `PVOID`). |
| 1 | `C2440` `type cast` from void to `Demangler::acrt::ptd *`; `FUN_140002E68.cpp:33:16` (now rendered as `static_cast`). |
| 1 | `C2440` `type cast` from void to `Demangler::acrt::ptd *`; `FUN_140002EF8.cpp:23:14` (now rendered as `static_cast`). |
| 1 | `C2660` `FUN_140006690` does not take 11 arguments; `FUN_140007618.cpp:33:3` (its current 11-argument caller now matches the declaration). |
| 1 | `C2440` HANDLE to `uintptr_t`; `FUN_140005400.cpp:17:47`. |
| 1 | `C2440` HANDLE to `uintptr_t`; `FUN_14000B21C.cpp:21:35`. |
| 1 | `C2440` HANDLE to `uintptr_t`; `FUN_14000B28C.cpp:29:35`. |
| 2 | `C2440` `uintptr_t` to `int8 *`; `FUN_140009A08.cpp:32:26`, `33:17`. |
| 1 | `C2664` `HeapAlloc` argument 1 `uintptr_t` to `HANDLE`; `FUN_140003560.cpp:36:30`. |
| 1 | `C2664` `HeapFree` argument 1 `uintptr_t` to `HANDLE`; `FUN_1400035E0.cpp:26:48`. |
| 1 | `C2664` `HeapAlloc` argument 1 `uintptr_t` to `HANDLE`; `FUN_140004CB0.cpp:34:30`. |
| 1 | `C2664` `HeapReAlloc` argument 1 `uintptr_t` to `HANDLE`; `FUN_140005BD0.cpp:41:34`. |
| 1 | `C2664` `CloseHandle` argument 1 `uintptr_t` to `HANDLE`; `FUN_14000B270.cpp:18:19`. |
| 1 | `C2664` `CloseHandle` argument 1 `uintptr_t` to `HANDLE`; `FUN_14000B28C.cpp:26:21`. |
| 2 | `C2664` `WriteConsoleW` argument 1 `uintptr_t` to `HANDLE`; `FUN_14000B28C.cpp:22:25`, `31:27`. |

These are exact-message deltas; several are same-site type/message replacements, not equivalent to a source path becoming error-free. All diagnostics not listed in either delta table match the prior log's compiler code, file, and full message, though source line positions can move.

### Requested Output Comparisons

| Target | Round-one output and compile evidence |
| --- | --- |
| `FUN_140006690` | Its header and definition now agree on the 11-parameter declaration. The previous `FUN_140007618` 11-argument `C2660` is gone. `FUN_1400076EC.cpp:217` still calls it with only four arguments (`C2660`); the [oracle report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb/FUN_1400076EC.md) shows the 11-argument call. The independent `C2440` at `FUN_140006690.cpp:39:51` remains: `re::subpiece::Result` is assigned to `excpt_h::EXCEPTION::RECORD *`. |
| `FUN_140003C8C` and consumers | The generated wrapper still declares/defines `void_t FUN_140003c8c(void)` and calls `unverified_call_target` through zero-initialized `DAT_14000c0d8`. The [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb/FUN_140003C8C.md) identifies a thunk `PVOID __stdcall FlsGetValue(DWORD)` at IAT slot `0x14000c0d8`. Consumers `FUN_140002E24`, `FUN_140002E68`, and `FUN_140002EF8` now pass the TLS index but the wrapper remains no-argument/void, producing the three new `C2660`s plus their pointer/result `C2440`s. |
| `FUN_140003CA0` and `FUN_140002CE8` | The generated wrapper still declares/defines `void_t FUN_140003ca0(void)` with an unverified call through zero-initialized `DAT_14000c0e0`; the [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb/FUN_140003CA0.md) identifies `BOOL __stdcall FlsSetValue(DWORD, PVOID)` at that IAT slot. `FUN_140002CE8` still makes four two-argument wrapper calls (`C2660`) and has two void-to-BOOL result diagnostics (`C2440`). The latter messages changed target spelling from `undefined8` to `BOOL`, not the runtime wrapper ABI. |
| `FUN_1400015C0` | The snapshot helper remains `void_t kernel_api_tail(void)` and an unverified no-argument call through zero-initialized `DAT_14000c010`; no compiler diagnostic is associated with this stub. |
| `DAT_` fallback boundaries | `FUN_140006690.cpp` preserves verified 16-byte byte arrays for `DAT_140010dc0` through `DAT_140010e40`; `DAT_140010e50` and stack-cookie `DAT_1400177e0` remain zero-initialized `uintptr_t` placeholders. Imported slots `DAT_14000c0d8/e0` likewise remain scalar zero-initialized `uintptr_t` values cast to `void (*)(void)`, rather than pointer-typed IAT declarations. The `DAT_140010dc0` `subpiece<8,8>` assigned to the `ExceptionRecord` pointer boundary is still not C++-type compatible. |

The full current log, retained prior log, materialized project, and all 717 generated paths are under `C:\RE\projects\test_analyzers_integration_no_pdb\recode`; no application source or project manifest was modified by this verification. The backend startup log was not inspected because the optional check did not affect the requested compiler baseline.

## Prior Verification: 2026-11-22 16:37 UTC (Fresh Exact No-PDB Verification)

The exact frontend command `pnpm run dev:extension:test_analyzers_integration_no_pdb` was invoked once from `C:\RE\re-vscode`. The command wrapper returned `Unknown: ChildProcess.kill`, not a reliable exit status. Independent verification established that the newly rebuilt `C:\RE\re\build\recode-backend.exe` was 19,509,248 bytes with timestamp 2026-11-22 16:24:19 UTC, process PID 35620, and live RPC instance `op_9d56a390760aead4c4a5552ef6ab07e2` for worktree `C:\RE\re`. `project/status` reported the intended project open and ready at `C:\RE\projects\test_analyzers_integration_no_pdb`, project ID `migration-project-664758088251100`; a recursive project search found zero `.pdb` files. The fresh run used the current checkout, not a cached compiler baseline.

Four bounded `workspace/load` pages returned all **395** catalog functions. One `taskQueue/enqueueFunctions` request with `forceNativeDecompilation=true` accepted all **343** unique internal `FUN_140...` functions, skipped 0 external functions, and reported 0 unknown IDs. The indexed decompile task page verified all 343 latest runs completed after the fresh backend timestamp; `taskQueue/status` reported 343 eligible functions, zero pending functions, and ready backfill at revision 4649.

Eight bounded `taskQueue/enqueueSourceFilePage(limit=100)` requests refreshed all **717** indexed generated paths at revision 4649 (100 files in each of seven pages and 17 in the last). All eight fresh `source_refresh` coordinators completed, including 100/100 progress for seven pages and 17/17 for the last. The final queue had zero pending, running, retry-wait, or failed work. The project manifest [`materialized_sources.json`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/materialized_sources.json>) selected `mode: all`, `includeAllHeaders: true`, and no path rules; the template is [`materialized_sources.json.in`](../sdk/patch/materialized_sources.json.in). CMake confirmed **717 read-only source/header files** selected.

From `C:\RE\projects\test_analyzers_integration_no_pdb`, `cmd.exe /d /c recode\build\build_materialized_sources.bat` exited **1** after **10.441 seconds**. The complete MSVC output is retained at `C:\RE\projects\test_analyzers_integration_no_pdb\recode\build\no-pdb-baseline-2026-11-22.log` (92,280 bytes); all generated artifacts and the build tree are under the project `recode/` directory on C:. There were **131 errors across 67 function translation units**, zero header errors, and **177 warnings**. Warnings are reported separately and are not counted as errors.

| Compiler code | Current errors | Prior 130/66 run | Change |
| --- | ---: | ---: | ---: |
| C2065 | 3 | 3 | 0 |
| C2440 | 55 | 54 | +1 |
| C2446 | 23 | 23 | 0 |
| C2660 | 35 | 35 | 0 |
| C2664 | 15 | 15 | 0 |
| **Total errors** | **131** | **130** | **+1** |

The current output has **52 exact `(code, message)` groups**. The retained prior 130-error table below contains the other groups and locations; compared with it, the fresh log adds one group and has the following location/message changes:

| Fresh compiler diagnostic | Count | Current location | Difference from prior inventory |
| --- | ---: | --- | --- |
| `C2440`: `'=': cannot convert from 'undefined8 *' to 'undefined8'` | 1 | `functions/FUN_140006A70/FUN_140006A70.cpp:126:54` | New diagnostic group; this function translation unit raises the affected-unit total from 66 to 67. |
| `C2664`: `_updatetlocinfoEx_nolock` cannot convert argument 2 from `uintptr_t` to `uint8_t **` | 1 | `functions/FUN_14000396C/FUN_14000396C.cpp:27:15` | Same location and code as the prior run; the rendered parameter spelling is now `uint8_t **` instead of `undefined1 **`. |
| `C2664`: `FUN_140003e08` cannot convert argument 2 from `undefined4 [2]` to `int4 *` | 1 | `functions/FUN_140004384/FUN_140004384.cpp:192:11` | Prior location was line 194, column 11. |
| `C2440`: `Demangler::__crt_multibyte_data *` to `uintptr_t` | 1 | `functions/FUN_140004384/FUN_140004384.cpp:194:29` | Prior location was line 196, column 29. |
| `C2440`: `void_t` to `undefined8` | 1 | `functions/FUN_14000A1BC/FUN_14000A1BC.cpp:222:26` | Prior location was line 223, column 26. |
| `C2440`: `void_t` to `undefined8` | 1 | `functions/FUN_14000A874/FUN_14000A874.cpp:65:26` | Prior location was line 66, column 26. |

All other error groups and locations in the retained **130/66** table below match the fresh compiler transcript. The prior run's log and full table are not replaced; the fresh log above is the authoritative current diagnostic record.

| Run | Errors | Function units | Warnings | Change from current run |
| --- | ---: | ---: | ---: | ---: |
| Fresh exact run (2026-11-22 16:37 UTC) | 131 | 67 | 177 | — |
| Prior exact run (2026-11-22 01:38 UTC) | 130 | 66 | 177 | -1 error, -1 unit |
| Prior mapped-byte run | 132 | 67 | 177 | +1 error, 0 units |

The generated no-PDB project still does not compile. The task is diagnostic/report maintenance only; no code fixes were made.

## Prior Verification: 2026-11-22 01:38 UTC (Third Exact No-PDB Verification)

The exact profile command `pnpm run dev:extension:test_analyzers_integration_no_pdb` was invoked twice from `C:\RE\re-vscode`. The first attempt reached the backend build but could not overwrite `C:\RE\re\build\recode-backend.exe` and `abseil_dll.dll` because the prior profile backend held them open. Rechecked PID 17256's process record and confirmed its sole image was exactly `C:\RE\re\build\recode-backend.exe`; stopped only that PID. The retry returned `Unknown: ChildProcess.kill`, so its shell result was not treated as a successful exit status. Independent discovery confirmed the live current-tree instance `op_3325f950c3f3630bee0a875cb0a817bc`, PID 73512, using `C:\RE\re\build\recode-backend.exe` (19,442,688 bytes; filesystem timestamp 2026-11-22 01:31:21 UTC). `project/status` and bounded `workspace/load` pages confirmed the open/ready no-PDB project `C:\RE\projects\test_analyzers_integration_no_pdb`, project ID `migration-project-664758088251100`, and 395 catalog functions. The project tree contains no `.pdb` files. The backend startup log reported both global logging-level and component-override sources as `dotenv`; startup also restored revision 4649 from the verified SQLite checkpoint without replaying the event history.

The 395-entry function catalog contained **343 unique internal `FUN_140...` IDs**. One bounded `taskQueue/enqueueFunctions` request with `forceNativeDecompilation=true` accepted 343, skipped 0 external functions, and reported 0 unknown IDs. The latest task-run timestamps for all 343 matched functions were after the rebuilt binary timestamp; the indexed task view contained 344 distinct decompilation task identities only because it also retains the external `FUN_5000000000000001` task. The project-level eligible/pending counts were 343/0, and the dispatcher was idle with zero pending, running, retry-wait, or failed queue entries.

Eight bounded `taskQueue/enqueueSourceFilePage(limit=100)` calls accepted all **717** registered generated files at revision 4649: 100 each for seven pages and 17 for the final page. The eight refreshed coordinators (task IDs 1068-1075) completed. The global durable queue ended with zero pending, running, retry-wait, and failed work.

The regenerated [`FUN_140006690.cpp`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp>) still contains initialized exact-address byte arrays for `DAT_140010dc0` through `DAT_140010e40`. Of the two pointer-width assignments, `ExceptionAddress` now uses `reinterpret_cast<::winnt_h::PVOID>(...)` at line 40 and its former C2440 is gone. `ExceptionRecord` at line 39 still assigns a raw `re::subpiece::Result` to `excpt_h::EXCEPTION::RECORD *`; it still fails with C2440. Therefore both assignments do not yet emit explicit object-pointer casts and do not both compile. The function header continues to declare `void FUN_140006690();` while the definition takes 11 parameters, and its two caller C2660 diagnostics remain.

The exact manifest [`materialized_sources.json`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/build/materialized_sources.json>) selected `mode: all`, all headers, and no path rules. From the intended project root, `cmd.exe /d /c recode\build\build_materialized_sources.bat` exited 1 after **10.848 seconds**. CMake selected 717 source/header files. MSVC emitted **130 errors across 66 function translation units**, **zero header errors**, and **177 warnings**. The exact errors below are grouped into 51 `(code, message)` groups; locations are relative to the generated project's `recode/` directory.

| Run | Errors | Function units | Warnings | Change from current run |
| --- | ---: | ---: | ---: | ---: |
| Third exact run (current tree) | 130 | 66 | 177 | — |
| Prior mapped-byte run | 132 | 67 | 177 | +2 errors, +1 unit |
| Prior same-input ABI/string-cast run | 144 | 70 | 176 | +14 errors, +4 units |
| Retained guarded-return source | 187 | 89 | 174 | +57 errors, +23 units |
| Retained-source baseline | 243 | 103 | Not recorded | +113 errors, +37 units |
| Rejected IAT experiment | 260 | 110 | 169 | +130 errors, +44 units |
| Original historical baseline | 328 | 120 | Not recorded | +198 errors, +54 units |

| Compiler code | Current | Prior 132/67 run | Change |
| --- | ---: | ---: | ---: |
| C2065 | 3 | 3 | 0 |
| C2440 | 54 | 55 | -1 |
| C2446 | 23 | 23 | 0 |
| C2593 | 0 | 0 | 0 |
| C2660 | 35 | 35 | 0 |
| C2664 | 15 | 16 | -1 |
| **Total errors** | **130** | **132** | **-2** |

| Code | Exact MSVC message | Count | Locations |
| --- | --- | ---: | --- |
| `C2065` | `'heap_published_object': undeclared identifier` | 1 | `functions/FUN_140001500/FUN_140001500.cpp:24:3` |
| `C2065` | `'heap_graph_published': undeclared identifier` | 1 | `functions/FUN_140001550/FUN_140001550.cpp:27:3` |
| `C2065` | `'output_only_global': undeclared identifier` | 1 | `functions/FUN_1400015D0/FUN_1400015D0.cpp:10:3` |
| `C2440` | `'=': cannot convert from 'void_t' to 'undefined8'` | 23 | `functions/FUN_140001C30/FUN_140001C30.cpp:93:36`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:27:24`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:31:28`; `functions/FUN_140003CB0/FUN_140003CB0.cpp:30:26`; `functions/FUN_140004D44/FUN_140004D44.cpp:55:24`; `functions/FUN_140004D44/FUN_140004D44.cpp:98:26`; `functions/FUN_1400052B0/FUN_1400052B0.cpp:18:26`; `functions/FUN_140005500/FUN_140005500.cpp:94:26`; `functions/FUN_140005500/FUN_140005500.cpp:142:32`; `functions/FUN_1400063F4/FUN_1400063F4.cpp:14:24`; `functions/FUN_140006420/FUN_140006420.cpp:22:24`; `functions/FUN_140006484/FUN_140006484.cpp:26:24`; `functions/FUN_140006550/FUN_140006550.cpp:25:24`; `functions/FUN_140007104/FUN_140007104.cpp:36:35`; `functions/FUN_140007104/FUN_140007104.cpp:39:59`; `functions/FUN_14000868C/FUN_14000868C.cpp:21:24`; `functions/FUN_140008AD0/FUN_140008AD0.cpp:15:24`; `functions/FUN_140008B80/FUN_140008B80.cpp:15:24`; `functions/FUN_140009170/FUN_140009170.cpp:31:30`; `functions/FUN_140009170/FUN_140009170.cpp:47:35`; `functions/FUN_140009170/FUN_140009170.cpp:53:30`; `functions/FUN_14000A1BC/FUN_14000A1BC.cpp:223:26`; `functions/FUN_14000A874/FUN_14000A874.cpp:66:26` |
| `C2660` | `'FUN_140002b20': function does not take 1 arguments` | 1 | `functions/FUN_140002200/FUN_140002200.cpp:44:5` |
| `C2660` | `'FUN_140008f40': function does not take 1 arguments` | 1 | `functions/FUN_1400026B8/FUN_1400026B8.cpp:68:5` |
| `C2660` | `'FUN_14000b3e0': function does not take 5 arguments` | 1 | `functions/FUN_1400028C4/FUN_1400028C4.cpp:31:3` |
| `C2440` | `'=': cannot convert from 'void_t' to 'int8'` | 4 | `functions/FUN_140002B38/FUN_140002B38.cpp:25:36`; `functions/FUN_140002E24/FUN_140002E24.cpp:23:26`; `functions/FUN_140004FD0/FUN_140004FD0.cpp:17:26`; `functions/FUN_140005004/FUN_140005004.cpp:17:26` |
| `C2660` | `'FUN_140003ca0': function does not take 2 arguments` | 4 | `functions/FUN_140002CE8/FUN_140002CE8.cpp:27:11`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:31:15`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:33:9`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:44:5` |
| `C2446` | `'!=': no conversion from 'uintptr_t' to 'WinDef_h::LPVOID'` | 19 | `functions/FUN_140002DA0/FUN_140002DA0.cpp:23:18`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:29:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:32:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:35:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:38:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:41:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:44:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:47:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:50:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:53:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:56:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:59:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:62:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:65:47`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:21:36`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:24:38`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:27:38`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:30:40`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:33:40` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'Demangler::acrt::ptd *'` | 4 | `functions/FUN_140002E68/FUN_140002E68.cpp:33:16`; `functions/FUN_140002E68/FUN_140002E68.cpp:48:16`; `functions/FUN_140002EF8/FUN_140002EF8.cpp:23:14`; `functions/FUN_1400046AC/FUN_1400046AC.cpp:26:14` |
| `C2660` | `'FUN_14000b3e0': function does not take 3 arguments` | 1 | `functions/FUN_140003044/FUN_140003044.cpp:28:7` |
| `C2660` | `'FUN_14000b3e0': function does not take 1 arguments` | 4 | `functions/FUN_140003218/FUN_140003218.cpp:24:5`; `functions/FUN_140003300/FUN_140003300.cpp:141:7`; `functions/FUN_1400050C4/FUN_1400050C4.cpp:47:11`; `functions/FUN_1400052B0/FUN_1400052B0.cpp:18:13` |
| `C2660` | `'FUN_140003104': function does not take 2 arguments` | 1 | `functions/FUN_14000327C/FUN_14000327C.cpp:9:3` |
| `C2660` | `'FUN_14000b3e0': function does not take 2 arguments` | 3 | `functions/FUN_140003300/FUN_140003300.cpp:138:7`; `functions/FUN_140003C30/FUN_140003C30.cpp:27:11`; `functions/FUN_140003DA4/FUN_140003DA4.cpp:28:5` |
| `C2664` | `'WinDef_h::LPVOID KERNEL32_DLL::HeapAlloc(winnt_h::HANDLE,WinDef_h::DWORD,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `functions/FUN_140003560/FUN_140003560.cpp:36:30`; `functions/FUN_140004CB0/FUN_140004CB0.cpp:34:30` |
| `C2664` | `'WinDef_h::BOOL KERNEL32_DLL::HeapFree(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 1 | `functions/FUN_1400035E0/FUN_1400035E0.cpp:26:48` |
| `C2664` | `'undefined1 **_updatetlocinfoEx_nolock(int8 *,undefined1 **)': cannot convert argument 2 from 'uintptr_t' to 'undefined1 **'` | 1 | `functions/FUN_14000396C/FUN_14000396C.cpp:27:15` |
| `C2440` | `'=': cannot convert from 'void_t' to 'basetsd_h::INT_PTR'` | 1 | `functions/FUN_140003C30/FUN_140003C30.cpp:27:24` |
| `C2660` | `'FUN_14000b3e0': function does not take 9 arguments` | 1 | `functions/FUN_140003CB0/FUN_140003CB0.cpp:34:5` |
| `C2664` | `'re::array<undefined1,32> *FUN_140005c80(re::array<undefined1,32> *,uint1,uint8)': cannot convert argument 1 from 'uintptr_t' to 're::array<undefined1,32> *'` | 2 | `functions/FUN_140003E08/FUN_140003E08.cpp:40:7`; `functions/FUN_140003E08/FUN_140003E08.cpp:113:5` |
| `C2440` | `'=': cannot convert from 'uintptr_t' to 're::array<undefined1,32> *'` | 2 | `functions/FUN_140003E08/FUN_140003E08.cpp:44:15`; `functions/FUN_140003E08/FUN_140003E08.cpp:80:15` |
| `C2660` | `'acrt::LCMapStringA': function does not take 4 arguments` | 2 | `functions/FUN_14000418C/FUN_14000418C.cpp:105:11`; `functions/FUN_14000418C/FUN_14000418C.cpp:108:11` |
| `C2664` | `'void_t FUN_140003e08(undefined8,int4 *,undefined8 *,int4 *)': cannot convert argument 2 from 'undefined4 [2]' to 'int4 *'` | 1 | `functions/FUN_140004384/FUN_140004384.cpp:194:11` |
| `C2440` | `'=': cannot convert from 'Demangler::__crt_multibyte_data *' to 'uintptr_t'` | 1 | `functions/FUN_140004384/FUN_140004384.cpp:196:29` |
| `C2440` | `'=': cannot convert from 'winnt_h::HANDLE' to 'uintptr_t'` | 3 | `functions/FUN_140005400/FUN_140005400.cpp:17:47`; `functions/FUN_14000B21C/FUN_14000B21C.cpp:21:35`; `functions/FUN_14000B28C/FUN_14000B28C.cpp:29:35` |
| `C2440` | `'=': cannot convert from 'void_t' to 'uint8'` | 5 | `functions/FUN_140005500/FUN_140005500.cpp:53:24`; `functions/FUN_140005500/FUN_140005500.cpp:101:26`; `functions/FUN_140005500/FUN_140005500.cpp:155:36`; `functions/FUN_140005500/FUN_140005500.cpp:162:34`; `functions/FUN_140005500/FUN_140005500.cpp:188:30` |
| `C2660` | `'FUN_140003cb0': function does not take 4 arguments` | 3 | `functions/FUN_140005500/FUN_140005500.cpp:101:13`; `functions/FUN_140005500/FUN_140005500.cpp:142:19`; `functions/FUN_140005500/FUN_140005500.cpp:188:17` |
| `C2664` | `'size_t _msize_base(void *) noexcept': cannot convert argument 1 from 'int8' to 'void *'` | 1 | `functions/FUN_1400059D0/FUN_1400059D0.cpp:23:15` |
| `C2664` | `'WinDef_h::LPVOID KERNEL32_DLL::HeapReAlloc(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 1 | `functions/FUN_140005BD0/FUN_140005BD0.cpp:41:34` |
| `C2660` | `'_NLG_Notify': function does not take 3 arguments` | 5 | `functions/FUN_140006144/FUN_140006144.cpp:69:9`; `functions/FUN_140008AD0/FUN_140008AD0.cpp:16:3`; `functions/FUN_140008B50/FUN_140008B50.cpp:9:3`; `functions/FUN_140008B80/FUN_140008B80.cpp:13:20`; `functions/FUN_140008B80/FUN_140008B80.cpp:16:3` |
| `C2440` | `'=': cannot convert from 're::subpiece::Result' to 'excpt_h::EXCEPTION::RECORD *'` | 1 | `functions/FUN_140006690/FUN_140006690.cpp:39:51` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'WinDef_h::LPVOID'` | 1 | `functions/FUN_140007104/FUN_140007104.cpp:32:14` |
| `C2664` | `'void_t FUN_14000889c(undefined8,code (__cdecl *),undefined8)': cannot convert argument 2 from 'void_t *' to 'code (__cdecl *)'` | 1 | `functions/FUN_140007558/FUN_140007558.cpp:35:5` |
| `C2660` | `'FUN_140006690': function does not take 11 arguments` | 1 | `functions/FUN_140007618/FUN_140007618.cpp:33:3` |
| `C2660` | `'FUN_140006690': function does not take 4 arguments` | 1 | `functions/FUN_1400076EC/FUN_1400076EC.cpp:217:11` |
| `C2660` | `'_CallSettingFrame': function does not take 3 arguments` | 2 | `functions/FUN_14000828C/FUN_14000828C.cpp:51:21`; `functions/FUN_140008500/FUN_140008500.cpp:60:7` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'void_t *'` | 1 | `functions/FUN_14000828C/FUN_14000828C.cpp:51:12` |
| `C2660` | `'_NLG_Notify': function does not take 2 arguments` | 2 | `functions/FUN_140008AD0/FUN_140008AD0.cpp:13:20`; `functions/FUN_140008B20/FUN_140008B20.cpp:12:20` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'code (__cdecl *)'` | 3 | `functions/FUN_140008AD0/FUN_140008AD0.cpp:13:12`; `functions/FUN_140008B20/FUN_140008B20.cpp:12:12`; `functions/FUN_140008B80/FUN_140008B80.cpp:13:12` |
| `C2440` | `'=': cannot convert from 'undefined8 [4]' to 'uintptr_t'` | 1 | `functions/FUN_140008D50/FUN_140008D50.cpp:54:21` |
| `C2440` | `'=': cannot convert from 'void *' to 'uintptr_t'` | 2 | `functions/FUN_140009708/FUN_140009708.cpp:31:31`; `functions/FUN_140009708/FUN_140009708.cpp:35:33` |
| `C2660` | `'FUN_140003ca8': function does not take 3 arguments` | 1 | `functions/FUN_140009708/FUN_140009708.cpp:45:5` |
| `C2660` | `'FUN_140009cac': function does not take 1 arguments` | 1 | `functions/FUN_140009828/FUN_140009828.cpp:25:3` |
| `C2664` | `'void_t FUN_1400035e0(WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'WinDef_h::LPVOID'` | 1 | `functions/FUN_140009828/FUN_140009828.cpp:34:3` |
| `C2440` | `'=': cannot convert from 'uintptr_t' to 'int8 *'` | 2 | `functions/FUN_140009A08/FUN_140009A08.cpp:32:26`; `functions/FUN_140009A08/FUN_140009A08.cpp:33:17` |
| `C2446` | `'==': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 1 | `functions/FUN_14000B21C/FUN_14000B21C.cpp:19:21` |
| `C2446` | `'!=': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 1 | `functions/FUN_14000B21C/FUN_14000B21C.cpp:24:24` |
| `C2446` | `'<': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 2 | `functions/FUN_14000B270/FUN_14000B270.cpp:17:21`; `functions/FUN_14000B28C/FUN_14000B28C.cpp:25:23` |
| `C2664` | `'WinDef_h::BOOL KERNEL32_DLL::CloseHandle(winnt_h::HANDLE)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `functions/FUN_14000B270/FUN_14000B270.cpp:18:19`; `functions/FUN_14000B28C/FUN_14000B28C.cpp:26:21` |
| `C2664` | `'WinDef_h::BOOL KERNEL32_DLL::WriteConsoleW(winnt_h::HANDLE,void_t *,WinDef_h::DWORD,WinDef_h::LPDWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `functions/FUN_14000B28C/FUN_14000B28C.cpp:22:25`; `functions/FUN_14000B28C/FUN_14000B28C.cpp:31:27` |

## Previous Verification: 2026-11-22 01:10 UTC (Prior 132/67 Mapped-Byte Run)

## Latest Verification: 2026-11-22 01:10 UTC (Narrow Read-Only Mapped Byte Objects)

The exact `pnpm run dev:extension:test_analyzers_integration_no_pdb` command was run from `C:\RE\re-vscode` twice. The first attempt exited 1 during the backend CMake reconfigure because Ninja failed to compact `C:\RE\re\build\build.ninja` with `Permission denied`; the profile did not start in that attempt. The retry returned `Unknown: ChildProcess.kill`, which was not treated as its exit status. Independent discovery confirmed the unique live `C:\RE\re` backend process (PID 17256) at `C:\RE\re\build\recode-backend.exe`; the binary was 19,436,544 bytes with a 2026-11-22 00:59:11 UTC timestamp. `project/status` and `workspace/load` confirmed the ready project `C:\RE\projects\test_analyzers_integration_no_pdb` (`migration-project-664758088251100`), the pinned no-PDB executable, and 395 catalog functions. The backend-reported build timestamp was `2026-11-22T00:56:43Z`.

Four bounded `workspace/load` pages returned 395 distinct function identities. Filtering the internal image functions yielded 343 unique `FUN_140...` IDs. One `taskQueue/enqueueFunctions` request with `forceNativeDecompilation=true` accepted 343, skipped 0, and reported 0 unknown. The indexed task page then showed 343/343 `decompile_function` tasks completed, each latest run started after the backend executable's 00:59:11 UTC timestamp; the earliest latest-run start was 01:07:38.041 UTC and the latest completion was 01:07:45.217 UTC. The global queue had no failed work.

Eight bounded `taskQueue/enqueueSourceFilePage(limit=100)` calls accepted all 717 registered source artifacts at project revision 4649 (100 each for seven pages, then 17). All eight resulting page coordinators reached completed status with their full 100/100 or 17/17 progress, and queue status ended at zero pending, running, retry-wait, or failed tasks.

The generated [`FUN_140006690.cpp`](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp>) now contains initialized `inline constexpr unsigned char` arrays for the exact-address objects `DAT_140010dc0`, `DAT_140010dd0`, `DAT_140010de0`, `DAT_140010df0`, `DAT_140010e00`, `DAT_140010e10`, `DAT_140010e20`, `DAT_140010e30`, and `DAT_140010e40`. Each shown array is 16 bytes and retains its emitted initializer, including the nonzero bytes of `DAT_140010dc0`, `DAT_140010de0`, and `DAT_140010dd0`. The generated function references these local declarations at lines 38-46. The previous nine DAT-related C2065 diagnostics and both C2593 ambiguous assignments in this translation unit are absent. This verifies symbol materialization and byte initialization for these objects, not full source correctness.

The same output still has C2440 conversions at `FUN_140006690.cpp:39:51` and `:40:52`, where `re::subpiece::Result` is assigned to `EXCEPTION::RECORD*` and `PVOID`. Its generated header currently declares `void FUN_140006690();` while the `.cpp` definition takes 11 parameters; the two callers still produce C2660 diagnostics for 11 and 4 arguments. The header/prototype mismatch and remaining expression typing are not resolved by the byte-object materialization.

From `C:\RE\projects\test_analyzers_integration_no_pdb`, the exact `cmd.exe /d /c recode\build\build_materialized_sources.bat` command exited 1 after 13.390 seconds. The manifest at `recode\build\materialized_sources.json` selected `all`, included all headers, and had no path rules; CMake confirmed 717 read-only source/header files were selected. MSVC emitted **132 errors across 67 function translation units** and **177 warnings**. There were no header errors. Warnings are reported separately and are not counted as errors. The full captured build output was reconciled into the table below; the temporary 185,362-byte log was removed after reconciliation.

| Compiler code | Current | Previous run (144/70) | Change |
| --- | ---: | ---: | ---: |
| C2065 | 3 | 12 | -9 |
| C2440 | 55 | 53 | +2 |
| C2446 | 23 | 23 | 0 |
| C2593 | 0 | 2 | -2 |
| C2660 | 35 | 37 | -2 |
| C2664 | 16 | 17 | -1 |
| **Total errors** | **132** | **144** | **-12** |

The remaining 132 diagnostics are grouped by exact MSVC message below. Paths are relative to the generated project's `recode/` directory; locations are line and column.

| Code | Exact MSVC message | Count | Locations |
| --- | --- | ---: | --- |
| `C2065` | `'heap_graph_published': undeclared identifier` | 1 | `functions/FUN_140001550/FUN_140001550.cpp:27:3` |
| `C2065` | `'heap_published_object': undeclared identifier` | 1 | `functions/FUN_140001500/FUN_140001500.cpp:24:3` |
| `C2065` | `'output_only_global': undeclared identifier` | 1 | `functions/FUN_1400015D0/FUN_1400015D0.cpp:10:3` |
| `C2440` | `'=': cannot convert from 'Demangler::__crt_multibyte_data *' to 'uintptr_t'` | 1 | `functions/FUN_140004384/FUN_140004384.cpp:196:29` |
| `C2440` | `'=': cannot convert from 're::subpiece::Result' to 'excpt_h::EXCEPTION::RECORD *'` | 1 | `functions/FUN_140006690/FUN_140006690.cpp:39:51` |
| `C2440` | `'=': cannot convert from 're::subpiece::Result' to 'winnt_h::PVOID'` | 1 | `functions/FUN_140006690/FUN_140006690.cpp:40:52` |
| `C2440` | `'=': cannot convert from 'uintptr_t' to 'int8 *'` | 2 | `functions/FUN_140009A08/FUN_140009A08.cpp:32:26`; `functions/FUN_140009A08/FUN_140009A08.cpp:33:17` |
| `C2440` | `'=': cannot convert from 'uintptr_t' to 're::array<undefined1,32> *'` | 2 | `functions/FUN_140003E08/FUN_140003E08.cpp:44:15`; `functions/FUN_140003E08/FUN_140003E08.cpp:80:15` |
| `C2440` | `'=': cannot convert from 'undefined8 [4]' to 'uintptr_t'` | 1 | `functions/FUN_140008D50/FUN_140008D50.cpp:54:21` |
| `C2440` | `'=': cannot convert from 'void *' to 'uintptr_t'` | 2 | `functions/FUN_140009708/FUN_140009708.cpp:31:31`; `functions/FUN_140009708/FUN_140009708.cpp:35:33` |
| `C2440` | `'=': cannot convert from 'void_t' to 'basetsd_h::INT_PTR'` | 1 | `functions/FUN_140003C30/FUN_140003C30.cpp:27:24` |
| `C2440` | `'=': cannot convert from 'void_t' to 'int8'` | 4 | `functions/FUN_140002B38/FUN_140002B38.cpp:25:36`; `functions/FUN_140002E24/FUN_140002E24.cpp:23:26`; `functions/FUN_140004FD0/FUN_140004FD0.cpp:17:26`; `functions/FUN_140005004/FUN_140005004.cpp:17:26` |
| `C2440` | `'=': cannot convert from 'void_t' to 'uint8'` | 5 | `functions/FUN_140005500/FUN_140005500.cpp:53:24`; `functions/FUN_140005500/FUN_140005500.cpp:101:26`; `functions/FUN_140005500/FUN_140005500.cpp:155:36`; `functions/FUN_140005500/FUN_140005500.cpp:162:34`; `functions/FUN_140005500/FUN_140005500.cpp:188:30` |
| `C2440` | `'=': cannot convert from 'void_t' to 'undefined8'` | 23 | `functions/FUN_140001C30/FUN_140001C30.cpp:93:36`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:27:24`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:31:28`; `functions/FUN_140003CB0/FUN_140003CB0.cpp:30:26`; `functions/FUN_140004D44/FUN_140004D44.cpp:55:24`; `functions/FUN_140004D44/FUN_140004D44.cpp:98:26`; `functions/FUN_1400052B0/FUN_1400052B0.cpp:18:26`; `functions/FUN_140005500/FUN_140005500.cpp:94:26`; `functions/FUN_140005500/FUN_140005500.cpp:142:32`; `functions/FUN_1400063F4/FUN_1400063F4.cpp:14:24`; `functions/FUN_140006420/FUN_140006420.cpp:22:24`; `functions/FUN_140006484/FUN_140006484.cpp:26:24`; `functions/FUN_140006550/FUN_140006550.cpp:25:24`; `functions/FUN_140007104/FUN_140007104.cpp:36:35`; `functions/FUN_140007104/FUN_140007104.cpp:39:59`; `functions/FUN_14000868C/FUN_14000868C.cpp:21:24`; `functions/FUN_140008AD0/FUN_140008AD0.cpp:15:24`; `functions/FUN_140008B80/FUN_140008B80.cpp:15:24`; `functions/FUN_140009170/FUN_140009170.cpp:31:30`; `functions/FUN_140009170/FUN_140009170.cpp:47:35`; `functions/FUN_140009170/FUN_140009170.cpp:53:30`; `functions/FUN_14000A1BC/FUN_14000A1BC.cpp:223:26`; `functions/FUN_14000A874/FUN_14000A874.cpp:66:26` |
| `C2440` | `'=': cannot convert from 'winnt_h::HANDLE' to 'uintptr_t'` | 3 | `functions/FUN_140005400/FUN_140005400.cpp:17:47`; `functions/FUN_14000B21C/FUN_14000B21C.cpp:21:35`; `functions/FUN_14000B28C/FUN_14000B28C.cpp:29:35` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'code (__cdecl *)'` | 3 | `functions/FUN_140008AD0/FUN_140008AD0.cpp:13:12`; `functions/FUN_140008B20/FUN_140008B20.cpp:12:12`; `functions/FUN_140008B80/FUN_140008B80.cpp:13:12` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'Demangler::acrt::ptd *'` | 4 | `functions/FUN_140002E68/FUN_140002E68.cpp:33:16`; `functions/FUN_140002E68/FUN_140002E68.cpp:48:16`; `functions/FUN_140002EF8/FUN_140002EF8.cpp:23:14`; `functions/FUN_1400046AC/FUN_1400046AC.cpp:26:14` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'void_t *'` | 1 | `functions/FUN_14000828C/FUN_14000828C.cpp:51:12` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'WinDef_h::LPVOID'` | 1 | `functions/FUN_140007104/FUN_140007104.cpp:32:14` |
| `C2446` | `'!=': no conversion from 'uintptr_t' to 'WinDef_h::LPVOID'` | 19 | `functions/FUN_140002DA0/FUN_140002DA0.cpp:23:18`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:29:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:32:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:35:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:38:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:41:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:44:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:47:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:50:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:53:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:56:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:59:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:62:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:65:47`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:21:36`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:24:38`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:27:38`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:30:40`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:33:40` |
| `C2446` | `'!=': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 1 | `functions/FUN_14000B21C/FUN_14000B21C.cpp:24:24` |
| `C2446` | `'<': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 2 | `functions/FUN_14000B270/FUN_14000B270.cpp:17:21`; `functions/FUN_14000B28C/FUN_14000B28C.cpp:25:23` |
| `C2446` | `'==': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 1 | `functions/FUN_14000B21C/FUN_14000B21C.cpp:19:21` |
| `C2660` | `'_CallSettingFrame': function does not take 3 arguments` | 2 | `functions/FUN_14000828C/FUN_14000828C.cpp:51:21`; `functions/FUN_140008500/FUN_140008500.cpp:60:7` |
| `C2660` | `'_NLG_Notify': function does not take 2 arguments` | 2 | `functions/FUN_140008AD0/FUN_140008AD0.cpp:13:20`; `functions/FUN_140008B20/FUN_140008B20.cpp:12:20` |
| `C2660` | `'_NLG_Notify': function does not take 3 arguments` | 5 | `functions/FUN_140006144/FUN_140006144.cpp:69:9`; `functions/FUN_140008AD0/FUN_140008AD0.cpp:16:3`; `functions/FUN_140008B50/FUN_140008B50.cpp:9:3`; `functions/FUN_140008B80/FUN_140008B80.cpp:13:20`; `functions/FUN_140008B80/FUN_140008B80.cpp:16:3` |
| `C2660` | `'acrt::LCMapStringA': function does not take 4 arguments` | 2 | `functions/FUN_14000418C/FUN_14000418C.cpp:105:11`; `functions/FUN_14000418C/FUN_14000418C.cpp:108:11` |
| `C2660` | `'FUN_140002b20': function does not take 1 arguments` | 1 | `functions/FUN_140002200/FUN_140002200.cpp:44:5` |
| `C2660` | `'FUN_140003104': function does not take 2 arguments` | 1 | `functions/FUN_14000327C/FUN_14000327C.cpp:9:3` |
| `C2660` | `'FUN_140003ca0': function does not take 2 arguments` | 4 | `functions/FUN_140002CE8/FUN_140002CE8.cpp:27:11`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:31:15`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:33:9`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:44:5` |
| `C2660` | `'FUN_140003ca8': function does not take 3 arguments` | 1 | `functions/FUN_140009708/FUN_140009708.cpp:45:5` |
| `C2660` | `'FUN_140003cb0': function does not take 4 arguments` | 3 | `functions/FUN_140005500/FUN_140005500.cpp:101:13`; `functions/FUN_140005500/FUN_140005500.cpp:142:19`; `functions/FUN_140005500/FUN_140005500.cpp:188:17` |
| `C2660` | `'FUN_140006690': function does not take 11 arguments` | 1 | `functions/FUN_140007618/FUN_140007618.cpp:33:3` |
| `C2660` | `'FUN_140006690': function does not take 4 arguments` | 1 | `functions/FUN_1400076EC/FUN_1400076EC.cpp:217:11` |
| `C2660` | `'FUN_140008f40': function does not take 1 arguments` | 1 | `functions/FUN_1400026B8/FUN_1400026B8.cpp:68:5` |
| `C2660` | `'FUN_140009cac': function does not take 1 arguments` | 1 | `functions/FUN_140009828/FUN_140009828.cpp:25:3` |
| `C2660` | `'FUN_14000b3e0': function does not take 1 arguments` | 4 | `functions/FUN_140003218/FUN_140003218.cpp:24:5`; `functions/FUN_140003300/FUN_140003300.cpp:141:7`; `functions/FUN_1400050C4/FUN_1400050C4.cpp:47:11`; `functions/FUN_1400052B0/FUN_1400052B0.cpp:18:13` |
| `C2660` | `'FUN_14000b3e0': function does not take 2 arguments` | 3 | `functions/FUN_140003300/FUN_140003300.cpp:138:7`; `functions/FUN_140003C30/FUN_140003C30.cpp:27:11`; `functions/FUN_140003DA4/FUN_140003DA4.cpp:28:5` |
| `C2660` | `'FUN_14000b3e0': function does not take 3 arguments` | 1 | `functions/FUN_140003044/FUN_140003044.cpp:28:7` |
| `C2660` | `'FUN_14000b3e0': function does not take 5 arguments` | 1 | `functions/FUN_1400028C4/FUN_1400028C4.cpp:31:3` |
| `C2660` | `'FUN_14000b3e0': function does not take 9 arguments` | 1 | `functions/FUN_140003CB0/FUN_140003CB0.cpp:34:5` |
| `C2664` | `'re::array<undefined1,32> *FUN_140005c80(re::array<undefined1,32> *,uint1,uint8)': cannot convert argument 1 from 'uintptr_t' to 're::array<undefined1,32> *'` | 2 | `functions/FUN_140003E08/FUN_140003E08.cpp:40:7`; `functions/FUN_140003E08/FUN_140003E08.cpp:113:5` |
| `C2664` | `'size_t _msize_base(void *) noexcept': cannot convert argument 1 from 'int8' to 'void *'` | 1 | `functions/FUN_1400059D0/FUN_1400059D0.cpp:23:15` |
| `C2664` | `'undefined1 **_updatetlocinfoEx_nolock(int8 *,undefined1 **)': cannot convert argument 2 from 'uintptr_t' to 'undefined1 **'` | 1 | `functions/FUN_14000396C/FUN_14000396C.cpp:27:15` |
| `C2664` | `'void_t acrt::locale::free_lc_time_if_unreferenced(undefined8 *)': cannot convert argument 1 from 'WinDef_h::LPVOID' to 'undefined8 *'` | 1 | `functions/FUN_1400036C4/FUN_1400036C4.cpp:40:17` |
| `C2664` | `'void_t FUN_1400035e0(WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'WinDef_h::LPVOID'` | 1 | `functions/FUN_140009828/FUN_140009828.cpp:34:3` |
| `C2664` | `'void_t FUN_140003e08(undefined8,int4 *,undefined8 *,int4 *)': cannot convert argument 2 from 'undefined4 [2]' to 'int4 *'` | 1 | `functions/FUN_140004384/FUN_140004384.cpp:194:11` |
| `C2664` | `'void_t FUN_14000889c(undefined8,code (__cdecl *),undefined8)': cannot convert argument 2 from 'void_t *' to 'code (__cdecl *)'` | 1 | `functions/FUN_140007558/FUN_140007558.cpp:35:5` |
| `C2664` | `'WinDef_h::BOOL KERNEL32_DLL::CloseHandle(winnt_h::HANDLE)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `functions/FUN_14000B270/FUN_14000B270.cpp:18:19`; `functions/FUN_14000B28C/FUN_14000B28C.cpp:26:21` |
| `C2664` | `'WinDef_h::BOOL KERNEL32_DLL::HeapFree(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 1 | `functions/FUN_1400035E0/FUN_1400035E0.cpp:26:48` |
| `C2664` | `'WinDef_h::BOOL KERNEL32_DLL::WriteConsoleW(winnt_h::HANDLE,void_t *,WinDef_h::DWORD,WinDef_h::LPDWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `functions/FUN_14000B28C/FUN_14000B28C.cpp:22:25`; `functions/FUN_14000B28C/FUN_14000B28C.cpp:31:27` |
| `C2664` | `'WinDef_h::LPVOID KERNEL32_DLL::HeapAlloc(winnt_h::HANDLE,WinDef_h::DWORD,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `functions/FUN_140003560/FUN_140003560.cpp:36:30`; `functions/FUN_140004CB0/FUN_140004CB0.cpp:34:30` |
| `C2664` | `'WinDef_h::LPVOID KERNEL32_DLL::HeapReAlloc(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 1 | `functions/FUN_140005BD0/FUN_140005BD0.cpp:41:34` |

## Previous Verification: 2026-11-22 00:37 UTC (Same-Input ABI Reuse and String Address Cast)

The exact `pnpm run dev:extension:test_analyzers_integration_no_pdb` command was invoked once from `C:\RE\re-vscode`. Its shell call returned `Unknown: ChildProcess.kill`, so that return was not treated as the command's exit status. Independent evidence confirms the rebuilt executable at `C:\RE\re\build\recode-backend.exe` (19,428,864 bytes; timestamp 2026-11-22 00:27:42 UTC), the live current-tree RPC instance, and the open/ready persisted project `C:\RE\projects\test_analyzers_integration_no_pdb` (`migration-project-664758088251100`). The backend startup record reports both global logging level and component overrides sourced from `dotenv`.

Four bounded `workspace/load` pages returned 395 unique function IDs; exactly 343 were internal `FUN_140...` functions. Forced-native admission covered all 343 in five bounded batches. The latest runs for all 343 unique matching `decompile_function` tasks started after this backend launch and completed; queue pending/running/retry/failed counts were zero. Eight `taskQueue/enqueueSourceFilePage(limit=100)` calls refreshed 717 artifacts at project revision 4649 (100 each for seven pages, then 17); all eight page coordinators completed with aggregate progress 717/717 and no active or failed queue work.

The current batch reused the prior ABI exactly during same-input forced refresh and emitted an explicit C++ cast for a string address stored in an integer cell. The `FUN_14000819C` output now uses `reinterpret_cast<undefined8>("bad exception")`; its prior string-literal-to-`undefined8` C2440 is absent. A pointer fallback input is still not populated, so this run does not validate that unpopulated fallback path.

From `C:\RE\projects\test_analyzers_integration_no_pdb`, the exact `cmd.exe /d /c recode\build\build_materialized_sources.bat` command exited 1 in 10.858 seconds. `recode\build\materialized_sources.json` selected `all` with all headers and no path rules; CMake confirmed that 717 read-only source/header files were selected. The run found 144 errors in 70 function translation units, zero header errors, and 176 warnings. Warnings are reported separately and are not counted as errors.

| Run | Errors | Function units | Warnings | Change from this run |
| --- | ---: | ---: | ---: | ---: |
| Current round (same-input ABI reuse and string-address cast) | 144 | 70 | 176 | — |
| Round three, retained guarded-return source | 187 | 89 | 174 | +43 errors, +19 units |
| Retained-source baseline | 243 | 103 | Not recorded here | +99 errors, +33 units |
| Rejected IAT experiment | 260 | 110 | 169 | +116 errors, +40 units |
| Original historical baseline | 328 | 120 | Not recorded here | +184 errors, +50 units |

| Compiler code | Current | Round three | Change |
| --- | ---: | ---: | ---: |
| C2065 | 12 | 12 | 0 |
| C2440 | 53 | 60 | -7 |
| C2446 | 23 | 22 | +1 |
| C2593 | 2 | 2 | 0 |
| C2660 | 37 | 44 | -7 |
| C2664 | 17 | 47 | -30 |
| C3861 | 0 | 0 | 0 |
| **Total errors** | **144** | **187** | **-43** |

The following table accounts for all 144 errors in 58 exact `(code, message)` groups. Paths are relative to the generated project's `recode/` directory; line and column are the MSVC diagnostic coordinates.

| Code | Exact MSVC message | Count | Locations |
| --- | --- | ---: | --- |
| `C2065` | `'DAT_140010dc0': undeclared identifier` | 2 | `functions/FUN_140006690/FUN_140006690.cpp:29:58`; `functions/FUN_140006690/FUN_140006690.cpp:30:52` |
| `C2065` | `'DAT_140010dd0': undeclared identifier` | 2 | `functions/FUN_140006690/FUN_140006690.cpp:31:53`; `functions/FUN_140006690/FUN_140006690.cpp:32:59` |
| `C2065` | `'DAT_140010e20': undeclared identifier` | 1 | `functions/FUN_140006690/FUN_140006690.cpp:33:60` |
| `C2065` | `'DAT_140010e30': undeclared identifier` | 2 | `functions/FUN_140006690/FUN_140006690.cpp:34:61`; `functions/FUN_140006690/FUN_140006690.cpp:35:62` |
| `C2065` | `'DAT_140010e40': undeclared identifier` | 2 | `functions/FUN_140006690/FUN_140006690.cpp:36:62`; `functions/FUN_140006690/FUN_140006690.cpp:37:62` |
| `C2065` | `'heap_graph_published': undeclared identifier` | 1 | `functions/FUN_140001550/FUN_140001550.cpp:27:3` |
| `C2065` | `'heap_published_object': undeclared identifier` | 1 | `functions/FUN_140001500/FUN_140001500.cpp:24:3` |
| `C2065` | `'output_only_global': undeclared identifier` | 1 | `functions/FUN_1400015D0/FUN_1400015D0.cpp:10:3` |
| `C2440` | `'=': cannot convert from 'Demangler::__crt_multibyte_data *' to 'uintptr_t'` | 1 | `functions/FUN_140004384/FUN_140004384.cpp:199:29` |
| `C2440` | `'=': cannot convert from 'uintptr_t' to 'int8 *'` | 2 | `functions/FUN_140009A08/FUN_140009A08.cpp:32:26`; `functions/FUN_140009A08/FUN_140009A08.cpp:33:17` |
| `C2440` | `'=': cannot convert from 'uintptr_t' to 're::array<undefined1,32> *'` | 2 | `functions/FUN_140003E08/FUN_140003E08.cpp:44:15`; `functions/FUN_140003E08/FUN_140003E08.cpp:80:15` |
| `C2440` | `'=': cannot convert from 'undefined8 [4]' to 'uintptr_t'` | 1 | `functions/FUN_140008D50/FUN_140008D50.cpp:54:21` |
| `C2440` | `'=': cannot convert from 'void *' to 'uintptr_t'` | 2 | `functions/FUN_140009708/FUN_140009708.cpp:31:31`; `functions/FUN_140009708/FUN_140009708.cpp:35:33` |
| `C2440` | `'=': cannot convert from 'void_t' to 'basetsd_h::INT_PTR'` | 1 | `functions/FUN_140003C30/FUN_140003C30.cpp:27:24` |
| `C2440` | `'=': cannot convert from 'void_t' to 'int8'` | 4 | `functions/FUN_140002B38/FUN_140002B38.cpp:25:36`; `functions/FUN_140002E24/FUN_140002E24.cpp:23:26`; `functions/FUN_140004FD0/FUN_140004FD0.cpp:17:26`; `functions/FUN_140005004/FUN_140005004.cpp:17:26` |
| `C2440` | `'=': cannot convert from 'void_t' to 'uint8'` | 5 | `functions/FUN_140005500/FUN_140005500.cpp:53:24`; `functions/FUN_140005500/FUN_140005500.cpp:101:26`; `functions/FUN_140005500/FUN_140005500.cpp:155:36`; `functions/FUN_140005500/FUN_140005500.cpp:162:34`; `functions/FUN_140005500/FUN_140005500.cpp:188:30` |
| `C2440` | `'=': cannot convert from 'void_t' to 'undefined8'` | 23 | `functions/FUN_140001C30/FUN_140001C30.cpp:93:36`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:27:24`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:31:28`; `functions/FUN_140003CB0/FUN_140003CB0.cpp:30:26`; `functions/FUN_140004D44/FUN_140004D44.cpp:55:24`; `functions/FUN_140004D44/FUN_140004D44.cpp:98:26`; `functions/FUN_1400052B0/FUN_1400052B0.cpp:18:26`; `functions/FUN_140005500/FUN_140005500.cpp:94:26`; `functions/FUN_140005500/FUN_140005500.cpp:142:32`; `functions/FUN_1400063F4/FUN_1400063F4.cpp:14:24`; `functions/FUN_140006420/FUN_140006420.cpp:22:24`; `functions/FUN_140006484/FUN_140006484.cpp:26:24`; `functions/FUN_140006550/FUN_140006550.cpp:25:24`; `functions/FUN_140007104/FUN_140007104.cpp:36:35`; `functions/FUN_140007104/FUN_140007104.cpp:39:59`; `functions/FUN_14000868C/FUN_14000868C.cpp:21:24`; `functions/FUN_140008AD0/FUN_140008AD0.cpp:15:24`; `functions/FUN_140008B80/FUN_140008B80.cpp:15:24`; `functions/FUN_140009170/FUN_140009170.cpp:31:30`; `functions/FUN_140009170/FUN_140009170.cpp:47:35`; `functions/FUN_140009170/FUN_140009170.cpp:53:30`; `functions/FUN_14000A1BC/FUN_14000A1BC.cpp:223:26`; `functions/FUN_14000A874/FUN_14000A874.cpp:66:26` |
| `C2440` | `'=': cannot convert from 'winnt_h::HANDLE' to 'uintptr_t'` | 3 | `functions/FUN_140005400/FUN_140005400.cpp:17:47`; `functions/FUN_14000B21C/FUN_14000B21C.cpp:21:35`; `functions/FUN_14000B28C/FUN_14000B28C.cpp:29:35` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'code (__cdecl *)'` | 3 | `functions/FUN_140008AD0/FUN_140008AD0.cpp:13:12`; `functions/FUN_140008B20/FUN_140008B20.cpp:12:12`; `functions/FUN_140008B80/FUN_140008B80.cpp:13:12` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'Demangler::acrt::ptd *'` | 4 | `functions/FUN_140002E68/FUN_140002E68.cpp:33:16`; `functions/FUN_140002E68/FUN_140002E68.cpp:48:16`; `functions/FUN_140002EF8/FUN_140002EF8.cpp:23:14`; `functions/FUN_1400046AC/FUN_1400046AC.cpp:26:14` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'void_t *'` | 1 | `functions/FUN_14000828C/FUN_14000828C.cpp:51:12` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'WinDef_h::LPVOID'` | 1 | `functions/FUN_140007104/FUN_140007104.cpp:32:14` |
| `C2446` | `'!=': no conversion from 'uintptr_t' to 'WinDef_h::LPVOID'` | 19 | `functions/FUN_140002DA0/FUN_140002DA0.cpp:23:18`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:29:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:32:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:35:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:38:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:41:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:44:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:47:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:50:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:53:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:56:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:59:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:62:47`; `functions/FUN_1400049F0/FUN_1400049F0.cpp:65:47`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:21:36`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:24:38`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:27:38`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:30:40`; `functions/FUN_140004AFC/FUN_140004AFC.cpp:33:40` |
| `C2446` | `'!=': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 1 | `functions/FUN_14000B21C/FUN_14000B21C.cpp:24:24` |
| `C2446` | `'<': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 2 | `functions/FUN_14000B270/FUN_14000B270.cpp:17:21`; `functions/FUN_14000B28C/FUN_14000B28C.cpp:25:23` |
| `C2446` | `'==': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 1 | `functions/FUN_14000B21C/FUN_14000B21C.cpp:19:21` |
| `C2593` | `'operator =' is ambiguous` | 2 | `functions/FUN_140006690/FUN_140006690.cpp:29:23`; `functions/FUN_140006690/FUN_140006690.cpp:32:24` |
| `C2660` | `'_CallSettingFrame': function does not take 3 arguments` | 2 | `functions/FUN_14000828C/FUN_14000828C.cpp:51:21`; `functions/FUN_140008500/FUN_140008500.cpp:60:7` |
| `C2660` | `'_NLG_Notify': function does not take 2 arguments` | 2 | `functions/FUN_140008AD0/FUN_140008AD0.cpp:13:20`; `functions/FUN_140008B20/FUN_140008B20.cpp:12:20` |
| `C2660` | `'_NLG_Notify': function does not take 3 arguments` | 5 | `functions/FUN_140006144/FUN_140006144.cpp:69:9`; `functions/FUN_140008AD0/FUN_140008AD0.cpp:16:3`; `functions/FUN_140008B50/FUN_140008B50.cpp:9:3`; `functions/FUN_140008B80/FUN_140008B80.cpp:13:20`; `functions/FUN_140008B80/FUN_140008B80.cpp:16:3` |
| `C2660` | `'acrt::LCMapStringA': function does not take 4 arguments` | 2 | `functions/FUN_14000418C/FUN_14000418C.cpp:105:11`; `functions/FUN_14000418C/FUN_14000418C.cpp:108:11` |
| `C2660` | `'FUN_140002b20': function does not take 1 arguments` | 1 | `functions/FUN_140002200/FUN_140002200.cpp:44:5` |
| `C2660` | `'FUN_140003104': function does not take 2 arguments` | 1 | `functions/FUN_14000327C/FUN_14000327C.cpp:9:3` |
| `C2660` | `'FUN_140003ca0': function does not take 2 arguments` | 4 | `functions/FUN_140002CE8/FUN_140002CE8.cpp:27:11`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:31:15`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:33:9`; `functions/FUN_140002CE8/FUN_140002CE8.cpp:44:5` |
| `C2660` | `'FUN_140003ca8': function does not take 3 arguments` | 1 | `functions/FUN_140009708/FUN_140009708.cpp:45:5` |
| `C2660` | `'FUN_140003cb0': function does not take 4 arguments` | 3 | `functions/FUN_140005500/FUN_140005500.cpp:101:13`; `functions/FUN_140005500/FUN_140005500.cpp:142:19`; `functions/FUN_140005500/FUN_140005500.cpp:188:17` |
| `C2660` | `'FUN_140006690': function does not take 4 arguments` | 1 | `functions/FUN_1400076EC/FUN_1400076EC.cpp:217:11` |
| `C2660` | `'FUN_140008f40': function does not take 1 arguments` | 1 | `functions/FUN_1400026B8/FUN_1400026B8.cpp:68:5` |
| `C2660` | `'FUN_1400090ac': function does not take 2 arguments` | 3 | `functions/FUN_140008204/FUN_140008204.cpp:14:5`; `functions/FUN_140008248/FUN_140008248.cpp:14:5`; `functions/FUN_140008FB0/FUN_140008FB0.cpp:12:5` |
| `C2660` | `'FUN_140009cac': function does not take 1 arguments` | 1 | `functions/FUN_140009828/FUN_140009828.cpp:25:3` |
| `C2660` | `'FUN_14000b3e0': function does not take 1 arguments` | 4 | `functions/FUN_140003218/FUN_140003218.cpp:24:5`; `functions/FUN_140003300/FUN_140003300.cpp:141:7`; `functions/FUN_1400050C4/FUN_1400050C4.cpp:47:11`; `functions/FUN_1400052B0/FUN_1400052B0.cpp:18:13` |
| `C2660` | `'FUN_14000b3e0': function does not take 2 arguments` | 3 | `functions/FUN_140003300/FUN_140003300.cpp:138:7`; `functions/FUN_140003C30/FUN_140003C30.cpp:27:11`; `functions/FUN_140003DA4/FUN_140003DA4.cpp:28:5` |
| `C2660` | `'FUN_14000b3e0': function does not take 3 arguments` | 1 | `functions/FUN_140003044/FUN_140003044.cpp:28:7` |
| `C2660` | `'FUN_14000b3e0': function does not take 5 arguments` | 1 | `functions/FUN_1400028C4/FUN_1400028C4.cpp:31:3` |
| `C2660` | `'FUN_14000b3e0': function does not take 9 arguments` | 1 | `functions/FUN_140003CB0/FUN_140003CB0.cpp:34:5` |
| `C2664` | `'re::array<undefined1,32> *FUN_140005c80(re::array<undefined1,32> *,uint1,uint8)': cannot convert argument 1 from 'uintptr_t' to 're::array<undefined1,32> *'` | 2 | `functions/FUN_140003E08/FUN_140003E08.cpp:40:7`; `functions/FUN_140003E08/FUN_140003E08.cpp:113:5` |
| `C2664` | `'size_t _msize_base(void *) noexcept': cannot convert argument 1 from 'int8' to 'void *'` | 1 | `functions/FUN_1400059D0/FUN_1400059D0.cpp:23:15` |
| `C2664` | `'undefined1 **_updatetlocinfoEx_nolock(int8 *,undefined1 **)': cannot convert argument 2 from 'uintptr_t' to 'undefined1 **'` | 1 | `functions/FUN_14000396C/FUN_14000396C.cpp:27:15` |
| `C2664` | `'void_t acrt::locale::free_time(undefined8 *)': cannot convert argument 1 from 'int8' to 'undefined8 *'` | 1 | `functions/FUN_140003864/FUN_140003864.cpp:15:19` |
| `C2664` | `'void_t FUN_1400035e0(WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'WinDef_h::LPVOID'` | 1 | `functions/FUN_140009828/FUN_140009828.cpp:34:3` |
| `C2664` | `'void_t FUN_14000889c(undefined8,code (__cdecl *),undefined8)': cannot convert argument 2 from 'void_t *' to 'code (__cdecl *)'` | 1 | `functions/FUN_140007558/FUN_140007558.cpp:35:5` |
| `C2664` | `'void_t FUN_14000996c(undefined8,int8 *,undefined8 *,int8 *)': cannot convert argument 2 from 'undefined8 *' to 'int8 *'` | 1 | `functions/FUN_140009A08/FUN_140009A08.cpp:43:9` |
| `C2664` | `'void_t operator__2(undefined8,int4 *,undefined8 *,int4 *)': cannot convert argument 3 from 'undefined8' to 'undefined8 *'` | 1 | `functions/FUN_140003104/FUN_140003104.cpp:52:3` |
| `C2664` | `'WinDef_h::BOOL KERNEL32_DLL::CloseHandle(winnt_h::HANDLE)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `functions/FUN_14000B270/FUN_14000B270.cpp:18:19`; `functions/FUN_14000B28C/FUN_14000B28C.cpp:26:21` |
| `C2664` | `'WinDef_h::BOOL KERNEL32_DLL::HeapFree(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 1 | `functions/FUN_1400035E0/FUN_1400035E0.cpp:26:48` |
| `C2664` | `'WinDef_h::BOOL KERNEL32_DLL::WriteConsoleW(winnt_h::HANDLE,void_t *,WinDef_h::DWORD,WinDef_h::LPDWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `functions/FUN_14000B28C/FUN_14000B28C.cpp:22:25`; `functions/FUN_14000B28C/FUN_14000B28C.cpp:31:27` |
| `C2664` | `'WinDef_h::LPVOID KERNEL32_DLL::HeapAlloc(winnt_h::HANDLE,WinDef_h::DWORD,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `functions/FUN_140003560/FUN_140003560.cpp:36:30`; `functions/FUN_140004CB0/FUN_140004CB0.cpp:34:30` |
| `C2664` | `'WinDef_h::LPVOID KERNEL32_DLL::HeapReAlloc(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 1 | `functions/FUN_140005BD0/FUN_140005BD0.cpp:41:34` |

## Previous Verification: 2026-11-21 22:20 UTC (Retained Guarded-Return Fix)

The exact profile rebuilt and launched the backend after the retained `services/decompiler/src/interface_actions.cppm` guarded-return correction; the IAT experiment in `services/decompiler/decompiler_service.cppm` has no current diff. The full refresh restored `FUN_140003C8C` and `FUN_140003CA0` to their original `void_t(void)` unverified-call materialization, confirming the rejected typed-IAT output did not persist. The generated guarded-return wrappers now preserve their successful pointer-valued call results. From `C:\RE\projects\test_analyzers_integration_no_pdb`, `cmd.exe /d /c recode\build\build_materialized_sources.bat` exited 1 after 9.824 seconds; 717 manifest-selected artifacts were compiled, with zero header errors. This result is not a compile-success claim.

| Compiler code | Diagnostics |
| --- | ---: |
| C2065 | 12 |
| C2440 | 60 |
| C2446 | 22 |
| C2593 | 2 |
| C2660 | 44 |
| C2664 | 47 |
| C3861 | 0 |
| **Total** | **187** |

There were **174 warnings**. The following table contains all 187 errors grouped into 90 exact `(code, message)` groups. Paths and locations are relative to the project's `recode/` directory.

| Code | Exact MSVC message | Count | Locations |
| --- | --- | ---: | --- |
| `C2065` | `'DAT_140010dc0': undeclared identifier` | 2 | `functions/FUN_140006690/FUN_140006690.cpp:29:58; functions/FUN_140006690/FUN_140006690.cpp:30:52` |
| `C2065` | `'DAT_140010dd0': undeclared identifier` | 2 | `functions/FUN_140006690/FUN_140006690.cpp:31:53; functions/FUN_140006690/FUN_140006690.cpp:32:59` |
| `C2065` | `'DAT_140010e20': undeclared identifier` | 1 | `functions/FUN_140006690/FUN_140006690.cpp:33:60` |
| `C2065` | `'DAT_140010e30': undeclared identifier` | 2 | `functions/FUN_140006690/FUN_140006690.cpp:34:61; functions/FUN_140006690/FUN_140006690.cpp:35:62` |
| `C2065` | `'DAT_140010e40': undeclared identifier` | 2 | `functions/FUN_140006690/FUN_140006690.cpp:36:62; functions/FUN_140006690/FUN_140006690.cpp:37:62` |
| `C2065` | `'heap_graph_published': undeclared identifier` | 1 | `functions/FUN_140001550/FUN_140001550.cpp:27:3` |
| `C2065` | `'heap_published_object': undeclared identifier` | 1 | `functions/FUN_140001500/FUN_140001500.cpp:24:3` |
| `C2065` | `'output_only_global': undeclared identifier` | 1 | `functions/FUN_1400015D0/FUN_1400015D0.cpp:10:3` |
| `C2440` | `'=': cannot convert from 'const char [14]' to 'undefined8'` | 1 | `functions/FUN_14000819C/FUN_14000819C.cpp:10:16` |
| `C2440` | `'=': cannot convert from 'Demangler::__crt_multibyte_data *' to 'uintptr_t'` | 1 | `functions/FUN_140004384/FUN_140004384.cpp:196:29` |
| `C2440` | `'=': cannot convert from 'uintptr_t' to 'int8 *'` | 2 | `functions/FUN_140009A08/FUN_140009A08.cpp:32:26; functions/FUN_140009A08/FUN_140009A08.cpp:33:17` |
| `C2440` | `'=': cannot convert from 'uintptr_t' to 're::array<undefined1,32> *'` | 2 | `functions/FUN_140003E08/FUN_140003E08.cpp:44:15; functions/FUN_140003E08/FUN_140003E08.cpp:80:15` |
| `C2440` | `'=': cannot convert from 'undefined8 [4]' to 'uintptr_t'` | 1 | `functions/FUN_140008D50/FUN_140008D50.cpp:54:21` |
| `C2440` | `'=': cannot convert from 'void *' to 'uintptr_t'` | 2 | `functions/FUN_140009708/FUN_140009708.cpp:31:31; functions/FUN_140009708/FUN_140009708.cpp:35:33` |
| `C2440` | `'=': cannot convert from 'void_t' to 'basetsd_h::INT_PTR'` | 1 | `functions/FUN_140003C30/FUN_140003C30.cpp:27:24` |
| `C2440` | `'=': cannot convert from 'void_t' to 'int4'` | 7 | `functions/FUN_140002CE8/FUN_140002CE8.cpp:27:24; functions/FUN_140002CE8/FUN_140002CE8.cpp:31:28; functions/FUN_1400063F4/FUN_1400063F4.cpp:14:24; functions/FUN_140006420/FUN_140006420.cpp:21:24; functions/FUN_140006484/FUN_140006484.cpp:26:24; functions/FUN_140006550/FUN_140006550.cpp:24:24; functions/FUN_140009170/FUN_140009170.cpp:31:30` |
| `C2440` | `'=': cannot convert from 'void_t' to 'int8'` | 4 | `functions/FUN_140002B38/FUN_140002B38.cpp:25:36; functions/FUN_140002E24/FUN_140002E24.cpp:23:26; functions/FUN_140004FD0/FUN_140004FD0.cpp:17:26; functions/FUN_140005004/FUN_140005004.cpp:17:26` |
| `C2440` | `'=': cannot convert from 'void_t' to 'uint4'` | 2 | `functions/FUN_140005500/FUN_140005500.cpp:156:36; functions/FUN_140005500/FUN_140005500.cpp:162:34` |
| `C2440` | `'=': cannot convert from 'void_t' to 'uint8'` | 3 | `functions/FUN_140005500/FUN_140005500.cpp:54:24; functions/FUN_140005500/FUN_140005500.cpp:102:26; functions/FUN_140005500/FUN_140005500.cpp:187:30` |
| `C2440` | `'=': cannot convert from 'void_t' to 'undefined8'` | 15 | `functions/FUN_140001C30/FUN_140001C30.cpp:93:36; functions/FUN_140004D44/FUN_140004D44.cpp:55:24; functions/FUN_140004D44/FUN_140004D44.cpp:98:26; functions/FUN_1400052B0/FUN_1400052B0.cpp:18:26; functions/FUN_140005500/FUN_140005500.cpp:95:26; functions/FUN_140005500/FUN_140005500.cpp:143:32; functions/FUN_140007104/FUN_140007104.cpp:36:35; functions/FUN_140007104/FUN_140007104.cpp:39:59; functions/FUN_14000868C/FUN_14000868C.cpp:21:24; functions/FUN_140008AD0/FUN_140008AD0.cpp:15:24; functions/FUN_140008B80/FUN_140008B80.cpp:15:24; functions/FUN_140009170/FUN_140009170.cpp:45:35; functions/FUN_140009170/FUN_140009170.cpp:51:30; functions/FUN_14000A1BC/FUN_14000A1BC.cpp:223:26; functions/FUN_14000A874/FUN_14000A874.cpp:66:26` |
| `C2440` | `'=': cannot convert from 'void_t' to 'winnt_h::LCID'` | 1 | `functions/FUN_140003CB0/FUN_140003CB0.cpp:30:27` |
| `C2440` | `'=': cannot convert from 'WinDef_h::LPVOID' to 'int8'` | 6 | `functions/FUN_14000607C/FUN_14000607C.cpp:12:24; functions/FUN_140006390/FUN_140006390.cpp:18:26; functions/FUN_140006794/FUN_140006794.cpp:13:24; functions/FUN_140006794/FUN_140006794.cpp:15:26; functions/FUN_140006794/FUN_140006794.cpp:22:24; functions/FUN_140006838/FUN_140006838.cpp:11:24` |
| `C2440` | `'=': cannot convert from 'winnt_h::HANDLE' to 'uintptr_t'` | 3 | `functions/FUN_140005400/FUN_140005400.cpp:17:47; functions/FUN_14000B21C/FUN_14000B21C.cpp:21:35; functions/FUN_14000B28C/FUN_14000B28C.cpp:29:35` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'code (__cdecl *)'` | 3 | `functions/FUN_140008AD0/FUN_140008AD0.cpp:13:12; functions/FUN_140008B20/FUN_140008B20.cpp:12:12; functions/FUN_140008B80/FUN_140008B80.cpp:13:12` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'Demangler::acrt::ptd *'` | 4 | `functions/FUN_140002E68/FUN_140002E68.cpp:33:16; functions/FUN_140002E68/FUN_140002E68.cpp:48:16; functions/FUN_140002EF8/FUN_140002EF8.cpp:23:14; functions/FUN_1400046AC/FUN_1400046AC.cpp:26:14` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'void_t *'` | 1 | `functions/FUN_14000828C/FUN_14000828C.cpp:51:12` |
| `C2440` | `'type cast': cannot convert from 'void_t' to 'WinDef_h::LPVOID'` | 1 | `functions/FUN_140007104/FUN_140007104.cpp:32:14` |
| `C2446` | `'!=': no conversion from 'uintptr_t' to 'WinDef_h::LPVOID'` | 18 | `functions/FUN_1400049F0/FUN_1400049F0.cpp:29:47; functions/FUN_1400049F0/FUN_1400049F0.cpp:32:47; functions/FUN_1400049F0/FUN_1400049F0.cpp:35:47; functions/FUN_1400049F0/FUN_1400049F0.cpp:38:47; functions/FUN_1400049F0/FUN_1400049F0.cpp:41:47; functions/FUN_1400049F0/FUN_1400049F0.cpp:44:47; functions/FUN_1400049F0/FUN_1400049F0.cpp:47:47; functions/FUN_1400049F0/FUN_1400049F0.cpp:50:47; functions/FUN_1400049F0/FUN_1400049F0.cpp:53:47; functions/FUN_1400049F0/FUN_1400049F0.cpp:56:47; functions/FUN_1400049F0/FUN_1400049F0.cpp:59:47; functions/FUN_1400049F0/FUN_1400049F0.cpp:62:47; functions/FUN_1400049F0/FUN_1400049F0.cpp:65:47; functions/FUN_140004AFC/FUN_140004AFC.cpp:21:36; functions/FUN_140004AFC/FUN_140004AFC.cpp:24:38; functions/FUN_140004AFC/FUN_140004AFC.cpp:27:38; functions/FUN_140004AFC/FUN_140004AFC.cpp:30:40; functions/FUN_140004AFC/FUN_140004AFC.cpp:33:40` |
| `C2446` | `'!=': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 1 | `functions/FUN_14000B21C/FUN_14000B21C.cpp:24:24` |
| `C2446` | `'<': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 2 | `functions/FUN_14000B270/FUN_14000B270.cpp:17:21; functions/FUN_14000B28C/FUN_14000B28C.cpp:25:23` |
| `C2446` | `'==': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 1 | `functions/FUN_14000B21C/FUN_14000B21C.cpp:19:21` |
| `C2593` | `'operator =' is ambiguous` | 2 | `functions/FUN_140006690/FUN_140006690.cpp:29:23; functions/FUN_140006690/FUN_140006690.cpp:32:24` |
| `C2660` | `'__std_exception_copy': function does not take 1 arguments` | 1 | `functions/FUN_140008160/FUN_140008160.cpp:13:3` |
| `C2660` | `'_CallSettingFrame': function does not take 3 arguments` | 2 | `functions/FUN_14000828C/FUN_14000828C.cpp:51:21; functions/FUN_140008500/FUN_140008500.cpp:60:7` |
| `C2660` | `'_NLG_Notify': function does not take 2 arguments` | 2 | `functions/FUN_140008AD0/FUN_140008AD0.cpp:13:20; functions/FUN_140008B20/FUN_140008B20.cpp:12:20` |
| `C2660` | `'_NLG_Notify': function does not take 3 arguments` | 5 | `functions/FUN_140006144/FUN_140006144.cpp:69:9; functions/FUN_140008AD0/FUN_140008AD0.cpp:16:3; functions/FUN_140008B50/FUN_140008B50.cpp:9:3; functions/FUN_140008B80/FUN_140008B80.cpp:13:20; functions/FUN_140008B80/FUN_140008B80.cpp:16:3` |
| `C2660` | `'acrt::free_locale': function does not take 0 arguments` | 1 | `functions/FUN_140002DA0/FUN_140002DA0.cpp:23:13` |
| `C2660` | `'acrt::LCMapStringA': function does not take 4 arguments` | 2 | `functions/FUN_14000418C/FUN_14000418C.cpp:105:11; functions/FUN_14000418C/FUN_14000418C.cpp:108:11` |
| `C2660` | `'acrt::locale::free_time': function does not take 0 arguments` | 1 | `functions/FUN_140003864/FUN_140003864.cpp:15:19` |
| `C2660` | `'FUN_140001fe0': function does not take 0 arguments` | 1 | `functions/FUN_140002050/FUN_140002050.cpp:11:3` |
| `C2660` | `'FUN_140002b20': function does not take 1 arguments` | 1 | `functions/FUN_140002200/FUN_140002200.cpp:44:5` |
| `C2660` | `'FUN_140003104': function does not take 2 arguments` | 1 | `functions/FUN_14000327C/FUN_14000327C.cpp:9:3` |
| `C2660` | `'FUN_140003ca0': function does not take 2 arguments` | 4 | `functions/FUN_140002CE8/FUN_140002CE8.cpp:27:11; functions/FUN_140002CE8/FUN_140002CE8.cpp:31:15; functions/FUN_140002CE8/FUN_140002CE8.cpp:33:9; functions/FUN_140002CE8/FUN_140002CE8.cpp:44:5` |
| `C2660` | `'FUN_140003ca8': function does not take 3 arguments` | 1 | `functions/FUN_140009708/FUN_140009708.cpp:45:5` |
| `C2660` | `'FUN_140003cb0': function does not take 4 arguments` | 3 | `functions/FUN_140005500/FUN_140005500.cpp:102:13; functions/FUN_140005500/FUN_140005500.cpp:143:19; functions/FUN_140005500/FUN_140005500.cpp:187:17` |
| `C2660` | `'FUN_140006690': function does not take 4 arguments` | 1 | `functions/FUN_1400076EC/FUN_1400076EC.cpp:217:11` |
| `C2660` | `'FUN_1400072e8': function does not take 1 arguments` | 1 | `functions/FUN_140006484/FUN_140006484.cpp:26:11` |
| `C2660` | `'FUN_140008f40': function does not take 1 arguments` | 1 | `functions/FUN_1400026B8/FUN_1400026B8.cpp:68:5` |
| `C2660` | `'FUN_1400090ac': function does not take 2 arguments` | 3 | `functions/FUN_140008204/FUN_140008204.cpp:14:5; functions/FUN_140008248/FUN_140008248.cpp:14:5; functions/FUN_140008FB0/FUN_140008FB0.cpp:12:5` |
| `C2660` | `'FUN_1400090d0': function does not take 0 arguments` | 1 | `functions/FUN_1400090B4/FUN_1400090B4.cpp:9:3` |
| `C2660` | `'FUN_140009884': function does not take 0 arguments` | 1 | `functions/FUN_140009EE0/FUN_140009EE0.cpp:23:7` |
| `C2660` | `'FUN_140009cac': function does not take 1 arguments` | 1 | `functions/FUN_140009828/FUN_140009828.cpp:25:3` |
| `C2660` | `'FUN_14000b3e0': function does not take 1 arguments` | 4 | `functions/FUN_140003218/FUN_140003218.cpp:24:5; functions/FUN_140003300/FUN_140003300.cpp:141:7; functions/FUN_1400050C4/FUN_1400050C4.cpp:47:11; functions/FUN_1400052B0/FUN_1400052B0.cpp:18:13` |
| `C2660` | `'FUN_14000b3e0': function does not take 2 arguments` | 3 | `functions/FUN_140003300/FUN_140003300.cpp:138:7; functions/FUN_140003C30/FUN_140003C30.cpp:27:11; functions/FUN_140003DA4/FUN_140003DA4.cpp:28:5` |
| `C2660` | `'FUN_14000b3e0': function does not take 3 arguments` | 1 | `functions/FUN_140003044/FUN_140003044.cpp:28:7` |
| `C2660` | `'FUN_14000b3e0': function does not take 5 arguments` | 1 | `functions/FUN_1400028C4/FUN_1400028C4.cpp:31:3` |
| `C2660` | `'FUN_14000b3e0': function does not take 9 arguments` | 1 | `functions/FUN_140003CB0/FUN_140003CB0.cpp:34:5` |
| `C2664` | `'re::array<undefined1,32> *FUN_140005c80(re::array<undefined1,32> *,uint1,uint8)': cannot convert argument 1 from 'uintptr_t' to 're::array<undefined1,32> *'` | 2 | `functions/FUN_140003E08/FUN_140003E08.cpp:40:7; functions/FUN_140003E08/FUN_140003E08.cpp:113:5` |
| `C2664` | `'size_t _msize_base(void *) noexcept': cannot convert argument 1 from 'int8' to 'void *'` | 1 | `functions/FUN_1400059D0/FUN_1400059D0.cpp:23:15` |
| `C2664` | `'undefined1 **_updatetlocinfoEx_nolock(int8 *,undefined1 **)': cannot convert argument 2 from 'uintptr_t' to 'undefined1 **'` | 1 | `functions/FUN_14000396C/FUN_14000396C.cpp:27:15` |
| `C2664` | `'void_t __except_validate_context_record(int8)': cannot convert argument 1 from 'excpt_h::_CONTEXT *' to 'int8'` | 1 | `functions/FUN_140007F20/FUN_140007F20.cpp:36:3` |
| `C2664` | `'void_t acrt::locale::free_lc_time_if_unreferenced(WinDef_h::LPVOID)': cannot convert argument 1 from 'undefined8' to 'WinDef_h::LPVOID'` | 1 | `functions/FUN_1400036C4/FUN_1400036C4.cpp:40:17` |
| `C2664` | `'void_t acrt::locale::free_numeric(undefined8 *)': cannot convert argument 1 from 'undefined8' to 'undefined8 *'` | 1 | `functions/FUN_1400036C4/FUN_1400036C4.cpp:29:21` |
| `C2664` | `'void_t acrt::update_locale_info(int8,int8 *)': cannot convert argument 1 from 'Demangler::acrt::ptd *' to 'int8'` | 1 | `functions/FUN_140003FD8/FUN_140003FD8.cpp:37:13` |
| `C2664` | `'void_t FUN_140002030(undefined8 *)': cannot convert argument 1 from 'undefined8 **' to 'undefined8 *'` | 1 | `functions/FUN_1400018B0/FUN_1400018B0.cpp:91:3` |
| `C2664` | `'void_t FUN_140002080(int8,int4)': cannot convert argument 1 from 'undefined8 [7]' to 'int8'` | 1 | `functions/FUN_1400018B0/FUN_1400018B0.cpp:73:3` |
| `C2664` | `'void_t FUN_1400020d0(int8,int4)': cannot convert argument 1 from 'undefined8 [4]' to 'int8'` | 1 | `functions/FUN_1400018B0/FUN_1400018B0.cpp:70:3` |
| `C2664` | `'void_t FUN_1400020e0(int8,undefined4)': cannot convert argument 1 from 'undefined8 [7]' to 'int8'` | 1 | `functions/FUN_1400018B0/FUN_1400018B0.cpp:71:3` |
| `C2664` | `'void_t FUN_140002200(undefined1 *,uint8,uint8,code (__cdecl *))': cannot convert argument 1 from 'int4 *' to 'undefined1 *'` | 1 | `functions/FUN_140001630/FUN_140001630.cpp:14:3` |
| `C2664` | `'void_t FUN_140003044(undefined8 *)': cannot convert argument 1 from 'undefined8' to 'undefined8 *'` | 1 | `functions/FUN_14000300C/FUN_14000300C.cpp:12:3` |
| `C2664` | `'void_t FUN_1400035e0(WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'WinDef_h::LPVOID'` | 1 | `functions/FUN_140009828/FUN_140009828.cpp:34:3` |
| `C2664` | `'void_t FUN_140003da4(uint2 *,undefined4)': cannot convert argument 1 from 'undefined8' to 'uint2 *'` | 1 | `functions/FUN_140003CB0/FUN_140003CB0.cpp:30:14` |
| `C2664` | `'void_t FUN_140003e08(undefined8,int4 *,undefined8 *,int4 *)': cannot convert argument 2 from 'undefined4 [2]' to 'int4 *'` | 1 | `functions/FUN_140004384/FUN_140004384.cpp:194:11` |
| `C2664` | `'void_t FUN_140004b68(undefined8 *,int8)': cannot convert argument 1 from 'int8' to 'undefined8 *'` | 10 | `functions/FUN_140004B9C/FUN_140004B9C.cpp:14:5; functions/FUN_140004B9C/FUN_140004B9C.cpp:15:5; functions/FUN_140004B9C/FUN_140004B9C.cpp:16:5; functions/FUN_140004B9C/FUN_140004B9C.cpp:17:5; functions/FUN_140004B9C/FUN_140004B9C.cpp:18:5; functions/FUN_140004B9C/FUN_140004B9C.cpp:22:5; functions/FUN_140004B9C/FUN_140004B9C.cpp:23:5; functions/FUN_140004B9C/FUN_140004B9C.cpp:24:5; functions/FUN_140004B9C/FUN_140004B9C.cpp:25:5; functions/FUN_140004B9C/FUN_140004B9C.cpp:26:5` |
| `C2664` | `'void_t FUN_140005a98(uint4,uint4,undefined8,undefined4)': cannot convert argument 3 from 'undefined4 *' to 'undefined8'` | 2 | `functions/FUN_140005500/FUN_140005500.cpp:156:23; functions/FUN_140005500/FUN_140005500.cpp:162:21` |
| `C2664` | `'void_t FUN_140006078(undefined8,code (__cdecl *))': cannot convert argument 2 from 'int8' to 'code (__cdecl *)'` | 1 | `functions/FUN_140006008/FUN_140006008.cpp:23:7` |
| `C2664` | `'void_t FUN_1400072e8(int8,uint8 *)': cannot convert argument 1 from '_s_FuncInfo *' to 'int8'` | 1 | `functions/FUN_140006420/FUN_140006420.cpp:21:11` |
| `C2664` | `'void_t FUN_14000889c(undefined8,code (__cdecl *),undefined8)': cannot convert argument 2 from 'void_t *' to 'code (__cdecl *)'` | 1 | `functions/FUN_140007558/FUN_140007558.cpp:35:5` |
| `C2664` | `'void_t FUN_1400090d0(WinDef_h::LPVOID)': cannot convert argument 1 from 'undefined8' to 'WinDef_h::LPVOID'` | 1 | `functions/FUN_140008C58/FUN_140008C58.cpp:10:5` |
| `C2664` | `'void_t FUN_1400094e0(undefined2 *,uint1 *,uint8,uint4 *,int8)': cannot convert argument 4 from '__int64' to 'uint4 *'` | 1 | `functions/FUN_140009170/FUN_140009170.cpp:31:17` |
| `C2664` | `'void_t FUN_140009890(int8)': cannot convert argument 1 from 'int4 *' to 'int8'` | 1 | `functions/FUN_140009EE0/FUN_140009EE0.cpp:25:7` |
| `C2664` | `'void_t FUN_14000996c(undefined8,undefined8 *,undefined8 *,undefined8 *)': cannot convert argument 2 from 'int8 *' to 'undefined8 *'` | 1 | `functions/FUN_140009A08/FUN_140009A08.cpp:43:9` |
| `C2664` | `'void_t operator_(undefined8,int4 *,undefined8 *,int4 *)': cannot convert argument 2 from 'undefined4 [2]' to 'int4 *'` | 1 | `functions/FUN_140002C18/FUN_140002C18.cpp:38:3` |
| `C2664` | `'void_t operator__(undefined8,int4 *,undefined8 *,int4 *)': cannot convert argument 2 from 'undefined4 *' to 'int4 *'` | 1 | `functions/FUN_140002C18/FUN_140002C18.cpp:39:3` |
| `C2664` | `'void_t operator__2(undefined8,int4 *,undefined8,int4 *)': cannot convert argument 2 from 'undefined4 [2]' to 'int4 *'` | 1 | `functions/FUN_140003104/FUN_140003104.cpp:52:3` |
| `C2664` | `'WinDef_h::BOOL KERNEL32_DLL::CloseHandle(winnt_h::HANDLE)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `functions/FUN_14000B270/FUN_14000B270.cpp:18:19; functions/FUN_14000B28C/FUN_14000B28C.cpp:26:21` |
| `C2664` | `'WinDef_h::BOOL KERNEL32_DLL::HeapFree(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 1 | `functions/FUN_1400035E0/FUN_1400035E0.cpp:26:48` |
| `C2664` | `'WinDef_h::BOOL KERNEL32_DLL::WriteConsoleW(winnt_h::HANDLE,void_t *,WinDef_h::DWORD,WinDef_h::LPDWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `functions/FUN_14000B28C/FUN_14000B28C.cpp:22:25; functions/FUN_14000B28C/FUN_14000B28C.cpp:31:27` |
| `C2664` | `'WinDef_h::LPVOID KERNEL32_DLL::HeapAlloc(winnt_h::HANDLE,WinDef_h::DWORD,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `functions/FUN_140003560/FUN_140003560.cpp:36:30; functions/FUN_140004CB0/FUN_140004CB0.cpp:34:30` |
| `C2664` | `'WinDef_h::LPVOID KERNEL32_DLL::HeapReAlloc(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 1 | `functions/FUN_140005BD0/FUN_140005BD0.cpp:41:34` |

### Guarded-Return Comparison

The refreshed [FUN_1400070E8 source](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400070E8/FUN_1400070E8.cpp>) and [header](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400070E8/FUN_1400070E8.h>) now agree on `WinDef_h::LPVOID FUN_1400070e8(void)`. The function returns `__vcrt_getptd_noexit()`'s value after the null path calls `abort()`. Its no-PDB [Ghidra oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb/FUN_1400070E8.md) prints `void` and a bare return, but the machine-code result is consumed by callers and the guarded success path preserves RAX. Six current C2440s remain where callers assign this typed pointer result to `int8`: `FUN_14000607C.cpp:12`, `FUN_140006390.cpp:18`, `FUN_140006794.cpp:13,15,22`, and `FUN_140006838.cpp:11`. The 243/103 baseline had these locations among its `void_t`-to-`int8` group; the current diagnostic now says `WinDef_h::LPVOID` to `int8`.

The refreshed [FUN_140002E08 source](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E08/FUN_140002E08.cpp>) and [header](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E08/FUN_140002E08.h>) agree on `Demangler::acrt::ptd* FUN_140002e08(void)`, returning its guarded `FUN_140002e68()` result. The corresponding no-PDB [Ghidra oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb/FUN_140002E08.md) likewise reports `void`, despite direct consumers using the result. Its seven prior C2440 sites in `FUN_140003300.cpp` (four), `FUN_14000396C.cpp`, `FUN_140003FD8.cpp`, and `FUN_140005220.cpp` are absent from the current C2440 list. One related type mismatch remains as a different diagnostic: C2664 at `FUN_140003FD8.cpp:37`, where `acrt::update_locale_info(int8,int8*)` receives `Demangler::acrt::ptd*` instead of `int8`.

Together with the overall C2440 change from 116 in the retained 243/103 baseline and 111 in the rejected IAT experiment to 60 in this run, these target outputs provide evidence that the guarded-return correction removed the void-result diagnostics while exposing six remaining pointer/integer assignment mismatches for FUN_1400070E8 callers. They do not establish that all return-related C++ type mismatches are resolved.

## Previous Baseline Summary by Error Symptom (328 Errors / 120 Units)

| Symptom group | Diagnostics | Affected artifacts | Suggested investigation |
| --- | ---: | ---: | --- |
| Call shape or argument types do not match the declaration | 129 | 77 | Compare each call site with the exact target declaration, ABI metadata, and argument expressions. Prefer correcting durable prototype/type propagation and call lowering; do not hide mismatches by adding or dropping arbitrary arguments. |
| Value, pointer, or return type cannot be converted | 122 | 65 | Trace source and destination types through the recovered signature and expression. Fix wrong type/return inference where the evidence supports it; use a localized C++ conversion only when the source is semantically a pointer/integer conversion. |
| Referenced symbol or member is not declared or visible | 49 | 21 | Resolve the semantic identity and namespace for the missing name, then repair global/type/import discovery or emitted declaration visibility. Do not add unrelated headers or synthesize project-specific symbols. |
| Generated syntax or declaration is invalid | 28 | 3 | Inspect the earliest syntax failure in each affected translation unit/header first; later diagnostics can cascade. Compare source artifacts to the no-PDB Ghidra report as a reference and fix the responsible signature/type/declarator emission rule. |

## Previous Baseline Detailed Diagnostics and Affected Sources

### Call shape or argument types do not match the declaration (129 diagnostics, 77 artifacts)

Compare each call site with the exact target declaration, ABI metadata, and argument expressions. Prefer correcting durable prototype/type propagation and call lowering; do not hide mismatches by adding or dropping arbitrary arguments.

#### C2660 (2 occurrence(s)): `'_NLG_Notify': function does not take 2 arguments`

- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:13>): 1 occurrence(s); locations 13:20
- [FUN_140008B20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B20/FUN_140008B20.cpp:12>): 1 occurrence(s); locations 12:20

#### C2660 (1 occurrence(s)): `'KERNEL32_DLL::GetModuleHandleExW': function does not take 5 arguments`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:22>): 1 occurrence(s); locations 22:25

#### C2660 (1 occurrence(s)): `'FUN_140003104': function does not take 2 arguments`

- [FUN_14000327C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000327C/FUN_14000327C.cpp:9>): 1 occurrence(s); locations 9:3

#### C2660 (4 occurrence(s)): `'FUN_14000b3e0': function does not take 1 arguments`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:24>): 1 occurrence(s); locations 24:5
- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:142>): 1 occurrence(s); locations 142:7
- [FUN_1400050C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400050C4/FUN_1400050C4.cpp:49>): 1 occurrence(s); locations 49:11
- [FUN_1400052B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400052B0/FUN_1400052B0.cpp:18>): 1 occurrence(s); locations 18:13

#### C2660 (5 occurrence(s)): `'_NLG_Notify': function does not take 3 arguments`

- [FUN_140006144](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006144/FUN_140006144.cpp:71>): 1 occurrence(s); locations 71:9
- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:16>): 1 occurrence(s); locations 16:3
- [FUN_140008B50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B50/FUN_140008B50.cpp:9>): 1 occurrence(s); locations 9:3
- [FUN_140008B80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B80/FUN_140008B80.cpp:13>): 2 occurrence(s); locations 13:20, 16:3

#### C2660 (1 occurrence(s)): `'FUN_14000b3e0': function does not take 3 arguments`

- [FUN_140003044](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003044/FUN_140003044.cpp:29>): 1 occurrence(s); locations 29:7

#### C2660 (1 occurrence(s)): `'FUN_140009cac': function does not take 1 arguments`

- [FUN_140009828](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009828/FUN_140009828.cpp:27>): 1 occurrence(s); locations 27:3

#### C2660 (2 occurrence(s)): `'FUN_140003218': function does not take 1 arguments`

- [FUN_140003104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003104/FUN_140003104.cpp:43>): 1 occurrence(s); locations 43:5
- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:20>): 1 occurrence(s); locations 20:3

#### C2660 (1 occurrence(s)): `'FUN_1400090d0': function does not take 0 arguments`

- [FUN_1400090B4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400090B4/FUN_1400090B4.cpp:9>): 1 occurrence(s); locations 9:3

#### C2660 (3 occurrence(s)): `'FUN_14000b3e0': function does not take 2 arguments`

- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:139>): 1 occurrence(s); locations 139:7
- [FUN_140003C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003C30/FUN_140003C30.cpp:29>): 1 occurrence(s); locations 29:11
- [FUN_140003DA4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003DA4/FUN_140003DA4.cpp:30>): 1 occurrence(s); locations 30:5

#### C2660 (1 occurrence(s)): `'__vcrt_FlsSetValue': function does not take 1 arguments`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:38>): 1 occurrence(s); locations 38:17

#### C2660 (2 occurrence(s)): `'acrt::LCMapStringA': function does not take 4 arguments`

- [FUN_14000418C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000418C/FUN_14000418C.cpp:103>): 2 occurrence(s); locations 103:11, 104:11

#### C2660 (1 occurrence(s)): `'FUN_1400072e8': function does not take 1 arguments`

- [FUN_140006484](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006484/FUN_140006484.cpp:26>): 1 occurrence(s); locations 26:11

#### C2660 (3 occurrence(s)): `'FUN_140003cb0': function does not take 4 arguments`

- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:103>): 3 occurrence(s); locations 103:13, 143:19, 186:17

#### C2660 (1 occurrence(s)): `'FUN_140006690': function does not take 4 arguments`

- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:213>): 1 occurrence(s); locations 213:11

#### C2660 (3 occurrence(s)): `'FUN_1400090ac': function does not take 2 arguments`

- [FUN_140008204](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008204/FUN_140008204.cpp:14>): 1 occurrence(s); locations 14:5
- [FUN_140008248](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008248/FUN_140008248.cpp:14>): 1 occurrence(s); locations 14:5
- [FUN_140008FB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008FB0/FUN_140008FB0.cpp:12>): 1 occurrence(s); locations 12:5

#### C2660 (2 occurrence(s)): `'_CallSettingFrame': function does not take 3 arguments`

- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:50>): 1 occurrence(s); locations 50:21
- [FUN_140008500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008500/FUN_140008500.cpp:58>): 1 occurrence(s); locations 58:7

#### C2660 (1 occurrence(s)): `'__std_exception_copy': function does not take 1 arguments`

- [FUN_140008160](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008160/FUN_140008160.cpp:13>): 1 occurrence(s); locations 13:3

#### C2660 (1 occurrence(s)): `'acrt::locale::free_time': function does not take 0 arguments`

- [FUN_140003864](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003864/FUN_140003864.cpp:13>): 1 occurrence(s); locations 13:19

#### C2660 (1 occurrence(s)): `'acrt::free_locale': function does not take 0 arguments`

- [FUN_140002DA0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002DA0/FUN_140002DA0.cpp:25>): 1 occurrence(s); locations 25:13

#### C2660 (1 occurrence(s)): `'FUN_14000b3e0': function does not take 5 arguments`

- [FUN_1400028C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400028C4/FUN_1400028C4.cpp:33>): 1 occurrence(s); locations 33:3

#### C2660 (1 occurrence(s)): `'FUN_140002828': function does not take 5 arguments`

- [FUN_14000297C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000297C/FUN_14000297C.cpp:9>): 1 occurrence(s); locations 9:3

#### C2660 (2 occurrence(s)): `'FUN_1400026b8': function does not take 2 arguments`

- [FUN_14000299C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000299C/FUN_14000299C.cpp:31>): 1 occurrence(s); locations 31:3
- [FUN_140002B38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B38/FUN_140002B38.cpp:37>): 1 occurrence(s); locations 37:5

#### C2660 (1 occurrence(s)): `'FUN_1400028c4': function does not take 0 arguments`

- [FUN_140002828](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002828/FUN_140002828.cpp:44>): 1 occurrence(s); locations 44:3

#### C2660 (1 occurrence(s)): `'FUN_140001fe0': function does not take 0 arguments`

- [FUN_140002050](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002050/FUN_140002050.cpp:11>): 1 occurrence(s); locations 11:3

#### C2660 (1 occurrence(s)): `'FUN_14000b3e0': function does not take 9 arguments`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:36>): 1 occurrence(s); locations 36:5

#### C2660 (1 occurrence(s)): `'FUN_140008f40': function does not take 1 arguments`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:72>): 1 occurrence(s); locations 72:5

#### C2660 (1 occurrence(s)): `'FUN_140002b20': function does not take 1 arguments`

- [FUN_140002200](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002200/FUN_140002200.cpp:41>): 1 occurrence(s); locations 41:5

#### C2660 (1 occurrence(s)): `'acrt::release_locale_ref': function does not take 0 arguments`

- [FUN_140002DA0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002DA0/FUN_140002DA0.cpp:22>): 1 occurrence(s); locations 22:11

#### C2660 (1 occurrence(s)): `'FUN_140009884': function does not take 0 arguments`

- [FUN_140009EE0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009EE0/FUN_140009EE0.cpp:23>): 1 occurrence(s); locations 23:7

#### C2660 (4 occurrence(s)): `'FUN_140003ca0': function does not take 2 arguments`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:29>): 4 occurrence(s); locations 29:11, 33:15, 35:9, 46:5

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::SetFilePointerEx(winnt_h::HANDLE,winnt_h::LARGE_INTEGER,winnt_h::PLARGE_INTEGER,WinDef_h::DWORD)': cannot convert argument 1 from 'int8' to 'winnt_h::HANDLE'`

- [FUN_14000AE38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AE38/FUN_14000AE38.cpp:29>): 1 occurrence(s); locations 29:27

#### C2664 (1 occurrence(s)): `'void_t FUN_1400090d0(int8)': cannot convert argument 1 from 'WinDef_h::LPVOID' to 'int8'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:50>): 1 occurrence(s); locations 50:11

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::GetConsoleMode(winnt_h::HANDLE,WinDef_h::LPDWORD)': cannot convert argument 1 from 'undefined8' to 'winnt_h::HANDLE'`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:111>): 1 occurrence(s); locations 111:27

#### C2664 (1 occurrence(s)): `'void_t __vcrt_FlsSetValue(undefined4,undefined8)': cannot convert argument 2 from 'WinDef_h::LPVOID' to 'undefined8'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:41>): 1 occurrence(s); locations 41:41

#### C2664 (1 occurrence(s)): `'void_t KERNEL32_DLL::RtlUnwindEx(winnt_h::PVOID,winnt_h::PVOID,winnt_h::PEXCEPTION_RECORD,winnt_h::PVOID,winnt_h::PCONTEXT,winnt_h::PUNWIND_HISTORY_TABLE)': cannot convert argument 3 from 'void_t *' to 'winnt_h::PEXCEPTION_RECORD'`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:67>): 1 occurrence(s); locations 67:17

#### C2664 (1 occurrence(s)): `'void_t KERNEL32_DLL::RtlUnwindEx(winnt_h::PVOID,winnt_h::PVOID,winnt_h::PEXCEPTION_RECORD,winnt_h::PVOID,winnt_h::PCONTEXT,winnt_h::PUNWIND_HISTORY_TABLE)': cannot convert argument 2 from 'uint8' to 'winnt_h::PVOID'`

- [FUN_140006144](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006144/FUN_140006144.cpp:72>): 1 occurrence(s); locations 72:23

#### C2664 (1 occurrence(s)): `'void_t FUN_1400072e8(int8,uint8 *)': cannot convert argument 1 from '_s_FuncInfo *' to 'int8'`

- [FUN_140006420](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006420/FUN_140006420.cpp:21>): 1 occurrence(s); locations 21:11

#### C2664 (1 occurrence(s)): `'winnt_h::LONG KERNEL32_DLL::UnhandledExceptionFilter(excpt_h::EXCEPTION::POINTERS *)': cannot convert argument 1 from '__int64' to 'excpt_h::EXCEPTION::POINTERS *'`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:66>): 1 occurrence(s); locations 66:17

#### C2664 (1 occurrence(s)): `'winnt_h::PRUNTIME_FUNCTION KERNEL32_DLL::RtlLookupFunctionEntry(basetsd_h::DWORD64,basetsd_h::PDWORD64,winnt_h::PUNWIND_HISTORY_TABLE)': cannot convert argument 2 from 'int8 *' to 'basetsd_h::PDWORD64'`

- [FUN_140006484](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006484/FUN_140006484.cpp:36>): 1 occurrence(s); locations 36:37

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::CloseHandle(winnt_h::HANDLE)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'`

- [FUN_14000B270](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B270/FUN_14000B270.cpp:20>): 1 occurrence(s); locations 20:19

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::TlsSetValue(WinDef_h::DWORD,WinDef_h::LPVOID)': cannot convert argument 2 from 'undefined8' to 'WinDef_h::LPVOID'`

- [FUN_140008A64](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008A64/FUN_140008A64.cpp:27>): 1 occurrence(s); locations 27:19

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::FlushFileBuffers(winnt_h::HANDLE)': cannot convert argument 1 from 'undefined8' to 'winnt_h::HANDLE'`

- [FUN_14000A09C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A09C/FUN_14000A09C.cpp:32>): 1 occurrence(s); locations 32:27

#### C2664 (1 occurrence(s)): `'winnt_h::PVOID KERNEL32_DLL::RtlPcToFileHeader(winnt_h::PVOID,winnt_h::PVOID *)': cannot convert argument 2 from 'int8 *' to 'winnt_h::PVOID *'`

- [FUN_140008CA8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008CA8/FUN_140008CA8.cpp:34>): 1 occurrence(s); locations 34:29

#### C2664 (1 occurrence(s)): `'void_t FUN_14000996c(undefined8,undefined8 *,undefined8 *,undefined8 *)': cannot convert argument 2 from 'int8 *' to 'undefined8 *'`

- [FUN_140009A08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009A08/FUN_140009A08.cpp:45>): 1 occurrence(s); locations 45:9

#### C2664 (1 occurrence(s)): `'void_t FUN_140009890(int8)': cannot convert argument 1 from 'int4 *' to 'int8'`

- [FUN_140009EE0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009EE0/FUN_140009EE0.cpp:25>): 1 occurrence(s); locations 25:7

#### C2664 (5 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::WriteFile(winnt_h::HANDLE,WinDef_h::LPCVOID,WinDef_h::DWORD,WinDef_h::LPDWORD,winbase_h::LPOVERLAPPED)': cannot convert argument 4 from 'void_t *' to 'WinDef_h::LPDWORD'`

- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:230>): 2 occurrence(s); locations 230:27, 245:29
- [FUN_14000A650](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A650/FUN_14000A650.cpp:61>): 1 occurrence(s); locations 61:27
- [FUN_14000A758](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A758/FUN_14000A758.cpp:61>): 1 occurrence(s); locations 61:27
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:76>): 1 occurrence(s); locations 76:31

#### C2664 (1 occurrence(s)): `'void FUN_140006690(void_t **,undefined8,undefined8,undefined8,undefined8,undefined8,int4,undefined8,undefined8,void_t **,uint1)': cannot convert argument 1 from '__uint64 *' to 'void_t **'`

- [FUN_140007618](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007618/FUN_140007618.cpp:33>): 1 occurrence(s); locations 33:3

#### C2664 (1 occurrence(s)): `'void_t FUN_14000889c(undefined8,code (__cdecl *),undefined8)': cannot convert argument 1 from 'void_t *' to 'undefined8'`

- [FUN_140007558](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007558/FUN_140007558.cpp:35>): 1 occurrence(s); locations 35:5

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::WriteFile(winnt_h::HANDLE,WinDef_h::LPCVOID,WinDef_h::DWORD,WinDef_h::LPDWORD,winbase_h::LPOVERLAPPED)': cannot convert argument 4 from 'int8' to 'WinDef_h::LPDWORD'`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:78>): 1 occurrence(s); locations 78:29

#### C2664 (2 occurrence(s)): `'void_t KERNEL32_DLL::DeleteCriticalSection(winbase_h::LPCRITICAL_SECTION)': cannot convert argument 1 from 'int8' to 'winbase_h::LPCRITICAL_SECTION'`

- [FUN_140009828](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009828/FUN_140009828.cpp:32>): 1 occurrence(s); locations 32:19
- [FUN_1400098B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400098B8/FUN_1400098B8.cpp:40>): 1 occurrence(s); locations 40:21

#### C2664 (1 occurrence(s)): `'void_t __except_validate_context_record(int8)': cannot convert argument 1 from 'excpt_h::_CONTEXT *' to 'int8'`

- [FUN_140007F20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007F20/FUN_140007F20.cpp:36>): 1 occurrence(s); locations 36:3

#### C2664 (1 occurrence(s)): `'void_t FUN_140003044(undefined8 *)': cannot convert argument 1 from 'undefined8' to 'undefined8 *'`

- [FUN_14000300C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000300C/FUN_14000300C.cpp:12>): 1 occurrence(s); locations 12:3

#### C2664 (2 occurrence(s)): `'void_t FUN_140005050(int8 *,int8 *)': cannot convert argument 1 from '__int64' to 'int8 *'`

- [FUN_140003044](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003044/FUN_140003044.cpp:40>): 2 occurrence(s); locations 40:5, 42:3

#### C2664 (1 occurrence(s)): `'void_t FUN_1400035e0(int8)': cannot convert argument 1 from 'Demangler::acrt::ptd *' to 'int8'`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:36>): 1 occurrence(s); locations 36:9

#### C2664 (1 occurrence(s)): `'void_t acrt::add_locale_ref(int8)': cannot convert argument 1 from 'Demangler::__crt_locale_data *' to 'int8'`

- [FUN_140002DA0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002DA0/FUN_140002DA0.cpp:30>): 1 occurrence(s); locations 30:11

#### C2664 (3 occurrence(s)): `'WinDef_h::FARPROC KERNEL32_DLL::GetProcAddress(WinDef_h::HMODULE,winnt_h::LPCSTR)': cannot convert argument 1 from 'int8' to 'WinDef_h::HMODULE'`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:23>): 1 occurrence(s); locations 23:46
- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:81>): 1 occurrence(s); locations 81:49
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:59>): 1 occurrence(s); locations 59:51

#### C2664 (2 occurrence(s)): `'WinDef_h::LPVOID KERNEL32_DLL::HeapAlloc(winnt_h::HANDLE,WinDef_h::DWORD,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'`

- [FUN_140003560](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003560/FUN_140003560.cpp:38>): 1 occurrence(s); locations 38:48
- [FUN_140004CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004CB0/FUN_140004CB0.cpp:36>): 1 occurrence(s); locations 36:48

#### C2664 (1 occurrence(s)): `'void_t operator__2(undefined8,undefined4 *,undefined8,undefined4 *)': cannot convert argument 3 from 'undefined4 **' to 'undefined8'`

- [FUN_140003104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003104/FUN_140003104.cpp:51>): 1 occurrence(s); locations 51:3

#### C2664 (2 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::TerminateProcess(winnt_h::HANDLE,WinDef_h::UINT)': cannot convert argument 1 from 'undefined8' to 'winnt_h::HANDLE'`

- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:18>): 1 occurrence(s); locations 18:19
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:68>): 1 occurrence(s); locations 68:17

#### C2664 (1 occurrence(s)): `'void_t FUN_140002080(int8,int4)': cannot convert argument 1 from 'undefined8`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:74>): 1 occurrence(s); locations 74:3

#### C2664 (1 occurrence(s)): `'void_t FUN_140002030(undefined8 *)': cannot convert argument 1 from 'undefined8 **' to 'undefined8 *'`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:92>): 1 occurrence(s); locations 92:3

#### C2664 (1 occurrence(s)): `'void_t FUN_1400020d0(int8,int4)': cannot convert argument 1 from 'undefined8`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:71>): 1 occurrence(s); locations 71:3

#### C2664 (1 occurrence(s)): `'void_t FUN_1400020e0(int8,undefined4)': cannot convert argument 1 from 'undefined8`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:72>): 1 occurrence(s); locations 72:3

#### C2664 (1 occurrence(s)): `'void_t operator_(undefined8,undefined4 *,undefined8 *,undefined4 *)': cannot convert argument 3 from 'Demangler::acrt::ptd ***' to 'undefined8 *'`

- [FUN_140002C18](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002C18/FUN_140002C18.cpp:38>): 1 occurrence(s); locations 38:3

#### C2664 (1 occurrence(s)): `'void_t operator__(undefined8,undefined4 *,undefined8 *,undefined4 *)': cannot convert argument 3 from 'Demangler::acrt::ptd ***' to 'undefined8 *'`

- [FUN_140002C18](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002C18/FUN_140002C18.cpp:39>): 1 occurrence(s); locations 39:3

#### C2664 (2 occurrence(s)): `'winnt_h::PEXCEPTION_ROUTINE KERNEL32_DLL::RtlVirtualUnwind(WinDef_h::DWORD,basetsd_h::DWORD64,basetsd_h::DWORD64,winnt_h::PRUNTIME_FUNCTION,winnt_h::PCONTEXT,winnt_h::PVOID *,basetsd_h::PDWORD64,winnt_h::PKNONVOLATILE_CONTEXT_POINTERS)': cannot convert argument 4 from 'int8' to 'winnt_h::PRUNTIME_FUNCTION'`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:60>): 1 occurrence(s); locations 60:19
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:53>): 1 occurrence(s); locations 53:19

#### C2664 (1 occurrence(s)): `'winnt_h::LONG KERNEL32_DLL::UnhandledExceptionFilter(excpt_h::EXCEPTION::POINTERS *)': cannot convert argument 1 from 'undefined4 **' to 'excpt_h::EXCEPTION::POINTERS *'`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:70>): 1 occurrence(s); locations 70:25

#### C2664 (10 occurrence(s)): `'void_t FUN_140004b68(int8 *,int8)': cannot convert argument 1 from 'int8' to 'int8 *'`

- [FUN_140004B9C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004B9C/FUN_140004B9C.cpp:13>): 10 occurrence(s); locations 13:5, 14:5, 15:5, 16:5, 17:5, 21:5, 22:5, 23:5, 24:5, 25:5

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::GetStringTypeW(WinDef_h::DWORD,winnt_h::LPCWSTR,int4,WinDef_h::LPWORD)': cannot convert argument 2 from 're::array<undefined1,32> *' to 'winnt_h::LPCWSTR'`

- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:102>): 1 occurrence(s); locations 102:27

#### C2664 (2 occurrence(s)): `'re::array<undefined1,32> *FUN_140005c80(re::array<undefined1,32> *,uint1,uint8)': cannot convert argument 1 from 'uintptr_t' to 're::array<undefined1,32> *'`

- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:41>): 2 occurrence(s); locations 41:7, 114:5

#### C2664 (1 occurrence(s)): `'void_t FUN_140003e08(undefined8,undefined4 *,undefined8 *,undefined4 *)': cannot convert argument 3 from 'Demangler::acrt::ptd ***' to 'undefined8 *'`

- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:194>): 1 occurrence(s); locations 194:11

#### C2664 (1 occurrence(s)): `'WinDef_h::LPVOID KERNEL32_DLL::HeapReAlloc(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'`

- [FUN_140005BD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005BD0/FUN_140005BD0.cpp:43>): 1 occurrence(s); locations 43:52

#### C2664 (1 occurrence(s)): `'void_t FUN_140006078(undefined8,code (__cdecl *))': cannot convert argument 2 from 'int8' to 'code (__cdecl *)'`

- [FUN_140006008](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006008/FUN_140006008.cpp:25>): 1 occurrence(s); locations 25:7

#### C2664 (2 occurrence(s)): `'void_t FUN_140005a98(uint4,uint4,undefined8,undefined4)': cannot convert argument 3 from 'undefined4 *' to 'undefined8'`

- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:155>): 2 occurrence(s); locations 155:23, 161:21

#### C2664 (1 occurrence(s)): `'size_t _msize_base(void *) noexcept': cannot convert argument 1 from 'int8' to 'void *'`

- [FUN_1400059D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400059D0/FUN_1400059D0.cpp:23>): 1 occurrence(s); locations 23:15

#### C2664 (1 occurrence(s)): `'undefined1 **_updatetlocinfoEx_nolock(int8 *,undefined1 **)': cannot convert argument 2 from 'uintptr_t' to 'undefined1 **'`

- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:28>): 1 occurrence(s); locations 28:15

#### C2664 (2 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::VirtualProtect(WinDef_h::LPVOID,basetsd_h::SIZE_T,WinDef_h::DWORD,WinDef_h::PDWORD)': cannot convert argument 1 from '__int64' to 'WinDef_h::LPVOID'`

- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:37>): 2 occurrence(s); locations 37:29, 46:31

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::HeapFree(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'`

- [FUN_1400035E0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400035E0/FUN_1400035E0.cpp:27>): 1 occurrence(s); locations 27:48

#### C2664 (1 occurrence(s)): `'void_t acrt::locale::free_numeric(int8 *)': cannot convert argument 1 from 'undefined8' to 'int8 *'`

- [FUN_1400036C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400036C4/FUN_1400036C4.cpp:28>): 1 occurrence(s); locations 28:21

#### C2664 (1 occurrence(s)): `'int4 KERNEL32_DLL::LCMapStringW(winnt_h::LCID,WinDef_h::DWORD,winnt_h::LPCWSTR,int4,winnt_h::LPWSTR,int4)': cannot convert argument 3 from 'undefined8' to 'winnt_h::LPCWSTR'`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:33>): 1 occurrence(s); locations 33:19

#### C2664 (1 occurrence(s)): `'void_t KERNEL32_DLL::GetSystemTimeAsFileTime(WinDef_h::LPFILETIME)': cannot convert argument 1 from 'void_t *' to 'WinDef_h::LPFILETIME'`

- [FUN_1400014D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400014D0/FUN_1400014D0.cpp:16>): 1 occurrence(s); locations 16:17

#### C2664 (2 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::FreeLibrary(WinDef_h::HMODULE)': cannot convert argument 1 from 'int8' to 'WinDef_h::HMODULE'`

- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:71>): 1 occurrence(s); locations 71:25
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:49>): 1 occurrence(s); locations 49:27

#### C2664 (1 occurrence(s)): `'void_t FUN_140003da4(uint2 *,undefined4)': cannot convert argument 1 from 'undefined8' to 'uint2 *'`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:32>): 1 occurrence(s); locations 32:13

### Value, pointer, or return type cannot be converted (122 diagnostics, 65 artifacts)

Trace source and destination types through the recovered signature and expression. Fix wrong type/return inference where the evidence supports it; use a localized C++ conversion only when the source is semantically a pointer/integer conversion.

#### C2440 (2 occurrence(s)): `'=': cannot convert from 'winnt_h::PVOID' to 'int8'`

- [FUN_140007BC4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007BC4/FUN_140007BC4.cpp:48>): 1 occurrence(s); locations 48:42
- [FUN_140008CA8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008CA8/FUN_140008CA8.cpp:34>): 1 occurrence(s); locations 34:46

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'const char`

- [FUN_14000819C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000819C/FUN_14000819C.cpp:10>): 1 occurrence(s); locations 10:16

#### C2440 (1 occurrence(s)): `'type cast': cannot convert from 'void_t' to 'WinDef_h::LPVOID'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:34>): 1 occurrence(s); locations 34:14

#### C2440 (4 occurrence(s)): `'=': cannot convert from 'void_t' to 'uint8'`

- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:100>): 1 occurrence(s); locations 100:26
- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:55>): 3 occurrence(s); locations 55:24, 103:26, 186:30

#### C2440 (2 occurrence(s)): `'=': cannot convert from 'void_t' to 'uint4'`

- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:155>): 2 occurrence(s); locations 155:36, 161:34

#### C2440 (1 occurrence(s)): `'reinterpret_cast': cannot convert from 'uint4' to 'uint8'`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:167>): 1 occurrence(s); locations 167:38

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'undefined8' to 'void_t *'`

- [FUN_14000B0F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B0F0/FUN_14000B0F0.cpp:38>): 1 occurrence(s); locations 38:28

#### C2440 (2 occurrence(s)): `'=': cannot convert from 'uintptr_t' to 'int8 *'`

- [FUN_140009A08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009A08/FUN_140009A08.cpp:34>): 2 occurrence(s); locations 34:26, 35:17

#### C2440 (1 occurrence(s)): `'type cast': cannot convert from 'void_t' to 'void_t *'`

- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:50>): 1 occurrence(s); locations 50:12

#### C2440 (3 occurrence(s)): `'type cast': cannot convert from 'void_t' to 'code (__cdecl *)'`

- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:13>): 1 occurrence(s); locations 13:12
- [FUN_140008B20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B20/FUN_140008B20.cpp:12>): 1 occurrence(s); locations 12:12
- [FUN_140008B80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B80/FUN_140008B80.cpp:13>): 1 occurrence(s); locations 13:12

#### C2440 (2 occurrence(s)): `'=': cannot convert from 'uintptr_t' to 're::array<undefined1,32> *'`

- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:45>): 2 occurrence(s); locations 45:15, 81:15

#### C2440 (65 occurrence(s)): `'=': cannot convert from 'void_t' to 'int8'`

- [FUN_140002B38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B38/FUN_140002B38.cpp:27>): 1 occurrence(s); locations 27:36
- [FUN_140002E24](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E24/FUN_140002E24.cpp:25>): 1 occurrence(s); locations 25:26
- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:113>): 4 occurrence(s); locations 113:28, 115:28, 138:28, 146:28
- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:24>): 1 occurrence(s); locations 24:24
- [FUN_140003FD8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003FD8/FUN_140003FD8.cpp:34>): 1 occurrence(s); locations 34:28
- [FUN_140004FD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004FD0/FUN_140004FD0.cpp:19>): 1 occurrence(s); locations 19:26
- [FUN_140005004](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005004/FUN_140005004.cpp:19>): 1 occurrence(s); locations 19:26
- [FUN_140005220](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005220/FUN_140005220.cpp:13>): 1 occurrence(s); locations 13:24
- [FUN_14000607C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000607C/FUN_14000607C.cpp:12>): 1 occurrence(s); locations 12:24
- [FUN_1400060D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400060D0/FUN_1400060D0.cpp:16>): 4 occurrence(s); locations 16:26, 18:28, 23:26, 26:26
- [FUN_140006390](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006390/FUN_140006390.cpp:18>): 1 occurrence(s); locations 18:26
- [FUN_140006794](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006794/FUN_140006794.cpp:13>): 3 occurrence(s); locations 13:24, 15:26, 22:24
- [FUN_1400067D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400067D0/FUN_1400067D0.cpp:14>): 3 occurrence(s); locations 14:24, 16:26, 23:30
- [FUN_140006824](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006824/FUN_140006824.cpp:11>): 1 occurrence(s); locations 11:24
- [FUN_140006838](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006838/FUN_140006838.cpp:11>): 1 occurrence(s); locations 11:24
- [FUN_14000684C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000684C/FUN_14000684C.cpp:11>): 1 occurrence(s); locations 11:24
- [FUN_140006864](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006864/FUN_140006864.cpp:11>): 1 occurrence(s); locations 11:24
- [FUN_14000687C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000687C/FUN_14000687C.cpp:20>): 3 occurrence(s); locations 20:24, 23:24, 25:24
- [FUN_1400069E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400069E8/FUN_1400069E8.cpp:20>): 2 occurrence(s); locations 20:26, 22:26
- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:93>): 9 occurrence(s); locations 93:28, 97:28, 99:28, 106:28, 108:30, 110:30, 196:32, 198:32, 221:26
- [FUN_140007BC4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007BC4/FUN_140007BC4.cpp:46>): 2 occurrence(s); locations 46:26, 49:28
- [FUN_140007F20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007F20/FUN_140007F20.cpp:37>): 1 occurrence(s); locations 37:24
- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:31>): 7 occurrence(s); locations 31:24, 33:24, 41:24, 43:24, 45:24, 56:24, 58:24
- [FUN_140008478](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008478/FUN_140008478.cpp:34>): 1 occurrence(s); locations 34:28
- [FUN_140008500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008500/FUN_140008500.cpp:26>): 3 occurrence(s); locations 26:24, 62:24, 64:26
- [FUN_14000B65C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B65C/FUN_14000B65C.cpp:22>): 2 occurrence(s); locations 22:28, 25:28
- [FUN_14000B6F2](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B6F2/FUN_14000B6F2.cpp:23>): 4 occurrence(s); locations 23:24, 27:24, 30:24, 35:24
- [FUN_14000B7BA](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B7BA/FUN_14000B7BA.cpp:23>): 2 occurrence(s); locations 23:24, 25:24
- [FUN_14000B856](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B856/FUN_14000B856.cpp:11>): 2 occurrence(s); locations 11:24, 13:26

#### C2440 (9 occurrence(s)): `'=': cannot convert from 'void_t' to 'int4'`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:29>): 2 occurrence(s); locations 29:24, 33:28
- [FUN_1400052B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400052B0/FUN_1400052B0.cpp:18>): 1 occurrence(s); locations 18:26
- [FUN_1400063F4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400063F4/FUN_1400063F4.cpp:14>): 1 occurrence(s); locations 14:24
- [FUN_140006420](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006420/FUN_140006420.cpp:21>): 1 occurrence(s); locations 21:24
- [FUN_140006484](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006484/FUN_140006484.cpp:26>): 1 occurrence(s); locations 26:24
- [FUN_140006550](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006550/FUN_140006550.cpp:24>): 1 occurrence(s); locations 24:24
- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:38>): 2 occurrence(s); locations 38:35, 41:59

#### C2440 (3 occurrence(s)): `'=': cannot convert from 'winnt_h::HANDLE' to 'undefined8'`

- [FUN_14000299C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000299C/FUN_14000299C.cpp:32>): 1 occurrence(s); locations 32:42
- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:17>): 1 occurrence(s); locations 17:44
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:67>): 1 occurrence(s); locations 67:42

#### C2440 (12 occurrence(s)): `'=': cannot convert from 'void_t' to 'undefined8'`

- [FUN_140001C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001C30/FUN_140001C30.cpp:93>): 1 occurrence(s); locations 93:36
- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:57>): 1 occurrence(s); locations 57:24
- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:96>): 2 occurrence(s); locations 96:26, 143:32
- [FUN_14000868C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000868C/FUN_14000868C.cpp:21>): 1 occurrence(s); locations 21:24
- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:15>): 1 occurrence(s); locations 15:24
- [FUN_140008B80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B80/FUN_140008B80.cpp:15>): 1 occurrence(s); locations 15:24
- [FUN_140009170](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009170/FUN_140009170.cpp:33>): 3 occurrence(s); locations 33:30, 49:35, 55:30
- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:223>): 1 occurrence(s); locations 223:26
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:63>): 1 occurrence(s); locations 63:26

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'winnt_h::PRUNTIME_FUNCTION' to 'int8'`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:58>): 1 occurrence(s); locations 58:55

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'void_t' to 'basetsd_h::INT_PTR'`

- [FUN_140003C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003C30/FUN_140003C30.cpp:29>): 1 occurrence(s); locations 29:24

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'void_t' to 'undefined4'`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:32>): 1 occurrence(s); locations 32:26

#### C2440 (4 occurrence(s)): `'=': cannot convert from 'WinDef_h::HMODULE' to 'int8'`

- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:59>): 2 occurrence(s); locations 59:43, 64:48
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:38>): 2 occurrence(s); locations 38:45, 42:50

#### C2440 (5 occurrence(s)): `'type cast': cannot convert from 'void_t' to 'Demangler::acrt::ptd *'`

- [FUN_140002E68](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E68/FUN_140002E68.cpp:35>): 2 occurrence(s); locations 35:16, 50:16
- [FUN_140002EF8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002EF8/FUN_140002EF8.cpp:25>): 1 occurrence(s); locations 25:14
- [FUN_1400046AC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400046AC/FUN_1400046AC.cpp:28>): 1 occurrence(s); locations 28:14
- [FUN_14000470C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000470C/FUN_14000470C.cpp:14>): 1 occurrence(s); locations 14:12

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'WinDef_h::FARPROC' to 'int8'`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:23>): 1 occurrence(s); locations 23:60

### Referenced symbol or member is not declared or visible (49 diagnostics, 21 artifacts)

Resolve the semantic identity and namespace for the missing name, then repair global/type/import discovery or emitted declaration visibility. Do not add unrelated headers or synthesize project-specific symbols.

#### C2039 (1 occurrence(s)): `'ROUTINE': is not a member of 'winnt_h'`

- [C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h:148>): 1 occurrence(s); locations 148:50

#### C2065 (2 occurrence(s)): `'DAT_140010e40': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:55>): 2 occurrence(s); locations 55:36, 56:36

#### C2065 (5 occurrence(s)): `'DAT_140017a20': undeclared identifier`

- [FUN_14000B21C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B21C/FUN_14000B21C.cpp:16>): 3 occurrence(s); locations 16:7, 17:5, 19:10
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:19>): 2 occurrence(s); locations 19:39, 25:41

#### C2065 (1 occurrence(s)): `'DAT_140010e20': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:52>): 1 occurrence(s); locations 52:36

#### C2065 (2 occurrence(s)): `'DAT_140010e30': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:53>): 2 occurrence(s); locations 53:36, 54:36

#### C2065 (4 occurrence(s)): `'DAT_1400181a8': undeclared identifier`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:46>): 4 occurrence(s); locations 46:15, 47:56, 50:5, 57:19

#### C2065 (5 occurrence(s)): `'DAT_1400189b8': undeclared identifier`

- [FUN_14000AF00](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AF00/FUN_14000AF00.cpp:18>): 5 occurrence(s); locations 18:3, 24:7, 28:7, 31:8, 35:7

#### C2065 (3 occurrence(s)): `'DAT_1400189bc': undeclared identifier`

- [FUN_14000AF00](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AF00/FUN_14000AF00.cpp:19>): 3 occurrence(s); locations 19:3, 25:7, 34:7

#### C2065 (2 occurrence(s)): `'DAT_140018598': undeclared identifier`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:21>): 2 occurrence(s); locations 21:7, 22:5

#### C2065 (1 occurrence(s)): `'DAT_140018148': undeclared identifier`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:49>): 1 occurrence(s); locations 49:5

#### C2065 (1 occurrence(s)): `'DAT_140018130': undeclared identifier`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:58>): 1 occurrence(s); locations 58:3

#### C2065 (1 occurrence(s)): `'output_only_global': undeclared identifier`

- [FUN_1400015D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400015D0/FUN_1400015D0.cpp:10>): 1 occurrence(s); locations 10:3

#### C2065 (2 occurrence(s)): `'DAT_140017ac8': undeclared identifier`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:90>): 2 occurrence(s); locations 90:3, 90:19

#### C2065 (1 occurrence(s)): `'heap_graph_published': undeclared identifier`

- [FUN_140001550](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001550/FUN_140001550.cpp:27>): 1 occurrence(s); locations 27:3

#### C2065 (2 occurrence(s)): `'DAT_140010dd0': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:50>): 2 occurrence(s); locations 50:36, 51:36

#### C2065 (1 occurrence(s)): `'heap_published_object': undeclared identifier`

- [FUN_140001500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001500/FUN_140001500.cpp:24>): 1 occurrence(s); locations 24:3

#### C2065 (5 occurrence(s)): `'DAT_1400177e0': undeclared identifier`

- [FUN_140002200](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002200/FUN_140002200.cpp:34>): 1 occurrence(s); locations 34:15
- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:83>): 1 occurrence(s); locations 83:15
- [FUN_14000A650](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A650/FUN_14000A650.cpp:34>): 1 occurrence(s); locations 34:15
- [FUN_14000A758](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A758/FUN_14000A758.cpp:34>): 1 occurrence(s); locations 34:15
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:39>): 1 occurrence(s); locations 39:15

#### C2065 (2 occurrence(s)): `'DAT_140017ea0': undeclared identifier`

- [FUN_140005400](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005400/FUN_140005400.cpp:13>): 2 occurrence(s); locations 13:3, 14:10

#### C2065 (2 occurrence(s)): `'DAT_140010dc0': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:48>): 2 occurrence(s); locations 48:36, 49:36

#### C2065 (2 occurrence(s)): `'DAT_140017e90': undeclared identifier`

- [FUN_140005340](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005340/FUN_140005340.cpp:22>): 2 occurrence(s); locations 22:27, 24:3

#### C2065 (1 occurrence(s)): `'DAT_140017ae8': undeclared identifier`

- [FUN_140003044](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003044/FUN_140003044.cpp:25>): 1 occurrence(s); locations 25:3

#### C2065 (1 occurrence(s)): `'DAT_1400171d0': undeclared identifier`

- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:196>): 1 occurrence(s); locations 196:13

#### C3861 (2 occurrence(s)): `'LoadStringW': identifier not found`

- [FUN_1400013F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400013F0/FUN_1400013F0.cpp:45>): 2 occurrence(s); locations 45:18, 46:11

### Generated syntax or declaration is invalid (28 diagnostics, 3 artifacts)

Inspect the earliest syntax failure in each affected translation unit/header first; later diagnostics can cascade. Compare source artifacts to the no-PDB Ghidra report as a reference and fix the responsible signature/type/declarator emission rule.

#### C2059 (1 occurrence(s)): `syntax error: 'return'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:53>): 1 occurrence(s); locations 53:3

#### C2059 (1 occurrence(s)): `syntax error: 'while'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:52>): 1 occurrence(s); locations 52:5

#### C2059 (2 occurrence(s)): `syntax error: '>'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:43>): 1 occurrence(s); locations 43:36
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:24>): 1 occurrence(s); locations 24:66

#### C2059 (1 occurrence(s)): `syntax error: '}'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:54>): 1 occurrence(s); locations 54:1

#### C2059 (7 occurrence(s)): `syntax error: ')'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:24>): 6 occurrence(s); locations 24:29, 41:38, 43:40, 43:59, 44:53, 44:63
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:21>): 1 occurrence(s); locations 21:43

#### C2061 (1 occurrence(s)): `syntax error: identifier 'ROUTINE'`

- [C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h:148>): 1 occurrence(s); locations 148:50

#### C2143 (6 occurrence(s)): `syntax error: missing ';' before '{'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:24>): 5 occurrence(s); locations 24:31, 29:27, 33:29, 40:6, 44:65
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:21>): 1 occurrence(s); locations 21:45

#### C2143 (5 occurrence(s)): `syntax error: missing ';' before '}'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:26>): 4 occurrence(s); locations 26:3, 35:5, 36:3, 54:1
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:23>): 1 occurrence(s); locations 23:5

#### C2628 (1 occurrence(s)): `'' followed by '__wchar_t' is illegal (did you forget a ';'?)`

- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:24>): 1 occurrence(s); locations 24:58

#### C2947 (1 occurrence(s)): `expecting '>' to terminate template-argument-list, found '<'`

- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:24>): 1 occurrence(s); locations 24:57

#### C2947 (1 occurrence(s)): `expecting '>' to terminate template-argument-list, found '>>'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:43>): 1 occurrence(s); locations 43:36

#### C3083 (1 occurrence(s)): `'EXCEPTION': the symbol to the left of a '::' must be a type`

- [C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h:148>): 1 occurrence(s); locations 148:39

## Previous Baseline Error-Code Totals

| Code | Count |
| --- | ---: |
| C2039 | 1 |
| C2059 | 12 |
| C2061 | 1 |
| C2065 | 46 |
| C2143 | 11 |
| C2440 | 122 |
| C2628 | 1 |
| C2660 | 52 |
| C2664 | 77 |
| C2947 | 2 |
| C3083 | 1 |
| C3861 | 2 |

## Historical Comparison: Previous Baseline Versus 417-Error Build

| Compiler code | Previous | Current | Fewer diagnostics |
| --- | ---: | ---: | ---: |
| C2039 | 1 | 1 | 0 |
| C2059 | 12 | 12 | 0 |
| C2061 | 1 | 1 | 0 |
| C2064 | 2 | 0 | 2 |
| C2065 | 52 | 46 | 6 |
| C2143 | 11 | 11 | 0 |
| C2146 | 3 | 0 | 3 |
| C2182 | 3 | 0 | 3 |
| C2275 | 3 | 0 | 3 |
| C2365 | 1 | 0 | 1 |
| C2440 | 134 | 122 | 12 |
| C2628 | 1 | 1 | 0 |
| C2660 | 97 | 52 | 45 |
| C2664 | 87 | 77 | 10 |
| C2860 | 2 | 0 | 2 |
| C2947 | 2 | 2 | 0 |
| C3083 | 1 | 1 | 0 |
| C3861 | 4 | 2 | 2 |

Across matching compiler-code categories, removed errors include 45 C2660, 10 C2664, 12 C2440, 6 C2065, and 2 C3861 diagnostics; all 2 C2064, 3 C2146, 3 C2182, 3 C2275, 1 C2365, and 2 C2860 diagnostics from the previous snapshot are absent. C2059, C2061, C2143, C2628, C2947, C3083, and C2039 remain at their previous counts.

## Previous Baseline Evidence

- Profile: `pnpm run dev:extension:test_analyzers_integration_no_pdb`; existing project reused without migration.
- Target project confirmed through the profile-owned RPC instance: `C:\RE\projects\test_analyzers_integration_no_pdb`, binary `test_analyzers_integration.exe`, x86:LE:64, 343 indexed functions.
- Forced decompilation: `taskQueue/enqueueFunctions` accepted all 343 identities with `forceNativeDecompilation=true`; no unknown or external identities.
- Source regeneration: eight `taskQueue/enqueueSourceFilePage` requests accepted 717 source artifacts; no pending, running, retry-wait, or failed source-refresh tasks remained.
- Compiler command: `cmd.exe /d /c build_materialized_sources.bat` from the project `recode/build`; CMake selected mode `all` and all 717 files. Exit code 1; 328 MSVC diagnostics. Full output was captured at `%TEMP%\\recode-no-pdb-compile-20261121-refresh.log`, parsed into this inventory, and then removed as a temporary task output.

## Fix Priorities

1. Inspect the first parse/declaration errors per file before treating downstream diagnostics as independent.
2. Trace call mismatches to the exact function identity and recovered prototype/ABI; preserve the actual arguments and fix the shared type/signature source.
3. For conversion failures, identify the incorrect recovered source/destination type and keep any emitted cast local to the expression that needs it.
4. Resolve missing identifiers through indexed global/import/type identities and namespace/dependency emission, not name-specific hard-coding or extra unrelated headers.
5. Compare only relevant no-PDB oracle functions/types at `tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb` to distinguish a source-port issue from input/type-recovery or materialization behavior.

## Previous Verification: 2026-11-21 21:31 UTC (243 Errors / 103 Units)

The exact requested profile was started from `C:\RE\re-vscode`. The shell runner later reported `Unknown: ChildProcess.kill`, but the isolated Extension Development Host was observed with the requested project and its unique live backend was independently confirmed at `C:\RE\re`; `project/status` reported `analysisStatus=ready` for `C:\RE\projects\test_analyzers_integration_no_pdb`. The command's terminal status is unobserved and is not represented as a successful shell exit.

`taskQueue/enqueueFunctions(forceNativeDecompilation=true)` accepted 343 internal function tasks, skipped 52 external catalog entries, and reported zero unknown IDs. A subsequent `taskQueue/list` query verified 343 distinct new internal-function runs, all `completed`, with zero non-completed tasks; `taskQueue/runs` verified a sampled run completed on its first attempt. Eight `taskQueue/enqueueSourceFilePage(limit=100)` requests accepted 717 registered artifacts (seven pages of 100, one of 17). All eight corresponding `source_refresh` coordinators completed with `resultKey=source_refresh_complete` and progress totaling 717/717. The final queue had zero pending, running, retry-wait, failed, or active work.

The exact build command was `cmd.exe /d /c build_materialized_sources.bat` from `C:\RE\projects\test_analyzers_integration_no_pdb\recode\build`. CMake reported `Selected 717 read-only source/header files for all mode.` The build exited 1 after 9.889 seconds. It produced **243 errors in 103 function `.cpp` translation units**, **0 header errors**, and **170 warning diagnostics**. All 243 MSVC error lines were parsed from the captured build output; all 243 matched the full file/line/column diagnostic format. The output log was 124,104 bytes and was retained until this grouped inventory was written.

| Compiler code | Previous baseline | Current | Change |
| --- | ---: | ---: | ---: |
| C2039 | 1 | 0 | -1 |
| C2059 | 12 | 0 | -12 |
| C2061 | 1 | 0 | -1 |
| C2065 | 46 | 12 | -34 |
| C2143 | 11 | 0 | -11 |
| C2440 | 122 | 116 | -6 |
| C2446 | 0 | 22 | +22 |
| C2593 | 0 | 2 | +2 |
| C2628 | 1 | 0 | -1 |
| C2660 | 52 | 45 | -7 |
| C2664 | 77 | 46 | -31 |
| C2947 | 2 | 0 | -2 |
| C3083 | 1 | 0 | -1 |
| C3861 | 2 | 0 | -2 |
| **Total** | **328** | **243** | **-85** |

The 243 current diagnostics divide into 91 call arity/argument-type errors (C2660 + C2664), 140 value/operator conversion errors (C2440 + C2446 + C2593), and 12 undeclared identifiers (C2065). Locations below are relative to `C:\RE\projects\test_analyzers_integration_no_pdb\recode\functions\<function>\<function>.cpp` and include exact MSVC line and column. Repeated locations are preserved.

| Code | Exact compiler message | Count | Source locations (`.cpp`:line:column) |
| --- | --- | ---: | --- |
| C2065 | `'DAT_140010dc0': undeclared identifier` | 2 | `FUN_140006690.cpp:29:58, 30:52` |
| C2065 | `'DAT_140010dd0': undeclared identifier` | 2 | `FUN_140006690.cpp:31:53, 32:59` |
| C2065 | `'DAT_140010e20': undeclared identifier` | 1 | `FUN_140006690.cpp:33:60` |
| C2065 | `'DAT_140010e30': undeclared identifier` | 2 | `FUN_140006690.cpp:34:61, 35:62` |
| C2065 | `'DAT_140010e40': undeclared identifier` | 2 | `FUN_140006690.cpp:36:62, 37:62` |
| C2065 | `'heap_graph_published': undeclared identifier` | 1 | `FUN_140001550.cpp:27:3` |
| C2065 | `'heap_published_object': undeclared identifier` | 1 | `FUN_140001500.cpp:24:3` |
| C2065 | `'output_only_global': undeclared identifier` | 1 | `FUN_1400015D0.cpp:10:3` |
| C2440 | `'=': cannot convert from 'const char [14]' to 'undefined8'` | 1 | `FUN_14000819C.cpp:10:16` |
| C2440 | `'=': cannot convert from 'Demangler::__crt_multibyte_data *' to 'uintptr_t'` | 1 | `FUN_140004384.cpp:199:29` |
| C2440 | `'=': cannot convert from 'uintptr_t' to 'int8 *'` | 2 | `FUN_140009A08.cpp:32:26, 33:17` |
| C2440 | `'=': cannot convert from 'uintptr_t' to 're::array<undefined1,32> *'` | 2 | `FUN_140003E08.cpp:44:15, 80:15` |
| C2440 | `'=': cannot convert from 'undefined8 [4]' to 'uintptr_t'` | 1 | `FUN_140008D50.cpp:54:21` |
| C2440 | `'=': cannot convert from 'void *' to 'uintptr_t'` | 2 | `FUN_140009708.cpp:31:31, 35:33` |
| C2440 | `'=': cannot convert from 'void_t' to 'basetsd_h::INT_PTR'` | 1 | `FUN_140003C30.cpp:27:24` |
| C2440 | `'=': cannot convert from 'void_t' to 'int4'` | 10 | `FUN_140002CE8.cpp:27:24, 31:28; FUN_1400052B0.cpp:18:26; FUN_1400063F4.cpp:14:24; FUN_140006420.cpp:21:24; FUN_140006484.cpp:26:24; FUN_140006550.cpp:24:24; FUN_140007104.cpp:36:35, 39:59; FUN_140009170.cpp:31:30` |
| C2440 | `'=': cannot convert from 'void_t' to 'int8'` | 65 | `FUN_140002B38.cpp:25:36; FUN_140002E24.cpp:23:26; FUN_140003300.cpp:111:28, 113:28, 136:28, 144:28; FUN_14000396C.cpp:22:24; FUN_140003FD8.cpp:32:28; FUN_140004FD0.cpp:17:26; FUN_140005004.cpp:17:26; FUN_140005220.cpp:13:24; FUN_14000607C.cpp:12:24; FUN_1400060D0.cpp:16:26, 18:28, 23:26, 26:26; FUN_140006390.cpp:18:26; FUN_140006794.cpp:13:24, 15:26, 22:24; FUN_1400067D0.cpp:14:24, 16:26, 23:30; FUN_140006824.cpp:11:24; FUN_140006838.cpp:11:24; FUN_14000684C.cpp:11:24; FUN_140006864.cpp:11:24; FUN_14000687C.cpp:20:24, 23:24, 25:24; FUN_1400069E8.cpp:20:26, 22:26; FUN_1400076EC.cpp:96:28, 100:28, 102:28, 109:28, 111:30, 113:30, 199:32, 201:32, 226:26; FUN_140007BC4.cpp:47:26, 50:28; FUN_140007F20.cpp:35:24; FUN_14000828C.cpp:31:24, 33:24, 41:24, 43:24, 45:24, 56:24, 58:24; FUN_140008478.cpp:34:28; FUN_140008500.cpp:26:24, 62:24, 64:26; FUN_14000B65C.cpp:22:28, 25:28; FUN_14000B6F2.cpp:23:24, 27:24, 30:24, 35:24; FUN_14000B7BA.cpp:23:24, 25:24; FUN_14000B856.cpp:11:24, 13:26` |
| C2440 | `'=': cannot convert from 'void_t' to 'uint4'` | 2 | `FUN_140005500.cpp:156:36, 162:34` |
| C2440 | `'=': cannot convert from 'void_t' to 'uint8'` | 3 | `FUN_140005500.cpp:54:24, 102:26, 187:30` |
| C2440 | `'=': cannot convert from 'void_t' to 'undefined8'` | 12 | `FUN_140001C30.cpp:93:36; FUN_140004D44.cpp:55:24, 98:26; FUN_140005500.cpp:95:26, 143:32; FUN_14000868C.cpp:21:24; FUN_140008AD0.cpp:15:24; FUN_140008B80.cpp:15:24; FUN_140009170.cpp:45:35, 51:30; FUN_14000A1BC.cpp:223:26; FUN_14000A874.cpp:66:26` |
| C2440 | `'=': cannot convert from 'void_t' to 'winnt_h::LCID'` | 1 | `FUN_140003CB0.cpp:30:27` |
| C2440 | `'=': cannot convert from 'winnt_h::HANDLE' to 'uintptr_t'` | 3 | `FUN_140005400.cpp:17:47; FUN_14000B21C.cpp:21:35; FUN_14000B28C.cpp:29:35` |
| C2440 | `'type cast': cannot convert from 'void_t' to 'code (__cdecl *)'` | 3 | `FUN_140008AD0.cpp:13:12; FUN_140008B20.cpp:12:12; FUN_140008B80.cpp:13:12` |
| C2440 | `'type cast': cannot convert from 'void_t' to 'Demangler::acrt::ptd *'` | 5 | `FUN_140002E68.cpp:33:16, 48:16; FUN_140002EF8.cpp:23:14; FUN_1400046AC.cpp:26:14; FUN_14000470C.cpp:14:12` |
| C2440 | `'type cast': cannot convert from 'void_t' to 'void_t *'` | 1 | `FUN_14000828C.cpp:50:12` |
| C2440 | `'type cast': cannot convert from 'void_t' to 'WinDef_h::LPVOID'` | 1 | `FUN_140007104.cpp:32:14` |
| C2446 | `'!=': no conversion from 'uintptr_t' to 'WinDef_h::LPVOID'` | 18 | `FUN_1400049F0.cpp:29:47, 32:47, 35:47, 38:47, 41:47, 44:47, 47:47, 50:47, 53:47, 56:47, 59:47, 62:47, 65:47; FUN_140004AFC.cpp:21:36, 24:38, 27:38, 30:40, 33:40` |
| C2446 | `'!=': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 1 | `FUN_14000B21C.cpp:24:24` |
| C2446 | `'<': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 2 | `FUN_14000B270.cpp:17:21; FUN_14000B28C.cpp:25:23` |
| C2446 | `'==': no conversion from 'winnt_h::HANDLE' to 'uintptr_t'` | 1 | `FUN_14000B21C.cpp:19:21` |
| C2593 | `'operator =' is ambiguous` | 2 | `FUN_140006690.cpp:29:23, 32:24` |
| C2660 | `'__std_exception_copy': function does not take 1 arguments` | 1 | `FUN_140008160.cpp:13:3` |
| C2660 | `'__vcrt_FlsSetValue': function does not take 1 arguments` | 1 | `FUN_140007104.cpp:36:17` |
| C2660 | `'_CallSettingFrame': function does not take 3 arguments` | 2 | `FUN_14000828C.cpp:50:21; FUN_140008500.cpp:58:7` |
| C2660 | `'_NLG_Notify': function does not take 2 arguments` | 2 | `FUN_140008AD0.cpp:13:20; FUN_140008B20.cpp:12:20` |
| C2660 | `'_NLG_Notify': function does not take 3 arguments` | 5 | `FUN_140006144.cpp:69:9; FUN_140008AD0.cpp:16:3; FUN_140008B50.cpp:9:3; FUN_140008B80.cpp:13:20, 16:3` |
| C2660 | `'acrt::free_locale': function does not take 0 arguments` | 1 | `FUN_140002DA0.cpp:23:13` |
| C2660 | `'acrt::LCMapStringA': function does not take 4 arguments` | 2 | `FUN_14000418C.cpp:105:11, 106:11` |
| C2660 | `'acrt::locale::free_time': function does not take 0 arguments` | 1 | `FUN_140003864.cpp:15:19` |
| C2660 | `'FUN_140001fe0': function does not take 0 arguments` | 1 | `FUN_140002050.cpp:11:3` |
| C2660 | `'FUN_140002b20': function does not take 1 arguments` | 1 | `FUN_140002200.cpp:44:5` |
| C2660 | `'FUN_140003104': function does not take 2 arguments` | 1 | `FUN_14000327C.cpp:9:3` |
| C2660 | `'FUN_140003ca0': function does not take 2 arguments` | 4 | `FUN_140002CE8.cpp:27:11, 31:15, 33:9, 44:5` |
| C2660 | `'FUN_140003ca8': function does not take 3 arguments` | 1 | `FUN_140009708.cpp:45:5` |
| C2660 | `'FUN_140003cb0': function does not take 4 arguments` | 3 | `FUN_140005500.cpp:102:13, 143:19, 187:17` |
| C2660 | `'FUN_140006690': function does not take 4 arguments` | 1 | `FUN_1400076EC.cpp:216:11` |
| C2660 | `'FUN_1400072e8': function does not take 1 arguments` | 1 | `FUN_140006484.cpp:26:11` |
| C2660 | `'FUN_140008f40': function does not take 1 arguments` | 1 | `FUN_1400026B8.cpp:68:5` |
| C2660 | `'FUN_1400090ac': function does not take 2 arguments` | 3 | `FUN_140008204.cpp:14:5; FUN_140008248.cpp:14:5; FUN_140008FB0.cpp:12:5` |
| C2660 | `'FUN_1400090d0': function does not take 0 arguments` | 1 | `FUN_1400090B4.cpp:9:3` |
| C2660 | `'FUN_140009884': function does not take 0 arguments` | 1 | `FUN_140009EE0.cpp:23:7` |
| C2660 | `'FUN_140009cac': function does not take 1 arguments` | 1 | `FUN_140009828.cpp:25:3` |
| C2660 | `'FUN_14000b3e0': function does not take 1 arguments` | 4 | `FUN_140003218.cpp:24:5; FUN_140003300.cpp:140:7; FUN_1400050C4.cpp:47:11; FUN_1400052B0.cpp:18:13` |
| C2660 | `'FUN_14000b3e0': function does not take 2 arguments` | 3 | `FUN_140003300.cpp:137:7; FUN_140003C30.cpp:27:11; FUN_140003DA4.cpp:28:5` |
| C2660 | `'FUN_14000b3e0': function does not take 3 arguments` | 1 | `FUN_140003044.cpp:28:7` |
| C2660 | `'FUN_14000b3e0': function does not take 5 arguments` | 1 | `FUN_1400028C4.cpp:31:3` |
| C2660 | `'FUN_14000b3e0': function does not take 9 arguments` | 1 | `FUN_140003CB0.cpp:34:5` |
| C2664 | `'re::array<undefined1,32> *FUN_140005c80(re::array<undefined1,32> *,uint1,uint8)': cannot convert argument 1 from 'uintptr_t' to 're::array<undefined1,32> *'` | 2 | `FUN_140003E08.cpp:40:7, 113:5` |
| C2664 | `'size_t _msize_base(void *) noexcept': cannot convert argument 1 from 'int8' to 'void *'` | 1 | `FUN_1400059D0.cpp:23:15` |
| C2664 | `'undefined1 **_updatetlocinfoEx_nolock(int8 *,undefined1 **)': cannot convert argument 2 from 'uintptr_t' to 'undefined1 **'` | 1 | `FUN_14000396C.cpp:26:15` |
| C2664 | `'void_t __except_validate_context_record(int8)': cannot convert argument 1 from 'excpt_h::_CONTEXT *' to 'int8'` | 1 | `FUN_140007F20.cpp:34:3` |
| C2664 | `'void_t acrt::locale::free_lc_time_if_unreferenced(WinDef_h::LPVOID)': cannot convert argument 1 from 'undefined8' to 'WinDef_h::LPVOID'` | 1 | `FUN_1400036C4.cpp:40:17` |
| C2664 | `'void_t acrt::locale::free_numeric(undefined8 *)': cannot convert argument 1 from 'undefined8' to 'undefined8 *'` | 1 | `FUN_1400036C4.cpp:29:21` |
| C2664 | `'void_t FUN_140002030(undefined8 *)': cannot convert argument 1 from 'undefined8 **' to 'undefined8 *'` | 1 | `FUN_1400018B0.cpp:91:3` |
| C2664 | `'void_t FUN_140002080(int8,int4)': cannot convert argument 1 from 'undefined8 [7]' to 'int8'` | 1 | `FUN_1400018B0.cpp:73:3` |
| C2664 | `'void_t FUN_1400020d0(int8,int4)': cannot convert argument 1 from 'undefined8 [4]' to 'int8'` | 1 | `FUN_1400018B0.cpp:70:3` |
| C2664 | `'void_t FUN_1400020e0(int8,undefined4)': cannot convert argument 1 from 'undefined8 [7]' to 'int8'` | 1 | `FUN_1400018B0.cpp:71:3` |
| C2664 | `'void_t FUN_140003044(undefined8 *)': cannot convert argument 1 from 'undefined8' to 'undefined8 *'` | 1 | `FUN_14000300C.cpp:12:3` |
| C2664 | `'void_t FUN_1400035e0(WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'WinDef_h::LPVOID'` | 1 | `FUN_140009828.cpp:34:3` |
| C2664 | `'void_t FUN_140003da4(uint2 *,undefined4)': cannot convert argument 1 from 'undefined8' to 'uint2 *'` | 1 | `FUN_140003CB0.cpp:30:14` |
| C2664 | `'void_t FUN_140004b68(undefined8 *,int8)': cannot convert argument 1 from 'int8' to 'undefined8 *'` | 10 | `FUN_140004B9C.cpp:14:5, 15:5, 16:5, 17:5, 18:5, 22:5, 23:5, 24:5, 25:5, 26:5` |
| C2664 | `'void_t FUN_140005050(int8 *,int8 *)': cannot convert argument 1 from '__int64' to 'int8 *'` | 2 | `FUN_140003044.cpp:39:5, 41:3` |
| C2664 | `'void_t FUN_140005a98(uint4,uint4,undefined8,undefined4)': cannot convert argument 3 from 'undefined4 *' to 'undefined8'` | 2 | `FUN_140005500.cpp:156:23, 162:21` |
| C2664 | `'void_t FUN_140006078(undefined8,code (__cdecl *))': cannot convert argument 2 from 'int8' to 'code (__cdecl *)'` | 1 | `FUN_140006008.cpp:23:7` |
| C2664 | `'void_t FUN_1400072e8(int8,uint8 *)': cannot convert argument 1 from '_s_FuncInfo *' to 'int8'` | 1 | `FUN_140006420.cpp:21:11` |
| C2664 | `'void_t FUN_14000889c(undefined8,code (__cdecl *),undefined8)': cannot convert argument 1 from 'void_t *' to 'undefined8'` | 1 | `FUN_140007558.cpp:35:5` |
| C2664 | `'void_t FUN_1400090d0(WinDef_h::LPVOID)': cannot convert argument 1 from 'undefined8' to 'WinDef_h::LPVOID'` | 1 | `FUN_140008C58.cpp:10:5` |
| C2664 | `'void_t FUN_1400094e0(undefined2 *,uint1 *,uint8,uint4 *,int8)': cannot convert argument 4 from '__int64' to 'uint4 *'` | 1 | `FUN_140009170.cpp:31:17` |
| C2664 | `'void_t FUN_140009890(int8)': cannot convert argument 1 from 'int4 *' to 'int8'` | 1 | `FUN_140009EE0.cpp:25:7` |
| C2664 | `'void_t FUN_14000996c(undefined8,undefined8 *,undefined8 *,undefined8 *)': cannot convert argument 2 from 'int8 *' to 'undefined8 *'` | 1 | `FUN_140009A08.cpp:43:9` |
| C2664 | `'void_t operator_(undefined8,undefined4 *,undefined8 *,undefined4 *)': cannot convert argument 3 from 'Demangler::acrt::ptd ***' to 'undefined8 *'` | 1 | `FUN_140002C18.cpp:38:3` |
| C2664 | `'void_t operator__(undefined8,int4 *,undefined8 *,int4 *)': cannot convert argument 2 from 'undefined4 *' to 'int4 *'` | 1 | `FUN_140002C18.cpp:39:3` |
| C2664 | `'void_t operator__2(undefined8,undefined4 *,undefined8,undefined4 *)': cannot convert argument 3 from 'undefined4 **' to 'undefined8'` | 1 | `FUN_140003104.cpp:52:3` |
| C2664 | `'WinDef_h::BOOL KERNEL32_DLL::CloseHandle(winnt_h::HANDLE)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `FUN_14000B270.cpp:18:19; FUN_14000B28C.cpp:26:21` |
| C2664 | `'WinDef_h::BOOL KERNEL32_DLL::HeapFree(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 1 | `FUN_1400035E0.cpp:26:48` |
| C2664 | `'WinDef_h::BOOL KERNEL32_DLL::WriteConsoleW(winnt_h::HANDLE,void_t *,WinDef_h::DWORD,WinDef_h::LPDWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `FUN_14000B28C.cpp:22:25, 31:27` |
| C2664 | `'WinDef_h::LPVOID KERNEL32_DLL::HeapAlloc(winnt_h::HANDLE,WinDef_h::DWORD,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 2 | `FUN_140003560.cpp:36:30; FUN_140004CB0.cpp:34:30` |
| C2664 | `'WinDef_h::LPVOID KERNEL32_DLL::HeapReAlloc(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'` | 1 | `FUN_140005BD0.cpp:41:34` |

## Previous Run Evidence and Limitations

- The backend worktree had existing uncommitted generator changes; no implementation or generated-source edits were made by this verification. No commit was created.
- Backend `.env` and executable-adjacent `build/.env` had `RECODE_LOG_LEVEL=TRACE`, TRACE overrides for the relevant components, and telemetry enabled; the launch process had no inherited overrides. The extension's backend output did not contain the startup logging-source record, and the Loki query for `service_name="recode-backend"` over the launch interval returned zero streams/chunks/entries. Therefore the expected dotenv source was not claimed as observed startup-record evidence.
- The profile invocation returned the shell-tool error `Unknown: ChildProcess.kill` after an approximately 11-minute wait. The isolated host, exact project workspace argument, unique live backend, backend executable path, and open-project RPC status were independently verified, but the command's process exit result was unavailable.
- `taskQueue/enqueueFunctions`: accepted 343, skippedExternal 52, unknown 0; force-native operation `op_deb55a6a2d094e91a1e69f5069f295c5`.
- Function-task verification: 343 unique forced internal-function runs completed, zero failed/non-completed; sampled completed run `taskId=375`, function `FUN_14000B880`, attempt count 1, operation `op_da219e08321d9e08ec54bcad8430acc3`.
- Source refresh: eight 100-item bounded pages at project revision 4649 admitted 717 total files; coordinator task IDs 1068-1075 completed with 717/717 progress and `source_refresh_complete`; final queue counts were all zero for pending, running, retry-wait, and failed.
- Generated build selection: `materialized_sources.json` was `mode=all` with `includeAllHeaders=true`, matching the available `sdk/patch/materialized_sources.json.in` template. The generated batch's CMake integration reads the generated build JSON.
- Compiler: selected 717 artifacts; exit code 1 after 9.889 seconds; 243 errors / 103 function `.cpp` units / 0 header errors / 170 warnings. All error lines were parsed and grouped above. The temporary 124,104-byte build log was deleted after this report update.

## Rejected Experiment: 2026-11-21 22:04 UTC (IAT-Experiment Round, 260 Errors / 110 Units)

This round tested the IAT jump experiment in the backend built from `services/decompiler/decompiler_service.cppm`. Before refreshing, source timestamp was 21:34:02 UTC; the backend executable was rebuilt at 21:46:48 UTC and new profile PID `13840` loaded it at 21:46:59 UTC. The previous profile-owned backend PID `74064` was stopped only after matching its executable path, RPC instance, and project. The exact profile-owned RPC instance was `op_6d0a4383a2d499988fd166e3f073e5b9`, with project `C:\RE\projects\test_analyzers_integration_no_pdb` open and ready. The shell launch again returned `Unknown: ChildProcess.kill`; executable timestamp, process path/PID, Code profile project argument, RPC discovery, project status, and the startup record independently confirmed rebuild and launch. Loki startup telemetry reported both log-level sources as `dotenv`.

Forced native decompilation accepted 343 internal functions (395 catalog IDs, 52 external IDs skipped, zero unknown). All 343 distinct function runs completed. Eight bounded source pages accepted all 717 registrations at revision 4649; their eight `source_refresh_complete` tasks completed 717/717 with an idle, failure-free queue. The build script selected the full `mode=all`, `includeAllHeaders=true` manifest. `cmd.exe /d /c build_materialized_sources.bat`, run once from the project build directory, exited 1 after **10.099 seconds**. It selected **717 artifacts** and produced **260 errors across 110 function `.cpp` translation units**, **zero header errors**, and **169 warnings**.

| Compiler code | Prior 243/103 run | Current | Delta |
| --- | ---: | ---: | ---: |
| C2065 | 12 | 12 | 0 |
| C2440 | 116 | 111 | -5 |
| C2446 | 22 | 22 | 0 |
| C2593 | 2 | 2 | 0 |
| C2660 | 45 | 50 | +5 |
| C2664 | 46 | 53 | +7 |
| C3861 | 0 | 10 | +10 |
| **Total** | **243** | **260** | **+17** |

There are **204 identical code/message/source/line/column diagnostics**, **56 current-only locations**, and **39 previous locations no longer in error**, reconciling 243 - 39 + 56 = 260. “Current-only” is an exact-location comparison; some are shifted line locations for an existing diagnostic group, not necessarily a new semantic defect. The prior section above preserves the full 243-location baseline. The following compact delta does not repeat those unchanged 204 diagnostics. Location shorthand is `functions/<function>/<function>.cpp:line:column`, relative to the project's `recode` directory.

### Current-Only Diagnostic Locations (56)

| Count | Code and exact message | Current locations |
| ---: | --- | --- |
| 5 | C2440: `'=': cannot convert from 'void_t' to 'undefined8'` | `FUN_140005500.cpp:100:26, 150:32; FUN_140009170.cpp:31:30, 48:35, 56:30` |
| 4 | C2660: `'FUN_1400035e0': function does not take 0 arguments` | `FUN_1400036C4.cpp:20:7, 24:7, 42:7, 46:7` |
| 4 | C2664: `'void_t FUN_1400035e0(WinDef_h::LPVOID)': cannot convert argument 1 from 'int8' to 'WinDef_h::LPVOID'` | `FUN_1400036C4.cpp:31:5, 32:5, 33:5, 52:3` |
| 4 | C2664: `'void_t FUN_1400035e0(WinDef_h::LPVOID)': cannot convert argument 1 from 'undefined8' to 'WinDef_h::LPVOID'` | `FUN_1400036C4.cpp:27:5, 28:5, 34:5, 43:7` |
| 3 | C2440: `'=': cannot convert from 'void_t' to 'uint8'` | `FUN_140005500.cpp:58:24, 109:26, 194:30` |
| 3 | C2660: `'FUN_140003cb0': function does not take 4 arguments` | `FUN_140005500.cpp:109:13, 150:19, 194:17` |
| 3 | C3861: `'LeaveCriticalSection': identifier not found` | `FUN_140003A60.cpp:9:3; FUN_140009890.cpp:8:3; FUN_140009D80.cpp:8:3` |
| 3 | C3861: `'EnterCriticalSection': identifier not found` | `FUN_140003A44.cpp:9:3; FUN_140009884.cpp:8:3; FUN_140009D58.cpp:8:3` |
| 3 | C2660: `'FUN_140003c8c': function does not take 0 arguments` | `FUN_140002E24.cpp:23:13; FUN_140002E68.cpp:33:39; FUN_140002EF8.cpp:23:37` |
| 2 | C2440: `'=': cannot convert from 'void_t' to 'int4'` | `FUN_140004D44.cpp:54:24, 96:26` |
| 2 | C2660: `'FUN_140004ed4': function does not take 4 arguments` | `FUN_140004D44.cpp:54:11, 96:13` |
| 2 | C2440: `'=': cannot convert from 'void *' to 'uintptr_t'` | `FUN_140009708.cpp:33:31, 37:33` |
| 2 | C2660: `'FUN_140005a98': function does not take 4 arguments` | `FUN_140005500.cpp:163:23, 169:21` |
| 2 | C2440: `'=': cannot convert from 'void_t' to 'uint4'` | `FUN_140005500.cpp:163:36, 169:34` |
| 1 | C2664: `'void_t FUN_14000996c(undefined8,int8 *,undefined8 *,int8 *)': cannot convert argument 3 from 'int8 **' to 'undefined8 *'` | `FUN_140009A08.cpp:43:9` |
| 1 | C3861: `'WideCharToMultiByte': identifier not found` | `FUN_140005A98.cpp:51:3` |
| 1 | C3861: `'HeapSize': identifier not found` | `FUN_140005B80.cpp:24:11` |
| 1 | C3861: `'TlsGetValue': identifier not found` | `FUN_140008A1C.cpp:27:3` |
| 1 | C2664: `'void_t acrt::add_locale_ref(int8)': cannot convert argument 1 from 'Demangler::__crt_locale_data *' to 'int8'` | `FUN_140002DA0.cpp:28:11` |
| 1 | C2440: `'=': cannot convert from 'winnt_h::PVOID' to 'int8'` | `FUN_140002E24.cpp:23:26` |
| 1 | C2660: `'acrt::release_locale_ref': function does not take 0 arguments` | `FUN_140002DA0.cpp:20:11` |
| 1 | C2664: `'WinDef_h::BOOL FUN_140003ca0(WinDef_h::DWORD,winnt_h::PVOID)': cannot convert argument 2 from 'unsigned __int64' to 'winnt_h::PVOID'` | `FUN_140002CE8.cpp:27:11` |
| 1 | C2440: `'=': cannot convert from 'Demangler::__crt_multibyte_data *' to 'uintptr_t'` | `FUN_140004384.cpp:196:29` |
| 1 | C3861: `'MultiByteToWideChar': identifier not found` | `FUN_140004ED4.cpp:39:3` |
| 1 | C2664: `'void_t FUN_140003e08(undefined8,int4 *,undefined8 *,int4 *)': cannot convert argument 2 from 'undefined4 [2]' to 'int4 *'` | `FUN_140004384.cpp:194:11` |
| 1 | C2664: `'void_t acrt::locale::free_numeric(undefined8 *)': cannot convert argument 1 from 'undefined8' to 'undefined8 *'` | `FUN_1400036C4.cpp:25:21` |
| 1 | C2664: `'void_t acrt::locale::free_lc_time_if_unreferenced(WinDef_h::LPVOID)': cannot convert argument 1 from 'undefined8' to 'WinDef_h::LPVOID'` | `FUN_1400036C4.cpp:36:17` |
| 1 | C2664: `'void_t operator__(undefined8,undefined4 *,undefined8 *,undefined4 *)': cannot convert argument 3 from 'Demangler::acrt::ptd ***' to 'undefined8 *'` | `FUN_140002C18.cpp:39:3` |

### Prior Locations No Longer in Error (39)

| Count | Prior code/message | Prior locations |
| ---: | --- | --- |
| 7 | C2440: `void_t` to `undefined8` | `FUN_140001C30.cpp:93:36; FUN_140004D44.cpp:55:24, 98:26; FUN_140005500.cpp:95:26, 143:32; FUN_140009170.cpp:45:35, 51:30` |
| 4 | C2660: `'FUN_140003ca0': function does not take 2 arguments` | `FUN_140002CE8.cpp:27:11, 31:15, 33:9, 44:5` |
| 3 | C2660: `'FUN_140003cb0': function does not take 4 arguments` | `FUN_140005500.cpp:102:13, 143:19, 187:17` |
| 3 | C2440: `void_t` to `uint8` | `FUN_140005500.cpp:54:24, 102:26, 187:30` |
| 3 | C2440: `void_t` to `int4` | `FUN_140002CE8.cpp:27:24, 31:28; FUN_140009170.cpp:31:30` |
| 2 | C2664: `'void_t FUN_140005a98(uint4,uint4,undefined8,undefined4)': cannot convert argument 3 from 'undefined4 *' to 'undefined8'` | `FUN_140005500.cpp:156:23, 162:21` |
| 2 | C2440: `void_t` to `uint4` | `FUN_140005500.cpp:156:36, 162:34` |
| 2 | C2440: `type cast` from `void_t` to `Demangler::acrt::ptd *` | `FUN_140002E68.cpp:33:16; FUN_140002EF8.cpp:23:14` |
| 2 | C2440: `void *` to `uintptr_t` | `FUN_140009708.cpp:31:31, 35:33` |
| 1 | C2664: `'void_t FUN_140002080(int8,int4)': cannot convert argument 1 from 'undefined8 [7]' to 'int8'` | `FUN_1400018B0.cpp:73:3` |
| 1 | C2664: `'void_t acrt::locale::free_numeric(undefined8 *)': cannot convert argument 1 from 'undefined8' to 'undefined8 *'` | `FUN_1400036C4.cpp:29:21` |
| 1 | C2664: `'void_t FUN_14000996c(undefined8,undefined8 *,undefined8 *,undefined8 *)': cannot convert argument 2 from 'int8 *' to 'undefined8 *'` | `FUN_140009A08.cpp:43:9` |
| 1 | C2664: `'void_t operator__(undefined8,int4 *,undefined8 *,int4 *)': cannot convert argument 2 from 'undefined4 *' to 'int4 *'` | `FUN_140002C18.cpp:39:3` |
| 1 | C2664: `'void_t FUN_1400094e0(undefined2 *,uint1 *,uint8,uint4 *,int8)': cannot convert argument 4 from '__int64' to 'uint4 *'` | `FUN_140009170.cpp:31:17` |
| 1 | C2660: `'__std_exception_copy': function does not take 1 arguments` | `FUN_140008160.cpp:13:3` |
| 1 | C2440: `void_t` to `int8` | `FUN_140002E24.cpp:23:26` |
| 1 | C2440: `'=': cannot convert from 'Demangler::__crt_multibyte_data *' to 'uintptr_t'` | `FUN_140004384.cpp:199:29` |
| 1 | C2664: `'void_t acrt::locale::free_lc_time_if_unreferenced(WinDef_h::LPVOID)': cannot convert argument 1 from 'undefined8' to 'WinDef_h::LPVOID'` | `FUN_1400036C4.cpp:40:17` |
| 1 | C2660: `'FUN_140003ca8': function does not take 3 arguments` | `FUN_140009708.cpp:45:5` |
| 1 | C2660: `'acrt::locale::free_time': function does not take 0 arguments` | `FUN_140003864.cpp:15:19` |

### Wrapper and Regression Findings

The pre-refresh snapshot captured two previously untyped IAT tail-jump wrappers. Both changed from `void_t(void)` plus `re::unverified_call_target(void (*)(void))` to typed Windows API calls:

| Wrapper | Before | After | Outcome |
| --- | --- | --- | --- |
| `FUN_140003C8C` | `void_t(void)` | `PVOID __stdcall FUN_140003c8c(DWORD)`, calls `KERNEL32_DLL::FlsGetValue` | Interface now matches the oracle's pointer return and one `uint4` parameter. Three callers still call with zero arguments (`FUN_140002E24:23:13`, `FUN_140002E68:33:39`, `FUN_140002EF8:23:37`); `FUN_140002E24:23:26` also assigns the pointer result to `int8` (C2440). This contributes four current-only errors. |
| `FUN_140003CA0` | `void_t(void)` | `BOOL __stdcall FUN_140003ca0(DWORD,PVOID)`, calls `KERNEL32_DLL::FlsSetValue` | Interface matches the oracle's `int4(uint4,void_t*)` semantics. Four old no-argument C2660 call errors disappeared; the remaining call at `FUN_140002CE8:27:11` passes `unsigned __int64` instead of `PVOID` (one C2664). |

Other prototype changes expose unadapted call sites: `FUN_140005A98` now has the oracle's eight parameters (the prior diagnostic identified a four-parameter declaration), but two callers still pass four arguments; `FUN_140004ED4` has six parameters, while two callers pass four, and its generated header still declares `void_t` despite the oracle's `int4` return. `FUN_1400035E0` currently accepts `LPVOID`, matching the `_free_base(void_t*)` oracle, but `FUN_1400036C4` has four zero-argument calls and eight pointer-argument mismatches. Its pre-refresh header was not snapshotted, so its exact signature delta is not asserted. `FUN_140003CB0` still has three four-argument C2660 call-site errors. The prior `HeapFree` handle-type mismatch inside `FUN_1400035E0` also remains.

The ten new C3861 diagnostics are missing `EnterCriticalSection` (3), `LeaveCriticalSection` (3), `WideCharToMultiByte` (1), `HeapSize` (1), `TlsGetValue` (1), and `MultiByteToWideChar` (1). These unresolved imported API names are a further compile regression in this experiment.

## Rejected Experiment Evidence and Limitations

- The old profile-owned PID `74064` at `C:\RE\re\build\recode-backend.exe` was verified through process path, RPC instance, profile, and project identity, then stopped alone before rebuild. New backend PID `13840` launched the rebuilt exact path after `decompiler_service.cppm` mtime 21:34:02 UTC; executable mtime was 21:46:48 UTC, process start 21:46:59 UTC. RPC instance `op_6d0a4383a2d499988fd166e3f073e5b9` reported the requested project open/ready.
- Loki startup telemetry aligned with PID 13840 creation and reported `global_level_source=dotenv`, `component_levels_source=dotenv`; TRACE was enabled and inherited logging overrides were unset.
- The exact profile command was invoked once with a finite timeout and returned `Unknown: ChildProcess.kill`, but the backend was actually rebuilt/launched as verified above. No tracked background process and no duplicate profile launch were used.
- `taskQueue/enqueueFunctions(forceNativeDecompilation=true)`: accepted 343 internal functions, skipped 52 external catalog identities, unknown 0. A 500-row `taskQueue/list` verified 343 distinct post-launch function runs, all completed. `taskQueue/runs` confirmed a sampled run completed on attempt 1.
- Eight `taskQueue/enqueueSourceFilePage(limit=100)` calls admitted exactly 717 files at revision 4649 (100,100,100,100,100,100,100,17). All eight refresh coordinators completed 717/717 with `source_refresh_complete`; final queue status had zero pending/running/retry/failed work.
- `recode/build/materialized_sources.json` was `mode=all` with `includeAllHeaders=true`, matching the available `sdk/patch/materialized_sources.json.in` template. The build output selected all 717 artifacts.
- Generated build: exit 1, 10.099 s, 260 errors/110 function `.cpp` units/0 header errors/169 warnings. Exact code totals are in the table above; the unchanged baseline location inventory plus the exact-location delta tables fully reconcile the new total.
- After this compile exposed the IAT experiment regression, the main agent removed that isolated IAT experiment from the current source; the 260/110 result is retained as experimental evidence and does not describe the currently retained source snapshot. No code was changed by this verification.
- The temporary build log was retained until counts and exact location deltas were extracted and is to be removed after the execution report records cleanup. No generated artifacts or build outputs are to be removed.
