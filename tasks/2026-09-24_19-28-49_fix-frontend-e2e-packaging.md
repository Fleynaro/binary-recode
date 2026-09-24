# Fix Frontend E2E Packaging

## Task Statement

Fix frontend E2E startup so the VS Code extension package includes the runtime dependencies required for extension activation in mock and real-backend E2E modes. Verify the corrected package and E2E launch paths.

## Execution Timeline

- 2026-09-24 19:28:49 UTC: Started by reproducing and tracing the E2E extension activation failure to the VSIX staging process.
- 2026-09-24 19:29-19:33 UTC: Inspected runtime dependencies and tried pnpm deployment/direct pnpm-link copies. VSCE's npm dependency scanner rejected the incomplete pnpm layouts; an install probe also changed the workspace lockfile, which was restored immediately.
- 2026-09-24 19:33-19:37 UTC: Switched staging to a standalone production npm install, packaged a VSIX containing 72 production dependencies, and removed the Windows shell-launch warning from the installer invocation.
- 2026-09-24 19:37-19:42 UTC: The first mock E2E retry stopped before build because the prior pnpm probe had pruned workspace dev dependencies. Restored all dependencies with the frozen lockfile and reran; extension activation succeeded and Mocha reached its UI tests.
- 2026-09-24 19:42-19:48 UTC: Ran the real-backend E2E suite; extension activation and backend readiness succeeded, but the first real analysis scenario timed out.
- 2026-09-24 19:49-19:51 UTC: Removed an obsolete staging cleanup line, rebuilt the final VSIX, confirmed required runtime modules in the archive, and ran final formatting/lint/diff checks.
- 2026-09-24 19:51:43 UTC: Completed final status checks and updated this report.

## Implementation Details

- Updated [`tools/package-extension.mjs`](../../re-vscode/tools/package-extension.mjs) to retain all external runtime dependencies from the extension manifest, omit only the compile-time-only `@recode/contracts` workspace dependency, and run an isolated `npm install --omit=dev --ignore-scripts --no-package-lock` in the temporary package stage. The flat installed production tree is passed to VSCE for dependency discovery and packaging.
- Updated [`extension/.vscodeignore`](../../re-vscode/extension/.vscodeignore) to include the staged production `node_modules` tree instead of allowing only `vscode-jsonrpc`.
- The package contained 72 runtime dependencies, including `@opentelemetry/api-logs`, the OpenTelemetry SDK/exporters, and `vscode-jsonrpc`. The final VSIX was 9.76 MB with 6,054 files.
- `@recode/contracts` is removed from the packaged manifest because all imports from it are type-only and erased from compiled JavaScript. The compiled `dist` tree was searched to confirm there are no runtime `@recode/contracts` requires.

## Problems and Resolutions

- `pnpm deploy --prod --legacy` left VSCE with a pnpm virtual-store-only layout; `vsce --dependencies` failed because npm could not resolve the full tree. Copying only direct pnpm packages also omitted transitive dependencies. Replaced both with a standalone production npm install in the disposable package stage; `npm list --production --depth=99999` then resolved the complete tree and VSCE packaged it.
- A `pnpm install --dir extension/.package --prod` probe unexpectedly operated on the workspace and pruned development tools, causing `pnpm test:e2e` to fail immediately with `'tsc' is not recognized`. Restored dependencies using `pnpm install --frozen-lockfile`; the lockfile was restored to its original state and is not part of the final diff.
- Mock E2E now activates and runs UI tests, but one listing test fails with `TimeoutError: listing viewport did not return to its first logical row`; 9 tests passed. This is a behavioral assertion after startup, not a packaging/activation failure, and was not changed in this launch fix.
- Real E2E now activates the extension and connects to the real backend, but its first scenario fails waiting for `real native analysis completes`; 0 passed, 1 failed, 5 pending. This is a real-analysis test timeout after launch, not a missing-package error, and is outside the packaging fix.
- Final archive inspection initially used `rg`, which is not available in this PowerShell environment. Repeated the check with `findstr`; all required package manifests were found in the VSIX.

