# Program Semantic Model: Transitive Memory Source Routes

## Task Statement

Continue the Program Semantic Model implementation toward the complete requirements in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Following the interprocedural ordinary-memory projection checkpoint, validate and strengthen its transitive call-chain behavior: when a reader calls a forwarding helper, which calls a writer, the reader’s field load should retain the exact writer STORE, complete byte/bit mapping, and every invocation route in order. Add a focused integration test and paired categorized reports; fix implementation issues exposed by the test, with bounded telemetry and documentation updates as needed. This slice must not be described as closing P4/G07 or the full Program Semantic Model goal.

## Execution Timeline

- 2026-10-20 10:37:15 UTC — Began the next focused P4/G07 continuation after checkpoint `1806de5e`.
- 2026-10-20 10:37–10:38 UTC — Reviewed the existing direct-call fixture and the guarded two-hop discriminator-route fixture. The latter tested two hops but did not check a leaf STORE as the exact source of the same ordinary field LOAD.
- 2026-10-20 10:38 UTC — Added a three-function fixture with one reader, a forwarding relay, and a leaf writer. The receiver-relative field remains at +0x10 through both ABI bindings.
- 2026-10-20 10:38–10:41 UTC — The focused wrapper invocation reconfigured CMake and rebuilt the dependent module/test target graph; the new test module compiled successfully and the focused test plus Mermaid validation passed.
- 2026-10-20 10:41–10:42 UTC — Reviewed both generated reports. The semantic report shows one complete MUST memory fact with value `0x4c3b2a19`, source and destination bit ranges `[0,32)`, and two complete routes; the raw report shows the reader → relay → writer call graph and all three local graphs.
- 2026-10-20 10:42 UTC — Updated the test README, service README rule-version notes, and design-plan continuation entry.
- 2026-10-20 10:42–10:43 UTC — Full Class Recovery VERIFY passed: 154 GoogleTests and Mermaid validation for 4,587 diagrams across 636 Markdown reports. Reviewed the diff and line-ending-only Git notices.

## Implementation Details

- Added `ordinary_field_store_across_transitive_calls_fixture` and `ProjectsOrdinaryFieldStoreAcrossTransitiveCalls` in [class_recovery_memory_state_route_tests.cppm](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm). The test installs exact reader→relay and relay→writer targets; verifies the reader LOAD names the leaf STORE, the stored constant, MUST/complete fact status, full 32-bit mapping, ordered call occurrences, +0x10 memory displacements, typed per-hop caller contexts, aggregate route telemetry, and snapshot round-trip.
- The focused test generated [the semantic report](../services/class-recovery/tests/reports/semantic_model/OrdinaryFieldStoreAcrossTransitiveCalls.md) and [the raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/interprocedural/OrdinaryFieldStoreAcrossTransitiveCalls.md). Reviewed the semantic route rows: reader RDI (`register:0x38:8`) maps to relay RCX (`register:0x8:8`), then relay RCX maps to writer RCX at the same +0x10 displacement. Both hops and the full route are marked complete.
- Documented the test and report locations in [tests README](../services/class-recovery/tests/README.md), clarified v23/v24 behavior in [service README](../services/class-recovery/README.md), and appended the verified boundary to the design plan.

## Problems and Resolutions

- The existing suite already had a relay-chain discriminator test, but it read a different field from the field written by the leaf. That left a gap: no isolated full-width ordinary memory source test tied the post-call reader LOAD directly to the transitive leaf STORE. Added a dedicated same-field fixture and explicit source-operation/value/bit-map assertions.
- The focused build took longer than expected because Ninja reconfigured changed project inputs and rebuilt 57 dependent tasks, even though only a test module and Markdown changed. The rebuild completed without compiler errors; the later full test run reused the build.
- Git emitted normal LF-to-CRLF working-copy notices for modified files. `git diff --check` exited successfully; no whitespace errors were found.

## Validation

- Focused command, run once: `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsOrdinaryFieldStoreAcrossTransitiveCalls`. Result: the selected GoogleTest passed; its test executable took 0.09 seconds, Mermaid validation parsed 4,587 diagrams across 636 reports in 21.26 seconds, and CTest took 21.58 seconds. The wrapper/build invocation took approximately 157 seconds because of CMake reconfiguration and dependency rebuild.
- Full verification command, run once: `services/class-recovery/build.bat --test`. Result: 154/154 GoogleTests across 37 suites passed in 11.498 seconds; Mermaid validation passed for 4,587 diagrams across 636 reports in 17.45 seconds; CTest total was 29.04 seconds. The command completed successfully with no additional build work.
- Snapshot behavior: repository mode remained VERIFY. The first use created the two missing paired baselines; the subsequent full run verified the full baseline set.
- `git -c core.safecrlf=false diff --check`: exit code 0. Only expected working-copy line-ending notices were printed.

## Performance and Process Reflection

- Total wall-clock duration: about 5 minutes 57 seconds, from 10:37:15 to 10:43:12 UTC.
- Estimated time distribution: investigation and fixture review about 55 seconds; code/test and documentation edits about 80 seconds; build/test execution and waiting about 3 minutes 7 seconds; report review, diff checks, and task-log updates about 35 seconds. Estimates are rounded and derive from the UTC start/end times plus tool-reported command waits.
- Each validation command was run once: focused filtered build/test (about 157 seconds wall; CTest 21.58 seconds) and full Class Recovery build/test (about 30 seconds wall; CTest 29.04 seconds). No command required retries and no tests failed.
- The focused target's unexpected dependency rebuild consumed most of the elapsed time. The full run was fast because the focused invocation had already built the target graph. No full-project suite was run because the change is confined to the Class Recovery service and this module's directly dependent reports.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated work occurred. For a similar change, avoiding an unnecessary project-input reconfigure or determining its trigger before the test invocation would save the most time.
- No parallel agents or worktree conflicts are involved.

## Final Outcome

- Added a dedicated end-to-end two-hop ordinary memory-source regression. The exact leaf STORE reaches the later LOAD through two complete typed invocation bindings, with both +0x10 substitutions and the entire dword bit map retained. Both paired reports were inspected, and full Class Recovery VERIFY passed.
- This commit-sized slice adds coverage rather than changing production resolution logic; the existing resolver already handled this exact transitive route correctly. It does not close P4/G07. Path-varying transitive writes, interprocedural byte/bit fragment composition, callee-context guard substitution, alias-sensitive strong/weak updates, stack activation/lifetime, and opaque-call clobber coverage remain open.
- The slice is ready for a checkpoint commit; its commit identifier will be recorded in the final response.
