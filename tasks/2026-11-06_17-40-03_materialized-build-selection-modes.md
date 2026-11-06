# Materialized Build Selection Modes

## Task Statement

Make the generated, read-only materialized C++ source tree buildable as a standalone `.exe` using the existing CMake project and MSVC, separate from the editable-function Patch SDK DLL build. Leave recovered function bodies unchanged during this stage. Provide and use a `build_materialized_sources.bat` script in `recode/build` for that executable.

Make one JSON file beside `recode/build/CMakeLists.txt` the source of all build selection settings, consulted on every CMake configure. Support `all` (all canonical read-only function `.cpp` files and function/type/global headers), `types` (type headers only, with no function bodies), and `selected` (paths chosen by the user). If the JSON is missing, preserve compatibility by building `all`. Create a default config in `selected` mode with every canonical read-only header enabled and no function `.cpp` files enabled, so functions can be added incrementally.

Add one Explorer context-menu entry for canonical read-only `.h`/`.cpp` files and their folders. It must inspect the effective JSON selection and include an excluded selection or exclude a fully included selection; a folder rule applies recursively to read-only descendants. The user further clarified that Include and Exclude must be one menu item, with its label and action determined by the current inclusion state. Preserve editable source copies and the separate patch DLL workflow.

The user attached a screenshot showing the VS Code Explorer at `recode/types/ghidra/engine/engine.h`, with the context menu open near existing ReCode entries (“Edit Generated File Layout”, “Add Data Type”, and “Edit Data Type”). A red arrow points to the intended location for the compilation-selection item. The requested action also applies to directories.

## Execution Timeline

- 2026-11-06 17:40 UTC — Began inspecting the backend and frontend main checkouts, existing generated-source build support, and Explorer commands.
- Around 18:06 UTC — Implemented the JSON-driven CMake source selection, managed config template, backend config initialization, Explorer toggle, focused tests, and documentation. Corrected the config lookup to use the generated CMake source directory rather than the SDK helper directory.
- Around 18:07 UTC — Ran CMake selection smoke checks against a synthetic read-only source tree, covering missing-config fallback, the default header selection, types-only selection, recursive folder rules, and an executable link.
- Later in the task — Built the focused backend RPC test target, fixed a source compile issue and a stale test assertion, then passed the focused artifact test. Frontend unit, typecheck, and lint checks passed after resolving one lint issue.
- Later in the task — Ran `pnpm run dev:extension:real:migration` from the frontend main checkout. The integrated frontend/backend build succeeded and the VS Code Extension Development Host started in migration profile. No GTA 5 profile was run.
- 2026-11-06 18:34 UTC — Reviewed the single Explorer contribution and documented the standard VS Code API limitation on dynamic contributed menu titles; finalized this report.

## Implementation Details

