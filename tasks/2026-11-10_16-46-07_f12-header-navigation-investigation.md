# F12 Navigation Across Generated Headers Investigation

## Task Statement

Investigate why F12 navigation fails for some generated C++ headers while navigation to function definitions below those headers works. Determine how to make every generated header navigable and make types, functions, and globals defined in headers discoverable by F12 from any related source location, so the generated source files are connected as one navigable project. For this phase, investigate only: do not change implementation files.

The user attached a screenshot of `FUN_140001C30.cpp` in VS Code. It shows `#include "classes/Ped_/Ped_.h"`, the caret/hover on `Ped_`, and the diagnostic “No definition found for 'Ped_'”; several generated function headers are included on subsequent lines. This suggests both include-file navigation and symbol navigation from generated source are in scope.

## Execution Timeline

- **2026-11-10 16:46:07 UTC:** Began read-only investigation and created this report before inspecting implementation details.
- **16:47 UTC (approx.):** Located the paired frontend checkout with `scripts/show_project_paths.bat`; reviewed prior generated-source F12 work and the frontend navigation implementation.
- **16:49 UTC (approx.):** Compared the class-header include path in the screenshot against path-family checks used by the registered definition provider. Confirmed that `classes/` is omitted from both include recognition and provider document recognition.
- **16:50 UTC (approx.):** Traced grouped-header source mapping through the frontend controller and backend RPC. Existing controller/backend paths can look up custom generated headers by exact path and resolve their indexed members.
- **16:50 UTC:** Ran `runtime/rpc/rpc-agent.bat discover`; no live backend instances were available for a project-specific reproduction.
- **2026-11-10 16:51 UTC:** Completed the source-level investigation. No product code was changed.

## Implementation Details

No implementation files were changed. The only intended workspace change is this report.

The most likely direct cause is a frontend path-family allowlist gap:

- [navigationDiagnostics.ts](../../re-vscode/extension/src/navigationDiagnostics.ts#L60) accepts generated include operands only when they start with `types/`, `functions/`, or `globals/`. The screenshot's `classes/Ped_/Ped_.h` therefore is not recognized as a ReCode include, and the registered ReCode definition provider returns no generated-file location for it.
- [extension.ts](../../re-vscode/extension/src/extension.ts#L2249) routes include operands through that predicate. The path resolver itself can test a contained root-relative candidate and open an existing file, but it is never called for `classes/...` today.
- [navigationDiagnostics.ts](../../re-vscode/extension/src/navigationDiagnostics.ts#L93) also limits generated document recognition to `types/`, `functions/`, and `globals/`. The provider uses that predicate before dispatching symbol F12 for a document. Consequently F12 from inside a `classes/...` header is also skipped by ReCode's standard definition provider.
- The same predicates control root detection when a class header is opened directly, so include navigation from that document can also fail to find its `recode` root if no initialized source tree or containing workspace folder supplies it.

The backend and lower-level frontend controller already have more general support:

- [sourceMapping.ts](../../re-vscode/extension/src/sourceMapping.ts#L85) accepts any `.h` or `.cpp` document contained under the generated root. [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts#L2685) can resolve a custom header through the exact indexed `source/file/get` path lookup. The controller's grouped-header tests use `classes/Ped/Ped.h` and exercise `resolveSymbolAt` directly.
- [resolution.cppm](../runtime/rpc/service/source/resolution.cppm#L135) accepts a custom header after indexed generated-file membership checks, and accepts a selected function ID after validating its exact generated-file owner. Type declarations and grouped function declarations can therefore be source-mapped from a class header once the editor provider routes the request.
- [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts#L1382) resolves included paths relative to the generated root/current file and opens existing contained candidates. [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts#L1430) routes symbol definition to the backend and then follows stable type/global/function identities to their materialized source paths.
- The standalone materialized-source CMake target already enumerates `classes/*.h` and `classes/*.cpp` alongside function, type, and global files. This makes the interactive navigation provider's missing class family a stronger explanation than the separate materialized compile target.

Coverage explains why this escaped earlier checks: [navigationDiagnostics.test.ts](../../re-vscode/extension/tests/navigationDiagnostics.test.ts#L34) and [extensionHost.test.ts](../../re-vscode/extension/test/extensionHost.test.ts#L1472) test includes under `types/`, `functions/`, and `globals/`; grouped-header controller tests cover `classes/` symbol mapping directly, but do not invoke the actual registered VS Code definition provider on a class include or a symbol in a class header.

A focused follow-up should remove the duplicated three-directory assumption for safe files under the active generated root (while retaining containment checks and excluding `build/`), then add provider-level cases for `classes/` includes and F12 on type/function/global symbols in a grouped header. The backend source-map work appears reusable; the primary repair is in frontend navigation eligibility and its regression coverage.

## Problems and Resolutions

- No live runtime RPC instance was discoverable, so the exact screenshot project could not be queried or reproduced. The source-level path mismatch is direct, but the identity of the VS Code provider that displayed the toast cannot be confirmed from this session.
- A few combined inspection commands initially addressed files relative to the wrong checkout or guessed a nonexistent report path; those reads failed quickly. Subsequent commands used the printed frontend path or the backend checkout and retrieved the relevant code. No files were modified by these commands.
- The repository has no clearly located runtime publisher for `compile_commands.json` in the inspected frontend/backend source. This issue is explained by ReCode's own registered navigation provider's eligibility filters, but interactive C++ language-service configuration was not independently verified.

## Validation

- Read-only source inspection only. No build or tests were run because the user asked to study the issue and change nothing.
- Inspected frontend include and definition provider registration, generated-source path recognition, custom file lookup, type/function/global definition resolution, backend `source/resolveSymbol`, grouped-header tests, and the materialized-source CMake selection.
- `scripts/show_project_paths.bat` — succeeded; resolved backend `C:\RE\re` and frontend `C:\RE\re-vscode`.
- `runtime/rpc/rpc-agent.bat discover` — succeeded in about 0.49 seconds and reported no ReCode runtime instances.
- `git status --short` — frontend checkout remained clean. In the backend checkout, this investigation added only this report; other untracked task reports were present before or alongside this task and were left untouched.

## Performance and Process Reflection

- Total wall-clock duration: about 5 minutes (16:46:07–16:51 UTC).
- Estimated time: about 4 minutes 35 seconds investigating, about 25 seconds creating/updating this report, 0 seconds editing product code/building/testing, and less than 1 second waiting for the runtime-discovery command.
- Each focused search/read command completed in under 1 second. No test/build command was run. One RPC discovery command ran once. No long validation was repeated or skipped beyond the explicit investigation-only boundary.
- Several file reads were initially aimed at the wrong checkout and failed in under a second; correcting the working directory resolved them. No setup, dependency, disk-space, worktree, agent, rebase, or merge conflicts occurred.
- For a follow-up implementation, add the missing class-family provider tests first, then make the smallest shared path-recognition change and rerun only those Extension Host cases plus the relevant unit tests.

## Final Outcome

The screenshot's `classes/Ped_/Ped_.h` include is excluded by the frontend's generated-include allowlist, while generated function includes are accepted. The same family restriction prevents ReCode's standard symbol-definition provider from handling F12 within a class header. Existing frontend controller and backend code can perform indexed lookup and source mapping for grouped headers, so the evidence points to a frontend routing gap rather than absent backend identities. No product code was changed. A live project reproduction and interactive language-service configuration check remain outstanding.
