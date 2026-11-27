# Six-Analyzer Native/Ghidra Trace Alignment

## Task Statement

Establish step-by-step similarity between the native analyzers and the Ghidra oracle using JSONL execution traces. First compare a small integration executable, select six important analyzers from the default profile including Shared Return Calls and both Non-Returning Functions analyzers, and investigate the earliest differences. If the focused run is sufficiently aligned, run the same analyzers on GTA5 and compare native and Ghidra results. PDB analyzers remain deferred. Preserve unrelated worktree changes and do not modify the main checkout.

The selected analyzers are Disassemble Entry Points, Function Start Search, Subroutine References, Shared Return Calls, Non-Returning Functions - Known, and Non-Returning Functions - Discovered.

## Execution Timeline

- 2026-10-26 09:49 UTC — Started in the designated native worktree and created the six-analyzer profile and isolated D/E profile.
- 10:00-11:05 UTC — Compared small fixture traces and cumulative analyzer prefixes. Added focused fixes for absolute x86 memory operand references, imported IAT operands on CALL/JMP instructions, and exported-entry placeholder suppression. Added regression coverage.
- 11:05-11:14 UTC — Rebuilt and ran the six-analyzer profile on test_analyzers_integration.exe. Oracle verification reported exact final function/body/no-return results.
- 2026-10-26 — Ran Ghidra 12.3 on GTA5 and generated the function inventory, instruction inventory, entity counts, and flat differential trace.
- 2026-10-26 — Ran the native six-analyzer profile on the same GTA5 binary with the Ghidra function inventory as the live oracle, plus progress and per-analyzer JSONL traces.
- 2026-10-26 — Re-ran Ghidra analysis with the native-compatible JSONL writer. Compared callback order, invocation inputs, per-analyzer details, final function and instruction inventories, and entity counts.
- 12:00 UTC — Re-ran the focused D/E module suite after the final IAT guard; the test target passed. Updated this report with GTA5 metrics and remaining limits.
- 12:24-12:39 UTC — Revisited Shared Return Calls against `SharedReturnAnalysisCmd.java`. Corrected the native contiguous-target filter so conditional incoming flow references reject a candidate before it can update the previous-function boundary cache. Rebuilt the native module and revised stale test expectations.
- 12:35 UTC — Rebuilt the cache-history PE fixture and ran it through the explicitly selected Ghidra 12.3 DEV runtime. Restricted oracle disassembly to deliberate code ranges to avoid synthetic padding fallthrough; the later candidate was created after the conditional seed was filtered.
- 12:39 UTC — Ran the full Shared Return Calls focused CTest target; all 47 tests passed.
- 12:39 UTC — Re-ran the six-analyzer profile against the integration executable; all 342 functions and 10,947 instructions matched the Ghidra 12.3 oracle, with zero oracle errors.
- 12:41 UTC — Started a fresh six-analyzer GTA5 native run using the saved Ghidra 12.3 function oracle and native JSONL tracing. At the 12:43 UTC progress check it was still in entry-point disassembly (74,752/85,232 seeds, 5,671,345 instructions).

## Implementation Details