- Reworked [`sdk/patch/recode_materialized_sources.cmake`](../sdk/patch/recode_materialized_sources.cmake) to validate and consume `build/materialized_sources.json` at every configure, default to `all` when absent, resolve recursive path rules by specificity, and compile selected headers as standalone translation units. It excludes editable `functions/*/build` copies and includes generated global storage needed to link the executable.
- Added [`sdk/patch/materialized_sources.json.in`](../sdk/patch/materialized_sources.json.in) with `mode: "selected"`, `includeAllHeaders: true`, and empty `pathRules`. Updated [`runtime/rpc/service/runtime_patch.cppm`](../runtime/rpc/service/runtime_patch.cppm) to publish the config only when absent, preserving existing user settings.
- Added the TypeScript selection contract and file/folder JSON mutation in the frontend checkout at `extension/src/materializedBuildSelection.ts`. It validates the source-tree boundary, skips symlinks and editable `build/` directories, determines the recursive effective state, and atomically updates only the JSON file. Inclusion from `types` mode moves to `selected` so a function can be added.
- Registered exactly one Explorer context-menu contribution for the toggle command in `extension/package.json`; its handler in `extension/src/extension.ts` picks include or exclude from the current config. Added seven focused cases in `extension/tests/materializedBuildSelection.test.ts`. Updated [`sdk/patch/README.md`](../sdk/patch/README.md) and backend artifact tests.
- The contributed Explorer label is the neutral static text “ReCode: Toggle Compilation Inclusion”. VS Code's documented `explorer/context` contribution takes a static command/title, and its selected URI is supplied to the handler only after the user invokes the menu. The extension API does not provide a hook to compute a per-resource dynamic title when the menu is rendered. Therefore the single item's action and feedback are state-dependent, while the label cannot switch between “Include” and “Exclude” using the standard Explorer contribution. See [VS Code contribution points](https://code.visualstudio.com/api/references/contribution-points).

## Problems and Resolutions

- **MSVC environment was missing:** the first focused CMake build was launched outside `vcvars64` and failed to find standard headers. Retried under the Visual Studio environment.
- **A compile error in the backend test target:** `std::error_code` was declared after its first use in the config-copy path. Moved the declaration ahead of that use; the target then built successfully.
- **A focused artifact test asserted an obsolete generated target name:** updated the assertion to the category-based standalone-header target name, rebuilt, and reran the test successfully.
- **An initial ESLint run reported import ordering:** corrected the import order and reran ESLint successfully.
- **Dynamic Explorer label requirement:** official extension contribution documentation describes static command titles and does not expose the clicked Explorer resource until command invocation. Kept one neutral toggle item, with the state-dependent include/exclude behavior requested. A dynamic label would require a different UI surface or new VS Code API support.
- **Synthetic CMake fixture cleanup:** the temporary ignored fixture at `build/materialized-config-smoke-20261106-1807` was created for validation and its resolved path was checked inside this checkout's `build` directory. Cleanup was rejected by automatic filesystem policy twice, including a retry that enumerated the fixture entries. The ignored fixture remains; no tracked source or project data was targeted.
- **VS Code module build warnings:** MSVC/Ninja emitted analyzer module BMI location disagreement warnings during the large build, but completed with exit code 0. No source change was made for these unrelated warnings.

## Validation

- Frontend focused tests: `pnpm exec tsx --test tests/materializedBuildSelection.test.ts` — 7/7 passed (Node-reported duration about 0.18 s; shell wall time about 0.6 s).
- Frontend typecheck: `pnpm run typecheck` — passed (about 2.57 s).
- Frontend lint: `pnpm exec eslint src/extension.ts src/materializedBuildSelection.ts tests/materializedBuildSelection.test.ts` — passed on rerun (about 4.47 s).
- Backend focused target: `call vcvars64.bat && cmake --build build/backend-tests --target recode_runtime_rpc_tests --parallel 4` — successful after fixing the environment and compile issue. It was invoked four times across the initial environment failure, source compile failure, successful build, and post-assertion rebuild; individual durations were not retained. Ninja also printed the BMI warnings noted above.
- Backend focused test: `build\backend-tests\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=RuntimePatchArtifact.InitializesReadOnlySourceExecutableBuildAndBatchScript` — 1/1 passed (GTest-reported duration about 0.063 s).
- CMake smoke check: a PowerShell inline harness configured and built a synthetic executable for (1) absent JSON => `all`, (2) generated default => all headers, (3) `types`, and (4) recursive directory include plus child `.cpp` exclude. All configurations selected the expected inputs and the synthetic `ReCodeMaterializedSources.exe` linked successfully (about 4.3 s total). The one-off inline harness was not saved as a repository script; its fixture path is recorded above.
- Integrated frontend profile: `pnpm run dev:extension:real:migration` from `C:\RE\re-vscode` — exited 0; compilation/preparation succeeded and the migration-profile Extension Development Host started. This command compiled 523 backend tasks and took roughly 3 minutes of build/wait time. GTA 5 was not launched.
- `git diff --check` in both the backend and frontend main checkouts — passed (only Git LF-to-CRLF informational warnings appeared for backend files).
- The full backend test suite was not run for this feature change; validation used the changed artifact test and synthetic CMake build. No full-suite result is claimed.

## Performance and Process Reflection

- Total wall-clock task duration was approximately 54 minutes 23 seconds, from 17:40 UTC to 18:34:23 UTC. Approximate allocation: 12 minutes investigation, 14 minutes editing/review, 16 minutes backend/frontend compilation and integrated launch, 8 minutes focused checks and smoke validation, and 4 minutes report/review and cleanup attempts. These are estimates from timestamps and tool output; individual backend build durations were not retained.
- The frontend unit suite, typecheck, and lint each ran once successfully; lint had one earlier failed run. The backend target build ran four times, including two failures before a successful build and one rebuild after correcting its assertion; the focused backend test ran twice, once against the stale assertion and once after correction. The synthetic CMake harness ran once. The migration-profile integrated build/launch ran once.
- Focused validation was used during iteration to keep feedback tied to the changed CMake selector, artifact initializer, and Explorer command. The complete backend suite was intentionally omitted for this task; the focused artifact test and a real integrated migration-profile launch were run instead. The frontend's full package test suite was not run.
- Failed attempts included one PowerShell-wrapped Node manifest edit that stopped at shell quoting before changing files, the missing-MSVC-environment build, the source compile error, the stale focused-test expectation, the initial lint import-order issue, two fixture-cleanup policy rejections, and brief cross-checkout path typos during final inspection. Exact durations for failed invocations were not preserved; the path and quoting errors returned immediately.
- No parallel agents, worktree conflicts, rebases, or duplicated implementation occurred. Work stayed in the main backend and frontend checkouts. A similar task would be faster by saving the synthetic CMake harness for repeat use, running all MSVC builds inside `vcvars64` from the first attempt, and recording per-command timing/logs automatically.

## Final Outcome

- Implemented the three JSON-driven selection modes, the missing-file `all` fallback, and a managed `selected` default that includes all canonical read-only headers.
- Added recursive file/folder include-exclude behavior through exactly one Explorer item and retained the separate editable Patch DLL workflow. The action is state-dependent; the Explorer label remains a neutral static “Toggle” label because the standard VS Code contribution API does not support per-resource dynamic titles.
- Added/updated focused backend/frontend coverage, CMake documentation, and generated-project initialization. The focused backend artifact test, CMake smoke executable build, frontend tests/typecheck/lint, and required migration-profile launch passed.
- No recovered function bodies were edited. Full backend tests and frontend full-suite tests remain unrun. The ignored temporary CMake fixture remains because cleanup was blocked by filesystem policy.
