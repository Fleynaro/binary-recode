# Main Checkout Migration MASM Runtime Validation

## Task Statement

In the main checkout `C:\RE\re`, inspect the user's latest commits and related task before changing code. Run the paired `dev:extension:migration` profile, decompile all functions, and build a MASM-only executable from all generated `.asm` artifacts. Test functions selectively using a temporary assembly harness instead of starting with `fixture_entry`; include `memset`. Create a detailed Markdown report that identifies which functions execute successfully and which fail. Investigate the remaining `Ped` vtable issue shown in the user's screenshot: determine why the constructor's assembly uses a copied local `.rdata` label instead of the existing global vtable symbol, and make a minimal, general fix in MASM materialization so available globals are referenced. Keep fixes focused, avoid analyzer rewrites and per-function/address special cases, and validate the migration, compilation, linking, and selected runtime cases.

The user explicitly requires individual runtime checks and per-function problem/fix reporting for `filler_engine_a`, `filler_engine_b`, `filler_engine_c`, `filler_engine_d`, `resource_lookup`, `system_calls`, `abort_path_one`, `abort_path_two`, `abort_path_three`, `engine_tick`, `invoke_callback`, `snapshot_eight_argument_caller`, and `snapshot_damage`. Include `memset` and the `Ped` constructor/vtable case in the selective checks. For each item, record the problem, recommended general solution, implemented status, and retest result.

The user attached a screenshot of `recode/functions/engine/Ped/FUN_140001ED0/FUN_140001ED0.asm`. It shows the constructor `?Ped@Ped@engine@@YAPE...` storing `LEA RAX,[L_rdata_ram_14000c348]` into the object's vtable slot. The generated companion then declares a local `.rdata` label `L_rdata_ram_14000c348` with the comment `Unresolved copied address field at ram:0x14000c348; original address suppressed.` and emits `DB 1 DUP (0)`. The user says this address is the global vtable and expects the constructor to use that global symbol.

## Execution Timeline

- 2026-11-26 13:55:21 UTC: Created this report in the main checkout before inspecting commits or running builds.
- 2026-11-26: Launched `pnpm run dev:extension:migration` from the paired frontend checkout. It completed successfully and opened an isolated migration project at `%LOCALAPPDATA%\Temp\re-real-migration-bS0SJJ`; the backend reused the unchanged main-checkout build.
- 2026-11-26: Started project-wide decompilation with `rpc-agent call ... taskQueue/startDecompileAll "{}"`. Follow-up `taskQueue/status` confirmed 355/355 eligible functions completed, zero pending/running/failed, and decompilation readiness true (356 total functions in the project).
- 2026-11-26: Initial fresh output reproduces the vtable issue in `FUN_140001ED0.asm`: it uses a local `L_rdata_ram_14000c348` and emits one zero byte for the unresolved pointer field. The global exists in generated source and `recode/asm/rdata.asm` as `?__7Ped_engine_6B@@3PEAXEA`; root-cause analysis is in progress.

## Implementation Details

The first and second migration profile outputs are in `%LOCALAPPDATA%\Temp\re-real-migration-bS0SJJ` and `%LOCALAPPDATA%\Temp\re-real-migration-Fn0wWM`; each completed decompilation for 355/355 eligible functions. The third completed migration output, used for final runtime validation, is `%LOCALAPPDATA%\Temp\re-real-migration-n0Beds`; the current observability verification output is `%LOCALAPPDATA%\Temp\re-real-migration-lQL0W5`. The fresh generated `rdata.asm` defines the expected vtable linker identity `?__7Ped_engine_6B@@3PEAXEA`; the generated C++ global definition is owned by `globals/rdata/_global/default.cpp` (`Symbols:1390`).

Added instrumentation in [`runtime/rpc/backend_source_rpc_masm.cppm`](../runtime/rpc/backend_source_rpc_masm.cppm): spans for input capture, global-candidate construction, copied-data ownership, actual global-owner lookup, rendering, and publication; aggregate counters for candidate filtering and ownership decisions; and bounded (16 per companion) events for unresolved ranges and exact-global aliases. Rendering emits up to 16 materialization-diagnostic events, each capped at 512 bytes, so Grafana can show why a generated companion is not compile-ready. The existing warning includes the source path. Address-to-global lookup remains in MASM artifact publication; the shared renderer consumes resolved linker identities and emits final assembly.

Grafana Tempo trace `cbd2079744f5ed34fe0292a21f1fe09d` for `functions/engine/Ped/FUN_140001ED0/FUN_140001ED0.cpp` confirmed the new exact-global alias event (`Symbols:1390`, linker name `?__7Ped_engine_6B@@3PEAXEA`, source address `ram:14000c348`). The copied-data ownership span recorded one exact-global redirection, while the resulting `.asm` references the global directly. This trace also showed two other renderer diagnostics for the constructor. The current backend instrumentation now records up to 16 bounded diagnostic texts per artifact; the new migration will reveal whether those diagnostics remain and what they say.