## Validation

- `pnpm build` — passed; contracts, webview, extension, and mock backend built successfully.
- `node tools/package-extension.mjs` — passed on the final script; npm installed 72 production packages and VSCE created `recode-vscode-0.1.0.vsix` (6,054 files, 9.76 MB).
- `tar -tf recode-vscode-0.1.0.vsix | findstr /C:"extension/node_modules/@opentelemetry/api-logs/package.json" /C:"extension/node_modules/@opentelemetry/sdk-node/package.json" /C:"extension/node_modules/vscode-jsonrpc/package.json"` — passed; all three required manifests were present.
- `pnpm test:e2e` — extension activated and Mocha ran. Result: 9 passing, 1 failing (`opens the unified virtualized code/data listing in the real VS Code WebView`); timed out waiting for the listing viewport to return to the first logical row. Total runner time was about 4 minutes 5 seconds. Artifacts: `test-artifacts/e2e/2026-09-24T19-37-58-425Z-42284/`.
- `pnpm test:e2e:real` — extension activated, backend status reached `ready`, and real analyzer workflow began. Result: 0 passing, 1 failing, 5 pending; the first scenario timed out waiting for real analysis completion. Total runner time was about 5 minutes 23 seconds. Artifacts: `test-artifacts/e2e/2026-09-24T19-42-55-143Z-32068/`.
- `pnpm exec prettier tools/package-extension.mjs --check` — passed.
- `pnpm exec eslint tools/package-extension.mjs` — passed.
- `git diff --check` — passed. Frontend diff is limited to `tools/package-extension.mjs` and `extension/.vscodeignore`.
- No `pnpm test:all` or full E2E rerun after the final removal of an obsolete no-op cleanup call; the final VSIX was rebuilt and its dependency contents verified. The E2E runs exercised the same packaging behavior immediately before that non-functional cleanup.

## Performance and Process Reflection

- Total wall-clock duration: 22 minutes 54 seconds (19:28:49-19:51:43 UTC).
- Approximate investigation/design time: 5 minutes; implementation/editing: 3 minutes; build/package attempts and checks: about 4 minutes; E2E execution and waits: about 10 minutes. Approximate timings use runner timestamps and tool output.
- `pnpm build` completed in under 10 seconds. Final npm dependency installation took about 7 seconds; VSCE packaging completed in the same command. Mock E2E took about 4 minutes 5 seconds and real E2E about 5 minutes 23 seconds.
- Commands run once unless noted: `pnpm build` once; package-extension script multiple times during iteration (two failed dependency-layout approaches, one successful package, and one final package); mock E2E twice (first stopped at missing `tsc` due the install probe; second ran 10 tests); real E2E once; formatter, lint, archive inspection, and diff check once. No full project test-all command was run.
- Time lost to retries/setup was about 3 minutes: resolving pnpm-vs-npm dependency layout, restoring workspace dev dependencies after the mis-scoped install probe, and repeating E2E after restoration.
- No parallel agents, worktree conflicts, or rebases. An additional agent was used only to summarize the long captured E2E outputs.
- A faster approach would be to verify npm production-tree resolution (`npm list --production`) immediately after staging before launching VS Code, and avoid package-manager install experiments from a nested workspace directory. A startup-only extension activation smoke check can separate packaging failures from long UI/analysis failures.

## Final Outcome

- Fixed E2E packaging startup: both mock and real VSIX runs now install and activate the extension with its OpenTelemetry runtime dependencies present.
- E2E suites are not fully green. Mock has one post-start listing viewport failure; real has one post-start real-analysis completion timeout. These are surfaced separately from the fixed launch issue and remain unmodified.
- No backend source or test behavior was changed. Follow-up work, if desired, is to investigate the two post-start E2E failures independently.