- Added [differential_six_trace.json](../services/analyzers/tests/cli/differential_six_trace.json) and [differential_disassemble_entry_points_trace.json](../services/analyzers/tests/cli/differential_disassemble_entry_points_trace.json).
- In [analyzer_context.cppm](../services/analyzers/shared/src/analyzer_context.cppm), an absolute x86 memory operand becomes a DATA reference only when its scalar operand address is corroborated by a mapped RAM p-code varnode. Imported IAT slots used by CALL/JMP operands are excluded from local DATA references.
- In [disassemble_entry_points.cppm](../services/analyzers/disassemble_entry_points/src/disassemble_entry_points.cppm), placeholder suppression is restricted to actual PE-exported names so explicitly added external entries can still be promoted.
- Added memory-operand and entry-scheduling regressions in [disassemble_entry_points_tests.cppm](../services/analyzers/disassemble_entry_points/tests/disassemble_entry_points_tests.cppm).
- In [shared_return_calls.cppm](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm), contiguous candidate discovery now checks visible incoming references for conditional flow before boundary-cache updates, matching the order in Ghidra 12.3's `SharedReturnAnalysisCmd`. Added a bounded rejection counter to progress and telemetry.
- In [shared_return_calls_tests.cppm](../services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm), corrected stale conditional-destination/cache expectations and kept separate coverage for the real-PE disjoint-body thunk case and a synthetic boundary-scan thunk case.
- In the cache-history fixture builder and [run_ghidra.py](../services/analyzers/shared_return_calls/tests/data/run_ghidra.py), exported stable labels and restricted decoding to deliberate code ranges. This prevents linker padding from introducing an unrelated fallthrough into the oracle fixture.
- Small integration executable result: 342/342 exact functions, no body-range or no-return mismatches, zero oracle errors, and 10,947 instructions on both sides.
- GTA5 artifacts are under [build/analyzer_trace_alignment_20261026/gta5](../build/analyzer_trace_alignment_20261026/gta5). Ghidra inventory is under gta5/ghidra; compatible oracle JSONL is under gta5/ghidra-jsonl/traces; native traces are under gta5/native/traces.
- A concrete Shared Return example from the native trace is source 0x143ECAEA9 to target 0x14052DD45. Native records a function-scope backward-jump candidate and adds a function at the target. In the Ghidra final inventory, the target remains in a disjoint body range of FUN_14052dbb8, with no function entry there. This is an actionable trace finding, not yet a proven root cause or a fix.
- Original SharedReturnAnalysisCmd.java calls getFallFrom() and checks the predecessor fall-through destination. Native could_have_fallthrough_to() checks the immediately preceding decoded instruction. These appear equivalent for ordinary adjacent x86 instructions; callback scope and existing body ownership still need investigation.
- The GTA5 oracle was generated by the rebuilt 12.3 DEV runtime; its summary records Ghidra `12.3` and revision `651631ed...`. An intermediate cache-history probe accidentally inherited the process default pointing to 12.1.3; that probe's evidence was discarded. The corrected fixture was rerun with `GHIDRA_INSTALL_DIR` explicitly set to the paired `ghidra-12.3-jsonl\build\ghidra_12.3_runtime\ghidra_12.3_DEV` runtime and passed.

## Problems and Resolutions

- The direct-memory-reference implementation initially missed an absolute x86 operand because Sleigh represented it as a scalar and emitted a COPY to a RAM varnode. Requiring both the scalar operand and mapped RAM varnode fixed the case and added a regression.
- The first complete D/E test run exposed a regression where suppression blocked an explicitly added non-export external entry. Restricting suppression to names present in the PE export index restored behavior.
- The first shared-context run exposed an IAT false DATA reference from an indirect CALL/JMP. The flow-target guard now excludes imported slots for these control-flow instructions; the direct regression passes.
- Small-fixture raw JSONL comparison still reports a mutation-order difference even though final instruction inventories and normalized reference counts match. Native records one event per instruction plus fallthrough edges; Ghidra records coalesced ProgramChangeRecord ranges and delivers them in a different order.
- GTA5 has 102 final oracle discrepancies: 19 oracle functions missing natively, 48 body-range mismatches, and 35 unexpected native functions. No no-return mismatches were reported.
- All 35 unexpected native functions overlap Shared Return Calls function-added targets. For 0x14052DD45, Ghidra retains the address in an existing function body. Current traces do not prove whether the cause is candidate scope, callback scheduling, or target-creation semantics.
- Six Ghidra-only local Subroutine References targets are among the 19 native-missing functions: 0x1417CF8D5, 0x1417CF918, 0x1417CF94F, 0x1417CFA09, 0x1417CFA40, and 0x1417CFAD7. This ties some final misses to an earlier stage difference but does not yet explain why native omitted them.
- Native emitted 13 substantive analyzer callbacks; Ghidra emitted 42. Native batches address work into fewer callbacks, while Ghidra revisits smaller worklists. Native-only Function Start Pre Search and Create Thunks Early do not have one-to-one Ghidra invocations.
- Ghidra per-callback artifact deltas do not always represent final state changes because queued function creation is attributed asynchronously. Treat invocation deltas as trace instrumentation, not authoritative final counts.
- The first GTA5 Ghidra run did not emit compatible per-analyzer JSONL. A second analysis-only run was needed. It emitted per-analyzer files, but the separate flat ghidra-differential.jsonl is empty because analysis-only returns before closing that writer.
- AnalyzerPhaseCacheTest.StoresSelectedPhaseAndRestoresEquivalentContext remains failing in the shared-context suite: 74/75 passed; the remaining test observes deferred instead of preferred and reports an unsupported cache context schema. Cache is disabled in this profile.
- Two native Shared Return suite attempts after the behavior correction exposed stale synthetic-fixture assumptions (a filtered conditional seed expected to update boundary state, and a setup that no longer built a disjoint body). Those tests were corrected; the final complete module suite passed.
- The cache-history oracle probe initially decoded a broad executable range, turning linker padding before the later candidate into an instruction with fallthrough. The fixture now decodes only selected exported ranges, and the Ghidra 12.3 run reaches the intended conditional-destination outcome.
- Follow-up native GTA5 runs after the thunk flow-reentry and Shared Return late-code hypotheses completed; the latest counts and trace findings are recorded in the continuation addenda below.

