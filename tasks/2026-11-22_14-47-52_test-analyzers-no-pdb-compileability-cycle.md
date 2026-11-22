# No-PDB Analyzer Artifacts Compileability

## Task Statement

Make every type, global, and function source artifact produced by `dev:extension:test_analyzers_integration_no_pdb` compile. Use the latest compiler-error report at `tasks/2026-11-21_13-50-05_test-analyzers-no-pdb-compiler-errors.md` and the user's guide at `C:\Users\Fleynaro\Downloads\how-to-fix-compile-errors.txt`. Launch the profile, request decompilation of all functions through `rpc-agent.bat`, compile the full artifact set, and document the current error groups and affected functions. Before general fixes, add focused tests that fail for each addressed behavior. Implement general, localized fixes in the decompiler, materializer, or artifact pipeline as evidence warrants; after fixes, refresh all source artifacts through RPC without re-migrating or re-decompiling, wait for refresh tasks, and compile again. Continue the fix-refresh-compile loop until there are no compile errors. Use focused tests and Grafana/Tempo where they provide useful evidence, and completely revert any fix that does not reduce the intended errors or introduces new failures. Before entering this phase, complete Phase 1's required repeat migration artifact build, full backend validation, Ghidra review, focused repairs, and verified commit.

## Execution Timeline

- **2026-11-22 14:47:52 UTC** — Began this continuation by auditing the active goal, the current worktree, disk space, and the latest Phase 1 validation state. Phase 1 still needs its required final artifact rebuild, full backend rerun, and commit before this phase proceeds.

## Implementation Details

- No-PDB compiler-error source: [latest compiler error report](2026-11-21_13-50-05_test-analyzers-no-pdb-compiler-errors.md).
- No-PDB fix guidance: `C:\Users\Fleynaro\Downloads\how-to-fix-compile-errors.txt`.
- The current branch has staged source/materializer changes from the active task and unstaged test/report-baseline updates from the preceding migration verification. Preserve the staged work and separate Phase 1 and Phase 2 evidence when committing.

## Problems and Resolutions

- Phase 1's first full backend run passed 67 of 71 CTest entries; four failure groups were traced to stale expectations/report snapshots and were fixed. Focused reruns passed, but the required final full rerun has not yet been performed.

## Validation

- Initial environment audit: approximately 28.8 GB free on `C:`; enough for another build/test cycle, but check again before generating the no-PDB profile artifacts.
- Current task phase has not yet launched `dev:extension:test_analyzers_integration_no_pdb` or compiled its artifact set.

## Performance and Process Reflection

- Elapsed time at report creation: just started; prior Phase 1 validations and fixes are documented in [migration verification report](2026-11-22_13-06-45_migration-postfix-compile-verification.md).
- Prefer the repository's `build.bat` wrapper for C++ tests so the MSVC environment is initialized. Use bounded RPC pages and queue status filters instead of retrieving the entire source inventory in one response.

## Final Outcome

- Pending. Phase 1 final verification and commit are prerequisites; Phase 2 will then proceed through repeated profile refresh, compile, report, test, and general-fix cycles until the no-PDB artifact set compiles without errors.