Expanded observability in [`runtime/rpc/backend_source_rpc_masm.cppm`](../runtime/rpc/backend_source_rpc_masm.cppm) with bounded stage spans for signature recovery, instruction capture, linker identity/type closure, reference capture, switch-table resolution, and read-only range/relocation capture. Each span records a source path and aggregate counts, then closes immediately after that stage. There is no per-instruction telemetry and no new materialization behavior branch. Instrumentation remains at the RPC boundary, where source-database resolution decisions and the Grafana operation context are available; the renderer stays deterministic and database-free.

## Problems and Resolutions

- `FUN_140001ED0.asm` initially used `L_rdata_ram_14000c348` and serialized its unresolved pointer field as zero. Fresh migration confirmed the generated global object and a public matching MASM linker symbol exist. Grafana showed the owner was resolved exactly, then the local copy was retained because the global has no usable extent; that local-data reference took precedence in instruction materialization. The shared MASM materializer now accepts an exact global alias identity on a copied-data range. When a local-data operand points at a range whose start exactly matches a generated global but no global extent is known, it renders the operand against that global and omits the duplicate private `.rdata` bytes. This uses neither a function/address special case nor an instruction-specific branch. The focused materializer test and runtime constructor/vtable probe passed.
- The task queue status command was first queried after `startDecompileAll`; it confirmed completion, so no retry was necessary. A separate `source/tree/status` query returned `idle` and no errors, while the fresh source tree already contains all 356 ASM companions.
- An initial `rpc-agent --help` attempt was not supported by the script's mandatory `Mode` parameter; command usage is documented in `runtime/rpc/rpc-agent.ps1`. An initial `taskQueue/runs` call also supplied malformed JSON through PowerShell quoting; no project state was changed. Use `call-file` for JSON parameters containing quoted string values.

## Validation

- `pnpm run dev:extension:migration` — passed; 10.1 seconds, isolated migration project opened.
- `taskQueue/status` after `taskQueue/startDecompileAll` — passed: 355/355 eligible functions complete; zero failed/pending/running; analysis/decompilation ready.
- `source/tree/status` — idle, no errors; fresh output has 356 function `.asm` files.
- `CMAKE_BUILD_PARALLEL_LEVEL=4 .\build.bat rpc_compile` — passed; 165 seconds, rebuilt `recode_runtime_rpc` and dependencies including the MASM source publisher. Only pre-existing analyzer DLL-interface warnings appeared. No tests were run by this command.
- `git diff --check` — passed before the RPC compile. The instrumentation build succeeded, so the telemetry code compiles.
- MASM compile/link and runtime harness results are listed in the validation addendum below.
- Final post-instrumentation profile, MASM build, runtime probes, and Grafana evidence are recorded in the validation addendum below.

## Performance and Process Reflection

Total elapsed time from report start (13:55:21 UTC) through final checks (about 15:18 UTC) was approximately 83 minutes. The latest RPC build took 104.7 seconds; the migration frontend/backend profile took 97.8 seconds after a 7.8-second failed attempt caused by a stale backend lock. Decompilation completed 355 eligible functions within about 25 seconds after project readiness; its first start request was rejected while indexing was still in progress. The final all-ASM build took 7.9 seconds, and the 15 isolated harness probes took 43.2 seconds. Grafana verification used six span searches and one detailed trace inspection. Earlier, the focused materializer test had a failed assertion because it expected an empty `.rdata` segment while a separate private relocation holder legitimately kept that segment; correcting the assertion made both the focused CTest and direct test pass. The first profile attempt failed because the previous backend held build outputs; stopping that exact process fixed the environmental issue. A malformed MASM build command failed in 0.1 seconds due to shell quoting and was rerun successfully. Earlier Visual Studio object paths exceeded `ml64` limits and one Ninja attempt selected ambient Clang; MSVC Ninja with a short external build directory resolved both. The final full MASM build and all 15 probes ran once against the newest generated files. A similar task would be faster by stopping the previous profile backend before invoking the paired profile and reusing a prevalidated Ninja/MSVC wrapper.

## Final Outcome

The general exact-global alias fix is implemented in the MASM materialization service and passed its focused test. The latest migration indexed and decompiled all eligible functions, generated 395 ASM inputs, linked a MASM-only executable, and passed all 15 isolated function/behavior probes. The screenshot's `Ped` vtable uses the generated global, and the constructor probe verified the object's vtable pointer. Grafana exposes stage-level metrics and bounded diagnostics. One unrelated, nonfatal missing linker identity remains visible on the Ped trace. The temporary executable used isolated test entry points; the original `fixture_entry` was not run.

