# Task Statement

Continue the active Program Semantic Model implementation in the `global-isolated-dfg` worktree, focusing only on high-impact open plan items. Inspect the remaining P4/G07 memory-semantics requirements, select a concrete correctness gap that can be implemented and validated, and add focused regression coverage and required reports/observability where appropriate. Preserve unrelated pre-existing worktree changes and do not stage or commit unless requested.

# Execution Timeline

- 2026-11-04 04:35:23 UTC — Confirmed the active goal and inspected the `global-isolated-dfg` worktree and P4/G07 plan status. Dynamic invocation-qualified stack bindings and general memory-state semantics remain open.
- Investigation — Traced Global DFG cache-key construction to `(memory overlay session_identity, epoch)`, then compared it with Class Recovery overlay construction. Found that ordinary models passed the caller label through unchanged, while only models with external no-write contracts incorporated the model generation.
- Implementation — Bound every exported overlay identity to the caller label, model identity, and pinned target/image revisions. Added contract comments, span/log attributes, a same-session/different-generation regression, documentation, and a raw-report observation.
- Focused REWRITE — `build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts` completed successfully. The build recompiled dependent C++ modules and generated the paired reports.
- Focused VERIFY — The same command with `--snapshot-mode=VERIFY` completed successfully and matched the generated report snapshots.
- Final checks — Directly ran the filtered GoogleTest, ran the complete Class Recovery Mermaid report validator, reviewed the raw and semantic report files, and checked whitespace/diff integrity.

# Implementation Details

- [global_dfg.cppm](../core/contracts/global_dfg.cppm) now documents the cache identity invariant: equal `(session_identity, epoch)` pairs denote the same immutable memory rows and effects; a changed view needs a new identity or epoch.
- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) now derives every exported memory overlay identity from the caller session label, full `ProgramSemanticModel::model_id`, and the pinned target and machine-data snapshot versions. No-write call targets remain canonicalized and exported as before. Each returned overlay remains a standalone immutable view at epoch 1; generation changes are represented in its identity.
- [class_recovery_dispatch_integration_tests.cppm](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) extends `ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts`: two lifetime-effect model generations exported with the same session label must have different Global DFG cache identities, while rebuilding the same model produces the same identity. The test also checks the new telemetry attribute.
- Updated [Class Recovery README](../services/class-recovery/README.md), [source README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and the P4/G07 progress record in [the PSM plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- The paired semantic-model snapshots were regenerated and verified. The paired raw Global DFG report includes the new cache-isolation observation: [lifetime-end report](../services/class-recovery/tests/reports/global_dfg/control_flow/ExternalLifetimeContractAllowsLifetimeEnd.md) and [no-lifetime-end report](../services/class-recovery/tests/reports/global_dfg/control_flow/ExternalLifetimeContractDeclaresNoEnd.md).

# Problems and Resolutions

- The first Mermaid-validator invocation exceeded `exec_command`'s 30-second initial yield. Its wrapper did not preserve the returned session ID, so that attempt's result could not be collected. Re-ran the validator with a wrapper that awaited the process; the complete validator passed in 41.36 seconds. This was a tool-orchestration issue, not a test failure.
- CMake rebuilt 105 Ninja steps for REWRITE and 43 for VERIFY after the module dependency scan/configuration refresh. Both completed without compiler or test failures; no implementation workaround was needed.

# Validation

- Passed:
  - `cmd.exe /c "build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts"` — exit 0; the focused GoogleTest and both registered Class Recovery CTest targets passed; paired reports regenerated. Approximately 7m03s.
  - `cmd.exe /c "build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts"` — exit 0; snapshots verified and both registered CTest targets passed. Approximately 2m34s.
  - `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts` — 1/1 GoogleTest passed in 70 ms.
  - `ctest --test-dir build -R "^class_recovery_mermaid_validation$" --output-on-failure` — 1/1 passed; all categorized Class Recovery Mermaid reports parsed in 41.36s.
  - `git diff --check -- <changed implementation, test, documentation, and plan files>` — exit 0. Git emitted only existing LF/CRLF working-copy notices.
  - `rg -n "[ \\t]+$" <affected files>` and `rg -n "Parse error" <four regenerated reports>` — no matches. The Mermaid parser, rather than the text search, is the authoritative syntax validation.
- Not run: the full Class Recovery or Global DFG test suites. The behavior change is isolated to memory-overlay identity; focused build/test plus the complete categorized Mermaid corpus were used.
- Disk check after build: approximately 37.1 GB remained free on C:.

# Performance and Process Reflection

Task duration was 24m18s, from 04:35:23 to 04:59:41 UTC. Approximate time split: 6m investigation, 5m implementation/docs/tests, 10m20s build and validation waits, and 3m final report review. The estimates are rounded; build and validation command durations are reported separately above. The REWRITE and VERIFY build commands were each run once; the focused executable was run once. Mermaid validation was invoked twice because the first wrapper yielded after 30 seconds without collecting its session result; the successful controlled run took 41.36 seconds. No full suite was repeated, no agents or additional worktrees were used, and no commit/staging action was performed. A narrower way to avoid the two expensive CMake dependency scans would be to run the already-built focused executable in REWRITE/VERIFY mode directly when the build tree and snapshot-mode wiring are known to be current; here the build script was retained to validate the registered targets and expected report lifecycle.

# Final Outcome

Closed one P4/G07 cache-safety correctness gap: exported memory overlays from different PSM generations can no longer share a Global DFG query-cache identity merely because a caller reused a session label. The focused test, paired report snapshots, full categorized Mermaid validator, and whitespace checks pass. No unrelated dirty worktree changes were reverted, staged, or committed. This does **not** complete P4/G07 or the overall PSM plan: dynamic invocation-qualified stack identity, general alias-aware byte/bit memory epochs and strong/weak updates, and broad clobber/lifetime coverage remain high-priority open work.
