# Execution Report: Debug Symbols for Runtime Patch Tests

## Task Statement

Fix standard C++ debugging of generated runtime patch tests so source breakpoints bind and are hit. The debugger now launches the test executable, but the user's breakpoint does not stop execution. The Debug Console reports that `ReCodePatchSnapshotTests.exe` was built without symbols, then runs `FUN_140001000.MatchesRecordedExecutions` successfully and exits with code 0. Ensure the focused test build produces usable debug symbols and that the launch configuration can locate and load them. Add focused regression coverage, update relevant documentation, and validate the change.

## Execution Timeline

- 2026-10-04 15:05 UTC: Started the follow-up report and plan before implementation.
- 2026-10-04 15:06 UTC: Confirmed the test preset selects Release and the executable target lacks its own compiler/linker PDB settings. Confirmed the copied SDK's managed-file hash contract and approved a target-local symbol/PDB fix plus an SDK version bump.
- 2026-10-04 15:08 UTC: Added test-target MSVC debug-information flags, disabled optimization/inlining for stable line breakpoints, set linker/compiler PDB output beside the executable, and bumped the managed SDK baseline to 2.1.0.
- 2026-10-04 15:10 UTC: The focused generated-project CMake build passed and produced both asserted PDB artifacts.
- 2026-10-04 15:12 UTC: Reviewed Microsoft's `symbolSearchPath` guidance and amended the reviewed plan to explicitly pass the executable directory to `cppvsdbg`; added focused launch-config coverage.
- 2026-10-04 15:14-15:17 UTC: Extension build, typecheck, focused unit test, lint, formatting, and paired-worktree diff checks passed after resolving one Prettier-only README formatting issue. Reviewed the final changes and recorded the remaining UI validation boundary.

## Implementation Details

In the backend SDK, [`sdk/patch/runtime_patch_test_targets.cmake`](../sdk/patch/runtime_patch_test_targets.cmake) now applies `/Zi /Od /Ob0 /Oy-` and `/DEBUG:FULL` only to `ReCodePatchSnapshotTests`. It writes the link PDB (`ReCodePatchSnapshotTests.pdb`) and compiler PDB (`ReCodePatchSnapshotTests-compile.pdb`) beside the executable for all supported configurations. The existing Release test preset stays in place, preserving its vcpkg configuration while ensuring generated `.cppm` lines and local state have debug records.

[`sdk/patch/VERSION`](../sdk/patch/VERSION) is now 2.1.0 so the hash-managed SDK migration updates unchanged SDK copies and preserves user-edited files. [`sdk/patch/README.md`](../sdk/patch/README.md) and the extension's [test-debug documentation](../../re-vscode/extension/README.md) explain the symbol behavior.

In the paired extension worktree, [`extension/src/runtimePatchTestDebug.ts`](../../re-vscode/extension/src/runtimePatchTestDebug.ts) now passes the executable directory as `symbolSearchPath` in the `cppvsdbg` launch configuration. This explicitly aligns the debugger search with the adjacent PDB outputs. [`extension/tests/runtimePatchProject.test.ts`](../../re-vscode/extension/tests/runtimePatchProject.test.ts) asserts the launch setting, and [`extension/tests/runtimePatchProjectBuild.test.ts`](../../re-vscode/extension/tests/runtimePatchProjectBuild.test.ts) builds a generated project and asserts both PDB artifacts exist next to the standalone test executable.

## Problems and Resolutions

The console output showed that the test process and GoogleTest filter were correct, but the standalone test target was built with the shared `Release` preset and had no target-level MSVC debug compile or link settings. The DLL target already had its own PDB flags; those settings did not apply to the separate `ReCodePatchSnapshotTests` executable. The test target now emits compiler and linker symbols, disables optimization/inlining that can move or remove source lines, and places the artifacts where the debugger can search for them. The launch configuration now explicitly names that search directory.

Six early read-only discovery command calls targeted files under the wrong paired checkout or an assumed header path and returned exit code 1 (about 0.1-0.6 s each); the SDK and extension files were then read from their owning repositories. No build or test command failed. The first Prettier check reported the edited SDK README was not formatted; `prettier --write` corrected it, and the final cross-repository format check passed.

## Validation

- `pnpm --filter recode-vscode exec tsx --test tests/runtimePatchProjectBuild.test.ts` — passed, 1/1 generated-project build test; test duration 41.03 s. It configures/builds the Windows Release test target, checks the executable, and verifies both compiler and linker PDBs are present beside it.
- `pnpm --filter recode-vscode exec tsx --test tests/runtimePatchProject.test.ts` — passed, 4/4 tests on both sides of the launch-config addition; final command duration 1.03 s.
- `pnpm --filter recode-vscode typecheck` — passed twice (2.52 s and 2.68 s).
- `pnpm --filter recode-vscode build` — passed twice (2.91 s and 2.99 s).
- `pnpm exec eslint extension/tests/runtimePatchProjectBuild.test.ts` and `pnpm exec eslint extension/src/runtimePatchTestDebug.ts extension/tests/runtimePatchProject.test.ts` — passed (2.55 s and 3.87 s).
- `pnpm exec prettier --check extension/tests/runtimePatchProjectBuild.test.ts extension/README.md` — passed, 0.68 s. A check of `../re/sdk/patch/README.md` initially failed in 0.45 s; `pnpm exec prettier --write ../re/sdk/patch/README.md` passed in 0.35 s. Final `pnpm exec prettier --check extension/src/runtimePatchTestDebug.ts extension/tests/runtimePatchProject.test.ts extension/tests/runtimePatchProjectBuild.test.ts extension/README.md ../re/sdk/patch/README.md` passed, 0.57 s.
- `git diff --check` passed in both the backend and frontend worktrees.
- The full extension suite was not run: the focused generated-project build test exercises the changed native target, and the focused project/config test, typecheck, and extension build cover the paired extension changes.
- No interactive VS Code debug session was launched. The CMake test verifies actual PDB production, and unit coverage verifies `cppvsdbg` receives the corresponding search directory.

## Performance and Process Reflection

Elapsed wall-clock time is about 12 minutes (15:05:33-15:17 UTC). Investigation and plan review took about 3 minutes; implementation and documentation took about 4 minutes; direct build/test waits totaled about 50 seconds, dominated by the 41-second generated CMake build. Typecheck, extension builds, focused unit tests, lint, and formatting were each kept narrow. The only validation retry was the README formatting check after applying Prettier. No concurrent-agent or worktree conflicts occurred. Six short read-only discovery calls were mistargeted while switching between the paired repositories; checking each command's working directory first would have avoided those calls.

## Final Outcome

The generated test executable now carries MSVC source/debug records and adjacent compiler/linker PDBs; `cppvsdbg` is explicitly directed to that directory. The managed SDK version ensures clean existing SDK copies receive the CMake fix. Focused native build, extension tests, typecheck, build, lint, and formatting checks passed. An interactive breakpoint hit was not manually observed in the VS Code UI; the remaining user-facing check is to rerun **ReCode: Debug Tests**, which rebuilds the generated test target and starts it with the updated symbol path.
