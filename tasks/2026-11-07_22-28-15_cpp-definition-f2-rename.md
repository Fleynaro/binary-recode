# Task Execution Report: Repair F2 and Mapping in Grouped C++ Source

## Task Statement

Fix the grouped-source regressions reported after `Group Methods` moves `engine::Ped` methods into `classes/Ped/Ped.h` and `classes/Ped/Ped.cpp`. The attached screenshots show a type forward declaration and definition, grouped method declarations, and multiple definitions in one implementation file. The user reports that F2 works on a function declaration in `.h` but fails on the corresponding `.cpp` definition, including when `source/resolveSymbol` returns the function and a range spanning its qualified spelling. F2 also fails on the emitted `namespace Ped_1` token because it has no source-map result.

The surrounding grouped-source symptoms include repeated adjacent namespace wrappers, missing or stale generated type/source mappings, missing CodeLens for some grouped declarations and definitions, Code/Data Listing navigation that queues a function without opening its generated source path, and source-body selections that do not highlight the matching instructions. The expected outcome is that moving entities between generated files preserves their identities and editor actions: the structure and fields remain editable, grouped declarations share namespace blocks, each function retains its CodeLens and source/listing mapping, and F2 can rename the function leaf or namespace token from either generated file.

## Execution Timeline

- 2026-11-07 22:28:15 UTC — Created the report and began investigating function-definition F2 and grouped namespace F2.
- 2026-11-07 — Traced function rename gating to a mismatch between the backend's qualified prototype range (`engine::Ped_1::damage`) and the frontend's expectation that the whole range equal the leaf name (`damage`). Traced namespace resolution to wrappers that sit outside each function marker and therefore lacked a selected function identity.
- 2026-11-07 — Reproduced grouped namespace rename through live RPC. The mutation persisted and reported the grouped header as changed, but the physical header kept the old emitted namespace spelling. Traced this to mixed-header materialization using imported namespace snapshots without applying the current sparse namespace-path overrides.
- 2026-11-08 — Added the namespace remapping step before mixed-header publication, then built the backend and ran focused RPC and source-materialization regressions.
- 2026-11-08 — Ran focused frontend checks and launched `pnpm run dev:extension:real:migration` successfully. The live migration RPC check grouped six `Ped` methods, mapped and renamed the namespace, resolved a field and method name, and returned instruction mappings for the grouped `.cpp` body.
- 2026-11-08 00:26 UTC — Ran the frontend host regressions for function CodeLens on declarations and definitions and for qualified member CodeLens anchoring; both passed. Rechecked the isolated build directory and its junction before attempting cleanup.
- 2026-11-08 00:27 UTC — Completed the final RPC discovery and diff checks. Elapsed span from report creation was about 1 hour 59 minutes.

## Implementation Details

- In [sourceMapping.ts](../../re-vscode/extension/src/sourceMapping.ts), added `isFunctionNameTokenAtPosition`. It enables F2 only when the caret is on the trailing function identifier inside a qualified one-line prototype range; namespace/class qualifiers and the rest of the signature remain ineligible.
- In [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts), derives the owning grouped function for namespace lines by scanning forward from the selected namespace declaration to the first function marker, with a 4,096-line cap. The selected identity is checked against the file's indexed declaration members before use.
- In [extension.ts](../../re-vscode/extension/src/extension.ts), reuses the qualified-leaf check for F2 context and sends the selected function ID with grouped namespace rename requests.
- In [source_map_builder.cppm](../services/source_materialization/src/source_map_builder.cppm) and [source_materialization.cppm](../core/contracts/source_materialization.cppm), added bounded namespace declaration mapping for the emitted namespace tokens in grouped function headers. This maps sanitized/collision-suffixed names such as `Ped_1` back to their canonical namespace path.
- In [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) and [resolution.cppm](../runtime/rpc/service/source/resolution.cppm), added grouped-header namespace resolution and ownership validation. `source/renameNamespace` accepts an optional `functionId` for a selected declaration in a mixed header and validates it against the indexed layout before mutation.
- Also in [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), added `apply_current_namespace_paths` before mixed-header and global-header materialization. It applies the cached sparse namespace overrides to the bounded type, function, and global inputs so a successful namespace rename is reflected in the generated file and its next source map.
- Documented the grouped namespace request and bounded work in [API.md](../runtime/rpc/API.md).
- Added backend regressions in [backend_service_analysis_tests.cppm](../runtime/rpc/tests/integration/backend_service_analysis_tests.cppm), [backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm), and [source_map_builder_tests.cppm](../services/source_materialization/tests/source_map_builder_tests.cppm). Added frontend unit and host coverage in [sourceMapping.test.ts](../../re-vscode/extension/tests/sourceMapping.test.ts) and [extensionHost.test.ts](../../re-vscode/extension/test/extensionHost.test.ts).