## Validation

- Six-analyzer integration run: 342 exact functions, 10,947 instructions, zero body-range mismatches, zero no-return mismatches, zero oracle errors.
- Ghidra 12.3 GTA5 inventory run: auto-analysis 350.62 s, report generation 228.30 s, total project pipeline 815.46 s. Final inventory: 148,523 local functions, 6,187,272 instructions, 1,541,140 references. functions.json is 96,207,760 bytes; instruction-addresses.json is 389,822,045 bytes; flat trace is 436,336,080 bytes.
- Native GTA5 run: 337.84 s. Final counts: 148,539 functions, 6,187,452 instructions, 2,530,133 references. Oracle comparison: 148,456 exact functions out of 148,523 expected; 19 missing, 48 body-range mismatches, 35 unexpected, 102 total errors; no no-return mismatches.
- Native references include 991,449 internal FALL_THROUGH edges. Excluding them leaves 1,538,684 references versus Ghidra's 1,541,140, including 409 imported references. This is not yet a category-normalized comparison.
- Second Ghidra JSONL run: auto-analysis 361.73 s; command wall time 406.74 s.
- GTA5 D/E flat telemetry reports 6,187,555 instruction additions and 3,107 function additions on both sides. Ghidra emitted 766,915 coalesced code-added detail records versus native's per-instruction records. After skipping native-only Function Start Pre Search and Create Thunks Early, the first raw detailed difference is therefore not proof of a D/E final inventory mismatch.
- Native GTA5 analyzer times: Disassemble Entry Points 164.804 s; Create Thunks Early 7.145 s; Non-Returning Functions Discovered 11.654 s; Shared Return Calls 38.423 s; Subroutine References 22.952 s; Function Start Search 1.300 s; Function Start Search In Functions 0.083 s; Non-Returning Functions Known 0.163 s.
- See [Ghidra summary](../build/analyzer_trace_alignment_20261026/gta5/ghidra/SUMMARY.md), [entity counts](../build/analyzer_trace_alignment_20261026/gta5/ghidra/entity-counts.json), [native summary](../build/analyzer_trace_alignment_20261026/gta5/native/summary.json), [native progress](../build/analyzer_trace_alignment_20261026/gta5/native/progress.json), and both trace directories.
- Focused D/E command: .\\services\\analyzers\\disassemble_entry_points\\build.bat --test — latest confirmed run exited 0; 1/1 CTest target passed in 0.48 s. Wrapper/build took 28.6 s and emitted existing MSVC interface/conversion warnings.
- Shared-context suite: .\\build.bat shared_function_body --test — 74/75 passed; the sole cache-phase test failure is recorded above. The directly affected IAT regression passed alone.
- Analyzer CLI build succeeded. No full backend suite was run; validation stayed focused on the changed analyzer modules.
- Shared Return module command: `services\analyzers\shared_return_calls\build.bat --test` — final rerun passed 1/1 CTest target (47/47 GTest cases) in 0.73 s; wrapper/build took 17.10 s. Two earlier attempts failed on stale test assumptions (22.55 s and 15.20 s); both failures drove fixture corrections.
- Shared Return PE fixture build: `services\analyzers\shared_return_calls\tests\data\build.bat` — passed in 2.38 s. The first attempt from the repository root failed because fixture-relative source paths were unresolved (2.53 s); rerun from the fixture directory succeeded.
- Shared Return cache-history Ghidra probe: invoked with `scripts\run_ghidra_python.bat` and `GHIDRA_INSTALL_DIR` explicitly pointing to the rebuilt 12.3 DEV runtime; exited 0 in about 10.9 s and reported that the later target was created after the filtered conditional seed.
- Analyzer CLI rebuild: `build.bat analyzer_cli` — succeeded in about 60.9 s. The build emitted existing MSVC DLL-interface warnings.
- Six-analyzer integration rerun: `build\analyzer_cli.exe --exe services\analyzers\tests\data\test_analyzers_integration.exe --config services\analyzers\tests\cli\differential_six_trace.json --oracle build\analyzer_trace_alignment_20261026\six_fixture\ghidra-phased\functions.json ...` — passed in 1.03 s; 342/342 exact functions, 10,947 instructions, 4,922 references, and zero oracle errors.
- Six-analyzer GTA5 native rerun with fresh JSONL after the Shared Return fix is running. At 12:43 UTC it had processed 74,752/85,232 entry-point seeds in 150.2 s; final metrics and comparator output are pending.

