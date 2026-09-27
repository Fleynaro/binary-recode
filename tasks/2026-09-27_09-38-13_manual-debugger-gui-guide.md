# Manual Debugger GUI Guide

## Task Statement

Explain how to begin manually testing the debugger feature in the VS Code GUI, including launching or attaching to an executable and starting a debugging session. Verify the repository's actual setup and commands before giving instructions.

## Execution Timeline

- 2026-09-27 09:38 UTC: Began checking the paired worktree's launch, extension-host, backend, and debugger configuration instructions.
- 2026-09-27 09:42 UTC: Confirmed the real-backend development launcher, its backend-path override, native DAP launch/attach configuration, and existing compiled backend/worker/package artifacts.

## Implementation Details

- No product code changed. The manual workflow uses [`extension/README.md`](../../re-vscode/extension/README.md), [`tools/launch-real-extension.mjs`](../../re-vscode/tools/launch-real-extension.mjs), [`tools/real-backend.mjs`](../../re-vscode/tools/real-backend.mjs), [`extension/src/debugConfiguration.ts`](../../re-vscode/extension/src/debugConfiguration.ts), [`extension/package.json`](../../re-vscode/extension/package.json), and [`runtime/rpc/API.md`](../runtime/rpc/API.md).
- The frontend launcher starts a separate VS Code Extension Development Host and selects the real backend executable via `BINARY_RECODE_BACKEND_PATH`. The backend itself is started by the extension; no separate server command is needed.
- Confirmed the paired worktree already contains `build-debugger/recode-backend.exe`, its debugger worker, the packaged extension, and the `test_analyzers_integration.exe` fixture.
- Confirmed launch configurations without `program` use the open project's binary when one exists, otherwise a native executable picker; attach without `processId` opens a searchable native process picker.

## Problems and Resolutions

- The standard path resolver looks in `re/build`, while this task's built production backend is in `re/build-debugger`; setting `BINARY_RECODE_BACKEND_PATH` in the same PowerShell session makes the GUI launcher use the correct worktree binary.
- The ready-mode helper opens a prepared analyzed fixture project, so an omitted `program` launches that fixture. For an arbitrary executable, use onboarding/no project to get the native file picker, or set the executable path explicitly in `launch.json`.

## Validation

- Read the frontend native debugging documentation and checked the actual DAP configuration provider and `recode` debugger contribution.
- Inspected the real Extension Development Host launcher and confirmed backend executable selection behavior.
- Verified the production backend, private debugger worker, packaged extension, and analyzed fixture executable are present in this worktree.
- No build, tests, or GUI session were run for this how-to response.

## Performance and Process Reflection

- Total wall-clock duration: approximately 4 minutes as of 2026-09-27 09:42 UTC.
- Investigation: approximately 4 minutes; editing: report update only; build/test time: 0 minutes; wait time: negligible.
- No build or tests were needed to document an already compiled GUI workflow; no retries, parallel work, or worktree conflicts occurred.
- A similar request is fastest when the paired-workspace setup and debugger launch configuration are documented together.

## Final Outcome

- Ready-to-copy real Extension Development Host command and DAP launch/attach configuration are provided in the final response, with separate instructions for the analyzed fixture and arbitrary executables.
- Remaining practical limitation: generated C++ line mapping and source breakpoints require the matching executable to be loaded/analyzed in the ReCode project. Raw process debugging can still be tested through native launch/attach without that mapping.