## Problems and Resolutions

- **Qualified C++ definition range disabled F2.** The backend mapped the complete qualified name while the frontend accepted only ranges whose length exactly matched the leaf name. The frontend now validates the caret against the exact trailing identifier and source text.
- **Grouped namespace token had no mapping or rename owner.** Namespace wrappers are outside function markers. The frontend now finds one bounded member identity, and the backend checks that the selected member owns the grouped header before resolving or renaming its namespace token.
- **Namespace mutation persisted but did not render in the mixed header.** The mixed-header publisher did not apply the sparse current namespace mapping to its snapshots. It now remaps those bounded inputs before materializing the header. A regression test verifies the new spelling in the file and subsequent map/resolve calls.
- **First isolated backend link failed with LNK1168.** The temporary backend used for RPC testing still held its executable open. Verified the executable path, stopped only that task-owned process, and reran the build successfully. The user profile process was not stopped.
- **An early source-materialization test command was not a valid check.** The pre-existing executable had no matching new test (0 tests ran), and the main build tree did not define the standalone test target. Built `source_materialization_tests` in the tests-enabled isolated build tree and reran the exact filter; one test passed.
- **A host test initially selected no namespace test.** The test TypeScript had only been checked with `--noEmit`, leaving stale compiled test output. Compiled `test/tsconfig.json` and reran the namespace host test; one test passed.
- **Manual RPC arguments were initially stripped by shell quoting, and one path probe used a non-canonical drive-letter spelling.** Switched to the RPC agent's base64 parameter mode and used the exact lower-case path returned by `source/tree`; the grouped `.cpp` resolve then succeeded. These were validation invocation issues, not code changes.
- **Task-build cleanup was blocked.** The isolated validation tree contains about 6.1 GB of build output and one junction into the repository's SLEIGH specifications. Verified that no process uses the tree and that the junction target is the expected repository directory, then attempted to remove the junction and task directory. The command runner rejected the recursive cleanup as blocked by policy, so the temporary build remains. The migration workspace remains live for interactive checking.
- **Generated `Ped.cpp` syntax-check did not compile.** The generated dependency headers contain missing Windows CRT/SDK types (including `_iobuf` and `_M128A`), while the fixture also has a recovered `kind()` return type incompatible with its string literal and an `update()` reference to absent `field_0x8`. These diagnostics are outside the F2/source-map change and remain a source-validity limitation; they are recorded rather than presented as validated output.

## Validation

- Backend tests were built in a separate tests-enabled CMake tree to avoid locking the running development backend:
  - `cmake --build . --target recode_runtime_rpc_tests --parallel 4` — passed after releasing the task-owned backend executable. CMake printed module-location disagreement diagnostics during dyndep generation but completed and linked the test executable with exit code 0.
  - `runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.PdbUniversalResolvesFixtureFunctionAndGlobalNames` — passed, 1 test; 19.9 seconds total. This test groups a namespaced PDB method, renames its grouped namespace, verifies the emitted header text, and resolves the renamed token.
  - `runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles:BackendServiceIntegrationTest.NamespaceRenamePersistsAcrossNestedAndAncestorSourceRefreshes` — passed, 2 tests; 6.8 seconds total.
  - `cmake --build . --target source_materialization_tests --parallel 4` — passed in 24.6 seconds.
  - `services\source_materialization\source_materialization_tests.exe --gtest_filter=SourceMaterializationSourceMap.MapsGroupedFunctionNamespaceWrappersToCanonicalPrefixes` — passed, 1 test.