## Performance and Process Reflection

- Wall-clock duration through this report update was approximately 131 minutes (09:49-12:00 UTC).
- Measured external-analysis waits total approximately 26 minutes: Ghidra inventory 13.6 minutes, native GTA5 5.6 minutes, and Ghidra JSONL rerun 6.8 minutes.
- Estimated remaining time: about 75 minutes for source and trace investigation, 15 minutes editing, 12 minutes local builds/tests, with the balance spent on command setup, result inspection, and tooling overhead. These are estimates from the chronology.
- Build/test commands included analyzer shared/library build once (~52 s), broad analyzer test mode once (~92 s), filtered D/E testing once (~83 s), complete D/E module testing four times across regression iterations (latest confirmed run 28.6 s), shared-context testing twice (~95 s each), and analyzer CLI builds twice (~40 s each). Rebuilds followed shared-context interface changes; full backend tests were intentionally skipped.
- Native JSONL occupies about 3.06 GB, including a 1.218 GB invocation log and about 1.77 GB of D/E details. Ghidra D/E detail is about 435 MB and its invocation log about 10 MB. Next hypothesis runs should use targeted trace addresses or bounded tracing.
- One D/E test invocation during the final check returned after about 30.2 s, but output truncation hid its exit code. It was immediately rerun with explicit exit-code capture and passed in 28.6 s.
- No agents, worktree conflicts, rebases, or main-checkout edits were used. Pre-existing unrelated changes in the paired Ghidra worktree were left intact.
- This continuation so far used about 7 minutes for source/trace review, about 10 minutes for fixture iterations and test corrections, and roughly 1 minute for the focused passing tests and integration rerun. Measured commands: analyzer CLI rebuild ~60.9 s; fixture build 2.38 s; 12.3 Ghidra fixture probe ~10.9 s; final Shared Return build/test 17.1 s; integration CLI 1.03 s. The GTA5 run is not included until it completes.
- The conditional-destination filter now has small native and Ghidra 12.3 fixtures. A remaining GTA5 root cause should be isolated with a targeted fixture before any further analyzer behavior change. Normalize Ghidra address ranges to instruction-address sets and compare aggregate analyzer-boundary state rather than raw event rows.

## Final Outcome

- The six-analyzer profile is established, and the integration executable has exact final function/body/no-return agreement.
- Native and Ghidra six-analyzer GTA5 runs completed and produced final inventories plus per-analyzer JSONL.
- Step-by-step event parity is not achieved. The latest GTA5 run has 11 strict function-oracle errors (7 missing entries, 4 body-range mismatches, and 0 no-return mismatches) across 148,516 native versus 148,523 Ghidra functions. The raw trace comparator still stops at Disassemble Entry Points because event categories, row granularity, and order differ; the final function result alone does not prove callback parity.
- The integration executable still has exact final function/body/no-return agreement (342 functions, 10,947 instructions), but a direct JSONL comparison confirms that its intermediate traces do not match. At the Disassemble Entry Points callback, invocation inputs match, while output rows differ: 10,977 native `code_added` rows versus 1,666 coalesced Ghidra rows. Native logs 4,436 `reference_added` rows including 1,974 fallthrough references; Ghidra logs 2,556. The remaining 94-reference count delta after excluding fallthrough has not yet been classified by reference target/type.
- The priority-202 thunk callback now aligns in invocation count with Ghidra on GTA5 (9 versus 9), and ordinary Subroutine References also aligns (3 versus 3). Shared Return's seven native mixed-scope callbacks correspond to seven Ghidra instruction callbacks plus seven function callbacks, because Ghidra has two same-name analyzer classes and native currently combines them. Non-Returning Discovered remains 9 versus 10 callbacks.
- A later-code Shared Return fixture exposed and fixed a real scheduling gap: native did not re-enter priority 398 for `code_added` from later priorities. The fixture and focused module suite now pass. This did not change the GTA5 function inventory or the 11 strict oracle errors, but it ensures the late jump path is handled as in Ghidra.

