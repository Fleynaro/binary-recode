# ReCode Python RPC Client and Runner — Execution Report

## Task Statement

Implement the previously approved plan in the isolated paired backend/frontend worktrees. Build a public, asynchronous, strictly typed Python HTTP JSON-RPC package named `recode-rpc-client` and imported as `recode_rpc_client`; it must be a high-level RPC client, not a native binding or embedded Python runtime. Implement the complete RPC contract currently documented in `runtime/rpc/API.md`, typed request/result DTOs, category facades, documentation, and unit tests that do not connect to a real backend.

Provide two API layers: a complete lower-level typed `client.rpc` facade with no public generic `send_rpc`, and an optional ergonomic OOP layer over it. The OOP layer should cover all persistent/long-lived RPC entity families with local snapshots, staged local edits, and `pull()`/`push()` where meaningful. A push advertised as a batch must use one RPC request; add an appropriate combined backend method if a logically atomic mutation currently spans several methods, or leave those commands explicit. Read-only/transient values and events should be typed immutable objects; action-oriented handles should expose explicit async commands. The project example must be a meaningful domain sample that creates a structure, adds several fields locally, pushes once, and prints its result.

The Python package and its ReCode project runner must use HTTP JSON-RPC only; do not introduce a Python stdio connection path. Support unsolicited runtime events through the bounded HTTP notification mechanism. Add standalone discovery, an Extension Host runner that injects the exact active ReCode instance/client into scripts, user-owned scripts under `recode/scripts`, a debuggable launch configuration, and the Explorer command `ReCode: Run Python Script`. Provide English package docs, packaging metadata, strict typing/lint configuration, unit/contract tests, release checks, and keep `runtime/rpc/API.md`, `runtime/rpc/AGENTS.md`, TypeScript contracts, backend/mock behavior, the Python client, and tests synchronized.

The user attached a screenshot asking whether a script can read and print a type's main fields, then stage a name and field edit locally before synchronization. The screenshot informed the OOP snapshot/pull/push examples in the plan.

## Execution Timeline

- 2026-11-11 22:09:49 UTC — Started the implementation goal; created this execution report before repository investigation.
- 2026-11-11 22:30–23:10 UTC (approx.) — Implemented the generated contract exporter, async HTTP transport, typed facades/DTOs, discovery, event polling, and initial type resources; brought up the paired frontend RPC contract and runner scaffolding.
- 2026-11-11 23:10–23:30 UTC (approx.) — Added function/project resource handles, wired public client properties, added the richer structure-creation script, mock notification replay, launch profile merge, and focused frontend tests.
- 2026-11-11 23:30–2026-11-12 00:09 UTC — Completed entity facades, notification transport, package and extension integration; ran package/extension/native validations and rebuilt the ready profile. Total wall time from task start: about 119 minutes.

## Implementation Details

Implemented the approved plan in the paired `python-rpc-client-plan` worktrees:

- Added a distributable Python package with a complete generated `client.rpc` API (137 methods, 562 DTO definitions), authenticated loopback HTTP transport, discovery, typed errors, and bounded async notifications. The public client has no generic `send_rpc` method.
- Added local model resources for types, functions, bookmarks, and project/workspace snapshots, plus explicit debug-session, source-file, trace-recording, task-queue, and trace-analysis clients. Type field edits are local until one `push()` request; the checked-in example creates a packet-header structure, adds three fields, pushes it once, and prints the result. Other RPC operations remain available through the complete typed, categorized `client.rpc` surface.
- Added native HTTP notification retention/polling in `runtime/rpc`, an `API.md` entry and synchronization rule in `AGENTS.md`, and mock Extension Host support for the same feed.
- Added VS Code Python script discovery, the `ReCode: Run Python Script` Explorer command, a debuggable `launch.json` profile, exact active instance ID injection, the project-owned example, and extension packaging of the runner/client dependencies.
- Added English quickstart/API/event docs, package metadata, strict Pyright/Ruff configuration, contract checks, Python unit tests, and runner path tests.

Primary references: [Python package](../runtime/rpc/python/README.md), [API contract](../runtime/rpc/API.md), [VS Code Python runner](../../re-vscode/extension/src/pythonScriptCommands.ts), and [execution plan](../runtime/rpc/PYTHON_RPC_CLIENT_PLAN.md).

## Problems and Resolutions

