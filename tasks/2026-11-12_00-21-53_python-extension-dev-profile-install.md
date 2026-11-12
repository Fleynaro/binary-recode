# Python Debugger Extension in Dev Profiles — Execution Report

## Task Statement

Fix the VS Code development host activation error stating that Binary ReCode Analysis Tools depends on Microsoft's Python extension, which is not installed. Add the required Python extension to the default installation performed by all `dev:extension:*` profiles, following the existing automatic installation of C++ tools. Keep the isolated profile behavior and update relevant documentation/tests.

## Execution Timeline

- 2026-11-12 00:21:53 UTC — Started investigating the shared extension profile setup and its tests/documentation.
- 2026-11-12 00:23 UTC — Added `ms-python.python` to the required isolated-profile extension list, updated unit assertions and both frontend documentation references.
- 2026-11-12 00:28 UTC — Focused profile tests passed; `pnpm run dev:extension:real:ready` rebuilt and launched successfully, installing Python/C++ extensions and their dependencies into the isolated ready profile.

## Implementation Details

- Added `ms-python.python` beside `ms-vscode.cpptools` in `tools/dev-extension-profile.mjs`. All `dev:extension:*` launchers share this installer, so mock/real and ready/onboarding/migration variants now get the Python debugger dependency by default. The isolated extension-directory scheme remains intact.
- Updated `tools/dev-extension-profile.test.mjs` to assert both required extension IDs and their ordering, optional de-duplication, and clearer installation failures.
- Updated the root and extension READMEs to explain the Python extension requirement for the `debugpy` script launch.

## Problems and Resolutions

- No implementation failures. The required ready-profile launch rebuilt 422 native build actions because the paired backend build configuration needed reconfiguration; the build completed successfully. Package staging and extension installation also succeeded.

## Validation

- `node --test tools/dev-extension-profile.test.mjs` — passed once; 5 tests, 0 failures (about 84 ms test duration).
- `node --check tools/dev-extension-profile.mjs; node --check tools/dev-extension-profile.test.mjs; git diff --check` — passed.
- `pnpm run dev:extension:real:ready` — passed. Rebuilt the real backend, prepared the Python runner package, and installed `ms-python.python` and `ms-vscode.cpptools` into the isolated profile. VS Code CLI also installed `ms-python.debugpy`, `ms-python.vscode-python-envs`, and `ms-python.vscode-pylance` as Python-extension dependencies. The ready Extension Development Host started successfully.

## Performance and Process Reflection

- Total wall-clock duration: about 6 minutes 26 seconds (00:21:53–00:28:19 UTC). Investigation/editing took approximately 1 minute; focused Node tests completed in under 0.1 seconds. The ready launch took about 5 minutes, mostly rebuilding 422 native actions (roughly 3–4 minutes) and installing extension/package dependencies (about 1 minute). No command retries or worktree conflicts occurred. The native build was more expensive than the code change, but the repository requires a successful ready-profile launch after frontend changes; no narrower launch path provides the same check that VS Code actually accepts the dependency and activates ReCode.

## Final Outcome

- All isolated `dev:extension:*` profiles now install Microsoft's Python extension by default alongside the C++ tools. The existing missing-dependency activation error is fixed in the real ready profile; five focused tests passed. No backend source changes were needed.