## Live Continuation Addendum — 2026-10-27

- At 12:50 UTC, added `EarlyThunkPassReentersAfterLaterFlowOverride`: a priority-402 fixture changes an existing JMP reference to `CALL_RETURN` after the priority-202 pass. It first failed as expected because the early pass only subscribed to `code_added` and gated on the decoded JMP flow.
- Updated `Create Thunks Early` to subscribe to `flow_changed`, opt into priority reentry for that event, and evaluate outgoing effective call-reference kinds even when the decoded instruction remains a JMP. Updated the module README and port notes.
- Focused command `services\analyzers\subroutine_references\build.bat --test --gtest_filter=SubroutineReferencesSchedulingTest.EarlyThunkPassReentersAfterLaterFlowOverride` passed after the fix. Full `services\analyzers\subroutine_references\build.bat --test` passed; `build.bat analyzer_cli` also rebuilt successfully.
- At 12:54 UTC, a new six-analyzer GTA5 trace run was in Disassemble Entry Points at 31,744/85,232 seeds and 3,460,452 instructions after about 136 seconds. The run uses the saved Ghidra 12.3 oracle and writes to `build/analyzer_trace_alignment_20261026/gta5/native_flow_override_jsonl`.
- An attempt to remove obsolete generated trace directories using PowerShell `Remove-Item -Recurse` was rejected by command policy before execution. No files were deleted. The requested cleanup is therefore not complete; the older run artifacts remain until a permitted cleanup path is available.
- This addendum supersedes earlier pending-run statements and preliminary GTA5 mismatch numbers once the current run and comparison finish.

## Live Continuation Addendum — 2026-10-27, latest comparison

### Execution Timeline

- 12:50–12:55 UTC — Ran GTA5 after the `Create Thunks Early` flow-change fix. The run completed in 332.715 seconds wall time (310.814 seconds analysis time); it produced the same 11 strict oracle errors.
- 12:55–13:00 UTC — Compared analyzer invocation sequences. Native had 32 callbacks and Ghidra 40. Native's early-thunk priority-202 callbacks (9) matched Ghidra's corresponding priority-202 callbacks (9); ordinary Subroutine References matched 3 to 3; Non-Returning Discovered was 9 to 10; Shared Return was 7 combined native callbacks versus 7 instruction plus 7 function callbacks in Ghidra.
- 13:00–13:03 UTC — Inspected Ghidra 12.3 `SharedReturnAnalyzer.java`, `SharedReturnJumpAnalyzer.java`, and `AutoAnalysisManager.java`. Added a small late-code fixture; it failed before the scheduler change because priority-398 work did not reenter on `code_added`.
- 13:03 UTC — Added `code_added` to Shared Return priority reentry. The focused test and full Shared Return module suite passed. Rebuilt `analyzer_cli`.
- 13:05–13:11 UTC — Ran GTA5 after the Shared Return scheduling change. Wall time was 365.095 seconds (339.241 seconds analysis time); the same 11 strict oracle errors remained. JSONL callback count remained 67; Shared Return still ran 7 native mixed-scope callbacks.
- 13:12 UTC — Ran the integration executable with native JSONL and compared it with the saved Ghidra 12.3 JSONL. The comparator exited 1 at the first D/E output divergence; this is a detected trace mismatch, not an executable or build failure.

### Implementation and Findings

