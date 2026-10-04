# Execution Report: Standard C++ Debugger Dependency

## Task Statement

Investigate why ReCode's test-debug commands fail with VS Code's "Configured debug type 'cppvsdbg' is not supported" message and why the Install button does not find the official debugger. Determine whether cppvsdbg is built into VS Code or requires the Microsoft C/C++ extension, identify any omission in the current ReCode integration, and make the standard compiled-C++ debugger usable through a clear, supported setup.

The user attached screenshots showing the unsupported cppvsdbg dialog and an Extensions Marketplace search for @category:debuggers cppvsdbg that lists only "Smart Multi-Process Debugger". This is a follow-up to the runtime patch test/debug commands in the existing paired worktree.

## Execution Timeline

- 2026-10-04 14:37 UTC: Confirmed both paired worktree branches and clean status. Created and reviewed a plan before implementation.
- 2026-10-04 14:38 UTC: Official Microsoft documentation confirmed the C/C++ extension is required for `cppvsdbg`; identified its Marketplace ID as `ms-vscode.cpptools`. Inspected the ready-mode launcher and confirmed it creates an isolated extensions directory with no installed providers by default.
- 2026-10-04 14:40 UTC (approx.): Approved the reviewed plan and implemented automatic provider installation in the isolated development profile, plus a command-level missing-provider prompt for other profiles.
- 2026-10-04 14:42-14:53 UTC: Added regression coverage and documentation, then ran focused checks, an extension build, and the complete extension unit suite. The complete suite passed all 137 tests; final whitespace/diff checks passed in both worktrees.

## Implementation Details

In the paired VS Code worktree:

- [`tools/dev-extension-profile.mjs`](../../re-vscode/tools/dev-extension-profile.mjs) now always installs Microsoft's `ms-vscode.cpptools` into the isolated Extension Development Host profile. Optional `RECODE_DEV_EXTENSIONS` entries are merged and deduplicated; the profile hash accounts for the required provider. The install timeout was increased to five minutes to cover this larger Marketplace package.
- [`extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts) checks for the provider before building or starting a test-debug session. If it is absent, the command explains the dependency and offers **Find Microsoft C/C++**, which opens Marketplace search for the exact official extension ID. The ReCode WinDbg debugger remains separate.
- [`extension/src/runtimePatchTestDebug.ts`](../../re-vscode/extension/src/runtimePatchTestDebug.ts) exports the official provider ID; [`extension/tests/runtimePatchProject.test.ts`](../../re-vscode/extension/tests/runtimePatchProject.test.ts) asserts this dependency alongside existing launch configuration coverage.
- [`tools/dev-extension-profile.test.mjs`](../../re-vscode/tools/dev-extension-profile.test.mjs) covers default installation, merging/deduplication of optional IDs, validation, and install failure reporting.
- Updated the root and extension READMEs to document the provider requirement and isolated development profile behavior.

The extension is intentionally not declared as a hard `extensionDependencies` requirement: native test debugging is an optional ReCode workflow, and requiring the C/C++ extension for every ReCode activation would impose an unnecessary install on users who do not debug generated C++ tests.

## Problems and Resolutions

The user's Marketplace search used `@category:debuggers cppvsdbg`; it did not identify Microsoft's package because `cppvsdbg` is the debugger type contributed by **C/C++**, whose Marketplace ID is `ms-vscode.cpptools`. The failure was compounded by ReCode's developer launcher using a separate `--extensions-dir`, so globally installed extensions were unavailable in that host. The launcher now installs the exact provider into its own profile, and other profiles get an actionable exact-ID search from the command.

No source or test failures remained. The first full-suite invocation returned a live command session after the default 10-second wait; its completion status was not captured at that point. A second invocation was allowed to finish and passed. This was a command wait-window issue, not a test failure.

## Validation

- `node --test tools/dev-extension-profile.test.mjs` — passed, 4/4 tests (run twice: once before and once after tightening the installation error message; final run took 0.23 s).
- `pnpm --filter recode-vscode typecheck` — passed, 2.18 s.
- `pnpm --filter recode-vscode exec tsx --test tests/runtimePatchProject.test.ts` — passed, 4/4 tests, 0.98 s.
- `pnpm exec eslint tools/dev-extension-profile.mjs tools/dev-extension-profile.test.mjs extension/src/extension.ts extension/src/runtimePatchTestDebug.ts extension/tests/runtimePatchProject.test.ts` — passed, 4.14 s.
- `pnpm exec prettier --check tools/dev-extension-profile.mjs tools/dev-extension-profile.test.mjs extension/src/extension.ts extension/src/runtimePatchTestDebug.ts extension/tests/runtimePatchProject.test.ts README.md extension/README.md` — passed, 1.05 s.
- `pnpm --filter recode-vscode build` — passed, 3.22 s.
- `pnpm --filter recode-vscode test` — final run passed, 137/137 tests; reported suite duration 39.99 s. It was invoked twice because the first tool call yielded after 10 s without preserving its session identifier; the second run completed successfully.
- `git diff --check` — passed in both paired worktrees; final status contains only the seven intended frontend source/documentation files and the two task reports.
- No interactive C++ debug session was launched in the VS Code UI. The test host is isolated and launching `dev:extension:real:ready` would start a user-facing extension host; provider installation and command behavior are covered by the launcher unit test and extension source tests instead.

## Performance and Process Reflection

Total elapsed wall-clock time was about 16 minutes, from 14:37:13 UTC through 14:53 UTC. Investigation and plan review took about 3 minutes; implementation and documentation took about 5 minutes; builds, tests, lint, and formatting consumed about 1 minute of direct command wait, including a roughly 40-second full test suite. Remaining elapsed time was spent inspecting the paired repositories, reviewing the diff, and recording results. No code failures, worktree conflicts, or duplicated edits occurred. The only retry was the full test suite after its first invocation exceeded the tool's 10-second initial wait window; setting a longer wait at the outset would have avoided repeating the suite.

## Final Outcome

The unsupported debugger type is addressed for both supported workflows: ReCode's isolated development launcher installs Microsoft's C/C++ extension automatically, and a command in another profile gives the user a direct Marketplace search by official ID. The standard `cppvsdbg` configuration is retained for the standalone compiled test executable. Build, typecheck, formatting, lint, and all extension unit tests passed. The remaining manual check is to relaunch `pnpm dev:extension:real:ready` from the updated paired worktree and confirm the native test-debug command starts under the C++ debugger in the user's VS Code environment.