- Frontend checks in `re-vscode/extension`:
  - `pnpm exec tsx tests/sourceMapping.test.ts` — passed.
  - `pnpm run typecheck` — passed.
  - `pnpm exec tsc -p test/tsconfig.json --noEmit` and `pnpm exec tsc -p test/tsconfig.json` — passed.
  - `pnpm exec vscode-test --config .vscode-test.mjs --grep "maps the selected member in a multi-function source file" --timeout 30000` — passed, 1 selected host test (run twice, including after recompiling the test output).
  - `pnpm exec vscode-test --config .vscode-test.mjs --grep "maps a namespace declaration in a grouped function header" --timeout 30000` — passed, 1 selected host test after compiling the test output.
  - `pnpm exec vscode-test --config .vscode-test.mjs --grep "keeps generated include navigation file-scoped and independent of the language ID" --timeout 30000` — passed, 1 host test; checks function CodeLens on both source definition and header declaration.
  - `pnpm exec vscode-test --config .vscode-test.mjs --grep "anchors qualified member CodeLens actions to the generated definition marker" --timeout 30000` — passed, 1 host test.
  - `pnpm exec eslint src/extension.ts src/sourceMapping.ts src/generatedSource.ts tests/sourceMapping.test.ts test/extensionHost.test.ts` — passed.
- Live RPC validation against the newly launched migration profile:
  - `taskQueue/startDecompileAll` completed all 356 fixture functions with no failures.
  - `source/collectStructureMethods` grouped six `Ped` functions, skipped none, and generated the structure definition plus grouped `.h` and `.cpp` files. The resulting `Ped.h` has the `Ped` definition and field, and one `namespace Ped_1` block around the adjacent method declarations.
  - `source/resolveSymbol` mapped `health` as both a field name and field type, mapped `Ped_1` to canonical `engine::Ped`, and mapped `damage` in the multi-function `.cpp` definition. `source/map` returned instruction mappings for the `damage` body.
  - Renaming the grouped namespace to a temporary probe spelling immediately changed the generated header and subsequent map result; it was then restored. A function rename probe likewise updated the grouped `.h`/`.cpp` output and was restored.
- `pnpm run dev:extension:real:migration` — completed successfully, including frontend packaging and backend build, and left the migration development session running.
- `git diff --check` passed in both repositories. Git emitted only line-ending normalization warnings for two modified C++ module files.
- `cl.exe /nologo /std:c++latest /Zs /EHsc /I <migration-project>/recode <migration-project>/recode/classes/Ped/Ped.cpp` — failed in 1.3 seconds with the unrelated generated dependency/type diagnostics described above. No full project suite was run; focused tests were used for the changed mapping and rename paths.

## Performance and Process Reflection

- Elapsed wall-clock span was approximately 1 hour 59 minutes from report creation through the 2026-11-08 00:27 UTC final check. Investigation and manual reproductions took roughly 45 minutes; focused edits and review roughly 25 minutes; build/test/profile execution and waits accounted for about 12 minutes of directly observed command time. These work-category estimates are approximate; the remaining elapsed time includes user-turn gaps and tool-session transitions.
- The successful focused RPC test build took about 85 seconds after a 38-second failed link attempt. The integration-profile backend rebuild took about 3 minutes 15 seconds because C++ module interface changes triggered a 204-step rebuild. The source-materialization test target build took 24.6 seconds. The PDB namespace regression took 19.9 seconds; the paired grouping/rename tests took 6.8 seconds; the namespace mapper test took under 2 seconds including process startup.
- Frontend type checks took 6–8 seconds each, the source-map unit check 4.6 seconds, host test execution 4–18 seconds depending on startup, and focused ESLint about 35 seconds. The generated-source syntax check failed after 1.3 seconds.
- One executable-lock retry and one stale-test-output retry were needed. One wrong build-tree target, one zero-test run, and shell/path invocation retries were identified and recorded. A cleanup attempt for the 6.1 GB temporary build was rejected by the command policy after path and junction checks; 14.82 GiB remained free on C: at the final disk check. There were no agent, worktree, rebase, or source-file conflicts.
- The faster path for a similar task is to compile host tests before invoking `vscode-test`, run backend tests in a tests-enabled isolated build tree after checking that no task-owned backend is locking it, and use the live migration profile only after focused integration tests pass. The broad profile build is expensive because of the module graph, so it was run once after the implementation stabilized rather than after each edit.

## Final Outcome

F2 is enabled on a function's leaf name in a qualified grouped `.cpp` definition. Grouped namespace declarations resolve and can be renamed from `.h`, and namespace changes now appear in the materialized header. The grouped header retains the structure and field mappings, while `.cpp` body lines continue to return their instruction mappings. Backend RPC regressions, source-map tests, and frontend host tests pass, and the real migration development profile is running for further interactive checking.

The full test suite was intentionally not run. The fixture's generated C++ still has separate compiler diagnostics in imported Windows type headers and recovered function types/field references; those are not fixed by this F2/mapping task and remain visible as a follow-up source-validity issue.