- Updated [`create_thunks_early.cppm`](../services/analyzers/subroutine_references/src/create_thunks_early.cppm) to reenter on `flow_changed` and recognize overridden call references even when Sleigh still describes the instruction as a jump. The focused regression, complete Subroutine References suite, integration oracle check, and GTA5 run passed/completed.
- Updated [`shared_return_calls.cppm`](../services/analyzers/shared_return_calls/src/shared_return_calls.cppm) to reenter on late `code_added` as well as `function_added`. Added `LateJumpCodeProducerAnalyzer` and `ReentersAfterLaterCodeAddition` in [`shared_return_calls_tests.cppm`](../services/analyzers/shared_return_calls/tests/shared_return_calls_tests.cppm). This fixed the focused late-jump behavior but did not change GTA5's final function inventory.
- The direct integration trace comparison establishes that the small fixture has exact final function, body, and no-return agreement, while intermediate callbacks still diverge. The first mismatch is Disassemble Entry Points callback output; normalized callback inputs match. Native creates 10,977 instructions and adds 6 functions, matching Ghidra's post-callback instruction/function counts. Native records 10,977 individual `code_added` rows while Ghidra records 1,666 coalesced rows. Native reference additions include 1,974 fallthrough edges; after excluding those, 2,462 remain versus 2,556 Ghidra rows, leaving 94 references to classify. The current JSONL mutation schema records reference source addresses but not target or reference kind, so this comparison cannot yet identify those 94 edges.
- The two `Shared Return Calls` Ghidra callback families were confirmed in source: `SharedReturnAnalyzer` is `FUNCTION_ANALYZER`; `SharedReturnJumpAnalyzer` is `INSTRUCTION_ANALYZER`. Native combines those event scopes in one descriptor. The callback count difference of 7 versus 14 is therefore expected from the current native registration shape; the event families should be compared separately or normalized before treating the count as an algorithm mismatch.
- The GTA5 CLI's latest differential index is [`index.md`](../build/analyzer_trace_alignment_20261026/gta5/native_shared_code_reentry_jsonl/differential/index.md). It lists 7 missing entries (`0x140CD3CB5` and six entries from `0x1417CF8D5` through `0x1417CFAD7`) and four body-range mismatches (`0x140A60584`, `0x14141976C`, `0x1417CF864`, and `0x142F8D3F8`). The six `0x1417CF...` missing entries are inside the over-expanded native body of `0x1417CF864`; `0x140CD3CB5` lies inside the extra native body range owned by `0x142F8D3F8`.

### Validation and Resource Notes

- `services\analyzers\subroutine_references\build.bat --test --gtest_filter=SubroutineReferencesSchedulingTest.EarlyThunkPassReentersAfterLaterFlowOverride` — passed; build/test invocation took about 70.7 s.
- `services\analyzers\subroutine_references\build.bat --test` — passed in 13.2 s.
- `services\analyzers\shared_return_calls\build.bat --test --gtest_filter=SharedReturnCallsSchedulingTest.ReentersAfterLaterCodeAddition` — first red run failed as expected in 51.8 s including reconfiguration/build; after the fix it passed in 17.4 s.
- `services\analyzers\shared_return_calls\build.bat --test` — passed after the fix in 2.6 s.
- `build.bat analyzer_cli` after the Shared Return change — passed in about 46.2 s; existing MSVC DLL-interface warnings remain.
- Six-analyzer integration CLI after the change — passed in 1.022 s: 342 final functions, 10,947 instructions, 4,922 native references, and zero final function-oracle errors. This is a final inventory check only; it is not proof of per-step equality.
- Latest GTA5 run — 6:05.095 wall time, 148,516 functions, 6,187,452 instructions, 2,530,133 references, 7 missing oracle entries, 4 body-range mismatches, 0 no-return mismatches, 67 trace callbacks, and about 3.06 GB of JSONL.
- GTA5 JSONL comparison and the small-fixture JSONL comparison both exit 1 at the first D/E output divergence. The first raw detail rows are ordered differently (`code_added` at `0x140001150` native versus `reference_added` at `0x140001C3D` Ghidra on the fixture). The event stream uses different range coalescing and mutation categorization, so this first raw difference is not yet a proven final-state discrepancy.
- Cleanup was requested for obsolete native JSONL traces. Both recursive-directory deletion and a narrower attempt to remove only enumerated `.jsonl` files were rejected by command policy before execution. No files were deleted. The GTA5 artifact tree currently occupies about 23 GB across ten run directories; C: had about 44.5 GB free at the last check. This remains an outstanding storage issue.

### Performance and Process Reflection