- The first execution-report write attempted to pipe Markdown directly into Python and failed with a syntax error (<1 second); the report was immediately written correctly with PowerShell.
- An initial workspace-path probe used a malformed JavaScript template string (rejected before command execution) and then assumed the file would be named `re.code-workspace`; the project helper showed the expected location, and `setup_multi_workspace.bat` created it successfully.
- The first contract exporter run used the TypeScript checker API incorrectly (`checker.getDocumentationComment`); switched to `symbol.getDocumentationComment(checker)` and reran successfully. A schema inspection also found boolean literal values emitted as null; corrected the exporter and regenerated the schema.
- The Node dependency setup triggered by the first contract check took about two minutes and made concurrent shell searches slow; subsequent contract typechecks completed in about 1.3 seconds.
- The first Python DTO/RPC source generator draft failed `py_compile` due quoting in generated method docstring assembly. The renderer was simplified to use repr-encoded docstrings. Compile checks then identified Python keywords used as generated field, method, and category names; the generator now appends `_` to those identifiers. The corrected generator and emitted files compile successfully. No source or user data was lost.
- The first Python test command used the system interpreter, which did not have the editable package/dependencies; reran in `runtime/rpc/python/.venv` after installing the package and dev tools. A first install attempt exposed a UTF-8 BOM in `pyproject.toml`; the BOM was removed.
- Initial Pyright/Ruff runs surfaced real strict-type gaps and lint on generated files. The generated files remain machine-managed and contract-tested; the generator now emits valid `JsonValue` imports, handwritten code is strict-typed, and Ruff excludes generated transport boilerplate from style diagnostics. Final package lint and Pyright checks pass.
- The Python script path test initially expected a shorter error message than the runner returns; updated the assertion to match the intended containment error and reran both tests successfully.
- The first `build.bat rpc --test` attempt failed compiling the added C++ test because integer JSON values used implicit conversions. Changed those values to explicit `std::int64_t`. The next attempt compiled and linked the RPC target, but CMake emitted module-location disagreement diagnostics and then continued into CTest. CTest completed 61/63: the transport-managed `notifications/next` route needs to be represented in the metadata inventory test; `BackendServiceIntegrationTest.BitFieldTypesRoundTripAndRegenerateHeaders` failed its existing generated-header assertions. This task did not change type generation, so the second failure is documented as unrelated.
- The first contract `python:check` after package regeneration reported a stale shared schema. Re-exported it from the TypeScript contract and reran the check successfully (137 RPC methods and five notification payloads).
- The full backend CTest run exposed one metadata-inventory omission for the transport-managed notification poll method. Added it to the inventory and reran the focused method-metadata and notification-route tests successfully. The remaining full-suite failure is `BackendServiceIntegrationTest.BitFieldTypesRoundTripAndRegenerateHeaders`, which exercises unrelated generated-header behavior; no type-generation code was changed here.
- The first integrated ready-profile launch failed because the packaging script tried to copy the Python staging tree onto itself. Removed the redundant copy, validated the staged CPython 3.12 import, and launched `pnpm run dev:extension:real:ready` successfully after the packaging fix. The launch starts the Extension Development Host; the sample script was not manually run against a live project/backend.
- A cleanup command was rejected by the command runner's safety policy while attempting to remove task-local generated directories. The generated package build outputs/cache therefore remain in the isolated worktree; the package `.venv` was retained as well. No source data was targeted.

## Validation

- `pnpm --filter @recode/contracts typecheck` — passed; TypeScript contract build also passed.
- `pnpm --filter @recode/contracts python:export` and `python:check` — passed; current schema has 137 methods and five notification payloads.
- `py -3.12 tools/generate_contract.py --check` (package `.venv`) — passed; 137 methods and 562 DTOs generated.
- `.venv/Scripts/pyright.exe` — passed with 0 errors, warnings, or information diagnostics in strict mode.
- `.venv/Scripts/ruff.exe check src tests tools` — passed.
- `.venv/Scripts/python.exe -m unittest discover -s tests -q` with `PYTHONPATH=src` — passed, 15 package unit/contract tests.
- `extension/python` runner tests with the package source on `PYTHONPATH` — passed, 2 tests covering allowed project paths and rejection of out-of-tree files.
- `.venv/Scripts/python.exe -m build --sdist --wheel` — passed; generated both sdist and wheel. Inspected the wheel and verified it includes `py.typed` and resource modules.
- `pnpm --filter recode-vscode typecheck` and `pnpm --filter recode-vscode exec tsx --test tests/rpcAgentServer.test.ts tests/debugLaunchManifest.test.ts` — passed; 7 focused frontend tests.
- `cmd /c build.bat rpc --test` — after fixing an explicit integer conversion in the new fixture, build and full CTest completed in 452 seconds: 61/63 passed. The method-inventory omission was fixed; focused method-inventory and notification-route tests then passed. The one outstanding full-suite failure is `BackendServiceIntegrationTest.BitFieldTypesRoundTripAndRegenerateHeaders` (unrelated type-generation assertion).
- `pnpm run dev:extension:real:ready` — completed successfully after the packaging fix and opened the ready-mode Extension Development Host. This verified compilation/launch, not running the Python example against an active project.
- `git diff --check` — passed in both worktrees; backend emitted only expected LF-to-CRLF working-copy warnings.

## Performance and Process Reflection

Completed in about 119 minutes from the report timestamp. Estimated time allocation: 20 minutes investigation/contract mapping, 48 minutes implementation, 24 minutes validation and fixes, 20 minutes native/frontend build and test waiting, and 7 minutes environment/worktree/tooling setup. The full native CTest was run once after the fixture compile fix and took 452 seconds; a focused native rerun then validated the changed metadata and notification path. Python checks (Ruff, strict Pyright, 15 unit/contract tests, generator check, sdist/wheel build), runner tests, TypeScript checks, seven focused frontend tests, package staging, and the required ready-profile launch all completed successfully. Initial failed attempts and their fixes are listed above. Work stayed in paired isolated worktrees; there were no parallel-agent conflicts, rebases, or blocked files. To shorten a similar task, start with a contract coverage inventory and focused native test filter before one full CTest run, and validate package staging before the full integrated launch.

## Final Outcome

Implementation is complete in the paired worktrees. The public package provides the full typed HTTP RPC contract and ergonomic local/editable resources for key persistent entities, with typed lower-level facades for every RPC method. The VS Code runner discovers the exact active backend instance, supports debugging and project-owned scripts, and ships a nontrivial structure-creation example. HTTP-only transport is enforced; no embedded/native Python binding or stdio path was added. Remaining limitations: the example was not manually executed against a live project/backend; one unrelated bit-field integration test fails in the full backend suite; and task-generated build/cache outputs were left in the isolated worktree after the safety policy rejected cleanup.
