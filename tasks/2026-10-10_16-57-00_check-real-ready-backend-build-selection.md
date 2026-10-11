# Task Execution Report: Real Ready Backend Build Selection

## Task Statement

Verify whether the frontend `dev:extension:real:ready` workflow checks for a `build` directory in the current checkout and uses that checkout when available, falling back to the main checkout when it is absent. Determine whether it currently always builds from the current checkout. The purpose is to avoid rebuilding the backend from scratch unnecessarily. Make a focused correction only if the intended fallback behavior is missing.

## Execution Timeline

- 2026-10-10 16:57 UTC — Created this report before investigation.
- 2026-10-10 16:57 UTC — Located the paired frontend checkout with `scripts/show_project_paths.bat`; inspected the dev script and backend build/resolution path.
- 2026-10-10 16:58 UTC — Confirmed `dev:extension:real:ready` always ran `build:real-backend`, which built in the paired backend checkout before the existing executable resolver could fall back to main.
- 2026-10-10 16:58 UTC — Added build-root selection, focused unit coverage, and README documentation.
- 2026-10-10 16:58 UTC — Reran focused tests and reviewed `git diff --check` plus the final frontend diff.

## Implementation Details

- Added `findBackendBuildRoot` in [real-backend.mjs](../re-vscode/tools/real-backend.mjs). It keeps the paired backend checkout when its `build` entry is a directory and otherwise resolves the main checkout from linked-worktree Git metadata.
- Updated [build-real-backend.mjs](../re-vscode/tools/build-real-backend.mjs) to select that root before fingerprinting and invoking the serialized `build.bat rpc` build. This means a fresh worktree without `build` no longer gets configured and compiled from scratch; its main checkout is selected instead.
- Added both selection cases to [real-backend.test.mjs](../re-vscode/tools/real-backend.test.mjs), and documented the behavior in [README.md](../re-vscode/README.md).
- No dependencies or environment variables were added.

## Problems and Resolutions

- An initial patch did not match the README paragraph because the target text was part of a longer line. The patch made no changes; applying the complete paragraph as context resolved it.
- One exploratory read guessed a `.mjs` filename for the lock runner, while the actual file is `build-real-backend-locked.ps1`. The command reported the missing path; the actual script was then inspected. No implementation impact.
- The selected main checkout still goes through the existing fingerprinted, incremental `build.bat rpc` path. The change prevents building a clean worktree when its `build` directory is absent; it does not suppress rebuilding a selected checkout whose source fingerprint changed.

## Validation

- `node --test tools/real-backend.test.mjs` — passed 8/8 tests on two runs. Node-reported test durations: 146.7 ms and 174.7 ms; command wall times: approximately 0.26 s and 0.31 s.
- `git diff --check` — passed; command wall time approximately 0.25 s.
- Reviewed the final diff and frontend working tree; only the four intended frontend files were modified. The task report is the only task artifact added in the backend checkout.
- Did not run `pnpm dev:extension:real:ready` or a native build: the focused tests cover the root-selection rule, while the dev command launches a VS Code host and may build native targets.

## Performance and Process Reflection

- Total elapsed wall-clock time was approximately 1 minute 34 seconds, from 16:57 to 16:58 UTC.
- Estimated active inspection and implementation time: about 1 minute; test and diff checks: under 1 second of measured command wall time; remaining time was spent reviewing results and updating this report. No separate long build or wait occurred.
- The focused test command ran twice, once before and once after the final directory-type guard. No full build or unrelated test suite was run.
- One patch-context retry and one incorrect exploratory filename lookup added a few seconds. No parallel agents, worktrees, rebases, blocked files, or duplicated implementation occurred.
- A future iteration could save the patch retry by editing the long README paragraph with narrower surrounding context. The existing build-root helper and focused test file made the actual behavior change quick to validate.

## Final Outcome

The frontend launcher now selects the paired checkout when that checkout has a `build` directory, and selects the main checkout when it does not. Previously, the executable resolver had a main-checkout fallback, but the preceding build step still targeted the paired checkout first, so a fresh worktree could trigger the slow build before fallback was considered. Focused tests pass. A complete VS Code launch and native build were not run.