- The task report spans approximately 27 hours 25 minutes from its recorded start to this update. Active work during this continuation included about 6 minutes for trace/source comparison, about 8 minutes for the late-code fixture and builds, and 6 minutes waiting for the latest GTA5 run; approximate totals exclude earlier task work.
- The focused regression was used first for both analyzer hypotheses, avoiding a GTA5 run until each local case passed. Two GTA5 runs were then needed to check whether the fixes changed the large result; both retained the same 11 strict errors. One small integration JSONL comparison took under a second and showed why final oracle success must not be described as step parity.
- The old trace outputs could not be removed through the available command surface because the command policy blocked both scoped deletion attempts. No alternate deletion path was used; the extra 3.06 GB latest trace remains.

### Current Outcome and Follow-up

- Native and Ghidra final function results are close on GTA5 but not identical: 7 missing entries and 4 body-range mismatches remain. The late code fixtures now cover the confirmed reentry paths.
- Step-level parity is still incomplete. The next useful change is to make the trace comparison semantic at the D/E boundary (coalesced code ranges and explicit reference target/type), then identify the remaining 94 integration reference rows and determine whether they are true relation differences or trace representation differences.
- No commit was made. Unrelated worktree changes were preserved.

## User Clarification Addendum — 2026-10-27 13:16 UTC

- The user asked whether “zero errors” on the small integration PE meant exact analyzer-step parity. Clarification: it means only the final `functions.json` checks passed (function entries, body ranges, and no-return state). It did not validate callback-by-callback input/output equality or reference-set equality.
- Ran a direct native/Ghidra JSONL comparison on the integration executable. At the first `Create Thunks Early` callback after D/E, the raw `input_address_count` values were 10,977 native point addresses versus 40,073 Ghidra address bytes. Original Ghidra `AnalyzerJsonlTrace.safeAddressCount()` uses `AddressSetView.getNumAddresses()`, so these are different units. Comparing the native event points to Ghidra's 311 coalesced ranges found all 10,977 native instruction starts covered, and each Ghidra range contained at least one native instruction. Thus this input-count divergence is a trace metric mismatch, not evidence of different input regions.
- The raw comparator still stops at D/E output: native logs 10,977 individual code-added mutations, while Ghidra emits 1,666 coalesced mutation rows; output event ordering differs as well. Exact final function agreement should therefore be reported separately from step-level trace similarity.

## User Clarification Follow-up — 2026-10-27 14:56 UTC

### Task Statement

The user asked whether a zero-error result on the small integration PE means Native and Ghidra analyzer steps match exactly, or only that their final results match. Continue the six-analyzer JSONL alignment task and state the distinction accurately.

### Execution Timeline

- 14:55 UTC — Rechecked the latest Native and paired Ghidra 12.3 integration traces and focused on the remaining intermediate function-creation difference.
- 14:56 UTC — Ran the full JSONL comparator. It parsed 19 Native callbacks and 23 Ghidra callbacks, then stopped at a Known analyzer trace-metadata difference for address `0x6` (`address_space` absent in Native, `EXTERNAL` in Ghidra). This is not a final function-oracle error, but raw trace equality remains false.
- 14:56 UTC — Compared the ordered callback summaries. After canonicalizing Native's priority-202 thunk phase and priority-498 FSS phase, and excluding the Ghidra-specific extra Shared Return callback family, the other 16 callback slots occur in the same order. Shared Return itself runs 3 Native callbacks versus 7 Ghidra callbacks.
- 14:56 UTC — Reconfirmed that five function additions have different phase ownership: Native records them in Shared Return, while Ghidra records them in Non-Returning Functions - Discovered. Their final function records still agree.
- 14:56 UTC — Updated the shared analyzer README to document the verified indirect `CALLIND` READ versus `BRANCHIND` INDIRECTION reference behavior and its regression test. Existing `GHIDRA_PORT.md` already documented this distinction, so no duplicate port note was retained.
- 14:58 UTC — Inventoried GTA5 trace storage: ten run folders total about 23.24 GiB. Identified six older Native folders (about 16.51 GiB) superseded by `native_shared_code_reentry_jsonl`; preserved the latter and all Ghidra trace folders. The explicit deletion was rejected by command policy before execution.

### Implementation Details

