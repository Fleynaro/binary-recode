# Task Execution Report: S2.2 Vptr Chronology and Dispatch

## Task Statement

Continue implementing the Program Semantic Model acceptance matrix after committing S2.1. Complete S2.2 by ensuring that constructor-time base-to-derived vfptr changes are observed in order, virtual slot loads resolve automatically from the current table state, and the fixture preserves uncertainty instead of claiming an exhaustive target set or treating base and derived types as simultaneously live. Review existing coverage first, add or repair the smallest necessary integration fixture, generate paired reports where the case changes, and validate the relevant Class Recovery tests.

## Execution Timeline

- 2026-10-18 05:22 UTC: began S2.2 after saving S2.1 as commit `aa30cd1e`.
- 2026-10-18 05:22-05:24 UTC: reviewed the S2.2 acceptance row and the existing lifecycle test. It already stored Entity then Vehicle vptrs, but had no Entity virtual call between those stores, so it did not prove dispatch while the base table was current.
- 2026-10-18 05:24-05:27 UTC: added an Entity query target and base-phase CALLIND, tightened the report oracle to the actual field offsets, and regenerated both reports.
- 2026-10-18 05:27-05:31 UTC: passed the focused report-generating test and the full Class Recovery snapshot suite in VERIFY mode after retrying one transient MSVC module-output failure.

- 2026-10-18 05:31 UTC: completed staged review, confirmed `git diff --cached --check`, and saved S2.2 as commit `dab753a5`.
## Implementation Details

- Extended [the existing vptr lifecycle fixture](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) rather than duplicating its image and lifetime setup. It now performs an Entity query after the Entity vptr STORE and before the Vehicle vptr STORE, then a Vehicle query after the derived STORE. The later Vehicle destructor, Entity destructor, and Ped address-reuse calls remain in the same scenario.
- Added a distinct generic `entity_virtual_query` body and an absolute relocation from Entity table slot `+0x08`. The assertions order both constructor-phase calls, check each of five CALLIND sites against its current STORE and immutable slot relocation, require one listed phase-specific target, and retain `residual_unknown` on every call so the target set is not called exhaustive.
- Aligned the report-only C sketch with the actual machine accesses: Entity `value` at `+0x10`, Vehicle query data at `+0x20`, Vehicle destructor marker at `+0x28`, and Ped query data at `+0x18`. Source names remain report-only.
- Updated the [S2 matrix continuation](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md), [test guide](../services/class-recovery/tests/README.md), and [service guide](../services/class-recovery/README.md). Regenerated the [semantic lifecycle report](../services/class-recovery/tests/reports/semantic_model/VptrTransitionsFollowConstructionAndDestructionPhases.md) and [raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/interprocedural/VptrTransitionsFollowConstructionAndDestructionPhases.md).
- No production service code changed; S2.2 is validated through its integration fixture and paired reports.

## Problems and Resolutions

- The first full VERIFY attempt stopped with MSVC `C3474` because the Global DFG builder and runtime telemetry compiles could not open their output `.ifc` files. The process exited with code 1 after about 40.7 seconds. No build process remained, the output directories existed, and rerunning the same command completed the rebuild and tests; the failure was transient and did not reproduce.
- An early `rg` invocation used a PowerShell-invalid wildcard path and returned an OS path error in about 0.3 seconds. Re-running with ripgrep's `--glob` option succeeded and located the existing lifecycle test.

## Validation

- `.\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryDispatchIntegration.SeparatesVptrPhasesAcrossDestructionAndAddressReuse` - passed (2/2 CTest entries; GoogleTest 0.11 seconds, Mermaid validation 13.31 seconds, 13.56 seconds total CTest time; wrapper elapsed about 147.1 seconds while the snapshot-mode switch rebuilt dependencies).
- First `.\build.bat class_recovery --test --snapshot-mode=verify` - failed during MSVC module compilation with the transient `C3474` output-file error described above; no test cases ran.
- Retry of `.\build.bat class_recovery --test --snapshot-mode=verify` - passed (2/2 CTest entries; GoogleTest 8.29 seconds, Mermaid validation 10.77 seconds, 19.17 seconds total CTest time; wrapper elapsed about 136.2 seconds).
- Reviewed the regenerated target table and traversal summary: Entity CALLIND at `ram:0xd50005` resolves to `ram:0xd51700`; Vehicle CALLIND at `ram:0xd5000c` resolves to `ram:0xd51300`; their exact reaching stores are ordered around the `vehicle_construction_store`. All five dispatches keep one listed candidate plus residual unknown. Mermaid validation parsed every generated Class Recovery diagram.
- `git diff --check` and staged review remain before the S2.2 savepoint commit.

## Performance and Process Reflection

- Total wall time through commit was about 9 minutes 45 seconds (05:22:06 to 05:31:51 UTC).
- Estimated effort: about 1 minute 45 seconds inspecting the plan and existing coverage, about 1 minute 50 seconds editing and updating reports/docs, about 5 minutes 25 seconds in builds/tests, and roughly 5 seconds on final spot checks; estimates are based on command and message timestamps.
- Validation count: one focused REWRITE command passed; one full VERIFY command failed before tests; one full VERIFY retry passed. Focused CTest time was 13.56 seconds and final full CTest time was 19.17 seconds. The `REWRITE` to `VERIFY` switch triggered a dependency rebuild; the retry reused outputs and completed in about 136.2 seconds.
- One exploratory file search failed because the shell interpreted a wildcard in the path; using `rg --glob` corrected it. No dependencies, formatter, static-analysis, parallel agent, or worktree operation was used. The temporary MSVC `.ifc` issue cost about 40.7 seconds plus one retry, but the retry did not reproduce it.
- A similar change would be faster by querying the existing matrix cases with ripgrep `--glob` from the start and avoiding a snapshot-mode toggle until both report edits are final; the latter would avoid rebuilding dependencies solely to rewrite then verify snapshots.

## Final Outcome

- S2.2's missing base-phase dispatch is implemented, reported, and committed as `dab753a5`. Exact constructor-store chronology, base and derived table-slot targets, uncertainty preservation, and the later destruction/reuse phases pass the full Class Recovery VERIFY suite.
- S2.3-S2.11, S3, and the rest of the overall plan remain open. Commit this S2.2 savepoint, then continue with S2.3.
