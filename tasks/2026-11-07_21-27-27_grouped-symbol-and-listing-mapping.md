# Task Execution Report: Repair Grouped Symbol and Listing Mapping

## Task Statement

Investigate and fix failures in generated C++ after grouping the `engine::Ped` methods into shared `Ped.h` and `Ped.cpp` files. The user clarified that a file containing one function works, but a file containing multiple functions breaks symbol operations. The expected outcome is that the active function in a grouped file is identified from its location, so F2 rename and edits to function parameters and parameter types work in both declarations and definitions, and selecting decompiled body text highlights the corresponding Code/Data Listing instructions.

The broader reported Group Methods regressions include a missing moved type declaration, repeated adjacent `namespace engine` blocks (including nested namespaces), missing CodeLens actions for grouped methods, and Code/Data Listing navigation failing to open a function because the backend omitted its generated source path. The user also provided migration diagnostics where `source/resolveSymbol` failed on a managed generated `Ped.cpp`, with `no-symbol-mapping`, `generatedSymbol: false`, `generatedRenameable: false`, and `generatedTypeChangeable: false`. The reported operation IDs were `op_30cfad86b2ec4009abdef739e2302aa8` and `op_255e04f0-8bae-41b3-88b5-2f9dd1fa9d59`.

The attached screenshots show: (1) grouped method bodies in `Ped.cpp` while only one unrelated declaration has CodeLens actions; (2) separate repeated `namespace engine` blocks around adjacent methods; (3) a selected decompiled function body with no corresponding listing instruction highlight; and (4) a constructor identifier where F2 fails. Another screenshot/error states that selecting `FUN_140002080` in Code/Data Listing cannot open the function because the backend queued it without returning its generated source path. Preserve the existing separate generated type and source files and make grouped-member navigation behave as it does for single-function files.

## Execution Timeline

- 2026-11-07 21:27:27 UTC — Created this report before investigation.
- 2026-11-07 — Reproduced the grouped-file distinction: symbol resolution without a selected member returned `Unknown source document`; grouped source metadata identified only its first member.
- 2026-11-07 — Traced frontend rename and instruction-selection paths to the file-level entity ID, then updated them to identify the nearest function marker at the active cursor or selection line.
- 2026-11-07 — Extended the backend grouped-header resolver to continue to the selected function map when a grouped type map has no match for a method declaration or parameter.
- 2026-11-07 — Added focused frontend and backend regressions; corrected an initial assertion to match the established source-map entry shape.
- 2026-11-07 — Ran focused frontend checks, a focused backend integration test, and the required real migration launch. The migration launch completed successfully with a separate build output while the user's original backend remained live.
- 2026-11-07 22:17 UTC — Final source diff, report, launch, and validation review.

## Implementation Details

- In the frontend, [sourceMapping.ts](../../re-vscode/extension/src/sourceMapping.ts) resolves the nearest `// <recode-function id="...">` marker using current-document lines. [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts) uses that ID for editor context, `source/resolveSymbol`, and source-to-instruction mapping; it includes the selected ID in the symbol cache key and avoids attributing positions outside a grouped member to the first function in the file.
- [extensionHost.test.ts](../../re-vscode/extension/test/extensionHost.test.ts) verifies symbol, parameter-name, and parameter-type resolution uses the selected member ID and that a selected body maps to the corresponding listing address. [sourceMapping.test.ts](../../re-vscode/extension/tests/sourceMapping.test.ts) covers function-marker lookup across multiple functions and positions outside member blocks.
- In the backend, [resolution.cppm](../runtime/rpc/service/source/resolution.cppm) keeps grouped type-header resolution bounded to the selected function identity: after a generic type map misses a token, it can continue through the already selected function's source map. [backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm) verifies parameter name and parameter type resolution in a shared type/method header. The test also exercises the generated grouped source and its compile check.
- No new RPC method or project-wide index was added. Grouped lookups use the selected function identity already passed by the extension and the backend's indexed function and owner resolution.

## Problems and Resolutions

- The extension resolved grouped documents using `managedFile.entityId`, which is the first member in a shared file. With multiple functions, this selected the wrong owner or produced an “Unknown source document” error. The editor now supplies the ID from the marker nearest the requested line.
- The body-to-listing sync path also used the file-level first member, so instruction mappings belonged to the wrong function. It now requests and filters the source map for the selected marker owner.
- A mixed type/method header was initially treated as only a type document. When its type map did not cover a method parameter, the backend returned early and never checked the explicitly selected method map. The resolver now falls through only when an explicit selected function is present; the ordinary type-only path retains its prior early return.
- An initial direct backend build outside a Visual Studio developer environment failed after about 22.7 seconds because `cl.exe` could not locate standard headers. Running the focused build and test from `VsDevCmd.bat` fixed the toolchain setup.
- The regular backend build destination was locked by the user's running migration backend. It was left untouched. A task-isolated build directory and temporary root were used for backend validation and the new migration launch.
- The first integration-test wrapper ignored the attempted `GTEST_FILTER` due to its test sharding and ran a 60-test shard; the new regression failed because its assertion expected a parameter-name `editTarget` that the current source-map contract does not provide. The assertion was corrected to check the parameter entity and its identity; the focused executable test then passed. The unrelated remainder of the shard was stopped.
- A direct build from the root output directory also failed immediately because the requested test target is not configured there. The configured `build/backend-tests` tree was used instead.
- CMake emitted non-fatal module-scanner disagreement diagnostics during the isolated release build; Ninja completed and linked the backend successfully.
- One initial Prettier check reported formatting in `generatedSource.ts`; the file was formatted and the final check passed.