- The integration oracle check reports 342/342 functions exact, zero body-range mismatches, zero no-return mismatches, and zero missing/pending functions. Both runs contain 10,947 instructions.
- A replay of Native `code_added` and `code_removed` mutations matches the Ghidra instruction inventory exactly by address and length: 10,947 starts, no Native-only starts, no Ghidra-only starts, and no length mismatches.
- At the D/E boundary, after omitting Native's implicit fallthrough edges, both traces contain the same 2,556 explicit reference edges. Merged code-byte coverage also matches: 311 ranges and 40,073 bytes on both sides. Raw event rows remain different because Native emits 10,977 individual code additions while Ghidra coalesces them into 1,666 rows and orders mutations differently.
- Corrected a real Native `CALLIND` reference-access difference in `AnalysisContext`: indirect-call memory operands now emit READ references, while indirect-branch pointer operands remain INDIRECTION references. The focused regression asserts both behaviors. This fix was part of the current integration trace and did not change the final function inventory.
- The detailed evidence for the five phase-owned additions is in Native `details/00000007_shared_return_calls.jsonl` and Ghidra `details/00000009_non_returning_functions_discovered.jsonl` under their respective run directories.

### Problems and Resolutions

- “Zero oracle errors” was an ambiguous summary. It refers to the final function oracle checks, not complete per-step equivalence. This is now explicitly distinguished in the report and README.
- The full trace comparator exits 1 at the first raw metadata difference (`address_space` for symbol address `0x6`). Analyzer inputs and mutation categories can still be semantically equivalent despite raw trace-schema differences; the comparator must keep raw equality separate from normalized semantic comparisons.
- Five functions are created at different analyzer phases. No algorithm change was made without a smaller causal fixture; this remains an unresolved, concrete intermediate-state mismatch.

### Validation

- Full integration JSONL comparator: `py tests\ghidra_analysis_oracle\data\compare_analyzer_jsonl.py build\analyzer_trace_alignment_20261027\six_integration\native-traces-indcallread\run-1793112449174-0 build\analyzer_trace_alignment_20261027\six_integration\ghidra-traces-overlay-refs-normalized-v2\run-1793112166971-0` — completed in 0.935 s and exited 1 as expected at the Known trace metadata difference; reported callback counts 19 versus 23.
- Focused D/E semantic comparator — explicit reference-edge match and merged code-byte coverage match; raw event output still differs in granularity/order, so it is not a strict step match.
- Shared-context indirect-call reference regression passed earlier in this continuation, and `build.bat analyzer_cli` rebuilt successfully. The integration native run after the fix completed with zero final function-oracle errors.
- `git diff --check -- services/analyzers/shared/README.md tasks/2026-10-26_09-49-58_six-analyzer-trace-alignment.md` — passed in 0.218 s; the README's cross-worktree `CodeManager.java` reference exists.
- No cleanup was performed: the two current trace directories and their details are still evidence needed for the unresolved comparison. Earlier deletion attempts were rejected before executing, and no files were removed.

### Performance and Process Reflection

- This clarification follow-up took about 7 minutes wall time from 14:53 to 15:00 UTC. The comparator itself took 0.935 s, trace inventory took about 2 s, and the diff check took 0.218 s; the remaining time was source/result review and report/doc updates. No long test or build was repeated in this follow-up because the relevant regression, CLI build, and Native integration run had already passed after the `CALLIND` correction.
- The full comparator is deliberately allowed to fail on a mismatch; its exit code 1 is a comparison result, not an analyzer execution failure. Focused semantic comparisons were used to separate true relation/instruction-set differences from JSONL row ordering and granularity.
- No agents, worktree conflicts, rebases, or main-checkout edits occurred.
- Inspected the GTA5 trace inventory and selected six superseded Native directories for cleanup, totaling about 16.5 GiB while preserving the latest `native_shared_code_reentry_jsonl` run and the current Ghidra traces. The explicit, root-checked recursive deletion command was rejected by command policy before execution; no files were deleted. Do not retry through another deletion mechanism without an allowed command path.

### Final Outcome

- “Без ошибок” on this integration PE means final function-oracle agreement, not exact analyzer-step equality.
- Final functions/bodies/no-return state and the independently replayed final instruction inventory match exactly. D/E explicit references and code-byte coverage also match after accounting for implicit fallthrough and event coalescing.
- Full step parity is not achieved: callback counts are 19 Native versus 23 Ghidra, raw detail output diverges, and five functions are attributed to different analyzer phases. The next investigation should isolate why Shared Return creates those five functions in Native while Ghidra's Discovered Non-Returning callback does so, using a focused fixture before changing analyzer behavior.
