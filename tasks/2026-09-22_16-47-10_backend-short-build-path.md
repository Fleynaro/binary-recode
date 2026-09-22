# Execution Report: Backend Temporary Short Build Path Failure

## Task Statement

Investigate and resolve the backend build failure reported by the user: `Drive already SUBSTed` followed by `ERROR: Failed to create a temporary short build path.` Determine whether an existing SUBST mapping conflicts with the build helper, make the smallest safe repository change if required, verify a backend build path, and document any environment-only remediation.

## Execution Timeline

- **2026-09-22 16:47:10 UTC:** Started investigation in the backend checkout.
- **16:47-16:50 UTC:** Inspected `build.bat`, listed active `SUBST` mappings, and measured the long-worktree probe path. `R:` through `V:` were stale mappings to deleted worktrees, `W:` was active, and the deep worktree probe was 260 characters.
- **16:50-16:53 UTC:** Updated the short-drive selection logic in both the main backend checkout and the previously created `type-editor-derived-apply` backend worktree. The deep build selected free `X:` and completed.
- **16:53-16:54 UTC:** Verified the normal checkout build path and confirmed the temporary `X:` mapping was removed after the deep build.

## Implementation Details

Updated [`build.bat`](../build.bat) and the paired deep-worktree copy [`build.bat`](../worktrees/type-editor-derived-apply/binary-recode/build.bat). The short-path allocator now:

- Parses the `subst` table explicitly, so stale mappings whose target directory was deleted are still treated as occupied.
- Probes `R:` through `Z:` instead of stopping at `W:`.
- Uses `D:\NUL` root probing only after excluding mapped letters, without removing or reassigning any existing mapping.

The change preserves the existing delegation and cleanup flow. It only changes candidate-drive selection.

## Problems and Resolutions

The reported error was caused by stale drive-letter reservations, not by CMake or the C++ sources. `subst` reported:

- `R:` -> deleted `rpc-integration-tests` worktree
- `S:`, `T:`, `U:` -> deleted `high-pcode` worktree
- `V:` -> deleted `type-editor-fixes` worktree
- `W:` -> existing `damage-rpc-real-e2e` worktree

The old condition `if not exist "%%D:\"` misclassified inaccessible stale mappings as free. The following `subst R:` then failed with `Drive already SUBSTed`. The resolver now checks `subst` output before filesystem accessibility, and the deep build successfully used `X:`. Existing stale mappings remain untouched; they can be cleaned manually later with `subst <letter>: /D` only after confirming the mapping is no longer needed.

## Validation

Validation completed:

- `cmd /d /c "build.bat core --no-test"` from `worktrees/type-editor-derived-apply/binary-recode`: passed. CMake configured through `C:\Users\Fleynaro\AppData\Local\Temp\recode-build-X`, compiled the core target, and returned `Build completed successfully`.
- `subst` after the deep build: `X:` was absent, confirming wrapper cleanup; pre-existing `R:`-`W:` mappings were unchanged.
- `cmd /d /c "build.bat core --no-test"` from the normal `binary-recode` checkout: passed using the workspace-local `build` directory.
- `git diff --check`: passed for the root wrapper change.
- No C++ source or generated build artifact was added to the repository.

## Performance and Process Reflection

Total wall-clock duration was approximately 7 minutes 26 seconds from 16:47:10 to 16:54:36 UTC. Investigation took approximately 3 minutes, editing 1 minute, and build/validation waiting 3 minutes. The deep core build completed within the 120-second command window and compiled 143 Ninja steps after configuration; the normal checkout validation completed within the same window and required only dyndep regeneration. The focused backend build was run twice, once in the deep worktree to exercise the stale-SUBST fix and once in the normal checkout to verify the non-delegated path. No worktree conflict, rebase, blocked file, or duplicated implementation occurred. The fastest future diagnosis is to run `subst` and inspect `build.bat`'s short-path candidate logic before attempting a clean rebuild.

## Final Outcome

The backend wrapper now tolerates stale `SUBST` mappings and can select a free drive beyond `W:`. Both deep-worktree and normal-checkout focused builds pass. The main checkout has an uncommitted `build.bat` fix and this execution report; the paired deep backend worktree has the same wrapper fix plus its pre-existing task report. No C++ implementation changes were required.
