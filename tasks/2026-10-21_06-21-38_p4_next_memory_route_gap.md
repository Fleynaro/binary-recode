# P4 Next Memory Route Gap

## Task Statement

Continue the active Program Semantic Model implementation after checkpoint `f09152d8`. Resume the incomplete P4/G07 memory work by inspecting its unchecked plan requirements, selecting the next concrete high-priority gap based on the current implementation and tests, and implementing that slice with the required regression tests and report updates. Preserve conservative unknown and may results for unsupported alias, epoch, call, or lifetime cases. Run focused and directly dependent validation, update the design plan, and keep the overall goal active until all required gates are complete.

## Execution Timeline

- 2026-10-21 06:21:38 UTC - Started this continuation and created the report before reviewing the next P4/G07 implementation gap.
- 2026-10-21 06:22-06:26 UTC - Inspected the P4/G07 checklist, existing memory-route regressions, and the TLS/global/stack origin fixture. Confirmed that memory-region overlays intentionally describe a TLS template, while `query_memory_alias` treated its equal template address as process-wide identity.
- 2026-10-21 06:26 UTC - Added a conservative TLS alias downgrade and expanded the existing static/TLS/stack integration test to compare same-template TLS observations against process-global observations.

## Implementation Details

- `services/class-recovery/src/class_recovery_service.cppm` now returns `may_alias` without an overlap-bit guarantee for distinct overlapping TLS field observations when no runtime thread binding exists. It preserves proven disjoint ranges and exact process-global overlap. The change protects the semantic alias query from confusing a TLS template coordinate with a concrete thread instance.
- `services/class-recovery/tests/class_recovery_stress_tests.cppm` extends `SeparatesStaticTlsAndStackStorageOrigins` with assertions for uncertain TLS overlap and unchanged must-overlap classification for process-global storage.
- `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` records this narrow closure and keeps P4/G07 explicitly open.

## Problems and Resolutions

- A review of TLS handling found that `query_memory_alias` shared the absolute-storage comparison path for RAM and TLS. Equal TLS template coordinates therefore could produce `must_alias` or `must_overlap` without a thread identity proof. The query API has no same-thread execution token, so distinct TLS observations now keep only possible overlap. The exported TLS overlay remains useful for synchronous Global DFG call resolution, where the route itself supplies same-thread execution; the general alias query does not receive that route proof.

## Validation

- Passed: `git diff --check` (no whitespace errors).
- Passed: `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins`. The focused Class Recovery executable test passed; the dependent Mermaid validation also passed against generated Class Recovery and checked-in Global DFG reports. CTest reported 2/2 entries passed (GoogleTest executable 0.09 s, Mermaid validation 17.26 s, total test time 17.55 s).
- Failed setup attempt: `services/class-recovery/build.bat --help` took about 10.4 s and did not show help because the wrapper forwards arguments after selecting `class_recovery`; without `--test`, CMake had not created the `class_recovery_tests` target. Recovered by using the supported `--test` option and a GoogleTest filter. This was a command-usage issue, not a code failure.
- A diagnostic `rg --files services/class-recovery | rg "build\.bat$"` returned no match because the wrapper file was not listed by that search; `Get-ChildItem` located it. One later exploratory `rg` expression also had a quoting/regex syntax error. Neither affected source or validation.
- The focused wrapper invocation took about 2m43s end-to-end, including CMake configuration and the test entries. It performed a broad initial test-module compile because this preserved build directory had previously been configured without `BUILD_TESTING`; it was not a full-project build.

## Performance and Process Reflection

- Investigation used targeted `rg` and `Get-Content` reads; no full repository scan or full-project test run was needed to identify the certainty issue.
- Total wall time was about 9m10s through final diff review (2026-10-21 06:21:38–06:30:48 UTC). Investigation took about 4m54s; the code and documentation edit plus final review took about 1m30s; the build/test wrapper took about 2m43s, of which 17.55s was CTest and roughly 2m25s was configuration/compilation. There were no intentional sleeps or agent waits.
- The test command ran once. `git diff --check` ran once and passed. The wrapper usage error ran once and cost about 10.4s; it happened because `--help` was assumed to be valid on the module wrapper. Next time, inspect the wrapper and use `--test` directly instead of probing with an unsupported help flag.
- The main avoidable delay was the first `BUILD_TESTING` configuration, which forced compilation of the aggregate Class Recovery test modules. Keeping the preserved build configured with tests enabled will make the next focused change cheaper. No full-project checks were run because the change only alters Class Recovery TLS alias classification.

## Final Outcome

- Completed this P4/G07 increment: TLS template overlap without runtime thread identity is now reported as possible rather than guaranteed, with focused regression coverage and an updated design-plan continuation note.
- The Program Semantic Model goal remains active. General same-thread proof contexts, path-sensitive memory epochs, alias-driven updates, stack activation identity, and opaque side-effect summaries remain open; this increment does not claim P4/G07 completion.
