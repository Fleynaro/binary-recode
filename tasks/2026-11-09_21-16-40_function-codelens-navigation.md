# Function CodeLens Navigation and Ordering

## Task Statement

In a separate backend/frontend worktree, update function CodeLens behavior and ordering:

- For function declarations, replace the “Go to Declaration” CodeLens with “Go to Definition” and make it navigate to the corresponding function definition.
- For function definitions, move “Edit Function” to the first position in the CodeLens list, followed by “Edit Source”, “Create Tests”, and the remaining existing actions in their current relative order.
- Preserve the existing function actions and make the requested navigation work for declarations that have a corresponding definition.

The user attached a screenshot of Ped.h showing CodeLens rows above function entries with “Edit Function | Show Listing | Go to References | Go to Declaration”; a red arrow points at “Go to Declaration”. The task is to change declaration navigation and reorder the definition actions as described above.

## Execution Timeline

- 2026-11-09 21:16:40 UTC — Created paired backend and frontend worktrees with scripts/create_agent_worktree.bat global-function-codelens.
- 2026-11-09 21:17–21:29 UTC — Verified the paired paths, inspected the CodeLens provider, definition/declaration resolvers, Extension Host coverage, frontend instructions, and launch/test scripts. Implemented CodeLens ordering, declaration navigation, regression coverage, and README updates.
- 2026-11-09 21:29–21:31 UTC — Installed the frontend workspace dependencies from the local pnpm store, built contracts, formatted the test changes, and passed focused lint/type checks.
- 2026-11-09 21:31–21:40 UTC — Ran the Extension Host suite. The first test launch downloaded VS Code 1.145.2 (352 MB); the suite exposed the missing mock backend executable in this new worktree.
- 2026-11-09 21:40–21:44 UTC — Built the mock backend and reran only the two relevant Extension Host cases; both passed.
- 2026-11-09 21:45–21:47 UTC — Ran pnpm run dev:extension:real:ready from the frontend worktree. It built the frontend and backend, packaged the extension, and started the real-ready VS Code Extension Development Host.
- 2026-11-09 21:53 UTC — Reviewed both worktree statuses, verified the main workspace-file difference without modifying it, and finalized this report.

## Implementation Details

- Updated function CodeLens construction so every function action group starts with Edit Function. Function definitions then expose Edit Source and Create Tests, followed by Show Listing, Go to References, and Go to Declaration. Function declarations expose Show Listing and Go to References, followed by Go to Definition.
- Added a CodeLens command that resolves the selected declaration using the existing generated-source definition resolver, records the lookup through the navigation telemetry wrapper, and opens the returned implementation location.
- Added provider-level ordering assertions and an Extension Host regression that executes Go to Definition from a declaration and checks that the implementation file opens. Existing definition-to-declaration behavior remains covered.
- Updated the extension README with the declaration and definition CodeLens behavior.

Relevant files:

- [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts)
- [extension.ts](../../re-vscode/extension/src/extension.ts)
- [extensionHost.test.ts](../../re-vscode/extension/test/extensionHost.test.ts)
- [README.md](../../re-vscode/extension/README.md)

## Problems and Resolutions

- The new frontend worktree had no installed dependencies or built contracts. The first typecheck and lint attempts reported missing @recode/contracts imports and cascading errors; pnpm install --frozen-lockfile reused the cached packages, pnpm build:contracts built the local types, and both checks passed on retry.
- The first Extension Host run had no backend-mock/build/recode-mock.exe. It finished with 8 passing and 18 failing tests, with activation timeouts and backend status error in the affected cases. Building the mock backend resolved the setup problem; the focused CodeLens Extension Host tests then passed.
- The first Prettier check found a long assertion in the changed test. Formatted the test file and reran the check successfully.
- Initial repository searches used nonexistent src and test directories; the frontend uses extension/src and extension/test. The search was corrected. A workspace-file read expected re.code-workspace, while the paired worktree has global-function-codelens.code-workspace; scripts/show_project_paths.bat confirmed the paired paths.
- The first README patch did not match because the sentence is embedded in a single long paragraph. Replaced the exact sentence after confirming it with rg.
- A recursive inspection of the VS Code test cache ran for over 40 seconds and was interrupted. A later artifact listing used the wrong nested path. These read-only inspection attempts made no source changes. Two cleanup attempts for the Extension Host failure artifact were rejected before execution by the command policy; the failure artifact was retained for diagnosis.
- The real-ready launcher used the main backend checkout because the new backend worktree had no build directory. No backend source was changed; the frontend code and Extension Host tests ran from the task worktree.
- The existing main workspace file differs from the setup template. setup_multi_workspace.bat was not run because it would prompt to replace that customized file; the paired worktree creation script had already created its named workspace, and show_project_paths.bat verified both checkouts.
- Several investigation commands needed small corrections: the first report-write template had an unescaped JavaScript backtick; early searches used the wrong frontend directories; a package-script regex was malformed; and this PowerShell version does not support Compare-Object -Quiet. These commands made no source changes and were replaced with valid queries.
- Two attempts to remove the inspected Extension Host artifact were rejected by command policy before execution. Failure artifacts remain in the ignored test-artifacts directory for diagnosis; the VS Code test runtime remains cached locally.

