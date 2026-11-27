# Default Analyzer Oracle Discrepancy Reduction

## Task Statement

Work in a separate worktree and reduce the differences between the native `default` analyzer run and its oracle as far as practical. Compare behavior with original Ghidra source. Add OpenTelemetry spans/logs where they improve runtime diagnosis and inspect correlated evidence through Grafana. Improve existing analyzer tests and fixtures, including richer cases in the analyzer test data directories, and use `run_ghidra.py` to identify new deltas where appropriate. Examine the Rust `kuna-analysis` analyzer implementations, originally derived from Ghidra and later enhanced/optimized, for transferable test cases or techniques that improve the native analyzer tests. Initially preserve current performance work and keep full GTA5 analysis at or below 15 minutes. Run appropriate focused regressions and, when implementation milestones are ready, the requested broad project validation, including `tests/integration/end_to_end_tests.cppm` test `FunctionReportGenerationWritesAllOracleStyleFiles`.

Latest steering: Raise the analyzer CLI pass watchdog to 50 minutes and prioritize correctness against the Ghidra oracle. Use original Ghidra sources and, when useful, its analyzer runtime plus correlated Grafana OTel traces/logs. Once correctness is achieved, run the full backend test suite and commit if it passes. Only after that milestone, optimize toward 20 minutes while preserving results, including evaluating multithreading for long analyzers.

Latest comparison clarification: the GTA5 oracle includes Aggressive Instruction Finder and Decompiler Switch Analysis, while the current native default comparison disables both. A lower native function count is therefore expected. Focus this phase on body-range differences for functions discovered on both sides; inspect `FUN_xxx.md` instruction flow/JMPs, form concrete hypotheses, and validate them with small fixtures analyzed by both `tests/ghidra_analysis_oracle/data/run_ghidra.py` and the native CLI.

## Execution Timeline
- 2026-10-15 11:56:12 UTC: began the task and created the explicitly requested paired worktrees using `scripts/create_agent_worktree.bat analyzer-oracle-min`.
- Backend: `C:\RE\wt\analyzer-oracle-min\re`, branch `re/analyzer-oracle-min`.
- Frontend: `C:\RE\wt\analyzer-oracle-min\re-vscode`, branch `re-vscode/analyzer-oracle-min`.

- 2026-10-15 11:58–12:02 UTC: reviewed the existing analyzer compatibility audit, the provider-body rebuilding path, and the real PE chained-runtime fixture. The strongest candidate remains that seeded provider functions can keep placeholder bodies unless a reference-driven analyzer reaches them.

- 2026-10-15 12:02–12:03 UTC: generated a fresh Ghidra default-analysis oracle for `test_analyzers_integration.exe` with `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py --input services\\analyzers\\tests\\data\\test_analyzers_integration.exe --output-dir build\\oracle_deltas\\integration_baseline --analyzers default --max-functions 0`. Ghidra reported 356 local functions, 14.54 seconds in `project.analyze()`, and 6.40 seconds generating reports. The input SHA-256 is `0eb606fc5b1ffbeb8aae32a240ce764c8cf731deefb6a31afc3c7f23db9e5532`; artifacts are under the ignored build directory.

- 2026-10-15 12:03–12:04 UTC: inspected Kuna's PE entry and AIF gap tests. Transferable test practices include generated control-flow variants, explicit threshold-boundary cases, and asserting rejected padding is not retained. Started the baseline `analyzer_cli` build/run; it is still executing after the first 30-second command window because this worktree has no preconfigured build tree.

- 2026-10-15 12:06:30 UTC: the native baseline completed in 807 ms. It produced 341 functions, 11,077 instructions, and 6,285 references against 356 Ghidra functions: 271 exact, 70 body-mismatched, 15 missing, and 85 total oracle errors; 63 body mismatches were one-byte placeholders.

- 2026-10-15 12:07-12:09 UTC: inspected `EntryPointAnalyzer.java` in the Ghidra source tree. Its `added()` method finds one-byte functions, disassembles them as a batch, then `fixDummyFunctionBodies()` repairs them. Chose the zero-caller `shutdown_engine` at `0x140001890` for regression coverage; its oracle body is 16 bytes while the native baseline body was one byte.

- 2026-10-15 12:09 UTC: added post-seed-batch repair for completed one-byte function flows, aggregate repair counters to the analyzer span/log, a focused fixture regression, and CLI telemetry initialization/shutdown. Focused build/test, differential rerun, Grafana inspection, and GTA5 timing remain pending.

- 2026-10-15 12:12-12:16 UTC: the first isolated no-return test chose `shutdown_engine`, but without the no-return analyzer it followed the call fall-through and included one padding byte; replaced that case with the disconnected `memset_repstos` REP-loop function, whose exact 16-byte Ghidra body is asserted.

- 2026-10-15 12:16-12:19 UTC: the small native differential improved from 271 to 332 exact functions; body mismatches fell from 70 to 9 and total oracle errors from 85 to 24 in 744 ms. Grafana Tempo returned the correlated `recode-analyzer-cli` trace with 294 spans; its entry-point span took 154.17 ms and recorded 253/253 placeholder body repairs. Loki returned the matching structured repair log.

- 2026-10-15 12:19 UTC: started the complete GTA5 `default` run with `gta5_default_unbounded.json` and the full 99.7 MB Ghidra oracle. At the first 34-second checkpoint it had processed 16,896/85,242 seeds, inspected 2,767,976 flow addresses, and retained 2,407,651 instructions. The 900,000 ms watchdog is active; the run has not completed yet.

- 2026-10-15 12:21-12:24 UTC: the live progress file showed the process advancing through analyzer work rather than stalling: non-returning analysis examined over 3.25 million instructions and 418,251 references, followed by reference-target indexing (2,202,771 of 2,407,200 targets at the 12:24 checkpoint). The run remains within its 900-second watchdog.

- 2026-10-15 12:25 UTC: the real-time oracle progress reports the full 169,485-function index loaded; the in-flight view showed 68,433 exact functions, 13 body mismatches, and 68 detected errors while analysis continued. These are intermediate counters, not final results.

- 2026-10-15 12:26-12:27 UTC: the pipeline moved from non-returning fixed-point work through Microsoft demangling into filler-byte materialization (20,480/24,472 runs at 12:27), at 443 seconds elapsed. One generic OTel SDK error-count warning appeared on the CLI stream; analysis and progress JSON continued normally, so the exporter detail will be checked against Grafana after shutdown.

- 2026-10-15 12:27 UTC: filler processing completed, and the live run entered ASCII string analysis. The oracle index and progress writer remain available; no final delta has been written yet.

- 2026-10-15 12:28-12:29 UTC: the Windows process remained responsive and CPU-active (about 573 CPU seconds at 570 wall seconds). Working set peaked at roughly 14.9 GiB in the sampled window, then measured 14.53 GiB with about 2.05 GiB free system memory; this is high but had started to recede. The latest progress belongs to another `Data Reference` invocation reusing 165,575 cached relocation-backed cells.

- 2026-10-15 12:29 UTC: the live per-analyzer aggregate showed `Non-Returning Functions - Discovered` at 208.84 s across 47 invocations, `Disassemble Entry Points` at 84.59 s, and `Condense Filler Bytes` at 72.53 s across 215 invocations. These are in-flight stage totals; final durations will come from `summary.json`.

- 2026-10-15 12:30 UTC: at 624 seconds elapsed, `Condense Filler Bytes` had completed 255 invocations in 79.4 s, and the pipeline had passed Windows PE external-parameter propagation. The process remained CPU-active at about 14.49 GiB working set; free physical memory was 1.81 GiB in this sample.

- 2026-10-15 12:30:33 UTC: the unrestricted `default` GTA5 pass completed with no timeout: 625.783 s in analysis, 656.774 s total, 132,983 functions, 6,185,347 instructions, and 3,114,561 references. Against the earlier recorded baseline, exact functions rose 58,321 -> 68,433, body mismatches fell 73,849 -> 64,482, missing functions fell 37,315 -> 36,570, unexpected entries remained 68, and total oracle errors fell 111,232 -> 101,120. Only 8 body mismatches still had a one-byte native body versus 32,068 before.

- 2026-10-15 12:31-12:33 UTC: real-time history shows function `0x14000a3a4` (`vfunction3`) first reconciled to its oracle body during entry-body repair, then became mismatched again during `Non-Returning Functions - Discovered` caller repair at 12:22:09. The oracle expects one range and 644 original instructions; the final native body has 30 ranges. The progress history identifies the active phase as `applying post-call evidence and repairing callers`, making downstream no-return flow repair the next evidence-backed area to investigate.

- 2026-10-15 12:44-13:20 UTC: narrowed no-return post-call traversal to pure fallthrough, limited target-only fallback to suspicious evidence targets, and removed the global fixed-point scan. The focused no-return suite passed all 22 tests. A small oracle differential held at 332 exact, 9 mismatched, 15 missing, and 24 errors.

- 2026-10-15 13:03:47-13:20:27 UTC: the next no-limits GTA5 `default` pass reached the 900-second analysis watchdog and then took about 100 additional seconds to shut down; it failed the required performance gate. The partial progress file recorded 131,972 functions, 6,185,261 instructions, 3,274,537 references, and 64 detected oracle errors, so the partial oracle count is not a final comparison.

- 2026-10-15 13:20-13:30 UTC: Grafana Tempo trace `052d8e5722a0ab4f4ef57250b3f62f49` contained 18 `analyzer.shared_return_calls` spans. The largest lasted 291.826 s, added 36,699 functions and 45,846 call-return overrides, accepted 36,764 contiguous targets, and queued 28,884 caller CFG rebuilds; all remaining Shared Return spans were at most 1.434 s. No-return spans totaled about 27.6 ms in this trace, down from 202.4 s in the previous pass.

- 2026-10-15 13:30 UTC: compared Shared Return's Java `RefType` and command path against the native implementation. Ghidra treats `COMPUTED_JUMP` as an unconditional jump; native previously rejected it both for known function targets and for contiguous missing targets, and the common flow-override setter could not preserve/restore its reference kind. Added native tests for both paths and a shared-context round-trip test; validation is pending.

- 2026-10-15 14:04-14:06 UTC: reran the enriched Shared Return Ghidra fixture after making its diagnostics derive candidate addresses from the binary. The Java command again created the gap target at `0x140002000` and changed both expected flows to `CALL_RETURN`; the report now records the explicit selected boundary scope. Updated the fixture source comments and corrected the reproduction command in its data README.

- 2026-10-15 14:06 UTC: `build.bat shared_return_calls --test`, `shared_function_body --test`, `non_returning_functions --test`, and `disassemble_entry_points --test` all passed. The analyzer CLI target also rebuilt successfully. The focused GTA-sized fixture differential remained 332 exact / 9 body mismatches / 15 missing / 24 total oracle errors (341 native functions, 11,077 instructions, 6,535 references; 1.019 s reported run time).

- 2026-10-15 14:06 UTC: Grafana returned small-run trace `13bb24bcb4715f9febb09f64f166937a`, including the CLI benchmark and correlated completion log; the trace contained 316 spans. The CLI still reported two generic OpenTelemetry SDK warning/error occurrences, but spans and logs were ingested successfully.

- 2026-10-15 14:06 UTC: started another full GTA5 `default` run from `gta5_default_unbounded.json`, using the 169,485-function oracle and 900,000 ms watchdog. At about 38 seconds, entry-point disassembly had processed seed 23,040/85,242, inspected 3,244,738 flow addresses, and retained 2,821,952 instructions. This run is in progress; its pass/fail and final oracle totals are not yet known.

- 2026-10-15 15:04-15:12 UTC: the corrected next-function-entry no-return boundary logic completed a fresh full GTA5 `default` run in 470.619 seconds of analysis (493.776 seconds summary elapsed; 494.749 seconds command wall time), below the 900-second watchdog. The final native output had 146,399 functions, 6,185,261 instructions, and 3,343,520 references. Oracle diagnostics fell from 53,921 in the immediately preceding completed control to 39,340: 16,099 body mismatches, 23,162 missing entries, 76 unexpected entries, and 3 no-return mismatches.

- 2026-10-15 15:12-15:13 UTC: Grafana Loki returned the matching benchmark completion log and trace `a1afc15d3edcc8422d703e9ea75c864c`; Tempo contained 1,794 spans. The no-return span recorded 76 next-entry and 13 inside-instruction stops in its initial scan and inferred 13 functions; a later callback added one. The final oracle count had three no-return mismatches, down from 651 in the control.

- 2026-10-15 15:14-15:18 UTC: `build.bat all --test` built all targets and passed 61/61 CTest tests in 229.94 seconds. `architecture_end_to_end_tests` passed in 37 seconds, including `FunctionReportGenerationWritesAllOracleStyleFiles` in 27.088 seconds. CMake emitted three module-location disagreement diagnostics during dependency scanning but Ninja recovered and the build/test command exited successfully.

- 2026-10-15 15:19-15:23 UTC: classified the 16,099 remaining body mismatches from the run summary. Native ranges were contained within oracle ranges for 15,289 rows; 9,652 retained the same outer bounds, and 9,617 had multiple native ranges where the oracle had one contiguous range. This narrows the remaining issue toward internal body membership/flow rather than the previously investigated provider upper bound. Began reviewing the Rust entry/no-return implementations and the native flow-body traversal for transferable test cases.

- 2026-10-15 15:49 UTC: the focused Ghidra/native oracle fixture for unresolved external IAT calls now completes with strict `--allowed-errors 0`: all 9/9 functions match exactly, with zero body, missing-function, or no-return errors. This required two parity corrections: exclude unresolved external IAT references from discovered no-return evidence while retaining known-import lookup, and decode x86 `INT3` as Ghidra's computed-call terminator so decoding includes the trap but stops before unreachable bytes. Ghidra's fixture oracle was generated by `scripts/run_ghidra_python.bat` in 3.27 seconds; the final native CLI invocation completed in about 1.0 seconds.

- 2026-10-15 15:49 UTC: focused validation passed: `./build.bat sleigh --test --gtest_filter=SleighRuntime.DecodesInt3AsComputedCallTerminator` (1 selected test), `./build.bat non_returning_functions --test` (22 tests), and rebuilt `./build.bat analyzer_cli`. Grafana Loki/Tempo correlated the external-IAT evidence counters (`external_call_reference_exclusions=3`, `evidence_targets=0`) under operation `op_883b55d216a35048a86a8fa895155506`, trace `50b9ac7d8c9c1004afb8f5c225dc8bfe` (207 spans).

- 2026-10-15 15:50 UTC: starting another complete GTA5 `default` pass after these flow/no-return changes, using the full oracle and the profile's 900,000 ms analysis watchdog. The prior latest full run completed in 470.619 seconds of analysis / 493.776 seconds summary time with 39,340 oracle errors; this pass will determine whether the focused corrections affect the large binary.

- 2026-10-15 15:58 UTC: the updated GTA5 `default` pass completed successfully in 479.894 seconds of analysis / 502.817 seconds total summary time (CLI wall time about 8 minutes 23 seconds), below the 900-second watchdog. It analyzed 146,400 functions, 6,185,208 instructions, and 3,343,389 references. Oracle diagnostics were 39,334: 16,094 body mismatches, 23,161 missing functions, and 3 no-return mismatches, versus the prior completed pass's 39,340 (16,099, 23,162, and 3 respectively). Thus the external-IAT/INT3 corrections reduce this large-binary delta by six diagnostics but do not address the dominant mismatch classes.

- 2026-10-15 15:58 UTC: the correlated Loki completion record confirms `timed_out=false`, operation `op_e9d37b247faee1598a2b62b4a8a0e875`, trace `fae939aca22a8037335049ed10b5dd56`, and 39,334 oracle errors. A TraceQL name search returned no records, so the trace is being fetched directly by the correlated trace ID before documenting span findings.

- 2026-10-15 15:59 UTC: direct Grafana Tempo retrieval for trace `fae939aca22a8037335049ed10b5dd56` returned 1,776 spans. The largest detailed analyzer span was `analyzer.disassemble_entry_points` at 83.458 seconds, with 7,146,677 flow addresses examined, 6,185,143 instructions added, and 85,231 provider bodies repaired. The completion log and trace share operation `op_e9d37b247faee1598a2b62b4a8a0e875`; traces and logs were ingested even though the initial TraceQL name-based search returned no rows.

- 2026-10-15 15:59 UTC: rerunning the requested full project build and CTest suite after the latest analyzer and Sleigh changes, using `./build.bat all --test`.

- 2026-10-15 16:06 UTC: the first `./build.bat all --test` after the analyzer changes completed with 60/61 tests passing. `ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport` failed because the golden expected 37 additional fixture instructions, including overlong bodies for `abort_path_one`, `abort_path_two`, `abort_path_three`, and `shutdown_engine`. The current Ghidra oracle confirms the shortened bodies, and the strict native/Ghidra differential no longer reports those four body errors after final reconciliation. The explicitly requested `NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` passed in 27.577 seconds.

- 2026-10-15 16:07 UTC: rerunning only `ctest --test-dir build -R architecture_end_to_end_tests --output-on-failure` reproduced the stale golden. Reviewed the generated/baseline diff: four corrected bodies account for exactly the 37-instruction snapshot reduction; this is the intended consequence of stopping at Ghidra-compatible terminal flow. Updated the integration golden with the prescribed `./build.bat integration --test --snapshot-mode=rewrite` workflow, which passed all three tests in 29.43 seconds, then restored `VERIFY` mode.

- 2026-10-15 16:14 UTC: `./build.bat all --test --snapshot-mode=verify` passed all 61/61 CTest tests in 228.29 seconds; the required oracle-style report-generation test passed as part of `architecture_end_to_end_tests`. The build emitted the existing CMake module-BMI location diagnostics and four unrelated MSVC `[[nodiscard]]` warnings; Ninja completed the build, and all tests passed.

- 2026-10-15 16:14 UTC: categorized all 39,334 GTA5 diagnostics without exporting analyzer result artifacts beyond the benchmark summary: 76 unexpected entries, 16,094 body mismatches, 23,161 oracle functions not discovered, and 3 no-return mismatches. Of the body mismatches, 9,651 have matching outer endpoints but different internal range fragmentation, 5,636 have the same start with a shorter native end, 668 have different starts, 137 are longer natively, and 2 have the same envelope and range count but different internal segmentation. This suggests the next investigation should target function-body range construction and root discovery rather than relax oracle checking.
- The standalone direct `cmake -S . -B build -DBUILD_TESTING=ON -DRECODE_TEST_SNAPSHOT_MODE=REWRITE` configuration attempt failed in 5.46 seconds because the shell lacked the MSVC developer `LIB` environment (`LNK1104: cannot open file 'kernel32.lib'`). The repository `build.bat` wrapper restored the toolchain environment and completed snapshot rewrite/verify successfully; no source change was needed for the environment failure.

- 2026-10-15 18:29-18:30 UTC: enabled only `Create Address Tables` on the small integration fixture and compared it to the same Ghidra oracle. It produced 20 address-table records but kept the exact same 332 exact / 9 body / 15 missing / 6 no-return / 30 total-error counts as the disabled control. Inspected Ghidra's `AddressTableAnalyzer.java`: its constructor explicitly sets default enablement false, and `processAddressTable()` leaves function creation commented out.

- 2026-10-15 18:30-19:24 UTC: three complete-profile probes with `Create Address Tables` enabled all hit the 900,000 ms analysis watchdog and produced no committed table or function result. The first timed out after 902.844 seconds; the relocation-indexed version timed out after 902.844 seconds with the analyzer still running for at least 389.2 seconds; the reference-indexed version timed out after 903.459 seconds with the analyzer still running after 437.3 seconds. Intermediate live oracle state was 145,403 exact, 23,161 missing, 71 real-time errors, and 915 provisional functions; it is not a final error count.

- 2026-10-15 18:31 UTC: parsed the 23,161 GTA5 missing addresses against PE base-relocation targets under Kuna's `.pdata` hull/interior rule. Of 45,734 candidate targets, 8,132 are currently missing oracle functions (35.11% of missing rows), while 22,642 candidates are absent from the Ghidra oracle. This is too imprecise to add as unconditional function seeds.

- 2026-10-15 18:46 UTC: Grafana Tempo returned no `analyzer.create_address_tables` trace for the force-terminated run, and Loki had no `recode-analyzer-cli` entries in the queried interval. Force termination prevented the active span and progress checkpoint from being exported. Added a bounded start record and 30-second aggregate progress logs to leave Loki evidence during long scans.

- 2026-10-15 19:00-19:24 UTC: reviewed Java's relocation guard and optimized the optional analyzer without changing its acceptance rule: a nonempty relocation table makes unrelocated pointer cells impossible table starts, so scans now query a sorted relocation-cell index; per-cell relocation checks use binary search. Profiling then showed reference-boundary lookup was also rescanning the full reference list for each candidate, so destinations are now incrementally sorted and boundary lookup is logarithmic. The relocation-backed fixture asserts its first table cell really has a relocation; the split-at-reference test now adds its references out of address order.

- 2026-10-15 19:24-19:27 UTC: rebuilt analyzer targets and ran `./build.bat analyzer --test --gtest_filter=CreateAddressTables* --snapshot-mode=verify`; all 31 analyzer CTest targets passed (3.41 seconds CTest time). Rebuilt the `analyzer_cli` executable successfully.

- 2026-10-15 19:28-19:43 UTC: the AIF-without-Constant-Propagation probe used the full GTA5 target, but its progress file stopped at the 900-second watchdog and no final summary was written. At the 632-second checkpoint AIF had run 18 times, added 91 instructions and 23 references, and added no functions; a later partial checkpoint showed 50 After Code invocations and no functions from the 5,298 retained Function Start candidates. Treat this as an incomplete probe, not a completed oracle comparison.

- 2026-10-15 20:04:50-20:16:08 UTC: the unbounded \`default\` control completed normally in 640.608 seconds of analysis / 677.937 seconds total. It analyzed 146,395 functions, 6,185,254 instructions, and 3,378,478 references, with 24,155 oracle errors: 23,161 missing functions, 921 body mismatches, 71 unexpected functions, and 2 no-return mismatches. The run stayed below the 900-second analysis limit.

- 2026-10-15 20:20-20:24 UTC: correlated the successful control in Grafana Loki and Tempo. Completion operation \`op_dcb4397eec6346b54f8b7bdbb2a31be3\` / trace \`910d3a35e332e8a3a583f8c9490e02f7\` confirmed 24,155 errors and \`timed_out=false\`. Its Function Start memory search retained 5,303 candidates but created only 20 functions; the pre-search phase created none, and both later phases were disabled by the profile.

- 2026-10-15 20:29:25-20:38:15 UTC: stopped the Function Start After Code/Data GTA5 probe after 8 minutes 50 seconds; its progress showed repeated candidate rechecks without adding useful starts, and the profile was not allowed to consume the 15-minute budget. No final oracle summary was produced.

- 2026-10-15 20:29:25-present: started a full GTA5 \`default\` run with only \`function_start_after_code\` and \`function_start_after_data\` enabled on top of the same unbounded profile. This tests the Ghidra source contract: \`FunctionStartAnalyzer(String, AnalyzerType)\` calls \`setDefaultEnablement(true)\`, and both post-phase constructors inherit that setting. At 20:36 UTC, analysis was about 6 minutes 40 seconds in; entry disassembly, Constant Propagation, and Function ID had completed, while the two post phases were still pending. No comparison result is available yet.

- 2026-10-15 20:49-21:05 UTC: extended compact CLI diagnostics with missing-entry evidence and producer-to-address provenance, then ran the full GTA5 `default` control. It completed in 683.135 seconds wall / 650.431 seconds analysis with 146,395 functions, 6,185,254 instructions, 3,378,478 references, and 24,155 oracle errors (23,161 missing, 921 body, 71 unexpected, 2 no-return). Missing-entry evidence showed 23,128 of 23,161 in executable memory, only 1,202 exact entry instructions decoded, one retained Function Start candidate, and 902 entries inside another native body.

- 2026-10-15 21:05-21:09 UTC: correlated the successful GTA5 run in Grafana. Loki completion operation `op_f5f125ff18c09c5fce80fd5aea445053` and Tempo trace `ce19d226a50376abb509d595745dd91d` confirmed completion under the 15-minute limit. The largest seed pass visited 7,097,660 flow addresses; Function Start Search added 20 functions from 5,303 candidates. This kept the current investigation focused on function discovery evidence.

- 2026-10-15 21:09-21:12 UTC: compared the original `FidAnalyzer.java` and native Function ID settings. Ghidra Function ID applies matches to existing functions and cannot explain missing entries; the installed Ghidra tree had no `.fidb` database, and native `fid_database_paths` was empty. Also confirmed the test integration oracle is produced with 29 explicitly enabled Ghidra analyzers, not the unmodified stock toggle state.

- 2026-10-15 21:12-21:17 UTC: controlled the small integration oracle with native Aggressive Instruction Finder disabled and enabled. Both runs remained at 332 exact, 15 missing, 9 body, and 6 no-return differences; enabling it added 87 instructions and 3 references but no functions. The missing 15 expected starts are not PE `.pdata` entry points. The fixture has an adjacent matching PDB, and Ghidra's `PdbUniversalAnalyzer` source defaults to enabled while the native profile disabled it and supplied no path.

- 2026-10-15 21:16-21:17 UTC: ran native default analyzers with only PDB Universal enabled and the fixture's matching PDB path supplied. Function count rose from 341 to the oracle's 356; all 15 missing functions and all 6 no-return mismatches disappeared, reducing total errors from 30 to 5. The five remaining errors are body-range mismatches. The experiment took 4.188 seconds wall (3.141 seconds run elapsed); PDB Universal created 15 functions, 509 PDB symbols, and 6,444 type records in 148.898 ms analyzer time.

- 2026-10-15 21:17 UTC: began fixing this confirmed default-behavior gap: retain the PE source path, discover only a sibling PDB by CodeView basename or executable basename, validate its identity, and enable PDB Universal by default. Added focused PE path and PDB sibling-discovery tests; build and validation are pending.

- 2026-10-16 00:34 UTC: following the user's steering, temporarily raised the CLI watchdog from 15 to 20 minutes and updated its diagnostics and README. This correctness-first window is for a full default/oracle run with Aggressive Instruction Finder and Decompiler Switch Analysis enabled; the ≤15-minute target remains a later milestone. `./build.bat analyzer_cli` completed successfully in about 43 seconds. The first launch failed in 0.22 seconds because the worktree does not contain the ignored 99,738,362-byte GTA5 oracle; confirmed the main checkout copy exists and restarted with its absolute path. The corrected full run began at 00:35 UTC and is in progress.

- 2026-10-16 00:35-00:56 UTC: the first correctness-window GTA5 run after enabling AIF and DSA ended at the 20-minute watchdog before DSA had a usable dispatch slot; AIF ran 105 times for about 40.7 seconds. This was not a final oracle comparison.
- 2026-10-16 01:04:51-01:25:41 UTC: after restoring Ghidra's CODE_ANALYSIS priority for DSA, the full GTA5 run timed out with DSA examining all 146,358 candidate functions for about 17.7 minutes. Grafana correlated this run under operation op_a2a09ffb78f642c7a50b9f514299fa81 and trace b45a9ad33ea3e733f78e0185a60188a2.
- 2026-10-16 01:26-01:30 UTC: trace inspection isolated a repeated whole-instruction-map scan inside the per-function DSA loop. Five actual switch decompiles took only 7-25 ms each; the time was spent searching 6.18 million instructions repeatedly.
- 2026-10-16 01:30 UTC: indexed DSA indirect branches once and selected candidates through exact body-range lookups, rebuilding the index only when a recovered table adds instructions. Added work-progress counters and retained a regression asserting unchanged switch recovery output. The focused analyzer suite passed 31/31 CTest targets, and analyzer_cli rebuilt successfully.
- 2026-10-16 01:30:40-01:51:17 UTC: the indexed full GTA5 pass completed DSA in 57.695 seconds and AIF in 35.526 seconds, but the watchdog fired during the final manager result handoff at 20 minutes. All analyzer stages had reported completion just before the timeout; no final oracle reconciliation ran. Live counters were 145,453 exact, 7 body candidates, 2 no-return candidates, 71 detected errors, and 23,127 missing/pending entries, and must not be treated as final.
- 2026-10-16 01:53-01:56 UTC: bounded a watchdog completion grace to two seconds, enabled only after the manager reports analyzer_results_ready; active analyzer work retains the 20-minute pass limit. The timeout and progress summaries now record this separate grace. Rebuilt analyzer_cli successfully in 24.9 seconds.
- 2026-10-16 01:57:52-02:18:22 UTC: the third indexed GTA5 default pass hit the strict 20-minute analysis watchdog. It processed 146,429 functions, 6,193,115 instructions, and 2,749,672 references; DSA used 59.96 seconds and AIF 40.35 seconds. The last Scalar Operand References callback was stopped before completion, so the 71 live oracle errors and 23,127 missing/pending entries are not a final differential.
- 2026-10-16 02:17:53 UTC: progress recorded analyzer_results_ready only 0.355 seconds after the pass deadline, so the two-second handoff grace could not apply; the timeout was caused by analyzer work reaching lifecycle completion just after the strict boundary.
- 2026-10-16 02:18-02:20 UTC: the failed progress JSON was 1,165,714 bytes, and the run's 1,521 analyzer callbacks plus repeated full-history snapshots exposed avoidable benchmark I/O. Changed progress-file refresh cadence to at most five seconds while retaining one-second terminal frames and immediate urgent/final flushes; the focused analyzer CLI build passed in 19.8 seconds.
- 2026-10-16 02:20:13.120-02:40:44.011 UTC: the fifth full GTA5 default pass with AIF and DSA reached the 20-minute watchdog and stopped during Scalar Operand References at 5,079,040/6,193,191 instructions. Partial summary: 146,429 functions, 6,193,191 instructions, 2,749,727 references, 1,608 analyzer calls, and 14,023,524 events; analyzer work summed to 990.089 seconds, including DSA 56.778 seconds and AIF 47.490 seconds. The live 71 mismatches and 23,127 missing/pending entries are not final because reconciliation never ran. The five-second progress-file cadence did not complete the pass.
- 2026-10-16 02:44 UTC: ran the current default profile against the 356-function integration oracle. It completed in 2.036 seconds with 354 exact functions and two body-range mismatches, no missing functions, and no no-return mismatches.
- 2026-10-16 02:44 UTC: generated build-only profile variants to isolate AIF, DSA, and entry-point disassembly. Disabling AIF retained the same 354/356 and the same two body differences; disabling DSA produced 351/356 with five body mismatches, adding three switch-function body differences. Disabling entry-point disassembly still retained the same two residual differences. The native bytes at the residual entries decode as JMP RAX (two bytes) and JMP [0x14000C1E8] (six bytes), while the Ghidra oracle records one-byte bodies with zero original instructions; the cause is still under investigation.
- 2026-10-16 02:44 UTC: ./build.bat decompiler_switch_analysis --test passed 1/1 CTest target (17.294 seconds wrapper time; 5.00 seconds CTest time).

- 2026-10-16 02:50-02:55 UTC: a PyGhidra diagnostic reran the same default Ghidra auto-analysis and inspected both residual guard entries. Ghidra reports source=IMPORTED, inline=false, one-byte bodies, no listing instruction, an undefined uchar FFh code unit at each start, and 10/3 incoming references. The bytes in the PE are valid two-byte JMP RAX and six-byte indirect JMP instructions.
- 2026-10-16 02:52-02:55 UTC: isolated PDB Universal and Disassemble Entry Points. Each analyzer alone creates and decodes both guard functions, producing the same two body-range differences. Disabling both removes the function events but leaves 21 oracle functions missing and raises total diagnostics to 108; this changes coverage and is not a correctness fix.
- 2026-10-16 02:53 UTC: a diagnostic config named seed_only was rejected because the CLI accepts only all/default/minimal profile identifiers (<0.5 seconds). Retried with profile default and all analyzer toggles disabled; the CLI completed in 1.007 seconds with 253 seeded functions and zero decoded instructions.
- 2026-10-16 02:56-03:00 UTC: added a DSA regression comparing two integration-image switch-function bodies against the Ghidra oracle. The first focused runs exposed a test-context omission: the directly constructed context had not seeded the adjacent `.pdata` function at `0x140006A50`, so the `0x140006A70` body already included that unrelated range before DSA ran. Seeded the neighboring function in the test setup, matching the manager's function-boundary contract; the exact-range test and complete DSA module target then passed.
- 2026-10-16 03:09 UTC: raised the analyzer CLI watchdog and all timeout diagnostics/documentation to 50 minutes per updated user priority. Read the Ghidra integration `AGENTS.md`; it permits headless analyzer runs and Grafana inspection through the existing observability stack, while forbidding service restarts and secret disclosure. The next validation is a full GTA5 `default` run with the existing all-analyzer oracle.
- 2026-10-16 03:10 UTC: rebuilt `analyzer_cli` successfully in 28.286 seconds. Three launch attempts failed before analysis for setup reasons: the worktree has no untracked 99.7 MB oracle file (0.30 seconds), the plain `default` profile stopped on its first unexpected entry because its error budget is zero and its disassembly cap is 100,000 instructions (3.50 seconds), and the custom profile name was not accepted as an alias without its JSON path (0.23 seconds). These did not modify source behavior.
- 2026-10-16 03:11:21 UTC-present: started the full GTA5 run using the exact `default` analyzer selection from `gta5_default_unbounded.json`, which removes the fixture's instruction/event caps and permits collecting the full oracle delta. Oracle is read from the existing main-checkout file; progress, summary, and console output stay under this worktree's ignored `build/analyzer_cli_results/`. At 03:19:17 the run had decoded 6,192,234 instructions, registered 146,429 functions and 2,749,255 references, and recorded 71 provisional oracle errors (7 body-range candidates, 2 no-return candidates); 23,127 oracle functions remained pending. The pass was still running, so none of those counters is final. Its Grafana identifiers are operation `op_6135eaf081a2c5de877a77591774d234` and trace `2179f07a62b78c3f28e146e01a237ac7`; the early trace showed 133.16 seconds in Disassemble Entry Points and 14.94 seconds in Shared Return Calls.
- 2026-10-16 03:18 UTC: compared native AIF with the original Java source and audited its port note. Confirmed code/documentation drift: the note claims masked-byte start keys, but native candidate keys use mnemonic/length; a repeated-instruction guard is applied to x86 despite coming from ARM-specific behavior; and the Java low-information rejection (`!addsInfo && startCount < 50`) has no native counterpart. The current GTA5 pass has not yet reached AIF; focused tests and a corrective patch are pending its baseline result.

- 2026-10-16 03:21:40�03:22 UTC: checked the active run (op_6135eaf081a2c5de877a77591774d234) through Grafana. Loki showed normal completion records for Scalar Operand References (10,720,977 operands inspected; 43,939 unmapped targets), x86 Constant Reference Analyzer (398,069 LEA instructions; 26,181 unmapped targets), and Reference (no reference changes). Aggressive Instruction Finder materialized one candidate at 0x140012184. The CLI progress at 03:21:57 still showed the next X86 Constant Reference Analyzer indexing 4,718,592/4,770,348 records at 10.61 minutes; the process was alive and using CPU. Oracle counters (145,453 exact, 23,127 missing/pending, 71 provisional errors) remain in-flight only.
- Tempo currently exposes 602 spans for the run, including 131.57 s in Disassemble Entry Points and 173.32 s aggregate across legacy-analyzer spans; this is a partial trace while analysis continues, not a final timing report.
- 2026-10-16 03:24 UTC: correlated the 71 provisional unexpected-function entries with mutation events and the immediately active analyzer. The current event window attributes 26 entries to pre-dispatch PE exception-table seeding, 28 to Shared Return Calls, and 17 to Subroutine References. This is scheduler-time correlation; each group still needs source-level/Ghidra confirmation before applying a behavior change.
- 2026-10-16 03:28 UTC: parsed the GTA5 x64 exception table read-only and matched all 26 pre-dispatch unexpected entries to non-chained runtime-function rows; all 26 have valid table bounds. Ghidra's `ImageRuntimeFunctionEntries_X86.markup()` calls `AbstractProgramLoader.markAsFunction()` for nonzero, non-chained rows, so the oracle's omission needs a live Ghidra inspection before changing native PE seeding. The other 45 entries remain attributable by callback timing to Shared Return Calls and Subroutine References.
- 2026-10-16 03:28 UTC: the native pass remained active at 16.71 minutes, 16,044,208,128 bytes working set and approximately 1008.75 CPU seconds. Progress showed 5,472,256/6,192,658 instructions in the X86 Constant Reference Analyzer scan. Analyzer invocation aggregates were 142 for Non-Returning Functions - Discovered, 130 for Shared Return Calls, 126 for Subroutine References, and 81 each for Reference and x86 Constant Reference. There have been no additional function mutation events since 03:16:17; CPU activity and progress continue, so this is not yet classified as a stall or completed pass.
- 2026-10-16 03:30 UTC: verified the native input against the oracle metadata: GTA5.exe SHA-256 is `9bd5e3e471900734d605aefbb0de3a931b021c16b1ea0a2dff7cdc44d6ed2f63`, matching the oracle, and the input length is 60,339,200 bytes. A bounded full-oracle lookup found that four of the 71 unexpected dynamic entries fall within a body range owned by a different expected Ghidra function; the remaining entries have no expected body owner. This is consistent with boundary/overlap differences, while the live Ghidra run remains the confirmation source.
- 2026-10-16 03:31 UTC: the correctness pass crossed 20 minutes (20.40 min) but remains within the explicitly raised 50-minute limit. The current Non-Returning Functions - Discovered callback reports 1,675,264 instruction visits and 364,985 references while walking post-call paths; the process is CPU-active. Oracle counters remain provisional at 145,453 exact, 23,127 missing/pending, 71 unexpected, 7 body-mismatch candidates, and 2 no-return-mismatch candidates. No new function-event records have appeared since 03:16:17.
- 2026-10-16 03:32 UTC: at 20.65 minutes, the progress JSON aggregates 1,185.33 s of analyzer callback time across 1,498 invocations; largest totals are x86 Constant Reference 250.86 s/106 calls, Scalar Operand References 210.60 s/105, Non-Returning Functions - Discovered 176.29 s/181, Reference 134.19 s/106, and Disassemble Entry Points 131.62 s/1. This is diagnostic evidence only; optimization remains deferred until correctness and full-suite validation.
- Loki returned current non-returning analyzer records in the 03:30�03:32 UTC window, including 1,700,214 fallthrough addresses visited and 373,547 call references. Tempo still returns only 602 spans for this active trace, so current callback detail is available in Loki/progress JSON but the trace view is incomplete until further export or finalization.
- 2026-10-16 03:32 UTC: compared the active Shared Return and Subroutine References ports with SharedReturnJumpAnalyzer, SharedReturnAnalyzer, SharedReturnAnalysisCmd, and FunctionAnalyzer in GHIDRA_SOURCE_DIR. The Java Shared Return defaults are contiguous-only=true and conditional-jumps=false; its scan set keeps the previous function interval in checkAboveFunction, matching the current native build_java_jump_scan_set direction-specific handling. Java rejects any conditional incoming flow type, while native's contiguous-target guard currently checks only conditional_jump; this is a concrete source mismatch to test, though conditional-call flow is uncommon in the GTA5 x86 listing. The Java FunctionAnalyzer's call-fallthrough exclusion matches the native optional-fallthrough check. Ghidra's PE loader explicitly calls markAsFunction for nonzero, non-chained x64 rows; the 26 PE-seed deltas therefore still require live-runtime confirmation.
- 2026-10-16 03:34 UTC: inspected the Shared Return fixture coverage. Existing tests cover an opted-out conditional jump source and a normal incoming-jump case, but no test exercises a conditional-call flow entering an unconditional contiguous candidate. This gives a focused regression shape for the Java conditional-incoming rule; implementation and focused validation are deferred until the current baseline completes.
- 2026-10-16 03:35 UTC: at 23.50 minutes, no new function-event entries had appeared since 03:16:17, but the event-driven scheduler continued through 206 Non-Returning Functions - Discovered callbacks, 194 Shared Return Calls callbacks, 190 Subroutine References callbacks, 125 x86 Constant Reference callbacks, and 124 Scalar Operand References callbacks. Current aggregate x86/scalar/reference outputs remain 182,591/3,892/397,778 events respectively. This is a concrete later-stage scheduler/work-amplification candidate; no optimization change is applied before the correctness baseline is finalized.
- 2026-10-16 03:37 UTC: the native run reached 25.52 minutes with the watchdog still set to 50 minutes. It was CPU-active (about 1,537 process CPU seconds) with an 8.68 GiB working set. Non-Returning Functions - Discovered reported 831,488 post-call instruction visits and 172,552 reference visits in the current callback; provisional oracle/function-event counts were unchanged.

- 2026-10-16 03:41-03:45 UTC: reviewed the active native run's OTel/Grafana evidence. Loki continued receiving normal analyzer completion logs and the active Tempo trace, while the CLI's bounded SDK internal-log handler reported roughly 446,700 warning/error callbacks to the redirected console. These SDK diagnostics are not present as Loki application records and have not been tied to analyzer correctness failures. At 33.24 minutes, the native pass remained active within the 50-minute watchdog; live oracle counters were unchanged and remain provisional.
- 2026-10-16 03:44 UTC: confirmed a Shared Return port mismatch against Ghidra `SharedReturnAnalysisCmd.java`: Ghidra excludes a candidate when any incoming flow `RefType` is conditional, including conditional calls, while native only tested `ReferenceKind::conditional_jump`. Added a native conditional-flow classifier and a focused conditional-call regression fixture; build/test validation is pending until the resource-intensive GTA5 baseline releases the machine.
- 2026-10-16 03:44 UTC: prepared a worktree-local headless Ghidra config that uses the same `defaults` base and enables Aggressive Instruction Finder plus Decompiler Switch Analysis, with decompilation disabled for the inventory comparison. The configured Ghidra installation launcher exists. The headless run is deferred until the native pass ends to avoid competing for CPU and memory.

- 2026-10-16 04:01 UTC: the 50-minute native watchdog fired during `Reference` constant-fact indexing at 4,718,592/4,770,348 entries. The run finalized as failed with `timed_out=true` and CLI exit code 1. Its analysis timer was 3,000.775 seconds; the CLI summary finished after 3,036.653 seconds including cancellation and shutdown. It had 146,429 functions, 6,194,476 instructions, and 2,750,257 references; final live oracle counters were 145,453 exact of 169,485 expected, 23,127 missing/pending, 71 unexpected entries, 7 body-range mismatches, 2 no-return mismatches, and 898 provisional functions. No function-event history was added after 03:16 UTC. The summary and progress artifacts are under `build/analyzer_cli_results/gta5_default_correctness_50m_20261016_0311_`.
- 2026-10-16 04:02 UTC: started the Ghidra headless comparison using the worktree config matching native `defaults + Aggressive Instruction Finder + Decompiler Switch Analysis`, with function JSON enabled and decompilation disabled. It writes only to `build/ghidra_gta5_default_aif_dsa_20261016/output/`; initial progress recorded headless import startup.

- 2026-10-16 04:24 UTC: reviewed the native timeout trace in Grafana (602 spans) and correlated Loki records for operation `op_6135eaf081a2c5de877a77591774d234`; the longest analyzer span was Disassemble Entry Points at 131.574 seconds, while native oracle mismatch diagnostics were retained as structured logs. The trace is useful for native stages, but the installed Ghidra runtime still lacks the current source telemetry class. The comparable headless Ghidra run remains in auto-analysis at 21.8 minutes and has not begun function export.

- 2026-10-16 04:27 UTC: compared the exact analyzer option snapshots: Ghidra enabled Create Address Tables with a two-pointer minimum and ran its one-time table pass 20 times (103.31 seconds), while the native GTA5 profile had it disabled and used the mapped-size-derived threshold (`0`). Updated `default.json` and `gta5_default_unbounded.json` to enable it with minimum 2 before the next native correctness pass. This is profile alignment only; its effect on the oracle delta is not yet measured. The active Ghidra pass is at 1,424 seconds, still in auto-analysis. A PowerShell progress-format command had a parser error (<1 second) and was immediately corrected; no analysis or source change was affected.

- 2026-10-16 04:30 UTC: synchronized the updated default JSON into the ignored `build/default.json` copy because profile aliases resolve beside the CLI executable. Verified the effective JSON has Create Address Tables enabled, minimum entries `2`, and Decompiler Parameter ID/Call Convention ID disabled. The active Ghidra run reached 1,614.6 seconds of auto-analysis; Decompiler Switch Analysis had 93 calls/304.9 seconds and WindowsResourceReference 61 calls/490.1 seconds, with function export still pending.

- 2026-10-16 04:31 UTC: the Ghidra run reached 1,684.9 seconds of auto-analysis and remains active in WindowsResourceReference; function export is still pending. Current completed totals are 68 WindowsResourceReference invocations/553.1 seconds and 96 Decompiler Switch Analysis invocations/310.4 seconds. This confirms repeated scheduler work, but not a result mismatch.

- 2026-10-16 04:33 UTC: Ghidra auto-analysis reached 1,777.2 seconds; it remains in analyzer scheduling with report export not started. WindowsResourceReference has 83 invocations/592.8 seconds, Decompiler Switch Analysis 112/342.2 seconds, and x86 Constant Reference Analyzer 45/251.3 seconds. These are cumulative callback measurements, not function-result validation.

- 2026-10-16 04:34 UTC: at 1,860.1 seconds of Ghidra auto-analysis, WindowsResourceReference reached 106 invocations/611.6 seconds and Decompiler Switch Analysis 136/403.5 seconds. The native timeout summary records 283 AIF callbacks, whereas the active Ghidra progress snapshot records 1 normal AIF call plus 18 one-time calls. This is a concrete scheduler-contract difference to review against `setSupportsOneTimeAnalysis()`; no trigger change is made until output comparison.

- 2026-10-16 04:36 UTC: re-read the timed-out native progress event history. It retains seven body-range candidates at `0x1417174fc`, `0x1403e16ec`, `0x14053079c`, `0x141709bb0`, `0x14427eecc`, `0x143a4b5d2`, and `0x14069a0b0`; six entries contain explicit range strings, while the `0x1417174fc` last event carries no range text. Two unresolved no-return mismatches are `0x14171de40` and `0x141725058`. The run had 145,453 exact of 169,485 expected functions, 23,127 missing/pending, 71 unexpected entries, seven body candidates, and two no-return candidates when the `Reference` indexing phase timed out. These are incomplete-run counters.

- 2026-10-16 04:37 UTC: the Ghidra run reached 2,069.2 seconds of auto-analysis and continued cycling through short Call-Fixup Installer/Decompiler Switch Analysis callbacks; no report-export stage or new analyzer timing totals had appeared at this checkpoint.

- 2026-10-16 04:41 UTC: source comparison found a concrete Aggressive Instruction Finder port omission. Ghidra rejects a pseudo-flow with no call/known-code jump unless the start key occurs at least 50 times (`AggressiveInstructionFinderAnalyzer.java`); native computed `proof.adds_information` but never enforced that gate. Added the equivalent `<50` rejection, a bounded telemetry counter, and a regression test fixture with a weakly repeated no-call candidate. `services\analyzers\aggressive_instruction_finder\tests\data\build.bat` succeeded in 1.9 seconds. The focused C++ test and PyGhidra fixture report are pending until the active Ghidra installation is free. A `dumpbin /exports` inspection attempt failed in the parent PowerShell because `dumpbin` was not on that process PATH (<1 second); no build failure occurred.

- 2026-10-16 04:44 UTC: tightened the AIF evidence rule further so calls count only when their flow destination is mapped, matching Java's in-memory first-flow check. Rebuilt the expanded fixture in 1.8 seconds. The Ghidra run reached 2,486.7 seconds of auto-analysis, with export still pending and about 8.5 minutes until its 50-minute cap.

- 2026-10-16 04:47-04:50 UTC: rebuilt the Aggressive Instruction Finder fixture (4.67 s and 1.49 s). The first two focused test reruns (`.\services\analyzers\aggressive_instruction_finder\build.bat --test`, 6.61 s and 2.58 s) failed 1/4: the positive fixture's MSVC stack-probe prologue prevented its first two instruction shapes from matching seed functions; after removing the post-call operation, the generated candidate had the repeated prefix and a tail `JMP` to a mapped seed. Source inspection then found native pseudo-flow returned on `flow.terminal` before inspecting that unconditional branch target; `FlowKind::branch` is terminal only for sequential fallthrough in `services/sleigh/sleigh_runtime_adapter.cppm`. Updated proof traversal to skip synthetic return targets but inspect and queue mapped terminal branch targets before stopping fallthrough. `.servicesanalyzersaggressive_instruction_finderuild.bat --test` now passes all 4 tests in a 9.19 s build/test command. A fixture build mistakenly invoked from the repository root failed after 1.56 s with C1083 because its relative source was absent; rerunning from the fixture directory passed. The first exact-text source replacement also failed in 0.2 s; switched to a scoped regex replacement and normalized line endings.
- At 04:49:37 UTC, the Ghidra GTA5 headless run remained in auto-analysis at 2,774.04 s elapsed, with `WindowsResourceReference` running and report export not started. Its 3,000 s watchdog is still active; no final function output is available yet.
- 2026-10-16 04:50-04:56 UTC: re-read `AggressiveInstructionFinderAnalyzer.java`, `FlowType.java`, and `PseudoDisassembler.java` after the initial terminal-JMP interpretation. Java's callback returns before examining destinations for terminal flows; its pseudo-disassembler still follows terminal jump targets during body validation. Corrected native `CandidateProof` to enqueue mapped terminal branch targets without counting them as `addsInfo`, while return targets remain excluded. Reworked the fixture candidate as MASM because MSVC placed a stack-probe prologue before the C call and broke the repeated-start hash. Added a weak mapped-terminal-JMP fixture and a positive repeated-prefix/mapped-CALL fixture; updated the tests to verify both. Fixture build passed (1.73 s); focused AIF build/test passed (8.86 s). `scripts\run_ghidra_python.bat services\analyzers\aggressive_instruction_finder\tests\data\run_ghidra.py` passed in 8.43 s and regenerated the report: Ghidra produced exactly one `Found code` bookmark at `0x1400013d0`, with function count unchanged at 25.
- Ghidra GTA5 auto-analysis reached 2,999.686 s and its explicit 3,000 s timeout, then entered `function_metadata` export. The headless Java process ran out of heap at `AnalyzerIntegrationReport.collectFunctionData` line 485 after 14,615/184,560 metadata rows. It left only a 9,168,354-byte incomplete `functions.json.tmp`; the script logged `Incomplete document` and `Java heap space`. This is an export failure after the analysis timeout, not a completed oracle comparison. The progress report and log are under `build/ghidra_gta5_default_aif_dsa_20261016/output/`.
- Fixture/build iteration failures and durations: the initial MASM UTF-8 BOM attempt failed in 1.44 s (`A2044 invalid character`); an output-path mistake failed in 1.62 s; an object-name collision caused `LNK1181` twice (1.56 s each). Switched to ASCII MASM source with a unique object basename; fixture build then passed. An attempted exact source replacement failed in 0.15 s and was replaced by a scoped regular expression. These were setup/editing failures, not analyzer or compiler logic defects.
- 2026-10-16 05:12-05:16 UTC: reconciled the two 50-minute benchmark attempts and inspected the PDB Universal native apply path against Ghidra source. The native GTA5 run started at 03:11:21 UTC and failed at the 50-minute watchdog (3,000.775 s analysis; 3,036.653 s total), with 146,429 functions, 6,194,476 instructions, 2,750,257 references, and 23,127 missing/pending oracle functions at cancellation. It had 71 unexpected, 7 body-mismatch, and 2 no-return-mismatch errors so far; this is an incomplete sample, not a final differential.
- The matching Ghidra GTA5 run began at 04:02:44 UTC and reached 2,999.686 s auto-analysis before report export failed with Java heap exhaustion at 14,615 / 184,560 functions. functions.json.tmp was only 9,168,354 bytes and there is no complete oracle export. Its progress file still provides analyzer timing evidence: Decompiler Switch Analysis 966.493 s across 402 invocations, WindowsResourceReference 995.777 s / 354, x86 Constant Reference Analyzer 283.759 s / 89, and Entry Point Disassembly 157.133 s. Ghidra's installed Base jars lack AnalyzerTelemetry.class, and targeted Grafana searches found no Ghidra analyzer spans or logs; progress JSON is the available runtime evidence.
- A matching Ghidra headless run on test_analyzers_integration.exe completed in 26.855 s (10.105 s auto-analysis, 3.857 s report generation) and exported all 356 functions. The two guard-dispatch functions at 0x14000B400 and 0x14000B420 remained one-byte, instruction-free bodies. Direct Ghidra decoding yields valid 2-byte and 6-byte JMPs, and explicitly replaying EntryPointAnalyzer.added() on those entries expands the bodies; Ghidra's implementation only considers addresses supplied to the current callback, so its automatic seed scope remains the unresolved cause.
- Rechecked the native PDB Universal apply code against PdbUniversalAnalyzer.java, DefaultPdbApplicator.java, and FunctionSymbolApplier.java. Normal Ghidra PDB analysis calls applyDataTypesAndMainSymbolsAnalysis(); FunctionSymbolApplier.processSymbol() obtains a one-byte function through CreateFunctionCmd and does not disassemble it. PDB-specific disassembly is in applyNoAnalysisState(), which is not the normal analyzer path. Native code currently calls disassemble_flow() for every mapped PDB procedure and rebuilds seeded provider bodies; this is a concrete behavior divergence to correct with a regression test.
- Recent diagnostic command failures were recorded: one generated PyGhidra script had a literal-newline syntax error (0.198 s); one decoder diagnostic used the wrong Ghidra import package (4.122 s); an attempt to assign PowerShell's reserved $home variable ended at the command runner's 10.0 s timeout. Corrected retries decoded both instructions (11.240 s), replayed EntryPointAnalyzer successfully (11.842 s), and parsed PE .pdata rows successfully (0.262 s). No tracked source edits were made in this checkpoint.
- 2026-10-16 05:16-05:27 UTC: implemented the normal Ghidra PDB placeholder contract and restored scheduler ordering. PDB Universal now creates a one-byte placeholder without decoding and runs at format priority 100, before Disassemble Entry Points at 200. Full image memory-added events now carry inclusive mapped block ranges; EntryPointAnalyzer scans those ranges for one-byte executable functions and adds only those entries to its flow worklist. Explicit point-seed analyses remain point-bounded. Added regression coverage for a PDB-style placeholder that is not itself a point seed.
- The first small native run after changing PDB behavior alone exposed 17 body mismatches (339/356 exact): 15 functions remained one-byte where Ghidra expected code ranges, plus the two guard helpers. Progress JSON showed PDB Universal ran after Disassemble Entry Points (priority 898 vs 200) and created 15 functions without code. This was a real scheduler parity regression; no result was accepted as a fix.
- Original Ghidra source confirms PdbUniversalAnalyzer runs at FORMAT_ANALYSIS.after(), before EntryPointAnalyzer at BLOCK_ANALYSIS. AutoAnalysisManager's block-added event carries an AddressSet covering the full memory block; EntryPointAnalyzer.findDummyFunctions() finds one-byte functions inside that set, then doDisassembly() and fixDummyFunctionBodies() repair them. Native point-only memory events had omitted this scope. The original source methods and behavior are recorded in the PDB and entry-point GHIDRA_PORT notes.
- After moving PDB Universal before block analysis and preserving block ranges, the same native default integration command completed in 4.117 s wall / 1,387 ms analysis. It produced 356 functions, 11,163 instructions, 6,574 references, 354 exact functions, and only 2 body mismatches at 0x14000B400 and 0x14000B420; missing, unexpected, and no-return mismatches were all zero. Progress history confirms PDB Universal now precedes Disassemble Entry Points. The prior 15 PDB-function deltas were repaired, returning the fixture to its earlier 354/356 match.
- Focused tests/builds: PDB Universal wrapper passed 1/1 CTest target (0.70 s CTest, 52.4 s total build/test including shared dependency rebuild); Disassemble Entry Points wrapper passed 1/1 CTest target, including the new off-seed range regression (0.36 s CTest, 57.8 s total build/test). The CLI target was rebuilt twice (31.2 s and 44.7 s) after module dependency changes; both succeeded. The small integration CLI was run twice (4.0 s and 4.1 s).
- Investigation/tool failures in this interval: one PowerShell diagnostic had an invalid pipeline after a foreach loop (0.3 s) and was corrected; two patch attempts had stale context because adjacent edits had already changed the target blocks (no source loss; corrected with focused hunks). No compiler or test failure occurred.
### 2026-10-16 05:29-05:48 UTC - Full 50-minute GTA5 correctness pass

- Started a full, unbounded default-profile run of the GTA5 executable with AIF and DSA enabled and a 3,000,000 ms (50-minute) analysis limit. Progress and summary files are under `build/analyzer_cli_results/` (ignored build output). The progress file records start time `2026-10-16T05:29:01.988Z`; at this checkpoint it is still running after 1,168.1 seconds.
- The current early oracle snapshot is 145,453 exact functions, 23,127 missing or pending functions, 7 body mismatches, 2 no-return mismatches, and 71 unexpected entries. These are intermediate counts, not a completion result.
- Correlated CLI telemetry under service `recode-analyzer-cli`, operation `op_56f52ddb8f9ca21a6e432148b440ca1e`, and trace `8a2b71a87763eae2a6f45f03511b50e9`. Tempo contains analyzer spans through the early queue, but the root span and later spans are absent. Loki confirms the `Create Address Tables` start record and its scan sizes (194,275 relocation-index candidates across 82,235,274 scan addresses); no periodic scan-progress record is visible yet. Do not treat Loki index `entries` as exact log-line counts.
- Callback history attributes 26 unexpected functions to an interval between scheduled analyzers, 28 to `Shared Return Calls`, and 17 to `Subroutine References`. A `Subroutine References` completion at 05:34:29 reports 321 unique call targets and 17 new functions, all of which coincide with unexpected oracle events. The preceding `Reference` analyzer completed at 05:34:26 with changes. The native analyzer currently listens to `code_added`, `reference_added`, and `flow_changed`, while Ghidra's `FunctionAnalyzer` is an instruction analyzer and collects calls from its instruction change set. Extra reference-only triggers are a concrete compatibility hypothesis to verify with a focused event regression.
- Ghidra `SharedReturnAnalysisCmd.createFunction()` queues `CreateFunctionCmd` through `AutoAnalysisManager.schedule()` while its analysis thread is active. The native shared-return pass currently calls synchronous `AnalysisContext::create_function()` during candidate iteration; its first large callback created 51,229 functions and produced 28 unexpected entries. This is a second concrete hypothesis: immediate boundary/body mutation may let later candidates observe functions that Ghidra has only queued. Keep the change pending until a fixture and completed GTA5 rerun confirm it.
- `Create Address Tables` has remained active since about 05:35:14 UTC; process memory peaked near 16.9 GiB and later fell below 15 GiB while using approximately one CPU core. The 50-minute limit is not close, so the run is being allowed to finish before source changes or another expensive validation.
### 2026-10-16 05:55 UTC - CATA progress visibility checkpoint

- At 05:55:31 UTC, the corrected GTA5 CLI run remained active at about 26 minutes of its 50-minute ceiling. `Create Address Tables` had run for about 20 minutes; the progress JSON reported it as running while `active_work` remained null. Its oracle snapshot was unchanged at 145,453 exact functions, 23,127 missing/pending, 7 body mismatches, 2 no-return mismatches, and 71 unexpected functions. Aggressive Instruction Finder and several later analyzers were still pending, so this is not a final correctness result.
- The CLI log contains the `Address table scan started` event but no subsequent `Address table scan progress` event. The source has elapsed-time checkpoint calls in both the outer candidate loop (each 4,096 relocation candidates) and the nested pointer reader (each 4,096 considered cells); both call sites share the same timed logger. No Loki checkpoint was observed, but the absent event does not identify which loop is active. The analyzer also does not publish `AnalyzerWorkProgressSnapshot`, leaving the JSON dashboard without scan counters. This is an observability gap, not evidence by itself of a scan correctness defect.
- The existing process is still using roughly one CPU core and about 14 GiB working set. The 50-minute run is being allowed to continue so that all scheduled analyzers can contribute to the eventual oracle comparison.
### 2026-10-16 06:10 UTC - No scan advancement observed

- The same GTA5 run remained in `Create Address Tables` at 06:10:13 UTC after approximately 35.1 analyzer minutes and 41 minutes of total elapsed time. The progress file still showed 145,453 exact, 23,127 missing/pending, 71 unexpected, 7 body mismatches, and 2 no-return mismatches. The process retained about 13.6 GiB working set and accumulated about 2,463 CPU seconds.
- A Loki index-stat query for `{service_name="recode-analyzer-cli"}` from 05:58 to 06:08 returned zero streams/chunks. No analyzer telemetry can be correlated after that time; local progress JSON remains the source for stage and oracle state.
- The run continues under the explicit 50-minute limit. The scan has not emitted a progress snapshot and no downstream analyzer has started, so no final correctness conclusion is available yet.
### 2026-10-16 06:20 UTC - First 50-minute run timed out; scope correction

- The run started at 05:29:01.988Z and ended at 06:19:03.991Z after 3,004,000 ms. The analyzer process ignored cancellation and was terminated after the configured two-second cancellation grace and bounded finalization grace. The summary is `build/analyzer_cli_results/gta5_default_correctness_50m_range_parity_20261016_0530_summary.json`; it records `status=failed`, `timed_out=true`, and contains no completed analyzer averages or final oracle result. The last progress snapshot at 06:18:59.864Z showed 145,453 exact, 23,127 missing/pending, 71 unexpected, 7 body mismatches, and 2 no-return mismatches.
- `Create Address Tables` was still running at 2,631.09 seconds (about 43.9 minutes); `Decompiler Switch Analysis` had completed in 86.88 seconds and `Aggressive Instruction Finder` had not started. The redirected console log recorded 439,000 OpenTelemetry SDK warning/error occurrences, but the bounded handler intentionally discards their messages, so their cause is not yet known. Loki had no data for the CLI service in a later 05:58-06:08 UTC statistics query.
- Inspection of `HEAD:services/analyzers/tests/cli/default.json` confirmed that `Create Address Tables` and `PDB Universal` were disabled in the original default profile. The user had asked to add AIF and DSA; the test profile had additionally enabled CATA and PDB. Those unrelated toggles and the address-table minimum-entry override were restored to the original default values in both `default.json` and `gta5_default_unbounded.json`; AIF and DSA remain enabled. This removes an unrequested 43.9-minute stage from the next correctness run.
- The first PowerShell edit attempt used `$10` as a regex replacement, producing invalid JSON and a UTF-8 BOM. JSON parsing caught it immediately; the file was repaired with an explicit field replacement and UTF-8 without BOM, then both configs parsed successfully. The failed edit/validation took about 0.5 seconds and no analysis used the invalid files.
- A second full GTA5 run started at approximately 06:20:14.8Z with the corrected scope and the same 50-minute analysis ceiling. Its progress JSON is `build/analyzer_cli_results/gta5_default_correctness_50m_scope_fix_20261016_0620_progress.json`.
### 2026-10-16 06:24 UTC - Corrected-scope run and delayed telemetry ingestion

- The corrected-scope run started at 06:20:14.791Z with `Create Address Tables` and `PDB Universal` disabled, while AIF and DSA remained enabled. At 06:24:00Z it had reached `Decompiler Switch Analysis`, checking 100,409 of 146,358 candidate function bodies and reporting 105,190,535 instructions in the work snapshot. The intermediate oracle state was 145,392 exact, 23,181 missing/pending, 54 unexpected, 11 body mismatches, and 2 no-return mismatches; these are live values, not final totals.
- The run's Grafana operation is `op_83d78a27914f8c69357a1a465f254bc2`, trace ID `dadfd9cb2b54ff2c820d03e64179ee06`. Tempo metrics for 06:20-06:25 show 26 legacy analyzer spans, 5 Shared Return invocations, 2 Subroutine References invocations, and 332 decompiler action-group spans; the DSA analyzer span is still open and not yet in the completed-span aggregation. Loki initially returned no data but later indexed one stream with about 11.3 MB over this interval, indicating ingestion delay rather than a dead datasource. Grafana datasource health checks were OK for both Loki and Tempo; local TCP 4318 was reachable.
- The CLI console had counted about 142,900 OpenTelemetry SDK warning/error callbacks by 06:24. The shared handler aggregates and discards SDK messages, so the warning cause remains unknown. The telemetry is reaching Loki/Tempo despite the high internal diagnostic count; no exporter-specific root cause is claimed yet.
- One attempted `get_tempo_traceql_docs` call omitted its required `topic` and returned an argument error; retrieving the `basic` and `metrics` sections corrected the query workflow. A full trace fetch produced an oversized response, so subsequent checks use bounded Tempo metrics and narrow Loki queries.
### 2026-10-16 06:33 UTC - Live mismatch attribution in corrected-scope run

- At 06:33:42Z the corrected GTA5 run had elapsed 13.46 minutes. AIF was completed; `Reference` was active. Oracle counters remained 145,453 exact, 23,127 missing/pending, 71 unexpected, 7 body mismatches, and 2 no-return mismatches. The run had not yet written its final summary.
- The 71 live unexpected functions are grouped by callback time and progress-stage history: 26 appeared at 06:20:18 before the first analyzer, 28 appeared during `Shared Return Calls` at 06:22:47-06:22:51, and 17 appeared during `Subroutine References` at 06:25:37. The expected addresses for the initial 26 are absent from oracle entry addresses; a read-only PE parse confirms each is a non-chained `.pdata` row in `.text` with a valid x64 function prologue. Their origin is therefore narrowed to PE provider-function seeding, but the reason Ghidra excludes those rows remains unresolved.
- Tempo for `op_83d78a27914f8c69357a1a465f254bc2` / `dadfd9cb2b54ff2c820d03e64179ee06` returned 1,641 spans. Aggregate durations include Disassemble Entry Points 127.72 s, Shared Return Calls 12.60 s total across 5 invocations, and Subroutine References 3.36 s across 2 invocations. Loki contains DSA completion logs with the same trace ID, but Tempo searches return no DSA or AIF analyzer spans even after those analyzers complete; this is a telemetry visibility gap to investigate. A large trace fetch was parsed locally and reduced to aggregate names/durations to avoid another oversized transcript.
- Read-only PE/oracle inspection took roughly 1.6 s for PE rows and 0.7 s for byte dumps; searches used to locate the oracle initially targeted the worktree, where the 99.7 MB file is absent, then were corrected to the main checkout path. One initial regex query failed due Windows/Ripgrep quoting and was replaced with a fixed-string search (about 0.3 s).
## Implementation Details

- This worktree isolates implementation changes from the user's current checkout. The initial change is based on a fresh native/Ghidra comparison and the original Java body-repair path.
- The earlier Java-compatibility review is available at [`services/analyzers/review/2026-10-15_10-32-44_default_java_compatibility.md`](../services/analyzers/review/2026-10-15_10-32-44_default_java_compatibility.md). It correlates 32,068 GTA5 body mismatches with one-byte native bodies, 32,067 of those at non-chained `.pdata` starts, and identifies Ghidra's dummy-function repair path as the strongest first experiment.
- The fresh small-binary oracle is `build/oracle_deltas/integration_baseline/functions.json`; its summary records the input identity and Ghidra timing. The native baseline summary is `build/oracle_deltas/integration_native_baseline_summary.json`.
- [`disassemble_entry_points.cppm`](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm) now repairs existing one-byte function entries with completed flow after its seed batch. The repair path is covered by [`disassemble_entry_points_tests.cppm`](../services/analyzers/disassemble_entry_points/tests/disassemble_entry_points_tests.cppm), while the existing qsort/chained `.pdata` invariants remain in [`function_body_tests.cppm`](../services/analyzers/shared/tests/function_body_tests.cppm). The remaining `vfunction3` regression correlates with a later no-return caller-repair phase; that phase is under investigation and has not been modified yet.
- [`non_returning_functions.cppm`](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm) now follows only pure `FALL_THROUGH` references after call sites, treats only x86 `INT3` as the indicator, and scopes target-only fallback to the analyzer's evidence map. This matches the inspected Ghidra `RefType.isFallthrough()` and `FindNoReturnFunctionsAnalyzer` paths while avoiding the former whole-program target sweep. Focused tests pin each case.
- [`shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm) and [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) now include computed jumps in Shared Return's eligibility and preserve `computed_jump` -> `computed_call` -> `computed_jump` identity across flow-override application/reset. Focused test additions cover known targets, contiguous discovery, and shared reference-index updates. The focused Shared Return target and later full project suite passed.
- The benchmark process entry point [`main.cpp`](../services/analyzers/tests/cli/main.cpp) now initializes and flushes telemetry so the runner's existing spans can reach the local OTLP collector.
- The analyzer span and completion log report single-byte candidates, undecoded/incomplete-flow skips, repair attempts, and changed bodies as aggregate counters; no per-function log or full result snapshot was added.
- [`non_returning_functions.cppm`](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm) now emits one structured record for each newly inferred no-return function. Grafana previously exposed only aggregate counts, so this adds decision context needed to tie a no-return inference to live oracle body/no-return deltas without logging inside the instruction loop.
- [`decompiler_switch_analysis_tests.cppm`](../services/analyzers/decompiler_switch_analysis/tests/decompiler_switch_analysis_tests.cppm) now pins exact Ghidra `body_ranges` for two switch functions in the integration executable. The focused context first creates the adjacent `memcpy_repmovs` function at `0x140006A50`; this supplies the `.pdata` boundary the production manager seeds and prevents the memcpy test body from inheriting that neighboring range.
- The DSA module [`README.md`](../services/analyzers/decompiler_switch_analysis/README.md) and [`GHIDRA_PORT.md`](../services/analyzers/decompiler_switch_analysis/GHIDRA_PORT.md) now identify this oracle-range regression and its boundary setup.
- [`non_returning_functions.cppm`](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm) now mirrors Ghidra's `getFunctionAfter()` boundary test: an address covered by an earlier overlapping body is not treated as a function boundary unless it is the next entry or lies inside the current instruction. The focused regression is `EarlierOverlappingBodyDoesNotCreateNoReturnEvidence` in [`non_returning_functions_tests.cppm`](../services/analyzers/non_returning_functions/tests/non_returning_functions_tests.cppm). Its change reduced the next full GTA5 run's body mismatches by 13,933 and no-return mismatches by 648 versus the completed control, while keeping runtime under nine minutes.
- The CLI oracle now checks `no_return` state live as well as body ranges, resolves provisional flag mismatches when later analyzer events mutate functions, and includes no-return diagnostics in progress/summary output. This made the no-return parity gain visible before the final report.
- The next measured body-delta profile is dominated by native subranges inside larger oracle bodies (15,289/16,099); 9,617 cases keep the same outer endpoints while native membership has internal gaps. The analysis report has not yet been rewritten with the latest complete address table.

- Guard-function source comparison: native PDB application in [pdb_universal.cppm](../services/analyzers/pdb_universal/src/pdb_universal.cppm) decodes procedure addresses and rebuilds provider bodies; native entry traversal is in [disassemble_entry_points.cppm](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm). Original Ghidra code in GHIDRA_SOURCE_DIR uses PdbUniversalAnalyzer.java, FunctionSymbolApplier.java, and DefaultPdbApplicator.java to create one-byte function placeholders and schedule eligible procedure symbols for a bulk disassembly pass. PyGhidra shows the final listing still has no instruction for these entries, despite valid executable bytes; the exact source of that final difference is not established.

- [`shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm) now treats incoming conditional calls as conditional flow when filtering default contiguous-target candidates, matching Ghidra's `isFlow()` plus `isConditional()` check. [`shared_return_calls_tests.cppm`](../services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm) adds a regression with a conditional call and an unconditional jump to the same missing target; focused build/test validation is pending.

## Problems and Resolutions

- The first baseline build command used `build.bat` without a PowerShell path prefix and failed immediately because PowerShell does not search the current directory for commands. Retried correctly as `./build.bat` (PowerShell syntax ` .\\build.bat`); the clean target build and native baseline run passed.
- The first source-read batch used an incorrect Ghidra checkout subpath and an overly broad recursive listing of Kuna fixture files, which produced a missing-file error and truncated output. A narrow inventory resolved the path, and the original `EntryPointAnalyzer.java` repair methods were inspected directly.
- One PowerShell summary-inspection attempt used an undefined regular-expression backreference and printed a parser diagnostic for each error row (<1 second); a corrected explicit-capture expression produced the one-byte mismatch count.
- The first Grafana trace search immediately after the short CLI run returned no trace while OTLP ingestion was still in flight. A later narrow search by benchmark span name found the trace and the corresponding Loki analyzer log. Loki index stats reported zero streams for that time window despite the targeted log query returning the matching record; this stats response is not treated as evidence of absent logs.
- `docker compose -f observability/compose.yaml ps` could not interpolate the unset local-only `GRAFANA_ADMIN_PASSWORD` from `.env`; this read-only status query did not start or change services. `docker ps` showed the collector running, and the CLI trace and log were confirmed through Grafana MCP.
- The OTel SDK printed two bounded warning/error occurrences during CLI shutdown although Tempo and Loki both received the run. The shared SDK handler intentionally drops raw diagnostic text, so the warnings' precise cause remains unconfirmed.
- The full GTA5 CLI printed 22 generic OpenTelemetry SDK warning/error occurrences, even though provider force-flush and shutdown reported success. The first targeted Tempo search for the full run returned no trace; exporter delivery is not established for that run yet. The smaller integration trace/log was confirmed.
- An offline `python -c` JSON inspection failed immediately (<1 second) because PowerShell's native-command argument handling removed quotes/backslashes from the Python source. Retried with a bounded PowerShell `ConvertFrom-Json` inspection; the 99.7 MB oracle parse took about 14-18 seconds and returned only the requested function metadata.
- One initial PowerShell scan of the 101,120 summary errors exceeded the default 10-second command window, and its session handle was not retained; reran the bounded scan with a 30-second window, which completed in about 4 seconds and found eight remaining one-byte body mismatches.
- The first inspection of the worktree-relative GTA5 oracle path failed because the large oracle is in the main checkout, not copied into the paired worktree. Re-read it through `C:\RE\re\tests\ghidra_analysis_oracle\data\report\gta5\functions.json`; no files were changed by the failed lookup.
- Full validation emitted three CMake C++ module location disagreements for existing PDB Universal and Microsoft Demangler modules during dyndep scanning. Ninja completed the remaining build targets and CTest passed; the underlying scan diagnostics remain an environment/build-graph issue to monitor if they recur.
- `architecture_end_to_end_tests` printed more than 123,700 aggregated OTel SDK warning occurrences while `FunctionReportGenerationWritesAllOracleStyleFiles` ran, although that test and all 61 CTest tests passed. The exact underlying SDK warning is not exposed by the configured bounded handler and remains an observability follow-up.

- The two guard-helper deltas are now understood as Ghidra-versus-native discovery behavior: Ghidra retains imported, instruction-free one-byte placeholders, while either native PDB Universal or native entry-point disassembly decodes valid code at those addresses. Original Ghidra PDB code creates one-byte functions and schedules eligible procedure addresses for bulk disassembly, but the final Ghidra listing still has no instruction. The exact Ghidra refusal reason remains unknown. Disabling both native discovery routes merely omits expected functions, so no coverage-reducing workaround was applied.
- The initial seed-only diagnostic used an unsupported profile name and exited with status 1 in under 0.5 seconds. Changing only the profile field to the supported default identifier resolved the config error; no repository source was changed by that failed command.
- The first DSA exact-range assertions observed 10 native ranges versus 9 oracle ranges. Inspection showed the extra `[0x140006A50-0x140006A5F]` interval was already in the directly constructed context before the analyzer callback because the test had not created the preceding PE function entry. The native full-analysis report for `memcpy` contains exactly the nine oracle ranges. Adding the neighboring function to test setup restored the intended manager boundary behavior; production DSA code did not need a workaround.

## Validation

- PyGhidra diagnostic via scripts/run_ghidra_python.bat completed in 25.845 seconds and confirmed the final Ghidra state at both guard addresses: imported symbol source, inline=false, one-byte body, no instruction, code unit uchar FFh, and incoming reference counts 10 and 3.
- Analyzer isolation results: PDB Universal only completed in 1.026 seconds with 321/356 exact, 35 body mismatches, and no missing entries; Disassemble Entry Points only completed in 1.024 seconds with 201/356 exact, 52 body mismatches, and 103 missing entries. Both independently produced the two guard-helper body differences.
- With both PDB Universal and Disassemble Entry Points disabled, the run completed in 3.027 seconds with 254/356 exact, 81 body mismatches, 21 missing entries, and 108 total diagnostics; neither guard function was materialized. This confirms that eliminating the two body deltas this way would reduce coverage.
- Additional controls: disabling PDB Universal alone retained the two guard differences and yielded 27 total oracle errors; disabling Function Start Search or Subroutine References retained the same two differences. Disabling AIF also retained the same two; disabling DSA added three switch-body deltas.
- The seed-only retry with the supported default profile completed in 1.007 seconds with 253 provider functions and zero instructions; it is a scheduler isolation check, not an oracle correctness pass.
- `./build.bat decompiler_switch_analysis --test --gtest_filter=DecompilerSwitchAnalysis.MatchesGhidraBodyRangesForIntegrationSwitchFunctions`: the first tool output was truncated and treated as unverified. Four authoritative reruns followed: three failed while exposing the missing adjacent-function setup (3.42, 9.87, and 9.58 seconds wrapper time), then the corrected exact-range test passed (9.95 seconds wrapper time; 1.28 seconds CTest time).
- `./build.bat decompiler_switch_analysis --test`: passed the complete DSA test executable (1/1 CTest target) in 7.44 seconds wrapper time and 5.40 seconds CTest time.
- Confirmed `maximum_analysis_pass_duration` remains `std::chrono::minutes{20}` in `services/analyzers/tests/cli/analyzer_cli_config.cppm`; this turn required no additional timeout code change.

- The current default integration-oracle CLI run completed in 2.036 seconds: 354/356 exact, two body mismatches at 0x14000B400 and 0x14000B420, zero missing functions, and zero no-return mismatches. Artifacts: build/oracle_deltas/integration_current_progress.json and build/oracle_deltas/integration_current_summary.json.
- Controlled build-only profiles completed successfully: without AIF, 354/356 exact and the same two mismatches (2.025 seconds); without DSA, 351/356 exact with five body mismatches (2.024 seconds); without entry-point disassembly, 354/356 exact and the same two mismatches (2.023 seconds). These runs isolate observed effects on the integration fixture; they are not GTA5 final results.
- ./build.bat decompiler_switch_analysis --test: passed, 1/1 CTest target in 5.00 seconds; wrapper elapsed 17.294 seconds including configure/build.
- The current fixture CLI emitted 4,325 aggregated OpenTelemetry SDK warning occurrences even though provider force-flush/shutdown succeeded. The exact SDK cause remains unknown; this does not change the oracle counts.
- The earlier ./build.bat all --test passed 61/61 CTest targets, including FunctionReportGenerationWritesAllOracleStyleFiles; it predates the latest timeout/progress-cadence edits and was not rerun for this focused correctness check.

- `scripts/create_agent_worktree.bat analyzer-oracle-min`: passed; created the paired worktrees in approximately 4 seconds.
- `scripts/run_ghidra_python.bat tests/ghidra_analysis_oracle/data/run_ghidra.py --input services/analyzers/tests/data/test_analyzers_integration.exe --output-dir build/oracle_deltas/integration_baseline --analyzers default --max-functions 0`: passed; Ghidra analyzed the fixture and exported all 356 local functions in about 30.37 seconds total pipeline time.
- `build.bat analyzer_cli --start ...` without `./`: failed due to PowerShell command resolution (<1 second); no build or analyzer code ran.
- `./build.bat analyzer_cli`: passed in 8.04 seconds and rebuilt the changed analyzer and CLI entry point.
- `./build.bat disassemble_entry_points --test --gtest_filter=AnalyzerPipelineTest.RepairsUnreferencedProviderPlaceholderAfterDisassembly`: first attempt failed to compile because the test called private `AnalysisContext::seed_provider_functions`; fixed the setup to use `AutoAnalysisManager`'s public entry point.
- The next same test attempt linked successfully but failed in 0.20 seconds because `shutdown_engine` followed an unknown-return call into one padding byte when tested without the no-return analyzer. Replaced it with `memset_repstos` and reran successfully: one selected test passed in 0.19 seconds (about 7 seconds wrapper/build time).
- `./build.bat disassemble_entry_points --test`: passed the full module test executable, 1/1 CTest target, in 2.18 seconds total (0.23 seconds test time).
- `./build.bat non_returning_functions --test`: after two test-fixture corrections and one temporary misplaced diagnostic compile error, the final focused target passed all 22 GoogleTests (1/1 CTest target, 0.65 seconds test time). The test run was repeated three times while repairing setup and evidence ordering; only the final run is a pass.
- `./build.bat shared_function_body --test --gtest_filter=AnalysisContextProviderFunctionTest.FoldsChainedRuntimeRowsIntoTheirParent`: passed 1/1 selected chained `.pdata`/qsort regression in 7.88 seconds test time; wrapper/build took 21.03 seconds.
- Corrected `./build.bat analyzer_cli --start ... --config default --oracle build/oracle_deltas/integration_baseline/functions.json --allowed-errors 1000 ...`: passed after the clean first build. Native analysis took 807 ms and reported 341 functions, 11,077 instructions, 6,285 references, 271 exact functions, 70 body mismatches, 15 missing functions, and 85 total oracle errors.
- Post-change direct `analyzer_cli.exe` default run against the same Ghidra fixture oracle: completed in 1.38 seconds wall / 744 ms native analysis; 341 functions, 11,077 instructions, 6,488 references, 332 exact functions, 9 body mismatches, 15 missing functions, and 24 total oracle errors. Summary/progress JSON are under `build/oracle_deltas/integration_native_repaired_*.json`.
- Grafana `search_tempo_traces` query `{ name = "analysis.analyzer_cli.benchmark" }` for 2026-10-15T12:15:30Z-12:17:00Z returned trace `cd55d3c9c47853e456506dabeb74c013`; `get_tempo_trace` showed 294 spans and the repair counters. A targeted Loki query returned the correlated `Entry-point disassembly completed` record with the same trace ID, operation ID, and 253/253 repair counts.
- Full GTA5 `default` run completed under the 900-second watchdog in 625.783 s analysis / 656.774 s total (10:56.774), with `timed_out=false` and status `completed_with_tolerated_errors`. It produced 132,983 functions, 6,185,347 instructions, 3,114,561 references, and 101,120 final oracle errors: 64,482 body mismatches, 36,570 missing/pending functions, and 68 unexpected entries. The prior baseline totals were 58,321 exact, 73,849 body mismatches, 37,315 missing, and 68 unexpected. The number of exact functions increased to 68,433. Only eight body mismatches still had one-byte actual bodies.
- The CLI run summary reports per-analyzer durations summing to 424.882 s, versus 625.783 s analysis elapsed; the remaining time is scheduler, callback, and other pipeline work and is not an accounting error.
- Real-time history contains three events for `0x14000a3a4`: a body mismatch before repair, an oracle-resolved event after entry repair, then a later 30-range body mismatch. Progress history places that final mutation inside `Non-Returning Functions - Discovered`'s `applying post-call evidence and repairing callers` phase. This is a measured temporal correlation and a concrete next investigation, not yet a proven explanation for all 64,482 body mismatches.
- The first Grafana Tempo search for the GTA5 benchmark over 2026-10-15T12:19:30Z-12:31:00Z returned no trace. The CLI did report successful trace-provider force-flush/shutdown, but also counted 22 generic SDK errors; recheck Tempo/Loki ingestion and correlate the analyzer span before attributing the body regression.
- The most recent GTA5 no-limits `default` pass failed the 900-second analysis cap (900,259 ms analyzer time; 1,000,124 ms CLI total) and exited with status 1. `summary.json` exists but is incomplete. Shared Return accounted for 302.960 s across 18 invocations; Entry Point Disassembly 200.581 s; Constant Propagation 51.200 s; Condense Filler Bytes 81.381 s. The main Shared Return callback alone performed 775,424 jump-reference checks, accepted 36,764 candidates, added 36,699 functions and 45,846 overrides, and queued 28,884 CFG rebuilds. Grafana also recorded roughly 27.6 ms total in no-return spans. This shows the no-return change was successful, but does not identify which Shared Return inner stage dominated the 291.826-second callback.
- `build/analyzer_cli_results/gta5_default_after_noreturn_scope_progress.json` kept stage checkpoints for the failed pass. Among its 89 retained large-candidate checkpoints, the slowest candidate body operation reported 72.65 ms across 71,715 traversed instructions; individual body stages are bounded and do not explain the whole 291.826-second aggregate by themselves. Progress history also showed repeated full jump-reference scans on callbacks that produced only a few new facts.
- `SharedReturnAnalysisCmd.java` and `RefType.java` were read directly. `RefType.COMPUTED_JUMP` sets jump and computed flags without setting conditional; the native `process_jump_to_function()` required direct `FlowKind::branch`, the contiguous pass selected only `unconditional_jump`, and `AnalysisContext::set_flow_override()` accepted only direct/conditional jump kinds. Added code and tests for this confirmed omission; focused validation has not yet run.
- The fresh full GTA5 differential completed with `timed_out=false` in 470.619 seconds of analysis / 493.776 seconds summary time (CLI command wall time 494.749 seconds). It reported 130,224 exact functions and 39,340 diagnostics: 16,099 body mismatches, 23,162 missing functions, 76 unexpected entries, and 3 no-return mismatches. The preceding completed control had 53,921 diagnostics (30,032 body mismatches, 23,162 missing, 76 unexpected, and 651 no-return mismatches). The repeated-run total should be interpreted with these separately recorded timing fields.
- Grafana Loki query `{service_name="recode-analyzer-cli"} |= "benchmark pass ended"` over 2026-10-15T15:03:00Z-15:15:00Z returned the run completion record with operation ID `op_6d34bcd9a6fb70c35552f63146a54102`, trace ID `a1afc15d3edcc8422d703e9ea75c864c`, oracle error count 39,340, and `timed_out=false`. `get_tempo_trace` returned 1,794 correlated spans. The entry-point span took 84.228 seconds and repaired 85,224/85,224 eligible placeholder bodies; the initial no-return scan took 4.119 seconds and recorded 76 next-entry plus 13 current-instruction overlap boundary stops.
- Summary classification: 15,289/16,099 native body intervals are contained within the oracle's ranges; 9,652 have identical outer endpoints, including 9,617 cases where native uses multiple ranges but the oracle uses one. This is the next concrete compatibility target; no new body-expansion change has yet been applied.
- `./build.bat all --test`: passed full build and all 61/61 CTest tests; CTest wall time was 229.94 seconds, overall wrapper elapsed approximately 5 minutes from first invocation through completion. `architecture_end_to_end_tests` passed in 37.00 seconds and its requested `NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` case passed in 27.088 seconds. The CMake module-location messages above did not cause a nonzero exit. The suite printed more than 123,700 aggregated OTel SDK warnings during report generation; all assertions passed.

- Full GTA5 native oracle pass: `.\build\analyzer_cli.exe --exe "<GTA5.exe>" --config "services\analyzers\tests\cli\gta5_default_unbounded.json" --oracle "<GTA5 functions.json>" --progress-json "build\analyzer_cli_results\gta5_default_correctness_50m_20261016_0311_progress.json" --summary-json "build\analyzer_cli_results\gta5_default_correctness_50m_20261016_0311_summary.json" --no-dashboard`: failed by the 50-minute watchdog (analysis 3,000.775 s; summary wall 3,036.653 s; exit 1). The complete incomplete-run counters and analyzer callback durations are in the summary JSON; the CLI was actively indexing constant facts when cancellation arrived.
- Ghidra headless comparison launched through the extension `analyze.bat` with `--analysis-timeout 3000`, the matching defaults-plus-AIF/DSA config, and worktree-local output. It was still at headless import startup at the last check; result validation is pending.

## Performance and Process Reflection

- Task start: 2026-10-15 11:56:12 UTC. Latest checkpoint: 2026-10-16 05:27:10 UTC, or 17 hours 30 minutes 58 seconds of wall-clock elapsed time including time between work sessions. This is not a measure of continuous editing time.
- Recent correctness checks used four short CLI invocations: the default run took 3.891 seconds of process wall time (2.036 seconds reported pass time), and three isolation runs took about 6.8 seconds combined (each reported about 2.0 seconds). The focused DSA build/test took 17.294 seconds total, including 5.00 seconds in CTest. Ghidra source search took about 1.5 seconds. Earlier task investigation, Ghidra runs, builds, and suite timings are recorded above.
- Five full GTA5 passes with AIF and DSA have been attempted since expanding default; the latest four were terminated around the 20-minute pass limit plus bounded cleanup/export. None yielded final oracle reconciliation. Repeating the progress-write cadence experiment did not complete the run, so another identical pass was intentionally skipped.
- The earlier complete project suite passed 61/61 tests and the requested report-generation integration test. It has not been rerun after the most recent CLI-only timeout and progress-write changes; the current focused DSA target passed.
- One native fixture run emitted thousands of generic OTel warnings. Variant output was redirected to ignored build files to keep diagnostics bounded. The telemetry exporter still reports success, but the warning cause and whether it adds meaningful benchmark cost remain unmeasured.
- This continuation spent about five minutes on the DSA regression: roughly two minutes inspecting the range mismatch and aligning the focused context with manager seeding, about one minute editing the test/docs/report, and about 40 seconds in measured test/build waits (the initial truncated attempt has no reliable duration). The exact-range test had four measured reruns after that attempt; three setup failures were useful feedback, then the corrected focused test and full DSA target passed. No broader suite was repeated because this change only alters DSA test setup and its documentation.
- No subagents or worktree conflicts were used. The current worktree remains isolated. A future pass should first settle the two small fixture body deltas and obtain a complete GTA5 oracle result; once correctness changes stabilize, run the requested broad suite and only then return to the 20-minute performance objective.

## Final Outcome

In progress. The analyzer CLI pass limit is 50 minutes. The previous native GTA5 run timed out at 50 minutes, and Ghidra exhausted Java heap during report export before producing a complete GTA5 oracle. The latest focused correctness correction restores PDB semantics to Ghidra: PDB procedures now create one-byte placeholders without disassembling, PDB analysis precedes block disassembly, and bulk memory ranges let EntryPointAnalyzer find placeholders throughout imported executable blocks. On the 356-function integration fixture this returns the result to 354 exact functions with only the two previously known guard-helper body mismatches; there are no missing, unexpected, or no-return mismatches. Focused PDB and Entry Point tests pass. The corrected full GTA5 run is the next validation gate. Full backend tests, commit, and result-preserving optimization toward 20 minutes remain gated on a complete correctness result.

## Continued Execution Update (2026-10-16 UTC)

- A corrected-scope GTA5 run is still active under the 50-minute limit. It started at `2026-10-16T06:20:14.791Z`; at `2026-10-16T06:50:27.932Z` it had run 30.22 minutes, with Aggressive Instruction Finder running. Current counters are 145,453 exact functions, 23,127 missing or pending, 71 confirmed unexpected entries, 7 pending body mismatches, and 2 pending no-return mismatches. The analyzer run has not produced a final summary yet.
- The live function-event history attributes 26 early unexpected entries to provider seeding before the analyzer pipeline, 28 later entries to a Shared Return Calls invocation, and 17 more entries to Subroutine References. These counts reconcile to the current 71 confirmed unexpected entries.
- Ghidra source confirms `SharedReturnAnalyzer` uses `AnalyzerType.FUNCTION_ANALYZER`, and `AutoAnalysisManager.createFunction()` queues `CreateFunctionCmd` work. The native contiguous scan currently materializes each accepted function synchronously inside its candidate loop; this is a concrete scheduling difference to validate against the final deltas before changing it.
- Ghidra `FunctionAnalyzer.added()` scans the supplied code-change set for call instructions. The native Subroutine References descriptor also subscribed to reference-only and flow-change events, allowing work that Ghidra does not schedule from those notifications. Restricted the native descriptor and source-address collection to `code_added`, and added `DiscoversTargetsOnlyFromAddedCodeEvents` to verify reference-only events do not create a function while code-added events still do.
- Oracle function lookup showed that some pending body mismatches overlap oracle functions that have not yet been reconciled in the current live run. Those are not treated as confirmed final body errors until the run completes.
- Validation for the Subroutine References change is pending because the active GTA5 process owns the existing build output; no build or test command has been run since the source edit. The focused build/test will run once the long analysis releases the executable.
- Source inspection verified `FunctionAnalyzer` is registered as `AnalyzerType.INSTRUCTION_ANALYZER`, while `SharedReturnAnalyzer` is `AnalyzerType.FUNCTION_ANALYZER`; the corrected event subscriptions reflect those distinct Ghidra scheduling contracts.
- The native Shared Return contiguous scan now queues accepted new targets until after its candidate loop and caller-CFG flush, records deferred/created counts in a dedicated span, and lets queued `function_added` events revisit incoming jumps. Added a three-callback regression covering the first scan and later target-created passes. Updated `README.md` and `GHIDRA_PORT.md` to document the scheduling contract. Build/test validation remains pending while the original CLI executable is running.
- At `2026-10-16T06:57:21.469Z`, the corrected-scope GTA5 run had elapsed 37.11 minutes, with Constant Propagation active. Oracle counters remained unchanged from the previous checkpoint. The first 50-minute attempt is recorded above as timed out after 50.067 minutes.

## Corrected-Scope Run: Telemetry Volume Checkpoint (2026-10-16 07:07 UTC)

- The corrected-scope GTA5 run started at 06:20:14 UTC and was still active at 07:07:36 UTC (47.4 minutes elapsed, with a 50-minute configured cap). The progress JSON reported 145,453 exact functions, 23,127 missing or pending functions, 71 detected oracle errors, 7 pending body mismatches, and 2 pending no-return mismatches. These are live counters, not final reconciliation totals.
- The latest progress history showed the analyzer manager continuing to cycle through `Shared Return Calls`, `Reference`, `Scalar Operand References`, x86 constant references, and `Aggressive Instruction Finder`; counters were stable across the sampled interval. The run had not emitted a final summary yet.
- Grafana Loki stats for `{service_name="recode-analyzer-cli"}` over 06:20-07:07 UTC returned 178,093 entries across 28 chunks (about 165 MB). The console also showed 443,700+ OpenTelemetry SDK warning occurrences. The installed `SdkInternalLogHandler` intentionally discards SDK message text, so the warning category/root cause is not currently observable. This is a telemetry-feedback limitation; it is not yet proven to be the analysis bottleneck.
- A bounded Loki query found no explicit failure summary in the sampled output; it did surface no-return mismatch snapshots, including late-created functions around `0x141732910`. The query scanned 154,578 lines and returned 12 matching rows, including one unrelated decompiler snapshot, so it is not a complete error inventory.
- Next action: let the 50-minute run finalize, inspect its exit and summary, then validate the pending analyzer source changes with a focused build/test. For a subsequent correctness run, expose a bounded sanitized SDK diagnostic category or provide a CLI telemetry-export switch so exporter saturation can be distinguished from analysis behavior without flooding Grafana.

## Corrected-Scope Run Result and Incremental Scope Work (2026-10-16 07:26 UTC)

- The second GTA5 run finalized at 50.01 minutes with status `failed`; the 50-minute cap was reached while the scheduler continued through another analyzer callback. It emitted no `summary.json`. Final artifacts were 6,194,108 instructions, 2,750,100 references, 146,429 functions, and 4,770,348 constants. Oracle counters remained at 145,453 exact, 23,127 missing/pending, 71 unexpected entries, 7 body mismatches, and 2 no-return mismatches. The 71 unexpected entries were stable and all were reported as oracle errors; timeout was the final error.
- Progress JSON showed repeated whole-context callbacks: `x86 Constant Reference Analyzer` ran 255 times for 699.18 seconds, `Scalar Operand References` 254 times for 562 seconds, `Reference` 255 times for 338.82 seconds, and discovered non-returning analysis 400 times for 435.7 seconds. These observations motivated scope-aware processing and persistent append-only indexes.
- In the task worktree, updated the x86 constant-reference, scalar operand-reference, and Reference analyzers to reuse stable context indexes and process only reference-capable changed instructions when their event contracts allow it. Constant-fact changes still refresh all x86 LEAs and all reference-producing instructions to preserve prior dependency behavior. Added regression tests for late-appended stable facts and code-added event scoping. Existing Shared Return Calls/Subroutine References changes remain part of the active worktree.
- Focused command `build.bat analyzer --test` ran for 58.7 seconds. The changed analyzer modules compiled and the x86, Reference, Scalar Operand References, and Shared Return Calls tests passed. The suite finished 84% (26/31) because linking several test executables failed with `LNK2005`/`LNK1169`: the new out-of-line x86 analyzer constructor/destructor symbols were emitted in both `analyzer_builtin.cpp.obj` and the x86 analyzer module. CTest then reported five missing executables as `Not Run`; this is a linker/build failure, not a test assertion failure. Replaced the incomplete-type `unique_ptr` lifecycle with `shared_ptr` and removed the out-of-line constructor/destructor; rerun the focused build/test to verify this resolution.
- Several initial patch-application attempts targeted the default checkout instead of the designated task worktree. Their unintended x86 source edits were verified to be the only diff in that main-checkout file and restored; all subsequent source edits use absolute task-worktree paths. The brief patch tooling retries took under one second each and did not change the task worktree until the explicit path workflow was used.


## Focused Validation and Updated Deadline (2026-10-16 07:31 UTC)

- The first build attempt after editing the synthetic fixtures failed in 6.8 seconds because the conditional-call reference was inserted into an earlier Shared Return test where its address variable was not declared. Removed that misplaced line and kept the explicit edge in the intended conditional-incoming-flow test.
- Reran build.bat analyzer --test: all 31 of 31 tests passed; CTest reported 7.60 seconds and the full command returned successfully in 24.4 seconds. The log is build/analyzer_cli_results/analyzer_oracle_scope_tests_20261016_0731.log.
- Updated the CLI hard pass limit, timeout diagnostics, help text, and CLI README from 50 to 20 minutes per the latest user instruction. The next GTA5 run will use the corrected default profile, with Aggressive Instruction Finder and Decompiler Switch Analysis enabled and Constant Address Table/PDB analyzers disabled.
- Next validation is a build of the updated analyzer CLI followed by one GTA5 oracle run capped at 20 minutes. The prior 50-minute run remains incomplete and does not establish final correctness.


## CLI Deadline Build Follow-up (2026-10-16 07:32 UTC)

- The analyzer library test mode did not include the EXCLUDE_FROM_ALL analyzer_cli target. The dedicated analyzer_cli build initially failed in 2.2 seconds because the existing Windows guard was misspelled as _WIN30 and included unistd.h; the timeout fallback text also had a malformed zero-minute value.
- Corrected the Windows guard to _WIN32, changed the fallback diagnostic to 20 minutes, and rebuilt with build.bat analyzer_cli. The target compiled and linked in 25.5 seconds. Running build/analyzer_cli.exe --help confirmed its advertised hard cap is 20 minutes.
- The first 20-minute CLI change attempt aborted before writing files because one expected help-string anchor was inaccurate; a targeted replacement then changed only the CLI config, progress, runner, and README files.
- A third corrected-scope GTA5 pass using the newly built CLI is the next validation. It remains an oracle correctness run and will retain the selected default analyzer set.

## CLI Crash Diagnosis and Corrected GTA5 Pass (2026-10-16 07:37 UTC)

- The dedicated CLI build exposed a Windows preprocessor typo (_WIN30), fixed to _WIN32. The executable then faulted before writing progress. Windows Application Error recorded access violation 0xc0000005 at analyzer_cli+0x171929; cdb resolved the stack to ProgressMonitor::append_history_locked called from begin_run.
- Root cause: a prior progress-tuning edit set maximum_history_entries to 0000U. The first append then called pop_front() on an empty deque. The same edit set the JSON refresh interval to zero despite the README claiming five seconds. Restored the 5,000-event bound and five-second cadence. These were correctness/stability defects and also explain unnecessary progress-write load.
- Rebuilt analyzer_cli in 18.7 seconds. A minimal CLI smoke pass on test_analyzers_integration.exe completed successfully in 1.019 seconds and wrote both progress and summary JSON; counts were 10,976 instructions, 333 functions, and 4,774 references.
- GTA5 oracle pass 3 started at 2026-10-16 07:35:29 UTC from the task worktree binary, using the user-provided oracle at C:/RE/re/tests/ghidra_analysis_oracle/data/report/gta5/functions.json, the default profile with Aggressive Instruction Finder and Decompiler Switch Analysis enabled, and the fixed 20-minute cap. Operation ID op_58a7108f54070a24274e625e9f74fc7b; trace ID f742ca0955ce97e7fb2c5e811d8da679.
- At 52 seconds the pass was in entry-point disassembly with 2,591,507 instructions, 85,231 functions, and 872,709 references. Live oracle showed 26 unexpected function entries, two pending body mismatches, and ten pending no-return mismatches; these are early provisional counters and not final reconciliation.
- An initial attempt pointed at an absent worktree copy of the oracle and stopped before analysis. The retry used the provided C:/RE/re oracle. A subsequent attempt faulted from the zero-capacity progress history; no GTA5 analysis was performed before the current corrected pass.


## Live Oracle and Trace Checkpoint (2026-10-16 07:39 UTC)

- Grafana Tempo trace f742ca0955ce97e7fb2c5e811d8da679 (operation op_58a7108f54070a24274e625e9f74fc7b) confirmed entry-point disassembly took 123.3 seconds, Embedded Media took 4.93 seconds, and discovered no-return analysis took 1.24 seconds on this run.
- Shared Return Calls scanned the 6,185,049-instruction image, accepted 41,663 contiguous candidates, and materialized 40,823 targets on its first callback. A later callback scanned 284,768 instructions, accepted 13,244 candidates, and materialized 10,405 additional targets. This is a major source of newly discovered functions and needs final oracle reconciliation against Ghidra behavior.
- At 174 seconds, live counts were 145,359 functions, 145,359 exact, 934 provisional, 23,181 missing/pending, 54 unexpected entries, and 2 no-return disagreements. The progress monitor was also copying the exact count into body_mismatch_functions; this did not affect OracleIndex enforcement, but made the displayed metric invalid. Corrected the source to use progress_counts slot 2. The active process uses the old binary, so its final body counter must be reconstructed as expected minus exact, provisional, and missing until the next build.
- Working set was about 14.7 GiB and free physical memory about 2.4 GiB at this checkpoint. The process remained active; do not run builds or tests until it finishes.
## Updated Correctness Deadline and Active Pass Checkpoint (2026-10-16 07:45 UTC)

- The user updated the correctness evaluation deadline to 50 minutes. The prior GTA5 process had already started with a binary compiled for the earlier 20-minute cap, so it cannot be extended in place. Updated the CLI deadline constant, help/timeout text, and README to 50 minutes for the next built executable. No rebuild is being run while the active process uses about 15 GiB of memory.
- At 9.7 minutes, the active pass remained in analyzer work with 146,412 functions and 6.19 million instructions. The live oracle checkpoint showed 145,427 exact functions, 923 provisional, 23,127 missing/pending, 54 unexpected entries, and two no-return mismatches. The running binary still reports the known incorrect body-mismatch progress field; source already fixes that counter, but this process cannot reflect the source-only correction.
- Analyzer progress at this checkpoint showed repeated stable-work callbacks: Shared Return Calls had 118 invocations, Scalar Operand References and Reference each 63, Aggressive Instruction Finder 63, and Discovered Non-Returning Functions 129. Stack, ASCII Strings, Condense Filler Bytes, and WindowsPE x86 external parameter propagation were still pending. The pending analyzers and missing functions require final reconciliation before deciding which implementation/profile changes are necessary.
- No tests or builds were run during the pass to avoid competing for memory. The process is still subject to its original 20-minute cap; after it exits, rebuild the CLI with the newly requested 50-minute cap and run the next correctness pass.

## CLI Progress Guardrail Repair (2026-10-16 08:01 UTC)

- The preceding native 20-minute GTA5 process had exited; no `analyzer_cli` process remained before rebuilding.
- Before starting a fresh 50-minute pass, reviewed pending CLI progress changes against `HEAD`. Found several malformed constants in `analyzer_cli_progress.cppm`: zero-width ISO timestamp and duration fields, a six-column pipeline bar, incorrect completed/disabled sort ranks, an error-row window that hid all errors, and a zero-second refresh check. These values were unrelated to the intended five-second JSON cadence and would degrade the dashboard or increase callback-side work.
- Restored fixed-width timestamps and durations, the 26-column bar, lifecycle sort order, the last-two-error display, and a five-second refresh check. Kept the intended five-second JSON write interval and the 50-minute analysis limit. No analysis behavior was changed by this repair.
- Next: build only `analyzer_cli`, check `--help`, run the small integration executable as a CLI smoke check, then launch the next full GTA5 oracle pass with the corrected 50-minute binary.

## CLI Build and Oracle Smoke Validation (2026-10-16 08:03 UTC)

- Dedicated command `build.bat analyzer_cli` completed successfully in approximately 31 seconds, including CMake reconfiguration and the incremental CLI compile/link. The first 30-second tool window returned a still-running command session; its single completion read returned success with `Build completed successfully`.
- `build/analyzer_cli.exe --help` completed in 0.23 seconds and advertised the required 50-minute analysis cap.
- Oracle smoke command on `services/analyzers/tests/data/test_analyzers_integration.exe` using `default` and `build/oracle_deltas/integration_baseline/functions.json` returned exit 0 in 3.93 seconds wall / 2.023 seconds analysis. It produced progress and summary JSON; result status was `completed_with_tolerated_errors`, with 341 functions, 11,143 instructions, and 6,618 references. The output also exposed 2,476 OpenTelemetry SDK warning/error occurrences in this short pass, so telemetry warning volume remains a separate observation to correlate with the long run.
- Confirmed the GTA5 executable and 99,738,362-byte oracle exist. The GTA5 config now enables Aggressive Instruction Finder, Decompiler Switch Analysis, and Create Address Tables alongside the native default set, with instruction/event/oracle budgets configured as unbounded and complete oracle reconciliation required.
- Launching the corrected full GTA5 `default` pass with a 50-minute CLI limit. New output artifacts use the `gta5_default_correctness_50m_fixed_20261016_0803` prefix to preserve earlier runs.

## Corrected 50-Minute GTA5 Oracle Pass: Live Checkpoint (2026-10-16 08:18 UTC)

- Started `build/analyzer_cli.exe --exe C:\Users\Fleynaro\Downloads\GTA5.exe --config services\analyzers\tests\cli\gta5_default_unbounded.json --oracle C:\RE\re\tests\ghidra_analysis_oracle\data\report\gta5\functions.json --progress-json build\analyzer_cli_results\gta5_default_correctness_50m_fixed_20261016_0803_progress.json --summary-json build\analyzer_cli_results\gta5_default_correctness_50m_fixed_20261016_0803_summary.json --no-dashboard` with the rebuilt 50-minute CLI.
- At 897 seconds wall time, analysis was still running `Create Address Tables` (555.4 seconds in its callback). It had reached 146,412 functions, 6,192,144 instructions, 2,786,293 references, and 4,768,501 constants. Live oracle counters were 145,427 exact, 923 provisional, 23,127 missing/pending, 54 unexpected, 8 body mismatches, and 2 no-return mismatches. These are provisional until complete reconciliation.
- The process was active (about 903 CPU seconds), with a 17.2 GB working set and 2.37 GB free physical memory. No build or test was run concurrently.
- Grafana Tempo search found trace `d5bfa2ec823eec1a27b26f0fa421dace`, operation `op_3dca76ddae1112e71be150ed57a40879`; the trace root is not yet present. Captured closed spans include 127.624 seconds for entry-point disassembly and 8.032 seconds for the primary Shared Return analyzer span. Loki confirmed the Address Tables scanner started with 82,235,274 address positions, 194,275 relocation-index candidates, and 1,553,199 reference destinations.
- The Address Tables callback has not emitted its expected 30-second progress message in Loki; only its start message is present after more than nine minutes in the callback. Source inspection shows checkpoints occur after each 4,096 candidate/entry cells, so either that threshold has not been reached or checkpoint logging is missing. The active CPU proves the process has not hung; the precise throughput is not yet observable.
- No analyzer result has been finalized yet. Continue monitoring to the 50-minute cap or normal completion, then inspect final deltas and correlate the completed Tempo/Loki data before selecting any correctness change.

## Address-Table Preflight Hotspot Identified (2026-10-16 08:24 UTC)

- Captured a read-only CDB sample from the active process with `cdb.exe -p 77052 -c '!runaway;~* kb 8;qd'` (11 seconds, then detached). `!runaway` showed the analysis thread had accumulated 20:07 of user CPU at 20:07 wall time. Its stack was `AnalysisContext::add_address_table` -> `CreateAddressTablesAnalyzer::analyze`; the hot instruction was incrementing through the complete `instructions_` ordered map.
- Source inspection confirms `add_address_table()` currently checks every table pointer cell by walking all instructions, then does similar whole-map work for data. With 6.19 million instructions, this repeats a multi-million-entry scan for each table cell. This is the measured hotspot behind the long callback; candidate scan throughput was not the active stack.
- The process had reached 1,207.7 seconds total, with 866.1 seconds in `Create Address Tables`, 146,412 functions, 6,192,144 instructions, 2,786,293 references, 54 unexpected, 8 pending body mismatches, and 2 pending no-return mismatches. No final reconciliation or summary had been produced.
- Stopping this incomplete run to repair the behavior-preserving range check is necessary before another correctness pass: waiting to the 50-minute watchdog would repeat the same full-map path. The partial counts are retained as diagnostic evidence only, not as final oracle results.

## First Range-Index Regression Test Attempt (2026-10-16 08:28 UTC)

- Ran `build.bat analyzer --test --gtest_filter=AnalyzerPipelineTest.RejectsAddressTableCoveredByOlderOverlappingInstruction`. The code compiled and linked, but the selected test failed during fixture setup because its search required an executable memory region at least `0x700` bytes long; the `function_body` fixture does not have one. No overlap assertion was reached. The wrapper nevertheless started all 31 analyzer CTest executables with the supplied GoogleTest filter; 30 executables passed, and only the selected shared-function-body executable failed.
- Measured command time was about 71 seconds across the initial 30-second window, one 30-second completion wait, and the final 11-second CTest completion; CTest itself reported 1.95 seconds. Corrected the fixture to use a 64-byte executable region with offsets that keep the older overlapping instruction, the disjoint nearest predecessor, and the target cell inside that region.
- Rerun the focused selection to validate the corrected setup and the production overlap check.
- Reran `build.bat analyzer --test --gtest_filter=AnalyzerPipelineTest.RejectsAddressTableCoveredByOlderOverlappingInstruction`: build succeeded in 10.6 seconds; CTest completed in 0.33 seconds with 31/31 executables passing. The filter selected the new regression in `analyzer_shared_function_body_tests`; other GoogleTest binaries started and exited without matching cases. The regression verified an older long instruction still blocks table publication when the nearest preceding instruction is disjoint.

## Indexed Address-Table Preflight Validated (2026-10-16 08:29 UTC)

- Rebuilt `analyzer_cli` with `build.bat analyzer_cli`; the incremental build completed successfully in about 31 seconds. `analyzer_cli.exe --help` still advertises the 50-minute hard cap.
- Repeated the `default` oracle smoke pass on `test_analyzers_integration.exe`: exit 0, 2.021 seconds reported analysis time, and 4.09 seconds command wall time. Progress and summary JSON were written. Status was `completed_with_tolerated_errors` against the fixture baseline.
- Starting a fresh full GTA5 correctness pass using the indexed instruction-range preflight. It uses the same oracle/profile and 50-minute cap, with output prefix `gta5_default_correctness_50m_rangeindex_20261016_0829`.

## Range-Index GTA5 Pass: Address-Table Stack Check (2026-10-16 08:37 UTC)

- The new GTA5 pass after the indexed preflight fix reached `Create Address Tables` at about 400 seconds total. At 436 seconds total, the analyzer had run about 63 seconds, the live oracle remained at 54 unexpected / 8 body / 2 no-return mismatches and 23,127 missing/pending, and memory was about 17.8 GB.
- A second read-only CDB sample (`cdb.exe -p 71792 -c '!runaway;~* kb 8;qd'`, 3.2 seconds) showed the CPU thread in `ListingConflictIndex::rebuild`, building the analyzer's one-time listing index. The previous pass was still in `AnalysisContext::add_address_table` at 1,207 seconds total / 866 seconds in this analyzer. This confirms the repeated per-cell full-map traversal is gone; the new hot stack is a single index build. The process continued after CDB detached.
- Current stack observation does not yet prove the analyzer will meet 50 minutes or that the final oracle deltas changed. Continue monitoring through table completion and final reconciliation.

## Repeated Listing-Rebuild Hotspot and Incremental Index Update (2026-10-16 08:42 UTC)

- The indexed-preflight GTA5 run was stopped after 712.8 seconds total / 339.7 seconds inside `Create Address Tables`; the live oracle snapshot still showed 54 unexpected entries, 8 pending body mismatches, 2 pending no-return mismatches, and 23,127 missing/pending functions. This was not a completed correctness result. `Stop-Process -Id 71792` ended the diagnostic run in 1.37 seconds so the confirmed bottleneck could be changed without a concurrent build competing for its 17.3 GiB private memory.
- A second CDB attachment (`cdb.exe -p 71792 -c '~0s;kf 5;.frame /r 1;r;ln @rip;ub @rip L10;qd'`) showed the analysis thread in `ListingConflictIndex::rebuild`, called from `CreateAddressTablesAnalyzer::analyze+0x123b`. Disassembly at the call site showed the rebuild immediately after the accepted-table counter is incremented. The earlier full-map scan in `AnalysisContext::add_address_table` had been removed, but the analyzer then rebuilt an index by walking the unchanged multi-million-entry instruction map after every accepted table. A bounded Loki query for operation `op_0492f64cf27ae9f35b7c8daca61a129d` returned its `Address table scan started` event and no checkpoint through 08:41 UTC; the CLI therefore had not reached a scan checkpoint.
- Replaced repeated snapshot rebuilds with sparse page bitmaps for listing bytes introduced during the active scan. Accepted tables add their pointer-byte coverage to the dynamic data index; flow disassembly reports each newly committed instruction to an optional synchronous observer, which adds its bytes to the dynamic code index. The original listing maps are still snapshotted once before scanning. This preserves exact point containment and the pointer-data conflict policy while removing global map traversal from accepted-table and target-disassembly paths. The candidate loop and mutation/oracle callback order remain serial because each candidate changes the shared listing examined by subsequent candidates.
- Added a precondition to the existing pointer-table integration test so it verifies the fixture starts without instructions and therefore exercises the new flow observer. Focused compilation/test and a new full GTA5 pass are pending.

## Incremental Listing Index Validation and New GTA5 Pass (2026-10-16 08:51 UTC)

- `build.bat analyzer --test --gtest_filter=CreateAddressTablesIntegrationTest.RecognizesFixturePointerRun` completed successfully in approximately 72.9 seconds. The wrapper rebuilt 205 Ninja steps and ran the 31 registered analyzer CTest executables with the requested GoogleTest filter; all 31 executable entries passed. Then ran `build/services/analyzers/create_address_tables/analyzer_create_address_tables_tests.exe --gtest_filter=CreateAddressTablesIntegrationTest.RecognizesFixturePointerRun` directly: the selected test passed in 103 ms, with the fixture precondition confirming no instruction ranges existed before table-target disassembly.
- `build.bat analyzer_cli` relinked the CLI successfully in approximately 31.5 seconds. `build/analyzer_cli.exe --help` confirms the 50-minute watchdog and `--allowed-errors` option.
- The first PowerShell smoke wrapper treated an OpenTelemetry SDK stderr warning as a terminating PowerShell error before reporting the CLI status (1.1 seconds). Repeating the same integration-fixture analysis through `cmd.exe` exposed the actual CLI result: exit 1 / `failed` after 3.82 seconds because profile `default` sets `allowed_oracle_errors=0` and the fixture oracle reports 27 deltas (6 body, 6 no-return, 15 missing). Repeating with explicit `--allowed-errors 100` returned exit 0 / `completed_with_tolerated_errors` in 3.83 seconds wall and 1.406 seconds analysis, with the same 27 deltas. This confirmed the CLI and incremental code-index callback work on the fixture; the first shell failure was not an analyzer crash.
- Started a new full GTA5 `default` pass at 2026-10-16 08:51:37 UTC using `gta5_default_unbounded.json`, the 99.7 MB Ghidra `functions.json`, and the 50-minute watchdog. At the first 30-second snapshot the CLI was in entry-point disassembly, with 2 exact functions and 26 live oracle findings; these are provisional. Grafana Loki stats and a bounded pass-start query returned no matching fresh CLI-service stream in the first 90 seconds, so local progress JSON is the current authoritative live source while telemetry is checked again at later analyzer stages.

## GTA5 Telemetry Correlation Correction and First Analyzer Checkpoint (2026-10-16 08:54 UTC)

- Corrected an earlier attribution error: the `op_315c932af369e1a589eb41ea6e12c15f` logs were from the integration-fixture smoke at 08:50 UTC, not the GTA5 run. A time-bounded Loki query after the GTA5 process start identified the actual operation `op_e3772f84483c9b1a0be49cc8e713e4d5` and trace `3275da1978f4e19f5839febf6c24c1e1`.
- Loki `query_loki_stats` returned zero for this fresh CLI stream, although a bounded raw log query returned the matching startup and analyzer records. The first Tempo search used an invalid TraceQL pipeline expression (`span` was placed after `|`); retrieved the basic TraceQL reference and corrected the query form. `get_tempo_trace` then returned 51 correlated spans.
- The Tempo trace reports `Disassemble Entry Points` at 114.144 seconds, with 6,185,189 instructions, 2,153,528 references, 85,231 body repairs and 205 progress checkpoints. The enclosing legacy-analyzer span was 115.235 seconds. Embedded Media took 5.015 seconds and visited 76,040,776 mapped bytes. This establishes that the first major stage completed and its spans/logs are now correlated to the correct process.
- At 150.2 seconds total, the live progress JSON had moved to `Subroutine References`; Shared Return Calls had completed. The provisional oracle snapshot was 135,404 exact, 997 provisional, 33,073 missing/pending, 54 oracle errors, and 11 body mismatches. These are intermediate counters: scheduled later analyzers still have work and final reconciliation has not run. Process memory was approximately 14.9 GiB working set / 15.3 GiB private.

## Incremental Listing Index Pass: Progress and Remaining Data-Map Hotspot (2026-10-16 09:00 UTC)

- The second full GTA5 default pass started at 08:51:37 UTC with the 50-minute watchdog and the 99.7 MB Ghidra oracle. At the 09:00 UTC checkpoint, total analysis elapsed was about 9 minutes. The run remained incomplete and therefore produced no final correctness result.
- The live analyzer progress JSON reported 145,427 exact functions, 923 provisional, 23,127 missing or pending, 54 unexpected oracle findings, 8 body mismatches, and 2 no-return mismatches. These remain intermediate pipeline counters, not final deltas.
- Loki progress for `Create Address Tables` confirmed forward movement: at 132.6 seconds in that analyzer it had scanned 11,540 relocation cells, accepted 4,899 tables, and validated 77,322 target entries. Its candidate source was the 194,275-entry relocation index over 82,235,274 possible byte positions.
- A read-only CDB stack sample (`cdb.exe -p 13856 -c '!runaway;~* kb 8;qd'`) showed the analysis thread in `AnalysisContext::add_data`, called from `AnalysisContext::add_address_table`, called from `CreateAddressTablesAnalyzer::analyze`. Source inspection found `add_address_table` loops over all existing data objects for every pointer cell and also walks the entire data map to locate undefined data to split. `add_data` likewise checks the entire existing data map for each inserted pointer object. This reintroduces a map-size-dependent quadratic path as accepted tables accumulate.
- Stopped this incomplete diagnostic pass at approximately 9 minutes rather than consuming the full 50-minute watchdog; the live counters and Loki checkpoints are retained above for diagnosis. Next change should preserve the exact overlap/undefined-splitting semantics while limiting range checks to ordered-map neighbors and objects intersecting the candidate interval; then rerun the full GTA5 pass.
- Grafana query note: filtering Loki lines by operation ID returned no matches because the operation ID is structured metadata; querying the base `{service_name="recode-analyzer-cli"}` stream returned the relevant records with `recode_operation_id` metadata. This is a query-shape issue, not missing telemetry.

## Data-Map and Table-Ownership Index Validation (2026-10-16 09:07 UTC)

- The 08:51 GTA5 pass was stopped after 541.6 seconds total (about 9 minutes), before the 50-minute limit, because CDB showed the active thread repeatedly entering `AnalysisContext::add_data` from `add_address_table`. Loki's last observed checkpoint had 11,540 of 194,275 relocation candidates scanned, 4,899 tables accepted, and 77,322 targets validated. The CLI snapshot still showed only provisional oracle counts; no final comparison was available. The immediate PID check raced the stop request; a subsequent forced-stop command found the process already absent, confirming it had exited in the interim.
- The remaining cost came from three map-history loops: `add_data()` checked every existing data object, `add_address_table()` checked every pointer cell against every data object and rescanned the full map to split undefined placeholders, and Create Address Tables repeatedly walked every accepted table and every bookmark for each candidate.
- Replaced data-overlap scans with ordered-map predecessor/successor checks under the existing non-overlapping data-map invariant. Address-table preflight now visits only data objects intersecting each pointer cell, and undefined splitting visits only ranges intersecting the candidate body. Create Address Tables now snapshots existing table ranges, incrementally indexes newly accepted table bytes, and hashes existing Address Table bookmark addresses; candidate order and context mutations remain serial and unchanged.
- Added regression coverage for spanning predecessor and successor data overlaps after 128 sparse data objects, plus a second Create Address Tables scan over a previously accepted table without a bookmark. Existing pointer-run and undefined-array split cases remain included.
- Validation: `build.bat analyzer --test --gtest_filter=...` succeeded after the data-map changes; after adding the reanalysis case, the focused analyzer wrapper rebuilt dependent C++ modules in approximately 105 seconds and all 31 registered CTest executable entries passed under the four-case filter. Direct GoogleTest runs confirmed 1 shared data-range case and 3 address-table cases passed in 0.24 seconds total. `build.bat analyzer_cli` succeeded in approximately 34.5 seconds.
- Integration CLI smoke initially failed in 0.20 seconds because the oracle path was relative to the main checkout and absent from the isolated worktree. Re-running with `C:\RE\re\tests\ghidra_analysis_oracle\data\report\analyzers_integration\functions.json` succeeded in 5.28 seconds wall / 3.041 seconds analysis with `--allowed-errors 100`; the fixture's known differences were tolerated. The run reported 20 address tables and completed with the current all-default profile.
- Earlier Loki filtering by operation-ID text was corrected: the ID is structured metadata, so the successful query selected `{service_name="recode-analyzer-cli"}` and matched the operation ID in returned metadata. The live trace and Loki progress records correlated to operation `op_e3772f84483c9b1a0be49cc8e713e4d5` / trace `3275da1978f4e19f5839febf6c24c1e1`.
- The next checkpoint is a fresh full GTA5 default correctness pass using these indexes; the previous two passes were diagnostic and incomplete. No accuracy conclusion will be drawn until a full pass produces a final summary.

## Data-Range Index GTA5 Pass: Entry-Point Checkpoint (2026-10-16 09:17 UTC)

- Started a fresh GTA5 `default` run at 09:15:42 UTC using the 50-minute watchdog, the Ghidra GTA5 `functions.json` oracle, and the data-map/table-ownership index changes. The run uses distinct progress, summary, stdout, and stderr artifacts so it can be monitored without a visible terminal dashboard.
- At 110.3 seconds, `Disassemble Entry Points` had completed at 109.257 seconds in Tempo. It added 6,185,189 instructions and 2,153,528 references, attempted and repaired 85,231 function bodies, and emitted 198 progress checkpoints. The local progress snapshot had 74,108 exact, 11,038 provisional, 84,280 missing/pending, 26 oracle findings, 59 body mismatches, and 10 no-return mismatches; all are intermediate counts awaiting downstream analyzers and final reconciliation.
- The active process was using about 14.1 GiB private memory / 12.0 GiB working set. Its stderr file was only 70 bytes, unlike the earlier observed telemetry-warning flood. No parallel build or test is running.
- Operation `op_dc447f832c5cd36022eedf6215513e83` and trace `8fb92bb1d761e599c65c0b2bfae4ace1` are confirmed in Loki/Tempo. At this checkpoint the entry-point stage completed normally; continue monitoring address-table throughput and final oracle reconciliation before judging correctness.

## Data-Map Index Pass: Flow-Disassembly Hotspot (2026-10-16 09:23 UTC)

- The 09:15:42 GTA5 pass reached `Create Address Tables` at about 7 minutes 20 seconds total. Its first Loki checkpoint, 30.3 seconds into the analyzer, showed 5,130 of 194,275 relocation candidates scanned, 1,545 accepted tables, and 25,231 validated targets. This improved the first-checkpoint throughput over the previous pass (4,699 candidates / 1,329 tables / 21,541 targets at 33.8 seconds).
- The pass remained incomplete, with 145,427 exact, 923 provisional, 23,127 missing/pending, 54 unexpected, 8 body, and 2 no-return oracle findings in the latest local snapshot.
- A read-only CDB stack sample (`cdb.exe -p 52608 -c '!runaway;~* kb 8;qd'`) showed `CreateAddressTablesAnalyzer::analyze` calling `AnalysisContext::disassemble_flow`, then `AnalysisContext::disassemble` and `define_instruction`. The active stack was iterating the ordered `data_` map inside `define_instruction` for instruction/data overlap checks. Accepted tables had already materialized tens of thousands of pointer data objects, so this per-instruction full-map scan would grow quadratically during target flow disassembly.
- Stopped the incomplete pass after approximately 8 minutes 12 seconds to remove this confirmed shared-path hotspot before another full run. The data map has a non-overlap invariant maintained by `add_data` and undefined-range splitting, so `define_instruction` can preserve its exact collision behavior by checking the predecessor that might span the instruction start and data objects starting within the instruction range.
- Add a regression to the shared data-overlap test proving decoded instructions reject both a spanning predecessor and a successor data object while still accepting a clear adjacent byte; then rebuild focused analyzer tests and retry the full 50-minute GTA5 pass.

## Instruction-Definition Range Check and Smoke Validation (2026-10-16 09:27 UTC)

- Replaced `AnalysisContext::define_instruction`'s full `data_` scan with ordered predecessor and in-range successor checks under the same non-overlapping data-map invariant. This is the path used by flow disassembly for newly validated address-table targets; CDB had identified it after the earlier add/preflight scans were removed.
- Extended `AnalysisContextDataOverlapTest.UsesOrderedDataNeighborsForRangeChecks` to reject instructions covered by a spanning predecessor or a data object beginning inside the instruction, while accepting a clean adjacent byte.
- `build.bat analyzer --test --gtest_filter=AnalysisContextDataOverlapTest.UsesOrderedDataNeighborsForRangeChecks:CreateAddressTablesIntegrationTest.RecognizesFixturePointerRun:CreateAddressTablesIntegrationTest.ReplacesUndefinedPointerArrayAndPreservesAdjacentBytes:CreateAddressTablesIntegrationTest.SkipsPreviouslyAcceptedTableBodyWithoutBookmark` succeeded. The C++ module dependency rebuild processed 235 Ninja steps in approximately 94 seconds, then all 31 analyzer CTest executable entries passed under the filter (CTest 2.01 seconds). Direct GoogleTest runs confirmed 1 shared-context case and 3 address-table cases passed in 0.24 seconds total. One existing telemetry SDK warning appeared during a passing fixture case.
- `build.bat analyzer_cli` rebuilt the CLI successfully in approximately 33.6 seconds. An integration-executable default-profile smoke with the analyzer oracle and `--allowed-errors 100` completed in 4.006 seconds wall / 2.026 seconds reported analysis, with status `completed_with_tolerated_errors`. The smoke emitted about 2,031 telemetry SDK warnings at shutdown but exited successfully; no analysis result was persisted beyond the benchmark progress/summary artifacts.
- The 09:15 GTA5 pass stopped at 492.1 seconds total / 57.4 seconds in Create Address Tables. No final comparison was produced. A new full GTA5 attempt using the freshly linked CLI is the next correctness checkpoint.

## Current 50-Minute GTA5 Correctness Pass (2026-10-16 10:03 UTC checkpoint)

- Started the refreshed unbounded `default` profile at 09:27:22 UTC against the 99.7 MB GTA5 Ghidra oracle, with `Aggressive Instruction Finder` and `Decompiler Switch Analysis` enabled and the 3,000,000 ms analyzer watchdog. The CLI writes live progress and summary artifacts under `build/analyzer_cli_results/`; it does not persist full analyzer output.
- At 10:03 UTC (about 35 minutes 39 seconds elapsed), the process was still running in the event-driven analyzer stage, below the 50-minute limit. CLI counters remained provisional: 145,427 exact functions, 923 provisional, 23,127 missing/pending, 54 oracle errors, 8 body mismatches, and 2 no-return mismatches. No final reconciliation was available. Four analyzers (`Stack`, `ASCII Strings`, `Condense Filler Bytes`, and `WindowsPE x86 Propagate External Parameters`) had not started at that snapshot.
- Aggregate timings observed so far include `Disassemble Entry Points` at 133.6 s, `Decompiler Switch Analysis` at 81.7 s, `Non-Returning Functions - Discovered` at 326.3 s across 320 callbacks, `Create Address Tables` at 702.9 s across 236 callbacks, and `Aggressive Instruction Finder` at 267.4 s across 243 callbacks. Callback totals include event-triggered re-entry; do not interpret them as a single uninterrupted invocation.
- `function_event_history` contained 336 entries and had not recorded a new function event after 09:32:56 UTC, although Loki showed Aggressive Instruction Finder materializing instruction candidates every several seconds. Eight recent candidate addresses were checked against the oracle text; only `0x140193c08` matched. Candidate materialization does not itself establish a function or an oracle mismatch.
- Read the original Java analyzer during the run: `AggressiveInstructionFinderAnalyzer` declares one-time analysis and explicitly schedules a one-time follow-up over the residual address set after disassembly. The C++ port instead subscribes to generic memory, code, function, and data events, and rescans executable regions on callbacks. This is a likely scheduling/compatibility difference and a potential contributor to the long event tail; defer any code change until this run's final results are captured.
- Grafana Tempo could not return the complete trace because its decompressed response exceeded 16 MiB (`ResourceExhausted`). Bounded Loki queries remained available and showed recent address-table callbacks were no-match scans over one or two addresses. A Loki query found about 409 MB of CLI log data in the run interval, so further telemetry inspection should remain selective. No destructive telemetry cleanup was performed during the active run.
## Masked-Byte AIF Follow-Up and 50-Minute Retry (2026-10-16 10:31 UTC)

- Compared the current AIF path with the original Java implementation in `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/prototype/analysis/AggressiveInstructionFinderAnalyzer.java`. Confirmed the Java analyzer hashes masked bytes for its two-instruction key and refreshes the function-start table only after function count grows by more than ten percent. It schedules one-time work for the residual address set after disassembling a candidate. On GTA5 x64, the ARM-specific context variants are not relevant to processor decoding, while x86 context values remain a documented native limitation.
- Corrected native candidate signatures to use masked instruction bytes, cached frequency rebuilds to the Java refresh rule, and retained an executable scan cursor across callbacks. AIF now resumes only when a `code_added` event includes an address emitted during its previous candidate disassembly; unrelated manager events no longer restart the residual search. Added focused tests for fixed/variable instruction-mask bits and scheduled continuation behavior. Updated the AIF port note and module README.
- First `build.bat analyzer --test --gtest_filter='AggressiveInstructionFinderIntegrationTest.*'` attempt failed to compile after 15.8 seconds because the new test called private `AnalysisContext::take_pending_events()`. Replaced that test access with the public synchronous mutation observer.
- The corrected focused build passed in 18.3 seconds. CTest started all 31 registered analyzer test executables under the supplied GoogleTest filter; all 31 passed in 1.74 seconds. Then ran `build/services/analyzers/aggressive_instruction_finder/analyzer_aggressive_instruction_finder_tests.exe --gtest_filter='AggressiveInstructionFinderIntegrationTest.*'` directly; all 7 selected tests passed in 0.277 seconds.
- Rebuilt `analyzer_cli` with `build.bat analyzer_cli` in 14.0 seconds. The CLI help confirms the 50-minute analysis limit. Ran a smoke analysis of `test_analyzers_integration.exe` against its Ghidra oracle with `--allowed-errors 100`: exit 0, `completed_with_tolerated_errors`, 2.022 seconds analysis / 4.1 seconds wall. It logged 2,541 OpenTelemetry SDK warning/error callbacks at shutdown; the command and oracle verification still completed successfully.
- Started a new full GTA5 `default` correctness pass at 2026-10-16 10:31:41 UTC with `gta5_default_unbounded.json`, the 99.7 MB Ghidra oracle, and the 3,000,000 ms watchdog. The run is asynchronous so live progress can be checked without blocking user updates. Separate progress, summary, stdout, and stderr artifacts use prefix `gta5_default_correctness_50m_masked_cursor_20261016_1031` under `build/analyzer_cli_results/`. At launch the process was in `preparing`, and no oracle functions had yet been indexed; no correctness conclusion is available until final reconciliation.
- 2026-10-16 10:33-10:35 UTC: the retry completed entry-point disassembly in 86.46 seconds, adding 6,185,189 instructions and 2,153,528 references. At the 4.01-minute snapshot, the event-driven stage was indexing references; 145,423 functions were exact, 923 provisional, 23,127 missing/pending, 54 unexpected entries, 12 pending body-mismatch candidates, and 2 pending no-return candidates. These are still live counters. The process working set was about 15.3 GiB, so a concurrent Ghidra run was deferred to avoid memory pressure.
- Correlated the current run with Grafana operation `op_e62a31594eefa860debdd938e17f58f9` and trace `183176ca9b24dd2b11853cd261bf7b3f`. Tempo returned 1,608 spans while the root remained open; Loki showed the current x86-constant-reference stage adding 221,077 references from 398,059 LEA instructions and the discovered non-returning callback scanning 1,700,184 fallthrough addresses / 373,533 call references with no new no-return markings. An initial TraceQL pipeline-form query was rejected with a parser error; consulted the basic TraceQL reference and reran the search using attribute filters inside the spanset braces. These observations are diagnostic, not a final oracle comparison.
- 2026-10-16 10:37-10:38 UTC: Grafana confirmed the first GTA5 `Create Address Tables` scan completed rather than stalling: 65,072 relocation cells scanned from 191,803 indexed cells, 13,431 tables accepted, and 142,628 target entries validated; elapsed scan time was approximately 92.6 seconds. The progress JSON now shows two callbacks totaling 103.94 seconds, 75,665 instructions and 155,992 references emitted. At 6.34 minutes overall, live oracle counters had returned to 145,427 exact, 923 provisional, 23,127 missing/pending, 54 unexpected, 8 body and 2 no-return mismatches; these remain provisional while event-triggered work continues.
- 2026-10-16 10:40 UTC: grouped the 54 live unexpected-entry events by timestamp and correlated them with the current Grafana trace. Twenty-six starts were emitted together at 10:31:44 during PE-provider seeding; their addresses lie in the previously identified non-chained x64 exception-table rows. Ghidra's `ImageRuntimeFunctionEntries_X86.markup()` does call `markAsFunction()` for nonzero, non-chained rows, so the fact that these rows are absent from the checked oracle still needs live-runtime confirmation or a parser/entry-eligibility explanation. The remaining 28 unexpected starts were emitted between 10:33:27 and 10:33:30 inside the first `analyzer.shared_return_calls` callback (Tempo duration about 6.45 seconds); this is the first confirmed analyzer-owned unexpected-entry cluster to investigate after the run completes. Overall counters remain 54 unexpected, 8 body, and 2 no-return candidates, all still live.
- 2026-10-16 10:42 UTC: narrowed the 28 Shared Return mismatches further. The first `analyzer.shared_return_calls` span created 40,827 functions and reported `selected_scan_function_count=258,715`; the 28 unexpected entries were emitted inside this same callback. Source comparison shows a likely scope mismatch: the native combined analyzer currently treats every event address that coincides with a function entry as a selected target, while Ghidra separates the function analyzer's newly added function set from the instruction analyzer's code-added jump sources and passes only actual jump destinations into the contiguous command. This is a high-confidence candidate explanation, not yet a fix or a final count; capture the current run's final oracle result before changing and revalidating it.
- 2026-10-16 10:46 UTC: at 14.63 minutes, 21 analyzers were completed, 8 were disabled, 4 remained pending, and `Create Address Tables` was in its 90th callback (298.7 seconds cumulative). Its main scan had already completed; subsequent callbacks are short event-triggered work. `Aggressive Instruction Finder` completed 88 callbacks with 803 instructions and zero functions; `Decompiler Switch Analysis` completed 5 callbacks in 58.7 seconds. The previous incomplete 50-minute run had 355 AIF callbacks, so the new continuation state is producing fewer re-entries so far, but the oracle totals are unchanged and no correctness conclusion follows from this alone. The four pending analyzers are Stack, ASCII Strings, Condense Filler Bytes, and WindowsPE x86 Propagate External Parameters. Live oracle counters are still 54 unexpected, 8 body, and 2 no-return candidates; 145,427 exact / 923 provisional / 23,127 missing-or-pending.
- 2026-10-16 10:49 UTC: the current 50-minute pass remained active at 17.48 minutes with about 14.74 GiB working set. It was in `Non-Returning Functions - Discovered`, indexing the final reference targets and then applying post-call evidence; progress showed 1,700,191 instructions and 375,291 references examined in this callback phase. Live oracle counts were unchanged (145,427 exact, 23,127 missing-or-pending, 54 unexpected, 8 body, 2 no-return), so no final reconciliation is available yet.
- 2026-10-16 10:47-10:49 UTC: completed a read-only source comparison for Shared Return scheduling. Ghidra's `SharedReturnJumpAnalyzer` is an instruction analyzer with no one-time pass; it iterates newly code-added source addresses, requires an instruction with jump flow, and adds only actual jump-reference destinations that already have functions. `SharedReturnAnalyzer` separately handles function-added addresses. Native `AnalyzerManager` batches `code_added` and `function_added` as distinct `AnalysisEvent` kinds, but `SharedReturnCallsAnalyzer` currently treats every event address that coincides with a function entry as both a target and contiguous scan seed. The first native callback had selected 258,715 scan functions and emitted 28 unexpected functions during the same callback. This makes event-kind scoping a concrete correctness fix to implement after preserving the current run's final result; no source was changed while the run was active.- 2026-10-16 10:50 UTC correction: closer inspection of `build_java_jump_scan_set()` shows it sorts and deduplicates `selected_scan_functions` before constructing ranges. The 258,715 span attribute counts the raw vector, which can contain the same entry once for `code_added` and once for `function_added`; it does not prove the contiguous scan was twice as broad. Event-kind scoping remains a plausible mismatch only for code-only/replay batches or non-function event addresses that coincide with existing function entries. Keep the 28 unexpected starts correlated with the Shared Return callback as evidence, but do not attribute them to the raw count or treat this as a confirmed root cause until the completed result and input-event composition are checked.- 2026-10-16 10:51 UTC: progress JSON showed no active analyzer for a short interval while the process continued consuming one core. A bounded CDB attach (`cdb.exe -p 74204 -c '!runaway;~* kb 8;qd'`, 2.5 s) resolved the primary stack to `NonReturningFunctionsAnalyzer::analyze()` constructing `FunctionBodyRangeLookup`; the other application threads were waiting and had negligible CPU. This is active analyzer work, not CLI finalization or a deadlock. The constructor currently has no analyzer-work progress callback, so the live UI can temporarily show only a stale completed-analyzer message. Further source review is needed before deciding whether this is a correctness issue or only index-build cost.- 2026-10-16 10:54 UTC: inspected the 26 provider-seeded unexpected entries against the actual GTA5 PE. The input SHA-256 matches the oracle exactly (`9bd5e3e471900734d605aefbb0de3a931b021c16b1ea0a2dff7cdc44d6ed2f63`). All 26 addresses map to non-chained AMD64 runtime rows in executable `.text`; sampled unwind headers have flags `0x3` (handler flags, not `UNW_FLAG_CHAININFO`). Ghidra's `ImageRuntimeFunctionEntries_X86.markup()` therefore appears to mark these as one-byte functions under the checked source, so the native parser's chain classification is not the explanation. The oracle has neighboring functions but omits the 26 entries, which remains unresolved and warrants a live Ghidra comparison after native analysis frees memory. A PowerShell section-table command initially failed to parse (0.2 s) due to placing a pipeline immediately after a `for` block; the corrected read-only command completed successfully in 0.2 s.
- The existing Ghidra source directory's `AGENTS.md` confirms the headless integration entry point is `Ghidra/Extensions/AnalyzerIntegrationReport/analyze.bat`, with timeout, config, output, and Ghidra-install overrides. Its historical `SUMMARY.md` says the GTA5 oracle export reused an already analyzed program and did not itself rerun analysis; a fresh all-analyzer run would be a separate, long operation. Grafana no longer returns the Oct. 13 Shared Return spans in the selected time range, so a fresh Ghidra trace may be needed if source comparison alone does not settle the discrepancy.- 2026-10-16 10:57 UTC: parsed the full exception directory in one buffered read and checked the 28 unexpected entries emitted during the Shared Return callback. None of those 28 starts appears as a `.pdata` runtime-function row, confirming they were introduced by analysis rather than provider seeding. The retry was still progressing at 26.14 minutes, in another short `Create Address Tables` callback; four low-priority analyzers remained pending and live oracle counters were unchanged. This narrows the analysis-generated false positives to the Shared Return path, while the 26 PE-seeded entries remain a separate Ghidra-loader/runtime discrepancy.- 2026-10-16 10:59 UTC: cross-referenced the Shared Return unexpected addresses against the oracle body ranges. At least four entries (`0x1402edad0`, `0x1402edc40`, `0x140f91438`, `0x141212e54`) are included inside discontiguous bodies of different oracle functions whose entries are elsewhere. This confirms a body-ownership discrepancy, but does not by itself explain why Ghidra preserves those blocks while native materializes separate functions; `CreateFunctionCmd.subtractBodyFromExisting()` and its placeholder guard need to be compared against the exact in-flight native ownership state. The current pass is still active at 27.82 minutes in no-return reference indexing; live counters remain unchanged.- 2026-10-16 11:00 UTC: streamed the oracle's `functions.json` line-by-line to test all 28 Shared Return unexpected entries against every body range. Exactly four are covered by an existing oracle function body; the other 24 are not covered by any oracle body. This separates the Shared Return delta into at least two classes: splitting an oracle-owned shared block into a new native function, and creating entries in ranges the oracle does not assign to any function. The first diagnostic attempt failed in 1.4 s because the PowerShell variable `$matches` collided with its automatic regex variable; the corrected streaming query completed in 12.3 s and returned the four owners without loading the full JSON into memory.
- 2026-10-16 11:01 UTC: the 50-minute GTA5 pass remained active at 29.5 minutes with about 14.8 GiB working set. Live analyzer totals showed `Create Address Tables` at about 596 seconds across 223 callbacks, `Non-Returning Functions - Discovered` at about 560 seconds across 607 callbacks, and four analyzers still pending. The error payload schema records category/message but no analyzer field; the 54 current oracle findings still group by the previously observed event ordering (26 provider-seeded PE starts, then 28 Shared Return starts), but no final attribution or result is available until reconciliation. A report append patch failed in under one second because its expected last-line context did not match the current report; the checkpoint was appended using `Add-Content` instead.

- 2026-10-16 11:03 UTC: at 31.76 minutes the GTA5 process was still active at 14.2 GiB working set; the current callback was `Scalar Operand References`, with Stack, ASCII Strings, Condense Filler Bytes, and WindowsPE x86 Propagate External Parameters pending. The provisional counters were still 54 oracle errors, 145,427 exact functions, and 23,127 missing/pending; no final result is available. A streamed oracle-body coverage scan over all 54 current unexpected entries confirmed exactly the four Shared Return addresses previously identified are covered by another oracle function; all 26 PE-provider addresses and the other 24 Shared Return addresses are outside every oracle body. The first scan attempt failed after 1.5 s because updating a PowerShell hashtable while enumerating its live key collection invalidated the iterator; snapshotting the keys fixed it, and the corrected 100 MB scan completed in 18.2 s.

- 2026-10-16 11:04 UTC: the run reached 32.5 minutes and remained CPU-active at about 14.3 GiB working set. `Create Address Tables` had left the running state; `Non-Returning Functions - Discovered` was active again, reporting instruction-walk progress and 638 seconds accumulated over 688 callbacks. Four analyzers were still pending, so no final oracle comparison was yet available.

- 2026-10-16 11:05 UTC: checked Grafana for the live operation `op_e62a31594eefa860debdd938e17f58f9`. Loki returned recent analyzer records from the same operation/trace through 11:04 UTC (917 lines scanned for the six-minute window), while a Tempo search for `analyzer.non_returning.discovered` over 10:59-11:05 returned no spans. The available Tempo trace currently spans only about 126 seconds from process start, despite the live analysis exceeding 32 minutes. The CLI stderr counter had passed 449,000 SDK warning callbacks; `SdkInternalLogHandler` discards message text, so their cause remains unknown. This is a telemetry-export visibility gap, not evidence that analysis stopped: the recent Loki messages and progress file show active callbacks.

- 2026-10-16 11:06 UTC: a compact-status PowerShell command ran in 1.3 seconds but produced a very large, truncated JSON response because `$err` resolved to PowerShell's automatic `$Error` variable and serialized error-record metadata. Replaced it with distinct variable names and explicit selected fields; the corrected status query completed in under one second and showed 34.28 minutes elapsed, `Non-Returning Functions - Discovered` active at 677.6 seconds/731 calls, with four analyzers still pending and 54 provisional oracle errors.

- 2026-10-16 11:07 UTC: inspected the installed OpenTelemetry C++ 1.28.0 source. Its `BatchSpanProcessor` emits one warning for every span dropped after the default 2,048-entry queue fills. The current shell has no `OTEL_BSP_*` overrides, and the telemetry setup constructs `BatchSpanProcessorOptions{}`; queue saturation is therefore a plausible explanation for the very high warning count and the missing recent Tempo spans, but it remains unconfirmed because this project intentionally discards SDK message text and the running process environment was not independently read. Do not attribute the warning count to queue overflow as a proven cause.

- 2026-10-16 11:08 UTC: at 36.71 minutes the native run was still active at 14.1 GiB working set. `Non-Returning Functions - Discovered` had accumulated about 738 seconds over 794 callbacks; Stack, ASCII Strings, Condense Filler Bytes, and PE external-parameter propagation remained pending. The 54 oracle error counter had not changed. Grafana reports both Loki and Tempo datasources healthy. Narrow Loki line filters for representative unexpected PE and Shared Return addresses returned no entries (the base stream was scanned), so current logs do not provide per-address analyzer provenance.

- 2026-10-16 11:09 UTC: the 50-minute run reached 37.63 minutes with 54 unchanged provisional oracle errors, 145,427 exact functions, and 23,127 missing/pending. `Create Address Tables` was active at about 764 seconds across 298 callbacks; Stack, ASCII Strings, Condense Filler Bytes, and WindowsPE external-parameter propagation remained pending. The compiled CLI and progress JSON both reflect the configured 3,000,000 ms (50-minute) analysis limit.

- 2026-10-16 11:10 UTC: a read-only CDB stack sample (`cdb.exe -p 74204 -c '!runaway;~0s;kb 14;qd'`, about 1.0 s) showed the main thread inside `AutoAnalysisManager::artifact_counts()` from `analyze()`. Source inspection confirms this helper walks every function twice, every reference once, and every external symbol once; it runs before and after each analyzer callback, while callback timing explicitly excludes that accounting. The process had accumulated about 2,289 CPU seconds at 38 minutes wall time, so this is active single-threaded measurement work rather than a blocked analysis. This is a concrete post-correctness optimization candidate and explains some analyzer-time versus wall-time gap; no code change was made during the correctness pass.

- 2026-10-16 11:11 UTC: source comparison found a likely cause for part of the 23,127 currently unseen oracle entries. Ghidra's `FunctionStartAnalyzer` calls `setDefaultEnablement(true)`; `Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPostAnalyzer.java` (resolved under `GHIDRA_SOURCE_DIR`) is also default-enabled and participates when the loaded architecture pattern set has code/data constraints. Native default config explicitly disables both `function_start_after_code` and `function_start_after_data`, although their descriptors listen for `code_added` and `data_added`. The current pass is the baseline with both disabled; after it completes, enable these Ghidra-default phases and compare the resulting oracle counts before deciding whether this explains the missing functions.

- 2026-10-16 11:12 UTC: downgraded the Function Start post-phase hypothesis after checking the actual Ghidra language/compiler pattern selection. GTA5 uses `x86:LE:64:default` with compiler `windows`, which resolves to `Ghidra/Processors/x86/data/patterns/x86-64win_patterns.xml`; its relevant `funcstart` constraint is `validcode="function"`, with no `after=instruction`/`after=data` or code/data prerequisite. Ghidra's `FunctionStartPostAnalyzer.canAnalyze()` requires code or data constraints, while function-constrained patterns are handled by `FunctionStartFuncAnalyzer`. Therefore native disabling After Code/After Data is unlikely to explain this GTA5 delta. The 11:11 observation remains documented as an initial hypothesis, now superseded by this direct pattern check.

- 2026-10-16 11:13 UTC: at 41.25 minutes wall time, summed analyzer callback durations were 39.41 minutes, leaving 1.84 minutes of dispatch/accounting/finalization overhead. The current top callback totals were Create Address Tables 14.13 minutes (332 calls), Non-Returning Functions - Discovered 13.97 minutes (892 calls), Shared Return Calls 1.95 minutes (864 calls), and Disassemble Entry Points 1.44 minutes. This refines the previous stack-based inference: `artifact_counts()` contributes to the wall-time gap, but the two long analyzers account for most measured runtime.

- 2026-10-16 11:14 UTC: the baseline reached 42.01 minutes and remained active. `Create Address Tables` had accumulated 865 seconds over 339 calls; Stack, ASCII Strings, Condense Filler Bytes, and WindowsPE external-parameter propagation were still pending. The provisional oracle error count remained 54. The run is being allowed to reach natural completion or its configured 50-minute watchdog so the final missing-evidence summary can guide the next correctness change.

- 2026-10-16 11:14 UTC: verified the active run's `gta5_default_unbounded.json` configuration directly: Aggressive Instruction Finder and Decompiler Switch Analysis are enabled; Decompiler Parameter ID, Call Convention ID, and the Function Start after-code/after-data phases are disabled; both `maximum_disassembly_instructions` and `maximum_events` are `uint64_t` maximum, so no work-count cap is truncating this correctness pass. The oracle error allowance is also unbounded for diagnosis, with all deltas still recorded in progress JSON.

- 2026-10-16 11:15-11:16 UTC: at 44.28 minutes wall time the 50-minute run was still active, with 21 analyzers completed, Create Address Tables running (15.25 minutes accumulated across 359 callbacks), and Stack, ASCII Strings, Condense Filler Bytes, and WindowsPE external-parameter propagation pending. Non-Returning Functions - Discovered had accumulated 15.08 minutes. Oracle counters remained provisional: 145,427 exact, 923 provisional, 8 body mismatches, 2 no-return mismatches, 54 unexpected entries, and 23,127 missing/pending. No correctness conclusion is drawn until final reconciliation. A compact status command's final artifact-list expression failed due to PowerShell pipeline syntax after printing the metrics; it changed no files and completed in under one second.

- 2026-10-16 11:21-11:23 UTC: the 50-minute watchdog stopped the analysis at 50.04 minutes (`timed_out=true`, `analysis_completed=false`); 22 analyzer rows completed, four were skipped at the deadline, and eight were disabled by the profile. The CLI took about 1.2 additional minutes to exit after the stop request. A CDB sample found the main thread releasing the function-ID database cache; the process exited normally and wrote the summary. Final partial-context evidence: 146,412 functions, 6,272,208 instructions, 2,973,543 references; oracle 145,427 exact, 923 provisional, 8 body mismatches, 2 no-return mismatches, 54 unexpected entries, 23,127 missing. Of missing oracle starts, 23,094 were executable, 7,493 already decoded, 920 were inside another native function body, only one had a candidate proposal/function-start candidate, and 11,054 had incoming references (1 call, 1,270 jumps, 9,802 data). The pass produced no conclusive final reconciliation because it timed out.
- Compared with the earlier completed unbounded summary (`gta5_default_unbounded_final_summary.json`), the native result is nearly unchanged: 146,395 functions, 6,185,254 instructions, 145,403 exact, 23,161 missing in 11.3 minutes versus the current 146,412 / 6,272,208 / 145,427 / 23,127. This strongly suggests the large missing-function delta is a discovery-behavior gap rather than only unfinished work; the analyzer timing regression still requires per-analyzer comparison. The summary inspection command that parsed every GTA5 summary returned no output after taking about ten seconds; a focused selection of five summaries succeeded in 2.5 seconds. The final summary inspection command was intentionally narrowed to bounded fields after a first attempt printed an oversized error list.

## Parallelism Feasibility Review (2026-10-16 11:35 UTC)

- Responded to the user's progress question with the current partial-correctness counts and confirmed that the 50-minute run timed out. The current status is not an accurate full oracle match: the latest partial context has 23,127 missing oracle entries and no final reconciliation.
- Inspected the two measured hotspots. Create Address Tables performs ordered, mutation-sensitive candidate validation and may decode targets while scanning; parallelizing whole candidates would change what later candidates observe unless the serial commit path revalidates all context-dependent conditions. Non-Returning Functions - Discovered spends 916.2 seconds across 1,066 invocations and has a global post-call evidence phase that only reads stable functions, instructions, data, references, and indexes before it applies no-return/function/body mutations in a later serial phase.
- The no-return evidence walk is therefore the safer first threading experiment. Candidate calls can be partitioned for read-only evidence discovery, then merged in original reference order and applied serially to preserve deterministic witness replacement and context mutation order. Progress callbacks require explicit serialization because AnalysisContext documents them as analysis-thread callbacks; this constraint is part of the implementation design.
- The initial feasibility review preceded implementation; the opt-in parallel path is now present, while correctness and full-binary timing remain under validation.

## Opt-In No-Return Evidence Parallelism and GTA5 Experiment (2026-10-16 11:45 UTC)

- Added `AnalysisOptions::non_returning_evidence_workers` with a serial default of `1`, CLI JSON parsing and schema bounds of 1-64, and an analyzer span record for requested, hardware-capped, and effective worker counts. Values above one activate a worker pool only when at least 512 call references are available.
- Parallelized only the discovered no-return analyzer's read-only post-call walk. Each 256-reference chunk produces local counters and witness paths. The coordinator merges completed chunks in original reference order before any no-return flags, call-flow overrides, or caller bodies are mutated. This preserves which later witness wins for the same source/target pair. A condition-variable coordinator keeps progress callbacks on the manager thread; cancellation and exceptions stop workers before the shared context is mutated.
- Added a 600-call regression that runs equivalent contexts with one and two workers and compares no-return entries, all call-flow override tuples, and no-return bookmarks. Updated the analyzer README, Ghidra port evidence, CLI option table, JSON schema, and summary limits.
- Validation: the first `build.bat analyzer --test --gtest_filter=...` invocation built the changed no-return object/test executable but stopped after about 98 seconds because the linker reported that the Create Address Tables test executable was in use. A direct two-case run then exposed a fixture mistake: `define_instruction()` had already generated each call reference, so the test inserted duplicate relations and aborted population. Removed the duplicate insertion. A subsequent focused wrapper run took 8.9 seconds and passed all 31 analyzer CTest executable entries; after raising the synthetic case to 600 call sites and the actual parallel threshold to 512, the wrapper took 24.3 seconds and again passed all 31 entries. The exact two no-return cases passed directly in 0.9 seconds (0.334 seconds reported by GoogleTest).
- `build.bat analyzer_cli` succeeded in about 33.4 seconds. A default-profile integration fixture run using the parallel config completed in 4.33 seconds wall / 2.025 seconds analysis, then the serial config completed in 5.90 seconds wall / 4.060 seconds analysis. The two summaries match exactly for all 16 aggregate entity counts, every analyzer entity delta, and the full oracle object: 335 exact of 356, 15 missing, six body mismatches, six no-return mismatches, and 27 total oracle findings. That fixture has too few call sites to cross the 512-reference threshold, so the synthetic regression, not this CLI run, exercised worker threads.
- A first PowerShell generation of the GTA5 experiment config failed JSON parsing in under a second because a single-quoted replacement inserted literal backticks; regenerated it with an explicit newline and verified the parsed worker count is 8 and both unlimited work budgets retain their uint64 values. `git diff --check` completed in about 0.7 seconds with no whitespace errors; Git printed line-ending conversion notices for pre-existing modified Markdown snapshots. A first attempt to append this checkpoint used a stale report anchor and made no change; the update was retried against the actual tail.
- Started `GTA5.exe` with the `default` profile, the 99.7 MB Ghidra oracle, an 8-worker no-return evidence setting, and the 50-minute pass watchdog at 2026-10-16 11:45:53 UTC. At 11:47:03 (1.17 minutes), Disassemble Entry Points had processed 55,808/85,242 seeds, examined 5,568,401 flow addresses, and decoded 4,839,896 instructions. Oracle figures were still provisional (2 exact, 85,203 provisional, 84,280 missing/pending, 26 findings) and do not yet indicate final correctness.
- Current runtime limitation: the small fixture establishes serial/parallel output equivalence for the parallel implementation, but only the GTA5 pass will establish whether eight workers reduce its repeated 15-minute no-return phase and whether final oracle membership remains unchanged. Create Address Tables remains serial because its candidate acceptance is interleaved with context mutation and target disassembly.
- 2026-10-16 11:48-11:51 UTC: the pass reached Create Address Tables at 4.5 minutes wall. The live summary then showed 145,427 exact, 923 provisional, 23,127 missing/pending, and 54 oracle findings. The discovered no-return row had 17 callbacks and 7.69 seconds accumulated; Decompiler Switch Analysis had 55.76 seconds across five callbacks. These are interim values, not final measurements.
- Grafana telemetry for operation `op_0e8409cfa2ad1648ee7c4ba34cdf1050` / trace `92eed9e565418db459270987146b39de` confirmed four NFR spans with `evidence_scan_parallel=true` and `evidence_scan_effective_workers=8`; the three spans returned in the bounded search result took 434.3, 175.5, and 202.7 ms. The search result matched four worker spans in total. A broad `get_tempo_trace` request returned a trace too large for context (about 1.2 million tokens, truncated); the retry used TraceQL filters on operation ID, analyzer name, and worker attributes, keeping the returned spans bounded.
- Loki progress for the same operation reports 6,994 of 194,275 relocation candidates scanned and 2,319 tables accepted at 30.4 seconds into the first CATA callback, then 13,569 candidates / 6,163 tables / 104,231 validated targets at 60.9 seconds. The prior indexed-scan checkpoint at 33.8 seconds was 4,699 candidates / 1,329 tables / 21,541 validated targets. This is an early throughput improvement on the scan stage, not a total analyzer speedup claim; later callbacks and completion are still pending.
- One compact PowerShell status command failed under 1 second from an unterminated string and was immediately rerun with separate output fields. A Tempo metric query returned exemplars; an exact TraceQL trace search was used to retrieve only the no-return worker spans and their bounded attributes.
- 2026-10-16 11:53:40 UTC: at 7.78 minutes wall, the progress summary showed Create Address Tables at 142.19 seconds over 13 callbacks, Discovered No-Return at 23.17 seconds over 50 callbacks, Shared Return Calls at 19.47 seconds over 41 callbacks, and Decompiler Switch Analysis at 55.76 seconds over five callbacks. Oracle counts remained 145,427 exact, 923 provisional, 23,127 missing/pending, and 54 findings. These remain live totals; the process has not completed and downstream work may still change them.
- 2026-10-16 11:55:26 UTC: at 9.54 minutes, live analyzer totals were CATA 193.8 s / 29 callbacks, NFR 40.4 s / 91 callbacks, Shared Return 27.3 s / 81 callbacks, and Scalar Operand References 11.6 s / 29 callbacks. The context had 146,412 functions, 6,267,996 instructions, 2,972,055 references, and 13,431 address tables. Against the previous 50.04-minute partial summary, function and table counts and oracle counters match, but the current pass still has about 4,212 fewer instructions, 1,488 fewer references, and 376 fewer bookmarks. This confirms the current pipeline has not reached an equivalent completed context yet.
- 2026-10-16 11:56:11 UTC: at 10.29 minutes, the CLI reports CATA 218.72 s / 38 completed callbacks, NFR 45.43 s / 105 completed callbacks, and Shared Return 29.47 s / 91 completed callbacks; WindowsResourceReference is active. The context contains 146,412 functions, 6,268,077 instructions, 2,972,094 references, and 13,431 tables. The oracle snapshot remains 145,427 exact, 923 provisional, 23,127 missing/pending, and 54 findings. No final comparison is available yet.
- 2026-10-16 11:57:46 UTC: after 11.88 minutes, the run remained active and had completed the current CATA phase at 4.53 accumulated analyzer minutes / 58 callbacks; Reference and later analyzers were still being delivered. The context held 146,412 functions, 6,268,286 instructions, 2,972,150 references, and 13,431 address tables. Oracle counters were unchanged at 145,427 exact, 923 provisional, 23,127 missing/pending, and 54 findings. A bounded Tempo search returned five NFR spans for the operation, matching the earlier evidence that the configured eight-worker path was exercised.
- 2026-10-16 11:58:11 UTC: at 12.30 minutes, External Entry References was active at 0.19 accumulated analyzer minutes / 66 invocations; Stack, ASCII Strings, Condense Filler Bytes, and WindowsPE external-parameter propagation remained pending. The context had 146,412 functions, 6,268,303 instructions, 2,972,157 references, and 13,431 tables; the oracle counters still showed 23,127 expected functions missing or pending. The previous 50-minute partial pass had accumulated about 16.65 minutes in CATA and 15 minutes in discovered no-return, whereas this pass had accumulated 4.53 minutes in CATA and roughly 45 seconds in NFR so far. This is a promising runtime comparison, but neither identical final output nor completion under the limit has been established.
- A first bounded Tempo search used unsupported `startRfc3339`/`endRfc3339`/`limit` keys and returned a schema error in under a second; rerunning with the documented `start`/`end` keys succeeded. CATA source review confirms acceptance mutates address-table ownership, pointer data, labels, references, and disassembled target instructions inside the ordered candidate loop, so parallel candidate acceptance would change later eligibility. The current experiment therefore leaves that analyzer serialized and confines workers to NFR's immutable evidence phase.
- 2026-10-16 12:00:37 UTC: at 14.73 minutes, NFR was active again at 1.36 accumulated analyzer minutes / 212 invocations; Stack, ASCII Strings, Condense Filler Bytes, and WindowsPE external-parameter propagation remained pending. CLI counters still showed 146,412 functions and 23,127 missing/pending oracle functions. A bounded Tempo search matched seven NFR spans for this operation but returned only early spans; a current-window Loki scan examined 2,654 lines yet found no CATA progress log. These telemetry gaps do not indicate process inactivity because the CLI progress file continued updating.
- CATA concurrency feasibility check: `AnalysisContext::decode()` delegates to the context-owned mutable Sleigh `Decoder`; decoder instances for the same SLA path share one process-level translator protected by a mutex. Parallelizing table candidates against that runtime would therefore serialize decode calls, and parallel acceptance would also race on listing/table mutations. A useful CATA worker design would require isolated translator instances per worker plus deterministic sequential validation/commit; this is deferred until the current correctness run produces a final or timeout summary.
- Expanded `ParallelEvidenceScanMatchesSerialOutput` from 600 call sites / two requested workers to 2,048 call sites / eight requested workers, yielding eight 256-reference chunks. The edit is source-only while the GTA5 CLI process remains active; its focused rebuild/test has not yet run.
- 2026-10-16 12:02:23 UTC: at 16.49 minutes, Create Address Tables was active at 6.78 accumulated minutes / 110 invocations; NFR had completed 268 invocations at 1.71 minutes, Shared Return Calls 249 at 0.87 minutes, and Decompiler Switch Analysis 0.93 minutes. The context held 146,412 functions, 6,268,922 instructions, and 2,972,346 references; oracle counters remained 145,427 exact / 923 provisional / 23,127 missing / 54 findings. A 30-second wait on the existing CLI session produced no console output; the refreshed progress JSON confirmed active CATA callbacks. A Loki selector that incorrectly treated the operation ID as a stream label returned no logs in under a second; progress JSON remains the source of truth for this run.
- 2026-10-16 12:03:13 UTC: at 17.33 minutes, CATA had completed another cycle at 7.15 accumulated minutes / 118 invocations; NFR was active again at 1.87 minutes / 295 invocations, Shared Return Calls was 0.94 minutes, and DSA remained 0.93 minutes. The context had 146,412 functions, 6,269,078 instructions, 2,972,382 references, and 13,431 tables. Oracle counters were unchanged, so the worker experiment has not improved the missing-function delta. CATA is the dominant measured runtime and remains the next optimization feasibility target, but its mutable listing and decoder contracts currently make direct shared-context parallel acceptance unsafe.
- 2026-10-16 12:04:18 UTC: at 18.43 minutes, CATA was active again at 7.68 accumulated minutes / 131 invocations; NFR had completed 331 invocations at 2.08 minutes, Shared Return Calls 312 at 1.03 minutes, and DSA stayed at 0.93 minutes. Context totals were 146,412 functions, 6,269,294 instructions, and 2,972,430 references. The oracle remains at 145,427 exact and 23,127 missing/pending. The run is below its 50-minute watchdog, but CATA continues to receive new callbacks and the oracle delta is not improving.
- 2026-10-16 12:05:04 UTC: at 19.18 minutes, CATA had 8.02 accumulated minutes / 139 invocations; NFR had 2.22 minutes / 355 invocations; Shared Return Calls had 1.09 minutes / 336 invocations. Context totals were 146,412 functions, 6,269,424 instructions, and 2,972,462 references. Oracle counters remained unchanged. The CLI process had accumulated 1,499 CPU seconds against 1,151 wall seconds (about 1.30 CPU cores on average); this is whole-process evidence of concurrent work, not a measured NFR-only speedup.
- Live Function Start Search evidence: the current run completed its Pre Search with no candidates, then `Function Start Search` retained 5,303 candidates / 5,298 proposals and created 20 functions in about 0.01 analyzer minutes; After Code and After Data are disabled in this default profile. This is not enough to account for 23,127 missing/pending oracle entries, so the next correctness investigation must trace function roots beyond this pattern phase.
- Ghidra source inspection: `Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java` initializes patterns through `Patterns.findPatternFiles(program, ProgramDecisionTree)` and `BulkPatternSearcher`, then schedules `funcstart` creation through `AutoAnalysisManager.createFunction`; `possiblefuncstart` entries are delayed until disassembly settles. `FunctionStartPostAnalyzer.java` enables the after-code phase only when selected patterns declare code/data constraints, and `FunctionStartFuncAnalyzer.java` filters delayed candidates through its property map. Native x86 pattern XML files compared against the source tree have matching SHA-256 hashes for the inspected 64-bit Windows/GCC and shared 32-bit Windows corpora. This narrows, but does not prove, the remaining Function Start gap to native pattern selection/action scheduling or to function discovery elsewhere in Ghidra's analyzer set.
- One source lookup initially omitted the `Ghidra/` subdirectory from `GHIDRA_SOURCE_DIR` and failed in under a second; resolving the actual feature directory found the three Java sources above. A Windows `rg` invocation with a POSIX `*.json` glob and one non-existent analyzer directory also failed in under a second; corrected `rg --files`/PowerShell enumeration succeeded.
- 2026-10-16 12:08:30 UTC: at 22.62 minutes, CATA was active at 9.62 accumulated minutes / 180 invocations, while NFR had completed 478 invocations at 2.89 minutes. Function Start Search remains at 5,303 candidates and 20 created functions. Oracle totals remain unchanged at 145,427 exact / 923 provisional / 23,127 missing / 54 findings; no final comparison is available.
- 2026-10-16 12:08:56 UTC: at 23.04 minutes, CATA was active at 9.83 accumulated minutes / 185 invocations; NFR had completed 493 invocations at 2.97 minutes; Shared Return Calls had 474 invocations at 1.38 minutes. Context totals were 146,412 functions, 6,269,995 instructions, and 2,972,648 references; oracle totals were still unchanged. A Tempo search for `analyzer.create_address_tables` scoped to the current operation found no spans; current long-stage telemetry is therefore based on the CLI's live JSON, while Tempo's indexed NFR results remain early-only.
- 2026-10-16 12:09:51 UTC: at 23.97 minutes, CATA remained active at 10.28 accumulated minutes / 196 invocations. The process had accumulated 1,949 CPU seconds versus about 1,438 wall seconds (~1.36 CPU cores average), while Stack, ASCII Strings, Condense Filler Bytes, and PE external-parameter propagation were still pending. This is active work below the watchdog, not a completion estimate; CATA callbacks continue.
- 2026-10-16 12:10:57 UTC: at 25.06 minutes, CATA had 10.78 accumulated minutes / 206 invocations; NFR had 3.35 minutes / 556 invocations and Shared Return Calls 1.53 minutes / 537 invocations. Context totals were 146,412 functions and 6,270,241 instructions; oracle totals were unchanged. Over the preceding 1.09 wall minutes, CATA accumulated about 0.50 analyzer minutes; it remains the main measured work item.
- 2026-10-16 12:12:07 UTC: at 26.24 minutes, CATA was complete at 10.78 analyzer minutes / 206 invocations. The manager had moved to Constant Propagation (0.93 accumulated minutes / 221 invocations); Stack, ASCII Strings, Condense Filler Bytes, and PE external-parameter propagation remained pending. Oracle counters still showed 23,127 missing/pending functions and 54 findings.
- The Ghidra MCP instance is connected to the GTA-5-Android project but reports no open programs. Its project file-list tool was listed as callable by `check_tools`, but the lazy nested API was not exposed to the current runtime (`TypeError` in under a second); loading the `program` group confirmed it was already loaded. No Ghidra state was modified or new full Ghidra analysis started.
- 2026-10-16 12:13:18 UTC: CATA resumed after the prior cycle checkpoint; at 27.42 minutes it was active at 11.90 accumulated minutes / 231 invocations. The transition through Constant Propagation at the preceding snapshot was not final CATA completion. Oracle totals remain 145,427 exact / 923 provisional / 23,127 missing / 54 findings.
- PDB discovery hypothesis: `llvm-readobj --coff-debug-directory C:\Users\Fleynaro\Downloads\GTA5.exe` (about 0.95 s) found an RSDS CodeView record with GUID `{465CC19E-9D4C-47BA-9B4B-E099407F06FF}`, age 1, and original path `x:\gta5\titleupdate\dev_ng_Live\game_win64_steammaster.pdb`. No adjacent `GTA5.pdb` exists, and the active unbounded profile explicitly sets `pdb_universal=false` with an empty `pdb_path`. This could contribute functions if the Ghidra oracle run had access to that matching private PDB, but that has not been established; check local symbol caches and Ghidra's PDB analyzer resolution before changing the profile.

- 2026-10-16 12:18-12:19 UTC: the live GTA5 pass remained active at 32.9 minutes. It had 146,412 materialized functions, 6,271,162 instructions, and 2,973,067 references; live oracle counters were still 145,427 exact / 23,127 missing-or-pending / 8 body mismatches / 2 no-return mismatches / 54 findings. Analyzer totals were `Create Address Tables` 14.38 minutes / 289 invocations, `Non-Returning Functions - Discovered` 4.74 minutes / 793 invocations (running), and `Shared Return Calls` 2.09 minutes / 772 invocations. The active NFR checkpoint showed 88,189 of 375,291 post-call references checked, with 423,893 instructions examined; this is one progress phase, not the total NFR completion. The current NFR implementation requests eight read-only evidence workers and keeps state mutation serial.
- Grafana health check returned Loki and Tempo healthy. A narrow Loki storage-stat query for 12:14:30-12:18:00 UTC returned zero streams; Tempo search for the current operation found 1,619 spans with a 127.5-second trace duration and a not-yet-received root span, so current long-stage telemetry remains incomplete. Docker logs for the collector showed no recent warning/error lines. `docker compose -f observability/compose.yaml ps --format json` failed in 0.47 s because the worktree lacks the required `GRAFANA_ADMIN_PASSWORD` env setting; the non-mutating `docker ps` check still showed Grafana, Tempo, Loki, and the collector running. A first TraceQL filter using a pipe failed in under 0.1 s; the corrected attribute expression returned the trace summary without fetching the full trace.
- The console contained one `std::filesystem::rename` warning when replacing the live progress JSON (`Access is denied`). Frequent earlier PowerShell reads may have briefly held a handle without delete sharing; later reads now open with `FileShare.ReadWrite | FileShare.Delete`, and the progress file continued updating. Treat the cause as a plausible observer/writer collision, not confirmed. SDK internal warning summaries had reached 450,600 occurrences, but the app handler discards SDK messages; the counter alone does not identify the underlying warning. No collector warnings appeared in its recent Docker log window.
- CATA source review confirmed its scan commits address-table/data/bookmark/symbol changes and can disassemble targets while refreshing incoming-reference indexes inside the address-ordered candidate loop. Direct parallel mutation of a shared `AnalysisContext` could therefore change later candidate eligibility and result order. No CATA threading change was applied during the live run; a safe experiment would need immutable candidate evidence in parallel followed by deterministic serial revalidation and commit.

- 2026-10-16 12:21-12:26 UTC: Ghidra application-log evidence narrowed the private-PDB hypothesis. For the GTA5 RSDS identity (GUID `465cc19e-9d4c-47ba-9b4b-e099407f06ff`, age 1), `SymbolServerService` reported zero matches and `PdbUniversalAnalyzer` skipped processing in repeated GTA5 runs. This supports that the missing-function delta is not caused by a PDB that the corresponding Ghidra runs had applied; it does not prove every historical oracle export used the same program state. A command that tried to read the oracle through the worktree-relative `tests/` path failed in 1.22 s because the oracle exists in the main checkout; reading it by its actual configured path succeeded. A broad `rg` over the whole Ghidra profile produced excessive output because it included the application log and the bundled Python environment; subsequent searches were narrowed to the rotated/current application logs.
- 2026-10-16 12:26 UTC: the live run was at 40.66 minutes / `running`, with 4 analyzers still pending (`Stack`, `ASCII Strings`, `Condense Filler Bytes`, and Windows PE external-parameter propagation). Current oracle counters remained 145,427 exact / 23,127 missing-or-pending / 8 body mismatches / 2 no-return mismatches / 54 findings. Top accumulated analyzer time was CATA 18.25 minutes / 376 invocations, NFR 6.09 minutes / 1,007 invocations, and Shared Return Calls 2.63 minutes / 977 invocations.
- Current Loki CATA callback evidence shows recurring changed-range events with `candidate_start_count=0`, `scan_address_count=1`, 191,803 relocation cells in the image, and zero scanned cells / zero accepted tables. Source order showed the native analyzer built indexes from the whole 2.97-million-reference set and 6.27-million-instruction listing before checking those event ranges. Implemented a semantics-preserving early exit when no candidate start can occur, plus an opt-in `address_table_index_workers` setting (default 1, max 2) to build independent const reference/listing snapshots concurrently before serial candidate processing. The GTA stress profile requests two CATA snapshot workers and eight NFR evidence workers. Added a fixture test that compares full table records, all reference fields, and data records between serial and parallel CATA runs. This source/test change was made while the already-running CLI binary continued unchanged; its focused build/test is intentionally deferred until the high-memory run releases resources.
- Validation checkpoint: `git diff --check` over the edited shared options, CLI schema/config/summary, and CATA module returned success in under 0.4 s. The new CATA code and expanded tests have not yet been compiled. The earlier command querying Ghidra docs without a TraceQL topic failed under 0.1 s and was corrected; a first TraceQL filter form also failed under 0.1 s and was replaced by the accepted braces expression.
- 2026-10-16 12:29-12:31 UTC: the current 50-minute GTA5 pass reached 44.87 minutes and was running its 412th `Scalar Operand References` invocation after completing another `Create Address Tables` pass. The four pending analyzers were Stack, ASCII Strings, Condense Filler Bytes, and WindowsPE x86 external-parameter propagation. Oracle counters had not changed since the earlier 40-minute checkpoint: 145,427 exact / 169,485 expected, 23,127 missing-or-pending, 923 provisional, 8 body mismatches, 2 no-return mismatches, and 54 unexpected-entry findings. The CLI process used approximately 16.7 GiB private memory and 7.2 GiB working set. This remains a provisional in-flight result; no final function comparison is available. The current executable predates the latest CATA early-exit/index-worker source edits, so it cannot validate those changes.
- 2026-10-16 12:35:53-12:35:55 UTC: the 50-minute GTA5 default pass hit the configured 3,000,000 ms limit while `Create Address Tables` was active; four analyzers had never started (`Stack`, `ASCII Strings`, `Condense Filler Bytes`, and `WindowsPE x86 Propagate External Parameters`). The CLI then reached its 2-second cancellation/finalization grace limits, stopped the uncooperative callback, and exited with analysis failure (inner exit code 1) at 3,004,000 ms. `summary.json` correctly records `status=failed`, `timed_out=true`, and a timeout error but cannot produce analyzer totals or final oracle counters because the callback did not return. The last progress snapshot was 145,427 exact / 169,485 expected, 23,127 missing-or-pending, 54 unexpected-entry findings, 8 body mismatches, and 2 no-return mismatches. The console also reported a denied atomic replacement of the progress JSON and 450,700 OpenTelemetry SDK warnings; these are recorded for follow-up, but the timeout classification is explicit.
- 2026-10-16 12:36 UTC: the first focused command `.\\build.bat analyzer --test --gtest_filter=CreateAddressTablesIntegrationTest.ParallelSnapshotIndexBuildMatchesSerialOutput:CreateAddressTablesIntegrationTest.SkipsChangedRangeWithoutRelocationCandidate:AnalyzerPipelineTest.ParallelEvidenceScanMatchesSerialOutput` ran for approximately 34 seconds and failed compilation in `create_address_tables.cppm:891-892`: integer literal `0` was ambiguous among telemetry `bool`, `int64_t`, `double`, and string overloads. This is a source-code compile error, not a toolchain failure. Changed both zero metrics to explicit `static_cast<std::int64_t>(0)` and started an incremental retry; its build/test result is pending.
- 2026-10-16 12:36 UTC: focused verification completed after the CATA telemetry overload fix. `.\\build.bat analyzer --test --gtest_filter=CreateAddressTablesIntegrationTest.ParallelSnapshotIndexBuildMatchesSerialOutput:CreateAddressTablesIntegrationTest.SkipsChangedRangeWithoutRelocationCandidate:AnalyzerPipelineTest.ParallelEvidenceScanMatchesSerialOutput` took about 65 seconds including incremental target work; all 31 analyzer test executables returned successfully, and the CTest log confirms exactly the two selected CATA cases and one NFR parallel case ran, with other binaries reporting zero selected tests. The CATA compile fix was explicit `std::int64_t` typing for zero-valued telemetry counters.
- 2026-10-16 12:37-12:41 UTC: Grafana Loki stats for `{service_name="recode-analyzer-cli"}` over the timed-out pass showed 193,999 indexed entries / 167,055,360 bytes. Read-only Docker Collector logs identified the cause of the CLI's 450,700 SDK warning/error callbacks: `otlphttp/loki` retried batches rejected with HTTP 503 because the Loki OTLP receiver's 4,194,304-byte message limit was exceeded (example 4,257,105 bytes), followed by HTTP 429 because batches exceeded Loki's 4 MiB/s ingestion limit (example 123 lines / 4,233,521 bytes). Thus the internal SDK warnings reflect telemetry export pressure and data loss; they do not by themselves establish a cause for the CATA analysis time. The decompiler component's C-source snapshots/warnings were present in the early analyzer trace. The next pass sets process-local `RECODE_LOG_LEVELS=decompiler=ERROR`, retaining analyzer logs, spans, and CLI progress while limiting this high-volume component.
- 2026-10-16 12:40 UTC: a fresh run attempt exited in 0.16 s before analysis because `.\\build.bat analyzer --test` intentionally excludes the benchmark CLI target and left an older `analyzer_cli.exe` that rejected `options.address_table_index_workers`. This was corrected by using the documented dedicated `.\\build.bat analyzer_cli` target; it completed successfully in approximately 35 seconds and rebuilt the CLI config parser/runner.
- 2026-10-16 12:42 UTC: started a new GTA5 `default` pass against the same 169,485-function oracle using the rebuilt CLI, `address_table_index_workers=2`, `non_returning_evidence_workers=8`, unlimited instructions/events, 50-minute watchdog, unique progress/summary paths, no terminal dashboard, and process-local `RECODE_LOG_LEVELS=decompiler=ERROR`. At the 0.5-minute checkpoint it was in Entry Point disassembly at 293/85,242 seeds, 890,975 flow addresses, and 782,946 instructions. The final CATA/NFR timing and oracle result are pending.
- 2026-10-16 12:51 UTC: after the user interrupted the active turn, resumed inspection found no analyzer CLI process and the prior execution session was no longer available. The latest persisted progress file was frozen at 226,545 ms (12:45:52 UTC), while `summary.json` had not been created. This run is therefore classified as interrupted/incomplete, not as a completed oracle result. At that checkpoint, Entry Point Disassembly had accumulated 162.98 s, Shared Return Calls 32.32 s, Subroutine References 5.92 s, and the discovered non-returning scan was active at 4.76 s; oracle tracking showed 145,336 exact, 23,191 missing-or-pending, 947 provisional, 11 body candidates, 2 no-return mismatches, and 54 error findings. These oracle counters remain provisional because later analyzers and final reconciliation did not run. Restarting with a distinct progress/summary basename is required to obtain a complete pass.
- 2026-10-16 12:51 UTC: the first restart command failed in 0.5 s because a repository-relative oracle path was resolved from the isolated worktree, where the 100 MiB report is not present. This was an invocation/path issue; retried with the explicit read-only oracle path in the main checkout. The accepted run uses `build/analyzer_cli.exe`, the unbounded GTA5 `default` profile, 50-minute CLI watchdog, two CATA index workers, eight no-return evidence workers, and distinct `restart_20261016_1252` progress/summary files. It reached 24,064/85,242 entry-point seeds, 3,387,882 flow addresses, and 2,963,676 instructions at 85.2 s wall time, using 7.03 GiB private memory; it remained in entry-point disassembly. This early-stage checkpoint is not correctness evidence.
- 2026-10-16 12:56-12:57 UTC: Grafana Loki confirmed active OTLP export failures during this pass: `otlphttp/loki` rejected 4,224,574-byte batches against a 4,194,304-byte limit and dropped 520 log items after retries. The affected data is the decompiler's required user-visible WARN diagnostics, which the decompiler documentation says intentionally bypass component severity filtering; consequently `RECODE_LOG_LEVELS=decompiler=ERROR` does not suppress this mandatory path. A Tempo trace fetch for the CLI operation also returned an excessively large nested trace (the tool reported >1.29 million tokens before truncation), so future trace inspection must use filtered metric/search queries rather than fetching the full trace. This is evidence of telemetry volume and loss, but its exact contribution to analysis wall time remains unmeasured.
- 2026-10-16 12:59 UTC: the restarted run had passed `Create Address Tables` 12 times (107.42 s accumulated, 387,716 events) and was in `Shared Return Calls` at 406.5 s total. The in-progress oracle snapshot was 145,427 exact, 23,127 missing-or-pending, 923 provisional, 8 body mismatches, 2 no-return mismatches, and 54 unexpected-entry errors. By 512.8 s, CATA had completed 16 invocations at 107.8 s, Decompiler Switch Analysis had completed in 58.18 s, Constant Propagation in 40.7 s, and Shared Return Calls had accumulated 29.7 s over 49 calls. At 9.3 minutes, the discovered no-return analyzer was indexing 2,972,001/2,972,002 reference targets after 59 calls and 25.3 s accumulated. These timings are live per-analyzer accumulations, not final pass totals; all 54 findings remain unresolved pending end-of-pass reconciliation.
- 2026-10-16 13:14 UTC: at 21.67 minutes the active pass had advanced to `External Entry References`; analyzer totals included NFR 264.2 s/769 calls, CATA 138.5 s/281 calls, Shared Return Calls 124.4 s/748 calls, Constant Propagation 79.2 s/281 calls, and WindowsResourceReference 68.3 s/280 calls. Four analyzers remained pending: Stack, ASCII Strings, Condense Filler Bytes, and WindowsPE external-parameter propagation. The oracle snapshot still showed 145,427 exact, 23,127 missing-or-pending, 923 provisional, 8 body mismatches, 2 no-return mismatches, and 54 unexpected entries. The run has exceeded the later 20-minute optimization target but remains inside the 50-minute correctness watchdog; this is not a final result.
- 2026-10-16 13:19 UTC: at 26.38 minutes the current pass was still draining analyzer callbacks. CATA had reached 388 invocations / 150.7 s accumulated; NFR 1,043 / 354.3 s; Shared Return Calls 1,013 / 159.6 s. The corresponding previous incomplete run's old binary had accumulated approximately 23.2 minutes in CATA by 44.9 minutes, so the current CATA figure is promising but is not an apples-to-apples performance comparison. The same four late analyzers had not started, the oracle counters had not changed, and the CLI memory footprint was stable (16.74 GiB private, 3.53 GiB working set; 8.96 GiB system memory available). No final correctness or 20-minute claim is justified yet.
- 2026-10-16 13:24 UTC: at 32.1 minutes the manager entered `Aggressive Instruction Finder`, which reported a one-time continuation and 6,537,773 / 52,504,576 candidates materialized (68.3 s accumulated across 532 calls). Oracle counts were still 145,427 exact / 23,127 missing-or-pending / 923 provisional with the same 54 unexpected entries, 8 body, and 2 no-return mismatches. Because AIF has a remaining continuation and may add functions, these counts remain provisional. Stack, ASCII Strings, Condense Filler Bytes, and WindowsPE external-parameter propagation had not yet been invoked. Memory was stable at 16.74 GiB private / 3.57 GiB working set with 10.63 GiB available.
- 2026-10-16 13:28 UTC: at 36.1 minutes the pass remained in `running_analyzers`; AIF had completed 651 callbacks at 79.98 s accumulated and reported 6,495 instructions, 1,442 references, no function candidates/proposals, and no functions added. NFR had reached 501 s, Shared Return Calls 217.2 s, and CATA 180.7 s accumulated. The four priority-903/905 analyzers were still pending. The oracle counters remained unchanged, so full reconciliation is still required. CLI working set remained about 3.6 GiB with 10.69 GiB available; CPU time exceeded wall time, consistent with worker threads doing concurrent work.
- 2026-10-16 13:31 UTC: at 39.91 minutes a further exact function was recognized (145,428 exact / 23,126 missing-or-pending); the 54 unexpected entries, 8 body mismatches, and 2 no-return mismatches remained. NFR was active at 1,729 calls / 556.8 s, Shared Return Calls 242.0 s, and CATA 190.9 s. The same four late analyzers were pending, matching the previous run's state near its timeout. The current 50-minute pass is being allowed to reach its configured completion/watchdog boundary for a precise final status.
- 2026-10-16 13:42-13:44 UTC: the restarted process hit its 3,000,000 ms 50-minute watchdog and exited with code 1 after the emergency summary was written. `summary.json` reports total wrapper elapsed 3,042,182 ms, pass elapsed 3,001,126 ms, `timed_out=true`, and `analysis_completed=false`. The run accumulated 146,440 functions, 6,279,946 instructions, 2,981,022 references, 145,067 data items, 13,431 address tables, 4 embedded-media items, and 66,487 function-candidate proposals. Twenty-two analyzers completed; Stack, ASCII Strings, Condense Filler Bytes, and WindowsPE x86 Propagate External Parameters were skipped at timeout; eight were disabled. The final oracle snapshot is 145,438 exact / 169,485 expected, 23,116 missing-or-pending, 923 provisional, 71 unexpected-entry errors, 8 body mismatches, and 2 no-return mismatches. Missing evidence classifies 23,083 expected starts as executable, 7,893 as decoded, 922 as inside another native body, 9,810 with incoming data references, 1,519 with incoming jumps, 11,308 with any incoming reference, and only one with a recorded function-start candidate/proposal.
- 2026-10-16 13:44 UTC: the final per-analyzer summary totals 20.13 minutes of callback time against 50.02 minutes of pass wall time, leaving 29.89 minutes unattributed to analyzer bodies. The largest measured analyzers were NFR Discovered 469.15 s, Entry Point Disassembly 161.91 s, WindowsResourceReference 112.26 s, CATA 107.87 s, Shared Return Calls 72.71 s, Constant Propagation 70.23 s, and Decompiler Switch Analysis 60.19 s. This differs from live progress totals because progress rows include wall/manager intervals while summary rows subtract observer overhead and measure `analyze()`/`removed()` bodies. Source inspection found `AnalyzerManager` computes artifact snapshots around every callback; `artifact_counts()` traverses every function to sum stack variables, which is an O(function-count) operation before and after each of the ~1,000 CATA callbacks and many other callbacks. This is a concrete high-cost candidate, but its exact share of the 29.89-minute gap has not yet been isolated.
- 2026-10-16 13:44 UTC: comparison with original Ghidra Java found trigger-type mismatches that plausibly explain excess callbacks and the four deferred analyzers: Ghidra `AddressTableAnalyzer` is a `BYTE_ANALYZER`, while the native CATA descriptor also listens to `data_added` and `code_added`; Ghidra `StringsAnalyzer` and `CondenseFillerBytesAnalyzer` are also `BYTE_ANALYZER`s, while native ASCII Strings listens to `data_added` and omits external additions; Ghidra `FindNoReturnFunctionsAnalyzer` is an `INSTRUCTION_ANALYZER`, while native NFR Discovered also listens to external, reference, function, PDB-symbol, and flow changes. Ghidra's scheduler routes byte, instruction, function, and data tasks separately (`AutoAnalysisManager`, `AnalysisScheduler`, and `AnalyzerType`), so native broad triggers are a behavioral deviation. These are investigation findings, not yet implemented or validated fixes. The source references are under `GHIDRA/Features/Base/.../AddressTableAnalyzer.java`, `.../string/StringsAnalyzer.java`, `.../CondenseFillerBytesAnalyzer.java`, and `.../analysis/FindNoReturnFunctionsAnalyzer.java` in the configured Ghidra source tree.

## Operand Reference Follow-up and Restarted GTA5 Pass (2026-10-16 14:20 UTC)

### Execution Timeline

- 2026-10-16 14:07-14:10 UTC: resumed after user interruption with the prior GTA5 result classified correctly as incomplete: it hit the 50-minute watchdog with 23,116 oracle functions missing or pending, 71 unexpected entries, eight body mismatches, and two no-return mismatches. Reviewed native `Reference` metrics from that run: it added 420,535 references but no instructions or functions. Compared Ghidra `OperandReferenceAnalyzer.addedCore()`, `isUsedForCalculation()`, and `PseudoDisassembler.checkValidSubroutine()` to the native implementation.
- 2026-10-16 14:10-14:12 UTC: added a bounded pointer-to-code path in [`reference.cppm`](../services/analyzers/reference/src/reference.cppm). It retains address-valued data references from non-flow instructions, filters reads/writes and p-code calculation uses, checks incoming access references, validates candidate bodies with a 4,000-instruction pseudo-flow walk, then calls `AnalysisContext::disassemble_flow()` without creating a function. Added aggregate counters and bounded progress for candidate validation and target disassembly. Added positive and read-access negative tests in [`reference_tests.cppm`](../services/analyzers/reference/tests/reference_tests.cppm), and synchronized [`README.md`](../services/analyzers/reference/README.md) and [`GHIDRA_PORT.md`](../services/analyzers/reference/GHIDRA_PORT.md).
- 2026-10-16 14:12 UTC: the first focused build failed in 2.6 seconds at `reference.cppm:299`: a conditional expression combined `std::expected<pe::Va, AddressError>` with `std::nullopt`. Replaced the ternary with explicit expected-value checking. The incremental retry completed in about 26.2 seconds; the filtered analyzer CTest command reported all 31 executable entries passing, while the exact two requested GoogleTest cases were also run directly and passed in 116 ms.
- 2026-10-16 14:13 UTC: the default analyzer CLI fixture run against the integration oracle completed in 3.81 seconds wall / 1.283 seconds analysis. It reported 341 native functions, 335/356 exact oracle functions, 15 missing, six body mismatches, six no-return mismatches, and 27 total errors. The new Reference path added one instruction in this run but did not change the function/oracle counts.
- 2026-10-16 14:15-14:16 UTC: started a GTA5 probe with that first native pseudo-flow implementation. After comparing the Java call site, found that an instruction-origin reference passes `allowExistingInstructions=false`; the first version did not reject existing instructions intersecting the candidate body and did not enforce the one-instruction rule or all incoming body references. Cancelled the probe before it reached the Reference stage, after roughly 90 seconds. It produced no summary and is classified as an intentionally interrupted experiment, not as a GTA5 result.
- 2026-10-16 14:16-14:18 UTC: aligned the native proof with the Java `allowExistingInstructions=false` path: it now rejects overlapping existing instructions, code-body interior references, references into internal instruction starts other than the candidate entry, and a one-instruction body without a known function destination. Corrected COPY propagation to retain the previous tracked varnode when the p-code output is absent. Added progress callbacks during actual target flow disassembly.
- 2026-10-16 14:18 UTC: the default integration-oracle run with the corrected proof completed in 3.90 seconds wall / 1.285 seconds analysis. Its results remained 341 functions, 335/356 exact, 15 missing, six body mismatches, six no-return mismatches, and 27 errors; Reference added zero instructions in this corrected run. This fixture still does not reproduce the large GTA5 mismatch.
- 2026-10-16 14:18-14:19 UTC: the focused analyzer wrapper took about 30.5 seconds including its first 30-second command window and a 0.5-second completion fetch; all 31 filtered CTest entries passed. The exact full `analyzer_reference_tests.exe` binary ran seven tests successfully in 132 ms. `build.bat analyzer_cli` succeeded in 8.8 seconds.
- 2026-10-16 14:19-14:20 UTC: restarted `GTA5.exe` with the corrected Reference proof, unbounded instruction/event budgets, the full GTA5 oracle, the 50-minute watchdog, JSON progress/summary paths, and no terminal dashboard. At the 70-second checkpoint it remained in Entry Point disassembly with 5,166,829 instructions and 85,231 provider-seeded functions; the oracle snapshot was still early-stage (two exact entries, 84,280 missing or pending). This is not yet evidence about the new Reference path.

### Implementation Details

- The native analyzer now separately recognizes address-valued operands and ordinary memory accesses. It uses the address reference's access classification and the source instruction's flow kind so direct calls/jumps and explicit memory reads are not treated as code pointers.
- The proof is intentionally bounded and read-only. Before mutation it checks the candidate's first eight bytes, decodes the pseudo-flow graph, respects the current executable-memory policy, verifies instruction extents and branch destinations, rejects existing code/data overlap and incoming interior references, and follows calls through their fall-through rather than their callee. Only after a candidate passes does `disassemble_flow()` add code and scheduler events; the Reference analyzer does not create a function.
- The proof remains a native approximation of Ghidra's PseudoDisassembler: Native currently has one resolved flow destination per instruction, no delay-slot support, and synchronous flow disassembly. These known differences are recorded in the module port evidence.

### Problems and Resolutions

- Initial build compile error: incompatible conditional types when returning the RVA conversion result. Fixed by explicitly returning the converted address only when the expected value and memory-map lookup both succeed.
- Initial proof semantics were too permissive. Source inspection showed the Java call uses `allowExistingInstructions=false` for instruction-origin references. Cancelled the GTA5 experiment before the Reference stage, tightened the proof, added progress forwarding, rebuilt, and reran focused tests.
- The integration fixture did not demonstrate the GTA5 function-discovery gap. The corrected Reference pass added no instructions and oracle counts did not move; proceed to the full binary to determine whether the large target contains eligible unspecified-access references.
- Grafana's Loki statistics query for the selected short pre-run window returned zero indexed streams. No causal telemetry claim is drawn from that empty interval; inspect the completed current run with a narrow query after its telemetry flushes.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Initial compile attempt | `build.bat analyzer --test --gtest_filter=...` | Failed in 2.6 s due to the `std::expected`/`std::nullopt` type error; fixed as described above. |
| Focused analyzer wrapper | `build.bat analyzer --test --gtest_filter=ReferenceAnalyzerTest.DisassemblesValidatedAddressTargetsWithoutCreatingFunctions:ReferenceAnalyzerTest.DoesNotDisassembleReadAccessTargetsAsCode` | Passed on the corrected implementation in about 30.5 s including build and wrapper completion; CTest's 31 executables were filtered, so this was not the complete analyzer test suite. |
| Full Reference test binary | `build/services/analyzers/reference/analyzer_reference_tests.exe` | Seven tests passed in 132 ms after the corrected proof and again in 132 ms after progress-callback changes. |
| Analyzer CLI build | `build.bat analyzer_cli` | Succeeded in 8.8 s after the final Reference instrumentation change. |
| Integration oracle run | `build/analyzer_cli.exe --exe services/analyzers/tests/data/test_analyzers_integration.exe --config default --oracle ..\..\..\re\tests\ghidra_analysis_oracle\data\report\analyzers_integration\functions.json --allowed-errors 1000 --no-dashboard` | Completed twice: 3.81 s and 3.90 s wall. Corrected run: 341 functions, 335/356 exact, 15 missing, six body mismatches, six no-return mismatches, 27 total errors; no Reference instruction delta. |
| Whitespace check | `git diff --check` | Passed in under one second; Git also printed line-ending conversion notices for other pre-existing modified Markdown snapshots. |
| GTA5 full pass | Corrected-profile run started 2026-10-16 14:19 UTC | In progress at the last checkpoint; no final oracle result yet. |
| Requested full backend suite and `FunctionReportGenerationWritesAllOracleStyleFiles` | Not run | Deferred until analyzer correctness is reached, per the task milestone order. |

### Performance and Process Reflection

- This continuation has taken about 13 minutes of wall time (14:07-14:20 UTC). Estimated effort: roughly five minutes inspecting Java/native behavior, three and a half minutes editing code/tests/docs, about 1 minute 40 seconds in builds (including the failed compile), about 45 seconds in focused tests and integration CLI checks, and about 2 minutes 40 seconds waiting on the two early GTA5 checkpoints and the cancelled probe. These are rounded estimates from command/tool timestamps, not profiler measurements.
- The focused work stayed within the Reference module and avoided the full backend suite because the primary oracle correctness gate remains open. The long GTA5 pass is now running asynchronously only because the CLI itself is the required 50-minute watchdog/progress experiment; progress JSON is the source for checkpoints.
- No parallel agents or worktree conflicts occurred. Reusing the configured build avoided a clean rebuild, although the Ninja dyndep graph caused each analyzer wrapper to regenerate many dependency files. Similar work could be faster with the exact Ghidra call-site options established before the first full-size experiment and with a narrowly targeted CMake build target for one analyzer test executable.

### Interim Outcome

- The Reference analyzer now has a focused, Ghidra-derived pointer-to-code disassembly path, instrumentation, and regression coverage. Its integration-fixture run is neutral for oracle counts. GTA5 correctness remains unresolved; the 14:19 run must finish or hit the 50-minute watchdog before its result is known.
- No correctness milestone, full backend test run, commit, or 20-minute optimization result has been achieved yet. Continue investigating the dominant GTA5 missing-function sources and update this report with the completed run before finalizing the task.

## Corrected GTA5 Pass Checkpoint (2026-10-16 14:29 UTC)

### Execution Timeline

- 2026-10-16 14:20-14:29 UTC: continued the corrected GTA5 default pass with the 50-minute watchdog and oracle verification. It reached repeated analyzer scheduling within 10 minutes; the Reference analyzer added 18,748 instructions and 403,956 references, while the live oracle count moved from 145,423 exact functions / 23,127 missing-or-pending to 145,450 exact / 23,103 missing-or-pending. This is a small improvement, not a correctness milestone.
- 2026-10-16 14:24 UTC: inspected the Ghidra BytePatterns sources and bundled x86-64 Windows pattern corpus. The After Code/Data analyzers inherit default enablement in Java but their `canAnalyze()` gates require code/data predecessor constraints; the x86-64 Windows corpus has no such `after` actions, so enabling those native toggles blindly would not explain this target's missing starts and could add needless rescans.
- 2026-10-16 14:27 UTC: used Grafana Tempo against the current CLI operation trace. The Entry Point stage took 86.18 s and added 6,185,189 instructions while repairing 85,231 seeded function bodies. Shared Return Calls expanded the function population from 85,232 to 126,059 in its first major pass, then to 136,466 in a later pass; Subroutine References created 9,791 functions from 2,153,528 inspected references. These timings and counts show that the main discovery stages execute, but do not account for the remaining oracle gap.
- 2026-10-16 14:29 UTC: the run was still active at about 10.1–10.6 minutes, with Constant Propagation and then other scheduled analyzers processing changes. The oracle reported 145,450 exact, 23,103 missing-or-pending, 923–924 provisional, eight body mismatches, and two no-return mismatches out of 169,485 expected functions. A 14:29:42 checkpoint showed 60 current errors. These are live counters and can move during scheduler follow-ups; the counts remain materially short of the requested result.

### Implementation Details

- No additional source changes were made during this checkpoint. The only source change under measurement remains the bounded, Java-derived Reference pointer-to-code path described above. The current run's event history also shows repeated Aggressive Instruction Finder continuations, which materialize small code ranges and trigger incremental analyzer follow-ups.
- Inspected the Ghidra analyzer-set oracle export metadata: the function export describes an already analyzed open Ghidra program and reports a 43-minute initial all-functions analysis separately from the later report-only export. The `.json` file alone does not preserve which analyzer options were enabled during that original analysis, so no analyzer-selection claim is inferred from the report-only export.

### Problems and Resolutions

- The Reference change adds substantial code/reference material but changes oracle exactness by only a few dozen functions. Treat it as a legitimate compatibility fix with a small measured benefit, not as the cause of the approximately 23,000 missing entries.
- A full Tempo trace retrieval returned a large payload containing many decompiler diagnostic spans. Repeated investigation now extracts only analyzer spans and bounded attributes; no large trace body is retained in the task report.
- The long pass has not reached finalization. Oracle counts shown here are live intermediate values and may still change as deferred analyzer continuations run.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Current GTA5 progress | JSON progress artifact `build/analyzer_cli_results/gta5_reference_java_semantics_20261016_progress.json` | Still running at 10.6 min; no failure or watchdog cancellation at the latest 14:29:42 checkpoint. |
| Live analyzer spans | Grafana Tempo search filtered by the current `recode.operation_id`, then bounded extraction of analyzer spans | Confirmed 86.18 s Entry Point analysis, 6,185,189 added instructions, 85,231 repaired bodies, Shared Return function counts 85,232→126,059→136,466, and 9,791 functions created by Subroutine References. |
| Ghidra function-start behavior | Read `FunctionStartAnalyzer.java`, `FunctionStartPostAnalyzer.java`, `FunctionStartDataPostAnalyzer.java`, and the bundled `x86-64win_patterns.xml` / `patternconstraints.xml` | After Code/Data are gated by corpus constraints; the selected x86-64 Windows patterns contain no such `after` constraints. No profile toggle was changed from this inspection. |
| Integration oracle | Existing small fixture run recorded above | Its 335/356 exact result remains unchanged and still does not reproduce the GTA5-scale delta. |

### Performance and Process Reflection

- Since the 14:20 UTC report checkpoint, wall-clock time is approximately nine minutes. Most active time has been waiting for the required GTA5 run; about four minutes were spent inspecting Ghidra pattern enablement, current analyzer source, progress JSON, and Tempo evidence. No builds or tests were rerun during this interval.
- The corrected full pass is asynchronous only to preserve the CLI's own 50-minute watchdog while allowing read-only source and telemetry inspection. The relevant status is read from the JSON progress file rather than frequent process polling.
- No agents, parallel worktrees, or rebuild conflicts were involved. The source investigation prevented an unjustified profile change: the x86-64 corpus does not activate the delayed phases under review.

### Interim Outcome

- The Reference compatibility path is validated and slightly increases oracle exactness, but the full GTA5 discrepancy remains about 23,000 functions. The current full pass must finish or hit the 50-minute watchdog before its final result is recorded.
- The requested backend test suite, the named end-to-end test, commit, and 20-minute optimization work remain deferred until correctness is achieved.

## Fifteen-Minute Pass and Function-Start Review (2026-10-16 14:34 UTC)

### Execution Timeline

- 2026-10-16 14:33 UTC: verified the current input executable's SHA-256 against `functions.json` metadata; both are `9bd5e3e471900734d605aefbb0de3a931b021c16b1ea0a2dff7cdc44d6ed2f63`. The path difference in the historical export therefore does not indicate a different binary.
- 2026-10-16 14:33-14:34 UTC: compared Ghidra's `FunctionStartAnalyzer` prerequisite and action flow to the native implementation. The x86-64 Windows patterns contain 5,303 native candidate marks, and the current native run materialized 20 functions from them. Ghidra's source also skips a pattern mark already inside a function body and applies its separate `validcode=function` breadcrumb; no immediate discrepancy in this gate was confirmed.
- 2026-10-16 14:34 UTC: the active run reached 15.4 minutes and was still processing scheduler follow-ups; the most recent active phase was `Non-Returning Functions - Discovered`, checking post-call evidence. Live oracle counts were 145,451 exact, 23,102 missing-or-pending, 924 provisional, eight body mismatches, and two no-return mismatches.
- 2026-10-16 14:34 UTC: reviewed cumulative analyzer progress. AIF had run 238 times for 31.1 seconds total and added 3,045 instructions so far; its residual executable scan had reached about 8.18 million of 52.50 million byte addresses. Reference had run 252 times for 58.7 seconds total and added 20,047 instructions and 428,364 references, with zero functions. The existing change continues to improve code/reference coverage only slightly affecting oracle function exactness.

### Implementation Details

- No source changes were made at this checkpoint. AIF's repeated invocations are expected residual-set continuations, not evidence of a stuck analyzer; the progress JSON advances through scheduled code/reference follow-ups. The earlier Tempo trace still identifies Entry Point Disassembly as the largest single initial pass at 86.18 seconds and confirms that it repaired 85,231 seeded bodies.
- The current progress file contains bounded function-event history, not the full analysis result. It does not provide enough addresses to classify the remaining 23,102 misses by pattern or byte shape, and the full report intentionally does not persist every analyzer result.

### Problems and Resolutions

- The oracle mismatch is not caused by a different GTA5 build: binary identity now matches the oracle hash exactly.
- The native Function Start Search recognizes thousands of marks but creates only 20 functions. Its current behavior is largely consistent with Ghidra's body ownership and pattern preconditions, so those 5,303 marks alone do not establish that thousands of oracle functions should be created. A reason-by-reason rejection breakdown is not currently exposed; collect that if final missing-evidence still points to this analyzer.
- Exactness has remained nearly flat since Reference began adding code. The approximately 23,100 missing starts remain unexplained and prevent any correctness claim.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Binary identity | `Get-FileHash <GTA5.exe> -Algorithm SHA256` compared with the `input.sha256` field in the GTA5 oracle JSON | Exact match: `9bd5e3e471900734d605aefbb0de3a931b021c16b1ea0a2dff7cdc44d6ed2f63`. |
| Live full pass | `build/analyzer_cli.exe` using the 50-minute GTA5 default config and oracle | Still running at 15.4 min; 145,451 exact / 169,485 expected; 23,102 missing-or-pending. |
| Function Start comparison | Ghidra `FunctionStartAnalyzer.java`, post-phase classes, x86-64 Windows corpus, and live analyzer counters | 5,303 candidate marks; 20 materialized functions; no specific Java/native precondition mismatch established yet. |
| Analyzer run counters | Current progress JSON | Reference: 252 invocations / 58.7 s / +20,047 instructions / +428,364 refs / +0 funcs. AIF: 238 invocations / 31.1 s / +3,045 instructions / +0 funcs. These are cumulative stage timings, distinct from wall-clock time. |

### Performance and Process Reflection

- Since the preceding report checkpoint at 14:29 UTC, about five minutes of wall time elapsed. Most time was spent observing the required GTA5 run and comparing Function Start semantics; there were no builds or tests in this interval.
- The analyzer CLI process currently occupies approximately 15.6 GiB of resident memory on a 32 GiB system, with around 2.3 GiB available at the 14:34 checkpoint. To avoid competing with the full pass, large JSON materialization and additional long runs were intentionally skipped.
- No parallel agents or worktree conflicts occurred. A more useful next diagnostic would retain a small deterministic sample of missing oracle starts plus their incoming-reference/body/candidate classifications in the final test summary, instead of scanning or persisting the complete native function map.

### Interim Outcome

- The SHA check removes an input-version ambiguity. The Ghidra-derived Reference path is still neutral-to-small on function exactness, while the 50-minute analysis continues under the watchdog.
- Correctness remains unresolved. Do not run the full backend suite or commit until the GTA5 default pass demonstrates a sufficiently small oracle delta and the named end-to-end test is validated.

## Corrected Pass Checkpoint (2026-10-16 14:37 UTC)

### Execution Timeline

- 2026-10-16 14:35-14:37 UTC: continued the corrected GTA5 default analysis under its 50-minute watchdog. At 18.1 minutes, the oracle reported 145,460 exact functions of 169,485 expected, 23,093 missing-or-pending functions, 924 provisional functions, eight body mismatches, and two no-return mismatches. This is a gain of nine exact functions since the 14:35:50 checkpoint and remains far from correctness.
- 2026-10-16 14:36 UTC: inspected the bounded progress/event history around 12 unexpected function-entry errors. Their timestamps overlap a Shared Return callback, but the progress artifact does not attribute a function event to its originating analyzer; no source attribution is claimed.
- 2026-10-16 14:37 UTC: verified that the same GTA5 CLI process (PID 42464) is still running. The active stage is `Non-Returning Functions - Discovered`, applying post-call evidence and repairing callers.

### Implementation Details

- No source changes were made in this checkpoint. The current run measures the bounded Ghidra-derived Reference pointer-to-code path already documented above; its cumulative totals now show 20,228 instructions and 428,422 references added, with zero functions created.
- At 18.1 minutes, NFR had 648 invocations (177.5 aggregate callback seconds, one function delta), Shared Return Calls 631 invocations (92.8 aggregate callback seconds, 51,291 function delta), and Create Address Tables 305 invocations (154.8 aggregate callback seconds). These are accumulated callback durations, not exclusive process wall time.
- The machine reported about 16.7 GiB of resident memory for the CLI at this checkpoint. Large duplicate JSON loads and another GTA5 analysis were avoided while this run remains active.

### Problems and Resolutions

- Oracle exactness remains nearly flat: nine exact functions were gained over approximately two minutes while the unresolved set remains above 23,000. Reference contributes code and references but still no direct function starts. The added path is therefore not a material fix for the dominant function-start gap.
- The CLI's bounded function-event history records unexpected starts but omits the originating analyzer identifier. Timeline overlap alone is insufficient to blame Shared Return Calls or another analyzer. A deterministic missing-start evidence sample and event-to-analyzer attribution would make the next diagnosis more direct; these diagnostics are deferred until the large run releases memory and finalizes.
- The current run is not yet at the 50-minute watchdog and continues processing scheduled incremental work. The observed counters remain intermediate.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Current GTA5 progress | `build/analyzer_cli_results/gta5_reference_java_semantics_20261016_progress.json` | Running at 18.1 min; 145,460 exact / 169,485 expected; 23,093 missing-or-pending. |
| Process liveness and memory | `Get-Process analyzer_cli` | PID 42464 remains active; resident set about 16.7 GiB. |
| Event attribution review | Progress-history entries and bounded function-event history from 14:35:54-14:35:56 UTC | 12 unexpected-start events appeared during a Shared Return callback, but no explicit analyzer-origin field exists. Root attribution remains unverified. |
| Reference analyzer tests and CLI build | Results recorded in the preceding checkpoint | Seven focused Reference tests passed; `build.bat analyzer_cli` succeeded. No tests or build were rerun during this checkpoint. |

### Performance and Process Reflection

- This checkpoint added about three minutes of wall time since the 14:34 report update. Nearly all time was spent allowing the required large run to advance; approximately one minute was spent reading compact progress and source state. No tests or builds were run.
- The running CLI remains the only large memory workload. Source inspection was read-only, and no competing analyzer run or oracle materialization was started.
- No agents, worktree conflicts, retries, or failed commands occurred in this interval. The remaining analysis will be more efficient if event records include the active analyzer when the function delta is produced and if oracle reporting exposes a bounded sample of unresolved entries.

### Interim Outcome

- The Reference change remains validated but only marginally changes GTA5 function exactness. The run remains active and correctness remains unresolved; the full backend suite, named end-to-end test, commit, and speed optimization are still deferred.

## Flat Accuracy and Telemetry Checkpoint (2026-10-16 14:41 UTC)

### Execution Timeline

- 2026-10-16 14:38-14:41 UTC: the corrected GTA5 pass continued without changing the live oracle counts. At 22.0 minutes elapsed, it still reports 145,460 exact of 169,485 expected, 23,093 missing-or-pending, 924 provisional functions, eight body mismatches, two no-return mismatches, and 77 unexpected-entry errors.
- 2026-10-16 14:39 UTC: polled the existing CLI session and observed its aggregated OpenTelemetry SDK diagnostic counter reach approximately 393,400 warnings/errors. The process-level handler intentionally discards SDK messages and prints only each hundredth count.
- 2026-10-16 14:40 UTC: checked the local Collector container logs for the current 14:19-14:41 run window and found no matching entries (the container produced no recent log lines). Loki storage statistics also returned zero entries for the selected `recode-analyzer-cli` stream during an earlier slice of this run. Therefore the SDK warning cause for this run is not yet verified from collector logs or Grafana.

### Implementation Details

- No source changes were made. The existing Reference change and 50-minute watchdog remain in effect.
- Prior diagnostics recorded in this report established that a different GTA5 pass suffered HTTP 503 oversized OTLP batches and HTTP 429 ingestion throttling. The current SDK warning counter is a similar symptom, but the absent current Collector records mean that prior root cause must not be assumed for this run.
- The active phase at 14:41 UTC is `Non-Returning Functions - Discovered`, indexing about 3.1 million accumulated reference targets. The exact and missing counts have not advanced since 14:38 UTC.

### Problems and Resolutions

- Accuracy is flat across the latest approximately two-minute interval. This suggests scheduler activity is not currently creating enough oracle-matching functions to close the gap, but the progress snapshot alone does not identify which missing addresses are actionable.
- OpenTelemetry diagnostics are extremely noisy and the SDK message content is discarded by design. Earlier Collector evidence links similar counts to export pressure, but no equivalent current-run Collector error was found. Telemetry loss is therefore a separate unresolved observability issue, not a confirmed cause of analyzer correctness or runtime.
- The active analysis remains within its 50-minute watchdog. It is allowed to finish so the final oracle result and cumulative stage measurements remain available.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Current GTA5 oracle progress | Progress JSON `build/analyzer_cli_results/gta5_reference_java_semantics_20261016_progress.json` | Running at 22.0 min; 145,460 exact / 169,485 expected; 23,093 missing-or-pending. |
| SDK diagnostic count | Existing CLI session 26209 output | Approximately 393,400 cumulative OpenTelemetry SDK warning/error callbacks; messages are intentionally suppressed by `SdkInternalLogHandler`. |
| Current Collector logs | `docker logs --since 20m --timestamps recode-observability-otel-collector-1` with error-pattern filtering | No matching entries; a subsequent unfiltered tail was also empty. This does not confirm successful export. |
| Current-run Loki data | `query_loki_stats` on `{service_name="recode-analyzer-cli"}` over 2026-10-16 14:30-14:37 UTC | Zero indexed entries for that interval. |

### Performance and Process Reflection

- Approximately four minutes of wall time elapsed since the preceding report checkpoint at 14:37 UTC. The active CLI was allowed to run while compact progress, process output, and Collector state were inspected. No build or test was run.
- Reading the CLI session emitted a large buffered diagnostic transcript; only the aggregated counter was retained. No additional large trace or binary artifact was loaded.
- No retries, failed commands, agent conflicts, or worktree conflicts occurred in this interval. The next useful telemetry fix should retain a bounded SDK error category/message fingerprint so actual export failures can be distinguished without logging provider payloads.

### Interim Outcome

- No correctness milestone has been reached, and exactness has not improved since 19.8 minutes. The run continues under the watchdog; the requested full test suite and commit remain deferred.

## AIF Residual-Scan Throughput Checkpoint (2026-10-16 14:47 UTC)

### Execution Timeline

- 2026-10-16 14:44-14:47 UTC: continued the same corrected GTA5 default pass. At 28.1 minutes, live oracle exactness remained 145,460 / 169,485 with 23,093 missing-or-pending; there was no count movement since 19.8 minutes.
- 2026-10-16 14:46 UTC: inspected AIF's native cursor and its Ghidra source contract. Both intentionally yield after one materialized candidate so other analysis can run. The native implementation resumes only when one of the remembered disassembled code addresses appears in a later code-added event.
- 2026-10-16 14:47 UTC: the progress ledger showed AIF at 532 invocations and 62 aggregate callback seconds, with 9,767 instructions and 2,746 references added but no functions. Its cumulative scan had reached 10,670,398 / 52,504,576 executable byte addresses (about 20.3%). From the 14:35 checkpoint, this cursor advanced about 67,000 addresses in twelve minutes while the oracle exact count stayed flat.
- 2026-10-16 14:47 UTC: Tempo search returned no trace for the current operation after 14:40, consistent with the trace being incomplete after its early initial batch; current-run Loki stats for the sampled CLI stream also remained empty. This confirms missing observability after the early run window, not the specific current exporter error.

### Implementation Details

- No source changes were made. Ghidra's original `AggressiveInstructionFinderAnalyzer.addedCore()` explicitly breaks after one candidate, subtracts the emitted code from its input address set, and schedules itself once over the residual set. The native cursor/yield design was chosen to preserve that ordering contract.
- The observed full-pass challenge is now quantified: AIF covers only about one fifth of the 52.5-million-address executable scan set after 28.1 minutes. Its per-invocation callback wall is small, while scheduler work between AIF resumptions dominates end-to-end elapsed time. Its current output has added instructions/references but no functions, so it has not closed the oracle function gap yet.
- Tempo/Loki visibility is insufficient to diagnose later analyzer callbacks in this run. The CLI's local progress JSON is the reliable live source while telemetry export is unresolved.

### Problems and Resolutions

- AIF's one-candidate yield is faithful to the studied Java control flow but makes the native run dependent on many scheduled resumes. The current observed cursor rate makes a full residual scan within the 50-minute limit unlikely. This is a measured throughput concern, not evidence that changing the yield policy would preserve final results.
- AIF's output has not converted into new functions at the current checkpoint. It may still expose later code regions, but the 23,093-entry gap cannot be attributed to AIF without final missing-entry evidence.
- No code or profile change is made during this pass. A future acceleration must preserve the one-candidate semantic boundary or prove through oracle and scheduler tests that batching does not change the final analysis.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Current GTA5 oracle counters | Progress JSON `build/analyzer_cli_results/gta5_reference_java_semantics_20261016_progress.json` | Running at 28.1 min; 145,460 exact; 23,093 missing-or-pending; 8 body and 2 no-return mismatches. |
| AIF scan and effects | Same progress JSON, AIF analyzer row and latest AIF work snapshot | 10,670,398 / 52,504,576 addresses, 532 invocations, 62 aggregate seconds, +9,767 instructions, +2,746 refs, +0 functions. |
| Ghidra AIF behavior | `AggressiveInstructionFinderAnalyzer.java` `addedCore()` and `AutoAnalysisManager.scheduleOneTimeAnalysis()` call site | Java yields after a candidate and queues the remaining set; current native yield rationale is consistent with that source. |
| Grafana trace search | Tempo TraceQL for the current operation, 2026-10-16 14:40-14:44 UTC | No traces found in that interval; later analyzer telemetry is unavailable from Tempo. |

### Performance and Process Reflection

- Approximately six minutes of wall time elapsed since the 14:41 checkpoint. Most was spent waiting for the GTA5 run; about two minutes went to AIF/Ghidra source review and compact progress/telemetry checks. No build or test ran.
- The process remains the sole large analysis workload. Its progress JSON was parsed for bounded fields; no 100 MB oracle re-load or second executable analysis was started.
- No retries, failed commands, agent conflicts, or worktree conflicts occurred. The key workflow improvement is to expose a bounded missing-address sample and analyzer provenance on function mutation events; this would turn a flat aggregate into a directly testable address-level hypothesis after this pass.

### Interim Outcome

- The pass remains far from the oracle and exactness has been flat for several minutes. AIF's very large residual scan set is only 20.3% covered at 28.1 minutes. The pass continues under its 50-minute watchdog so its actual final state can be recorded; backend-wide tests and commit remain deferred.

## Bounded Oracle Diagnostics Added (2026-10-16 14:54 UTC)

### Execution Timeline

- 2026-10-16 14:49-14:54 UTC: left the 50-minute GTA5 pass running and continued read-only AIF/scheduler review. At 34.7 minutes, oracle exactness remained 145,460 / 169,485 with 23,093 missing-or-pending and 77 confirmed unexpected entries; AIF had 669 invocations and scanned 10,691,724 / 52,504,576 executable addresses.
- 2026-10-16 14:51-14:53 UTC: added bounded CLI diagnostics for the next run: unexpected function messages/audit rows now retain the scheduler analyzer name, and final `oracle.missing_evidence` will include a deterministic 32-entry sorted sample with expected ranges, executable/decode/pattern state, body owner, candidate proposal state, incoming call/jump counts, and up to four incoming reference sources.
- 2026-10-16 14:54 UTC: `git diff --check` passed for the four CLI files. The running executable was not rebuilt or replaced while the GTA5 process is active; the code changes are for the next executable invocation.

### Implementation Details

- [analyzer_cli_oracle.cppm](../services/analyzers/tests/cli/analyzer_cli_oracle.cppm) adds an analyzer source parameter to real-time observation and includes it in unexpected-entry diagnostics. Its final-only missing-evidence summary now serializes at most 32 entries, keeping the summary bounded and avoiding complete result persistence.
- [analyzer_cli_runner.cppm](../services/analyzers/tests/cli/analyzer_cli_runner.cppm) reads the manager's active analyzer ID from the latest progress snapshot and passes it through the synchronous mutation observer. The native manager invokes this observer on the same analysis thread, so the ID is scoped to the mutation-producing callback.
- [analyzer_cli_progress.cppm](../services/analyzers/tests/cli/analyzer_cli_progress.cppm) records the analyzer ID beside each bounded actionable function event.
- [README.md](../services/analyzers/tests/cli/README.md) documents the sample size and fields. No analyzer discovery, scheduling, or function semantics changed.

### Problems and Resolutions

- The current process uses the already-built CLI and cannot gain the new diagnostics retroactively. Its 23,093 live missing count remains aggregate-only. The bounded sample will be available after building and running the updated CLI.
- The event audit previously omitted an explicit producer ID. Time correlation could suggest an analyzer but could not prove it. The scheduler's `active_analyzer_id` is now captured synchronously to give subsequent unexpected entries direct provenance.
- One exploratory PowerShell command used the Unix-only `head` utility after `rg`; it failed in 0.6 s with `head` not found. Repeating the read with PowerShell `Select-String` succeeded. This was a shell command issue, not a source or build failure.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Formatting/whitespace | `git diff --check -- <four CLI files>` | Passed; no whitespace errors. |
| GTA5 current pass | Live progress JSON | Running at 34.7 min; exactness unchanged; AIF at 10.69M / 52.50M scan addresses. |
| CLI compilation and focused fixture run | Deferred until the current analyzer process exits | Not run yet; rebuilding the active executable while its analysis is in progress was avoided. |
| Exploratory search | `rg ... | head -35` in PowerShell | Failed in 0.6 s because PowerShell has no `head` alias; rerun with `Select-String` succeeded. |

### Performance and Process Reflection

- About seven minutes elapsed since the 14:47 checkpoint. Roughly four minutes were spent on bounded CLI diagnostics and source review, and the remainder waiting for the active pass. No build or test ran.
- This implementation adds only constant-size analyzer provenance to already bounded mutation records and at most 32 missing addresses at final reporting. It does not rescan the oracle during live progress and does not persist analyzer result sets.
- No retries, agents, or worktree conflicts occurred. The failed `head` invocation cost less than one second; switching immediately to PowerShell-native filtering resolved it.

### Interim Outcome

- The live run remains far from the oracle. The diagnostics needed to classify the missing-entry population and attribute future false starts are prepared but remain unvalidated until a post-run build. The current GTA5 pass continues under the 50-minute watchdog; full backend tests and commit remain deferred.

## Prior Missing-Entry Evidence Reused (2026-10-16 14:55 UTC)

### Execution Timeline

- 2026-10-16 14:54 UTC: located the earlier completed artifact `build/analyzer_cli_results/gta5_default_missing_evidence_summary.json` for the same GTA5 executable and the same oracle. It used `default` before AIF and Decompiler Switch were enabled in the profile.
- 2026-10-16 14:55 UTC: compared that older aggregate with the current live pass. The older run had 145,403 exact / 169,485 expected and 23,161 missing entries; the current pass has 145,460 exact and 23,093 missing-or-pending at 35.9 minutes.

### Implementation Details

- The old bounded `oracle.missing_evidence` aggregate classified 23,128 of 23,161 misses as executable, 1,202 as already decoded, 902 as inside another native function body, 1,200 as having incoming jumps, one as having an incoming call, and only one as a Function Start candidate/proposal. This artifact is historical and predates AIF/Decompiler Switch enablement and later analyzer changes; it is used only to prioritize address-level follow-up, not as the current final result.
- No code was changed in this checkpoint. The current CLI source now has a 32-address deterministic sample and analyzer provenance ready for a future invocation.

### Problems and Resolutions

- The historical evidence indicates most misses are executable, but most lacked direct call evidence and almost none were recognized by the ordinary function-start candidate mechanism. This supports a function-entry discovery/body-splitting hypothesis; the specific addresses and causes remain unverified.
- The current run's oracle counters have been flat since 19.8 minutes. AIF remains only about one fifth through its residual scan; no claim is made that it has completed or has found the missing functions.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Historical GTA5 missing evidence | Read `build/analyzer_cli_results/gta5_default_missing_evidence_summary.json` | Same target/oracle paths; old default had 23,161 missing with the bounded aggregate detailed above. AIF and Decompiler Switch were disabled in that run. |
| Current pass | Progress JSON `build/analyzer_cli_results/gta5_reference_java_semantics_20261016_progress.json` | Running at 35.9 min; 145,460 exact / 169,485 expected; 23,093 missing-or-pending; AIF cursor 10,695,370 / 52,504,576. |

### Performance and Process Reflection

- About one minute elapsed since the preceding checkpoint. Most of it was spent loading a small existing summary JSON and extracting bounded fields; no full oracle data was reopened, and no build/test was run.
- No failed commands, retries, or worktree conflicts occurred in this interval.

### Interim Outcome

- Historical aggregate evidence gives a more concrete hypothesis for the current discrepancy, but it is not current-run proof. The address sample and analyzer source attribution are prepared for the next pass; this run remains active under the 50-minute watchdog.

## Thirty-Seven-Minute Oracle Checkpoint (2026-10-16 14:57 UTC)

### Execution Timeline

- 2026-10-16 14:55-14:57 UTC: the same GTA5 pass remained active. At 37.3 minutes, exactness was still 145,460 / 169,485, with 23,093 missing-or-pending, eight body mismatches, two no-return mismatches, and 77 confirmed unexpected-entry errors.
- 2026-10-16 14:56 UTC: the AIF cursor advanced from 10,695,370 to 10,879,615 executable addresses in about 81 seconds. This demonstrates variable per-callback scan throughput; the cursor remains only about 20.7% of the 52.5-million-address total.
- 2026-10-16 14:56 UTC: inspected the prior completed missing-evidence artifact for the same executable/oracle. Its pre-AIF/Decompiler-Switch profile showed 23,161 missing entries, 23,128 executable entries, 902 inside another native function, 1,200 with incoming jump references, one with an incoming call, and one Function Start candidate. This historical evidence is not substituted for the current run's final counters.

### Implementation Details

- No source changes were made after the bounded analyzer-provenance and 32-entry missing-sample diagnostics were added. The active executable remains the pre-diagnostic build.
- The older aggregate suggests that the remaining discrepancy centers on oracle starts that are executable but are not selected by native function-start heuristics; many of the previously missing starts also fell inside existing native bodies. The cause requires current address-level evidence and source-analyzer attribution.

### Problems and Resolutions

- Exactness remains flat since 19.8 minutes despite scheduler activity. AIF scans at variable throughput and has reached only about one fifth of the image; whether it will finish before the 50-minute watchdog is unresolved.
- The added diagnostic fields are ready but cannot be verified until the current process exits and the CLI target can be rebuilt.
- Earlier matching function-event timestamps still do not prove which analyzer produced them; subsequent progress files will carry the active analyzer name.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Current GTA5 pass | Progress JSON `build/analyzer_cli_results/gta5_reference_java_semantics_20261016_progress.json` | Running at 37.3 min; 145,460 exact / 169,485 expected; 23,093 missing-or-pending. |
| AIF scan | Same progress JSON | 10,879,615 / 52,504,576 executable addresses; 732 invocations. |
| Historical missing evidence | `build/analyzer_cli_results/gta5_default_missing_evidence_summary.json` | Same GTA5/oracle paths, older profile with AIF and Decompiler Switch disabled; aggregate evidence recorded above. |
| New CLI diagnostics | Source diff review and `git diff --check` | Source diff is whitespace-clean; build and fixture validation remain pending. |

### Performance and Process Reflection

- About two minutes elapsed since the 14:55 report update. Time was split between waiting for the live pass and reading small existing summary/progress JSON files. No tests/builds ran.
- No command failures, retries, agent activity, or worktree conflicts occurred in this interval.

### Interim Outcome

- The current pass still fails to approach full oracle coverage and is not yet final. Historical evidence and bounded diagnostics now focus follow-up on executable oracle entries with absent starts or competing native body ownership. Continue until the 50-minute result; full backend tests and commit remain deferred.

## Forty-One-Minute Pass Checkpoint (2026-10-16 15:01 UTC)

### Execution Timeline

- 2026-10-16 14:57-15:01 UTC: continued the current GTA5 pass. At 41.5 minutes, exact functions remained 145,460 / 169,485, missing-or-pending remained 23,093, body mismatches remained eight, no-return mismatches remained two, and unexpected-entry errors remained 77.
- 2026-10-16 15:00 UTC: AIF's cursor reached 10,900,403 / 52,504,576 executable addresses (about 20.8%). Its scan movement remained bursty; this interval added about 76,000 addresses while exact-function counts stayed flat.
- 2026-10-16 15:01 UTC: the CLI is still in `analyzer_work`, processing AIF and other scheduler callbacks; approximately 8.5 minutes remain before the configured 50-minute watchdog.

### Implementation Details

- No analysis-code edits or profile changes were made in this interval. The only pending source changes are the bounded oracle sample and analyzer-provenance diagnostics described above.
- The short post-run diagnostic will retain the default analyzer selection, use an event cap, and set `require_all_functions` false so it can report a compact partial-context sample without recording every unseen oracle entry as a failure.

### Problems and Resolutions

- Function exactness has remained flat for more than 20 minutes despite continued analyzer activity. The active AIF scan is under 21% complete; the full residual scan is unlikely to finish before the pass deadline at observed overall throughput.
- The run remains within its 50-minute watchdog. Its final timed-out summary is needed to establish whether the pipeline exits cooperatively and preserves final counters.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Current GTA5 pass | Progress JSON `build/analyzer_cli_results/gta5_reference_java_semantics_20261016_progress.json` | Running at 41.5 min; 145,460 exact / 169,485 expected; 23,093 missing-or-pending. |
| AIF cursor | Same progress JSON, latest AIF continuation | 10,900,403 / 52,504,576 addresses; 825 invocations. |
| Diagnostic CLI source | Four modified CLI source/doc files | `git diff --check` passed earlier; build and run are deferred until the active CLI exits. |

### Performance and Process Reflection

- Approximately four minutes elapsed since the 14:57 report checkpoint. Most time was spent allowing the full run to continue; compact status reads took less than a second each. No build or test ran.
- No retries, failed commands, agents, or worktree conflicts occurred.

### Interim Outcome

- Oracle correctness is still unresolved and the current run is far from full coverage. The run continues toward its 50-minute limit. The next concrete step is a build plus a bounded diagnostic pass using the prepared address and analyzer-origin fields.

## Forty-Five-Minute Pass Checkpoint (2026-10-16 15:04 UTC)

### Execution Timeline

- 2026-10-16 15:01-15:04 UTC: the current GTA5 pass continued without a change in oracle exactness. At 45.1 minutes, it reported 145,460 exact / 169,485 expected, 23,093 missing-or-pending, 924 provisional, eight body mismatches, two no-return mismatches, and 77 unexpected-entry errors.
- 2026-10-16 15:04 UTC: AIF had 915 invocations and reached 10,919,579 / 52,504,576 executable scan addresses (about 20.8%). The active pass remains in `running_analyzers`, approximately 4.9 minutes before its 50-minute watchdog.

### Implementation Details

- No new code or profile changes were made. The bounded missing-entry sample and active-analyzer provenance changes remain unbuilt while the original `analyzer_cli.exe` process is active.
- The next diagnostic configuration will retain the current default analyzer set, cap dispatched events and disassembly work, and disable complete-oracle reconciliation so the summary remains compact while still reporting the current-context missing-entry sample.

### Problems and Resolutions

- The live exact count has been flat for over 25 minutes. AIF is about one fifth through its residual scan, so the full current default pass is unlikely to complete within its watchdog at the observed rate.
- The progress file shows the original pass remains active; its finalization behavior is not yet known. Wait for the bounded cancellation path before replacing or rebuilding the CLI executable.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Current GTA5 oracle progress | `build/analyzer_cli_results/gta5_reference_java_semantics_20261016_progress.json` | Running at 45.1 min; 145,460 exact / 169,485 expected; 23,093 missing-or-pending. |
| AIF residual scan | Same progress JSON | 10,919,579 / 52,504,576 addresses, 915 invocations. |
| CLI diagnostics source | Four modified CLI files | Whitespace check passed; build and smoke verification remain pending. |

### Performance and Process Reflection

- About three minutes elapsed since the 15:01 report update. Most time was spent allowing the requested full pass to continue. No tests/builds ran.
- No retries, failed commands, agents, or worktree conflicts occurred during this interval.

### Interim Outcome

- Correctness remains unresolved. The run is allowed to reach its configured 50-minute watchdog; after it ends, build and validate the bounded diagnostic output, then use its address sample to choose the next analyzer correction.

## Fifty-Minute Run and Scheduler Accounting Checkpoint (2026-10-16 15:24 UTC)

### Execution Timeline

- 2026-10-16 14:19:05-15:09:06 UTC: the full `default` GTA5 run with Aggressive Instruction Finder and Decompiler Switch Analysis reached the configured 50-minute watchdog. Final partial counters were 145,460 exact / 169,485 expected, 23,093 missing-or-pending, 924 provisional, eight body mismatches, two no-return mismatches, and 77 unexpected entries. Since the watchdog skipped full oracle reconciliation, this is an incomplete run, not a completed mismatch report.
- 2026-10-16 15:09-15:12 UTC: rebuilt `analyzer_cli` in 25.6 seconds and verified the new bounded missing-entry/analyzer-origin diagnostics on the integration fixture. A first fixture invocation failed in 0.14 seconds because the oracle path was relative to the worktree while the oracle exists in the main checkout; rerunning with the absolute oracle path succeeded in 3.75 seconds (2.024 seconds analysis).
- 2026-10-16 15:12-15:14 UTC: an initial GTA5 diagnostic with `maximum_events=10000` failed in 10.55 seconds because the manager exceeded the configured event cap during startup, before any missing entry had been decoded. A second diagnostic with 300,000 events and 100,000 instructions still had AIF scanning after 80 seconds; it was intentionally interrupted because the same cursor had consumed most of the preceding 50-minute pass.
- 2026-10-16 15:14-15:15 UTC: a bounded GTA5 diagnostic with AIF disabled, Decompiler Switch Analysis enabled, 1,000,000 events, and 100,000 instructions completed in 20.481 seconds of analysis / 22.659 seconds wall. It decoded 100,000 instructions and emitted a deterministic sample of 32 missing entries. This diagnostic profile is not an acceptance run because the instruction cap was deliberately reached.
- 2026-10-16 15:15-15:24 UTC: compared Ghidra's Function Start post-phase defaults and inspected the final 50-minute run's timing ledger. A historical full GTA5 run with both post-code and post-data phases enabled had 145,403 exact functions and added no functions from either phase; that experiment is recorded above. A PDB search beside `GTA5.exe` found no local `.pdb` file.

### Implementation Details

- Built and smoke-validated the CLI diagnostics in [`services/analyzers/tests/cli/analyzer_cli_oracle.cppm`](../services/analyzers/tests/cli/analyzer_cli_oracle.cppm), [`services/analyzers/tests/cli/analyzer_cli_progress.cppm`](../services/analyzers/tests/cli/analyzer_cli_progress.cppm), [`services/analyzers/tests/cli/analyzer_cli_runner.cppm`](../services/analyzers/tests/cli/analyzer_cli_runner.cppm), and [`services/analyzers/tests/cli/README.md`](../services/analyzers/tests/cli/README.md). The report now includes missing-entry samples with expected ranges, decode/candidate state, current body owner, and incoming reference/call/jump evidence. Oracle mismatch messages and function mutation history include the producing analyzer when available.
- The 100,000-instruction sample classified 83,610 entries as missing-or-pending in that intentionally partial context: 83,577 were executable, 22 sampled as instruction-decoded, 21 sampled as pattern candidates, and 8,170 had incoming references (8,147 data, 22 jump, and three call references). These counts must not be compared directly with the full run's final 23,093 missing entries because the cap stopped early.
- The prior full run's AIF row recorded 1,042 callbacks, 119.1 aggregate callback seconds, 21,028 new instructions, and zero new functions or candidate proposals. The scan reached about 20.8% of executable addresses. The analyzer is not the primary 50-minute wall-time sink by callback duration.
- Analyzer callback measurements sum to 1,115.0 seconds (18.6 minutes) across the 50.59-minute run; oracle/progress observer callbacks account for 0.30 seconds. Source inspection found an unmeasured hot path in [`services/analyzers/shared/src/analyzer_manager.cppm`](../services/analyzers/shared/src/analyzer_manager.cppm): each scheduled callback computes artifact counts before and after by traversing all functions and all references, and the CLI progress collector also traverses all functions to count stack variables on progress snapshots. The measured run processed thousands of callbacks after the collections had grown to millions of entries. This is a concrete source-level performance hypothesis for the approximately 32 minutes not attributed to analyzer callbacks; it has not yet been confirmed by an isolated timer or a comparison build.
- Grafana was reachable. The bounded no-AIF trace contained 1,568 spans and confirmed the expected short-run analyzer timing; the queried Loki stream had 7,122 indexed entries in the selected window. The full 50-minute run has no trace id embedded in its final JSON, so the source-level manager accounting is more useful than claiming a Tempo diagnosis for that run.

### Problems and Resolutions

- The first event-capped diagnostic was too small: `maximum_events=10000` generated an expected manager-limit failure before analysis evidence accumulated. Raised the cap to 1,000,000 for the useful bounded diagnostic and disabled only AIF there to avoid repeating its long residual scan.
- The updated progress file for the manually interrupted AIF diagnostic retained `status=running` and did not produce a final summary. Confirmed no `analyzer_cli` process remained. Its partial counters are excluded from final results.
- The main correctness gap remains unresolved. The AIF pass moved only 57 exact functions relative to the earlier no-AIF control, while the full timed-out run still lacked 23,093 oracle functions. No function-discovery heuristic was added from the bounded sample alone.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| CLI rebuild | `.\build.bat analyzer_cli` | Passed in 25.6 seconds. |
| Integration fixture diagnostics | `.\build\analyzer_cli.exe --exe services\analyzers\tests\data\test_analyzers_integration.exe --config default --oracle C:\RE\re\tests\ghidra_analysis_oracle\data\report\analyzers_integration\functions.json ...` | Passed in 3.75 seconds; emitted bounded sample and analyzer provenance. |
| GTA5 event-cap diagnostic | `maximum_events=10000`, 750,000 instruction ceiling | Failed in 10.55 seconds with `AutoAnalysisManager: maximum event count exceeded`; expected diagnostic setup failure, not an analyzer-result comparison. |
| GTA5 AIF diagnostic | `maximum_events=300000`, 100,000 instruction ceiling | Intentionally interrupted after about 80 seconds while AIF remained active. No final summary; not counted as a test pass. |
| GTA5 bounded no-AIF diagnostic | `maximum_events=1000000`, `maximum_disassembly_instructions=100000`, AIF disabled | Completed with tolerated oracle errors in 20.481 seconds analysis; confirms diagnostics and counters only. |
| CLI-source whitespace | `git diff --check -- services/analyzers/tests/cli/...` | Passed before the GTA5 diagnostic runs. |
| Full backend tests / named E2E | Not run | Deferred until oracle correctness is brought within the user-requested acceptance condition. |

### Performance and Process Reflection

- This interval lasted about 15 minutes from the preceding checkpoint. Roughly 50 minutes of machine time were spent completing the requested full GTA5 pass before this interval; the bounded diagnostics then used about 1.5 minutes including the intentionally interrupted AIF scan. Source and telemetry checks took the remaining time.
- Build commands run once in this interval and took 25.6 seconds. The corrected integration smoke ran once and took 3.75 seconds. The failed 10,000-event diagnostic ran once and took 10.55 seconds. The 100,000-instruction AIF diagnostic was interrupted once after about 80 seconds. The successful bounded no-AIF diagnostic ran once and took 22.659 seconds wall.
- One initial fixture command was retried because its oracle path resolved against the worktree; the corrected absolute path succeeded. One PowerShell sample-formatting expression failed to parse in under one second and was immediately replaced with a simpler extraction command. Neither failure changed source state.
- No parallel agents, worktree conflicts, rebases, or blocked edits occurred. The next iteration should first remove the repeated full-map telemetry scans, validate exact per-analyzer aggregate counts on the integration fixture, and then run an unbounded no-AIF GTA5 diagnostic to capture a complete missing-entry sample. Retain AIF only for correctness comparison, not for another blind 50-minute scan.

### Interim Outcome

- The new CLI diagnostics work, but correctness remains far from the oracle and no commit is appropriate. The next implementation step is a counter-preserving optimization of analyzer-manager artifact snapshots and CLI stack-variable progress counts, followed by focused validation and a full unbounded no-AIF GTA5 run. Full backend tests, the named end-to-end test, and the later 20-minute optimization target remain pending.

## Full GTA5 Default Run: Live Correctness Checkpoint (2026-10-16 16:07 UTC)

### Execution Timeline

- 2026-10-16 15:41:13 UTC: started the requested full, unbounded `default` GTA5 run with Aggressive Instruction Finder and Decompiler Switch Analysis enabled, the complete 169,485-function Ghidra oracle, and a 50-minute watchdog. Telemetry export is disabled for this run because the preceding telemetry-enabled attempt generated hundreds of thousands of SDK warnings and saturated its output stream; CLI progress and online oracle checks remain enabled.
- 2026-10-16 16:07 UTC: the run remains active at about 26 minutes. `Disassemble Entry Points` completed in 85.7 aggregate callback seconds. The current active work item, `Non-Returning Functions - Discovered`, is indexing approximately 3.24 million references and has not stalled.
- 2026-10-16 16:07 UTC: online oracle state is 145,531 exact functions of 169,485 expected, 927 provisional, 23,019 missing-or-pending, eight body mismatches, two no-return mismatches, and 1,485 unexpected entries. Of those unexpected entries, 1,459 were attributed to `Shared Return Calls` and 26 to setup. The Shared Return analyzer has so far created 52,773 functions in 111.9 aggregate callback seconds; this attribution is evidence for investigation, not yet proof that the Java behavior is wrong.
- 2026-10-16 16:07 UTC: streamed the 99 MB oracle JSON and checked the 1,485 current unexpected addresses against its 170,217 function body ranges. None are exact oracle entries; six addresses lie inside some other expected function's body. The bounded scan completed in 7.85 seconds and did not load the full JSON object graph.

### Implementation Details

- No source files were changed in this checkpoint. The current executable is the previously validated CLI with exact cached artifact counters and the `--no-telemetry` option.
- Compared the native contiguous-target pass in [`services/analyzers/shared_return_calls/src/shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm) with Ghidra's `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java` and `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnJumpAnalyzer.java`. Ghidra's jump analyzer is explicitly called for code additions and derives target functions from references whose sources lie in that change set. The native adapter also listens for reference, memory, and function events and indexes newly appended jump references. This is a specific event-scope difference to validate against the final mismatch set before changing behavior.
- The current missing count is similar to the prior full pass. Analyzer deltas show `Function Start Search` has created 20 functions from 5,303 candidates, while Aggressive Instruction Finder has added 31,996 instructions and no functions. Existing source audits already identify gaps in Function Start Search action/phase handling and in several reference-analysis paths; those remain candidate explanations, not confirmed root causes for these particular 23,019 missing entries.

### Problems and Resolutions

- The mismatch count rose to 1,485 during the run, mostly from `Shared Return Calls`. The full run was left active because the user explicitly asked to complete the analysis under the 50-minute limit. A streamed range scan narrowed one possible overlap explanation: only six current extra entries sit inside an oracle body, so this does not explain the bulk of the extras.
- A previous timestamp calculation used the JSON-serialized CIM date representation as if it were a Unix epoch value and produced an invalid duration. The checkpoint now uses the actual CIM `CreationDate` converted to UTC and cross-checks the CLI's `elapsed_milliseconds`; both report approximately 26 minutes.
- No Grafana trace is available for this run because OTel export is disabled. Live CLI JSON provides the authoritative progress and oracle counters for this pass; no telemetry-based cause is claimed.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Full GTA5 default run | `build/analyzer_cli.exe --no-telemetry --exe <GTA5.exe> --config services/analyzers/tests/cli/gta5_default_unbounded.json --oracle <GTA5 oracle functions.json> --no-dashboard --progress-json build/analyzer_cli_results/gta5_default_no_telemetry_progress.json --summary-json build/analyzer_cli_results/gta5_default_no_telemetry_summary.json` | In progress at 26 minutes; not an acceptance result yet. |
| Online oracle state | `build/analyzer_cli_results/gta5_default_no_telemetry_progress.json` | 145,531 exact / 169,485 expected; 23,019 missing-or-pending; 1,485 unexpected. |
| Oracle body-range classification | PowerShell streaming scan of the 99 MB `functions.json` against current error addresses | 7.85 seconds; six unexpected addresses overlap an expected body range. |
| Analyzer progress accounting | Same progress JSON | Shared Return: 52,773 created functions / 111.9 callback seconds; Non-Returning Functions - Discovered: active reference-index scan. |
| Builds and tests | Not run in this checkpoint | The active full-binary run is using about 14.8 GB and the build tree; no concurrent build/test was started. |

### Performance and Process Reflection

- About 26 minutes of wall time elapsed from run start to this checkpoint. The process used approximately 14.8 GB working set and 4,476 CPU seconds (about three CPU cores on average). Aggregate analyzer callback time was approximately 1,539 seconds, close to elapsed time; this is evidence that the earlier repeated collection recount was not the dominant cost after the counter change, though final timing is pending.
- No build or test command ran in this checkpoint. The only additional diagnostic was a bounded, 7.85-second streaming read of the oracle file. No retries, agent activity, worktree conflicts, or source edits occurred.
- The next useful step is to keep the run alive until it completes or reaches its watchdog, then use the final sorted missing/extra report and analyzer provenance to select a narrow correction. This avoids spending a second 50-minute pass based only on live counts.

### Interim Outcome

- Correctness is still unresolved and clearly not yet acceptable: roughly 23,000 expected functions are missing-or-pending and 1,485 unexpected entries have been observed. The run is active and progressing; its final reconciliation, detailed mismatch report, and all full-backend tests remain pending. No commit has been made.

## Shared Return Regression Comparison (2026-10-16 16:14 UTC)

### Execution Timeline

- Compared the active run at 32.9 minutes with the prior 50-minute run summary in `build/analyzer_cli_results/gta5_reference_java_semantics_20261016_summary.json`.
- All 77 prior unexpected entry addresses are present in the active run. The current run has 1,408 additional unexpected addresses; all 1,408 are new addresses attributed to `Shared Return Calls` (26 initial setup mismatches are unchanged).
- Relative to the old run's partial timeout counters, the active run has 71 more exact functions and 74 fewer missing-or-pending functions while producing 1,408 additional unexpected entries. This is a correctness regression in the current working-tree behavior, even though it recovers a small number of expected entries.

### Implementation Details

- Inspected the working-tree diff against the last committed `shared_return_calls.cppm`. The uncommitted Java-semantics rewrite added selected interval reconstruction, scans every instruction in those intervals, defers all accepted target creation until after the candidate scan, and adds every newly appended jump-reference destination to the selected scan set.
- Ghidra's `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnJumpAnalyzer.java` is an instruction analyzer and derives its selected target functions by examining reference sources inside the current code-change set. The native implementation then also subscribed to `reference_added` and scanned the global newly appended reference suffix. This event-scope difference is a concrete suspect for the additional entries; it is not yet isolated as the sole cause.
- Ghidra's `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java` confirms `createFunction()` schedules `CreateFunctionCmd` work at function priority. The native deferral is motivated by that queue boundary, but its result still needs per-event validation against actual oracle errors.

### Problems and Resolutions

- The prior full run was watchdog-limited, so its 77 mismatch count is an online partial count rather than a completed oracle reconciliation. It remains useful as an address-level control because all 77 addresses can be compared directly with the current live set.
- The first summary-file lookup used an outdated filename and failed immediately; the corrected `_20261016_summary.json` path returned the expected run data. No analysis process was affected.
- No code change has been made yet. The active pass is left running to preserve the requested full-result evidence; the suspected Shared Return event-scope change will be isolated only after this process releases the CLI executable.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Old-versus-current unexpected address comparison | PowerShell extracts hexadecimal addresses from the old summary and current progress JSON | 77/77 old addresses overlap; 1,408 new current addresses are attributed to Shared Return. |
| Old-versus-current function counts | Old summary run versus active `gta5_default_no_telemetry_progress.json` | Exact +71; missing-or-pending -74; unexpected +1,408. |
| Java event/queue semantics | Read `SharedReturnJumpAnalyzer.java`, `SharedReturnAnalysisCmd.java`, and `AutoAnalysisManager.java` | Confirms code-change-scoped target discovery and scheduled function creation. |
| Active GTA5 run | Existing analyzer CLI process and progress JSON | Still running at 32.9 minutes; final reconciliation pending. |

### Performance and Process Reflection

- This checkpoint took about seven minutes of wall time after the 26-minute update, including source comparison and reading the 99 MB oracle once with a streaming scanner. That scan took 7.85 seconds. No build or test was run because the full CLI process was still active and correctness isolation requires building a changed analyzer.
- One incorrect historical summary path failed in under one second and was retried once with the correct filename. There were no worktree conflicts or parallel work.
- The next iteration should first remove the unfaithful broad reference-suffix trigger or map references to the actual code-change scope, then run the focused Shared Return/Ghidra fixture before spending another full GTA5 pass. Preserve queued function-creation semantics unless fixture/runtime evidence shows that the manager commits queued functions at a different boundary.

### Interim Outcome

- The active implementation has a measured regression relative to the prior working-tree run: +1,408 unexpected functions for only +71 exact functions. The event-scope mismatch is now a focused correction target. The GTA5 pass and final result remain pending; no commit or broad backend test has been run.

## Shared Return Event-Scope Correction Prepared (2026-10-16 16:21 UTC)

### Execution Timeline

- 2026-10-16 16:21 UTC: the full GTA5 run remains active at 40.2 minutes of its 50-minute limit. Online totals are 145,532 exact functions, 23,018 missing-or-pending, and 1,487 unexpected entries. The counts have been stable since the 36-minute checkpoint; the binary still runs the pre-edit build.
- Compared the Java event contract and changed the working-tree source/tests/docs to match it. The source edit is intentionally not yet built or tested while the current CLI process is running.

### Implementation Details

- Updated [`services/analyzers/shared_return_calls/src/shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm) so the descriptor responds to `memory_added`, `code_added`, and `function_added`, not `reference_added`. Memory ranges select existing function entries for the initial analysis scope; `code_added` sources contribute only their own jump references to existing function entries; `function_added` selects the new function directly. A reference-only guard remains for direct calls that bypass scheduler dispatch. Removed the analyzer-wide appended-reference cursor and added bounded code-source/reference counters to progress spans.
- Updated [`services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm`](../services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm): the reference-only event test now verifies no scan is scheduled from scalar or jump reference mutations alone, then verifies a code-added event does schedule the selected target pass. The contiguous-target event case now supplies `code_added`.
- Updated [`services/analyzers/shared_return_calls/GHIDRA_PORT.md`](../services/analyzers/shared_return_calls/GHIDRA_PORT.md) with the corrected split between memory/function scope and code-source scope, plus the reference-only behavior and fixture coverage.
- The edit directly addresses a source-level mismatch with Ghidra's `SharedReturnJumpAnalyzer.added()` contract. Its effect on the 1,408 newly unexpected addresses is still a hypothesis until the focused fixture runs.

### Problems and Resolutions

- A broad initial source patch made no effective file change; smaller exact-context patches were then applied and verified from the worktree. One documentation patch also failed because an unrelated trailing context line did not exist; the narrower correction succeeded. These attempts each took under one second and did not change the active binary.
- The active CLI executable remains locked by the 40-minute run, so building now would both fail to replace the executable and contend with the user-requested analysis. The source changes are staged only as working-tree edits until that run exits.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Active GTA5 progress | `build/analyzer_cli_results/gta5_default_no_telemetry_progress.json` | Running at 40.2 minutes; 145,532 exact / 169,485 expected; 23,018 missing-or-pending; 1,487 unexpected. |
| Source and test whitespace | `git diff --check -- services/analyzers/shared_return_calls/src/shared_return_calls.cppm services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm` | Passed. |
| Focused Shared Return build/test | Not run | Pending release of the active executable and final source review. |
| Full backend suite and named E2E | Not run | Still gated on reaching the requested correctness milestone. |

### Performance and Process Reflection

- About seven minutes elapsed after the 16:14 checkpoint. Most time was spent on focused source/Java comparison and preparing the narrow correction while the full run continued. No test or build ran. The process had accumulated 7,786 CPU seconds at 40.2 wall minutes and continued using the previously measured 14.7 GB working set.
- The broad patch attempt and unmatched documentation hunk were two tooling retries; both were corrected with smaller patches. `git diff --check` completed in under one second. No agents, worktree conflicts, or duplicated test runs occurred.
- Next, wait for the active pass to complete or hit 50 minutes, then run the targeted Shared Return fixture/build, inspect its oracle delta, and decide whether the full GTA5 pass should be repeated with corrected event semantics.

### Interim Outcome

- A focused event-scope correction is now present in source, tests, and port documentation, but it is unbuilt and unvalidated. The active run still reports a large correctness gap and its final result is pending. No commit has been made.

## Strategy Change and Unbounded Baseline Run (2026-10-16 17:45 UTC)

### Execution Timeline

- The user changed the immediate experiment: run the default analyzer set to completion without AIF and Decompiler Switch Analysis, remove the CLI's time deadline, and report final function mismatches.
- Added an explicit `--no-time-limit` switch to the analyzer benchmark CLI. The normal 50-minute limit remains the default; the opt-out path skips the watchdog while preserving progress reporting and final oracle verification.
- Built `analyzer_cli` twice while refining the option and its help text. Both builds succeeded in 25.8 seconds and 25.7 seconds. `--help --no-time-limit --no-telemetry` accepted the option and exited successfully.
- Created a one-off ignored profile under `build/analyzer_cli_results/` based on the GTA5 unbounded default profile, with only `aggressive_instruction_finder` and `decompiler_switch_analysis` disabled. The checked-in default profile was not changed.
- Started one full GTA5 pass with `--no-time-limit --no-telemetry`. At the latest checkpoint, the pass was still disassembling entry points at 45 seconds elapsed; it had decoded 2,552,415 instructions, retained 85,231 functions, and recorded 860,288 references. Oracle state was 2 exact, 85,203 provisional, 84,280 missing-or-pending, and 26 pre-existing setup errors. No analyzer-generated mismatch has been assessed yet because the initial pass is still running.

### Implementation Details

- Added a per-session `analysis_time_limit` setting in [`services/analyzers/tests/cli/analyzer_cli_config.cppm`](../services/analyzers/tests/cli/analyzer_cli_config.cppm), with `--no-time-limit` setting it to zero. Zero is the explicit unbounded sentinel in the progress and summary JSON.
- Updated [`services/analyzers/tests/cli/analyzer_cli_runner.cppm`](../services/analyzers/tests/cli/analyzer_cli_runner.cppm) to call the manager without creating a watchdog when the configured limit is zero. Bounded runs retain their existing cancellation, finalization grace, and forced-exit behavior.
- Updated [`services/analyzers/tests/cli/analyzer_cli_progress.cppm`](../services/analyzers/tests/cli/analyzer_cli_progress.cppm) to display `unbounded` and report the effective deadline in live and final JSON. Documented the option and sentinel in [`services/analyzers/tests/cli/README.md`](../services/analyzers/tests/cli/README.md).
- The long pass uses the profile's unlimited instruction and event budgets, keeps oracle verification active with its existing high mismatch allowance, and writes dedicated progress and summary artifacts under the ignored build output.

### Problems and Resolutions

- The CLI previously hard-coded a 50-minute watchdog and exposed no override. A runtime option was necessary to honor the user's new full-pass strategy without compiling a fake multi-day deadline.
- Two broad patch attempts failed on PowerShell-rendered Unicode/context matching and did not apply; smaller exact-context edits succeeded. The working source compiled afterward.
- The previous Shared Return mismatch diagnosis is paused while this full pass gathers a complete function delta. The first diagnostic pair remains `0x1402f186f -> 0x1402edad0`, where the destination is an oracle body-range start inside function `0x1402f1760`; no fix has been claimed.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Analyzer CLI build, first iteration | `build.bat analyzer_cli` | Passed in 25.8 seconds. |
| Analyzer CLI build, after help text update | `build.bat analyzer_cli` | Passed in 25.7 seconds. |
| CLI option parsing and help | `build/analyzer_cli.exe --help --no-time-limit --no-telemetry` | Passed; help reports the default deadline and the opt-out. |
| Whitespace check | `git diff --check --` for the four CLI files | Passed. |
| Unbounded GTA5 analysis | Active process and `gta5_default_without_aif_switch_progress.json` | Running; first checkpoint is still in entry-point disassembly. Final mismatch count pending. |
| Analyzer tests / full backend tests | Not run | The task is currently gathering the requested full GTA5 baseline; the only source change in this step is the CLI deadline option. |

### Performance and Process Reflection

- About one minute elapsed from the strategy change through the latest checkpoint. Two CLI builds consumed 51.5 seconds total; help parsing and whitespace validation completed in under one second each. The analysis itself remains active and no final run duration is available.
- The first interactive dashboard capture was much larger than necessary because it refreshes the full screen each second. Subsequent monitoring should consume compact progress JSON and only a bounded terminal tail to avoid repeated dashboard output in the execution log.
- No agents, worktree conflicts, or duplicated analysis passes occurred in this interval. A similar run can start faster by exposing its deadline mode before launch; subsequent checks will use the existing one-off profile and binary.

### Interim Outcome

- The original bounded default profile remains unchanged. The one-off run now excludes AIF and Decompiler Switch Analysis and has no analysis deadline, as requested.
- The full oracle result is still outstanding. No claim of correctness, completion, or mismatch count is made until the summary JSON is written after all analyzer stages and final oracle reconciliation.

## Unbounded Default Pass Completed (2026-10-16 17:50 UTC)

### Execution Timeline

- The unbounded pass completed from 17:43:22.829Z to 17:50:21.034Z. The analysis pass measured 391.084 seconds; total session time including setup and final reconciliation was 418.204 seconds.
- All 24 enabled analyzer rows completed; 10 optional rows were disabled, including Aggressive Instruction Finder and Decompiler Switch Analysis. The run timed out: false, cancelled: false, analysis completed: true, and the CLI exited successfully with `completed_with_tolerated_errors` because the profile deliberately allowed a very large mismatch budget.
- Final data is in [`gta5_default_without_aif_switch_summary.json`](../build/analyzer_cli_results/gta5_default_without_aif_switch_summary.json) and [`gta5_default_without_aif_switch_progress.json`](../build/analyzer_cli_results/gta5_default_without_aif_switch_progress.json). The one-off profile is [`gta5_default_without_aif_switch.json`](../build/analyzer_cli_results/gta5_default_without_aif_switch.json); these artifacts are under ignored build output.

### Implementation Details

- The run used the GTA5 unbounded default settings except for the two requested analyzer switches. The checked-in `default.json` and `gta5_default_unbounded.json` were not edited.
- Oracle expected 169,485 function entries. The final context had 146,393 functions: 145,392 exact, 947 with body-range mismatch, and 54 unexpected entries. The oracle also reported 23,146 missing entries and two no-return property mismatches.
- The 24,149 error records correspond to 24,149 distinct function addresses: 23,146 missing entries, 947 body mismatches, 54 unexpected entries, and two no-return mismatches. The unexpected entries split into 26 `analysis_setup` entries and 28 from Shared Return Calls. No other analyzer produced an unexpected function entry in this pass.
- Missing-entry evidence reports 8,432 expected entries had decoded instructions, 11,094 had incoming references, 920 lie inside another native function body, and only one surviving function-start candidate proposal (from Function Start Search). This evidence points to a broader function-discovery gap in addition to the Shared Return false entries.
- Four of the 28 Shared Return extras are exact starts of body ranges owned by another oracle function: `0x1402edad0`, `0x1402edc40`, `0x140f91438`, and `0x141212e54`. The first is the previously traced jump `0x1402f186f -> 0x1402edad0` inside oracle function `0x1402f1760`.

### Problems and Resolutions

- The CLI exits with status zero for this run because the configuration permits all distinct oracle mismatches; the explicit JSON status remains `completed_with_tolerated_errors`. Completion is not a correctness pass.
- The progress JSON's `complete` status became visible shortly before the runner wrote the final summary. The process was allowed to finish normally; the summary appeared and recorded all final counts.
- Per-target jump-source provenance was retained only for sampled progress messages, not alongside every function event. The first false entry still has a source witness from the earlier bounded diagnostic. Capturing provenance for all 28 entries remains useful follow-up instrumentation.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Unbounded GTA5 default-minus-two pass | `build/analyzer_cli.exe ... --no-time-limit` | Completed in 391.084 seconds of analysis / 418.204 seconds total; exit code 0; 24 enabled analyzer rows completed. |
| Analyzer toggle confirmation | Final summary rows | Aggressive Instruction Finder and Decompiler Switch Analysis are both `disabled`. |
| Oracle reconciliation | Final summary and progress JSON | 24,149 distinct divergent addresses: 23,146 missing, 947 body mismatches, 54 unexpected entries, and 2 no-return mismatches. |
| Full backend tests / named E2E | Not run | The correctness milestone has not been reached; the baseline exposes a large remaining mismatch set. |

### Performance and Process Reflection

- The 6:58.204 full session completed without a time watchdog. The largest analyzer wall measures were Create Address Tables (120.051 seconds), Disassemble Entry Points (100.806 seconds), Constant Propagation (24.944 seconds), Reference (24.643 seconds), and Function ID (17.338 seconds). These per-analyzer measurements are callback/wall aggregates and are not expected to sum to total wall time because their accounting boundaries overlap manager setup and callbacks.
- Working set peaked around 16.3 GiB at the 4:52 checkpoint, then fell below 16 GiB before completion. The interactive dashboard generated a large captured terminal stream; subsequent monitoring was reduced to compact progress JSON and short terminal tails.
- Two analyzer CLI builds completed successfully in 25.8 and 25.7 seconds. The run used one fresh context and no repeat. No full test suite was run, and no analysis results beyond progress/summary/oracle diagnostics were persisted.

### Interim Outcome

- The user now has a complete comparison baseline with an exact unique mismatch count and category breakdown.
- Correctness remains unresolved. Next work should use this baseline to trace all 28 Shared Return false entries and prioritize the much larger missing-function discovery gap. No commit has been made.

## Follow-up: Executable IAT Slots and Shared Return (2026-10-16 18:04 UTC)

### Execution Timeline

- Reopened the 28 Shared Return unexpected entries from the bounded provenance run. The 24 clustered addresses around `0x141785F60..0x141786998` are reached by import-wrapper sources; four other targets are inside oracle function bodies and remain a separate issue.
- Compared the Java implementation in `SharedReturnAnalysisCmd.java`, especially `getSingleFlowReferenceFrom()`. It excludes non-memory references and accepts only actual memory flow references. The native listing had treated the PE import address slot itself as a concrete local `computed_jump` when that slot happened to lie in an executable section.
- Added a direct IAT-slot address index, stopped flow traversal from decoding known import slots, suppressed local computed-flow relations to those slots, and added defensive Shared Return destination filters for stale/provider-supplied jump relations.
- Added regressions for IAT slots mapped into executable memory and for Shared Return's contiguous-target path. Updated the shared-runtime and Shared Return module docs to describe the Ghidra mapping.

### Implementation Details

- [`services/analyzers/shared/src/analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) now indexes regular and delay-loaded import addresses in `external_iat_addresses_`. `disassemble_flow()` skips those addresses even when PE permissions mark them executable. `define_instruction()` no longer inserts a local call/jump flow to an IAT slot; operand-reference analysis remains responsible for the imported-call relation and its operand identity. `create_function()` now uses the same indexed membership check instead of scanning every import for simple thunks.
- [`services/analyzers/shared_return_calls/src/shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm) rejects known IAT destinations in both existing-target processing and the contiguous missing-target candidate scan. The contiguous scan records this rejection class in aggregate span/log telemetry.
- [`services/analyzers/shared/tests/function_body_tests.cppm`](../services/analyzers/shared/tests/function_body_tests.cppm) now creates a synthetic executable mapping with an import slot in the same region and checks that indirect jump/call traversal does not decode the slot or retain it as a local reference. [`services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm`](../services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm) supplies stale jump evidence to the contiguous scan and checks that it does not create an imported target function.
- Updated [`services/analyzers/shared/README.md`](../services/analyzers/shared/README.md), [`services/analyzers/shared/GHIDRA_PORT.md`](../services/analyzers/shared/GHIDRA_PORT.md), [`services/analyzers/shared_return_calls/README.md`](../services/analyzers/shared_return_calls/README.md), and [`services/analyzers/shared_return_calls/GHIDRA_PORT.md`](../services/analyzers/shared_return_calls/GHIDRA_PORT.md).

### Problems and Resolutions

- The existing IAT special case in `create_function()` prevented simple thunk recursion only after a local target instruction could already have been disassembled. It used a linear scan of import symbols and did not protect ordinary flow traversal or Shared Return's independent contiguous candidate pass. The shared indexed membership predicate now covers all three boundaries.
- The operand Reference analyzer already adds `external` call relations with operand identity and fallthrough. The first implementation sketch would have duplicated those relations; source inspection found the existing producer, so `define_instruction()` now suppresses its local flow edge and leaves the richer imported-call relation to that analyzer.
- The 24 candidates' exact membership in GTA5's parsed IAT has not yet been demonstrated by a full rerun. The import-wrapper provenance plus the known executable-section slot bytes make this a testable, high-confidence hypothesis; the next oracle run will measure whether these entries disappear.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Java behavior comparison | Read `SharedReturnAnalysisCmd.java#getSingleFlowReferenceFrom()` and native `define_instruction()`, `disassemble_flow()`, and Shared Return candidate processing | The flow-reference scope difference is confirmed in source. |
| Focused shared analyzer build/tests | Not run yet | Pending source review and build of the new synthetic IAT regressions. |
| GTA5 oracle rerun | Not run | Waits on the focused tests; the prior completed baseline remains 24,149 divergent addresses. |

### Performance and Process Reflection

- Approximately 5 minutes elapsed from the 17:58 UTC status checkpoint through this implementation draft. Source inspection and tracing used short synchronous `rg`/PowerShell reads, each under one second; patching and reviewing the new test scenarios took most of the interval. No build or test duration is available yet.
- One patch attempt failed because an expected context block did not match the current source; it made no file change and was retried in smaller patches. No parallel agents, worktree conflicts, or duplicated analysis runs occurred.
- Future time can be saved by keeping the source query to the exact Java and native methods once provenance has narrowed the suspect analyzer, then building the two affected analyzer tests before changing the large-binary baseline.

### Interim Outcome

- The baseline mismatch count and the source-level IAT-flow discrepancy are established. The correction and regressions are present but unbuilt, and no reduction in GTA5 oracle mismatches is claimed yet. No commit has been made.

## Body-Range Follow-Up and Focused Boundary Fixtures (2026-10-16 19:06 UTC)

### Execution Timeline

- Reopened the completed 9:47.352 GTA5 run after the user clarified that fewer discovered functions are expected without AIF and Decompiler Switch Analysis; the immediate objective is body fidelity for shared function entries.
- Compared the body-mismatch address sets before and after removing the PE runtime-row cap: 947 prior mismatches, 1,004 current mismatches, 584 resolved addresses, and 641 newly mismatched addresses. The category change must be interpreted in light of the different analyzer set.
- Parsed the new native extra ranges against all Ghidra oracle function entries and body ranges. All 769 newly added ranges land inside oracle-owned body coverage: 749 start at an oracle function entry, 15 start at another oracle body-range start, and 5 begin inside an oracle body range. No new range extends into bytes outside all oracle functions. This is consistent with missing AIF boundaries, but does not by itself prove every added range is semantically expected.
- Inspected `FUN_140351514.md` and neighboring reports. It is a `MOV [global], ECX; JMP 0x14034a8b4` wrapper, and its address has no `.pdata` row; the nearest runtime row begins at `0x140351528`. This distinguishes it from provider-seeded functions.
- Extended the shared PE fixture with (1) a direct jump into cold code beyond `.pdata`, (2) a tail-jump instruction beginning exactly at the provider row end, and (3) a call-discovered wrapper without any unwind row whose forced near `E9 rel32` jumps backward into an existing function.
- Ghidra analyzed the final fixture in 3.03 seconds and exported six functions. The native default-minus-AIF/Switch CLI run completed in about 1.11 seconds and matched all six oracle functions exactly.
- Added a final-oracle boundary diagnostic that reports the first expected byte missing from a body, the preceding decoded instruction/fallthrough state, decoded/data/body ownership evidence, and whether standalone decode succeeds. It runs only during final mismatch reconciliation, leaving live event callbacks lightweight.
- A deliberately extended fixture oracle body was used to validate the new message. It reported the injected missing byte `0x140001027`, executable mapping, preceding instruction end/fallthrough, alignment-data ownership, and successful standalone decode.
- The shared function-body suite now passes 48/48 tests after repairing fixture exports and ensuring the custom call-discovery test seeds provider entries before creating the no-row wrapper.

### Implementation Details

- The main analysis behavior change remains in [`services/analyzers/shared/src/analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm): provider end is unwind metadata and no longer blocks reachable body-flow edges. [`services/analyzers/shared/tests/function_body_tests.cppm`](../services/analyzers/shared/tests/function_body_tests.cppm), [`services/analyzers/shared/tests/data/test_body_ranges.asm`](../services/analyzers/shared/tests/data/test_body_ranges.asm), [`services/analyzers/shared/tests/data/test_body_ranges_cold.asm`](../services/analyzers/shared/tests/data/test_body_ranges_cold.asm), and [`services/analyzers/shared/tests/data/build_body_ranges.bat`](../services/analyzers/shared/tests/data/build_body_ranges.bat) cover both provider and call-discovery paths.
- [`services/analyzers/tests/cli/analyzer_cli_oracle.cppm`](../services/analyzers/tests/cli/analyzer_cli_oracle.cppm) now appends final boundary evidence to body-range mismatch messages; [`services/analyzers/tests/cli/README.md`](../services/analyzers/tests/cli/README.md) describes the output. The probe intentionally preserves the no-full-results benchmark contract.
- Updated [`services/analyzers/shared/tests/data/README.md`](../services/analyzers/shared/tests/data/README.md) and [`services/analyzers/shared/GHIDRA_PORT.md`](../services/analyzers/shared/GHIDRA_PORT.md) to describe the three flow cases and their Ghidra source mapping.

### Problems and Resolutions

- The first regression only exercised a jump whose instruction was inside `.pdata`; it did not cover a tail-jump instruction beginning after the row. Added this distinct case.
- The first no-row fixture test used an automatic short jump, which did not match GTA5's near `E9 rel32`; forced a near jump and asserted its five-byte length.
- Initial focused tests failed because `fixture_entry` and `body_tail_root` were not exported, then one test omitted manager setup and therefore had no provider-function barriers. Exported the fixture symbols and ran the provider-seeding test analyzer before call-target function creation. The subsequent shared test run passed.
- One Ghidra invocation through `cmd.exe` split the quoted analyzer exclusion list and exited with argparse status 2 in 0.21 seconds. Re-running through PowerShell's call operator preserved the full argument and succeeded.
- The small fixture and source comparisons have not reproduced the `0x140351514` mismatch. The new boundary probe has not yet been exercised on GTA5; a full native rerun is required to determine whether the jump is undecoded, blocked by data/offcut, or absent from the reached flow.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Fixture build | `services/analyzers/shared/tests/data/build_body_ranges.bat` | Passed; final binary includes three boundary scenarios. |
| Ghidra fixture oracle | `scripts/run_ghidra_python.bat tests/ghidra_analysis_oracle/data/run_ghidra.py --input .../test_body_ranges.exe --output-dir build/analyzer_cli_results/body_ranges_final_fixture_oracle --exclude-analyzers 'Aggressive Instruction Finder,Decompiler Switch Analysis' --max-functions 0` | Passed; six functions; 3.03 seconds analysis. |
| Native fixture differential | `build/analyzer_cli.exe --exe .../test_body_ranges.exe --config build/analyzer_cli_results/gta5_default_without_aif_switch.json --oracle .../body_ranges_final_fixture_oracle/functions.json --allowed-errors 0 --no-time-limit --no-telemetry --no-dashboard` | Passed; 6/6 exact, 0 body mismatches, 0 missing, 0 errors; about 1.11 seconds. |
| Shared function-body tests | `services/analyzers/shared/build.bat --test` | Passed; 48/48 tests, CTest 6.76 seconds; final build/test command 19.06 seconds. |
| Analyzer CLI build | `build.bat analyzer_cli` | Passed; about 39.7 seconds including module dependency scan and link. |
| Boundary diagnostic probe | Native CLI against a build-only copy of the fixture oracle with one expected range extended by one byte | Passed; the expected mismatch showed the injected boundary byte and listing/decode evidence. |
| Full GTA5 recheck with boundary evidence | Not yet run | Needed to diagnose `0x140351514` and the remaining shared-entry body mismatches. |
| Full backend suite and requested report-generation integration test | Not run in this milestone | Correctness triage remains in progress. |

### Performance and Process Reflection

- This follow-up took about 30 minutes of wall time from the 18:38 UTC full-run completion through the 19:06 UTC milestone. Approximately 3 minutes were spent on builds, 40 seconds on Ghidra runs, 4 seconds on native fixture runs, and most of the remaining time on mismatch classification, source/report inspection, and fixture refinement. These are rounded estimates from command timestamps and the current UTC clock.
- The final shared build/test took 19.06 seconds; its CTest case took 6.76 seconds. The first run took about 33.7 seconds and failed two tests due to fixture exports; the next focused run failed one body assertion because provider entries were not seeded. Both failures were resolved without modifying the production flow algorithm.
- The first body-range classifier checked only whether added range starts were oracle function entries. A second pass checked all oracle body intervals and showed that the previously unclassified targets were still inside oracle-owned ranges. A reusable interval lookup avoided a quadratic scan after an initial diagnostic script formulation was discarded before producing output.
- No agents, worktree conflicts, or duplicated task work occurred. The next efficient step is one full GTA5 run with the new boundary evidence, then inspect its five highest-value body mismatches before considering another analysis change.

### Interim Outcome

- The provider-bound traversal correction has precise Ghidra-backed fixture coverage for both in-row and out-of-row tail branches; all fixture functions now match exactly. The raw GTA5 body-mismatch count remains higher after this change, but every added range is within oracle-owned coverage and the compared runs use different AIF/Switch settings.
- The specific `0x140351514` discrepancy remains unexplained. Do not treat the broader mismatch set as resolved until the instrumented GTA5 run identifies its boundary state and the highest-value remaining mismatches are reviewed. No commit has been made.

## Stale Body Boundary Follow-Up (2026-10-16 19:19 UTC)

### Task Statement

Continue reducing shared-entry body-range mismatches against the GTA5 Ghidra oracle while excluding AIF and Decompiler Switch Analysis from the native run. The oracle may contain extra functions from those excluded analyzers, so fewer native functions are expected; focus on exact body differences for functions that both sides discovered. Inspect representative `FUN_xxx.md` instruction listings, especially terminal jumps, propose and test explanations with small PE fixtures analyzed by both Ghidra and the native analyzer CLI, and correct confirmed causes without harming the current analysis behavior.

### Execution Timeline

- 2026-10-16 19:19 UTC: Resumed from the `0x140351514` boundary diagnostic. Confirmed that a function body may be committed before a later flow pass inserts the missing fall-through instruction, while the listing then contains the instruction and the body remains stale. Inspected body mutation sites and the completed/incomplete flow-worklist lifecycle.
- Next: implement a bounded endpoint index and deferred body refresh, add a regression reproducing late instruction insertion, run focused tests, and validate the exact GTA5 mismatch with a bounded differential pass if the focused evidence supports the change.

### Implementation Details

- No source changes have been made in this follow-up yet. The proposed implementation will index only fall-through successors immediately after the final instruction of each committed body range, mark matching owners when new instructions are inserted, and refresh marked function bodies only after a complete flow traversal. This avoids an owner lookup/rebuild on every instruction and preserves interruption semantics for incomplete flows.

### Problems and Resolutions

- A search command attempted to pipe `rg` into the Unix `head` utility under PowerShell and failed because `head` is unavailable. The query was rerun without the Unix-only pipe and completed successfully; no files were affected.
- The boundary index must stay synchronized with function creation, overlap carving, rebuild, and removal. Those sites were identified; implementation and regression coverage remain pending.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Mutation-site inventory | `rg -n "body_ranges\\s*=|body_ranges\\.clear|functions_\\.erase|functions_\\.emplace|disassemble_flow\\(" services/analyzers/shared/src/analyzer_context.cppm` | Located provider seeding, selected-function creation, overlap-carved body assignment, explicit body rebuild, and function removal. |
| Flow lifecycle inspection | Read `disassemble_flow()`, `define_instruction()`, `follow_function_body()`, and function-body commit paths in `analyzer_context.cppm` | Confirmed a clean insertion hook and a completion point that can defer repair until the flow worklist is complete. |
| Build/tests/GTA5 differential | Not run in this follow-up yet | Pending implementation. |

### Performance and Process Reflection

- This continuation began at approximately 19:19 UTC. Source searches and reads completed in under one second each except a combined PowerShell source excerpt taking about 2.5 seconds. No build or test time has been incurred yet.
- One diagnostic shell command failed in about 0.3 seconds because PowerShell did not provide `head`; rerunning the same search without that pipe resolved the issue. No retry of an expensive validation has occurred.
- No agents, worktree conflicts, blocked files, or duplicated implementation work occurred. The endpoint index is being kept narrow because the instruction loop handles millions of records and a full function scan per insertion would undermine runtime.

### Final Outcome

- Work is in progress. The stale-body hypothesis is testable but not yet validated by a regression or a GTA5 rerun. No fix or mismatch reduction is claimed yet.

## Analyzer-Set Boundary Follow-Up (2026-10-16 20:24 UTC)

### Task Statement

The user clarified that the GTA5 oracle contains more functions because it also ran Aggressive Instruction Finder (AIF) and Decompiler Switch Analysis, while the current native run excludes both. Fewer native functions are therefore expected. Continue reducing body-range and related mismatches for functions found by both sides; inspect representative GTA5 `FUN_xxx.md` instruction reports, especially terminal jumps; formulate and test hypotheses; and prefer small PE fixtures analyzed by both Ghidra and the native CLI to keep feedback quick.

### Execution Timeline

- 2026-10-16 20:24 UTC: Resumed after the full post-fix GTA5 default run. Recounted body errors as 919 extra-native-coverage and 55 missing-oracle-byte mismatches (974 total), down from 1,004 before the RAM-output thunk fix.
- Inspected `FUN_140351514.md`, `FUN_14000A3A4.md`, `FUN_143B34771.md`, `FUN_140391FCC.md`, and `FUN_1402F1760.md`. Confirmed the first function's memory-writing MOV followed by JMP is the fixed thunk-classification case; the other examples expose excluded-analyzer boundaries and four Shared Return-created entries that still need same-profile comparison.
- Ran Ghidra twice on the dense switch PE fixture: first with AIF and Decompiler Switch Analysis excluded, then with the default Ghidra comparison set enabled.
- Ran the native CLI against each corresponding Ghidra `functions.json`. The reduced-profile comparison matched all three functions exactly; comparing that same native run to the full-profile oracle produced one switch-body mismatch, with the oracle including the switch cases absent from the reduced profile.
- 2026-10-16 20:34 UTC: Recorded the evidence and deferred further GTA5 edits until the remaining cases can be compared against a matching analyzer profile.

### Implementation Details

- The confirmed source fix and regression remain in [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm), [`function_body_tests.cppm`](../services/analyzers/shared/tests/function_body_tests.cppm), and [`test_body_ranges.asm`](../services/analyzers/shared/tests/data/test_body_ranges.asm). A memory-writing p-code `COPY` with RAM output is now treated as a thunk side effect, matching Ghidra's `CreateThunkFunctionCmd.addRegisterUsage()` rule; the regression checks that the wrapper retains its terminal JMP in the body. [`GHIDRA_PORT.md`](../services/analyzers/shared/GHIDRA_PORT.md) records the source-level comparison.
- The GTA5 report for `FUN_140391FCC` shows an indirect `JMP RCX` at `0x140391FEF`; the all-analyzer oracle body spans `0x140391FCC-0x140392158`, including code reached through switch recovery. The reduced-profile native and Ghidra fixture bodies both stop at `[0x140001000-0x14000101A, 0x14000104B-0x140001050]`; enabling Ghidra's switch analyzer expands that fixture body to `[0x140001000-0x140001050]`.
- `FUN_14000A3A4` ends with a JMP to `0x143B34771`, which the all-analyzer oracle records as a separate thunk (`FUN_143B34771`). The reduced native run includes the target bytes in the source body. This is consistent with a missing function-entry boundary in the reduced analyzer set, so it is not yet treated as a native body-walk defect.
- Four unexpected entries created by `Shared Return Calls` (`0x1402EDAD0`, `0x1402EDC40`, `0x140F91438`, and `0x141212E54`) block body bytes that the all-analyzer oracle assigns to other functions. These need a same-profile Ghidra reproduction before changing the contiguous-target heuristic, because the reduced profile changes both discovered functions and the analyzer's event order.
- The 919 extra-coverage diagnostics contain 1,141 extra body-range starts; 1,096 of those starts are entries with oracle report files. The 55 missing-byte diagnostics split into 31 addresses currently owned by another native function, 21 undecoded gaps after non-fallthrough instructions, and 3 decoded but unowned addresses. The full run also recorded 30 unexpected native entries: 26 from `analysis_setup` and the four from Shared Return.
- Fixture artifacts are under [`build/analyzer_cli_results`](../build/analyzer_cli_results), including `switch_fixture_ghidra_default_without_aif_switch/functions.json`, `switch_fixture_ghidra_default_with_aif_switch/functions.json`, `switch_fixture_native_summary.json`, and `switch_fixture_native_full_oracle_summary.json`.

### Problems and Resolutions

- The first Ghidra wrapper invocation passed `--max-functions 0` as separate batch arguments and reached Python argparse with the value missing. The fixture has only three functions, so the rerun omitted this option and used the default limit of ten; the run completed successfully.
- The first temporary native profile used a descriptive `profile` value that the CLI correctly rejected. Keeping the supported profile value `default` while disabling the two analyzer flags in the JSON file resolved the issue.
- A recursive `rg -l` search across the large GTA5 Markdown report directory exceeded its 10-second output window and returned incomplete results. The incomplete output was discarded; subsequent analysis read only the specific reports needed.
- The full-profile oracle cannot be used to label every reduced-profile body difference a native bug. The paired fixture demonstrated that switch recovery alone changes an already-shared function body even when the discovered function count is identical.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Focused shared analyzer build and tests | `services/analyzers/shared/build.bat --test` | Passed 1/1 CTest executable; test time 5.66 s, wrapper time approximately 56 s (from the prior validation in this task). |
| Ghidra reduced-profile fixture | `scripts/run_ghidra_python.bat tests/ghidra_analysis_oracle/data/run_ghidra.py --input services/analyzers/decompiler_switch_analysis/tests/data/test_decompiler_switch_analysis.exe --output-dir build/analyzer_cli_results/switch_fixture_ghidra_default_without_aif_switch --analyzers default --exclude-analyzers "Aggressive Instruction Finder,Decompiler Switch Analysis"` | Passed; 3 functions exported; 3.90 s Ghidra auto-analysis, 0.52 s report generation, 22.6 s wall time. |
| Ghidra full-profile fixture | Same command without `--exclude-analyzers` | Passed; 3 functions exported; 2.65 s Ghidra auto-analysis, 0.35 s report generation, 13.3 s wall time. The switch function body expanded from two disjoint ranges to one range containing all cases. |
| Native reduced profile vs matching Ghidra oracle | `build/analyzer_cli.exe --exe services/analyzers/decompiler_switch_analysis/tests/data/test_decompiler_switch_analysis.exe --config build/analyzer_cli_results/switch_fixture_native_default_without_aif_switch.json --oracle build/analyzer_cli_results/switch_fixture_ghidra_default_without_aif_switch/functions.json --no-telemetry` | Passed; 3/3 exact functions, 0 body mismatches, 0 oracle errors; 1.009 s wall time. |
| Native reduced profile vs full-profile Ghidra oracle | Same native command with `switch_fixture_ghidra_default_with_aif_switch/functions.json` | Completed with one tolerated body mismatch at `0x140001000`; 2/3 exact, 1 body mismatch, 1 error; 1.005 s wall time. The boundary evidence points at the computed jump-table case block. |
| Full GTA5 default run excluding AIF and Decompiler Switch | [`gta5_default_without_aif_switch_ram_output_fix_unbounded_events_summary.json`](../build/analyzer_cli_results/gta5_default_without_aif_switch_ram_output_fix_unbounded_events_summary.json) | Completed in 8:34.936; 145,364 exact functions, 974 body mismatches, 23,146 missing/pending functions, 2 no-return mismatches, and 24,153 total oracle errors. Compared with the preceding full run, body mismatches fell from 1,004 to 974; no new body-mismatch addresses were observed. |

### Performance and Process Reflection

- This continuation ran from 20:24:22 UTC to approximately 20:34:39 UTC, about 10 minutes 17 seconds. Roughly 7 minutes went to report/source inspection and discrepancy classification; Ghidra validation consumed 35.9 seconds of wall time across two runs, native fixture validation consumed about 2 seconds, and the remaining time was tool output review and report maintenance. The source-level Ghidra reads generally completed in under one second.
- The two Ghidra runs were intentionally limited to a three-function fixture instead of rerunning the 160K-function GTA5 target; this directly tests the suspected analyzer-set effect with substantially faster feedback. The large GTA5 run referenced above was already completed before this continuation and took 8:34.936.
- Failed command attempts were short: the malformed Ghidra batch argument took about 0.7 s, the unsupported custom profile took about 0.7 s, and the initial PowerShell interpolation error took under one second. Each was corrected without repeating an expensive validation. The recursive report search hit the 10-second command window and was replaced with targeted reads.
- No agents, worktree conflicts, blocked files, duplicated edits, or additional builds occurred in this continuation. A future comparison can be faster by first generating a matching-profile Ghidra oracle for a small fixture and treating the all-analyzer GTA5 report as a secondary reference only.

### Final Outcome

- The memory-write-before-tail-JMP thunk bug is fixed and the full default GTA5 run reduced body-range mismatches by 30. A small paired-profile switch fixture confirms that the remaining switch-body delta is caused by the intentionally excluded Decompiler Switch Analysis, not by the native reduced-profile body walker.
- The 974 GTA5 body mismatches remain under investigation. Most extra-native coverage aligns with entry addresses that exist in the all-analyzer oracle, while the 55 missing-byte cases include switch-dispatch gaps and Shared Return ownership differences. The next safe step is to test those Shared Return cases against a matching reduced-profile Ghidra reference before modifying analyzer behavior. No commit has been made.

## Profile-Matched GTA5 Oracle Follow-Up (2026-10-17)

### Task Statement

Continue reducing the GTA5 oracle discrepancies. The native run intentionally excludes `Aggressive Instruction Finder` and `Decompiler Switch Analysis`, while the existing GTA5 oracle includes both. Treat the smaller native function set as expected; focus on body ranges and other properties of functions shared by both runs. Inspect reported function evidence, reproduce confirmed behavior on small fixtures where practical, and continue fixing demonstrated implementation defects.

### Execution Timeline

- 2026-10-17: Rechecked the latest native default summary after the thunk-body correction. The completed run has 145,365 exact functions, 973 body-range mismatches, 23,147 oracle functions missing from this reduced profile, and two no-return mismatches. This removes one body-range discrepancy versus the previous run (974) without introducing a new oracle error.
- 2026-10-17: Began generating a GTA5 Ghidra oracle with the matching default analyzer set, excluding AIF and Decompiler Switch Analysis. The first wrapper invocation passed `--max-functions 1` but the batch wrapper did not forward its value; it failed in 0.98 seconds. Retried without the optional limit, which uses the script's default small Markdown sample while still exporting compact JSON for every function.
- 2026-10-17: At the latest checkpoint, the matching-profile PyGhidra analysis remained CPU-active with about 2.9 GB working set; no auto-analysis completion/export output had appeared yet. Startup produced only Java dependency deprecation warnings.
- 2026-10-17: Checked the two no-return mismatches against the existing oracle reports. The GTA5 native summary records zero imported PDB symbols, and a direct PE header read found no export directory, ruling out the initial PDB/export explanation for these names. `abort` is in Ghidra's PE no-return name catalog; `__report_gsfailure` has an `INT 0x29` termination path and a reachable `RET`. Native Function ID applies function names through `set_function_name()` and emits `function_changed`, while the Known no-return analyzer does not subscribe to late function-name changes. This is a concrete candidate for `abort`; the `__report_gsfailure` reason remains unconfirmed.
- 2026-10-17: Added a dedicated `function_name_changed` event, emitted only when the primary function name/source changes, and subscribed the Known no-return analyzer to that event. The analyzer now checks only affected entries and lazily indexes references only if a catalog match changes no-return state; an initial memory pass still checks already-populated functions and PE symbols. Added a regression where Function ID renames `returning_control` to `abort` after the initial pass.
- 2026-10-17: Focused build/test passed with `services/analyzers/non_returning_functions/build.bat --test`; 118 build steps took about 52.7 seconds and the CTest executable passed 1/1 (0.90 seconds). Matching-profile Ghidra remained CPU-active after the build.
- 2026-10-17: Strengthened the new regression to assert that `AnalysisContext::set_function_name()` emits the dedicated event, then reran the focused command. Its five incremental Ninja steps took 12.2 seconds; CTest passed 1/1 in 0.84 seconds.
- 2026-10-17: Discovered that the first purported profile-matched Ghidra run was still broader than the native profile: `run_ghidra.py --analyzers default` explicitly enables every name in its `WANTED_ANALYZERS` registry, while the native GTA5 JSON disables additional analyzers such as Function Start Search After Code/Data, PDB, and Decompiler Parameter ID. Stopped that run after about 24 minutes, before export, to avoid treating its output as a valid comparison.
- 2026-10-17: Rebuilt the updated analyzer CLI with `build.bat analyzer_cli`; the incremental build completed successfully in about 42 seconds. Restarted Ghidra with an explicit list matching the native config's enabled analyzer set.
- 2026-10-16 22:25 UTC: The explicit-list Ghidra run completed with 157,965 functions after analysis (85,231 before), 21 of 22 requested analyzers enabled; this Ghidra installation did not provide Constant Propagation. Ghidra auto-analysis took 1,074.97 seconds and report export about 132 seconds.
- 2026-10-16 22:36 UTC: The native pass against that oracle completed in 423.816 seconds with 145,377 exact functions, 11,630 missing functions, 958 body mismatches, one no-return mismatch, and 12,622 total errors.
- 2026-10-16 22:44 UTC: Source comparison identified the Function Start Search corpus regression: the native phase skipped ordinary patterns whenever any pre-search candidate existed, although Ghidra always runs a separate ordinary search. The PE loader's x64 Windows compiler selection also has no pre-pattern corpus, but native was loading unrelated x86/GCC pre-patterns.
- 2026-10-16 22:45 UTC: Restricted pre/ordinary XML selection to the current PE Windows compiler and architecture, made the ordinary scan unconditional, and pre-seeded a prior-phase candidate in the existing x64 fixture regression. Focused build/test passed in 24.6 seconds; the analyzer CLI rebuilt in 9.0 seconds.
- 2026-10-16 22:48–22:55 UTC: The unbounded corrective GTA5 native pass completed in 429.940 seconds. It exactly reproduced the previous profile-matched baseline: 145,377 exact, 11,630 missing, 958 body-range mismatches, one no-return mismatch, and 12,622 total errors. The ordinary Function Start Search still had 5,303 candidates and created 20 functions; therefore the pre-search issue was a genuine edge case but not a cause of this binary's large mismatch count.
- 2026-10-16 22:56 UTC: Ran only Ghidra `Function Start Search` in analysis-only mode. Starting from 85,231 local functions, Ghidra produced 85,257 (+26) in 30.34 seconds, close to native's +20 and confirming that this analyzer does not account for the 11,630-function gap.
- 2026-10-16 22:57 UTC: Started a focused Ghidra pass with `Disassemble Entry Points` and `Subroutine References` only to measure how many functions these two stages add to the imported program.

### Implementation Details

- The thunk-body correction from the previous tranche reduced one body mismatch on the broader oracle. The matching-profile native baseline is now measured separately: 145,377 exact functions, 11,630 missing entries, 958 body-range mismatches, one no-return mismatch, and 12,622 total errors. The late-function-name event was added so Known No-Return can revisit Function ID renames without subscribing to the high-volume generic `function_changed` event.
- The first oracle attempt was stopped because the script's `default` selection enables its full `WANTED_ANALYZERS` list, which did not match the native configuration. The replacement run uses the exact analyzer names whose native GTA5 config values are `true`; only this explicit-list run will be used for differential counts.
- The existing full-profile comparison indicates that most extra native ranges are at addresses that are functions in the full oracle, while some missing bytes occur after computed jumps. Both patterns can be explained by the two analyzers intentionally absent from the native default run; they are not sufficient evidence for a native defect by themselves.
- The matching-profile oracle is stored under [`build/analyzer_cli_results/gta5_ghidra_default_without_aif_switch`](../build/analyzer_cli_results/gta5_ghidra_default_without_aif_switch). The source used is [`run_ghidra.py`](../tests/ghidra_analysis_oracle/data/run_ghidra.py). The current corrective pass changes Function Start corpus selection and search scheduling based on direct Java-source comparison.

### Problems and Resolutions

- `run_ghidra.py --max-functions 1` was rejected with “expected one argument” even though the command line included a value. This is a batch-wrapper argument-forwarding limitation also seen in earlier fixture work; omitting the optional argument restores the script's default small Markdown export while keeping the full compact JSON export enabled.
- The previous all-analyzer GTA5 oracle cannot determine native correctness for the reduced profile because its function set and bodies include AIF and switch-analysis results. A 21/22-analyzer profile-matched oracle now exists; Constant Propagation is the sole unavailable Ghidra analyzer.
- A preliminary PDB-name hypothesis for no-return deltas was disproved by `pdb_symbols: 0` in the native result and the absence of a PE export directory. The analyzer event path suggests late function naming is more plausible for `abort`, but a matching-profile rerun is needed before treating it as a confirmed discrepancy.
- Generic `function_changed` was deliberately not used for the late-name recheck because it also fires for body, signature, and no-return mutations. A dedicated name event keeps this correction from waking the name analyzer on every function-body update.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Latest native GTA5 default run | [`gta5_default_without_aif_switch_nop_jmp_fix_summary.json`](../build/analyzer_cli_results/gta5_default_without_aif_switch_nop_jmp_fix_summary.json) | Completed; 145,365 exact, 973 body-range mismatches, 23,147 profile-missing oracle functions, two no-return mismatches, 24,152 total oracle errors. |
| Profile-matched Ghidra oracle | [`functions.json`](../build/analyzer_cli_results/gta5_ghidra_default_without_aif_switch/functions.json) | Completed; 157,965 functions after analysis, 85,231 before; 21/22 requested analyzers available. Auto-analysis 1,074.97 s, report export about 132 s. |
| Native matched-profile baseline | [`gta5_default_exact_ghidra_profile_summary.json`](../build/analyzer_cli_results/gta5_default_exact_ghidra_profile_summary.json) | Completed in 423.816 s; 145,377 exact, 11,630 missing, 958 body mismatches, 1 no-return mismatch, 12,622 total errors. |
| Native post-Function-Start-correction pass | [`gta5_fss_corpus_fix_summary.json`](../build/analyzer_cli_results/gta5_fss_corpus_fix_summary.json) and [`gta5_fss_corpus_fix_progress.json`](../build/analyzer_cli_results/gta5_fss_corpus_fix_progress.json) | Completed in 429.940 s with the same counts as the baseline; final progress and summary agree. Function Start Search recorded 5,303 candidates and 20 new functions. |
| Ghidra Function Start Search isolated | `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py --input <local GTA5.exe> --output-dir build\\analyzer_cli_results\\gta5_fss_only --analyzers "Function Start Search" --analysis-only` | Completed in 30.34 s; function count 85,231 to 85,257 (+26). |
| Focused late-name regression | `services\\analyzers\\non_returning_functions\\build.bat --test` | Passed after 118 incremental build steps (52.7 s wrapper); 1/1 CTest executable passed in 0.90 s. |
| Function Start Search regression | `services\\analyzers\\function_start_search\\build.bat --test` | Passed; focused build and 1/1 CTest target completed in 24.6 s. The fixture seeds a previous-phase candidate before asserting both ordinary x64 pattern matches. |
| Analyzer CLI rebuild | `build.bat analyzer_cli` | Passed; incremental build completed in approximately 9.0 seconds. |
| Corrective GTA5 run | `analyzer_cli.exe --exe <local GTA5.exe> --config build/analyzer_cli_results/gta5_default_without_aif_switch_nop_jmp_fix.json --oracle build/analyzer_cli_results/gta5_ghidra_default_without_aif_switch/functions.json --allowed-errors 50000 --no-time-limit --no-telemetry` | Completed in 429.940 s; exactly reproduced the 12,622-error matched-profile baseline. |
| Focused Ghidra call-discovery run | `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py --input <local GTA5.exe> --output-dir build\\analyzer_cli_results\\gta5_subroutine_only --analyzers "Disassemble Entry Points,Subroutine References" --analysis-only` | Running at report update; no outcome yet. |

### Performance and Process Reflection

- This follow-up has spent about 27 minutes on Ghidra/native validation and focused code work: the first incorrect-profile Ghidra run consumed about 24 minutes before being stopped, the matching-profile run took about 20 minutes 50 seconds wall time, the native matched-profile baseline took 423.816 seconds, and the corrective native pass took 429.940 seconds. The isolated Ghidra Function Start pass took 30.34 seconds; the Disassemble+Subroutine-only pass is active. The late-name focused test runs took 52.7 seconds and 12.2 seconds; the Function Start Search focused test took 24.6 seconds; analyzer CLI rebuilds took about 42 seconds before this continuation and 9 seconds after it. The first `build.bat analyzer_cli` PowerShell invocation failed immediately because it omitted `.`; retry with `.+\\build.bat` succeeded. One custom Python f-string command failed in under one second due PowerShell quote handling and was replaced by a simpler diagnostic. No agent or worktree conflicts occurred.
- The failed argument-forwarding attempt took under one second and was not repeated as an expensive run. No agents, worktree conflicts, or source edits occurred in this checkpoint. Once the oracle exists, a single native verification pass should provide a focused comparison against the corrected profile.

### Final Outcome

- The matched-profile native baseline completed in 423.816 seconds and the corrective rerun in 429.940 seconds; both reported 145,377 exact functions, 11,630 missing entries, 958 body-range mismatches, one no-return mismatch, and 12,622 total errors. The Ghidra run enabled 21 of the 22 requested native analyzers; this installed Ghidra build did not provide `Constant Propagation`.
- Native error evidence exposed a likely major Function Start Search regression: the native ordinary phase skipped the ordinary x64 Windows corpus whenever the earlier candidate map was nonempty. The GTA5 run had 5,303 pre-search candidates, while Ghidra's `prepatternconstraints.xml` selects no pre-pattern file for x64 Windows. The main Java analyzer always initializes and runs its own pattern searcher regardless of prior candidates.
- Fixed corpus selection to match the current PE loader's Windows compiler specification and changed the ordinary phase to always scan its own corpus. Added a regression that pre-seeds a harmless earlier-phase candidate, proving that it cannot suppress the two Ghidra-confirmed x64 pattern matches.
- Focused validation passed: `services\\analyzers\\function_start_search\\build.bat --test` completed in 24.6 seconds and passed its single CTest target. `build.bat analyzer_cli` rebuilt the differential runner in 9.0 seconds. The new unbounded native verification completed with unchanged GTA5 mismatch counts; an isolated Ghidra FSS run created 26 functions, compared with 20 in native, so FSS is not the primary gap source.
- The incorrect wrapper invocation `build.bat analyzer_cli` failed in PowerShell after 0.25 seconds because the current directory is not searched for commands; the corrected invocation was `.+\\build.bat analyzer_cli` and succeeded. The corrected FSS behavior is regression-tested but did not change GTA5 results; the main discrepancy sources remain to be isolated.

### Subsequent Investigation Checkpoint (2026-10-16 23:20 UTC)

#### Execution Timeline

- 2026-10-16 22:59 UTC: A Ghidra analysis-only pass with `Disassemble Entry Points` and `Subroutine References` completed in 169.57 seconds, producing 98,773 functions from 85,231 (+13,542). This is a stage-specific measurement, not a full-profile differential.
- 2026-10-16 23:02 UTC: A Ghidra analysis-only pass with `Disassemble Entry Points` and `Shared Return Calls` completed in 243.23 seconds, producing 138,737 functions from 85,231 (+53,506).
- 2026-10-16 23:05 UTC: Compared the native contiguous-target guard with `SharedReturnAnalysisCmd.createFunction()` and initially suspected that the native predecessor-fallthrough guard was stricter. Reading the complete Java method showed `checkIfCouldHaveFallThruTo()` already rejects undecoded targets, terminal targets, and targets reached by an existing predecessor fallthrough. The suspected behavior difference was disproved.
- 2026-10-16 23:10 UTC: Extended the Shared Return PE fixture with a real executable NOP predecessor and a separate one-byte terminal target. The first raw C++ data attempt caused `LNK4078` and did not produce adjacent sections; replacing it with an aligned MASM code subsection built successfully. The Ghidra harness confirmed the NOP target's predecessor falls through and the second target has no fall-from relation.
- 2026-10-16 23:17 UTC: The Ghidra fixture run correctly left the NOP target uncreated but also left the terminal target uncreated. This initially looked like a contradiction until the remaining Java lines were read: Ghidra explicitly defers terminal instructions even when no current predecessor falls through. The native terminal guard was restored and the fixture assertion changed to match the original Java behavior.

#### Implementation Details

- No GTA5 correctness defect was established in this Shared Return guard. The native behavior is intended to match Ghidra for all three guard cases. The attempted temporary removal was reverted before any GTA5 comparison, and the test now asserts the Java behavior.
- Added a focused regression pair in [`shared_return_calls_tests.cppm`](../services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm): a decoded predecessor that falls through must block the candidate, and a terminal target must also be deferred even without a predecessor fallthrough.
- Expanded [`test_shared_return_calls.cpp`](../services/analyzers/shared_return_calls/tests/data/test_shared_return_calls.cpp), [`shared_return_gap_prefix.asm`](../services/analyzers/shared_return_calls/tests/data/shared_return_gap_prefix.asm), and [`run_ghidra.py`](../services/analyzers/shared_return_calls/tests/data/run_ghidra.py) so a real PE/Ghidra fixture validates both cases and reports predecessor, flow, and terminal-state evidence.
- Updated [`README.md`](../services/analyzers/shared_return_calls/README.md), [`GHIDRA_PORT.md`](../services/analyzers/shared_return_calls/GHIDRA_PORT.md), and the fixture README to document the confirmed Java rule. The matching-profile GTA5 baseline remains 145,377 exact functions, 11,630 missing, 958 body mismatches, one no-return mismatch, and 12,622 total errors; this tranche has not reduced those counts.

#### Problems and Resolutions

- The first C++ prefix-byte fixture built two incompatible `.gaptext` contributions and emitted `LNK4078`; Ghidra then showed the target still at the section start. Replaced the mixed data/code contributions with an aligned MASM executable subsection, which placed the target exactly 16 bytes after the section start and made its predecessor a decoded NOP.
- A Ghidra fixture assertion expected a terminal target without a predecessor to be created. The failure exposed the Java `instr.getFlowType() == RefType.TERMINATOR` guard. Corrected the hypothesis, restored that guard in native code, and changed both native and Ghidra fixture expectations to verify the target remains absent.
- The Shared Return fixture build was first invoked from the repository root and failed because `build.bat` expects its own directory as the working directory; rerunning from `services/analyzers/shared_return_calls/tests/data` succeeded.

#### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Ghidra `Disassemble Entry Points` + `Subroutine References` | `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py --input <GTA5.exe> --output-dir build\\analyzer_cli_results\\gta5_subroutine_only --analyzers "Disassemble Entry Points,Subroutine References" --analysis-only` | Completed in 169.57 s; 85,231 to 98,773 functions (+13,542). |
| Ghidra `Disassemble Entry Points` + `Shared Return Calls` | Same wrapper with `--analyzers "Disassemble Entry Points,Shared Return Calls"` and `--analysis-only` | Completed in 243.23 s; 85,231 to 138,737 functions (+53,506). |
| Intermediate Shared Return focused test | `services\\analyzers\\shared_return_calls\\build.bat --test` | Passed in 25.28 s before the Java terminal check was restored; this run is superseded and must be repeated against the final behavior. |
| Fixture build from repository root | `services\\analyzers\\shared_return_calls\\tests\\data\\build.bat` | Failed in 1.59 s because the script uses its current directory for source paths; corrected by running `build.bat` from the fixture directory. |
| Fixture build after MASM correction | `build.bat` from `services\\analyzers\\shared_return_calls\\tests\\data` | Passed in 2.15 s without linker warnings; produced the executable NOP-prefix and terminal-target PE. |
| Ghidra fixture with first raw C++ prefix attempt | `scripts\\run_ghidra_python.bat services\\analyzers\\shared_return_calls\\tests\\data\\run_ghidra.py` | Failed in 15.32 s because the linker did not place the prefix adjacent to the target. |
| Ghidra fixture with aligned MASM prefix and terminal candidate | Same wrapper command | Failed after about 81 s because the fixture expected Ghidra to create a terminal target. Diagnostics confirmed a predecessor fallthrough for the first target and no fall-from relation plus `RET` flow for the second; source inspection confirmed Java defers both. The assertion is corrected; rerun pending. |

#### Performance and Process Reflection

- This checkpoint spans about 23 minutes of wall time. The two GTA5 isolated Ghidra measurements consumed 169.57 s and 243.23 s. Shared Return fixture builds took 1.59 s (failed wrong directory), 2.15 s (successful MASM build), and about 32.1 s (build with the added terminal source). Ghidra fixture runs took 15.32 s (failed adjacency assertion) and about 81 s (failed terminal expectation). One focused analyzer test command took 25.28 s, but it predates restoration of the final guard and is not accepted as final validation. Most remaining time was spent reading Ghidra source and analyzing fixture layout; no agents or worktree conflicts occurred.
- Full GTA5 reanalysis was intentionally not repeated while the candidate issue was being disproved. The next checks are the corrected focused Shared Return tests and final Ghidra fixture; only a confirmed behavioral correction will justify another multi-minute GTA5 differential run.

#### Final Outcome

- No additional GTA5 mismatch has been fixed in this checkpoint. The Shared Return predecessor-fallthrough and terminal-target checks were already part of the correct Ghidra contract; the fixture now protects them against future parity regressions.
- The matching-profile discrepancy baseline remains unchanged. Continue investigating the 11,630 missing entries and 958 body-range mismatches using oracle function evidence and Ghidra source, then run full backend tests and commit only after a demonstrated correction reduces the matched-profile deltas.

## Body-Mismatch Classification and Fixture Checkpoint (2026-10-16 23:29 UTC)

### Execution Timeline

- 2026-10-16 23:21 UTC: Rechecked the full Ghidra `SharedReturnAnalysisCmd.createFunction()` path and corrected the fixture expectation to reject a terminal target even when no decoded predecessor falls through to it.
- 2026-10-16 23:22 UTC: The first focused Shared Return build failed in about 3 seconds because the restored fallthrough counter was not declared in `ContiguousTargetFilterCounts`; the missing member also caused a cascading format-string diagnostic. Added the documented field and rebuilt.
- 2026-10-16 23:22 UTC: `shared_return_calls/build.bat --test` passed in 24.9 seconds, including CTest's 0.83-second test executable. The Ghidra PE fixture passed in 11.8 seconds and confirmed both Java guards.
- 2026-10-16 23:25 UTC: `shared/build.bat --test` passed in 18.6 seconds, with the function-body test executable taking 5.69 seconds.
- 2026-10-16 23:29 UTC: Rebuilt `analyzer_cli` successfully in 13.8 seconds. Preparing a fresh full GTA5 pass to validate the existing deferred body-repair changes against the exact no-AIF/no-switch oracle.

### Implementation Details

- The successful Shared Return fixture now asserts that Java and native both reject a contiguous candidate when its target has a decoded fallthrough predecessor and when the target itself is terminal. The latest test artifacts are [`shared_return_calls_tests.cppm`](../services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm), [`run_ghidra.py`](../services/analyzers/shared_return_calls/tests/data/run_ghidra.py), and [`test_shared_return_calls.md`](../services/analyzers/shared_return_calls/tests/data/test_shared_return_calls.md).
- Reclassified the matched-profile summary's 958 body mismatches by interval shape: 905 are purely extra native coverage, 34 are purely missing native coverage, one contains both, and 18 have no fully extra or missing interval under whole-range comparison. Across the 1,118 extra native ranges, 1,076 begin at an oracle function entry that the native run did not discover (827 oracle thunks and 249 ordinary entries); 42 do not begin at an oracle entry. This shows most extra-body reports are function-boundary consequences and should be paired with the missing-entry investigation.
- The missing-function inventory contains 9,607 ordinary functions and 2,023 thunks; 1,866 of the missing thunks have a single instruction. Six body diagnostics identify an already-decoded next instruction after a fallthrough boundary. The deferred endpoint index and completed-flow body repair in [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) is the current hypothesis for those cases and was not present in the baseline run; the full differential is required before claiming any count reduction.

### Problems and Resolutions

- The first Shared Return build exposed an incomplete restoration after matching the terminal-target rule to Ghidra: a diagnostic counter referenced a field removed during the investigation. Adding the field restored compilation; the focused native and Ghidra fixture checks both pass.
- The full-oracle Markdown report under the main checkout records a different analyzer set and must not be used as the expected body for this comparison. The current matched-profile oracle is the generated `gta5_ghidra_default_without_aif_switch/functions.json`; its summary states the expected no-AIF/no-switch body intervals. Counts in this checkpoint use only that matched pair.
- No GTA5 mismatch reduction is claimed yet. The body-repair implementation is being validated with a fresh run before making any correctness claim.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Final Shared Return native tests | `services\analyzers\shared_return_calls\build.bat --test` | Passed; 1/1 CTest target, 0.83 seconds test time, 24.9 seconds wrapper time after one compile-failure retry. |
| Final Shared Return Ghidra fixture | `scripts\run_ghidra_python.bat services\analyzers\shared_return_calls\tests\data\run_ghidra.py` | Passed; both test targets remained absent as Java requires; 11.8 seconds wall time. |
| Shared body repair tests | `services\analyzers\shared\build.bat --test` | Passed; 1/1 CTest target, 5.69 seconds test time, 18.6 seconds wrapper time. |
| Analyzer CLI | `build.bat analyzer_cli` | Passed; incremental build completed in 13.8 seconds. |
| Matched-profile GTA5 differential after body repair | Not yet run | Pending; required to establish whether the six stale-boundary cases change and to refresh the discrepancy counts. |

### Performance and Process Reflection

- This checkpoint covered roughly 9 minutes of wall time from the prior checkpoint. About 2 minutes were spent on fixture/compiler feedback, focused native validation consumed 24.9 seconds and 18.6 seconds, the Ghidra fixture consumed 11.8 seconds, and the CLI build consumed 13.8 seconds. JSON classification scripts completed in about 1.5 seconds each; one first version was interrupted after an accidentally quadratic interval scan and replaced by an indexed count-only script.
- The CLI build was run once after the focused shared-library changes and was incremental. No full backend tests have been run because the GTA5 correctness comparison remains open. No agent, worktree conflict, or duplicated implementation work occurred.

### Final Outcome

- The matched-profile baseline is still 145,377 exact functions, 11,630 missing entries, 958 body-range mismatches, one no-return mismatch, and 12,622 total diagnostics. No GTA5 function has yet been proven corrected by the latest body-repair hypothesis.
- Shared Return Java/native parity for the tested fallthrough and terminal guards is now verified. Continue with the full matched-profile GTA5 run, then attack the verified remaining differences rather than count expected all-analyzer functions as native defects.

## Full-Run Checkpoint: Deferred Body Repair Did Not Change Final Oracle Delta (2026-10-16 23:42 UTC)

### Execution Timeline

- 2026-10-16 23:38 UTC: the matched-profile GTA5 run completed after 482.8 seconds of analyzer work (515.8 seconds total CLI time). The run used the no-AIF/no-switch Ghidra oracle, an unlimited time setting, and a 50,000-error allowance.
- 2026-10-16 23:39-23:42 UTC: compared the final report against both the prior exact-profile baseline and the live progress counters. The full report has exactly the same ordered oracle diagnostics as the baseline; the temporary live count of six body mismatches did not survive final reconciliation.

### Implementation Details

- The validation artifact is [`gta5_default_body_repair_validation_20261016_summary.json`](../build/analyzer_cli_results/gta5_default_body_repair_validation_20261016_summary.json); progress history is [`gta5_default_body_repair_validation_20261016_progress.json`](../build/analyzer_cli_results/gta5_default_body_repair_validation_20261016_progress.json). The final discrepancy counts remain 145,377 exact functions, 11,630 missing functions, 958 body-range mismatches, one no-return mismatch, and 12,622 total errors.
- A direct comparison found identical final diagnostic arrays and identical ordered body-mismatch digest (`6bd0c64173f3494edbab741d807728753cafeb8b2493918750b9327b88b1a0b2`). Therefore the intermediate six-body view is a progress-accounting artifact or incomplete snapshot, not a persistent correction.
- No new GTA5 fix is claimed from this run. The existing deferred body-repair implementation and the Shared Return guard tests remain useful coverage, but neither reduced the final matched-profile mismatch count in this validation.

### Problems and Resolutions

- **Symptom:** the real-time progress view fell from the baseline 958 body mismatches to six, while the completed summary returned to 958.
- **Root cause:** not established yet. The final diagnostic payload is identical to baseline, so the live count must not be treated as an oracle fix. Next work is to inspect how function-entry candidate creation and the final report snapshot interact, and to target concrete missing function/thunk entries rather than the transient count.
- **Resolution:** recorded the final report as authoritative and resumed investigation from the exact matched-profile oracle. No baseline artifacts were modified.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Full native GTA5 matched-profile run | `analyzer_cli.exe --exe GTA5.exe --config gta5_default_without_aif_switch_nop_jmp_fix.json --oracle gta5_ghidra_default_without_aif_switch/functions.json --allowed-errors 50000 --no-time-limit --no-telemetry --no-dashboard` | Completed successfully; 482.8 s analysis, 515.8 s CLI total. |
| Final oracle count | Run summary JSON | 145,377 exact; 11,630 missing; 958 body mismatches; 1 no-return mismatch; 12,622 total errors. |
| Final diagnostic identity | Local comparison script over baseline and new run | Ordered diagnostics identical; body-diagnostic SHA-256 identical. |

### Performance and Process Reflection

- This checkpoint took about 4 minutes of wall time from the preceding progress update. The full analyzer run consumed 482.8 seconds in the prior execution window; comparison and report inspection took under 30 seconds. The run was not repeated after the final report was confirmed.
- The full run was justified because the user asked to continue until discrepancies are fixed and a full differential is required to establish whether deferred repair changed final results. The live progress counter was insufficient evidence and is no longer used for correctness claims.
- No agents or worktree conflicts occurred. The next iteration will use a narrow mismatch cluster and focused fixtures before spending another full-run interval.

### Final Outcome

- The latest full run does not reduce the oracle discrepancy. The confirmed state is still 145,377 exact functions and 12,622 diagnostics against the matched no-AIF/no-switch profile.
- Continue by tracing why native creation misses oracle thunk and ordinary entry points and why 1,118 extra ranges often correspond to those missed entries. Do not run the broad backend suite or commit until a full matched-profile result demonstrates a real reduction.

## Profile-Matched Ghidra Runtime Telemetry Checkpoint (2026-10-17 00:23 UTC)

### Execution Timeline

- 2026-10-17 00:08-00:10 UTC (approximate): completed an exact Ghidra 12.1.3 source build for `Base`, `BytePatterns`, `MicrosoftCodeAnalyzer`, `MicrosoftDemangler`, `FunctionID`, and `x86`, using `gradlew --configure-on-demand`; Gradle reported 54 tasks executed and `BUILD SUCCESSFUL` in 2 minutes. This source commit is the oracle revision `8b4c91d4d5bd1549622bfbade0df199585b98365`, with the two analyzer telemetry commits applied in a temporary Ghidra worktree.
- 2026-10-17 00:12 UTC: temporarily installed those module JARs and the OpenTelemetry runtime libraries into the matching Ghidra 12.1.3 installation. Backups and a restoration manifest are under the ignored build directory `build/analyzer_cli_results/ghidra_1213_otel_install_backup_20261017_0012`.
- 2026-10-17 00:14 UTC: ran the integration fixture through `scripts/run_ghidra_python.bat` with the exact 21-analyzer set. Ghidra reported 254 functions before analysis, 342 afterward, and 6.38 seconds inside `project.analyze()`; the complete pipeline through report artifacts took 32.35 seconds.
- 2026-10-17 00:16 UTC: added a temporary telemetry attribute containing effective scheduler names, rebuilt only `:Base:jar` (16.6 seconds), and verified the exact set on the fixture. The summary exposed 21 unique requested analyzer names; the manager counted 25 enabled scheduler entries because four names are registered in multiple task queues.
- 2026-10-17 00:18 UTC: started full GTA5 Ghidra 12.1.3 `analysis-only` with the matched 21 analyzers, a 50-minute watchdog, and a unique OTLP service/run identity. It is still running at this checkpoint.
- 2026-10-17 00:22 UTC: Grafana Loki and Tempo showed the first completed stages. The initial function inventory was 85,231; `Non-Returning Functions - Known` added one; `Disassemble Entry Points` then added 3,107 functions and 6,187,555 instructions in 205.58 seconds. Later snapshots reached 89,096 functions. These are live stage measurements, not the final inventory.

### Implementation Details

- No native C++ behavior has been changed in this checkpoint. Runtime instrumentation was added only in the temporary Ghidra worktree to record the effective enabled scheduler names on `analysis.legacy_profile`; the build/source changes are not part of the C++ task worktree or a commit.
- Confirmed the run is using the same oracle revision, Ghidra 12.1.3, and the exact 21 unique analyzer names recorded in the no-AIF/no-switch oracle. A count of 25 means scheduler registrations, not 25 different analyzers. The run uses `--analysis-only`, so it avoids regenerating all per-function Markdown while still exporting per-call counts and timings.
- The trace now records per-call input addresses/ranges, analyzer duration, and before/after function, instruction, and defined-data counts. In the fixture, the root recorded 249 analyzer invocations, 394 algorithm-stage spans, and zero errors; its 6.37-second span agrees with the 6.38-second script measurement.
- Started a source-level comparison of Ghidra `EntryPointAnalyzer.java`, `FindNoReturnFunctionsAnalyzer.java`, and `Disassembler.java` against native [`disassemble_entry_points.cppm`](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm), [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm), and [`non_returning_functions.cppm`](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm). The first concrete body case examined is `0x1400066B0`: the old native report excludes `0x140006B78`, while Ghidra's [`FUN_1400066B0.md`](../../../tests/ghidra_analysis_oracle/data/report/gta5/FUN_1400066B0.md) reports a continuous body through `0x140006B94`. The instruction at `0x140006B72` is an indirect call whose stored return address is `0x140006B78`; the exact cause (no-return state, listing/body construction, or flow timing) is still unconfirmed.
- The old matched-profile native baseline remains 145,377 exact functions, 11,630 missing entries, 958 body mismatches, one no-return mismatch, 33 unexpected entries, and 12,622 total diagnostics. No GTA5 mismatch reduction is claimed yet.

### Problems and Resolutions

- **Dependency cache path error:** the first temporary installer preparation looked for Gradle artifacts under nested group folders and failed in about 1.4 seconds before touching the Ghidra installation. Gradle uses dotted group names; correcting that path allowed all 22 module/dependency artifacts to be installed with a backup.
- **Temporary launcher quoting error:** one profile-check batch launcher split the Ghidra install path and exited before starting analysis. Rewriting the batch content with fixed quoted lines resolved it; the subsequent profile check passed with `GHIDRA_RUN_EXIT=0`.
- **Initial smoke status reporting:** the first fixture launcher completed analysis and wrote both output files, but PowerShell reported a blank `Process.ExitCode`. The next launcher wrote an explicit exit-code marker and verified it, so this was a harness-status issue, not an analyzer failure.
- **Grafana query shape:** TraceQL search by service name returned no trace, but Loki contained the run and a trace ID. Direct Tempo lookup by that ID returned the complete fixture trace; use Loki metadata plus direct trace lookup for this Ghidra service.
- The first body-range hypothesis is not yet a root cause. Ghidra's own `FindNoReturnFunctionsAnalyzer` also recognizes x86 `INT3` after a call, so the existence of a post-call trap alone does not prove a port difference. Compare the full run's target identity, evidence threshold, and flow-override timing before editing native semantics.

### Validation

| Check | Command / evidence | Result |
| --- | --- | --- |
| Exact Ghidra 12.1.3 analyzer-module build | `gradlew --configure-on-demand :Base:jar :BytePatterns:jar :MicrosoftCodeAnalyzer:jar :MicrosoftDemangler:jar :FunctionID:jar :x86:jar` | Passed; 54 tasks, 2 minutes. |
| Ghidra integration fixture and export | `scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input services\analyzers\tests\data\test_analyzers_integration.exe --output-dir build\analyzer_cli_results\ghidra_1213_otel_fixture_smoke_output --max-functions 1 --analyzers "<matched 21 names>"` | Passed functionally; 342 functions, 6.38-second auto-analysis, 32.35-second pipeline. The initial wrapper's exit-code check was inconclusive; the subsequent analysis-only profile check recorded exit 0. |
| Effective-profile check | Same PyGhidra wrapper with `--analysis-only` and matched names | Passed; 342 functions, 4.36-second auto-analysis, unique enabled names match the requested 21. |
| Grafana fixture telemetry | Loki query by `service_name=ghidra-1213-parity-fixture`, then direct Tempo trace lookup | Passed; 463 fixture log lines were available and the trace contained 680 spans. |
| Full GTA5 Ghidra matched-profile analysis | PyGhidra wrapper with `--input GTA5.exe --analysis-only --analyzers "<matched 21 names>"` | In progress at this checkpoint; a 50-minute watchdog is active. No final function count yet. |
| Native C++ validation/full pass | Not run in this checkpoint | Deferred until the exact-profile Ghidra stage trace completes; simultaneous runs would distort runtime comparison. No native source change requires a focused build or test yet. |

### Performance and Process Reflection

- This instrumentation checkpoint covered about 15 minutes of wall time from the final source-build checkpoint through the live GTA5 stages. Investigation and configuration comparison used roughly 7 minutes; the main exact-profile module build took 2 minutes, the Base-only rebuild took 16.6 seconds, and the fixture pipeline took 32.35 seconds. The full GTA5 run has consumed about 4.3 minutes wall time at this report update, with the 205.58-second `Disassemble Entry Points` stage completed. PowerShell process sampling measured about 2.1 GiB working set and 394 CPU seconds for the embedded PyGhidra process; the analysis is CPU-active rather than idle.
- One cached-dependency path error and two short launcher/harness issues cost roughly 1-2 minutes combined; none required redoing GTA5 analysis. Grafana search returned an empty trace list once, resolved by using Loki's trace ID and direct Tempo retrieval.
- No tests, C++ builds, formatting, or static analysis were run because this checkpoint changes only temporary Java telemetry instrumentation and examines existing C++ behavior. The full native correctness comparison and requested backend suite remain pending; the latter stays gated on reducing the matched-profile discrepancy.

### Final Outcome

- Runtime feedback is now available from the same Ghidra 12.1.3 revision that produced the oracle. The first full-program stage has a precise duration and entity delta, establishing a usable basis for matching native analyzer phases.
- The GTA5 run is not complete, no native mismatch has yet been demonstrated as fixed, and no commit is warranted. Continue the Ghidra run, compare its completed trace with a fresh native run using [`gta5_default_ghidra_1213_matched.json`](../build/analyzer_cli_results/gta5_default_ghidra_1213_matched.json), then implement and validate the earliest confirmed behavioral divergence.

## Runtime Comparison and Profile Audit (2026-10-17 00:28 UTC)

### Execution Timeline

- 2026-10-17 00:24-00:26 UTC: inspected the live Ghidra run's Loki events and Tempo trace. Loki continued receiving analyzer-completion records through 00:24:30, while the retrieved Tempo snapshot stopped at 00:23:15; the Ghidra process was still running. Treated the Tempo response as an incomplete live snapshot, not as proof the analysis had finished.
- 2026-10-17 00:27 UTC: captured a JVM thread dump from the embedded PyGhidra process. The main thread was waiting in `ConstantPropagationAnalyzer.addedCore()` / `AbstractAnalyzer.runParallelAddressAnalysis()`, and worker threads were executing `X86Analyzer.flowConstants()`. The 12.1.3 Java source confirms `X86Analyzer` extends `ConstantPropagationAnalyzer`; this is the selected `x86 Constant Reference Analyzer`, not an accidentally enabled standalone Constant Propagation analyzer.
- 2026-10-17 00:28 UTC: compared the saved no-AIF/no-switch Ghidra inventory to the all-analyzer oracle and checked the exact native port. The saved default-compatible Ghidra run has 157,965 functions and 21 enabled analyzers; the all-analyzer oracle has 169,485, a 11,520-function increase. The live exact-profile run had reached 148,634 functions in scheduler logs but had not completed.

### Implementation Details

- No C++ behavior changed. The runtime process is still the exact 21-analyzer list captured in the command line and the saved Ghidra configuration report; it began with 85,231 functions. `Disassemble Entry Points` added 3,107 functions and decoded 6,187,555 instructions in 205.58 seconds. `Non-Returning Functions - Discovered` later removed 33 functions and 574 instructions in 23.15 seconds. Subsequent callbacks had reached 148,634 functions, which is not a final count.
- The exact profile is documented in [`gta5_ghidra_default_without_aif_switch/SUMMARY.md`](../build/analyzer_cli_results/gta5_ghidra_default_without_aif_switch/SUMMARY.md), with its 21 enabled analyzers and one requested-but-unavailable analyzer (`Constant Propagation`). This confirms the 11,520-function difference between that saved run and the full oracle is profile-related; it does not explain the prior native run's 11,630 missing functions against the 157,965-function no-AIF/no-switch inventory.
- A concrete body example is profile-sensitive: no-AIF/no-switch Ghidra expects `0x1400066B0` to cover `0x1400066B0-0x140006B94`, while the full oracle splits the body around `0x140006B78`. The prior native no-AIF comparison also excluded that byte, so it is a real mismatch for that matched profile, but the all-analyzer body cannot be used as its expected value.
- Source comparison confirms a substantial incomplete port: Ghidra [`X86Analyzer.java`](../../ghidra/Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java) runs the shared symbolic constant propagator over control-flow addresses and specializes reference evaluation. Native [`x86_constant_reference.cppm`](../services/analyzers/x86_constant_reference/src/x86_constant_reference.cppm) scans LEA instructions and stable register facts only. The existing [`GHIDRA_PORT.md`](../services/analyzers/x86_constant_reference/GHIDRA_PORT.md) explicitly records this as partial; it is a plausible source of differences, but no particular GTA5 mismatch has yet been causally tied to it.
- JVM diagnostics are in [`ghidra_1213_gta5_jcmd_threads.txt`](../build/analyzer_cli_results/ghidra_1213_gta5_jcmd_threads.txt). At the snapshot, elapsed analysis time was about 506 seconds, the main Java thread had accumulated about 338 CPU seconds, and the embedded process reported about 1.5 GiB working set shortly afterward. The heavyweight selected stage was the x86 symbolic analyzer, not a stuck idle process.

### Problems and Resolutions

- The first direct Tempo fetch returned 4,666 spans ending at 00:23:15 even though Loki had later records for the same operation through 00:24:30. Keep using Loki completion records and JVM thread dumps for live status, and wait for the process exit marker before treating any trace as final.
- The earlier report's body example must be interpreted against the analyzer profile that produced the expected JSON. AIF/Switch-enabled and disabled runs disagree on `0x1400066B0`; the corrected comparison is against the saved 157,965-function no-AIF/no-switch inventory.
- The function-count gap from 157,965 to 169,485 is exactly 11,520, not an estimate. Those are functions present only in the all-analyzer inventory; they must be excluded from a default-profile mismatch count. No native fixes are claimed yet.

### Validation

| Check | Evidence | Result |
| --- | --- | --- |
| Default-profile Ghidra inventory | [`gta5_ghidra_default_without_aif_switch/SUMMARY.md`](../build/analyzer_cli_results/gta5_ghidra_default_without_aif_switch/SUMMARY.md) and its `functions.json` | 157,965 functions; 85,231 before analysis; 21 analyzers enabled; `project.analyze()` 1,074.97 seconds. |
| Full oracle inventory | `C:\RE\re\tests\ghidra_analysis_oracle\data\report\gta5\functions.json` | 169,485 functions. |
| Current Ghidra exact-profile pass | Loki trace `b56011fc11b5fd95b543ac5eb59c4756`, service `ghidra-1213-gta5-parity`; process PID 64992 | Still running at 00:28 UTC; current count 148,634 is provisional. |
| JVM current-stage identification | `jcmd 64992 Thread.print` | Confirmed x86 symbolic propagation active in the selected `X86Analyzer`; diagnostic dump saved under the build directory. |
| Native correctness validation | No new native run or C++ changes in this checkpoint | Deferred until the current profile-matched Ghidra run finishes and its result is reconciled. |

### Performance and Process Reflection

- This follow-up checkpoint used about 5 minutes of wall time after the initial live-run checkpoint. The JVM thread dump completed in under one second; profile and source inspection took roughly 3 minutes; Grafana calls and targeted JSON searches took under 30 seconds combined. The Ghidra analysis remained CPU-active for about 9 minutes total at the last process sample, so no synchronous wait or repeated polling loop was used.
- One overbroad PowerShell diagnostic accidentally serialized the complete 12,622-error list and produced a truncated tool response; subsequent diagnostics limit output to keys, counts, and selected entries. A broad Loki filter also scanned about 100,000 stored log lines without returning a useful message match; structured-metadata filtering by analyzer name was more precise.
- No C++ build or test was run because there are no C++ source edits in this checkpoint. No agent or worktree conflict occurred. The next expensive command should be one fresh exact-profile native run only after the current Ghidra run has reached a terminal result; focused fixture work should precede any broad implementation change.

### Final Outcome

- Runtime comparison now identifies the active long stage and confirms a known Java/native semantic gap in x86 constant-reference analysis. Profile-specific function and body differences are being separated from genuine native defects.
- The current Ghidra run remains in progress, the native mismatch count is not yet refreshed, and no function is yet proven fixed. Continue with the completed Ghidra event sequence, a matched native run, then a focused fixture and targeted source-correct fix.

## Function-Creation Attribution Checkpoint (2026-10-17 00:54 UTC)

### Execution Timeline

- 2026-10-17 00:43-00:46 UTC: confirmed the previously running profile-matched Ghidra pass had exited successfully. Its analysis-only run completed in 1,317.10 seconds and counted 157,841 local functions; the saved earlier default-compatible report contains 157,965. The 124-function variation means analyzer-level snapshot deltas cannot be treated as stable causal attribution.
- 2026-10-17 00:46-00:52 UTC: extended the temporary Ghidra 12.1.3 source-worktree instrumentation to preserve analyzer ownership when `AutoAnalysisManager` queues `CreateFunctionCmd` or `CreateThunkFunctionCmd`. Successful local insertions now update per-analyzer counts and retain at most 16 address samples; weak command keys avoid retaining completed queue items. Existing installation and source-checkout state outside the isolated Ghidra worktree were preserved.
- 2026-10-17 00:51 UTC: built the focused `:Base:jar` target successfully after supplying the small local Gradle dependencies absent from the new worktree and enabling `--configure-on-demand`. Installed `Base.jar` SHA-256 matched the newly built jar.
- 2026-10-17 00:52 UTC: ran the instrumented Ghidra path on the integration fixture. Analysis completed in 0.85 seconds with 342 local functions. Loki returned successful-creation records with bounded address samples: Disassemble Entry Points 6, Shared Return Calls 5, and Subroutine References 62. This validates that the telemetry follows actual accepted function insertions and recovers queued command ownership.
- 2026-10-17 00:52 UTC: started a fresh analysis-only GTA5 run with the exact 21 default-compatible analyzers, explicitly excluding Aggressive Instruction Finder and Decompiler Switch Analysis. Run identifier is `ghidra1213-gta5-function-origins-20261017`; it is still running at this checkpoint.

### Implementation Details

- The temporary Ghidra instrumentation changes are in the separate Ghidra source worktree, in [`AnalyzerTelemetry.java`](../../ghidra-12.1.3-otel/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java), [`AutoAnalysisManager.java`](../../ghidra-12.1.3-otel/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java), [`CreateFunctionCmd.java`](../../ghidra-12.1.3-otel/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java), and [`CreateThunkFunctionCmd.java`](../../ghidra-12.1.3-otel/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java). These are diagnostic changes; no native analyzer behavior changed in this checkpoint.
- The instrumentation tags queued local-function commands with the currently executing analyzer, records only after the Ghidra database accepts the function, and emits one bounded completion record per analyzer. The integration run proves delayed command execution no longer loses the originating analyzer for the common command path.
- Previous native evidence remains: the exact profile-matched oracle comparison found 11,630 missing functions, 958 body-range mismatches, and one no-return mismatch. In the native run, Disassemble Entry Points added zero functions, Shared Return Calls added 51,228, Subroutine References added 9,888, and Function Start Search added 20 while generating 5,298 candidate proposals. The new Ghidra pass will show comparable successful-insertion counts by analyzer; it is not yet complete.

### Problems and Resolutions

- The first focused Gradle attempt failed in 15 seconds because the isolated source worktree lacked `dependencies/Debugger-agent-dbgeng/dbgmodel.tlb`. Supplying that build-only dependency advanced configuration, but a second attempt failed after 31 seconds because required local flat-repository artifacts were also absent. A dependency-copy check then failed immediately because the Z3 Java jar was not present at the assumed installed-distribution path. Enabling Gradle configure-on-demand and supplying the available local flat-repository artifacts resolved the focused build without changing tracked source or the primary Ghidra checkout.
- The first direct command to inspect scheduler implementation used the C++ repository as its working directory and failed to resolve Ghidra source paths. Retrying from the isolated Ghidra worktree succeeded; no files were modified by the failed command.
- The previous callback snapshots associated a 3,107-function increase with the Entry Point stage but could not prove which insertion path produced it. The integration-fixture attribution logs now provide direct evidence by analyzer, and the full GTA5 run is exercising the same hooks.

### Validation

| Check | Command or evidence | Result |
| --- | --- | --- |
| Ghidra focused build | `gradlew.bat :Base:jar --console=plain --no-daemon --quiet --configure-on-demand` | Passed in about 30 seconds. |
| Ghidra source diff hygiene | `git diff --check` in the Ghidra worktree | Passed. |
| Ghidra integration-fixture attribution | `run_ghidra.py --input ...test_analyzers_integration.exe --analysis-only --analyzers "Disassemble Entry Points,Function Start Search,Shared Return Calls,Subroutine References"` | Passed; 342 local functions, 0.85-second `project.analyze()`, and 73 successful local function insertions attributed across three analyzers in Loki. |
| Ghidra installation handoff | SHA-256 of source-built and installed `Base.jar` | Exact match. |
| GTA5 exact default-compatible attribution run | `ghidra_1213_gta5_function_origins.bat` | Running at 00:54 UTC; no result claimed yet. |
| Native behavior/build | No native source edits in this checkpoint | Deferred until the per-analyzer Ghidra results identify the dominant divergence. |

### Performance and Process Reflection

- This checkpoint spans roughly 26 minutes after the prior 00:28 UTC report entry. Approximately 22 minutes were spent waiting for the earlier full GTA5 Ghidra analysis to reach a terminal result; about 3 minutes were spent on source review and instrumentation edits; Gradle attempts consumed about 1.3 minutes total, including approximately 46 seconds of failed build time; the fixture analysis itself took 13.5 seconds wall time including PyGhidra startup, with 0.85 seconds in `project.analyze()`.
- The focused Gradle build was run three times: two failed attempts (15 and 31 seconds), then one successful configure-on-demand attempt (~30 seconds). One additional dependency-path check failed in under one second. These retries were caused by missing worktree-local Gradle dependencies, not Java compile errors.
- No native build or test was run because no C++ behavior was changed. No full project suite was repeated. No agents or parallel worktrees conflicted. For another source-worktree build, seeding the small required local dependencies before Gradle startup would remove the failed configuration passes.

### Final Outcome

- Progress: the Ghidra side now measures successful function insertion counts per analyzer and captures bounded address examples; the instrumentation has been compiled and verified on the integration fixture. This is a validated diagnosis improvement, not a correctness fix. Zero native mismatches are claimed as fixed so far.
- The exact 21-analyzer GTA5 pass is running. Use its per-analyzer counts to select the source comparison and fixture that can demonstrate a native discrepancy before changing native analyzer behavior.

## Runtime Attribution Checkpoint (2026-10-17 01:06:51 UTC)

### Execution Timeline

- 2026-10-17 01:05-01:06 UTC: checked the active exact-profile Ghidra process and its recent Loki records. The process is still running; the latest completed analyzer callbacks observed 157,555 functions and 6,371,098 instructions. The embedded JVM thread dump shows the scheduler waiting for `StackVariableAnalyzer` work, with worker threads inside `StackVariableAnalyzer.analyzeLocation`; this is active analysis, not an idle process.
- 2026-10-17 01:06 UTC: compared the full source inputs of Ghidra `EntryPointAnalyzer` with native `DisassembleEntryPointsAnalyzer`. Ghidra scans labels and external-entry symbols across the added executable address set, while the native analyzer builds its seed set from `memory_added` event addresses and provider placeholders. The native analyzer currently subscribes only to `memory_added` and `external_added`; this input-scope difference is confirmed in source but is not yet proven to explain GTA5's 3,107-function runtime delta.
- 2026-10-17 01:06 UTC: confirmed GTA5 has zero PE export records and 409 imported symbols using `llvm-readobj --coff-exports` and `--coff-imports`. Thus the Entry Point delta cannot be attributed to thousands of PE exports; the Ghidra-created address samples and analyzer completion are still needed to identify their actual source.
- 2026-10-17 01:06 UTC: hardened the pending body-carving regression test with null assertions before dereferencing function rows. The test remains unbuilt and unrun to avoid adding build load while the large Ghidra comparison is active.

### Implementation Details

- No native runtime behavior has been changed. The Java-versus-C++ entry-point comparison is documented by [`EntryPointAnalyzer.java`](../../ghidra-12.1.3-otel/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java) and [`disassemble_entry_points.cppm`](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm). Ghidra collects all label symbols in the incoming address set and all external entry points, then validates and disassembles them; the C++ implementation accepts event addresses and additionally repairs one-byte provider placeholders in incoming memory ranges.
- The added [`LaterFunctionEntryCarvesBranchTargetFromExistingBody`](../services/analyzers/shared/tests/function_body_tests.cppm) regression test checks the behavior needed when a later-discovered function entry overlaps an earlier function body. Its assertion setup is now guarded against null function lookup results. The test does not yet demonstrate that this is the cause of a GTA5 mismatch, and it has not been validated by a build.
- The instrumented Ghidra run still owns PID 8788 (embedded Python/JVM) and PID 23708 (PyGhidra launcher). At the 06:05 local snapshot, PID 8788 had accumulated about 1,241 seconds of CPU and used about 2.4 GiB of working set. The exact successful function-creation counts and bounded address samples are emitted only when the whole Ghidra analysis closes; they are not available yet.
- `llvm-readobj` reported zero GTA5 PE exports and 409 imported symbols. These counts rule out the simplest export-table explanation for the 3,107 functions, but do not rule out Ghidra symbols created from other loader metadata or analyzer output.

### Problems and Resolutions

- The first Entry Point source lookup used the wrong package path (`core.analysis` instead of `core.disassembler`) and failed in under one second; it was corrected and the Java source review continued.
- An attempt to search the original oracle directory from this worktree returned a missing-path error in under one second. The profile-matched oracle is available under the current worktree's build artifacts, and that path was used for subsequent checks.
- A PowerShell wildcard passed as a positional `rg` path was rejected in under one second. Listing matching files first and passing exact filenames resolved the check; no source or artifact was changed by the failed commands.
- No code or build failure occurred in this checkpoint. The body regression test is intentionally pending until the large Ghidra run finishes, so its compile/test status remains unknown.

### Validation

| Check | Command or evidence | Result |
| --- | --- | --- |
| Active Ghidra process | `Get-CimInstance Win32_Process` and `Get-Process python` | Still active at 06:05 local; JVM CPU time and memory were increasing. |
| Active analyzer stack | `jcmd 8788 Thread.print` | Main Java thread waits for parallel `StackVariableAnalyzer` completion; worker stacks execute `StackVariableAnalyzer.analyzeLocation`. Full dump: [`ghidra_1213_gta5_function_origins_threads_20261017_0606.txt`](../build/analyzer_cli_results/ghidra_1213_gta5_function_origins_threads_20261017_0606.txt). |
| Runtime snapshot | Loki service `ghidra-1213-gta5-function-origins`, operation `0fed382e-5194-4a3a-a8d7-a43726788fa1` | Latest observed: 157,555 functions, 6,371,098 instructions; analysis is not final. |
| PE symbol table | `llvm-readobj --coff-exports C:\Users\Fleynaro\Downloads\GTA5.exe` and `llvm-readobj --coff-imports ...` | 0 exports; 409 imports. |
| Body regression test | Not run | Deferred until the active full Ghidra run completes. |
| Native GTA5 correctness | No new run | Still 11,630 missing functions and 958 body mismatches versus the profile-matched 157,965-function oracle; no mismatch is claimed fixed. |

### Performance and Process Reflection

- This checkpoint covers about 6 minutes of wall time. Approximately 3 minutes went to source and runtime inspection, about 1 minute to the PE table query and process/thread diagnostics, and about 2 minutes to report/test maintenance and command overhead. The Ghidra analysis itself has been running since 05:52:44 local; at 06:05 it had about 13.4 minutes elapsed, 1,241 seconds of process CPU, and about 2.4 GiB working set. Those elapsed/CPU values overlap the investigation and are not additive to this checkpoint's wall time.
- The thread dump command completed in under one second. Loki queries completed in under one second but scanned roughly 318,000 stored lines for the selected operation/time range. Source and report reads completed in under one second each. No build or test was run; adding build pressure while the full comparison is active would confound its runtime, and no behavior fix was ready for build validation.
- Three read-only shell checks failed because of path/glob mistakes, each under one second; correcting those paths was the only recovery cost. No retries, worktree conflicts, or agent conflicts occurred.
- Once the Ghidra run completes, consume the insertion tally and address samples first, map its dominant creation source to a native analyzer, and run the smallest fixture before touching GTA5-scale behavior. This should reduce guesswork compared with another undirected full pass.

### Final Outcome

- Progress is diagnostic, not a correctness fix: live runtime comparison has isolated a concrete native-versus-Ghidra Entry Point input-scope difference and measured a 3,107-function Ghidra delta, but the address origin is not yet known. No GTA5 oracle discrepancies have been fixed so far.
- The full Ghidra profile-matched run remains active. Next work is to obtain its direct function-insertion tally, attribute the sampled addresses to the actual symbols/analyzer, validate the body-carving regression with a focused native build/test, and only then implement a cause-specific correction.

## Conditional Incoming Flow Correction Checkpoint (2026-10-17 01:22 UTC)

### Execution Timeline

- 2026-10-17 01:12-01:16 UTC: compared the original Ghidra 12.1.3 `SharedReturnAnalysisCmd` path with the C++ contiguous-target scan. The Java `considerConditionalBranches` flag filters conditional source jumps while resolving jumps to already-known functions; it does not reject an unconditional contiguous candidate because another conditional reference reaches the same destination.
- 2026-10-17 01:14 UTC: removed the C++ global conditional-incoming veto from `discover_contiguous_targets`. Retained the conditional-incoming count as diagnostic telemetry/progress data, and revised the option/port documentation to match Java's narrower behavior.
- 2026-10-17 01:15-01:18 UTC: added a deterministic MASM fixture with a separate conditional branch to the same unseeded target as an unconditional contiguous candidate. Added an assertion that the reference exists and the target is not pre-created, then that the Java command creates it.
- 2026-10-17 01:18 UTC: rebuilt the fixture executable and ran it through the repository PyGhidra wrapper. Ghidra reported a conditional incoming reference before the command and created the target function after the command.
- 2026-10-17 01:19 UTC: ran the full focused `Shared Return Calls` CTest target; it passed. Built the benchmark CLI and started a fresh, unbounded, no-AIF/no-Decompiler-Switch GTA5 run against the saved matched-profile oracle.
- 2026-10-17 01:21 UTC: captured the live progress checkpoint: `Disassemble Entry Points`, seed 512/85,242, 1,055,996 instructions in context, and 1,200,112 flow addresses examined. The full run is still in progress; its final mismatch impact is not yet known.

### Implementation Details

- Corrected [`shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm): an unrelated conditional incoming flow no longer vetoes a candidate whose source instruction is itself an unconditional jump and whose destination passes the existing target/boundary checks. The count of such candidates remains in progress text and span attributes to quantify this case on real binaries.
- Added [`shared_return_conditional.asm`](../services/analyzers/shared_return_calls/tests/data/shared_return_conditional.asm) and [`shared_return_conditional_target.asm`](../services/analyzers/shared_return_calls/tests/data/shared_return_conditional_target.asm), wired them into the fixture build, and extended [`run_ghidra.py`](../services/analyzers/shared_return_calls/tests/data/run_ghidra.py) to verify Java creates the target. Updated the fixture README and C++ fixture purpose comments.
- Updated the native regression `CreatesContiguousTargetWithConditionalJumpIncomingFlow` and corrected the `GHIDRA_PORT.md` and analyzer README descriptions. The targeted native test had already passed before this checkpoint; the full focused analyzer test target also passed.
- Started `analyzer_cli.exe` against the GTA5 PE using the existing no-AIF/no-Decompiler-Switch matched configuration, with no analysis time limit, no telemetry export, dashboard disabled, and distinct progress/summary output files. The run uses the saved 157,965-function Ghidra inventory and enables a 50,000-error budget so the complete result can be measured.

### Problems and Resolutions

- The first fixture build was run from the repository root although the batch file expects its own directory (1.55 s, command failure). Rerunning from `services/analyzers/shared_return_calls/tests/data` exposed MASM fixture issues.
- The first assembly form declared a target external and also defined it in the same object (1.64 s, MASM `A2005` duplicate symbol). Splitting the target into its own assembly object fixed symbol ownership.
- A same-object forward cross-segment reference was rejected by MASM as an invalid operand (1.87 s). Moving the target label into its own object made the linkable external branch explicit.
- The first split-object link omitted the selected scan-boundary function definition (1.53 s, `LNK2001`). Added that exported boundary in the source object; fixture build then passed in 1.53 s.
- No product-code build or test failures remain at this checkpoint. The full GTA5 analysis has no result yet, so the correction's real binary effect remains unverified.

### Validation

| Check | Command or evidence | Result |
| --- | --- | --- |
| Fixture build | `services\analyzers\shared_return_calls\tests\data\build.bat` from its directory | Passed in 1.53 s after four setup/assembly iterations. |
| Original Java behavior | `scripts\run_ghidra_python.bat .\services\analyzers\shared_return_calls\tests\data\run_ghidra.py` | Passed in 11.08 s. Console evidence showed target `0x140005000` had a conditional incoming ref and no pre-existing function; the Java command created it. |
| Focused C++ suite | `services\analyzers\shared_return_calls\build.bat --test` | Passed; 1/1 CTest target, 0.33 s test time and 2.56 s wrapper time. |
| Analyzer CLI build | `build.bat analyzer_cli` | Passed in 9.84 s; incremental analyzer CLI target linked successfully. |
| GTA5 full correctness pass | `build\analyzer_cli.exe --exe GTA5.exe --config gta5_default_without_aif_switch_nop_jmp_fix.json --oracle gta5_ghidra_default_without_aif_switch\functions.json --allowed-errors 50000 --no-time-limit --no-telemetry --no-dashboard ...` | Running. First live snapshot: seed 512/85,242 in `Disassemble Entry Points`; no final function or mismatch counts yet. |

### Performance and Process Reflection

- Checkpoint wall-clock time is approximately 10 minutes (01:12-01:22 UTC), including source review, fixture authoring, validation, and the active large run. The fixture build iterations cost about 6.6 seconds total; Java fixture validation took 11.08 seconds; focused CTest took 2.56 seconds including wrapper startup; CLI build took 9.84 seconds.
- Four failed fixture-build attempts consumed approximately 6.6 seconds total. Their causes were setup-directory error, MASM symbol ownership, MASM cross-segment reference form, and one omitted exported boundary; each was corrected before the final successful fixture run. There were no parallel agents or worktree conflicts.
- The GTA5 pass is the expensive validation and is being run once after the source-backed correction rather than on every fixture edit. The prior exact-profile baseline took about 8.5 minutes; an incremental progress snapshot is used to ensure the active run is advancing. No unrelated full-project tests or formatting/static-analysis tools were run.
- For similar Java/C++ behavior differences, build the minimal Java-backed fixture before launching the full binary. Here that narrowed the correction and produced a direct runtime oracle before the large pass.

### Final Outcome

- Verified: the Java original creates an unconditional contiguous target even when a separate conditional jump also reaches it; the corrected C++ analyzer now follows this behavior and has a regression test.
- Not yet verified: whether this explains any of the GTA5 missing functions or body-range differences, and how much the exact/missing/error counts improve. Do not count any GTA5 mismatch as fixed until the active full pass completes and is compared to the same matched-profile oracle.
- Next: finish the GTA5 run; compare function totals, missing entries, body mismatches, and per-analyzer deltas; then select the next concrete residual discrepancy for source/runtime comparison.

## FlowType Semantics Checkpoint (2026-10-17 02:41 UTC)

### Execution Timeline

- 2026-10-17 02:27-02:35 UTC (approximate): completed the instrumented Ghidra 12.1.3 GTA5 probe. `project.analyze()` took 1,085.07 seconds and found 157,823 functions. The profile was close to, but not identical to, the saved 157,965-function no-AIF/no-Switch oracle because some Function Start phases were omitted.
- 2026-10-17 02:35 UTC (approximate): compared per-analyzer insertion tallies from Loki with the native run: Ghidra Shared Return Calls created 59,252 functions versus 51,253 natively; Subroutine References differed by 354; Function Start Search by 9; Ghidra Disassemble Entry Points created 3,107 while native created 0. These are useful attribution deltas, not disjoint totals and not yet a final exact-profile reconciliation.
- 2026-10-17 02:36 UTC (approximate): inspected the original Ghidra guard for `0x143b34771`. Ghidra created this one-instruction thunk from Shared Return Calls; its caller's native body incorrectly included the thunk bytes. The native contiguous scan already saw the synthetic equivalent but rejected it at the target-flow guard.
- 2026-10-17 02:37 UTC: the focused native test first failed in 12.31 seconds, then failed in 8.57 seconds with added scan diagnostics. It reported 35 scanned instructions, zero accepted candidates, and one `possible-fallthrough` rejection.
- 2026-10-17 02:38 UTC: corrected the guard and ran the focused regression; `shared_return_calls/build.bat --test --gtest_filter=SharedReturnCallsIntegrationTest.CreatesThunkTargetFromCodeAddedJumpInsideMultiRangeFunction` passed in 12.03 seconds. The test was renamed afterward to describe its function-added event accurately; that rename will be recompiled in the next focused suite run.
- 2026-10-17 02:38 UTC: the first complete Shared Return test run took 2.21 seconds and failed one of 21 cases because the fixture manually inserted references already emitted by `define_instruction()`. Updated the test to assert the existing flow references; the rerun passed all 21 cases in 8.02 seconds.
- 2026-10-17 02:38-02:39 UTC: extended the native/Java PE fixture with an unseeded JMP thunk and ran it through `scripts\\run_ghidra_python.bat`. After correcting the MASM cross-section object and making the harness select the source-side jump rather than a followed thunk jump, the Ghidra fixture passed in 10.54 seconds. It reported `UNCONDITIONAL_JUMP`, `target_is_terminator=False`, and created the thunk at `0x140007000`.
- 2026-10-17 02:39 UTC: rebuilt `analyzer_cli` with `build.bat analyzer_cli`; passed in 13.83 seconds after CMake reconfiguration.
- 2026-10-17 02:39:46 UTC: started a fresh GTA5 native correctness pass with the same no-AIF/no-Switch configuration and saved profile-matched oracle as the previous baseline. It has no time watchdog, 50,000 allowed errors, and an 8,000,000 instruction ceiling; it is still running.

### Implementation Details

- Corrected [`shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm). `could_have_fallthrough_to()` now rejects `FlowKind::return_op`, which corresponds to Ghidra `RefType.TERMINATOR`, instead of rejecting the broader Sleigh `FlowInfo::terminal` bit. The Sleigh adapter sets that bit for ordinary unconditional branches because they stop sequential decoding. Ghidra's [`RefType.java`](../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java) defines `UNCONDITIONAL_JUMP` as a jump and `TERMINATOR` as a distinct terminal type; [`SharedReturnAnalysisCmd.java`](../Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java) compares the target flow type directly to `RefType.TERMINATOR`. This is the concrete semantic mismatch that let similarly named concepts behave differently across the port boundary.
- The earlier broad-scope interpretation was incorrect: the 76,040,776-address callback belonged to `Stack`, not `Shared Return Calls`. Filtering Tempo spans by analyzer ID shows Shared Return had 28 calls in the matched Ghidra run; its nine `function_added` callbacks covered only 97 addresses in total. The Java `SharedReturnAnalyzer.added()` passes that callback's changed address set to `SharedReturnAnalysisCmd`, so global native function-map expansion was not source-equivalent. The correction is recorded in the latest checkpoint below.
- Added the C++ regression `CreatesThunkTargetFromFunctionAddedCallbackAndMultiRangeBody`. It deliberately marks an unconditional branch's `FlowInfo::terminal` bit true, as the adapter does, and asserts that Shared Return still creates the thunk and carves its bytes from the prior owner's extra body range.
- Extended the Java fixture in [`run_ghidra.py`](../services/analyzers/shared_return_calls/tests/data/run_ghidra.py), [`shared_return_jmp_thunk.asm`](../services/analyzers/shared_return_calls/tests/data/shared_return_jmp_thunk.asm), and the existing fixture files. The new source and boundaries live in separate executable PE sections so Ghidra's preparatory function creation cannot absorb adjacent fixture entries. The generated [`test_shared_return_calls.md`](../services/analyzers/shared_return_calls/tests/data/test_shared_return_calls.md) records the new function and CALL_RETURN deltas.
- The authoritative previous matched-profile native baseline is [`gta5_default_exact_ghidra_profile_summary.json`](../build/analyzer_cli_results/gta5_default_exact_ghidra_profile_summary.json): expected 157,965; 145,377 exact; 958 body mismatches; 11,630 missing; one no-return mismatch; 12,622 total errors. The separate `gta5_default_without_aif_switch_nop_jmp_fix_summary.json` used the full 169,485-function oracle, so it is not the comparator for this reduced profile. At 02:42 UTC the current matched-profile live counters were 147,450 exact, 3 body mismatches, 10,454 missing/pending, 58 provisional, and zero no-return mismatches. These interim counters imply 2,073 more exact functions, 955 fewer body mismatches, and 1,118 fewer unresolved entries; the final summary remains pending.

### Problems and Resolutions

- The first synthetic run showed the candidate had entered the scan set but was filtered because the destination was an unconditional JMP whose native `terminal` bit was true. Source review disproved the earlier assumption that this bit matched Java's `RefType.TERMINATOR`; checking only return flow fixed the regression while preserving the return-target guard.
- The first full Shared Return test run exposed duplicate references in an older fixture. `define_instruction()` already emits each direct flow reference, so the test now asserts those relations rather than reinserting them.
- Several Java fixture iterations failed before producing an oracle result. The first 30-second build window returned without a captured exit status, although the executable timestamp advanced. A MASM cross-segment jump then failed with `A2024` in 1.68 seconds; moving the thunk to a separate assembly object fixed relocation. Early Java runs failed with overlap/crop errors in 48.0, 7.69, 8.15, 8.36, and 8.5 seconds. Additional diagnostics showed source-body cropping had selected the thunk's own later JMP and extended the requested body through the following boundary. A 9.01-second run exposed that range explicitly; selecting the first source-side jump and separating source, boundary, and target sections resolved it. The final fixture run passed.
- A separate `build.bat all --test` command was observed running in `C:\RE\wt\storage-scaling\re` during this checkpoint. It did not modify this worktree, but it competed for compiler and machine resources; no conclusion about current GTA5 runtime speed should be drawn from a short early sample.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Native focused regression before correction | `services\\analyzers\\shared_return_calls\\build.bat --test --gtest_filter=SharedReturnCallsIntegrationTest.CreatesThunkTargetFromCodeAddedJumpInsideMultiRangeFunction` | Failed twice (12.31 s and 8.57 s). Diagnostic: scanned 35 instructions; one candidate rejected as possible fallthrough. |
| Native focused regression after correction | Same filtered command | Passed; 12.03 s wrapper time. |
| Native Shared Return suite, first attempt | `services\\analyzers\\shared_return_calls\\build.bat --test` | 20/21 passed; fixture setup failed on an expected duplicate reference; 2.21 s. |
| Native Shared Return suite, final | Same command after fixture correction | 21/21 passed; 8.02 s wrapper time, 0.30 s CTest time. |
| Ghidra Java fixture | `scripts\\run_ghidra_python.bat services\\analyzers\\shared_return_calls\\tests\\data\\run_ghidra.py` | Passed; actual target type `UNCONDITIONAL_JUMP`; new thunk created; 10.54 s. |
| Fixture PE build | `services\\analyzers\\shared_return_calls\\tests\\data\\build.bat` | Passed; 1.70 s after the assembly relocation correction. |
| Analyzer CLI build | `build.bat analyzer_cli` | Passed; 13.83 s, RelWithDebInfo. |
| GTA5 native correctness pass | `build\\analyzer_cli.exe --exe GTA5.exe --config build\\analyzer_cli_results\\gta5_default_without_aif_switch_nop_jmp_fix.json --oracle build\\analyzer_cli_results\\gta5_ghidra_default_without_aif_switch\\functions.json --allowed-errors 50000 --no-time-limit --no-telemetry --no-dashboard ...` | Completed 2026-10-17 02:46:23 UTC; per-pass elapsed 372.339 s, CLI session elapsed 396.969 s; 147,511/157,965 exact, 69 body-range mismatches, 10,385 missing, one no-return mismatch, and 10,629 total oracle errors. |

### Performance and Process Reflection

- This checkpoint began after the 01:22 UTC report checkpoint and has not reached task completion. The interval from the Ghidra runtime results (about 02:27 UTC) to the GTA5 CLI launch was approximately 13 minutes; the focused native diagnosis/build/test portion after 02:37 UTC took about 2 minutes.
- From about 02:27 to 02:41 UTC, investigation and source/runtime comparison took approximately 5 minutes; native edits and fixture authoring took approximately 4 minutes; definitive native builds/tests took about 0.40 minutes in aggregate; the final Ghidra fixture build took 1.70 seconds and its script 10.54 seconds; the analyzer CLI build took 13.83 seconds. Failed fixture iterations consumed about 1 minute 40 seconds total, including the initial command whose final status was not captured.
- The complete analyzer suite was run twice: one 2.21-second fixture failure followed by one 8.02-second pass. The specific regression was run twice before the fix and once after. The Ghidra fixture was retried six times before the successful run. These retries were used to isolate fixture mechanics; the final Java run confirmed the actual original flow type.
- No agent or file conflicts occurred. A separate full build was active in another worktree, so machine contention is possible. No formatter or static analyzer was run. No result from the separate full-project suite or current GTA5 run is claimed yet. The current 7.86 GB memory sample comes from the early run and may change substantially.

### Final Outcome

- Confirmed and fixed one concrete compatibility defect: an unconditional JMP was incorrectly treated as Ghidra `RefType.TERMINATOR`, causing Shared Return to reject JMP-thunk targets. Native and Java fixture coverage now agree, and the full Shared Return test suite passes.
- No GTA5 mismatch is yet counted as fixed. The full no-AIF/no-Switch native run is active; compare its final function inventory, exact matches, body ranges, missing entries, and analyzer work before selecting the next discrepancy.
- Remaining work: finish the GTA5 pass, verify whether the specific `0x143b34771` and associated caller body now match, inspect residual mismatches, then run the requested backend validation and commit only after correctness is established.

## Runtime Comparison Update (2026-10-17 09:30 UTC)

### Execution Timeline

- 09:15 UTC: rebuilt `analyzer_cli.exe` after the Shared Return source change and started a fresh GTA5 run with the same matched 21-analyzer profile used for the 157,965-function Ghidra oracle. A separate progress and summary path was used.
- 09:26 UTC: the CLI run completed. It analyzed for 662.1 seconds and returned its final summary after 702.1 seconds total. The CLI did not exit as soon as the progress file switched to `complete`; final summary serialization added about 40 seconds.
- 09:27–09:29 UTC: reviewed `EntryPointAnalyzer.java`, the existing Ghidra trace, and the analyzer work totals. Added aggregate seed-source and per-batch function-delta attributes to the Ghidra DSE source without changing its analysis decisions.
- 09:29 UTC: built the Ghidra `:Base:jar` target successfully in 59 seconds. The instrumented class has not yet been installed into the runtime; the next validation will replace only that class in the existing Base JAR, preserve a backup, run the matched Ghidra profile, then restore the original JAR.

### Implementation Details

- The native Shared Return path now rejects a destination when a conditional flow reference reaches it and the option is disabled, following `SharedReturnAnalysisCmd.java`. Focused C++ regression coverage and the fixture wording were updated. The earlier fixture's final function inventory was corrected to avoid attributing a function created by `Disassemble Entry Points` to Shared Return Calls.
- Added Ghidra DSE telemetry for importer code-map addresses, placeholder functions, code-label candidates, external-entry symbols and seeds, validated now/later sets, and function-count changes around `CODE_MAP`, placeholder, and normal seed batches. These counters target the observed 3,107-function delta while preserving Ghidra's existing behavior.
- The main C++ changes remain in [`shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm), its focused tests, and [`run_ghidra.py`](../services/analyzers/shared_return_calls/tests/data/run_ghidra.py). The new instrumentation is in the companion Ghidra checkout's `Ghidra/Features/Base/.../EntryPointAnalyzer.java`.

### Problems and Resolutions

- The prior claim that the Java fixture proved Shared Return created its conditional target was incorrect. The retained Grafana trace shows `Disassemble Entry Points` created that target and the Shared Return command created zero functions. The fixture now explicitly disclaims attribution from the final post-analysis inventory.
- The new native run did not improve total oracle agreement: 147,389 exact functions, 95 body mismatches, 10,481 missing functions, one no-return mismatch, and 54 unexpected entries; 10,631 total errors. The previous completed run had 147,460 exact, 62 body mismatches, 10,443 missing, one no-return mismatch, and 54 unexpected; 10,560 total errors. Shared Return added 52,502 functions this run versus 52,546 previously. The source-level veto therefore needs to be paired with the missing native discovery path before it can improve final oracle parity.
- The Ghidra checkout identifies itself as 12.3 DEV while the headless runtime is 12.1.3 PUBLIC. The 12.1.3 source tag and current checkout have the same relevant EntryPointAnalyzer algorithm; the current checkout adds telemetry. To limit compatibility risk, the planned runtime check will update only `EntryPointAnalyzer.class` in a backed-up install JAR, not replace the entire module.
- A progress file reported completion before the summary file appeared; waiting for the CLI process to exit resolved this normal finalization delay. Three diagnostic PowerShell queries also failed briefly (missing summary file, an empty pipeline element, and an invalid `Measure-Object` projection; each under one second) and were corrected with bounded property extraction. One broad search included a nonexistent `services/pe` path and was corrected to search analyzer sources.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Focused C++ Shared Return suite | `services\analyzers\shared_return_calls\build.bat --test` | Passed; the focused analyzer test target passed all 45 cases. |
| Ghidra Java fixture | `scripts\run_ghidra_python.bat services\analyzers\shared_return_calls\tests\data\run_ghidra.py` | Passed in 12.3 seconds; final function membership is no longer claimed as Shared Return provenance. |
| Matched native GTA5 run | `build\analyzer_cli.exe --exe GTA5.exe --config build\analyzer_cli_results\gta5_default_without_aif_switch_nop_jmp_fix.json --oracle build\analyzer_cli_results\gta5_ghidra_default_without_aif_switch\functions.json --allowed-errors 50000 --no-time-limit --no-telemetry --no-dashboard --progress-json ... --summary-json ...` | Completed; analysis 662.1 seconds, CLI elapsed 702.1 seconds, 147,389 exact functions and 10,631 errors. Full JSON is under `build/analyzer_cli_results/gta5_shared_return_conditional_veto_20261017_*`. |
| Existing Ghidra DSE trace | Grafana Tempo trace `b56011fc11b5fd95b543ac5eb59c4756` | Ghidra 12.1.3 DSE added 3,107 functions and 6,187,555 instructions in 205.584 seconds. Native DSE added 0 functions and 6,183,961 instructions in 95.759 seconds. |
| Ghidra Base module build | `gradlew.bat :Base:jar --console=plain` | Passed in 59 seconds; 2 tasks executed and 33 were up to date. |

### Performance and Process Reflection

- This task began at 2026-10-15 11:56:12 UTC; this checkpoint is at 2026-10-17 09:30 UTC, about 45 hours 34 minutes later across multiple sessions. In this session, the native GTA5 run occupied 11 minutes 42 seconds (11 minutes 02 seconds of analysis), with source/runtime investigation performed while it ran. Ghidra source analysis and instrumentation edits took an estimated 5 minutes; the focused Ghidra Base build took 59 seconds.
- The focused native test target ran once for this checkpoint and passed. The Java fixture ran once and passed. The full matched native GTA5 run ran once; rerunning it immediately would add cost without explaining the 3,107-function DSE delta. No full backend suite was run at this checkpoint because oracle parity remains unresolved and the requested full-suite gate is after correctness work.
- A broad tool-schema dump and a one-line Ghidra instruction file produced truncated output; later calls were narrowed to exact tool names and source ranges. A full Ghidra analysis is the remaining expensive validation: it will run once after the new counters are installed, with decompilation/report Markdown capped so the analysis profile remains the same while export time and disk use are reduced.
- There were no agent, worktree, rebase, or file-lock conflicts. The native process used about 15.6 GB of working memory at completion. One live Ghidra MCP script call also surfaced an OSGi cache `NoSuchFileException` in console noise while returning successfully; it made no program changes.

### Final Outcome

- The conditional incoming-flow behavior is now tested and aligned with the Java command's source, but its GTA5 end-to-end impact is worse by 71 total mismatches in the current run. This change is not considered a completed oracle fix.
- The principal new finding is a stage-level creation gap: native DSE decoded within 3,594 instructions of Ghidra but reported zero created functions while Ghidra reported 3,107. The Ghidra seed-source counters are built and ready for a matched runtime pass; resolving this delta is the next correctness task.
- The task remains active. Full backend tests and commit are still pending until oracle agreement is materially improved.

## Matched Ghidra Runtime Diagnostic Checkpoint (2026-10-17 09:46 UTC)

### Execution Timeline

- 09:33 UTC: created an isolated overlay of the installed Ghidra 12.1.3 runtime and installed only the rebuilt `EntryPointAnalyzer.class` containing aggregate phase counters. The locked live `Base.jar` remained unchanged.
- 09:34 UTC: launched the exact 21-analyzer GTA5 profile used for the no-AIF/no-Decompiler-Switch comparison, with function-report export and decompilation disabled to keep the analysis set unchanged while avoiding the large export cost.
- 09:37 UTC: Grafana Tempo/Loki showed `Disassemble Entry Points` completed in 131.28 seconds with `functions_delta=3,107` and `instructions_delta=6,187,555`. The matched C++ run took 95.76 seconds, added 6,183,961 instructions, and added zero functions.
- 09:37–09:45 UTC: inspected Ghidra body-fixup/function-creation source, the native entry-point implementation, and Shared Return defaults. The relevant defaults match: contiguous-only is enabled and conditional jumps are disabled in both configurations.
- 09:45 UTC: all 21 Ghidra analyzer timers had values. The slowest were `x86 Constant Reference Analyzer` at 202.08 seconds, DSE at 131.28 seconds, `Create Function` command work at 69.92 seconds, and `Function ID` at 66.23 seconds. The headless process was still finishing its auto-analysis tail; no final inventory comparison is claimed.

### Implementation Details

- The instrumented Ghidra DSE reports `placeholder_function_count=85,023`, `single_address_function_count=85,231`, one code-map marker, zero code-symbol candidates, one external-entry symbol but zero external-entry seeds, and zero validated `do_now`/`do_later` seeds. Code-map, placeholder, and immediate-disassembly phase function deltas are zero; the measured +3,107 occurs in the final body-repair window.
- Ghidra [`EntryPointAnalyzer.java`](../../../../Desktop/GTA-5-Android/ghidra/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java) calls `CreateFunctionCmd.fixupFunctionBody` for one-address functions after decoding. The Java method recomputes a body with Ghidra `FollowFlow`, resolves a possible thunk, and calls `Function.setBody`; it does not explicitly call `CreateFunctionCmd.applyTo` for these entries. The counter therefore localizes function growth to body repair without proving the body setter directly created the functions; the `Create Function` command time and async analysis scheduling need finer attribution.
- Native [`disassemble_entry_points.cppm`](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm) decodes nearly the same instruction volume and repairs completed one-byte provider placeholders through `AnalysisContext::rebuild_function_body`. Native [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) uses its own decoded-flow traversal and body-range index rather than Ghidra's `FollowFlow` and command/transaction pipeline.
- Ghidra [`FunctionAnalyzer.java`](../../../../Desktop/GTA-5-Android/ghidra/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/FunctionAnalyzer.java) gathers call-flow references from changed instruction sources, removes existing function symbols except repairable placeholders, and schedules `CreateFunctionCmd` through `AutoAnalysisManager`. Native [`subroutine_references.cppm`](../services/analyzers/subroutine_references/src/subroutine_references.cppm) processes the changed-source set immediately and calls `AnalysisContext::create_function`. This is a concrete implementation boundary for further comparison, but current evidence does not show it causes the +3,107 DSE delta.
- Grafana trace `706b60eae915c1376b929595ea042e5c` (operation `285980b9-5419-405b-9704-a02f8243b32b`) contains the current run. DSE logs sampled addresses such as `0x143b48a78`, which also appear in the matched oracle. Scoped TraceQL/Loki queries are preferred because the complete trace has thousands of spans.

### Problems and Resolutions

- A PowerShell diagnostic called `.GetEnumerator()` on a deserialized JSON object and failed in under one second; extracting `PSObject.Properties` provided the needed fields.
- The first oracle search used the absent worktree-local `tests/ghidra_analysis_oracle` path and failed immediately. Subsequent searches used the shared main checkout and distinguished it from the matched oracle under the worktree build directory.
- One Grafana response was an API error rather than JSON trace data. A scoped TraceQL query identified the target span, and Loki returned the DSE event with its phase attributes.
- The run emitted Ghidra warnings such as “Failed to create function ... since its body contains referring thunk ...”. Sampled addresses also exist in the matched oracle, so these warnings alone do not identify missing oracle functions and are not counted as parity failures.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Ghidra instrumented Base module | `gradlew.bat :Base:jar --console=plain` in the Ghidra source root | Passed in 59 seconds; 2 tasks executed and 33 were up to date. |
| Isolated runtime installation | Replaced only `EntryPointAnalyzer.class` in the overlay `Base.jar`; compared its hash with the rebuilt class | Passed. The live installed Base JAR retained its pre-run SHA-256. |
| Ghidra instrumentation smoke run | AnalyzerIntegrationReport diagnostic profile on a small fixture | Passed in 25.96 seconds total; counters appeared in Tempo, including zero DSE function growth. |
| GTA5 Ghidra diagnostic run | `ghidra-default-21-dse-counters`, no AIF/Decompiler Switch, no decompilation or full function JSON | Completed in 1,047.683 seconds of auto-analysis and 1,087.545 seconds total. DSE added +3,107 functions and +6,187,555 instructions; final inventory was 157,900. This run used Ghidra defaults, not the explicit profile used to generate the matched oracle, so its final count is not directly comparable. |
| Matched native GTA5 result | `gta5_shared_return_conditional_veto_20261017_summary.json` | DSE +0 functions/+6,183,961 instructions; Subroutine References +9,784 functions; Shared Return +52,502; total 147,389 exact, 95 body mismatches, 10,481 missing, one no-return mismatch, and 54 unexpected. |
| Grafana diagnostics | Tempo trace above; scoped Loki service `ghidra-1213-gta5-dse-counters` | Confirmed the DSE function/instruction deltas, empty symbol/external-entry seed phases, timings, and a sample of function-creation addresses. |

### Performance and Process Reflection

- This checkpoint spans approximately 13 minutes (09:33–09:46 UTC). About 3 minutes went to building/preparing the overlay and launching it; about 6 minutes went to source/trace comparison while it ran. The Ghidra pass had been active for at least 11 minutes; exact total will be recorded after exit.
- The long Ghidra GTA5 pass is being run once with DSE counters instead of repeating the full profile for the same aggregate values. The Base build and small smoke run each ran once. No native build/test was repeated because no native implementation change was made in this checkpoint.
- The live Ghidra JAR was locked by its UI process, so the class was tested through an isolated hard-link overlay. One initial JAR update used an incorrect `-C` path; restoring the overlay JAR and using the class-root-relative path corrected it. There were no agent, worktree, rebase, or file conflicts.
- One full-trace payload was truncated; later queries selected only specific analyzer spans and one Loki service stream.

### Final Outcome

- The runtime gap is materially narrowed: Ghidra's EntryPointAnalyzer added +3,107 functions and +6,187,555 instructions in DSE, with no code-symbol or external-entry seeds; the final body-repair window accounted for the function delta. Java source shows that resolving a thunk during this repair can recursively create a missing local destination function.
- The fresh Ghidra run finished with 157,900 functions, but the earlier oracle contains 157,965 because the fresh run used the default analyzer set while the oracle was created from an explicit list that additionally enables `Condense Filler Bytes` and `WindowsPE x86 Propagate External Parameters` and requests unavailable `Constant Propagation`. This count is not a valid parity comparison.
- A native placeholder-repair implementation and regression have been added after this checkpoint; its full GTA5 impact is pending. Full backend tests and commit remain pending.

## Runtime Comparison and Placeholder Thunk Repair (2026-10-17 10:01 UTC)

### Task Statement

Continue reducing GTA5 analyzer differences against the Ghidra oracle. Compare the native runtime with the original Ghidra implementation and its telemetry, investigate why Ghidra discovers more functions and produces different body ranges, improve the analysis rather than speculate, and keep the analyzer run moving toward a complete oracle comparison. The user explicitly authorized source inspection and changes in the companion Ghidra checkout; this checkpoint also preserves the existing separate native worktree.

### Execution Timeline

- 09:34 UTC: started the instrumented Ghidra 12.1.3 GTA5 diagnostic pass with 21 default analyzers, AIF and Decompiler Switch Analysis excluded, and function JSON/decompilation disabled.
- 09:37 UTC: a scoped Grafana Loki query reported that DSE had increased the function inventory from 85,232 to 88,339 (+3,107) while decoding 6,187,555 instructions. DSE had no validated `do_now`/`do_later` seeds, no code-symbol seeds, and no external-entry seeds.
- 09:52 UTC: Ghidra completed analysis in 1,047.683 seconds (17m 27.683s); total launcher-to-artifacts time was 1,087.545 seconds (18m 7.545s). Its final inventory contained 157,900 local functions.
- 09:54 UTC: compared the fresh run profile with the matched oracle report. The new diagnostic used “Ghidra defaults”; the oracle was generated from an explicit 21-analyzer selection that additionally enabled `Condense Filler Bytes` and `WindowsPE x86 Propagate External Parameters` and requested unavailable `Constant Propagation`. Therefore the fresh final count of 157,900 is not directly comparable to the oracle's 157,965.
- 09:55 UTC: inspected Java `CreateFunctionCmd.fixupFunctionBody()`, `CreateFunctionCmd.resolveThunk()`, and `CreateThunkFunctionCmd.getReferencedFunction()`. The latter can invoke a new `CreateFunctionCmd` for a decoded local thunk destination that has no function, while preserving referring thunk addresses.
- 09:57 UTC: implemented placeholder repair in [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) and added a synthetic late-decoded `NOP; JMP` regression in [`function_body_tests.cppm`](../services/analyzers/shared/tests/function_body_tests.cppm).
- 09:58 UTC: the first focused shared suite built but failed 1/55 tests because the referring-thunk body guard also changed ordinary recursive function creation. Limited that guard to an explicitly supplied Ghidra fix-up chain.
- 09:59 UTC: the rerun of `services\analyzers\shared\build.bat --test` passed all 55 shared tests. The analyzer CLI was then rebuilt and a same-config GTA5 comparison was launched.
- 10:00 UTC: the new GTA5 pass was still in `Disassemble Entry Points`, reporting 23,552/85,242 seeds, 3,333,605 flow addresses examined, and 2,916,144 decoded instructions. Final oracle results are pending.

### Implementation Details

- Placeholder repair now checks whether a default-signature, non-thunk function has a decoded simple local thunk destination that is not already a function, is not owned by another function, and is not an external IAT slot. It attempts to create that target before recomputing the wrapper body, so the new function entry acts as the body traversal barrier. Recursive creation carries referring wrapper addresses only when the Ghidra-like repair path supplies them; a destination body that would absorb a referring wrapper is rejected. Existing ordinary `create_function()` behavior is kept unchanged when no such chain was provided.
- This follows the source path in Ghidra `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java` (`fixupFunctionBody()` and `resolveThunk()`) and `CreateThunkFunctionCmd.java` (`getReferencedFunction()`). Thunk side-effect recognition still uses the existing bounded native approximation; the change only applies when the target instruction is already decoded.
- [`shared/GHIDRA_PORT.md`](../services/analyzers/shared/GHIDRA_PORT.md) now records this transferred behavior and its remaining limitations. [`shared/README.md`](../services/analyzers/shared/README.md) links the new regression scenario.
- The matched native rerun uses `gta5_default_without_aif_switch_nop_jmp_fix.json` and the same `gta5_ghidra_default_without_aif_switch/functions.json` as the previous native result, allowing a before/after comparison. This native config includes `constant_propagation`; the oracle exporter marked the similarly named Ghidra analyzer unavailable. The fresh diagnostic Ghidra pass did not use the explicit oracle profile, so its final count must not be treated as a parity score.

### Problems and Resolutions

- The initial shared-test run failed `AnalysisContextFunctionCreationTest.RefreshesBodyAfterRemovingFallthroughFunctionEntry`: the new referring-wrapper guard had been applied to all recursive function creation. Root cause was scope wider than Ghidra's fix-up contract. Passing the protection chain only from the placeholder repair path restored ordinary creation; the second run passed.
- Fetching the entire Ghidra Tempo trace failed because the response exceeded the Grafana API's 10 MiB limit (under one second). A scoped Loki query for the DSE completion event succeeded and returned the operation/trace IDs plus the exact phase deltas.
- A PowerShell pipeline used to compare sampled addresses failed to parse in under one second and was corrected. A broad attempt to print the full native run record was too large and was replaced with selected properties; no analysis artifacts were modified by either diagnostic.
- The earlier report's fresh-Ghidra-versus-oracle count comparison had a configuration mismatch. It is now explicitly marked invalid for final-count parity; only the DSE-local +3,107 count is used as stage evidence.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Ghidra full diagnostic | `ghidra_dse_gta5_diagnostic.json`, 21 `Ghidra defaults` analyzers, AIF/Decompiler Switch/Call Convention ID disabled; telemetry operation `285980b9-5419-405b-9704-a02f8243b32b` | Completed: 17m 27.683s auto-analysis, 157,900 local functions, DSE +3,107 functions/+6,187,555 instructions. Complete function JSON intentionally disabled. |
| Ghidra phase evidence | Scoped Loki query `{service_name="ghidra-1213-gta5-dse-counters"} |= "Entry-point disassembly completed"`, 09:33–09:40 UTC | Returned one DSE event with 3,107 function creations, 3,107 function delta, no `do_now`/`do_later` seeds, and the exact run/trace IDs. |
| First focused shared build/test | `services\analyzers\shared\build.bat --test` | Build succeeded; test process ran 55 cases and failed 1 in about 68.6 seconds. This caught the over-broad referring-wrapper guard. |
| Corrected focused shared build/test | `services\analyzers\shared\build.bat --test` | Passed all 55 cases in about 48.9 seconds. |
| Analyzer aggregate build | `build.bat analyzer` | Passed in 6.9 seconds. |
| Analyzer CLI rebuild | `build.bat analyzer_cli` | Passed in 26.2 seconds. |
| Native GTA5 comparison after fix | `build\analyzer_cli.exe --exe GTA5.exe --config build\analyzer_cli_results\gta5_default_without_aif_switch_nop_jmp_fix.json --oracle build\analyzer_cli_results\gta5_ghidra_default_without_aif_switch\functions.json --allowed-errors 50000 --progress-json ... --summary-json ... --no-dashboard --no-telemetry` | Still running at report cutoff; progress JSON shows the seed and instruction counters above. No improvement claim is made until completion and oracle summary inspection. |

### Performance and Process Reflection

- This checkpoint took about 27 minutes wall-clock from the 09:34 Ghidra launch through the 10:01 report update. The full Ghidra analysis occupied 17m 27.7s, with about 5 minutes of source/config/telemetry inspection overlapping the run. Native editing and the focused regression took about 3 minutes. The first shared build/test took 68.6 seconds and failed; the corrected incremental build/test took 48.9 seconds and passed. The CLI rebuild took 26.2 seconds; the analyzer aggregate build took 6.9 seconds.
- The full Ghidra pass was run once because it costs about 18 minutes. A second Ghidra pass was intentionally deferred: the analyzer-specific delta and its source path were sufficient to implement a focused regression, and a matched-profile rerun should be reserved until the native result determines whether this fix materially changes parity. The native full pass is running once against the exact prior native config and oracle to isolate the code change.
- One complete Tempo trace retrieval was rejected at the 10 MiB response cap; narrowing to a single Loki event was faster and preserved all needed attributes. A broad PowerShell JSON serialization produced excessive output; subsequent diagnostics select only required fields. No parallel agents, rebases, worktree conflicts, or file-lock conflicts occurred.
- A faster next cycle would build the native CLI immediately after the shared API edit, use the existing shared synthetic body fixture as the first gate, and compare full analyzer profiles before scheduling expensive GTA5 runs. The DSE phase counters and per-seed progress now let future runs stop at a concrete stage instead of relying on total runtime alone.

### Final Outcome

- The native code now has a focused implementation and passing regression for local target creation during one-byte placeholder thunk repair. It is grounded in the original Ghidra command source, not only the final function-count difference.
- The Ghidra runtime diagnosis now distinguishes the DSE-local +3,107 function increase from a 65-function final-count profile mismatch. The fresh run used Ghidra defaults, while the oracle was created from a different explicit analyzer list.
- The same-config native GTA5 rerun is in progress. Its per-analyzer function delta, total oracle errors, and body-range mismatches are the next decision point. Full backend tests, exact matched Ghidra profile rerun, and commit remain pending.

## Owned Thunk Target Runtime Checkpoint (2026-10-17 10:22 UTC)

### Execution Timeline

- 10:06:27 UTC: the matched native rerun after placeholder repair completed in 385.451 seconds overall (359.370 seconds inside analysis). It ended with 147,541 functions, 6,279,454 instructions, 147,370 exact oracle functions, 10,480 missing/pending entries, 115 body mismatches, one no-return mismatch, and 10,652 live oracle errors. A preceding same-config native run had 147,538 functions, 147,389 exact functions, 10,481 missing/pending entries, 95 body mismatches, one no-return mismatch, and 10,631 errors. The placeholder repair materially changed the DSE-stage delta but did not improve the final parity score; the 20 additional body mismatches prevent treating that change as an accuracy win. The disabled AIF and Decompiler Switch analyzers explain most missing oracle entries, but their exact contribution is not yet separated in these totals.
- 10:09–10:12 UTC: correlated the event for native function `0x14035466d` with its source witness. The event was emitted while Shared Return materialized `0x14132FAF5` from a jump at `0x1447C4D60`; the new function at `0x14035466d` was a nested thunk-target creation, not the Shared Return target itself.
- 10:12 UTC: compared that event with Ghidra's `FUN_140354600.md` and `FUN_14132FAF5.md`. Ghidra keeps `0x14035466d` in `0x140354600`'s body and represents `0x14132FAF5` as an ordinary five-byte JMP function. Java `CreateThunkFunctionCmd.getReferencedFunction()` explicitly refuses a destination already contained in any function body. Native `create_function()` checked only for an exact function entry, so it could promote an interior address and cut it out of its current owner.
- 10:13–10:16 UTC: added the Ghidra ownership check to recursive thunk-target promotion and only mark a wrapper as a resolved thunk when the exact destination function exists. Added a regression where a jump destination is already owned by another function body.
- 10:17 UTC: adjusted the prior fall-through-repair test setup to create its known Ghidra jump-target function before creating the wrapper. This retains the body-repair assertion while avoiding a fixture ordering that made a not-yet-discovered target part of the wrapper body.
- 10:17–10:18 UTC: `services\analyzers\shared\build.bat --test` passed all 56 shared tests. `build.bat analyzer_cli` also passed and linked the updated CLI.
- 10:18:38 UTC: launched a third matched GTA5 native run with the same config and oracle, without AIF, Decompiler Switch, dashboard, or telemetry. At 10:21:00 UTC it had processed all 85,242 entry-point seeds, examined 7,096,100 flow addresses, decoded 6,183,961 instructions, and remained in `Disassemble Entry Points` finalization. Intermediate oracle counters showed 22,691 exact, 72,752 missing/pending, 13 body mismatch candidates, and 26 errors; final results are pending.

### Implementation Details

- The code change is localized to `create_function()` in [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm). Before recursively creating a decoded simple-thunk destination, it now checks `function_containing(target)`. If another function owns the address and there is no exact function entry, target promotion is skipped; the wrapper remains ordinary rather than being marked as a resolved thunk. This follows the explicit owner check in Ghidra `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java` (`getReferencedFunction()`, lines 360–378 in the inspected source).
- The regression `DoesNotCreateThunkTargetInsideExistingFunctionBody` in [`function_body_tests.cppm`](../services/analyzers/shared/tests/function_body_tests.cppm) creates an owner body and a direct-jump wrapper, then verifies that target ownership remains with the original function. The existing removal test now seeds the fixture's `body_root` first, matching the Ghidra function ordering in the checked-in oracle.
- Updated [`GHIDRA_PORT.md`](../services/analyzers/shared/GHIDRA_PORT.md) and [`README.md`](../services/analyzers/shared/README.md) to document the containing-function rule and its test coverage.

### Problems and Resolutions

- The first shared build/test after the owner check failed one pre-existing test. The fixture had not created its Ghidra-known `body_root` before creating the temporary jump boundary, so the wrapper itself was the current body owner of the target. Creating the target function before the wrapper restored the intended Ghidra ordering; the separate new regression now covers a genuine interior target.
- Two temporary test-diagnostic build attempts failed in about 4.6 seconds each: the first used an invalid compile-time format expression, and the second referenced a private address formatter / incorrect `SCOPED_TRACE` form. These diagnostics were removed; the focused test then passed.
- A full shared rebuild took about 86 seconds and reached 56 tests, with the one fixture-order failure above. A focused `ctest` rerun took 7.2 seconds and reproduced it; a filtered test executable took 0.5 seconds and identified the ownership ordering. The final incremental shared build/test took 16.4 seconds and passed all 56 cases.
- The current GTA5 pass is still running; no accuracy claim is made until its final error and body-range sets are compared with the two same-profile saved summaries.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Ghidra function-body evidence | [`FUN_140354600.md`](../tests/ghidra_analysis_oracle/data/report/gta5/FUN_140354600.md), [`FUN_14132FAF5.md`](../tests/ghidra_analysis_oracle/data/report/gta5/FUN_14132FAF5.md), and Java `CreateThunkFunctionCmd.getReferencedFunction()` | Ghidra contains the target block in the existing function body; Java rejects a referenced target already owned by a function. |
| Initial owner-check shared build/test | `services\analyzers\shared\build.bat --test` | Build succeeded; 55/56 tests passed. The fall-through fixture failed because its destination function was not seeded first. |
| Focused failure diagnosis | `ctest --test-dir build -R "^analyzer_shared_function_body_tests$" --output-on-failure` and the filtered test executable | Reproduced in 7.2 seconds; showed target `0x140001012` was still owned by wrapper `0x140001020` at the time the temporary boundary was created. |
| Corrected shared build/test | `services\analyzers\shared\build.bat --test` | Passed all 56 tests in 16.4 seconds. |
| Analyzer CLI rebuild | `build.bat analyzer_cli` | Passed and linked the updated analyzer CLI in about 32 seconds. |
| Third GTA5 owner-check comparison | `build\analyzer_cli.exe --exe GTA5.exe --config build\analyzer_cli_results\gta5_default_without_aif_switch_nop_jmp_fix.json --oracle build\analyzer_cli_results\gta5_ghidra_default_without_aif_switch\functions.json --allowed-errors 50000 --progress-json ... --summary-json ... --no-dashboard --no-telemetry` | Running at checkpoint. At 144.8 seconds, all seeds were processed and 6.18 million instructions decoded; final oracle metrics remain pending. |

### Performance and Process Reflection

- This follow-up began after the 10:06:27 UTC summary and reached the 10:22 UTC checkpoint in about 16 minutes wall-clock. Source comparison and event attribution took roughly 3 minutes; implementation plus fixture correction took roughly 4 minutes; the shared rebuild/test attempts took about 2 minutes total; analyzer CLI rebuild took about 32 seconds; the third GTA5 run had been active for about 2.5 minutes at the checkpoint.
- The prior complete native pass took 6m25s overall. Its per-analyzer aggregate timers do not sum to wall time because analyzers are event-driven and can run repeatedly; `Reference` reported 202.5 seconds, `Create Address Tables` 120.1 seconds, `Disassemble Entry Points` 95.8 seconds, and `Function ID` 58.6 seconds. This is an aggregate-time ranking, not an additive wall-clock decomposition.
- The latest build initially rebuilt 114 C++ module targets because `AnalysisContext` is shared. Subsequent test-only source edits were incremental and took under 17 seconds. The Windows command runner caps each synchronous wait window at 30 seconds, so the full native run uses one process session with occasional progress-file reads rather than repeated command restarts.
- Failed format/trace diagnostics were short but avoidable; a future focused test change should use existing GTest diagnostics or plain assertions instead of introducing ad hoc formatter instrumentation. No worktree conflicts or parallel-agent work occurred.

### Interim Outcome

- A source-backed root cause is now identified for at least one recurring GTA5 body mismatch and false function entry: native thunk-target recursion promoted an address already inside a function body, while Ghidra refuses that target in `CreateThunkFunctionCmd.getReferencedFunction()`.
- The code, focused regression, module documentation, and 56-test shared suite are updated. The third complete GTA5 comparison is still required to establish whether this reduces real default-run errors and preserves the under-15-minute runtime.
- Full backend tests, broader analyzer delta triage, final correctness judgment, and commit remain pending.

## Runtime-Parity Diagnostic Follow-up (2026-10-17 11:07 UTC)

### Execution Timeline

- 11:03 UTC: Confirmed the diagnostic Ghidra `Base.jar` built from the source checkout contains the opt-in Shared Return probes. An initial `:Base:jar` attempt failed in 29 seconds because the temporary parser caught `RuntimeException` while Ghidra's `AddressFormatException` is checked; the catch was widened. A subsequent focused Gradle invocation completed successfully in 24.0 seconds and reported all 35 tasks up-to-date.
- 11:05 UTC: Replaced only the three Shared Return diagnostic class files in the ignored `build/analyzer_cli_results/ghidra_12.1.3_dse_overlay` Base.jar. The installed Ghidra Base.jar hash remained unchanged.
- 11:05 UTC: A first small Ghidra smoke-launch attempt stopped before Python analysis because PowerShell treated the JVM's `JAVA_TOOL_OPTIONS` notice on stderr as a terminating error under `$ErrorActionPreference=Stop`; it took under one second and did not launch analysis. A second command-line construction was rejected before execution. The corrected smoke run used the PyGhidra wrapper, completed the integration executable's default profile with AIF and Switch excluded in 20.34 seconds, and reported 356 local functions.
- 11:06:23 UTC: Started a full GTA5 Ghidra analysis-only pass with the same `default` profile and AIF/Switch exclusions as the native run. It uses the isolated overlay and address-scoped JVM properties for owner `0x1402F1760`, jump source `0x1402F186F`, and target `0x1402EDAD0`. The process is still active; the wrapper log has only startup warnings so far.
- 11:07 UTC: Compared exact mismatch sets from the two latest complete native runs. Seven prior body mismatches disappeared and four new ones appeared, moving the count from 115 to 112. The exact-match count moved from 147,370 to 147,372; missing/pending moved from 10,480 to 10,481; total oracle errors moved from 10,652 to 10,645.
- 11:07 UTC: Classified all 112 body-mismatch messages: 55 are extra native body coverage, 35 expected bytes are owned by another native function, and 22 expected bytes are unclaimed. The bounded event history retains 109 body-mismatch event records: 103 attributed to `Disassemble Entry Points`, three to `Shared Return Calls`, and three to `Non-Returning Functions - Discovered`.

### Implementation Details

- No native runtime behavior was changed in this follow-up yet. The previous source-backed thunk ownership fix remains the latest native behavior change; its current and previous full-run artifacts are [`gta5_shared_return_target_owner_fix_20261017_summary.json`](../build/analyzer_cli_results/gta5_shared_return_target_owner_fix_20261017_summary.json) and [`gta5_thunk_target_repair_20261017_summary.json`](../build/analyzer_cli_results/gta5_thunk_target_repair_20261017_summary.json).
- Added temporary, opt-in diagnostics in the external Ghidra checkout's `SharedReturnAnalyzer.java`, `SharedReturnJumpAnalyzer.java`, and `SharedReturnAnalysisCmd.java`. System properties gate the logging. The probes record callback-set membership for the owner/source/target, target function lookup, jump scan-set membership, command scope, and whether a create-function request is issued. The Ghidra installation used for analysis is an ignored isolated overlay; the installed distribution was not modified.
- Rechecked native `default` configuration against Ghidra's `SharedReturnAnalyzer` source: both use “Assume Contiguous Functions Only” enabled and “Allow Conditional Jumps” disabled. Broader analyzer-option parity remains to be compared against the full Ghidra run.
- Read the original body algorithm in Ghidra `CreateFunctionCmd.getFunctionBody()` and `FollowFlow`: it excludes calls, follows instruction flows and fallthrough, stops at defined function symbols, and creates discontiguous bodies. Native `AnalysisContext::follow_function_body()` models those same major rules. The remaining mismatch therefore needs runtime scope/order evidence and targeted address-level comparison; it is not evidence that the algorithms are identical in every detail.
- The latest native evidence identifies `Disassemble Entry Points` as the source of most retained body-mismatch events. This elevates its placeholder/function-body repair scope and ordering to the primary investigation area; it is a focused hypothesis, not yet a confirmed root cause.

### Problems and Resolutions

- The first focused Ghidra build exposed a checked-exception compile error in temporary diagnostic code. Catching `Exception` fixed the source and the subsequent Gradle invocation succeeded. The final build check was incremental/up-to-date, so it confirms Gradle state but does not by itself prove a clean rebuild; the built classes were present in the source Base.jar and the overlay smoke run loaded the diagnostic properties.
- PowerShell's handling of JVM informational stderr caused the first smoke command to abort before launch. Re-running with a non-terminating error preference completed the actual PyGhidra smoke analysis. No project files or installed Ghidra artifacts were lost or modified by the failed attempt.
- One investigation command failed in 0.4 seconds due PowerShell rejecting an unexpanded Windows wildcard passed to `rg`; the query was narrowed to explicit files and subsequent source reads succeeded.
- A broad JSON serialization of the 1.4 MB native summary produced excessive output and was stopped; subsequent queries read only bounded mismatch fields and aggregate counters.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Ghidra diagnostic build | `gradlew.bat :Base:jar --no-daemon` | Passed in 24.0 seconds; 35 tasks were up-to-date. |
| Isolated Ghidra overlay integrity | SHA-256 comparison of overlay and installed Base.jar before/after | Overlay changed; installed Ghidra Base.jar remained at SHA-256 `DC106D97...DD1`. |
| PyGhidra smoke analysis | `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py --input services\\analyzers\\tests\\data\\test_analyzers_integration.exe --analyzers default --exclude-analyzers "Aggressive Instruction Finder,Decompiler Switch Analysis" --analysis-only` | Passed in 20.34 seconds; 356 local functions. |
| Native delta comparison | Parsed the previous and current full-run summary JSON `errors` and oracle counters | Seven body mismatches resolved, four introduced, net body mismatch count 115 to 112; exact functions 147,370 to 147,372. |
| Body mismatch grouping | Parsed 112 final oracle mismatch messages and bounded function-event history | 55 extra-coverage, 35 ownership, 22 unclaimed-byte cases; 103 of 109 retained events originate in Disassemble Entry Points. |
| Full GTA5 Ghidra matched-profile run | `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py --input GTA5.exe --analyzers default --exclude-analyzers "Aggressive Instruction Finder,Decompiler Switch Analysis" --analysis-only` with address-scoped JVM properties | Still running at this report checkpoint; no result is claimed yet. |

### Performance and Process Reflection

- This diagnostic follow-up has taken about 12 minutes wall-clock through the 11:07 UTC checkpoint. Exact focused command durations were 29 seconds for the initial failed Gradle compile, 24.0 seconds for the successful up-to-date Gradle check, 20.34 seconds for the successful small Ghidra smoke run, and under one second for each failed command construction/launch attempt. JSON comparison, source review, and Grafana/runtime setup occupied about 6 minutes by estimate; the full GTA5 Ghidra run has been active for about one minute at this checkpoint and is expected to dominate remaining time.
- The expensive full Ghidra run is being performed once because it can take many minutes and the address-level probe is specific to the unresolved target. The small integration smoke was run once to verify the isolated overlay and wrapper before starting GTA5.
- No subagents, extra worktrees, rebases, or parallel-file conflicts were used. The temporary Java diagnostics live in the user-authorized Ghidra source checkout and must be reverted from only those three files after the comparison, preserving the user's other Ghidra edits.
- The first smoke attempt wasted less than a second due shell stderr semantics. For future Python/JVM wrappers under PowerShell, keep native stderr non-terminating or redirect it before applying a stop-on-error policy.

### Interim Outcome

- The mismatch set is now quantified, and almost all retained body-mismatch event provenance points to native `Disassemble Entry Points`. This provides a concrete analyzer-specific path for comparison instead of treating all 112 errors as unrelated cases.
- One exact Shared Return target remains an unresolved cross-runtime example: native progress records creation of `0x1402EDAD0` from source `0x1402F186F`, while the all-analyzers oracle keeps that range under `0x1402F1760`. The address-scoped Ghidra run will establish whether the reduced matched profile schedules the same source/owner/target and requests creation.
- No new native fix has been made in this checkpoint. The pending Ghidra runtime comparison, concrete root-cause confirmation, targeted regression, and next full native oracle run remain outstanding.

## Deferred Call-Target Scheduling Checkpoint (2026-10-17 11:47 UTC)

### Execution Timeline

- 11:18:35 UTC: started an exact analyzer-list Ghidra GTA5 run. The run excluded Aggressive Instruction Finder and Decompiler Switch Analysis and explicitly requested the same 24 native default analyzer switches. Its analysis trace ran 23m13s and ended at 11:42:20 UTC; the Python process also had setup/teardown around that interval. It finished with 158,229 functions and 6,372,427 instructions.
- 11:22:27 UTC: Ghidra's `Disassemble Entry Points` callback completed in 199,802.7ms. It added 3,107 functions and decoded 6,187,555 instructions. The last complete native baseline added 3,020 functions and 6,183,961 instructions in 152,311.8ms, leaving an early-stage gap of 87 functions and 3,594 instructions.
- 11:35 UTC: inspected the complete Ghidra trace and found `Stack` consumed 886,826.7ms total across two algorithm passes (443,413.4ms each). The full Ghidra analysis trace lasted 1,393,166.3ms. This is runtime-cost evidence; Stack does not account for the earlier function-count divergence.
- 11:42-11:44 UTC: confirmed the isolated overlay still had the installed August `BytePatterns.jar`, even though the Ghidra source-built October jar contains Function Start Search stage telemetry. Copied the source-built jar into the ignored overlay and verified identical SHA-256 `5C085CEE91D9FAACAA1B65B6CE16F67EB83D949F668DF611B167B1C4DA12D65F`.
- 11:43 UTC: added the Ghidra queue behavior as a focused native regression. The first attempt failed in 24.2s because the test manually constructed a fixture path from the test-support directory. Switching to the shared fixture loader fixed the path; the next 9.8s run then failed on the expected red assertion: the first callee was visited before its caller return site.
- 11:44 UTC: changed `AnalysisContext::disassemble_flow()` to hold direct call destinations in a sorted deferred set and drain branch/fall-through work first. The shared module test target passed all 56 tests; the Disassemble Entry Points target passed all 14 tests, including the new caller-before-callee regression.
- 11:45 UTC: rebuilt `analyzer_cli.exe` successfully in approximately 55s. Started a telemetry-enabled, 50-minute-bounded native GTA5 default pass using the same full oracle and the updated call scheduling. At 11:46:31 UTC it was still in Disassemble Entry Points, with 4,626,930 instructions decoded, 85,231 functions, and 26 setup-time oracle errors among the bounded diagnostics. The pass is ongoing; these are not final totals.
- 11:47 UTC: rebuilt `:BytePatterns:jar` successfully (about 49s) and refreshed only the ignored Ghidra overlay jar. A second exact-profile Ghidra run that saves a profile-matched `functions.json` with current telemetry is pending until the native pass frees memory.

### Implementation Details

- `AnalysisContext::disassemble_flow()` now places direct call destinations into an ordered deferred-seed set. It exhausts the current branch and fall-through queue first, reports both immediate and deferred addresses as pending work, and includes deferred calls in cancellation/work-limit rollback decisions. The behavior follows Ghidra's `DisassemblerQueue.orderedSeedQueue` boundary while keeping the native per-seed flow cache.
- The new `AnalysisContextTest.DefersCallTargetsUntilCallerFallthroughIsDecoded` test uses `entry_point_delta` at `0x14000106c` in the existing PE fixture. It fails on the old FIFO behavior and passes after calls are deferred.
- Updated the shared analyzer and Disassemble Entry Points README/port documents to describe the partial queue compatibility and the remaining lack of full `InstructionSet` batching, dynamic flow overrides, and processor-specific delay-slot semantics.
- The exact-profile Ghidra run exposed an observability setup problem: `FunctionStartAnalyzer.java` already has `AnalyzerTelemetry.beginStage()` instrumentation, but the isolated runtime overlay still loaded the older installed BytePatterns jar. Its analyzer selection, total function count, and early DSE measurements are valid, but it did not export the Function Start phase counters. The overlay now contains the source-built BytePatterns jar; the next Ghidra run will export a complete profile-matched `functions.json` to an ignored build artifact directory.

### Problems and Resolutions

- The fixture test's first manual path was rooted at the wrong directory because `ANALYZER_FIXTURE_DIR` points to shared test support. Reusing `load_fixture("disassemble_entry_points")` and the fixture's known export address fixed setup without adding a second PE-loading path.
- The first runtime queue assertion failed as intended: a pointer comparison showed the call target iterator immediately preceding the return-site iterator. This confirmed an observable ordering difference before any full GTA5 rerun.
- The exact Ghidra trace had no Function Start stage spans despite those spans existing in source. The installed overlay was loading an older `BytePatterns.jar`; rebuilding that module and replacing only its jar in the ignored overlay corrected the runtime artifact without touching the installed Ghidra distribution.
- One attempt to locate the Java queue source used an incorrect package path and failed in 0.4s; narrowing with `rg --files` found `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/DisassemblerQueue.java`.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Shared context regressions | `services\analyzers\shared\build.bat --test` | Passed the shared function-body test target (56 test cases). Wrapper/build elapsed about 44.4s; CTest reported 7.88s. |
| Entry-point analyzer regressions | `services\analyzers\disassemble_entry_points\build.bat --test` | Passed all 14 cases after the fix. Final incremental wrapper/build elapsed about 34.1s including its returned session; CTest reported 1.01s. Two earlier attempts failed for fixture setup and the expected red ordering assertion, as recorded above. |
| CLI build | `build.bat analyzer_cli` | Passed and linked the changed shared analyzer code; approximately 55s across the build call and completion checks. |
| Source Ghidra BytePatterns build | `gradlew.bat :BytePatterns:jar --no-daemon --quiet --configure-on-demand` | Passed in approximately 49s. The output jar hash matches the overlay jar; installed Ghidra files were not modified. |
| Ghidra exact-profile runtime | `scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input <user GTA5.exe> --analyzers <explicit 24-analyzer native-default list> --analysis-only` | Completed in 23m13s. Ghidra telemetry: DSE +3,107 functions / 6,187,555 instructions in 199.8s; total 158,229 functions / 6,372,427 instructions; Stack aggregate 886.8s. Function Start Search stage metrics were absent because the overlay contained the old BytePatterns jar; an instrumented rerun is still required. |
| Native GTA5 default after deferred-call fix | `build\analyzer_cli.exe --exe <user GTA5.exe> --config build\analyzer_cli_results\gta5_default_without_aif_switch_nop_jmp_fix.json --oracle build\analyzer_cli_results\gta5_ghidra_default_without_aif_switch\functions.json --allowed-errors 50000 --progress-json build\analyzer_cli_results\gta5_deferred_call_queue_20261017_progress.json --summary-json build\analyzer_cli_results\gta5_deferred_call_queue_20261017_summary.json` | Running at checkpoint under the 50-minute default cap. At 11:46:31 UTC, progress JSON recorded 4,626,930 decoded instructions and 85,231 functions; final parity is not yet known. |

### Performance and Process Reflection

- This checkpoint covers about 40 minutes of wall time from the prior 11:07 UTC update through 11:47 UTC. The Ghidra analysis itself ran 23m13s; the native GTA5 pass was still active at about 2m50s. Focused C++ builds/tests consumed roughly 3 minutes across compiler work and wrapper startup; the source Ghidra jar build took about 49s. Exact trace review, configuration checks, and finding the stale BytePatterns overlay took about 10 minutes by estimate.
- The only full-size Ghidra analysis in this checkpoint was the exact-profile runtime pass, because it was needed for cross-runtime stage evidence. It produced valid analyzer-level DSE measurements but omitted Function Start phase metrics because the overlay did not yet use the source-built BytePatterns jar. The rerun will save a profile-matched function index so later native comparisons do not treat the all-AIF/Switch oracle as though the profiles matched.
- The first shared build rebuilt broad analyzer dependencies after the shared module interface changed; subsequent analyzer CLI linking reused the dependency graph. No formatting or static-analysis tools, full backend tests, subagents, extra worktrees, rebases, or file-conflict retries were used in this checkpoint.

### Interim Outcome

- A real Ghidra/native runtime ordering difference is now reproduced by a small test and fixed in native flow scheduling. Focused tests and the CLI build pass.
- The matched Ghidra run shows the DSE stage contributes only 87 of the roughly 10.7k final function-count gap. Remaining mismatches must be localized in later analyzers and their event-triggered callbacks; no global parity claim is made.
- Native GTA5 final counts, the updated Ghidra Function Start phase counters, address-level mismatch comparison, full backend test run, and final commit remain pending.

## Profile and Runtime Instrumentation Checkpoint (2026-10-17 11:54 UTC)

### Execution Timeline

- 11:49-11:52 UTC: the updated native GTA5 pass continued from DSE into `Create Address Tables` and `Reference`. At the latest sample it had been running 9.7 minutes, with 147,529 functions, 6,202,774 instructions, and 48 provisional oracle diagnostics. The active analyzer was `Create Address Tables`; this run still compares against the older mismatched inventory, so its error count is diagnostic only.
- 11:52 UTC: audited the old Ghidra report's recorded analyzer selection. It was an explicit list with 21 enabled analyzers and one unavailable request, `Constant Propagation`; it was not a verified exact match to the current native profile. The October 17 exact-list Ghidra run produced no function inventory because it used `--analysis-only`, so a new inventory export remains necessary.
- 11:53 UTC: compared address-table settings against the original Java source. Corrected the initial concern: native `address_table_minimum_entries=0` means compute Ghidra's probability threshold; on this PE it resolves to 2, matching `AddressTableAnalyzer.calculateMinimumTableSize()`. This is not a confirmed configuration mismatch.
- 11:54 UTC: added Ghidra-only instrumentation that records Function Start phase candidate, potential-candidate, disassembly, protected-code, and failed-postcondition address counts on the stage span and structured completion log. The measurements are captured before queued disassembly/function-creation callbacks can mutate program state.

### Implementation Details

- Changed the external Ghidra source `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java` to expose `StageScope.metric()`, which stores a numeric metric on both the span and completion log.
- Changed the external Ghidra source `Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java` to capture its five internal address-set sizes. These are candidate counts, not final function counts; Ghidra's existing `functions_delta` remains the post-dispatch result.
- The older address-table report and the C++ zero-sentinel behavior were checked against `AddressTableAnalyzer.calculateMinimumTableSize()` and `AddressTable.getThresholdRunOfValidPointers()`. The 1-in-a-billion threshold and minimum-of-two rule agree for this GTA5 image.
- The old saved oracle metadata describes a different explicit analyzer list and must not be used to claim exact-profile parity. A profile-matched full `functions.json` export using the rebuilt overlay is pending the active native pass.

### Problems and Resolutions

- A first scripted edit could not match the telemetry method because the Java source used CRLF newlines; it failed in under one second and made no file changes. Normalizing line endings for the anchored edit succeeded, and a focused `git diff` shows only the intended Java additions.
- An initial comparison treated native minimum `0` as an effective table size of zero. Source inspection showed it is a sentinel for the same probabilistic default Ghidra computes. This false lead was corrected before changing analyzer behavior.
- The existing oracle still represents a non-matching profile. The native run is allowed to finish for its phase timings, but its live oracle diagnostics are not treated as final mismatches.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Existing native focused checks | `services\analyzers\shared\build.bat --test`; `services\analyzers\disassemble_entry_points\build.bat --test`; `build.bat analyzer_cli` | Passed as recorded in the preceding checkpoint; the new Java telemetry edit does not alter native code. |
| Original address-table default | `AddressTableAnalyzer.java` (`calculateMinimumTableSize`) and native `CreateAddressTablesAnalyzer::minimum_entries_for()` | Both use the one-in-a-billion pointer-density threshold with a two-entry lower bound; GTA5 effective minimum is 2. |
| Analyzer-profile audit | Old `SUMMARY.md` under `build/analyzer_cli_results/gta5_ghidra_default_without_aif_switch` | Explicit selection, 21 enabled, `Constant Propagation` unavailable. This report is not the exact current native profile. |
| Java telemetry build | `gradlew.bat :Base:jar :BytePatterns:jar --no-daemon --quiet --configure-on-demand` | Pending; delayed until the native 16 GB process exits to avoid competing for memory. |
| Current native GTA5 pass | Progress JSON `build/analyzer_cli_results/gta5_deferred_call_queue_20261017_progress.json` | Running at 11:53 UTC: 9.7 minutes elapsed, 147,529 functions, 6,202,774 instructions; `Create Address Tables` active. |

### Performance and Process Reflection

- This checkpoint covers roughly 7 minutes of wall time. Most investigation was source/config reading and progress-JSON inspection; editing and validation setup took under one minute. The native process consumed about 16.1-16.5 GiB of working set, so the Ghidra build was intentionally postponed. No parallel agents or worktrees were used.
- One quick edit attempt failed on newline matching (<1s); one early parameter hypothesis was rejected by source evidence before any behavioral change. Avoiding a second heavyweight run while the native process is active prevents avoidable resource contention.

### Interim Outcome

- The user was right to question profile/settings parity: the saved oracle was explicitly selected and did not expose `Constant Propagation`, so its mismatches cannot be attributed solely to native algorithm behavior.
- One apparent setting difference (`address_table_minimum_entries`) is not real: native and Ghidra compute the same effective threshold for this binary.
- Function Start internal metrics are now instrumented at the original Ghidra source boundary. Building the overlay and exporting the exact-profile inventory are still pending; native mismatch conclusions remain provisional until that inventory is used.

## Native Completion and Ghidra Instrumentation Checkpoint (2026-10-17 12:05 UTC)

### Execution Timeline

- 11:43:03-11:54:44 UTC: the deferred-call native GTA5 run completed in 701.4s (11m41s wall clock), below its 50-minute ceiling. Final artifacts were 147,535 functions and 6,279,454 instructions. Compared with the old inventory it reported 10,645 diagnostics: 10,481 missing/pending functions, 112 body-range mismatches, and one no-return mismatch.
- 11:55 UTC: compared the complete sorted diagnostic message set against `gta5_shared_return_target_owner_fix_20261017_summary.json`. The sets are identical, as are the function/instruction counts and mismatch totals. The deferred-call ordering change therefore did not fix any GTA5 oracle mismatch; it added about 139s versus that prior run (701,399ms versus 561,961ms total elapsed). This finding is retained for a later decision about whether to keep the queue compatibility change.
- 11:56 UTC: built source Ghidra `:Base:jar :BytePatterns:jar` (44.5s, exit 0). Source tree is Ghidra 12.3 DEV while the headless installation is 12.1.3. Replacing the overlay's 12.1.3 `Base.jar` with the 12.3 jar caused `NoSuchMethodError: NumericUtilities.toPaddedHexString(int)` during import, before analysis; the installed distribution was not changed.
- 12:00 UTC: restored the overlay Base jar from the 12.1.3 installation and verified matching SHA-256. Rebuilt only source `:BytePatterns:jar` (26.5s, exit 0), copied it into the overlay, and verified the jar hash. `javap` confirmed the installed Base API used by the counters (`StageScope.attribute(String,long)`) is present.
- 12:01 UTC: stopped an early exact-profile run after file-size/hash differences suggested the installed and source x64 pattern corpora differed. Line-wise comparison proved the three examined XML files are identical after text decoding; size/hash differences were line-ending-only. No pattern behavior mismatch was established, and no pattern files were copied.
- 12:02 UTC: started a new exact analyzer-list Ghidra run with the instrumented source BytePatterns jar, the restored installed Base 12.1.3, and full `functions.json` output under `build/analyzer_cli_results/gta5_default_matched_ghidra_instrumented_20261017`. It exports one Markdown sample to limit report work. The run is active; its final profile inventory and internal Function Start counters are pending.

### Implementation Details

- The native deferred-call scheduling checkpoint made no change to the complete GTA5 mismatch set against the old inventory. The only reason to retain it would be the independently demonstrated Ghidra queue-order compatibility contract; no accuracy improvement has yet been observed on this binary.
- Ghidra `FunctionStartAnalyzer.java` now attaches these per-invocation address-set counts to Function Start spans: definite function candidates, potential candidates, disassembly addresses, protected code addresses, and failed postconditions. Counts are captured before deferred analysis-manager commands can mutate the program. The source-only `AnalyzerTelemetry.java` helper experiment was removed because it required a Base jar newer than the installed runtime.
- Ghidra source and installed pattern files have different byte lengths/hashes because their line endings differ; `Compare-Object` found no line-content differences in `patternconstraints.xml`, `prepatternconstraints.xml`, or `x86-64win_patterns.xml`. The overlay retains the installed files.
- Current native phase deltas are available in the completed summary: DSE +3,020 functions / 6,183,961 instructions in 230.4s; Shared Return Calls +49,479 functions; Subroutine References +9,784; Function Start Search +20 functions from 5,298 proposals (5,303 candidate records); and Non-Returning Functions - Discovered +1 function. These are the next stage-by-stage comparison anchors for the instrumented Ghidra inventory.

### Problems and Resolutions

- The source Base jar was incompatible with the installed Ghidra 12.1.3 runtime. Resolution: restored only the ignored overlay's Base jar from the installed 12.1.3 distribution, left the installation untouched, and limited the overlay replacement to BytePatterns.
- The apparent pattern corpus version mismatch was a false lead caused by newline encoding. Resolution: compared decoded lines and verified no textual pattern differences; no analyzer behavior or files were changed for this hypothesis.
- One quick SHA helper command used `SHA256.HashData`, unavailable in the PowerShell/.NET runtime, and failed in 4.1s. Direct sorted-array `Compare-Object` then showed no difference in the full oracle diagnostic message sets.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Native GTA5 default after deferred-call scheduling | `build\analyzer_cli.exe --exe <GTA5.exe> --config build\analyzer_cli_results\gta5_default_without_aif_switch_nop_jmp_fix.json --oracle build\analyzer_cli_results\gta5_ghidra_default_without_aif_switch\functions.json ...` | Completed in 11m41s: 147,535 functions, 6,279,454 instructions, 10,645 old-oracle diagnostics. Entire sorted diagnostic set equals the preceding native baseline. |
| Source Ghidra Base + BytePatterns build | `gradlew.bat :Base:jar :BytePatterns:jar --no-daemon --quiet --configure-on-demand` | Build succeeded in about 44.5s, but the 12.3 Base artifact was not runtime-compatible with the 12.1.3 installation and was not retained in the overlay. |
| Source Ghidra BytePatterns build | `gradlew.bat :BytePatterns:jar --no-daemon --quiet --configure-on-demand` | Passed in about 26.5s. The resulting jar hash matches the overlay copy. |
| Runtime API compatibility | `javap -classpath <overlay Base.jar> ghidra.app.plugin.core.analysis.AnalyzerTelemetry$StageScope` | Confirmed the installed 12.1.3 class has the `attribute(String,long)` overload used by Function Start instrumentation. |
| Failed Ghidra import attempt | `run_ghidra_python.bat ... --input <GTA5.exe> ...` with the 12.3 Base jar | Failed in 26.3s before analysis with `NoSuchMethodError: NumericUtilities.toPaddedHexString(int)`. |
| Ghidra Function Start instrumentation run | `run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input <GTA5.exe> --analyzers <exact native-default list> --output-dir build\analyzer_cli_results\gta5_default_matched_ghidra_instrumented_20261017 --max-functions 1` | Running after the compatible Base restoration; full inventory and telemetry counters not yet available. |

### Performance and Process Reflection

- Since the 11:54 UTC native completion, about 11 minutes have elapsed. Focused analysis and setup took roughly 4 minutes; the Ghidra build attempts consumed about 71 seconds, and the incompatible first runtime attempt consumed 26 seconds. The early stopped run used about one minute and was halted when the pattern-file hypothesis looked likely; normalized comparison disproved it. The current Ghidra runtime is a long validation step, expected to take about 23 minutes.
- The 16 GiB native process was fully finished before Gradle or Ghidra work began. No competing analyzer processes remain. The two failed investigations (Base version incompatibility and newline-only pattern file differences) are recorded because they cost time and changed the next approach.
- The previous full diagnostic array can be compared directly across runs; avoid using aggregate mismatch counts alone when evaluating future scheduling changes.

### Interim Outcome

- The native default completes in 11m41s, but its full old-oracle discrepancy set is unchanged by deferred-call scheduling. This is useful negative evidence, not a correctness fix.
- The old saved oracle's profile selection is not yet enough to certify exact parity. The current Ghidra run will provide a full function inventory and phase-level Function Start candidate counts with the requested analyzer selection.
- The instrumentation jar build now avoids replacing a newer Ghidra Base module into an older installed runtime. The current exact-profile analysis is still in progress; no mismatch reduction or final correctness claim is made.

## Profile-Matched Runtime Investigation Checkpoint (2026-10-17 12:08 UTC)

### Execution Timeline

- 12:06 UTC: inspected the active Ghidra processes and found that both a plain full inventory run and the instrumented full inventory run were analyzing the same GTA5 binary. Stopped only the redundant plain-run parent/worker (PIDs 35656/60384); the instrumented run (PIDs 25720/81360) remained active. This removes avoidable CPU and memory contention without interrupting the run that exports the required Function Start counters.
- 12:07 UTC: queried Tempo for service `ghidra-gta5-default-match-instrumented-20261017`; the process has emitted startup/legacy-registry spans, but the full analysis trace has not yet arrived. Loki has no stream for this service name, so stage telemetry remains pending until the analyzer spans are exported.
- 12:07 UTC: rechecked the completed native GTA5 summary and exact configuration. It contains 147,535 functions and 6,279,454 instructions. Against the older, profile-mismatched inventory it reports 112 body-range differences and 10,481 missing functions among 10,645 total diagnostics; the configuration explicitly excludes AIF and Decompiler Switch Analysis. These missing-function diagnostics are not treated as native regressions because the older oracle included additional analyzers.
- 12:08 UTC: compared the full sorted diagnostic set and entity counts from the current native run with the immediately preceding native baseline. They are byte-for-byte equal at the diagnostic-message level, and the current run is about 139 seconds slower. The deferred-call queue ordering experiment therefore provides no accuracy improvement on this GTA5 result and incurred a measurable runtime regression.
- 12:08 UTC: read the Ghidra `SharedReturnAnalysisCmd` and `CreateFunctionCmd` source. The Java command discovers jump targets in address order, calls `AutoAnalysisManager.createFunction(entry, false)` as candidates pass its boundary checks, and obtains bodies by `FollowFlow`. `CreateFunctionCmd.subtractBodyFromExisting()` then preserves shared code only within the interval from the new entry to the next overlapping function entry before subtracting existing bodies. Native source has an analogous candidate flow walk and transactional overlap carve, but current body-range error counts are still based on the older oracle and cannot identify a confirmed mismatch until the profile-matched inventory finishes.

### Implementation Details

- No native analyzer behavior was changed at this checkpoint. This is deliberate: the current native mismatch set is still being compared against an oracle with extra analyzers, and changing body ownership before profile matching would conflate configuration and algorithm effects.
- The current instrumented Ghidra run continues with the compatible installed 12.1.3 Base module and the source-built 12.3 DEV BytePatterns module in an ignored overlay. The plain duplicate is stopped; the instrumented inventory is still the only active analysis.
- Native `allow_shared_function_body=false` is part of the CLI profile, while Ghidra handles overlaps in `CreateFunctionCmd` according to existing function ownership and the new entry boundary. This is not yet proven to be a mismatched setting; the exact Ghidra option snapshot and native run must be compared before adjusting it.

### Problems and Resolutions

- A second plain Ghidra process remained alive alongside the instrumented run, despite the previous checkpoint describing one active run. This was discovered from `Win32_Process` command lines and confirmed to target a separate output directory. Its parent and Python worker were stopped; the instrumented worker remained active at about 0.8 GiB working set.
- Current Tempo queries show only short startup spans and the Loki selector reports zero streams. This is an observability-availability limitation during the active run, not an analysis failure; the planned exact inventory and source-level behavior comparison can still proceed, and Tempo will be queried again after analysis stages publish or finish.
- Existing body-range samples show distinct mechanisms: one missing byte at a valid fall-through instruction, two gaps where another native function currently owns the expected oracle range, and several cases of extra native ranges. These samples come from the old oracle and remain hypotheses, not confirmed exact-profile deltas.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Native run output | `build/analyzer_cli_results/gta5_deferred_call_queue_20261017_summary.json` | Completed in 701,399 ms (11m41s): 147,535 functions, 6,279,454 instructions, 10,645 diagnostics against the older inventory. |
| Native-run comparison | PowerShell JSON comparison of sorted `runs[0].errors[].message` and counts against `gta5_shared_return_target_owner_fix_20261017_summary.json` | No diagnostic-message or entity-count differences; current elapsed time is about 139s higher. |
| Ghidra duplicate control | `Get-CimInstance Win32_Process` followed by `Stop-Process -Id 60384,35656 -Force` for the plain duplicate only | Plain duplicate stopped; instrumented process pair 25720/81360 remained active. |
| Tempo stage availability | `search_tempo_traces` for `{ resource.service.name = "ghidra-gta5-default-match-instrumented-20261017" }` | Three short registry/startup traces were present; no analyzer-stage root trace yet. |
| Loki stage availability | `query_loki_stats` with `{service_name="ghidra-gta5-default-match-instrumented-20261017"}` | Zero matching streams in the requested interval. |
| Ghidra source comparison | Read `SharedReturnAnalysisCmd.java` and `CreateFunctionCmd.java` under the local Ghidra source checkout | Confirmed per-candidate function scheduling, `FollowFlow` body creation, and overlap-carving order; no code change made pending profile-matched results. |

### Performance and Process Reflection

- This checkpoint covers approximately 4 minutes of active work. Source inspection and JSON comparison took under 2 minutes; process inspection and duplicate cleanup took under 30 seconds; no build or test was run. The instrumented Ghidra inventory has been active for roughly 4 minutes and uses about 0.8 GiB resident memory after the duplicate was stopped.
- One redundant full analysis was allowed to run for roughly 2 minutes before detection. Process command lines and separate output directories made the duplicate apparent; future long runs should be checked for all matching `run_ghidra.py` command lines before launch, not only the originally recorded session ID.
- The deferred-call queue experiment was validated by complete diagnostic messages, not just aggregate counts, and its negative timing result is recorded. No parallel agents or worktree conflicts occurred.

### Interim Outcome

- There is measurable progress in establishing a valid comparison: the native default run completes in 11m41s, the active Ghidra run uses the exact analyzer list that excludes AIF and Switch, and the original Java body/overlap path has been traced to `FollowFlow` and `subtractBodyFromExisting()`.
- The earlier claim that all current body mismatches are algorithm mismatches is not supported yet. The saved oracle is profile-mismatched; the current source-instrumented Ghidra inventory and its full option snapshot are required before calling any delta confirmed.
- No correctness fix is claimed at this checkpoint. The instrumented Ghidra inventory remains in progress, and the next decision will be based on its actual function list, per-analyzer options and candidate counts.



## Fresh Profile-Matched Ghidra Inventory Checkpoint (2026-10-17 12:32 UTC)

### Execution Timeline

- 12:28-12:30 UTC: queried the active Ghidra trace and Loki logs. Analysis was still progressing through Data Reference at 12:27 UTC, with 158,240 functions and 6,372,427 instructions in the live program. The process then completed and exported its full functions.json.
- 12:30 UTC: inspected the generated summary. project.analyze() took 1,373.42 seconds (22m53s); the complete setup, analysis, report generation, and project save pipeline took 1,577.94 seconds (26m18s). The --max-functions 1 limit constrained Markdown reports only; the full inventory contains 157,846 functions.
- 12:30-12:31 UTC: compared the current Ghidra inventory against the prior inventory and re-evaluated the completed native CLI diagnostic set against the current inventory. The re-evaluation used the native run's complete address-level oracle diagnostics; it did not rerun native analysis or persist full native results.
- 12:31-12:32 UTC: parsed the GTA5 PE exception directory and decoded the 26 native-only analysis_setup entries to identify whether they were valid .pdata entries and whether Ghidra already owned their bytes.

### Implementation Details

- No C++ analyzer behavior changed in this checkpoint. The latest Ghidra output is [the fresh function inventory](../build/analyzer_cli_results/gta5_default_matched_ghidra_instrumented_20261017/functions.json) and its [run summary](../build/analyzer_cli_results/gta5_default_matched_ghidra_instrumented_20261017/SUMMARY.md).
- Ghidra enabled 21 analyzers. Its effective enabled-name set and option values match the preceding Ghidra run. Three requested names were unavailable in the installed 12.1.3 runtime: Constant Propagation, Function Start Pre Search, and Function Start Search In Functions. AIF and Decompiler Switch Analysis were not selected.
- The old Ghidra inventory had 157,965 functions; the fresh inventory has 157,846. Across these two runs, 151 old entries disappeared, 32 new entries appeared, 21 shared functions changed body ranges, and 8 shared functions changed kind/thunk/noreturn metadata. This drift is small relative to the native missing-function count but makes the exact oracle version/run a material comparison input.
- Reconstructing native function-entry membership from the previous CLI's exhaustive oracle errors yields 147,535 native functions. Against the fresh 157,846-entry inventory, the current diagnostic categories are 10,362 missing oracle entries, 51 native-only entries, 112 body-range mismatches, and 1 no-return mismatch (10,526 total). Every one of the 112 body-range mismatch addresses remains mismatched against the fresh Ghidra inventory.
- All 10,362 currently missing entries are not starts in the PE AMD64 exception directory. The earlier native oracle evidence shows only 249 of them have incoming references (1 call, 106 jumps, 143 data references); most have no incoming reference, no decoded instruction, and no native function-start candidate proposal. This rules out .pdata provider seeding as the direct explanation for the large missing-entry group and prioritizes the Function Start pattern pipeline and other instruction-independent Ghidra discovery paths.
- The 26 extra functions attributed to native analysis_setup are all exact, non-chained .pdata starts in executable .text. Twenty-five have AMD64 unwind flags 3 (EHANDLER and UHANDLER); one has flags 0. None of their addresses is covered by a Ghidra function body in the fresh inventory. Capstone confirms normal x64 function prologues at the entries. This isolates a smaller provider-seeding parity question; it does not explain the missing oracle entries.
- Native Tempo contains six analyzer.shared_return_calls.deferred_targets batches totaling 49,396 successful materializations across callbacks; that is a cumulative callback count, not a unique final function increase. Ghidra Loki stage snapshots do not attribute queued CreateFunctionCmd executions to the analyzer that scheduled them, so per-stage function deltas do not account for most of the final function-count growth. Ghidra command-queue instrumentation is still needed for direct runtime comparison.

### Problems and Resolutions

- The previous full functions.json and the new one are each about 98 MB; an attempted PowerShell ConvertFrom-Json read exceeded the default command window, and Windows PowerShell did not expose System.Text.Json.JsonDocument. Switched to Python's standard JSON parser, which loaded and compared both inventories in roughly 4-6 seconds.
- Address casing differs between uppercase Ghidra inventory entries and lowercase CLI diagnostics. The first comparison attempt did not normalize addresses and produced invalid counts; all reported re-evaluation results were recomputed with case-normalized addresses and now reconcile to the native run's 147,535 function count.
- The Ghidra process was already running from the previous checkpoint. It was allowed to finish; no second GTA5 analysis was launched.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Fresh Ghidra exact-profile analysis | scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input <GTA5.exe> --analyzers <native-default analyzer names excluding AIF and Decompiler Switch Analysis> --output-dir build\analyzer_cli_results\gta5_default_matched_ghidra_instrumented_20261017 --max-functions 1 | Completed; 21 enabled analyzers, 3 unavailable requests, 157,846 full inventory entries, 22m53s analysis, 26m18s full pipeline. |
| Analyzer configuration comparison | Python parse of both SUMMARY.md analyzer sections and option tables | 21 enabled names matched; no option value differences. |
| Ghidra inventory repeatability comparison | Python address/body/kind comparison of both functions.json files | 151 removed entries, 32 added entries, 21 body changes, 8 kind/thunk/noreturn changes. |
| Native diagnostic re-evaluation | Python reconstruction from native CLI's exhaustive missing/extra/body diagnostics plus the fresh Ghidra inventory | 10,362 missing, 51 extra, 112 body, 1 no-return mismatch; all body mismatch addresses persisted. |
| PE provider correlation | Python standard-library PE parser over GTA5 .pdata plus Capstone 5.0.7 disassembly of 26 setup extras | All 26 are non-chained runtime-function starts in executable .text; 25 have EHANDLER+UHANDLER flags; no Ghidra body owns them. |
| Focused build/tests | None in this checkpoint | No source behavior changed; no build or test was run. |

### Performance and Process Reflection

- This follow-up spans approximately 24 minutes from the previous 12:08 UTC report checkpoint. The Ghidra process accounted for 1,577.94 seconds of wall time, of which 1,373.42 seconds were automatic analysis. JSON inventory parsing/comparison took about 4-6 seconds per comparison after switching to Python. PE parsing and address correlation took under 2 seconds. No C++ build or tests were run because no native source was edited.
- The current Ghidra run was the only active full binary analysis. No duplicate Ghidra process or worktree conflict was present. One initial large PowerShell JSON conversion exceeded its command window; switching parser avoided a rerun of Ghidra.
- The native summary's per-run analyzer elapsed time is 663,905 ms (11m04s), while the top-level CLI pipeline elapsed time is 701,399 ms (11m41s); these are different scopes, not a summation error.
- For future runtime comparisons, add bounded aggregate metrics at Ghidra's AutoAnalysisManager.createFunction scheduling/execution boundary. Stage snapshots alone miss queued function-creation work and cannot explain the final 72,615-function increase from the pre-analysis inventory.

### Interim Outcome

- A fresh, effective-profile-matched Ghidra inventory is available. The native missing-entry set remains approximately 10.4k, and all 112 body-range mismatches persist; no correctness repair is claimed yet.
- The large missing group does not consist of PE .pdata starts. The next source/fixture investigation should prioritize the native Function Start corpus/phase/action handling and compare concrete non-.pdata Ghidra-only entries.
- The analysis_setup extras form a smaller reproducible .pdata case. Shared Return remains the other source of native-only entries. Full Ghidra command-queue attribution is still a telemetry gap.
- No full backend test suite or commit has occurred; both remain pending after correctness repairs.


## Function-Start Fixture and Runtime Attribution Checkpoint (2026-10-17 12:46 UTC)

### Execution Timeline

- 12:32-12:34 UTC: reviewed the native Function Start integration test after the focused test run failed with seven functions where the test expected five. Temporarily printed the final function entries, then restored the source byte-for-byte.
- 12:35 UTC: confirmed the two unaccounted entries were the exported raw-byte array addresses `0x140005000` and `0x140005010`; the ordinary Function Start marks remain `0x140005003` and `0x140005013`.
- 12:37-12:38 UTC: adjusted the test to assert both entry-point-created array exports and the two pattern-mark functions, and changed the expected total to seven.
- 12:38 UTC: rebuilt and ran the isolated Function Start test successfully.
- 12:39-12:46 UTC: reconstructed per-analyzer native deltas from the completed summary, queried the Ghidra trace and Loki, and inspected the Java Function Start and AutoAnalysisManager scheduling paths.

### Implementation Details

- Updated [the Function Start integration test](../services/analyzers/function_start_search/tests/function_start_search_tests.cppm) to distinguish the two exported byte-array entry addresses materialized by the included native `Disassemble Entry Points` analyzer from the two marked Function Start candidates. This corrects a stale function-count expectation; it does not change production analysis behavior.
- The completed native run reports 5,298 Function Start candidate proposals but only 20 newly materialized functions. Other large native deltas were 49,479 functions from `Shared Return Calls`, 9,784 from `Subroutine References`, 3,020 from `Disassemble Entry Points`, and 1 from `Non-Returning Functions - Discovered`.
- In Ghidra Java, `FunctionStartAnalyzer.FunctionStartAction.applyActionToSet()` also ignores a hit already owned by a function body and records a new entry only when the mark is outside a current function. The normal phase schedules `CreateFunctionCmd` through `AutoAnalysisManager.createFunction(AddressSetView, false)`. This means “candidate lies inside current function body” is not yet a proven native/Ghidra difference.
- Ghidra instrumentation currently places Function Start candidate-set sizes on the algorithm span, but `AnalyzerTelemetry.StageScope.complete()` only copies program-count deltas to its Loki completion log. The fetched trace contains 2,109 spans while its root reports 148,873 analyzer callback completions; the Function Start algorithm span was not present in the fetched trace. The currently available Loki completion record therefore lacks the candidate counts needed to compare the phase directly. Ghidra `AutoAnalysisManager.createFunction()` also queues commands without recording the scheduling analyzer, so generic analyzer-stage snapshots cannot attribute most deferred function creation.
- No production analyzer correction is claimed. The stale Function Start test expectation is repaired; the ~10.4k missing-entry root cause remains under investigation.

### Problems and Resolutions

- The isolated test initially failed because it assumed only three pre-existing entries plus two Function Start entries. The test also ran `Disassemble Entry Points`, which promoted two executable exported byte-array addresses at the array starts. Confirmed this by inspecting the exact final entry map; then added explicit assertions for the raw export addresses and updated the total to seven. The Ghidra-only fixture still independently reports exactly two pattern-created functions.
- A broad test invocation had previously completed without running the intended test. The module-local wrapper selected exactly one CTest executable and the named GoogleTest case, providing a narrow reproducible check.
- Ghidra trace data is incomplete for per-analyzer attribution: aggregate profile callback totals greatly exceed the spans returned by Tempo, and the Function Start stage counters are not present in its completion log. This is an instrumentation limitation, not evidence that Function Start did no work.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Initial focused test | `services\analyzers\function_start_search\build.bat --test --gtest_filter=AnalyzerPipelineTest.PatternSearchCreatesPositiveCandidate` | Failed in 2.5s: expected 5 entries, observed 7; the single test case ran and exposed the stale fixture count. |
| Entry-map diagnosis | Temporary test-only print followed by byte-for-byte restoration of the source file | Observed entries `0x140001000`, `0x140001080`, `0x140001100`, `0x140005000`, `0x140005003`, `0x140005010`, and `0x140005013`. |
| Corrected focused test | `services\analyzers\function_start_search\build.bat --test --gtest_filter=AnalyzerPipelineTest.PatternSearchCreatesPositiveCandidate` | Passed in 7.9s including incremental compilation; one GoogleTest case passed in 0.19s. |
| Native analyzer-delta extraction | Python standard-library parse of `build\analyzer_cli_results\gta5_deferred_call_queue_20261017_summary.json` | Function Start: 5,298 proposals/20 functions; Shared Return: 49,479; Subroutine References: 9,784; Entry Points: 3,020; Non-Returning Discovered: 1. |
| Ghidra runtime inspection | Tempo trace `b5e525bcec9f5ebab62a0b148c1046a3` and Loki query `{service_name="ghidra-gta5-default-match-instrumented-20261017"} |= "Function Start"` | Confirmed incomplete stage attribution; the single completion log had aggregate function counts but no Function Start candidate-set counts. |
| Ghidra source comparison | Read `FunctionStartAnalyzer.java`, `AnalyzerTelemetry.java`, and `AutoAnalysisManager.java` in the authorized Ghidra checkout | Confirmed the action's existing-function-body check and deferred `CreateFunctionCmd` scheduling path. |

### Performance and Process Reflection

- This checkpoint covered approximately 14 minutes of wall-clock time since the prior checkpoint. Source review and native summary extraction took under 3 minutes; Grafana trace retrieval and filtering took under 2 minutes; the exact focused test/build took 7.9 seconds. No GTA5 reanalysis was run.
- One temporary print edit was used to expose the final seven addresses. The exact original file bytes were saved and restored in a `finally` block before the permanent test assertion was changed; the final diff contains only the intended test change.
- The first focused test was valuable: it caught a stale expected count rather than an analyzer regression. A module-local wrapper is materially faster and more precise than the root `analyzer` test mode, which builds many analyzer test executables.
- No parallel agents, worktree conflicts, or duplicated GTA5 analysis occurred.

### Interim Outcome

- The function-start fixture test now passes and explicitly records the two external array-entry promotions that had inflated its count.
- The native/Ghidra entry-count gap remains 10,362 missing entries against the fresh matched-profile inventory, with 112 persistent body-range mismatches and 51 native-only entries. Per-analyzer counts show that shared-return and subroutine-reference paths dominate native function materialization; Function Start alone is not yet proven to explain the gap.
- The next diagnostic improvement is to expose aggregate Function Start candidate counts in Ghidra Loki logs and attribute deferred function-creation requests to their scheduling analyzer, then compare those counters with the native per-analyzer summary before selecting a production fix.
- Full backend tests and commit are still pending.


## Shared-Return Event-Scope Investigation Checkpoint (2026-10-17 12:56 UTC)

### Execution Timeline

- 12:46-12:48 UTC: inspected `Shared Return Calls` native candidate filters and the original `SharedReturnAnalysisCmd` scan/creation path for the recurring `0x1402EDAD0` discrepancy.
- 12:48-12:50 UTC: traced the native progress event to source jump `0x1402F186F` and confirmed the matched Ghidra oracle keeps that target block in `FUN_1402f1760`'s discontiguous body.
- 12:50-12:54 UTC: read the original `SharedReturnAnalyzer` and `SharedReturnJumpAnalyzer` callback contracts and queried the native and Ghidra Tempo traces plus Ghidra Loki stage records.
- 12:54-12:56 UTC: recorded the new event-scope hypothesis and its validation limits; no production source change or test was run in this checkpoint.

### Implementation Details

- No production behavior changed. The concrete address-level example is [the native live progress record](../build/analyzer_cli_results/gta5_function_event_scope_20261017_0313_progress.json), where Shared Return materializes `0x1402EDAD0` from `0x1402F186F`; the matched oracle's [function report](../build/analyzer_cli_results/gta5_default_matched_ghidra_instrumented_20261017/SUMMARY.md) records the range under entry `0x1402F1760`.
- The original Java has two `Shared Return Calls` analyzer instances. The function analyzer invokes `SharedReturnAnalysisCmd` for function-added/body-change addresses. The instruction analyzer scans only its code-added source set, collects destinations that are already functions, and passes that destination set to the parent analysis. In contrast, native `SharedReturnCallsAnalyzer::analyze()` unions function events and code-added jump destinations into one `selected_scan_functions` set and performs one contiguous scan from the combined scope. This is a confirmed callback-contract difference; its contribution to the GTA5 deltas is strongly suspected but still needs a profile-matched focused reproduction.
- Native Tempo for the completed GTA5 run reports 17 Shared Return callbacks. The initial callback carried 6,183,961 changed-code addresses plus function/body events, and its analyzer span reports a 49,383-function increase; across contiguous-target spans, 49,396 targets were materialized cumulatively. The same saved trace shows the first callback's broad input was followed by much smaller calls.
- The Ghidra trace contains only 2,109 spans while its root reports 148,873 analyzer callback completions. Loki contains many Ghidra Shared Return completion records, but the opt-in address marker query returned no rows; therefore the available Ghidra trace cannot yet establish whether Java included `0x1402F186F` in the relevant callback's jump scan set. Do not treat the callback-scope hypothesis as a confirmed root cause yet.
- The current profile-matched native comparison remains the previous completed result: 10,362 missing entries, 51 native-only entries, 112 shared-function body mismatches, and 1 no-return mismatch. The native run has not been repeated after this investigation.

### Problems and Resolutions

- A results-directory lookup was first run from the main checkout instead of the active worktree and failed immediately; rerunning it against the active worktree found the complete analyzer CLI artifacts.
- A source read accidentally addressed `CreateFunctionCmd.java` under the C++ worktree and failed immediately; the Java source was then read from the authorized Ghidra checkout.
- PowerShell rejected a wildcard passed to `rg` in a combined fixture search (under one second); the query was narrowed to explicit existing files.
- One Loki range query exceeded the datasource's 24-hour cost guardrail (under one second); subsequent queries used one-hour, fifteen-minute, or smaller windows. The empty marker result is an instrumentation/configuration limitation, not evidence that Java rejected the candidate.

### Validation

| Check | Command/evidence | Result |
| --- | --- | --- |
| Native callback profile | Tempo trace `cdfc4ce9b09e254bf3d76fe58d551de4` | 17 callbacks; first input 6,183,961 addresses and 49,383 function delta; 49,396 deferred target materializations cumulatively. |
| Ghidra callback profile | Tempo trace `b5e525bcec9f5ebab62a0b148c1046a3` and Loki service `ghidra-gta5-default-match-instrumented-20261017` | Trace is incomplete relative to its root callback count; address-scoped marker query returned no log rows. No exact source-in-scan-set conclusion is claimed. |
| Ghidra source comparison | `SharedReturnAnalyzer.java`, `SharedReturnJumpAnalyzer.java`, and `SharedReturnAnalysisCmd.java` in `GHIDRA_SOURCE_DIR` | Confirmed separate function and instruction callback paths; native currently merges both event families in one analysis call. |
| Native target provenance | `gta5_function_event_scope_20261017_0313_progress.json` | `0x1402EDAD0` was proposed by jump `0x1402F186F` and attributed to `Shared Return Calls`. |
| Focused C++ validation | None in this checkpoint | No production code changed; the earlier focused Function Start regression remains passing from the prior checkpoint. |

### Performance and Process Reflection

- This checkpoint took about 10 minutes wall-clock from 12:46 to 12:56 UTC. Source inspection and progress JSON lookup took about 3 minutes; Grafana trace/log querying and targeted result parsing took about 4 minutes; report update and synthesis took about 3 minutes. No build or test ran.
- Independent reads and Grafana queries were batched when possible. One Grafana request was rejected by the datasource's 24-hour range cap; four narrower windows completed immediately. Several sub-second path/query mistakes were recorded above; they did not trigger expensive work.
- No agents, worktree conflicts, rebases, duplicate GTA5 runs, or project builds occurred. The main remaining process cost is obtaining a complete address-scoped Ghidra callback trace; first verify JVM properties reach the running analysis before launching another 23-minute full analysis.

### Interim Outcome

- There is measurable progress: the mismatch is narrowed to a concrete native/Ghidra callback-scope difference, and a specific extra entry and source jump now anchor the next regression.
- No native correctness fix is claimed. Next, reproduce the separated-versus-merged callback behavior with a small fixture, confirm it against the Java fixture command, then change the native event handling only if the fixture demonstrates the oracle-compatible result. The full backend suite and commit remain pending.


## Stateful Boundary and Fallthrough Ordering Checkpoint (2026-10-17 13:30 UTC)

### Execution Timeline

- 12:56-13:05 UTC: rechecked the Shared Return implementation and the exact Java `SharedReturnAnalysisCmd` cache transitions. Added a regression for a backward candidate after a forward jump; its initial forms failed because the forward destination was already a function (so Java classified the source as a call) and then because a terminal destination was rejected before it could exercise the intended cache update.
- 13:05-13:13 UTC: corrected the fixture to use a new, nonterminal forward target. The focused test and complete Shared Return test executable passed. Updated the module port evidence and README with the stateful boundary-cache behavior.
- 13:13-13:21 UTC: rebuilt `analyzer_cli.exe` and ran the matched default GTA5 configuration against the 157,846-entry fresh Ghidra inventory. The run completed but still created `0x1402EDAD0`; a second run with boundary-state progress produced the same result and exposed the native cached values.
- 13:21-13:26 UTC: separated function-event and code-added scan ranges, moved range construction after known-target processing, and reran the complete Shared Return tests. The already-running CLI process still used the earlier executable and is now finishing its default run.
- 13:27-13:30 UTC: the address-level witness showed that the target source is handled in the function scope. A direct Java/C++ control-flow comparison found that Ghidra applies the boundary decision before `createFunction()` checks for a terminal, unmapped, or fallthrough target. Native previously ran `could_have_fallthrough_to()` before updating the boundary cache. Moved that rejection after the boundary decision and strengthened the regression; the focused test passed.

### Implementation Details

- Added `JavaFunctionBoundaryCache` and boundary-update provenance in [the Shared Return analyzer](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm). The cache now preserves the source jump that last refreshed each neighbor and the deferred-target progress phase records its previous/next entries, scope, and update sources. The CLI can therefore show the decision state alongside a real-time oracle error without writing complete analyzer results.
- The scan now builds function-event and code-added ranges independently and constructs those ranges after known-target flow repairs. Each scope starts its own boundary cache. This is a partial scheduler match; the native descriptor still coalesces both event families into one manager callback.
- Most importantly, the new target guards run after the boundary calculation, matching Java's `createFunction()` call order. A jump can update Java's cached next/previous entry even when the target is subsequently rejected because it is terminal, undecoded, unmapped, or reachable by fallthrough. The regression in [the Shared Return tests](../services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm) now exercises this case.
- Updated [the module README](../services/analyzers/shared_return_calls/README.md) and [port evidence](../services/analyzers/shared_return_calls/GHIDRA_PORT.md) to describe the cache rule, candidate rejection order, independent scan ranges, and live diagnostic fields.

### Problems and Resolutions

- The first native boundary-cache regression did not initially reproduce the intended order: an existing forward target was classified as a call and excluded from the contiguous jump scan. Replaced it with a new terminal target, which exposed that the native fallthrough guard ran too early. The final fixture now asserts that the terminal target is not created while its jump still updates the cache and prevents the later erroneous backward target.
- The first two matched GTA5 runs disproved the initial claim that stateful neighbor caching alone fixed `0x1402EDAD0`. Native still created it from `0x1402F186F`. The new progress snapshot showed native `previous=0x1402F1760` and stale `next=0x1402D3B20` (last updated by `0x1402D3A44`), while the corresponding Ghidra log showed `previous=0x1402ED9D0` and `next=0x1402F18B8`.
- Splitting scan ranges alone did not fix the target in the third, still-running GTA5 process. That executable predates the latest filter-order change, so its address result is not evidence against the new fix. A fresh full run after rebuilding the CLI is required.
- Two repeated Ghidra application-log searches and two JSON-progress reads were successful. Grafana trace data remained incomplete and was not used to claim these address-level facts; the evidence came from the local Ghidra `application.log` and native CLI progress JSON.

### Validation

| Check | Command/evidence | Result |
|---|---|---|
| Focused boundary regression | `services\analyzers\shared_return_calls\build.bat --test --gtest_filter=SharedReturnCallsIntegrationTest.PreservesCachedPreviousFunctionAcrossForwardJump` | Final version passed; the compile/test command took 29.1 seconds. Earlier fixture iterations failed in 12.4-15.4 seconds because they did not model the Java candidate path; each failure exposed and corrected a test setup issue. |
| Shared Return module suite | `services\analyzers\shared_return_calls\build.bat --test` | Passed after cache and scan-scope changes; CTest reported one executable, all registered cases passed. The compile/test wrapper took 23.4 seconds. |
| Analyzer CLI build | `build.bat analyzer_cli` | Passed; incremental wrapper runs took 10.6-19.2 seconds. The most recent CLI executable predates the final fallthrough-order fix. |
| GTA5 run before boundary witness | `build\analyzer_cli.exe --exe <GTA5.exe> --config build\analyzer_cli_results\gta5_default_without_aif_switch_nop_jmp_fix.json --oracle build\analyzer_cli_results\gta5_default_matched_ghidra_instrumented_20261017\functions.json ...` | Completed in 6m46s total. 147,320 native functions, 6,279,454 instructions, 147,007 exact oracle functions, 10,563 pending/missing, 10,877 oracle errors, 276 body-range mismatches, and 1 no-return mismatch. `0x1402EDAD0` remained a Shared Return extra. |
| GTA5 cache-witness run | Same exact profile/oracle, output `gta5_boundary_witness_20261017_*` | Completed in 7m48s total with unchanged counts. The witness recorded `0x1402EDAD0` from `0x1402F186F`, function scope, previous `0x1402F1760`, and next `0x1402D3B20`. |
| GTA5 scan-scope run | Same profile/oracle, output `gta5_scope_split_20261017_*` | Still running at 13:30 UTC after 5m51s; active phase `Create Address Tables`. At the latest snapshot: 147,216 exact, 10,450 pending, 3 body candidates, 1 no-return candidate, and 44 oracle errors. It uses the pre-fallthrough-order executable and is not the final validation of the newest fix. |
| Ghidra source/log comparison | `SharedReturnAnalysisCmd.java` lines containing the contiguous boundary cache and `createFunction()` / `checkIfCouldHaveFallThruTo()` | Confirmed the Java cache is updated before function creation applies target/fallthrough guards. Runtime log at `0x1402F186F -> 0x1402EDAD0` records Ghidra's earlier previous and next entries. |

### Performance and Process Reflection

- This checkpoint spans approximately 34 minutes from 12:56 to 13:30 UTC. Two completed GTA5 runs consumed 14m34s total CLI elapsed time; a third old-build run has consumed about 5m51s and remains active. The longest waits were the full analyses; they were justified because the target decision occurs in the first large Shared Return callback and the complete analyzer set is needed for profile matching.
- Four early focused-test iterations took 12.4-15.4 seconds each and exposed fixture mistakes; the corrected regression took 29.1 seconds including incremental compilation. Two broader Shared Return suite runs took 2.3 and 23.4 seconds, and the analyzer CLI rebuilds took 10.6-19.2 seconds.
- About 10 minutes were spent on source/runtime comparison, progress parsing, and fixture correction; about 2 minutes on builds/tests; the balance was GTA5 execution and finalization. These allocations are estimates from tool-call elapsed times and run-summary timestamps.
- Repeated immediate reads of the same progress artifact were needed to catch callback transitions. In future, use one structured progress snapshot per meaningful phase and prefer a narrower GTA5 profile after the complete default run identifies the relevant upstream callback.
- No parallel agents, worktree conflicts, rebases, or duplicated edits occurred. No full backend suite or commit has been performed; both remain pending until the latest correctness fix is measured.

### Interim Outcome

- The per-candidate cache model was not enough; the confirmed additional defect was filtering a candidate before Ghidra would update its boundary cache. The focused regression now passes with the Java operation order.
- The latest fix has not yet been measured on GTA5. The current full run is from the preceding executable. After it exits, rebuild the CLI, run the same matched default profile, compare the exact target and overall missing/extra/body deltas, and continue addressing any remaining oracle differences before full backend validation and commit.


## Second Shared-Return Scope Checkpoint (2026-10-17 14:17 UTC)

### Execution Timeline

- 14:08-14:10 UTC: compared the completed `gta5_fallthrough_order_20261017` run with its `gta5_scope_split_20261017` control and extracted bounded summary counters.
- 14:10-14:12 UTC: reviewed native scheduler event coalescing, Shared Return's separate Java function/instruction analyzer contracts, and Ghidra `CreateFunctionCmd` overlap repair.
- 14:12-14:14 UTC: queried the live Ghidra database read-only for functions between `0x1402F18B8` and `0x1402F194F`, target ownership and incoming references at `0x1402EDC40`, and confirmed the current Ghidra process has no diagnostic trace properties set.
- 14:14-14:15 UTC: rebuilt and ran the focused Shared Return test executable with the existing-body, multi-range-target, and body-change thunk cases selected; the CTest executable passed.
- 14:16-14:17 UTC: started a fresh matched-profile GTA5 Ghidra analysis-only run in the isolated 12.1.3 overlay with address-scoped Shared Return trace properties for owner `0x1402F18B8`, source `0x1402F194F`, and target `0x1402EDC40`. At this checkpoint it had run for about 30 seconds and remained active.

### Implementation Details

- No analyzer implementation changed in this checkpoint. The latest native full run remains [the fallthrough-order run](../build/analyzer_cli_results/gta5_fallthrough_order_20261017_summary.json): 147,441 functions, 6,279,454 instructions, 147,220 exact oracle matches, 10,448 missing/pending entries, 178 body-range mismatches, one no-return mismatch, and 10,670 total oracle errors. The prior scope-split control had 147,446 functions, 147,219 exact matches, 10,447 missing/pending entries, 180 body mismatches, one no-return mismatch, and 10,675 errors. The net change is five fewer total errors, two fewer body mismatches, four fewer native-only entries, one more exact match, and one additional missing/pending entry; this is a modest aggregate improvement, not a broad correctness breakthrough.
- An exact comparison of saved error-message sets found eight previous error records absent from the latest run and three new records. Four absent records were Shared Return native-only entries (`0x1402EDAD0`, `0x140F91438`, `0x141212E54`, `0x141013B39`); body mismatches tied to three of those also disappeared. One other body mismatch at `0x141013B34` changed from bytes owned by an extra entry to unclaimed bytes, so that function remains mismatched. These are error-record changes, not eight fully corrected functions.
- For `0x1402EDC40`, native progress [records Shared Return materializing the target](../build/analyzer_cli_results/gta5_fallthrough_order_20261017_progress.json) from function-scope backward jump `0x1402F194F`. Before that callback, `FUN_1402F18B8` had acquired two body ranges, including `0x1402EDC40-0x1402EDCF5`; creating the extra function then reduced that owner to its hot range. The fresh matched oracle expects the cold range to remain part of `FUN_1402F18B8`.
- Read-only inspection of the open Ghidra database confirmed the same two discontiguous body ranges, exactly one incoming reference to `0x1402EDC40` (the same unconditional jump), no `ColdEntries` map, no other function entry between the owner and jump source, and no fallthrough predecessor at the target. Ghidra `CreateFunctionCmd` would subtract an overlapping body range when asked to create the entry, matching the native behavior, so an unconditional native guard against a target already owned by a function would contradict the Java contract and the existing `CreatesExactEntryInsideExistingFunctionBody` regression.
- The new leading hypothesis is therefore callback scope/order: Ghidra likely did not run its function analyzer for `FUN_1402F18B8` after the discontiguous body became complete, while the native coalesced callback did. It remains a hypothesis until the isolated instrumented Ghidra run reports whether that owner/source/target was present in the callback set and whether Java reached `createFunction()`.
- The current interactive Ghidra instance is version 12.1.3 and has 169,884 functions, while the matched default oracle has 157,846; the count difference is consistent with the interactive database having a broader analyzer history. Its system properties were unset, so its current state cannot provide the missing callback history. The new isolated analysis uses the same binary SHA-256 (`9bd5e3e471900734d605aefbb0de3a931b021c16b1ea0a2dff7cdc44d6ed2f63`) and version 12.1.3 as the matched oracle.

### Problems and Resolutions

- The Ghidra source permits creating a function entry inside another body's discontiguous range and explicitly repairs the overlap. This rules out a safe general-purpose “do not create inside existing body” fix; the existing native regression intentionally verifies that valid Java behavior.
- The first broad summary serialization emitted over a megabyte of nested JSON and obscured the needed facts. Subsequent extraction selected only the summary's aggregate counters and top analyzer durations.
- One PowerShell `rg` invocation passed an unexpanded `*.asm` path and failed in under one second with Windows path error 123. Re-running with explicit source paths succeeded. This was a command construction issue, not a repository or build failure.
- The full Ghidra callback trace is not available in the already-open application because its JVM properties are null. The issue is addressed by the separately launched PyGhidra run, which picked up all three requested `JAVA_TOOL_OPTIONS` properties; the analysis result is still pending.

### Validation

| Check | Command/evidence | Result |
|---|---|---|
| Aggregate native comparison | Parsed `gta5_scope_split_20261017_summary.json` and `gta5_fallthrough_order_20261017_summary.json` | Latest run improved total oracle errors from 10,675 to 10,670 and body mismatches from 180 to 178; missing/pending moved from 10,447 to 10,448. |
| Ghidra body and reference check | Read-only `run_script_inline` against `GTA5.exe`; queried function entries and `ReferenceManager` around the selected addresses | Owner body is `[0x1402EDC40-0x1402EDCF5] [0x1402F18B8-0x1402F1953]`; target has one unconditional-jump xref, no cold-map mark, and no exact function entry. |
| Focused Shared Return build/test | `services\analyzers\shared_return_calls\build.bat --test "--gtest_filter=SharedReturnCallsIntegrationTest.CreatesExactEntryInsideExistingFunctionBody:SharedReturnCallsIntegrationTest.CreatesTargetFromCrossBoundaryJumpInMultiRangeFunction:SharedReturnCallsIntegrationTest.CreatesThunkTargetFromFunctionBodyChangedCallbackAndMultiRangeBody"` | Passed. Wrapper elapsed about 30.0 seconds; CMake configure/generate took 27.2 seconds and CTest reported the executable passed in 1.15 seconds. |
| Instrumented Ghidra run | `scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input <GTA5.exe> --output-dir build\analyzer_cli_results\gta5_shared_return_scope_trace_20261017 --analyzers default --exclude-analyzers "Aggressive Instruction Finder,Decompiler Switch Analysis" --analysis-only`, with the isolated overlay and the three address trace properties | Started successfully and confirmed `JAVA_TOOL_OPTIONS` reached both JVM startup stages. It was still active after the first 30-second wait; no callback-scope result is claimed. |

### Performance and Process Reflection

- The recorded active work window for this checkpoint is about 9 minutes (14:08-14:17 UTC): roughly 7 minutes of source/runtime investigation, 30 seconds for the focused build/test, and at least 30 seconds to launch the fresh Ghidra analysis. The previous report section ended at 13:30 UTC, so the intervening 38 minutes are not allocated by stage in this checkpoint rather than retrospectively guessed. No new GTA5 native run was needed because the latest complete run already supplies the post-fix aggregate comparison.
- The focused test command caused CMake to regenerate the preserved build graph and emit 41 dyndep-generation steps before running the selected test executable. That setup was more expensive than the 1.15-second CTest run; the next Shared Return check can use the built test executable directly if the source remains unchanged.
- One initial wildcard search failed in under one second; an overbroad JSON extraction completed in about 1.6 seconds but produced excessive output. Narrow property selection and explicit paths made the subsequent checks quick. No production code was edited, no parallel agents/worktree conflicts occurred, and no full backend suite or commit has been performed.

### Interim Outcome

- The latest change reduced GTA5 oracle errors by five, but the broad difference remains about 10.7k entries and 178 body-range mismatches. The exact overlap case is not yet a proven defect in the Java behavior; the callback-scope difference is now the main testable question.
- The focused Shared Return tests pass. The address-scoped matched-profile Ghidra run is in progress; its callback-set and create-request logs will decide whether to change native scheduling or continue with another candidate/filter discrepancy. Full backend tests and commit remain pending until correctness improves.


## Body-Range Cause Triage Checkpoint (2026-10-17 14:26 UTC)

### Execution Timeline

- 14:17-14:20 UTC: monitored the isolated matched-profile Ghidra job. At 14:26 UTC the PyGhidra worker was still consuming CPU with about 1.36 GB (1.27 GiB) resident memory; its output directory had not yet been finalized. No process restart was attempted.
- 14:20-14:23 UTC: split the latest 178 body-range mismatches by ownership evidence: 128 include extra native-owned coverage, 27 have bytes currently assigned to another function, and 23 have unclaimed bytes.
- 14:23-14:26 UTC: traced one body-expansion case across oracle function reports and the matched oracle inventory. The oracle has entries `0x1403E174F` and `0x14423EB9E`, both absent from the latest native run; the neighboring `0x1403E16EC` native body additionally claims `0x1403E1758-0x1403E1777`.

### Implementation Details

- No production code changed in this checkpoint. The latest completed native default run remains `gta5_fallthrough_order_20261017`: 147,441 native functions, 6,279,454 instructions, 147,220 exact oracle matches, 10,448 missing/pending entries, 178 body-range mismatches, one no-return mismatch, 43 native-only entries, and 10,670 total oracle errors. The previous control had 10,675 errors, so the aggregate gain is five errors; this is not yet a broad correctness improvement.
- The body mismatch breakdown sums to all 178 cases: 128 extra native coverage cases, 27 ownership conflicts, and 23 currently unclaimed ranges. The next diagnostic priority is the extra-coverage majority, while preserving the separate Shared Return hypothesis from the preceding checkpoint.
- The concrete example is a chain of small functions. The oracle reports `0x143A5B9C1` as transferring to `0x14423EB9E`; its last instruction is `JMP qword ptr [RSP - 8]`, after a sequence that places the constant address `0x14423EB9E` on the stack. `0x14423EB9E` then directly jumps to `0x1403E174F`. That target contains a short body with a non-contiguous epilogue. The matched oracle JSON contains both missing entries, while the native summary reports the extra range on `0x1403E16EC`. This makes computed-jump resolution or the analyzer phase that materializes that target a concrete lead, but does not yet prove which component is responsible.
- The Ghidra function reports used for instruction-level inspection are the broader historical reports under `tests/ghidra_analysis_oracle/data/report/gta5`; address membership was separately confirmed in the matched-profile `functions.json`. The open GUI database has a broader analysis history and is not treated as a profile-matched runtime oracle.
- The earlier address-scoped Ghidra run for `0x1402EDC40` is still active. Its process is consuming CPU, but neither its target-specific callback marker nor final output has appeared yet. The absence of a marker so far is inconclusive: the candidate could be pending in a later phase, or the analysis could fail to reach the instrumented path.

### Problems and Resolutions

- The fresh Ghidra output directory is created only during report finalization, so checking it before completion produced a missing-path message. Process inspection confirmed that the worker remained active; this was not treated as an analysis failure.
- A report lookup initially used the worktree's oracle-report path, but the detailed GTA5 Markdown reports are in the main checkout. Re-running with the correct read-only path succeeded in under five seconds.
- Two exploratory commands used guessed paths: `SubroutineReferencesAnalyzer.java` (the Ghidra class is `FunctionAnalyzer.java`) and a nonexistent `summary.json` beside the matched `functions.json`. Both failed in under two seconds and did not alter files.
- The candidate chain crosses an indirect stack-based jump, so a direct-call-only explanation would be premature. The next step is to compare Ghidra's `FunctionAnalyzer`/reference behavior and native computed-flow handling, then reproduce this exact transfer shape in a small fixture before changing analyzer behavior.

### Validation

| Check | Command/evidence | Result |
|---|---|---|
| Latest native default oracle comparison | `gta5_fallthrough_order_20261017_summary.json` and its progress artifact | Completed in 9m11s; 10,670 total oracle errors and 178 body mismatches. |
| Body mismatch classification | Parsed the latest mismatch evidence in the summary | 128 extra-coverage, 27 other-owner, and 23 unclaimed-range cases. |
| Matched-oracle membership | `rg -n -i '1403e174f|14423eb9e' build/analyzer_cli_results/gta5_default_matched_ghidra_instrumented_20261017/functions.json` | Both entries are present in the matched oracle inventory and absent from native discovery. |
| Instruction-level report inspection | `FUN_143A5B9C1.md`, `FUN_14423EB9E.md`, and `FUN_1403E174F.md` under the GTA5 oracle report directory | Confirmed the stack-based computed jump followed by a direct tail jump; these reports are supporting context from the broader historical export. |
| Focused Shared Return regression suite | Command recorded in the preceding checkpoint | Passed in 30.0s total wrapper time; no code changed since that test. |
| Instrumented matched-profile Ghidra run | Address-scoped `run_ghidra.py` invocation recorded in the preceding checkpoint | Still active at 14:26 UTC after about 9m30s; output and target callback decision pending. |

### Performance and Process Reflection

- This checkpoint spans about nine minutes from 14:17 to 14:26 UTC. Roughly four minutes went to summary classification and process monitoring, three minutes to instruction-level oracle inspection, and two minutes to report evidence collection. No build or test was run because no source changed.
- The active Ghidra job had used about 9m30s wall-clock and was at approximately 718 seconds of process CPU time and 1.36 GB (1.27 GiB) resident memory at that sample. The earlier progress snapshot estimated about 23 minutes for a full matched analysis, so this was within its expected window.
- Several quick path mistakes took under five seconds total. Avoiding repeated broad `git diff --stat` and JSON output is a concrete improvement for the next checkpoint; targeted address searches are more efficient and easier to review.
- No parallel agents, worktree conflicts, rebases, or duplicate GTA5 native runs occurred. The full backend suite and commit remain pending.

### Interim Outcome

- The overall result remains materially mismatched: 10,670 oracle errors, despite completing comfortably under the requested 50-minute analysis cap. The latest change's five-error improvement is too small to claim the correctness goal is close.
- A useful new lead links two missing entries to one stack-based computed jump and a neighboring body expansion. The next implementation decision should follow a small Ghidra/native reproduction and source comparison, not a GTA5-wide heuristic. The address-scoped Ghidra trace remains active; full backend validation and commit are still pending.


## Ghidra Reference-Path Source Check (2026-10-17 14:30 UTC)

### Execution Timeline

- 14:26-14:28 UTC: read Ghidra `FunctionAnalyzer.java` and the matching native `SubroutineReferencesAnalyzer`; verified that Ghidra's analyzer only creates functions from call-flow references.
- 14:28-14:30 UTC: read Ghidra `OperandReferenceAnalyzer.java`, its `isUsedForCalculation()` guard and `createFunctions()` hook, then compared them with the native Reference analyzer's candidate validation and disassembly path. Rechecked the matched oracle's recorded analyzer selection and current Ghidra worker status.

### Implementation Details

- No production code changed. The source comparison rules out a tempting but incorrect fix: Ghidra's `OperandReferenceAnalyzer.createFunctions()` is intentionally a no-op, with `AutoAnalysisManager.createFunction()` commented out. The native Reference analyzer's decision to disassemble validated operand targets without directly creating a function is therefore consistent with the Java behavior.
- Ghidra's `FunctionAnalyzer.addedCore()` explicitly filters to instructions whose flow type is a call and then to references marked as calls. The native `SubroutineReferencesAnalyzer` likewise accepts only call-flow instructions and call references. Neither analyzer alone explains how the oracle materializes the entry behind the stack-based computed jump.
- The matched Ghidra `SUMMARY.md` records an explicit 21-analyzer selection, with Reference's `Subroutine References` option enabled; it does not list AIF or Decompiler Switch Analysis. The native run's `Function Start Search After Code` and `After Data` phases are disabled, and those names are also absent from the matched Ghidra analyzer list. No clear after-code profile mismatch is established by this evidence.
- This narrows the next check to the actual pattern and scheduler route: determine whether Function Start Search recognizes `0x14423EB9E` from its bytes before the Reference analyzer discovers the operand target, or whether a later Ghidra path makes it a function. Instrument the address decision in the native Reference/Function Start pipeline or reproduce the bytes as a small fixture before changing behavior.
- The isolated Ghidra job remained active at 14:30 UTC, about 13m23s after launch; its embedded worker had accumulated about 1,038 seconds of CPU and about 0.94 GB (900 MiB) resident memory. At 14:30:45 UTC it was still active after about 14 minutes, with 1,099 CPU seconds and 1.83 GB (1.70 GiB) resident memory. Its final output directory still did not exist, so no callback result is claimed yet.

### Problems and Resolutions

- A source-level suspicion that native Reference omitted Ghidra's pointer-driven function creation was disproved: the corresponding Java method is intentionally disabled. This avoided adding behavior that would diverge further from Ghidra.
- The matched Ghidra report has an explicit analyzer list rather than the literal `default` preset. Its summary and function inventory confirm the run selected 21 analyzers with AIF and Decompiler Switch absent, but the current evidence does not establish every sub-analyzer's invocation timing.
- The address-scoped Ghidra run was not instrumented for the new `0x1403E174F` chain; it targets the separate Shared Return case at `0x1402EDC40`. It can still answer the earlier callback-scope question, but a later small fixture or a new address-scoped run is needed for this chain.

### Validation

| Check | Command/evidence | Result |
|---|---|---|
| Ghidra call discovery source | `FunctionAnalyzer.java` in Ghidra `Features/Base` | Confirms function creation uses direct call-flow references; calculated jumps are not handled here. |
| Ghidra operand target behavior | `OperandReferenceAnalyzer.java`, `isUsedForCalculation()` and `createFunctions()` | Confirms pseudo-validated targets may be disassembled, while direct function creation is intentionally disabled. |
| Native port comparison | `services/analyzers/subroutine_references/src/subroutine_references.cppm` and `services/analyzers/reference/src/reference.cppm` | The corresponding call-only filter and disassemble-only operand path are consistent at this boundary; no fix applied. |
| Matched profile | `build/analyzer_cli_results/gta5_default_matched_ghidra_instrumented_20261017/SUMMARY.md` | Records 21 enabled analyzers and excludes AIF/Decompiler Switch; Function Start After Code/Data are not listed. |
| Instrumented Ghidra job | `run_ghidra.py` process and output directory inspection | Still active after 13m23s; no final artifacts or target-specific callback decision yet. |

### Performance and Process Reflection

- This source-comparison follow-up took about four minutes wall-clock. Around two minutes were source reads, one minute profile verification, and one minute process/status/report collection. No build or test ran because the source check rejected the suspected code change rather than validating one.
- The Ghidra worker remains the only long-running command. Two meaningful samples show growth from 1,038 seconds CPU and 0.94 GB resident memory after 13m23s to 1,099 seconds CPU and 1.83 GB after about 14 minutes. No repeated status polling loop was used; checks were taken at meaningful progress intervals.
- The most useful process improvement was checking the original Java method body before treating a port comment as a confirmed mismatch. This eliminated a plausible but invalid change in under four minutes.

### Interim Outcome

- No newly verified functions were corrected during this source check. The aggregate latest result remains one more exact match than the preceding control and five fewer total error records, with 178 body mismatches and 10,448 missing entries.
- The stack-based jump chain remains a concrete reproduction candidate, but its responsible phase is unresolved. The next action is to inspect Function Start pattern behavior and the native candidate/proof outcome for that address, then add a focused fixture if the hypothesis survives.


## Profile Audit and Runtime Status Checkpoint (2026-10-17 14:35 UTC)

### Execution Timeline

- 14:30-14:32 UTC: rechecked the still-running address-scoped Ghidra analysis and captured process CPU, memory, and invocation details.
- 14:32-14:34 UTC: compared the Ghidra analyzer configuration excerpt with the exact native GTA5 config and reviewed the native Constant Propagation module contract.
- 14:34-14:35 UTC: confirmed the Ghidra process remained active and updated this report; no implementation change was made.

### Implementation Details

- No analyzer code changed in this checkpoint. The last completed native default-without-AIF/Switch run remains at 9m11s wall time, 6,279,454 instructions, 147,441 native functions, 147,220 exact oracle matches, 10,448 missing oracle entries, 178 body mismatches, one no-return mismatch, 43 native-only entries, and 10,670 total error records. The previous control had 10,675 total error records, so the five-record reduction is small and does not establish broad correctness progress.
- The body-range mismatch split remains 128 cases with extra native coverage, 27 ownership conflicts, and 23 unclaimed ranges. The `0x143A5B9C1` computed stack-jump chain is a concrete candidate but has not yet been proven as the cause of a native defect.
- The fresh Ghidra summary records 21 enabled analyzers and lists `Constant Propagation`, `Function Start Pre Search`, and `Function Start Search In Functions` as requested but unavailable. The native config `build/analyzer_cli_results/gta5_default_without_aif_switch_nop_jmp_fix.json` sets `constant_propagation` to `true`. The native module README says it ports Ghidra's `ConstantPropagationAnalyzer`/`SymbolicPropogator`, while the Ghidra run did enable `x86 Constant Reference Analyzer`. This makes the phrase �profile matched� incomplete until the analyzer-name/registration mapping is resolved; Constant Propagation may affect downstream consumers even though its own native summary reported no entity delta.
- The isolated Ghidra trace launched at 14:16:45 UTC with `--analyzers default --exclude-analyzers "Aggressive Instruction Finder,Decompiler Switch Analysis" --analysis-only` remained active at 14:35:23 UTC. Its worker had accumulated 1,528 seconds of CPU and used about 3.5 GB resident memory. The command had emitted no terminal output and produced no finalized report directory, so there is no target-specific Shared Return decision yet.
- The current Ghidra job has no corresponding Grafana Tempo/Loki trace or log stream in the queried interval. Local process and Ghidra application-log checks remain the available progress evidence for this run.

### Problems and Resolutions

- A new comparability caveat was found: the native run explicitly enables Constant Propagation while the recorded Ghidra run lists that requested analyzer as unavailable. The analyzer exists as a native module and its README identifies the Java source it ports, but this checkpoint did not establish whether Ghidra registration, naming, or the selection script caused it to be unavailable. No behavioral toggle was made; the next step is to resolve the mapping before attributing deltas to implementation defects.
- The Ghidra trace continues to run longer than the initial estimate and provides no progress on stdout. It was left running because it is still consuming CPU and the target analysis can answer the isolated callback-scope question. No duplicate job was launched.

### Validation

| Check | Command/evidence | Result |
|---|---|---|
| Native run configuration | `build/analyzer_cli_results/gta5_default_without_aif_switch_nop_jmp_fix.json` | Confirms AIF/Switch disabled and native Constant Propagation enabled. |
| Ghidra effective analyzer selection | `build/analyzer_cli_results/gta5_default_matched_ghidra_instrumented_20261017/SUMMARY.md` | Confirms 21 enabled analyzers and three unavailable requested names, including Constant Propagation. |
| Native Constant Propagation contract | `services/analyzers/constant_propagation/README.md` and `src/constant_propagation.cppm` | Confirms it is a p-code propagation stage with `code_added`/`function_added` triggers, not a no-op; mapping remains to be source-verified against the current Ghidra runtime selection. |
| Active Ghidra job | Process 65000 and command session 75861 | Still active at 14:35:23 UTC; no final artifacts or target callback result. |
| Grafana evidence | Tempo/Loki query for the active job interval (previous checkpoint) | No trace/log stream found for this job. |

### Performance and Process Reflection

- This checkpoint took approximately five minutes wall-clock. About two minutes were spent reading the recorded analyzer selection and native config, one minute checking the module contract, and two minutes checking runtime state and maintaining this report. The relevant PowerShell inspections completed in under three seconds; the session status wait took ten seconds. No build or test ran because no source changed.
- The active Ghidra process has now consumed about 18m38s wall-clock and 25m28s of CPU time, with memory around 3.5 GB; CPU time exceeding wall time indicates multi-threaded work. The command still has no visible progress output, which limits observability. A future instrumented run should export telemetry before launch and report phase/target progress locally.
- No retries, duplicate Ghidra run, parallel agents, worktree conflict, rebase, or source edit occurred. Full backend tests and commit remain pending.

### Interim Outcome

- No additional oracle mismatch has been fixed or confirmed in this checkpoint. Current correctness remains materially short of the goal, and no claim of near-complete matching is warranted.
- The immediate work is to resolve the Constant Propagation profile mapping, wait for the address-scoped Ghidra trace to finish, then choose a small reproducible mismatch whose exact Java/native phase can be observed. Full backend tests and commit remain pending.

### Follow-Up: Constant Propagation Mapping Resolved (2026-10-17 14:37 UTC)

The apparent profile mismatch from the prior checkpoint is resolved at the source-registration level. Ghidra's `X86Analyzer` extends `ConstantPropagationAnalyzer`, passes `"x86"` to its base constructor, and is named `x86 Constant Reference Analyzer`; the base analyzer marks x86 as claimed, so the generic `Constant Propagation` analyzer is unavailable for this architecture by design. The native implementation splits that behavior into `Constant Propagation` (p-code facts) and `X86 Constant Reference Analyzer` (LEA reference materialization from those facts). Both native stages being enabled is therefore an architectural split of the same x86 path, not evidence that the native comparison ran an extra independent Ghidra analyzer. Behavioral equivalence of the split still needs to be verified at candidate/event scheduling and output level.

Evidence read in this follow-up: Ghidra `Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java`, `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java`, native `services/analyzers/constant_propagation/src/constant_propagation.cppm`, and `services/analyzers/x86_constant_reference/src/x86_constant_reference.cppm`. The active Shared Return Ghidra job remains live at 14:36:47 UTC, with about 1,634 seconds process CPU and 3.4 GB resident memory; no final artifacts have appeared.

### Progress Checkpoint: GTA5 Run and Ghidra Trace Packaging (2026-10-17 14:49 UTC)

#### Task Statement
Continue the existing correctness task: reduce native analyzer differences against the GTA5 Ghidra oracle, use matched runtime evidence where possible, preserve current analyzer behavior, and later run the explicitly requested backend tests before committing verified changes.

#### Execution Timeline

- 14:49 UTC: Re-read the most recent native summary and Ghidra fixture report. The latest GTA5 run completed in 551,094 ms (9m11s wall-clock; 516,171 ms / 8m36s analyzer time) with no timeout. It found 147,220 exact oracle functions, 10,448 missing functions, 178 body-range mismatches, one no-return mismatch, and 43 native-only functions (10,670 total tolerated oracle errors).
- 14:49 UTC: Checked the exact mismatch `0x1402EDC40` against the local Ghidra application log. The log confirms that `0x1402EDC40` is inside `FUN_1402F18B8`'s non-contiguous Ghidra body and that `0x1402F194F` has an unconditional jump reference. The native live-oracle event attributes the separate function proposal to Shared Return Calls.
- 14:49 UTC: Audited the instrumented Ghidra source and the Base.jar used by the isolated fixture run. The source contains opt-in trace hooks, but `javap` found no trace property or marker strings in the overlay's Base.jar. Thus the fixture run's lack of callback markers is explained by a stale, uninstrumented jar; it is not evidence that the callbacks did not run.
- 14:49 UTC: Confirmed that the current `test_body_ranges.exe` report is a different fixture shape: Ghidra reports six functions and no multi-range `body_root`. The older `body_ranges_oracle` JSON was produced from bytes whose hash differs from the current executable, so it is not a valid reproduction.

#### Implementation Details

No native analyzer code was changed in this checkpoint. The source-level comparison remains focused on Ghidra `SharedReturnAnalysisCmd`'s stateful `functionAfterSrc`/`functionBeforeSrc` cache and the native `JavaFunctionBoundaryCache` in `services/analyzers/shared_return_calls/src/shared_return_calls.cppm`. The next concrete step is to build Ghidra's modified `:Base:jar`, place it only in the isolated analysis overlay, and rerun an address-scoped probe before proposing a native behavior change.

#### Problems and Resolutions

- **Trace hooks absent from runtime:** The source was instrumented, but the selected overlay's Base.jar predates those source edits and contains no trace strings. Resolution: rebuild the Base module and verify the jar with `javap` before using it.
- **Fixture mismatch:** The currently checked-in generated PE and the prior oracle artifact do not share a binary hash; the current run has no body-range case. Resolution: do not treat the old output as evidence; create or adapt a fixture after the runtime trace is operational.
- **No confirmed fix in this checkpoint:** One live-oracle mismatch is confirmed, but the Ghidra callback decision for that exact address is not yet captured. No speculative guard or blanket behavior change was applied.

#### Validation

- Native GTA5 analysis: completed, status `completed_with_tolerated_errors`, 551,094 ms elapsed, 10,670 errors under a configured 50,000-error tolerance.
- Ghidra small fixture: completed in approximately 13.9 seconds with 21 enabled analyzers and zero unavailable requested analyzers; six functions exported. It did not reproduce a multi-range function.
- Runtime trace package check: `javap -classpath <overlay>/Ghidra/Features/Base/lib/Base.jar -c -p ghidra.app.plugin.core.function.SharedReturnAnalyzer`; no trace hook/property strings found.
- One earlier PowerShell inspection command failed immediately with a parser error (`Empty pipe element`); the corrected inspection succeeded. No native build or test ran during this checkpoint.

#### Performance and Process Reflection

This status/investigation checkpoint took about five minutes wall-clock (estimate from the 14:44–14:49 UTC interaction window). The GTA5 analyzer run took 8m36s internally and 9m11s wall-clock. The latest recorded slowest analyzer totals were Create Address Tables ~173.4s, Disassemble Entry Points ~143.1s, Reference ~30.4s, Function ID ~24.6s, Constant Propagation ~22.5s, and Shared Return Calls ~17.7s. The prior Ghidra trace job was stopped after ~23 minutes because it used the wrong profile and the uninstrumented runtime could not answer the target callback question. The 13.9-second fixture run was not repeated. No parallel agents, worktree conflicts, rebases, or duplicate source edits occurred.

#### Final Outcome

The last complete GTA5 default run is comfortably below the user's 50-minute correctness limit, but correctness is not close enough to call done. This checkpoint confirmed one exact body-range mismatch and found why the attempted Ghidra callback trace was silent. No mismatch has been fixed yet in this checkpoint. Rebuild and validate the instrumented Base.jar, capture the exact candidate decision, then make a narrowly scoped fix only if the runtime comparison supports it. Full backend tests, including `FunctionReportGenerationWritesAllOracleStyleFiles`, and the requested commit remain pending.

### Progress Checkpoint: Version-Matched Ghidra Runtime Trace (2026-10-17 15:09 UTC)

#### Execution Timeline

- 14:49–15:09 UTC: Rebuilt and verified Shared Return trace classes against the installed Ghidra 12.1.3 libraries. The source archive shipped with that installation supplied the exact matching versions of SharedReturnAnalyzer.java, SharedReturnJumpAnalyzer.java, and SharedReturnAnalysisCmd.java.
- gradlew.bat :Base:jar in the 12.3 DEV source checkout succeeded in 35 seconds, but its output cannot be mixed into the 12.1.3 runtime.
- Two attempts to build a full 12.3 runtime did not produce a distribution. gradlew.bat buildGhidra failed in 4m18s because the local dependency mirror lacked setuptools; gradlew.bat buildGhidra -x createGhidraStubsWheel ran 4m52s and hit the same Python packaging dependency. The second attempt also compiled many unrelated SLEIGH processors. Stopped pursuing full distribution packaging and used the installed 12.1.3 source archive instead.
- Patched temporary source copies under build/analyzer_cli_results/ghidra_12.1.3_shared_return_instrumentation, compiled three classes against 217 installed JARs, and updated only the isolated build/analyzer_cli_results/ghidra_12.1.3_dse_overlay/Ghidra/Features/Base/lib/Base.jar. Compilation succeeded in 3.7 seconds; javap verified the trace methods and decision marker in the updated jar. An uninstrumented jar backup is retained next to it.
- Ran the current small PE fixture once through scripts/run_ghidra_python.bat: 22.1 seconds total, six functions, 1.85 seconds in Ghidra auto-analysis. The application log now contains function and instruction callback hits, command scope, a target inside an existing function body, and the later jump-to-call transition. This verifies instrumentation delivery; it is not a reproduction of the GTA5 backward-jump mismatch.
- Verified the Downloads GTA5.exe file hash exactly matches the open GUI Ghidra program's executable. The GUI program currently has 169,884 functions, so its analyzer/profile state is not the 157,846-function oracle state and was not used for the decision.
- Started a separate analysis-only run at 2026-10-17T15:06:44.774Z, using the matching 21-analyzer selection and the exact GTA5 probe addresses (owner=0x1402F18B8, source=0x1402F194F, target=0x1402EDC40). Its PowerShell watchdog enforces a 3,000-second limit. At 15:08:53 UTC it was still running, using approximately 1,600 MB, with about 246 seconds of CPU time; the target-specific markers had not appeared yet.

#### Implementation Details

This checkpoint changes no native analyzer code. It creates temporary, ignored build artifacts only: exact 12.1.3 source copies with address-scoped diagnostics, a compiled-class directory, a patched isolated Base.jar, a backup of that jar, and a watchdog launcher for the current analysis. The native candidate phase still reports that Shared Return Calls proposed the separate entry at 0x1402EDC40; the new run is intended to show whether the original Java callback included the owner/source and whether its cached boundary test requested the same creation.

#### Problems and Resolutions

- Version mismatch: The user-supplied Ghidra source checkout is 12.3 DEV while the GTA5 oracle snapshot was generated with Ghidra 12.1.3 PUBLIC. Resolution: compiled the exact Java sources from the installed 12.1.3 Base-src.zip against that installation's JARs, then patched only a separate 12.1.3 overlay.
- Full distribution packaging: Both full-build attempts were blocked by the missing locally mirrored setuptools package. No native source error was reported by the 12.3 Base module compile. The broad distribution build was stopped because it compiled unrelated processor definitions and did not help the exact-version runtime path.
- Temporary tooling mistakes: apply_patch targeted the main checkout instead of the worktree; the patch did not apply, so a checked replacement script edited only the temporary extracted sources. The first javac response file used Windows backslashes, which Java interpreted as escapes; using forward slashes fixed it. The first jar -C update omitted a repeated -C before each entry; repeating the option updated all three classes. A JavaScript wrapper string initially had an unescaped backtick and did not launch a command; the corrected wrapper started the watchdog normally.
- No native fix yet: There is still one confirmed concrete Shared Return body-range mismatch, but no correctness change has been made without the exact callback decision.

#### Validation

| Check | Result |
|---|---|
| gradlew.bat :Base:jar | Passed in 35 seconds; compiles the modified 12.3 source checkout only. |
| gradlew.bat buildGhidra | Failed after 4m18s at Python stubs packaging; local setuptools wheel unavailable. |
| gradlew.bat buildGhidra -x createGhidraStubsWheel | Failed after 4m52s at the same packaging dependency. |
| Exact 12.1.3 trace-class compile | Passed in 3.7 seconds using all 217 installation JARs. |
| Overlay Base.jar contents | Passed: javap finds callback trace methods and candidate_decision; original jar backup retained. |
| Small Ghidra trace fixture | Passed once in 22.1 seconds; markers show both Shared Return analyzer types and actual command behavior. |
| GTA5 trace run | In progress under a 50-minute watchdog; no target decision yet as of 15:08:53 UTC. |
| Native analyzer tests/build | Not run in this checkpoint because native source was unchanged. |

#### Performance and Process Reflection

This checkpoint spans approximately 20 minutes. Estimated time distribution: about 9m10s waiting for two failed Ghidra distribution builds, under 1m for the targeted Base module compile, about 2m for extracting/patching/compiling/instrumenting 12.1.3 classes, about 22s for the small fixture run, and the remaining time on source/profile checks and preparing the exact GTA5 run. Each failed build was expensive because buildGhidra schedules broad distribution tasks; the better path was discovered only after checking the installed 12.1.3 source archive. No parallel-agent or worktree conflicts occurred. The active exact-profile GTA5 run is the only long-running task.

#### Interim Outcome

Runtime trace delivery is now proven on a matching-version Ghidra installation, and the exact GTA5 analysis is underway with the correct analyzer set and probe addresses. The last completed native GTA5 comparison remains 147,220 exact functions, 10,448 missing, 178 body mismatches, one no-return mismatch, and 43 native-only functions. No native mismatch has been fixed yet in this checkpoint. The next step is to inspect the exact Java callback scope and boundary decision, then make a narrowly supported fix and verify it with a focused fixture before another full native comparison.

### Progress Checkpoint: Shared Return Conditional-Edge Semantics (2026-10-17 15:22 UTC)

#### Execution Timeline

- 15:06:44 UTC: Started a version-matched Ghidra 12.1.3 analysis-only run with the 21-analyzer GTA5 oracle profile and a 3,000-second watchdog.
- 15:11:01 UTC: The instrumented Java SharedReturnAnalysisCmd reached the disputed jump 0x1402F194F -> 0x1402EDC40. It reported previous_function=0x1402ED9D0, next_function=0x1402F1954, and crosses_previous_function=false; the command therefore did not request a function at the target.
- Approximately 15:17 UTC: Removed the native contiguous-pass conditional-incoming veto after confirming that Ghidra only filters the candidate's own conditional flow in that pass. Added a regression case where an earlier unconditional candidate with a conditional sibling edge must still seed the boundary cache.
- Approximately 15:20 UTC: First focused build compiled, but CTest found the new fixture setup attempted to insert a duplicate conditional reference. The executable instruction had already emitted that flow reference. Changed the test to assert the automatic reference instead.
- 15:22 UTC: The focused analyzer wrapper and CTest passed: 24 of 24 Shared Return Calls tests.

#### Implementation Details

- Updated services/analyzers/shared_return_calls/src/shared_return_calls.cppm to remove the unsupported conditional-destination filter and its progress/OpenTelemetry counters. Ghidra's SharedReturnAnalysisCmd contiguous scan selects unconditional source jumps and does not reject one because a distinct conditional reference reaches the same destination.
- Expanded PreservesCachedPreviousFunctionAcrossForwardJump in services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm with an unconditional candidate that also has a conditional incoming edge. This covers the cache-seeding case that the removed filter skipped. Renamed the direct behavior test to CreatesContiguousTargetDespiteConditionalJumpIncomingFlow.
- Corrected the Shared Return README, port notes, and fixture documentation to describe the Java source-level option. Updated the Ghidra fixture report generator; its checked-in output still needs regeneration.
- The GTA5 trace establishes the exact Java decision, but the native rerun with the fix has not yet completed. The 10,670-error native checkpoint remains the baseline; no improvement count is claimed yet.

#### Problems and Resolutions

- The first PowerShell build call omitted the current-directory prefix and exited in 0.58 seconds because PowerShell did not resolve the batch file. Reran through the explicit call operator.
- The first CTest run failed one new test during setup (add_reference returned false) because define_instruction had already emitted the reference. Replaced duplicate insertion with an assertion over the generated reference; the second CTest run passed.
- Two JavaScript tool wrappers failed before launching commands: one had an unescaped backtick (SyntaxError), and the next assumed btoa existed in the isolated runtime (ReferenceError). Switched to a direct PowerShell script.
- One documentation replacement script stopped when a later expected block was already changed by an earlier partial pass. The preceding replacements had been written; checked each file and completed remaining edits with narrower replacements.
- A broad git diff inspection included thousands of lines of pre-existing worktree changes and was truncated. Switched to targeted file excerpts and rg queries.

#### Validation

| Check | Result |
|---|---|
| build.bat shared_return_calls --test from PowerShell without current-directory prefix | Failed in 0.58 seconds at command resolution; no build ran. |
| Explicit PowerShell call to build.bat shared_return_calls --test, initial run | C++ compilation succeeded; CTest failed 1 of 24 cases due duplicate reference setup. Total wait was about 40.5 seconds. |
| Explicit PowerShell call to build.bat shared_return_calls --test after setup correction | Passed; 24 of 24 tests, CTest 0.42 seconds, wrapper total 16.2 seconds. |
| Exact Ghidra trace for 0x1402F194F -> 0x1402EDC40 | Confirmed Java keeps 0x1402ED9D0 as the previous boundary and rejects creation. Full analysis-only run remains active under watchdog. |
| Full native GTA5 rerun with the new code | Pending. |
| Full backend tests, including FunctionReportGenerationWritesAllOracleStyleFiles | Pending. |
| Commit | Pending. |

#### Performance and Process Reflection

This checkpoint spans about 15 minutes 34 seconds from the start of the exact Ghidra run through 15:22 UTC. The Ghidra run remained active for that interval, so most elapsed wall time was concurrent waiting and source/runtime inspection. The native focused build and tests used about 57 seconds across two attempts, plus roughly 1 second for the final test execution. Implementation and targeted documentation edits took about 3 minutes (estimate); source comparison, oracle/runtime inspection, and interpreting the trace took about 7 minutes (estimate). Tool-wrapper mistakes and a partial documentation replacement consumed about 1 minute (estimate). No agents, worktree conflicts, rebases, or unrelated concurrent edits occurred. For similar investigations, record candidate-only Java traces before starting a full binary run and prefer existing build wrappers with explicit PowerShell invocation.

#### Interim Outcome

One concrete port mismatch is corrected and covered by a focused regression test, and the focused Shared Return Calls suite passes. The correction is consistent with the Ghidra 12.1.3 source. The full GTA5 rerun is still required to determine whether this behavior change fixes the observed 0x1402EDC40 error and reduces the total mismatch count. Overall oracle correctness, the requested full backend suite, and the final commit remain unfinished.
### Progress Checkpoint: Conditional-Edge Fix and Correct Oracle Overlap Setup (2026-10-17 15:32 UTC)

#### Execution Timeline

- 15:25:39 UTC: Confirmed the exact-version Ghidra 12.1.3 GTA5 trace was still using CPU under its 3,000-second watchdog. The Java application log last recorded analyzer activity at 15:21:17 UTC; the PyGhidra process remained active, so the run was treated as slow rather than hung.
- 15:26 UTC: Rebuilt `shared_return_calls` and ran its focused CTest through `build.bat`; all 24 tests passed in 0.42 seconds. Total wrapper duration was 17.1 seconds.
- 15:27 UTC: Built the analyzer CLI target through `build.bat analyzer_cli` so the full executable linked the corrected analyzer; build completed in 6.4 seconds.
- 15:27 UTC: A native run attempt exited in 0.21 seconds because the worktree does not contain the ignored 100-MB GTA5 oracle file. Confirmed the authoritative file exists at the main checkout path and is readable.
- Approximately 15:28 UTC: Started a pass with the full oracle but initially retained `require_all_functions=true`. Its progress file identified 169,485 expected entries, including functions from AIF and Decompiler Switch, which are intentionally disabled in this default profile. Stopped this unsuitable pass after 2 minutes 25 seconds, before it could produce a final report.
- Approximately 15:30 UTC: Created `build/analyzer_cli_results/gta5_shared_return_overlap_20261017.json` with `require_all_functions=false` and separate progress/summary output paths. Restarted the default pass against the same full oracle; it is currently active.
- 15:32 UTC: The corrected pass had processed 21,504 of 85,242 initial seeds, inspected about 3.08 million flow addresses, and decoded about 2.75 million instructions. Early oracle counters are provisional; the final comparison is pending.
- During this checkpoint, queried Grafana Tempo for the prior native run. It confirms a 9:11 overall duration, 8:36 analyzer duration, 480 spans, 10,670 raw oracle errors, and analyzer timings led by Create Address Tables (~2:51) and Disassemble Entry Points (~2:24).

#### Implementation Details

- Rebuilt and validated `services/analyzers/shared_return_calls/src/shared_return_calls.cppm` after the conditional-incoming veto removal and explanatory comment. The focused regression now asserts that a distinct conditional incoming edge does not suppress an unconditional contiguous candidate or its boundary-cache update.
- The exact Ghidra run remains active with probe addresses for the disputed predecessor, target owner, branch source, and destination. Its earlier address trace confirmed Java had `previous_function=0x1402ED9D0`, `next_function=0x1402F1954`, and rejected creating `0x1402EDC40`; native had created that extra entry with a different boundary cache in the baseline.
- The full GTA5 oracle has 169,485 entries. The earlier profile-matched default oracle had 157,846. The previous total of 10,670 errors decomposes to 10,448 missing entries, 178 body mismatches, one no-return mismatch, and 43 native-only functions. Because the current default intentionally excludes AIF and Decompiler Switch, the replacement pass uses the full oracle with `require_all_functions=false` so absent functions remain provisional while discovered entries and body/no-return mismatches are still checked.
- The replacement configuration preserves the default analyzer selection and four target trace addresses, uses separate output files, and retains the 50-minute per-pass limit.
- The small generated Ghidra fixture report `services/analyzers/shared_return_calls/tests/data/test_shared_return_calls.md` still has one stale sentence from the previous fixture semantics. The generator is corrected; regeneration is waiting until the active Ghidra analysis is finished.

#### Problems and Resolutions

- PowerShell initially passed the oracle as a worktree-relative path, but the large oracle is not present in the worktree. Verified the actual main-checkout file (`functions.json`, 99,738,362 bytes) and reran with its absolute read-only path.
- The first pass against the full oracle would have counted expected functions from disabled analyzers as missing. Corrected the comparison to overlap-only semantics (`require_all_functions=false`) and stopped the unsuitable pass after 2:25. It produced no final summary and is not used for correctness claims.
- Two read-only PowerShell inspection snippets failed in under 2 seconds because a `foreach` statement was piped directly in an invalid position. Rewrote them with an intermediate array; no source files or running analyses were affected.
- The exact Ghidra process has emitted no application-log lines after 15:21:17 UTC, but its process CPU time continued increasing and memory use remained about 0.9–1.0 GB. This is evidence of ongoing computation, not evidence of completion; the configured watchdog remains authoritative.

#### Validation

| Check | Result |
|---|---|
| `& .\build.bat shared_return_calls --test` | Passed; 24/24 tests, CTest 0.42 seconds, wrapper 17.1 seconds. |
| `& .\build.bat analyzer` | Passed; incremental target graph refresh, 8.8 seconds. |
| `& .\build.bat analyzer_cli` | Passed; relinked CLI, 6.4 seconds. |
| Native run with worktree-relative oracle path | Failed in 0.21 seconds at oracle file lookup; rerun with the absolute path. |
| Full-oracle run with `require_all_functions=true` | Intentionally stopped after 2:25 when the progress oracle count showed 169,485 entries despite the default profile omitting AIF and Decompiler Switch; no final summary accepted. |
| Full GTA5 native overlap run (`require_all_functions=false`) | Running. At 15:32:14 UTC: elapsed 96 seconds, stage `disassembling_entry_points`, 21,504/85,242 seeds, 3,082,885 flow addresses, 2,746,444 instructions, 26 early oracle findings, and no body mismatches so far. These early values are not final. |
| Exact Ghidra 12.1.3 GTA5 trace | Running under 3,000-second watchdog; process active at 15:32 UTC. |
| Full backend tests, including `FunctionReportGenerationWritesAllOracleStyleFiles` | Pending. |
| Commit | Pending. |

#### Performance and Process Reflection

This ongoing task began 2026-10-15 11:56:12 UTC; elapsed wall-clock time is about 51 hours 36 minutes across interrupted/resumed sessions, while this checkpoint covers roughly 7 minutes. During this checkpoint, the shared-return build/test took 17.1 seconds, the analyzer build 8.8 seconds, and CLI relink 6.4 seconds. The unsuitable overlap run consumed 2 minutes 25 seconds before its profile mismatch was noticed. The Ghidra exact run has been active for about 25 minutes by 15:32 UTC; its activity overlaps with source and trace inspection. Grafana queries and JSON inspections each completed in under 2 seconds. Two malformed PowerShell inspection commands consumed about 3 seconds total. No agents, rebases, or worktree conflicts occurred. The mistake was detectable before the long pass ended because the live JSON exposes expected function count; future oracle runs should validate `require_all_functions` against the selected analyzer set before starting.

#### Interim Outcome

The conditional-incoming filter removal is implemented and the focused Shared Return test suite passes. Exact Ghidra runtime instrumentation confirms Java's boundary decision for one disputed GTA5 target. No reduction in GTA5 oracle mismatches is claimed until the corrected overlap-only native pass finishes and its per-address trace is compared. The Ghidra trace, generated fixture report, full backend tests, and task commit remain outstanding.

### Progress Checkpoint: Ghidra Trace Completed and Overlap Run Underway (2026-10-17 15:36 UTC)

#### Execution Timeline

- 15:33:01 UTC: The exact Ghidra 12.1.3 analysis-only run completed with exit code 0 and no watchdog timeout. The analyzer set contained the 21 profile-matched analyzers, and Ghidra reported 1,538.43 seconds of auto-analysis and 157,870 local functions.
- The completed Java log confirms the disputed `0x1402F194F -> 0x1402EDC40` decision: the source is an unconditional jump in owner `0x1402F18B8`; Java's cache says previous function `0x1402ED9D0`, next function `0x1402F1954`, and `crosses_previous_function=false`, so it does not create a function at `0x1402EDC40`.
- 15:34–15:35 UTC: Regenerated `services/analyzers/shared_return_calls/tests/data/test_shared_return_calls.md` through the required `scripts/run_ghidra_python.bat` wrapper using the isolated exact-version Ghidra 12.1.3 overlay. The script completed successfully in about 36.5 seconds and generated the updated conditional-sibling-edge observation.
- 15:35:44 UTC: The corrected native overlap-only GTA5 pass was still running. It had reached Reference work after 306.6 seconds, with 4,718,592 of 4,772,730 indexed units, 147,251 exact functions, 166 provisional functions, 22,060 full-oracle entries still missing or pending, 8 body mismatches, 2 no-return mismatches, and 38 live oracle findings. The counts can still change; this is not a final comparison.
- Native event history confirms that `0x1402ED9D0` and `0x1402F18B8` were both seeded before code disassembly. It also shows their full bodies were built, including the owner's discontiguous ranges `[0x1402EDC40, 0x1402EDCF5]` and `[0x1402F18B8, 0x1402F1953]`. The Shared Return target decision has not appeared in the current run's trace history yet.

#### Implementation Details

- The conditional-incoming veto removal and regression test remain the only semantic code change in this checkpoint. The code now matches the documented Java filter: the contiguous pass filters candidate source flows, not unrelated conditional references that happen to reach the same destination.
- The exact Ghidra trace makes the boundary-cache discrepancy concrete. The native baseline's recorded decision used `previous=0x1402F18B8` (updated at source `0x1402F194F`), while Java retained `previous=0x1402ED9D0` across the prior source and returned `next=0x1402F1954`. This points to cache seeding/refresh order as the mechanism behind this candidate mismatch; the current native rerun is instrumented to show whether removing the unsupported candidate filter restores the Java cache state.
- The regenerated behavioral report now reflects that an unconditional candidate can be considered even when a conditional sibling edge targets the same destination. The remaining old sentence was removed by regeneration.
- The completed exact-version Ghidra output reports 157,870 local functions, while the full oracle contains 169,485 functions. The profile omits AIF and Decompiler Switch, so the native comparison uses `require_all_functions=false`; 22,060 entries were absent or pending at this intermediate point and are not treated as errors.

#### Problems and Resolutions

- The first run against the 169,485-entry full oracle used `require_all_functions=true`, which would have classified entries produced by excluded analyzers as missing. It was stopped after 2:25 and replaced with the overlap-only config. No conclusions are drawn from that pass.
- A PowerShell inspection for the application log returned a malformed pipeline once; a second lightweight check confirmed the Ghidra process had exited and the watchdog recorded completion. No analysis result or source was affected.
- The exact Ghidra output contains expected Java runtime deprecation/reflection warnings from Gson/Felix under JDK 26. They did not affect analysis: exit code was 0, no watchdog timeout occurred, and expected trace/log output was present.

#### Validation

| Check | Result |
|---|---|
| `& .\build.bat shared_return_calls --test` | Passed; 24/24 tests, CTest 0.42 seconds, wrapper 17.1 seconds. |
| `& .\build.bat analyzer` | Passed in 8.8 seconds. |
| `& .\build.bat analyzer_cli` | Passed; relinked CLI in 6.4 seconds. |
| Exact Ghidra GTA5 run via `run_ghidra_python.bat` and the 12.1.3 overlay | Passed; watchdog `timed_out=false`, `exit_code=0`, auto-analysis 1,538.43 seconds, 157,870 local functions. |
| Shared Return small Ghidra fixture generation via `scripts/run_ghidra_python.bat` | Passed; completed in about 36.5 seconds and rewrote the generated Markdown report. |
| Correct GTA5 native overlap-only run | Running at 15:35:44 UTC; current interim values are recorded above. |
| Full backend tests including `FunctionReportGenerationWritesAllOracleStyleFiles` | Pending. |
| Commit | Pending. |

#### Performance and Process Reflection

The task has now spanned about 51 hours 40 minutes of wall-clock time since 2026-10-15 11:56:12 UTC across multiple user-steered turns. This checkpoint is about 4 minutes long. Ghidra used 1,538.43 seconds for auto-analysis (about 26m17s wall for the controlled wrapper); its single full run was necessary to capture exact runtime evidence and stayed under the 50-minute limit. The analyzer fixture Ghidra script took about 36.5 seconds. Focused C++ tests/builds and incremental CLI relink totaled about 32 seconds. The first full-oracle native attempt spent 2:25 under the wrong completeness option; the missing-functions setting was then corrected and validated in live JSON before waiting for the second pass. One PowerShell log-inspection attempt failed in under 2 seconds due to statement/pipeline syntax. No parallel agents, worktree conflicts, or rebases occurred.

#### Interim Outcome

The exact Ghidra run completed and confirms the Java decision at the disputed function. The focused C++ tests and the regenerated Ghidra fixture pass. The present native pass is now configured to compare discovered functions against the complete oracle while treating omitted-analyzer functions as provisional. Its final count and the target's cache witness are still pending; full backend tests and commit remain outstanding.

### Progress Checkpoint: Constant-Propagation Stack Flow Regression (2026-10-17 16:21 UTC)

#### Execution Timeline

- 16:08 UTC: Resumed from the prior report checkpoint and reviewed the in-progress Constant Propagation diff before starting its focused test build.
- 16:09 UTC: `services\analyzers\constant_propagation\build.bat --test` compiled the changed analyzer and its test executable, but the test failed because the synthetic target was outside the fixture's mapped executable range. The three pre-existing tests passed.
- 16:11 UTC: Added intermediate constant assertions and checked the fixture's target eligibility. The second incremental run failed at the executable-range precondition, confirming the test target address was invalid for this small PE.
- 16:13 UTC: Moved the synthetic entry and target inside the mapped executable section. `build.bat constant_propagation --test` then passed all four Constant Propagation tests (8.73 seconds wrapper duration; 0.26 seconds CTest duration).
- 16:15–16:20 UTC: Re-read Ghidra 12.1.3 `ConstantPropagationAnalyzer.java`, `SymbolicPropogator.java`, `VarnodeContext.java`, `ConstantPropagationContextEvaluator.java`, and x86 `X86Analyzer.java` at the `GHIDRA_SOURCE_DIR` checkout. The inspected `CALLOTHER` fallback invalidates only an output when injection is absent; `BRANCHIND` obtains a known target and commits a computed flow reference. Updated Constant Propagation and shared-runtime documentation accordingly.
- 16:21 UTC: Confirmed the prior GTA5 comparison used the profile-matched default set with AIF and Decompiler Switch disabled: 157,846 expected functions, 147,286 exact functions, 10,408 missing/pending functions, 152 body mismatches, and one no-return mismatch. The earlier user-facing totals are therefore current as of that completed run.

#### Implementation Details

- Added `AnalysisContext::register_storage()` as an adapter to the active Sleigh decoder so the analyzer seeds the exact architecture stack-register varnode rather than hard-coding RSP/ESP offsets. The shared module README and port evidence now describe that API.
- Added a bounded per-function stack-offset fact map in `constant_propagation.cppm`. Simple copies and stack-pointer add/subtract preserve symbolic stack offsets; matching LOAD/STORE operations can carry a concrete value through a local stack slot.
- Changed the no-injection `CALLOTHER` fallback so a user-op with no output preserves register facts. When an output exists, only that output fact is invalidated.
- Added `BRANCHIND`/`CALLIND` recovery for constant targets that map to executable PE code. The analyzer emits a computed flow reference and requests disassembly of the resolved target; unknown and non-executable targets are not treated as local code.
- Added `ResolvesIndirectTailJumpThroughCallOtherAndStackSlot`, a synthetic LEA/XCHG-style p-code regression that verifies the target survives a no-output user-op and stack-slot round trip into `BRANCHIND`, then checks the computed jump reference.
- Updated [`services/analyzers/constant_propagation/README.md`](../services/analyzers/constant_propagation/README.md) and added [`services/analyzers/constant_propagation/GHIDRA_PORT.md`](../services/analyzers/constant_propagation/GHIDRA_PORT.md) to document what matches Ghidra and what remains partial.

#### Problems and Resolutions

- The first regression fixture placed the target at an offset beyond the fixture's executable section. The analyzer correctly rejected that unmapped/non-executable destination; the test was asserting behavior outside its setup contract. Moving the synthetic entry and target to in-range offsets fixed the fixture, and the complete focused suite passed.
- The test's first failure was not evidence of a compile or p-code propagation failure: the changed analyzer compiled, and the intermediate constant assertions had passed before the executable-target precondition was added. The corrected test now covers the full observable reference behavior.
- The new semantics have not yet been measured on the full GTA5 binary. Until the next profile-matched oracle run completes, no GTA5 correctness improvement is claimed.

#### Validation

| Check | Result |
|---|---|
| `services\analyzers\constant_propagation\build.bat --test` | Build completed in about 71.6 seconds; test run failed because the original synthetic target was outside the executable range. Three existing tests passed. |
| `build.bat constant_propagation --test` (before relocating the target) | Failed in 8.7 seconds at the target eligibility assertion. |
| `build.bat constant_propagation --test` (after relocating addresses) | Passed in 8.73 seconds; 1/1 registered executable passed, 4/4 cases passed. |
| Ghidra source review | Completed for the original analyzer, symbolic propagator, varnode context, evaluator, and x86 integration. Read-only source inspection; no Ghidra files changed in this checkpoint. |
| GTA5 profile-matched native comparison after this patch | Pending; no long run started yet. |
| Full backend test suite, including `FunctionReportGenerationWritesAllOracleStyleFiles` | Pending until correctness work is complete, as previously requested. |
| Commit | Pending. |

#### Performance and Process Reflection

The overall task has spanned about 52 hours 25 minutes since 2026-10-15 11:56:12 UTC across interrupted and resumed turns; this checkpoint took about 13 minutes. The initial focused build/test took about 71.6 seconds, including the analyzer dependency graph rebuild. Two incremental edit/build/test cycles took 8.7 and 8.73 seconds. The failed test iterations together consumed about 80 seconds; the failure cause was isolated by adding explicit target-range assertions before retrying. Source review and documentation edits used roughly 5 minutes; workspace inspection and report updates used roughly 2 minutes. There were no agents, rebases, worktree conflicts, infrastructure failures, or repeated long GTA5 runs in this checkpoint. The faster next iteration was achieved by switching to the focused `constant_propagation` mode after the first dependency rebuild.

#### Interim Outcome

The source-backed CALLOTHER and stack-slot mismatch now has focused implementation, documentation, and a passing four-case analyzer suite. The next required evidence is a fresh default-profile GTA5 run against the same 157,846-function matched oracle; whether this lowers the 152 body mismatches or finds more of the 10,408 currently missing functions remains unknown. Full backend tests and the final commit remain outstanding.

### Progress Checkpoint: GTA5 Result and Thunk-Body Ownership Follow-Up (2026-10-17 16:37 UTC)

#### Execution Timeline

- 16:22:45 UTC: Started a full native GTA5 run with the default profile, AIF and Decompiler Switch disabled, and the profile-matched 157,846-function Ghidra oracle. The 50-minute watchdog remained configured; the pass completed well below it.
- 16:29:23 UTC: The run completed in 397.6 seconds (6:37.6) with exit code 0 and tolerated oracle findings. It compared 157,846 expected functions: 147,342 exact, 151 body mismatches, one no-return mismatch, and 10,353 missing/pending. Compared with the prior completed profile-matched run, it found 55 previously missing functions and fixed one body mismatch, with no new body mismatch.
- 16:30-16:34 UTC: Queried Grafana Tempo trace `7bb28f51ed568a49a441d3e3be488cec` (`op_86c55f40dacf1c7bfaa634aea2031df5`). The trace confirms a 397.9-second CLI benchmark and the expected analyzer pipeline. A narrow Loki stats query for `service_name="recode-analyzer-cli"` over the run window returned zero streams, so no Loki runtime log comparison is available for this pass.
- 16:34-16:37 UTC: Re-read Ghidra `CreateFunctionCmd` and `CreateThunkFunctionCmd` source and compared an oracle body-range example at `0x14303020f` against its thunk neighbor `0x141760220`. This ruled out the overly broad proposal to ignore existing body ownership for all thunk targets; no source behavior was changed in this checkpoint.

#### Implementation Details

- The prior Constant Propagation change has a measurable, but narrow, GTA5 effect: exact functions rose by 56, missing/pending entries fell by 55, and one previous body mismatch disappeared (`0x1403e16ec`). No new body mismatch appeared. The function-level result validates the indirect-tail-jump path in at least one real case, but does not resolve the larger body-ownership problem.
- The new run completed about 34.0 seconds faster than the previous run (431.6 seconds); this is an observed run difference, not a controlled performance claim. Constant Propagation itself took about 29.9 seconds versus 17.4 seconds previously, while Disassemble Entry Points and Create Address Tables were faster in this run.
- Final body mismatch parsing found 102 extra-native-coverage errors and 49 missing-oracle-byte errors. In 84 of the 102 extra-coverage cases, an expected oracle function start lies inside the extra native range. The other 18 do not have an expected missing entry directly inside those ranges and need separate ownership analysis.
- Concrete example: native `0x14303020f` claims extra bytes `[0x141760281-0x141760285]`; the oracle assigns that same range to thunk function `0x141760220`, whose entry jumps to `0x14303020f`. This cross-function relationship is a useful small-fixture target for testing body ownership and thunk ordering.
- Source review confirms Ghidra's initial creation order is `getFunctionBody` -> `subtractBodyFromExisting` -> `resolveThunk`. Ghidra's referenced-function lookup then rejects a destination still contained in another function. The exact carve interval matters; bypassing the ownership check would violate the behavior covered by `DoesNotCreateThunkTargetInsideExistingFunctionBody` and is not a valid general fix.

#### Problems and Resolutions

- The initial hypothesis that native should always recurse into an already-owned thunk target was too broad. The Ghidra source explicitly checks whether a referenced target is contained by any existing function, and only the preceding overlap/body calculation can change that ownership. Corrected the investigation direction before making a behavior change; the existing focused regression remains intact.
- The worktree does not contain the ignored GTA5 report directory. Oracle reports were read from the existing main-checkout data path as read-only inputs; no oracle data was copied or modified.
- Grafana Tempo has aggregate analyzer spans but no per-function create/body spans in this trace. Loki returned no stream for the service selector and time window. This limits runtime attribution for the specific thunk pair; the next investigation should add bounded diagnostics at the function-body repair/ownership boundary or construct a small fixture.

#### Validation

| Check | Result |
|---|---|
| `build.bat constant_propagation --test` | Passed before this checkpoint; 4/4 tests. |
| `build\\analyzer_cli.exe --exe C:\\Users\\Fleynaro\\Downloads\\GTA5.exe --config build/analyzer_cli_results/gta5_stack_symbolic_default_20261017.json --oracle build/analyzer_cli_results/gta5_default_matched_ghidra_instrumented_20261017/functions.json` | Passed in 397.6 seconds; default profile; AIF and Decompiler Switch disabled; 157,846 oracle entries; 10,544 tolerated findings; no timeout. |
| Grafana Tempo trace retrieval | Passed; 579 spans parsed, including 397.9-second benchmark and analyzer-level timing spans. |
| Grafana Loki stats `{service_name="recode-analyzer-cli"}` for 2026-10-17 16:22-16:31 UTC | Returned zero streams; no Loki lines were available for this pass. |
| Shared function-body regression suite after this investigation | Not rerun; no shared-body source or test changes were made in this checkpoint. |
| Full backend test suite, including `FunctionReportGenerationWritesAllOracleStyleFiles` | Pending until correctness work reaches a verified milestone. |
| Commit | Pending. |

#### Performance and Process Reflection

This checkpoint covers about 16 minutes from 16:21 to 16:37 UTC. The GTA5 CLI run used 6 minutes 38 seconds; Grafana retrieval and JSON/result inspection took about 2 minutes; Ghidra source and oracle report comparison took about 5 minutes; the rest was tool overhead and report upkeep. The Tempo response was very large (roughly 374k generated tokens before truncation) when printed raw; subsequent parsing retained only 579 spans and selected aggregate records. A mistaken attempt to read ignored oracle reports from the worktree failed quickly; switching to the existing main-checkout path succeeded. No agents, conflicts, rebases, or repeated builds occurred. For the next step, filter Grafana trace results in the tool invocation before printing and use a synthetic multi-thunk fixture before another full GTA5 pass.

#### Interim Outcome

The full default pass completed in 6:37 and produced a small, real improvement from the Constant Propagation correction: +56 exact functions and one repaired body mismatch, with no new body mismatch. Correctness is not yet good: 151 body mismatches and 10,353 missing/pending entries remain. The more specific thunk/body ownership hypothesis is not yet proven or fixed. A regression-safe fix, another GTA5 comparison, full backend tests, and a commit remain outstanding.

### Progress Checkpoint: Explicit Flow Across Function Entries (2026-10-17 17:01 UTC)

#### Execution Timeline

- 16:48 UTC: Inspected the latest full GTA5 address-trace run. It completed in 366 seconds with 147,342 exact functions out of 157,846, 151 body mismatches, 10,353 missing or pending functions, and one no-return mismatch. The trace showed the same 0x141760220 / 0x14303020f ownership pair as the preceding pass.
- 16:49-16:53 UTC: Compared the native flow walk with Ghidra FollowFlow.java and CreateFunctionCmd.java. Ghidra queues explicit flow targets before applying its function-entry barrier to fall-through; native had used one barrier for both paths.
- 16:53 UTC: First applied the distinction globally and ran build.bat shared_function_body --test. Compilation succeeded, but 5 of 57 tests failed because body repair and placeholder-repair callers rely on the stricter existing-function boundary. The new explicit-flow regression itself passed.
- 16:54-16:56 UTC: Scoped explicit traversal to initial function-candidate discovery and placeholder body expansion; left normal body repair on its stricter boundary. Ran the small test_body_ranges.exe through the Ghidra wrapper; Ghidra analysis took 2.53 seconds and exported six functions. The wrapper at 0x140001020 correctly remained 0x140001020-0x14000102a; cold target 0x140002000 was an independently discovered function.
- 16:57 UTC: Re-ran build.bat shared_function_body --test; all 57 cases passed.
- 16:58-17:00 UTC: Built analyzer_cli and compared test_body_ranges.exe against the fresh Ghidra functions.json. The native CLI completed in about 1.0 second and matched all six functions exactly with zero body mismatches, missing entries, or no-return mismatches.

#### Implementation Details

- Updated services/analyzers/shared/src/analyzer_context.cppm so initial create_function candidate discovery may follow explicit flow into a known function entry before the existing overlap-carving logic assigns bytes to owners. Sequential fall-through into another function remains blocked. Existing body repair remains on the strict boundary, avoiding accidental reclaims during late decode and thunk repair.
- Placeholder expansion during overlap planning uses the same explicit-flow behavior as Ghidra CreateFunctionCmd.subtractBodyFromExisting() path; regular repair continues to use the default strict mode.
- Added FollowsExplicitBranchesAcrossKnownFunctionEntries in services/analyzers/shared/tests/function_body_tests.cppm, which creates both an explicit branch destination and a function at the fall-through address. Its candidate assertions require explicit-flow reachability while ensuring fall-through does not cross the known entry; final ownership remains with the two existing functions.
- Updated the call-discovered wrapper fixture setup to seed the cold destination as a separate owner, matching the complete analyzer pipeline rather than the fixture's intentionally reduced provider-only manager.
- Fresh oracle artifacts and CLI summaries are under build/analyzer_cli_results/body_ranges_followflow_probe_20261017/; these are build outputs and are not checked-in oracle data.

#### Problems and Resolutions

- The first global change made body repair cross explicit edges into existing functions and broke five established body-repair/thunk invariants. The failing test details are retained in build/analyzer_cli_results/shared_function_body_failure_details.txt. The root cause was applying creation-time FollowFlow semantics to late repair paths as well. A scoped parameter now separates those contracts; all focused tests pass.
- The existing wrapper fixture does not run Function Start Search, so its cold branch target was unowned in that reduced test environment. The full Ghidra run identifies that target as its own function. The fixture now seeds the missing owner before asserting that wrapper body excludes it.
- No GTA5 result after this change is available yet. The exact matched small fixture result is positive, but it does not establish a GTA5-wide reduction in the 151 body mismatches.

#### Validation

| Check | Result |
|---|---|
| First build.bat shared_function_body --test after the global behavior edit | Build succeeded in about 60 seconds; 52/57 tests passed and 5 body-repair tests failed. |
| scripts/run_ghidra_python.bat tests/ghidra_analysis_oracle/data/run_ghidra.py --input services/analyzers/shared/tests/data/test_body_ranges.exe --output-dir build/analyzer_cli_results/body_ranges_followflow_probe_20261017 --exclude-analyzers "Aggressive Instruction Finder,Decompiler Switch Analysis" --max-functions 0 | Passed in 13.4 seconds wall time; Ghidra auto-analysis 2.53 seconds; exported six functions. |
| build.bat shared_function_body --test after scoping behavior | Passed in 49.2 seconds including dependent rebuild; all 57 test cases passed in 5.64 seconds. |
| build.bat shared_function_body --test after strengthening the explicit-vs-fall-through assertions | Passed in 16.1 seconds; all 57 test cases passed in 5.63 seconds. |
| build.bat analyzer_cli | Passed in about 30 seconds; rebuilt and linked the benchmark CLI. |
| build/analyzer_cli.exe --exe services/analyzers/shared/tests/data/test_body_ranges.exe --config build/analyzer_cli_results/body_ranges_followflow_probe_20261017.json --oracle build/analyzer_cli_results/body_ranges_followflow_probe_20261017/functions.json --no-dashboard --no-telemetry | Passed in 1.48 seconds; 6/6 exact functions, zero body mismatches, zero missing entries, and zero no-return mismatches. |
| Full GTA5 matched-oracle pass after this change | Pending. |
| Full backend tests, including FunctionReportGenerationWritesAllOracleStyleFiles | Pending until the analyzer-correctness milestone. |
| Commit | Pending. |

#### Performance and Process Reflection

This checkpoint took about 13 minutes from 16:48 to 17:01 UTC. Roughly 2.6 minutes were spent waiting for build commands (about 60, 49, 16, and 30 seconds across the failed broad iteration, two scoped test runs, and CLI build); the native fixture run took 1.5 seconds and the Ghidra fixture generation took 13.4 seconds. Source comparison, investigation of the five failures, and fixture/result inspection took about 7 minutes; remaining time was report updates and command setup. The first build reconfigured CMake and rebuilt 114 Ninja steps, and the second rebuilt 75 dependent steps after the function signature changed. Later validation narrowed to five incremental steps. No agents, rebase, or worktree conflicts occurred. The first global edit was too broad; the faster path was to split initial candidate construction from existing-body repair before running another expensive GTA5 pass. The raw trace JSON is large, so future reads should select only the required events and aggregate counters before printing.

#### Interim Outcome

Ghidra source and a fresh small PE oracle confirm the explicit-flow distinction. The native test_body_ranges.exe output now exactly matches Ghidra, and the shared function-body suite passes 57/57. This is a verified narrow correctness improvement; whether it fixes or reduces the GTA5 thunk/body mismatch remains unverified. The next check is a fresh default-profile GTA5 run with AIF and Decompiler Switch disabled, followed by review of its exact, body, and missing-function deltas.


### Progress Checkpoint: FollowFlow Experiment Rejected; Thunk Creation Order Lead (2026-10-17 17:26 UTC)

#### Execution Timeline

- 17:01 UTC: Started a full GTA5 native comparison after temporarily allowing initial function proposals to follow explicit branches through existing function entries. The run retained the 50-minute watchdog and used the default analyzer profile with AIF and Decompiler Switch disabled.
- 17:15 UTC: The run completed in 866.0 seconds (14:26) with exit code 0. It compared 157,846 oracle functions and reported 147,284 exact, 207 body mismatches, 10,355 missing/pending, and one no-return mismatch.
- 17:15-17:17 UTC: Queried Tempo trace `d3c0a6952b8bdeb6cb841a65c76ad399`, operation `op_37bc72027cfd6162fb854c7db4edae01`, and its Loki records. Shared Return Calls took 468.9 seconds; its deferred-target span took 461.9 seconds and created 49,161 of 49,233 queued candidates. Loki exposed native CLI records, but no Ghidra service stream was present in the queried interval.
- 17:18 UTC: Rolled back only the explicit-flow experiment and its temporary test/fixture adjustment. The worktree's unrelated earlier changes were left intact.
- 17:18-17:19 UTC: Ran `build.bat shared_function_body --test`; it rebuilt the dependency graph and passed all 57 test cases (CTest 5.97 seconds; wrapper about 60.4 seconds).
- 17:19-17:26 UTC: Compared the baseline native progress trace against the oracle reports and re-read the complete Ghidra `FollowFlow.getFlowsFromInstruction`, `CreateFunctionCmd`, and `CreateThunkFunctionCmd` paths. This corrected the prior checkpoint's mistaken explicit-flow interpretation and produced a new, still-unverified function-creation-order hypothesis.

#### Implementation Details

- The experiment made GTA5 results worse: exact functions fell by 58 from 147,342 to 147,284; body mismatches rose by 56 from 151 to 207; missing/pending entries rose by two; total oracle findings increased from 10,544 to 10,602. The 0x141760220 / 0x14303020f ownership mismatch did not change. The experiment is reverted and must not be treated as an implementation improvement.
- **Correction to the 17:01 checkpoint:** Ghidra does not generally follow an explicit edge into a function. `FollowFlow.getFlowsFromInstruction()` checks the destination's primary symbol and skips the edge when `followIntoFunction` is false and that symbol is a FUNCTION. The prior checkpoint's claim that Ghidra follows explicit flow across an existing function entry was incomplete and wrong; the temporary regression encoded that incorrect assumption and was removed.
- The native baseline progress file `build/analyzer_cli_results/gta5_thunk_ownership_trace_20261017_progress.json` shows the ownership error at its first observable point. `Disassemble Entry Points` initially creates 0x14303020f with 51 instructions in 17 disjoint ranges, including 0x141760281-0x141760285. Shared Return later carves away most of those ranges, but leaves 0x141760281 with 0x14303020f. It then converts the JMP at 0x141760281 into CALL_RETURN to 0x1417ba9e9 without changing that owner. The oracle instead puts 0x141760281-0x141760285 in thunk 0x141760220 and gives 0x14303020f only its local 0x14303020f-0x143030218 body.
- A new source-order discrepancy is a plausible explanation but is not yet proven. Native `AnalysisContext::create_function()` recursively creates a simple thunk target before following the wrapper body. Ghidra `CreateFunctionCmd` computes the body with `getFunctionBody()` and performs overlap subtraction before `resolveThunk()` can recursively create the target. That means Ghidra may compute an outer candidate against a different function-symbol/ownership snapshot than the native port. Next work should reproduce this ordering effect in a small PE and capture the per-address body/owner transitions before changing production logic.
- The six-function `test_body_ranges.exe` comparison remains a useful exact control: it matched 6/6 on the earlier scoped run, but it does not reproduce the GTA5 thunk ownership case. No fresh GTA5 run was made after rollback; the previously measured baseline is the best current result, not a newly validated result of this checkout state.

#### Problems and Resolutions

- The initial source comparison focused on `FollowFlow`'s function-entry handling but missed its explicit-flow destination symbol check. The full method disproved the hypothesis. The negative GTA5 run quantified the damage, and the implementation plus its fixture-only test additions were surgically removed.
- The CLI progress trace captures only selected mutation events, not every reference edge. A graph reconstruction from that file could not prove how the initial 51-instruction proposal reached each remote block. The useful evidence is the first owner snapshot and subsequent address-scoped Shared Return mutation, not a complete CFG reconstruction.
- Runtime telemetry for this native run is available, but no Ghidra Loki stream was found for the queried time interval. Source comparison and the generated Ghidra oracle remain available; direct Ghidra event-by-event runtime comparison is still an instrumentation gap.

#### Validation

| Check | Result |
|---|---|
| Full default GTA5 run with the temporary FollowFlow change | Completed in 866.0 seconds; 147,284 exact, 207 body mismatches, 10,355 missing/pending, one no-return mismatch; 10,602 total tolerated findings; no watchdog timeout. |
| `build.bat shared_function_body --test` after reverting the experiment | Passed; all 57 cases; CTest 5.97 seconds, wrapper about 60.4 seconds. |
| Ghidra `test_body_ranges.exe` comparison from the previous checkpoint | 6/6 exact, no body/missing/no-return mismatch; this is a small control fixture and not evidence for the GTA5 thunk case. |
| Tempo trace retrieval and analyzer-span inspection | Passed; 579 spans; Shared Return Calls 468.9 seconds, deferred target materialization 461.9 seconds. |
| Full backend tests, including `FunctionReportGenerationWritesAllOracleStyleFiles` | Pending until a correctness fix survives the profile-matched GTA5 run. |
| Commit | Pending; no commit was made because this experiment was rejected. |

#### Performance and Process Reflection

This checkpoint took about 25 minutes from 17:01 to 17:26 UTC. The full GTA5 run consumed 14 minutes 26 seconds; the post-run trace/progress inspection and Ghidra source review took about 8 minutes; source/test rollback and the focused rebuild took about 1 minute. The single focused rebuild ran 114 Ninja steps because the preserved build reconfigured and rebuilt dependencies; it was run once after rollback rather than repeatedly. The small fixture run took 13.4 seconds and the native fixture comparison 1.48 seconds in the preceding checkpoint. The false assumption came from reading only part of `FollowFlow`; reviewing the complete helper before writing a behavior change would have avoided one 14-minute negative experiment. No agents, worktree conflicts, or rebases occurred.

#### Interim Outcome

There is no new GTA5 correctness improvement from this experiment, and the temporary source change is gone. The baseline mismatch is now localized more precisely: the native analyzer assigns the remote block during initial creation of 0x14303020f, and Shared Return does not move it afterward. Ghidra's body-before-thunk-resolution ordering is the next concrete lead. Correctness, full backend tests, and the requested commit remain outstanding.
 
### Progress Checkpoint: Placeholder Thunk Ordering Investigation (2026-10-17 17:34 UTC)

#### Execution Timeline

- 17:26-17:30 UTC: Re-read the native placeholder repair path, Ghidra CreateFunctionCmd.fixupFunctionBody(), and CreateThunkFunctionCmd.getReferencedFunction(). Located Ghidra's EntryPointAnalyzer.java under the disassembler package after the first guessed path was incorrect.
- 17:30-17:34 UTC: Extracted the full native trace sequence for 0x141760220 and 0x14303020f. The target function is first committed in Disassemble Entry Points with 51 instructions across 17 ranges, including 0x141760281-0x141760285. Shared Return later removes 15 ranges, but retains this one. It then changes the jump at 0x141760281 to CALL_RETURN while leaving ownership unchanged.
- 17:30-17:34 UTC: Confirmed the experiment source and test are absent after rollback; the post-rollback shared function-body test run remains 57/57 passing.

#### Implementation Details

- No production source change was made in this checkpoint. The FollowFlow experiment remains fully rolled back.
- Source comparison confirms a meaningful order difference in the one-byte placeholder repair path: native AnalysisContext::rebuild_function_body() creates a missing simple-thunk target with create_function() before it calls follow_function_body() for the wrapper. Ghidra's CreateFunctionCmd.fixupFunctionBody() obtains newBody first and calls resolveThunk() afterward; a missing local destination is then created through CreateThunkFunctionCmd.getReferencedFunction(). This ordering is a source-backed hypothesis for the early ownership split, but it has not been shown to explain the specific 0x141760281 result.
- Native trace evidence narrows the mismatch: the first observed wrong owner is assigned during Disassemble Entry Points; Shared Return prunes most of the overscoped body but does not transfer the remaining range to the oracle's thunk at 0x141760220. The next useful check is a minimal placeholder/thunk fixture that distinguishes the body snapshot taken before destination creation from a walk performed after destination creation.
- The last stable GTA5 baseline remains 147,342 exact functions, 151 body mismatches, 10,353 missing/pending oracle functions, and one no-return mismatch out of 157,846 oracle entries. The comparison oracle includes AIF and Decompiler Switch functions while this requested run disables both, so missing/pending is a mixture of expected profile differences and unresolved native coverage; it must not be reported as 10,353 confirmed bugs. The previous Constant Propagation correction contributes a measured +56 exact functions: 55 previously missing functions became present and one body mismatch was repaired, with no new body mismatch.

#### Problems and Resolutions

- The first path guess for Ghidra's EntryPointAnalyzer.java used the analysis package, but the source is in ghidra/app/plugin/core/disassembler. Recursive source lookup found the correct location; no source change was involved.
- One read-only oracle metadata probe referenced a generated functions.json path that is not present in this worktree. The authoritative per-function Markdown reports were available from the oracle checkout and the native trace already contained the relevant ownership evidence, so no analysis result depended on the failed probe.
- The source-order explanation remains unproven at runtime. Do not change repair ordering solely from the source difference; first add a small reproducible fixture and compare its Ghidra and native body ownership.

#### Validation

| Check | Result |
|---|---|
| Full default GTA5 pass with temporary FollowFlow behavior | Completed in 866.0 seconds (14:26); 147,284 exact, 207 body mismatches, 10,355 missing/pending, one no-return mismatch. Rejected as a regression and rolled back. |
| .\build.bat shared_function_body --test after rollback | Passed all 57 cases; CTest 5.97 seconds and wrapper about 60.4 seconds. |
| Native trace inspection | Confirmed function_added for 0x14303020f with 51 instructions/17 ranges, then later Shared Return changes; the 0x141760281 range remains owned by 0x14303020f. |
| Ghidra source inspection | Confirmed the placeholder body is computed before resolveThunk(); no runtime trace from Ghidra was available for this exact invocation. |
| Full backend tests and commit | Still pending until a correctness change is reproduced and survives the GTA5 comparison. |

#### Performance and Process Reflection

This additional investigation took about 9 minutes from 17:26 to 17:34 UTC. No build or GTA run was repeated; source reads and JSON extraction completed in seconds. The prior full GTA5 negative experiment consumed 14:26 and is recorded above. The wrong Java source path, absent generated JSON path, and one unavailable PowerShell Encoding.Latin1 alias cost only short read-only probes; the report byte-preserving correction succeeded with Encoding.GetEncoding(28591). the correct Ghidra source path and existing address-scoped Markdown/trace artifacts provided the needed evidence. No agents, rebases, or worktree conflicts occurred. The next iteration should first construct a minimal fixture for the ordering hypothesis, avoiding another large GTA run until the small comparison is decisive.

#### Interim Outcome

The latest run did not improve correctness, but it was safely reverted, and the focused shared suite passes. One previous Constant Propagation fix remains a real measured improvement (+56 exact functions: 55 newly present functions and one repaired body mismatch). The GTA5 default run is still far from oracle on body ownership; the current concrete lead is the native/Ghidra ordering difference during placeholder thunk repair, which still needs a fixture-level proof. Full backend tests and commit have not started.

### Supplemental Ghidra Session Check (2026-10-17 17:34 UTC)

A read-only Ghidra MCP check of the currently open GTA5.exe confirms 0x141760220 is a thunk to FUN_14303020f, while 0x14303020f and 0x14306027a are ordinary functions. The current interactive program reports 169,884 functions, which does not match the 157,846-entry oracle/profile used for native comparison; it is a separate interactive state and is not used for aggregate correctness claims. The MCP function summary shows an address envelope rather than disjoint body ranges, so the exact expected ranges remain sourced from the oracle Markdown reports.