## Validation Addendum

- The selected-source manifest in the generated migration project includes `.asm` only under `asm/`, `functions/`, `classes/`, `globals/`, and `types/`; `includeAllHeaders` is false. CMake reported the selection as MASM-only and compiled no `.h` or `.cpp` files.
- The full MASM build assembled 395 files, generated `kernel32.lib` and `user32.lib`, and linked `ReCodeMaterializedSources.exe`. The Visual Studio generator's deep object path exceeded `ml64` limits; Ninja plus the short external build path `C:\masm-build-n0Beds` succeeded.
- Function-level results from separate temporary MASM entry harnesses:

| Function/case | Observed issue | General resolution | Fixed/retested |
|---|---|---|---|
| `filler_engine_a` | None in this probe | No fix needed | Passed, exit 0 |
| `filler_engine_b` | None in this probe | No fix needed | Passed, exit 0 |
| `filler_engine_c` | None in this probe | No fix needed | Passed, exit 0 |
| `filler_engine_d` | None in this probe | No fix needed | Passed, exit 0 |
| `resource_lookup` | None in this probe | No fix needed | Passed, exit 0 |
| `system_calls` | None in this probe | No fix needed | Passed, exit 0 |
| `abort_path_one` | None with the fixture's default selector | No fix needed | Passed, exit 0 |
| `abort_path_two` | None with the fixture's default selector | No fix needed | Passed, exit 0 |
| `abort_path_three` | None with the fixture's default selector | No fix needed | Passed, exit 0 |
| `engine_tick` | None with a valid banner pointer | No fix needed | Passed, exit 0 |
| `invoke_callback` | Global callback-table reference previously resolved through a local copy; exact global alias is now used | Redirect copied-data fallback references to the exact generated global linker identity | Passed for table indices 0–3, exit 0 |
| `snapshot::eight_argument_caller` | None in this probe | No fix needed | Passed; validated return 37 for arguments 1–8 |
| `snapshot::damage` | Null and non-null paths both need to preserve valid object/stack inputs | No fix needed | Passed; validated 43 and -1 returns |
| `memset` | Decompiled name has no source-like parameter spelling, but decoded body uses the Windows x64 `RCX/RDX/R8` convention | Probe with valid buffer/fill/length following decoded ABI | Passed; first and last buffer bytes became `0x5A` |
| `engine::Ped::Ped` vtable path | Exact vtable global had unknown extent, so one-byte local fallback took precedence | Exact-start global alias in the shared MASM materializer; no function/address mnemonic special case | Passed; object vtable pointer matched `?__7Ped_engine_6B@@3PEAXEA` |

- Grafana Tempo trace `cbd2079744f5ed34fe0292a21f1fe09d` captured the old-code-path cause and alias action: global id `Symbols:1390`, linker name `?__7Ped_engine_6B@@3PEAXEA`, exact address `ram:14000c348`, zero known extent, one redirected exact-global range. The new trace layout also adds a separate `source.file.masm.global_owner_resolution` span and bounded diagnostic events (`16` events maximum per file, `512` bytes maximum per diagnostic).
- Fresh Grafana trace evidence from the final migration: `13a7d0393daa4f7a1683d01b26532405`. The new stage spans are searchable by name and source path. Bounded diagnostic events preserve the two unresolved `ghidra-key` references without obscuring that the vtable was resolved correctly.
- The final migration root was `%TEMP%\re-real-migration-HATPro` (project `migration-project-188176711712400`). Indexing reached 356/356. Decompilation task 667 reached 355/355 eligible functions, with zero pending/running/failed counts; one run remained in retry wait after the eligible count completed.
- The six new spans are queryable in Grafana by `name`: `source.file.masm.signature_recovery`, `.instruction_capture`, `.linker_identity`, `.reference_capture`, `.switch_table_resolution`, and `.read_only_capture`. The existing capture, global-resolution, owner-resolution, copied-data ownership, render, and publish spans remain in place.
- The final all-ASM Ninja/MSVC build used a selected manifest with `includeAllHeaders=false` and `.asm` extension rules only. It assembled 395 generated `.asm` files plus one SDK fallback entry `.asm`, generated `kernel32.lib` and `user32.lib`, and linked the 173,568-byte `ReCodeMaterializedSources.exe`; no `.h` or `.cpp` inputs were selected.
- All 15 fresh probes passed with exit code 0; detailed records are in `%TEMP%\re-real-migration-HATPro\recode\build\masm-probe-results\summary.json`.