## Validation

- `pnpm exec tsx tests/sourceMapping.test.ts` — final focused marker/source-mapping unit-test run passed in 9.46 seconds. It was rerun during iteration; the exact count of earlier runs was not retained.
- `pnpm run typecheck` — final run passed in 7.07 seconds.
- `pnpm exec eslint src/generatedSource.ts src/sourceMapping.ts tests/sourceMapping.test.ts test/extensionHost.test.ts` — final run passed on the changed frontend files in about 30 seconds.
- `pnpm exec prettier --check src/generatedSource.ts src/sourceMapping.ts tests/sourceMapping.test.ts test/extensionHost.test.ts` — passed on the final run after formatting; one earlier run reported the formatting issue described above.
- `pnpm exec tsc -p test/tsconfig.json` — passed for the extension-host test project.
- `pnpm exec vscode-test --config .vscode-test.mjs --grep "maps the selected member in a multi-function source file" --timeout 30000` — passed, 1/1 focused extension-host regression (about 6 seconds for the command; the test itself took about 1 second). Harmless VS Code/TLS and external-extension warnings appeared in the harness output.
- From a VS Developer Command Prompt, `build/backend-tests/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles` — final focused invocation passed, 1/1. The test took about 5.08 seconds; command elapsed about 8.63 seconds. It validates grouped header resolution and generated source compilation.
- `git diff --check` in both the backend and frontend worktrees — passed with no whitespace errors.
- `pnpm run dev:extension:real:migration` — one invocation succeeded using task-scoped `RECODE_BUILD_DIR`, `RECODE_SOURCE_ROOT`, `BINARY_RECODE_BACKEND_PATH`, `TEMP`, and `TMP` overrides so it could build and launch without replacing the user's live backend. Frontend packaging and the isolated backend build completed; the command reported that it started the VS Code Extension Development Host in migration mode. RPC discovery then listed the isolated backend as live, separately from the user's existing backend. The isolated release build completed 707 Ninja steps in roughly two minutes; the frontend/package/host startup added roughly another minute.

## Performance and Process Reflection

- Wall-clock time from report creation at 21:27:27 UTC to final review at about 22:17 UTC was approximately 50 minutes. This includes diagnosis, changes across two repositories, repeated focused validation, backend toolchain setup, and the integrated launch.
- Focused frontend checks gave fast feedback: the final source-mapping unit run was 9.46 seconds, typecheck 7.07 seconds, and the extension-host regression about 6 seconds. ESLint took about 30 seconds. A broader frontend suite was not run because the focused editor-host scenario directly covers the changed path.
- Backend iteration lost time to three environment/workflow issues: the wrong build tree target (immediate failure), the absent Visual Studio compiler environment (22.7-second failed attempt), and the locked shared executable. The test wrapper's sharding also ignored the initial filter and started an unrelated 60-case shard; after fixing the assertion, the test binary was run directly with the precise GTest filter.
- The integrated migration launch rebuilt the isolated production backend from 707 Ninja steps rather than replacing the user's live executable. This took roughly two minutes and was necessary to satisfy the frontend completion workflow; no other full-project checks were repeated.
- No parallel agents or worktree conflicts were involved. A faster similar run would keep an isolated `BUILD_TESTING=ON` validation build for focused tests and a distinct production build cache for the migration host, avoiding a full reconfigure between those modes.

## Final Outcome

The multi-function file ownership bug is fixed for symbol resolution and source-to-listing highlighting: editor operations now use the active marker's function ID rather than the shared file's first member. The backend also resolves method declarations and parameter types in grouped type headers after a type-map miss. Focused frontend and backend regression tests pass, the generated grouped source compile check passes, and the real migration profile launched with the corrected backend in an isolated session.

This continuation did not change namespace emission, grouped CodeLens generation, moved type-file materialization, or Code/Data Listing's generated-source-path response; those belong to the earlier grouped-output/navigation fixes and are not covered by this diff. No unresolved failure remains in the F2/parameter/type/listing-mapping paths addressed here.