## Validation

- scripts/create_agent_worktree.bat global-function-codelens — passed; created paired branches re/global-function-codelens and re-vscode/global-function-codelens.
- cmd /c .\scripts\show_project_paths.bat — passed; reported the paired worktree paths. setup_multi_workspace.bat was not run because the existing main workspace differs from its template and replacement would require confirmation.
- pnpm install --frozen-lockfile — passed once in 58.8 seconds; all 1,513 packages were reused from the local pnpm store, with no package downloads.
- pnpm build:contracts — passed once in 3.6 seconds.
- pnpm exec prettier --write extension/test/extensionHost.test.ts — passed once in 1.9 seconds.
- pnpm exec prettier --check extension/src/generatedSource.ts extension/src/extension.ts extension/test/extensionHost.test.ts extension/README.md — run twice: first failed in 7.6 seconds on test formatting; the second passed in 2.3 seconds.
- pnpm exec eslint extension/src/generatedSource.ts extension/src/extension.ts extension/test/extensionHost.test.ts — run twice: first failed in 20.8 seconds because contracts had not been built; the second passed in 7.3 seconds.
- pnpm --filter recode-vscode typecheck — run twice: first failed in 10.3 seconds because contracts had not been built; the second passed in 4.5 seconds.
- pnpm --filter recode-vscode build — passed once in 3.4 seconds.
- pnpm --filter recode-vscode test:integration:vscode — run once in approximately 11 minutes. VS Code 1.145.2 required an initial 352 MB download; the Extension Host suite reported 8 passing and 18 failing because the mock backend executable was absent. This full suite was not repeated after fixing the backend setup.
- pnpm build:backend — passed once in about 30 seconds and produced recode-mock.exe. Clang emitted 22 existing missing-field-initializer warnings in the mock model; the build completed successfully.
- pnpm --filter recode-vscode exec vscode-test --config .vscode-test.mjs --grep "anchors qualified member CodeLens actions|maps the selected member in a multi-function source file" — passed in 6.5 seconds; 2 tests passed. These cover exact CodeLens ordering, declaration CodeLens wiring, and navigation from a declaration to its implementation.
- pnpm run dev:extension:real:ready — passed once in about 83 seconds; compiled the frontend and backend, packaged the extension, and started the real-ready VS Code Extension Development Host from this frontend worktree.
- git diff --check — passed for the final frontend diff.

## Performance and Process Reflection

- Total wall-clock duration: approximately 36 minutes 28 seconds, from 21:16:40 to 21:53:08 UTC.
- Estimated time: about 12 minutes investigating the existing provider/test architecture and workspace setup, 4 minutes editing and reviewing the changes, and 20 minutes on dependency setup, builds, test execution, and waiting. Estimates use the recorded command durations and the first VS Code test download interval.
- Validation command counts and durations are listed above. The slowest step was the first Extension Host invocation, which took about 11 minutes including the VS Code download and spent about four minutes in a suite blocked by the missing mock executable. Building the mock before that suite, or using the focused grep from the start, would have saved several minutes.
- The real-ready launch reused the main checkout's configured CMake build because the task backend worktree had no build directory. Its build-and-launch phase took about 83 seconds.
- No parallel agents, worktree conflicts, rebases, blocked source files, or duplicated implementation work occurred. One recursive cache listing was interrupted after more than 40 seconds; avoiding recursive scans of installed VS Code trees would improve efficiency.
- Initial reporting/search commands, the workspace comparison, and one README patch did not match their input syntax or file layout; each was corrected after checking the actual repository state. Their combined delay was under a minute, excluding the separately recorded recursive cache scan.
- A similar task would be faster by building contracts, the extension, and mock backend before starting Extension Host tests, then using the focused test filter. The cache inspection should avoid recursive listing, and README edits should target the actual single-line paragraph content.

## Final Outcome

- Function declaration CodeLens now says Go to Definition and opens the corresponding implementation.
- Function definition CodeLens now starts with Edit Function, followed by Edit Source, Create Tests, and the existing actions.
- Focused Extension Host coverage, frontend typecheck/lint/format checks, the real-ready launch, and final diff validation passed.
- The broad Extension Host suite was attempted before the mock backend was built and reported 18 setup-related failures; it was not rerun in full after the fix. No backend source or project-data format was changed.
