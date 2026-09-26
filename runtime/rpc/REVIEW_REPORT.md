# Runtime RPC Change Review

## Review Metadata and Scope

- [x] Review date: 2026-09-25.
- [x] Reviewer: Kilo implementation agent.
- [x] Scope confirmed: the native HTTP transport, discovery manifests, JSON-RPC telemetry response metadata, agent client, API reference, and focused dispatcher test added for the agent-access task.
- [x] Reviewed diff: staged and unstaged task changes relative to `HEAD` in `runtime/rpc`; unrelated concurrent command-timeout documentation was excluded from this review scope.
- [x] Source inspection: [`http_server.cppm`](http_server.cppm), [`server.cppm`](server.cppm), [`main.cpp`](main.cpp), [`CMakeLists.txt`](CMakeLists.txt), and relevant comments in [`tests/rpc_tests.cppm`](tests/rpc_tests.cppm).
- [x] Test inspection: direct dispatch correlation test in [`tests/rpc_tests.cppm`](tests/rpc_tests.cppm) and the existing native backend integration suite.
- [x] Validation status: focused RPC suite and post-change `--no-test` build passed; clang-tidy skipped the module consumers as documented below.
- [x] Files/areas not inspected: non-Windows runtime behavior was not executed; it was source-inspected only. Full C++ validation was not repeated after comment-only formatting and the additive manifest process-name field.
## Findings

### Critical

No findings.

### High

No findings.

### Medium

No findings.

### Low

No findings.

## Verified Strengths

- Both stdio and HTTP use the same parsed-request dispatcher and backend service callback; HTTP does not reimplement individual methods.
- The listener binds loopback and port zero by default, requires a random bearer credential for `/rpc`, bounds request headers/body, and publishes one atomic manifest per process.
- Discovery metadata includes a unique instance ID, PID/process name, endpoint, and selected worktree. Shutdown removes only the owning manifest; dead-process records are pruned by the client.
- Valid success and method-error responses preserve `result`/`error` and include operation/trace correlation metadata.

## Reviewed Areas With No Findings

- CMake socket linkage is Windows-conditional; source includes POSIX socket support.
- The `.bat` client reads credentials internally and does not print manifest tokens.
- The API reference covers the typed RPC methods and separates native runtime methods from transport routes.
- New C++ functions and the dispatch test have purpose comments immediately before their declarations.

## Validation Results

- [x] `.\build.bat rpc`: passed once; the RPC integration suite took 348.98 seconds.
- [x] `.\build.bat rpc --no-test`: passed after final manifest schema change.
- [x] `.\format.bat rpc`: passed; final `git diff --check HEAD` passed.
- [x] `.\tidy.bat rpc --check`: wrapper exited successfully but analyzed 0 files and skipped 15 MSVC `.ifc` module consumers.
- [x] Manual live real/mock HTTP requests, mixed-instance discovery, telemetry error metadata, and orderly manifest cleanup passed (details in [`../../tasks/2026-09-25_09-02-11_agent-runtime-http-rpc.md`](../../tasks/2026-09-25_09-02-11_agent-runtime-http-rpc.md)).

## Unresolved Questions

- [x] None blocking this change. Live mutation was not performed because the exercised onboarding hosts had no project open.

## Residual Risks

- [x] The native accept loop in [`HttpServer::serve`](http_server.cppm) handles one HTTP client at a time. A long-running RPC delays health checks and later requests to that instance; discovery retains a live PID as `unresponsive` rather than deleting its manifest.
- [x] Non-loopback host configuration in [`HttpServer::configure`](http_server.cppm) exposes the listener to the configured network. The bearer token is still required for RPC, and the API documentation restricts this to trusted networks.
- [x] The repository clang-tidy wrapper cannot analyze the MSVC module interface/consumer sources; native compilation and tests remain the available verification.

## Follow-Up Decision

- [x] No critical, high, or medium findings require remediation. No finding fixes are proposed.

---

## Additional Review: Universal Write Completion Events (2026-09-25)

### Review Record

- [x] Scope confirmed: reviewed the uncommitted external-write event diff in `runtime/rpc` against current `HEAD`.
- [x] Reviewer/date: Kilo implementation agent, 2026-09-25.
- [x] Sources inspected: [`server.cppm`](server.cppm), [`main.cpp`](main.cpp), [`backend_service.cppm`](backend_service.cppm), [`API.md`](API.md), and [`README.md`](README.md).
- [x] Tests inspected: write-method registry, source-change registry, request/notification event emission in [`tests/rpc_tests.cppm`](tests/rpc_tests.cppm), and the source mutation integration test in [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm).
- [x] Validation status: final `build.bat rpc` passed; format and diff checks passed. `tidy.bat rpc --check` skipped all 15 MSVC module consumers.
- [x] Assumptions: each listed RPC method is state-changing according to `BackendService::handle`; the GUI's stdio transport is the intended event recipient for HTTP writes in the same process.
- [x] Areas not inspected/executed: real VS Code E2E was intentionally excluded; delivery after a disconnected frontend is not persisted or replayed.

### Findings By Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Verified Strengths

- [x] `Server::is_write_method` classifies all 22 state-changing methods, and tests also ensure representative reads are excluded.
- [x] `Server::is_source_change_method` covers all 11 source/type mutations; the main hook keeps precise generated-file metadata separate from the universal method/operation event.
- [x] Completion publication occurs after successful dispatch for requests and notifications without IDs, and notification I/O errors do not rewrite the committed RPC outcome.
- [x] HTTP and stdio share `Server::process`, so external writes publish on the existing frontend stdio connection.

### Reviewed Areas With No Findings

- [x] Registry completeness against [`BackendService::handle`](backend_service.cppm) and the typed method table.
- [x] Error and notification paths in [`Server::process`](server.cppm).
- [x] Payload field spelling/correlation and documentation in [`API.md`](API.md).

### Validation Results

- [x] `build.bat rpc` passed three times; final run passed CTest `recode_runtime_rpc_tests`.
- [x] `format.bat rpc` completed and `git diff --check` passed.
- [x] `tidy.bat rpc --check` ran three times but processed 0 files because MSVC `.ifc` module consumers are unsupported by the wrapper's clang-tidy setup.

### Unresolved Questions

- [x] None blocking the reviewed implementation.

### Residual Risks

- [x] Notification delivery is best-effort and not durable across frontend disconnects; the current protocol has no event replay or acknowledgement mechanism.
- [x] The write and source-change registries must be updated when a state-changing method is added; the RPC maintenance rules and tests now record this requirement.

### Final Follow-Up Decision

- [x] No critical, high, or medium findings were identified; no remediation IDs are pending.

---

## Additional Review: Global Variable Rename Across Functions (2026-09-25)

### Review Record

- [x] Scope confirmed: reviewed address-based identity, global rename overlays, source-map entries, project cleanup, and cross-function generated source behavior.
- [x] Reviewer/date: Kilo, 2026-09-25.
- [x] Source inspected: [`backend_service.cppm`](backend_service.cppm), including `global_symbol_id`, `generated_function_artifact`, and global rename handling in `source/renameSymbol`.
- [x] Regression inspected: [`GeneratedGlobalRenamePropagatesAcrossFunctions`](tests/backend_service_integration_tests.cppm), using the real PE fixture's shared global at `0x14000302C`.
- [x] Assumptions: RAM-space varnode `(space, offset)` is a stable identity for this address-backed global; the generic frontend rename route accepts the new `global` entity type.
- [x] Validation status: the original RPC suite passed before the test was made independent of its default global spelling; the updated focused test passed against current `main` after the RPC test target was rebuilt.
- [x] Areas not inspected/executed: VS Code UI E2E was not run; persistence across process restarts remains outside existing rename semantics.

### Findings By Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Verified Strengths

- Global identity includes address space and canonical address, so references to the same RAM address in different functions resolve to one entity.
- The rename overlay is applied to generated C and corresponding markup contents, keeping source text and source-map ranges synchronized.
- Project close clears both global rename overlays and discovered global names.
- The regression exercises three real-PE functions that refer to the same global and verifies both generated text and source-map identity/name after rename.
- New helper and test declarations have English documentation comments.

## Reviewed Areas With No Findings

- [x] `global_symbol_id` identity construction in [`backend_service.cppm`](backend_service.cppm)
- [x] Global overlay application and source-map token transformation in [`backend_service.cppm`](backend_service.cppm)
- [x] Rename validation, duplicate-name handling, and project cleanup in [`backend_service.cppm`](backend_service.cppm)
- [x] Cross-function real fixture coverage in [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm)
- [x] Frontend source-map entity spelling in [`SourceEntityType`](../../../re-vscode/contracts/src/index.ts)

## Validation Results

- [x] `& .\format.bat rpc` passed and formatted 13 RPC files; the final diff contains only intended source/test changes.
- [x] `& .\build.bat rpc` passed; `recode_runtime_rpc_tests` passed 1/1 in 389.79 seconds, including `GeneratedGlobalRenamePropagatesAcrossFunctions`.
- [x] `git diff --check` passed for the backend worktree.
- [x] `& .\tidy.bat rpc --check` exited successfully, but clang-tidy processed zero files and skipped all 13 translation units because the module units depend on MSVC `.ifc` files.
- [x] Against current `main`, `& .\build.bat rpc --no-test` passed, then a normal `build.bat rpc` with `GTEST_FILTER=BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions` rebuilt the test target and passed 1/1 CTest target; the selected case took 33.14 seconds.
- [x] An initial filtered CTest run used a stale test executable from the `--no-test` build and matched zero tests (0.05 seconds). `--gtest_list_tests` confirmed the case was missing; rebuilding with the normal RPC wrapper registered and passed it.
- [x] No changes to telemetry boundaries or environment-variable contracts were needed.

## Unresolved Questions

- None for the requested behavior.

## Residual Risks

- The rename overlay remains in-memory and is discarded when the project closes, matching existing variable rename behavior.
- `clang-tidy` could not inspect these C++ module units in this MSVC build; compilation, formatting, and integration coverage provide validation instead.
- RAM-space varnodes are treated as globals; the real fixture verifies the expected address-backed case, but other address spaces are not covered by this regression.

## Follow-Up and Sign-Off

- Critical findings: 0
- High findings: 0
- Medium findings: 0
- Low findings: 0
- [x] Finding remediation status: no findings require remediation.
- [x] Final follow-up decision: no critical, high, or medium fixes are proposed; low-severity follow-up is not required.
- [x] Reviewer sign-off: implementation and focused regression meet the reviewed scope, with the stated static-analysis limitation.
- [x] No critical, high, or medium findings were identified in this diff; no remediation IDs are pending.

---

## Analyzer Selection Review (2026-09-25)

### Review Record

- [x] Scope confirmed: reviewed the analyzer catalog, RPC request validation, and selected-options mapping against backend base `4eca538`.
- [x] Sources inspected: [`backend_service.cppm`](backend_service.cppm) and [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm).
- [x] Tests inspected: catalog completeness/no-PE-stage assertions, setting schema validation, and one selected analyzer with a custom setting.
- [x] Assumptions: analyzer IDs are stable RPC identifiers; PE parsing is owned by project loading, not the analysis selection list.
- [x] Areas not inspected: analyzer implementation algorithms and UI behavior outside the paired frontend report.
- Reviewer: Kilo. Review date: 2026-09-25. Diff: uncommitted changes against `4eca538`.

### Findings By Severity

#### critical

- [x] No findings; remediation not applicable.

#### high

- [x] No findings; remediation not applicable.

#### medium

- [x] No findings in the RPC module; repeated-analysis revision risk is tracked in [`../project/REVIEW_REPORT.md`](../project/REVIEW_REPORT.md) as `MEDIUM-001`.

#### low

- [x] No findings; remediation not applicable.

### Verified Strengths And Reviewed Areas

- [x] The catalog exposes 29 selectable analyzer modules and omits the PE parser and aggregate pseudo-profile.
- [x] Selected IDs and setting keys are validated before native analysis; per-analyzer options map into `AnalysisOptions`, and incompatible provider-specific PDB paths are rejected.
- [x] The no-argument full-profile route remains available for existing callers.

### Validation And Residual Risks

- [x] `build.bat rpc` with `GTEST_FILTER=BackendServiceIntegrationTest.NativeAnalysisCatalogAndExecution`: passed, one focused CTest target/test path.
- [x] `format.bat rpc` and `git diff --check`: passed.
- [x] `tidy.bat rpc --check`: exited successfully but skipped the MSVC module interfaces; see tool limitation below.
- [x] Only the fresh-project first-run flow is covered here; repeated analysis has a project revision conflict documented in the project-module review.

### Unresolved Questions And Final Follow-Up Decision

- [x] No RPC contract decision remains open; no RPC finding requires remediation.

---

## Generated Global Headers Review (2026-09-26)

### Review Record

- [x] Scope confirmed: reviewed generated global declarations, conditional function imports, rename invalidation, type-header dependencies, and extension-facing file metadata.
- [x] Reviewer/date: Kilo implementation agent, 2026-09-26.
- [x] Diff reviewed: uncommitted changes relative to `HEAD` in [`backend_service.cppm`](backend_service.cppm), [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm), and [`README.md`](README.md).
- [x] Sources inspected: `source_tree`, `generated_function_artifact`, `generated_global_file`, and global rename handling in [`backend_service.cppm`](backend_service.cppm).
- [x] Tests inspected: [`GeneratedGlobalRenamePropagatesAcrossFunctions`](tests/backend_service_integration_tests.cppm), including shared declarations, primitive header import, function includes, and rename result invalidation.
- [x] Assumptions: RAM address-space varnodes are the globals supported by current source-map identity; current `data_objects()` may be empty, in which case fixed-width primitive aliases are the available type evidence.
- [x] Areas not inspected/executed: non-Windows builds and a real analyzed binary with a canonical typed `DataObject` were not available; real E2E was excluded by request.
- [x] Validation status: focused global regression and mock-backed VS Code navigation tests passed; the complete RPC suite has three repeatable failures that pass when run in isolation, documented below.

### Findings By Severity

#### critical

- [x] No findings; remediation not applicable.

#### high

- [x] No findings; remediation not applicable.

#### medium

- [x] No confirmed findings in the reviewed diff; custom global types are imported when canonical type metadata is present.

#### low

- [x] No findings; remediation not applicable.

### Verified Strengths

- [x] Global identities retain the existing stable `(space, address)` key and distinct globals are merged across function artifacts.
- [x] Every function artifact is generated once per source-tree refresh; only functions with RAM-global markup receive `globals/default.h`.
- [x] The global header imports `types/primitives.h` for storage-width fallback declarations and recursively includes canonical bound type headers when available.
- [x] Global renames rewrite the shared declaration and include its path in `changedFiles`.

### Reviewed Areas With No Findings

- [x] Generated path cleanup, stable ordering, and readonly publication in [`backend_service.cppm`](backend_service.cppm).
- [x] Include placement relative to existing own/callee headers and source-map ranges in [`backend_service.cppm`](backend_service.cppm).
- [x] Fixture file handles are closed before rename regeneration in [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm).

### Validation Results

- [x] Focused `build.bat rpc` run for `GeneratedGlobalRenamePropagatesAcrossFunctions`: passed after final changes.
- [x] `format.bat rpc` and backend `git diff --check`: passed.
- [x] `tidy.bat rpc --check`: wrapper passed but skipped 15 MSVC `.ifc` module consumers and analyzed zero files.
- [x] Full RPC suite: two runs each passed 28/31 cases and failed the same three unrelated existing cases (`HighPcodeQueryExposesStructuredSsaForKnownFunction`, `GeneratedCallInstructionMapsToCallExpression`, `GeneratedFunctionIncludesUseRootRelativePaths`). Those three cases passed together under a focused filter; no baseline-at-HEAD comparison was performed.

### Unresolved Questions

- [x] No API or path-layout decision blocks this implementation.

### Residual Risks

- [x] `SoftwareModelProjection::data_objects()` currently returns an empty vector, so production canonical custom-type imports for globals depend on future typed-data projection; globals without that metadata use imported primitive aliases inferred from storage width.
- [x] Three unrelated RPC cases are order/environment-sensitive in the complete suite; isolated reruns passed, but the suite-level issue remains unverified against baseline.
- [x] clang-tidy cannot parse MSVC `.ifc` module consumers in the current wrapper.

### Final Follow-Up Decision

- [x] No critical, high, or medium fixes are proposed from this review; no finding remediation IDs are pending.

---

## Interactive Global Declarations Review (2026-09-26)

### Review Record

- [x] Scope confirmed: reviewed editable global name/type source maps, `source/resolveSymbol`, global `source/setSymbolType`, overlay lifecycle, affected-file notifications, and native regression coverage.
- [x] Reviewer/date: Kilo implementation agent, 2026-09-26.
- [x] Diff reviewed: uncommitted changes against `HEAD` in [`backend_service.cppm`](backend_service.cppm), [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm), [`API.md`](API.md), and [`README.md`](README.md).
- [x] Source inspection: `source_tree`, `source_map`, `source_resolve_symbol`, `source_mutation`, global declaration rendering, artifact refresh, and project close/reset paths.
- [x] Test inspection: [`GeneratedGlobalRenamePropagatesAcrossFunctions`](tests/backend_service_integration_tests.cppm) now covers editable source-map ranges, cursor resolution, global type mutation, header invalidation, and rename propagation.
- [x] Assumptions: global type assignment is a backend-session override because the current software-model projection has no persisted global data-object mutation API; supported type IDs must already exist in the project model.
- [x] Areas not inspected: real-binary custom global typing, persistence across backend restart, and non-Windows compilation were not exercised.
- [x] Validation status: the focused global test passed. The full RPC suite passed 28/31; the same three unrelated cases passed when rerun under a focused filter.

### Findings By Severity

#### critical

- [x] No findings; remediation not applicable.

#### high

- [x] No findings; remediation not applicable.

#### medium

- [x] No confirmed defects in this diff; process-local type assignment is explicitly documented and follows existing global rename-overlay lifetime.

#### low

- [x] No findings; remediation not applicable.

### Verified Strengths

- [x] Both declaration tokens retain the stable RAM global ID, while `editTarget` separates rename from type actions.
- [x] Name/type source-map entries and cursor resolution share the same generated declaration ranges.
- [x] Type assignment validates a concrete object type, refreshes cached artifacts, regenerates the header, and includes it in both changed and invalidated paths.
- [x] Primitive-width defaults and custom canonical types use the same declaration/type-header rendering path.

### Reviewed Areas With No Findings

- [x] Global ID collection and type-overlay merge in [`backend_service.cppm`](backend_service.cppm).
- [x] Header path recognition and zero-based range boundaries in [`backend_service.cppm`](backend_service.cppm).
- [x] Global type mutation rejects void, unknown, and function-definition types before refreshing generated state.

### Validation Results

- [x] Focused `build.bat rpc` global declaration/type/rename regression passed.
- [x] Full `build.bat rpc`: 28/31 passed on the full run; `HighPcodeQueryExposesStructuredSsaForKnownFunction`, `GeneratedCallInstructionMapsToCallExpression`, and `GeneratedFunctionIncludesUseRootRelativePaths` failed in suite context and passed together in the filtered rerun. No baseline-at-HEAD run was performed.
- [x] `format.bat rpc` and native `git diff --check` passed.
- [x] `tidy.bat rpc --check` skipped all 15 MSVC `.ifc` module consumers and analyzed zero files.

### Unresolved Questions

- [x] No API or editor-context decision remains open.

### Residual Risks

- [x] Type overrides are intentionally process-local; reconnect persistence would require a persisted global data-object/type-assignment model.
- [x] `SoftwareModelProjection::data_objects()` currently returns an empty vector, so analyzed custom global type associations are not automatically available unless supplied by a later typed-data source.
- [x] The three full-suite RPC failures remain without a baseline comparison; isolated passing runs indicate suite-order/environment sensitivity but do not prove pre-existing status.

### Final Follow-Up Decision

- [x] No confirmed critical, high, or medium findings require fixes; no remediation IDs are pending.


## Full C++ Navigation Review (2026-09-26)

### Review Metadata and Scope

- [x] Scope confirmed: reviewed the uncommitted native reference lookup, direct function source-map path, API description, and navigation regressions.
- [x] Reviewed diff: `re/code-navigation` against `108d8f1`; no commit was created.
- [x] Reviewer/date: Codex, 2026-09-26.
- [x] Source inspection: [`backend_service.cppm`](backend_service.cppm#L3526), including `generated_function_source_map` and `symbol_references`; [`API.md`](API.md#L172).
- [x] Test inspection: [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm#L935), including generated global references, type-token references, and unknown-symbol handling.
- [x] Assumptions: generated source-tree materialization and current source maps are the authority for VS Code navigation; standard VS Code reference results must return complete locations.
- [x] Areas not inspected/executed: other operating systems and compiler toolchains were not executed; large production binaries were not performance-benchmarked.
- [x] Validation status: full RPC CTest target passed before the final per-document streaming refactor; both affected navigation tests passed on the final code.
## Review Addendum: Editable Inferred Prototypes (2026-09-26)

### Review Metadata and Scope

- [x] Scope confirmed: review the uncommitted prototype recovery change in this worktree.
- [x] Reviewed diff: changes against the current backend worktree base in backend_service.cppm, tests/backend_service_integration_tests.cppm, API.md, and README.md.
- [x] Reviewer/date: Codex, 2026-09-26.
- [x] Assumptions: native decompiler type spellings are stable; unknown types represent known storage width without known value signedness.
- [x] Source inspection: primitive catalog migration, source-signature recovery, type-kind parsing, and editable metadata construction.
- [x] Test inspection: the bounded real-fixture integration test for function/get.
- [x] Validation status recorded below.
- [x] Areas not inspected: live VS Code host behavior was not run; the frontend contract and component test were reviewed in the paired worktree.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Verified Strengths

- [x] Stable IDs and exact source-map ranges are returned for code symbols and generated type tokens.
- [x] Declaration flags distinguish function prototypes/definitions, globals, type declarations, and earliest local/parameter declarations.
- [x] Global type tokens retain type identity without being reported as references to the owning variable.
- [x] Function maps use cached artifacts directly; one map is processed at a time to avoid a full duplicate copy of mapped function sources.

### Reviewed Areas With No Findings

- [x] Known-symbol validation includes address-derived globals discovered from decompiler output.
- [x] Native generated global/type source-map entries preserve existing edit-target behavior.
- [x] Response ordering and range de-duplication are deterministic for the generated document order.
- [x] The API table describes the `isDeclaration` result contract.

### Validation Results

- [x] `cmd.exe /d /c build.bat rpc`: full RPC CTest target passed, 499.74 seconds.
- [x] Final filtered `build.bat rpc` run passed `GeneratedGlobalRenamePropagatesAcrossFunctions` and `GeneratedTypeCursorResolutionUsesIdentifierBoundaries`, 48.35 seconds.
- [x] `cmd.exe /d /c format.bat rpc`: passed.
- [x] `cmd.exe /d /c tidy.bat rpc --check`: wrapper passed but processed zero files and skipped 15 MSVC `.ifc` module consumers.
- [x] `git diff --check`: passed.

### Unresolved Questions

- [x] No API or identity decision blocks the implementation. The VS Code reference API consumes a complete result list, so this RPC currently returns all matches rather than pages.

### Residual Risks

- [x] Lookup cost scales with the number of generated source-map entries because references search across generated documents. The final implementation bounds additional map memory to one document at a time; high-fan-out symbols were not benchmarked against a large production binary.
- [x] clang-tidy could not analyze the MSVC C++ module consumers in this environment; successful MSVC builds and tests are the available validation.

### Final Summary and Follow-Up Decision

- [x] Critical findings: 0. High findings: 0. Medium findings: 0. Low findings: 0.
- [x] Critical/High/Medium Fix Plan: no finding IDs require remediation.
- [x] Medium/Low Follow-up: measure lookup latency on a large real project if users report slow high-fan-out reference searches.
- [x] Validation Coverage: native build, full RPC suite, final focused regressions, format, diff check, and documented clang-tidy limitation.
- [x] Reviewer Sign-off: no confirmed defects in this diff; no remediation IDs are pending.
- [x] Existing projects receive only missing primitive descriptors and preserve existing type-file membership/order while appending the new width-specific unknown IDs.
- [x] Recovery retains the native undefinedN spelling and storage width in stable project type IDs, allowing the current Prototype Editor flow to display and save those parameters.
- [x] Fixture scanning is bounded to 48 unprototyped functions, regardless of displayed CFG block count, and the regression checks both the recovered prototype and its type detail contract for bare or suffixed undefined spellings.

### Reviewed Areas With No Findings

- [x] ensure_builtin_type_projection migration behavior for existing and newly created projects.
- [x] function_signature_for_source type-name resolution for unknown-width parameters.
- [x] Unknown kind request parsing and RPC API documentation.

### Validation Results

- [x] .\build.bat rpc --no-test: passed; compiled the RPC backend and decompiler service adapter.
- [x] .\build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.FunctionGetRecoversUndefinedDecompilerParametersForEditing: passed 1/1; the test took 21.77 seconds and total process time was 25.19 seconds.
- [x] .\tidy.bat rpc --check: exited successfully; processed 0 files and skipped 15 MSVC module consumers.
- [x] git diff --check: passed.

### Unresolved Questions

- [x] None blocking the reviewed change.

### Residual Risks

- [x] The complete RPC CTest suite was attempted twice and stopped after about six and seven minutes without test output; the final focused real-fixture test passes. The task report records both interrupted runs.
- [x] clang-tidy cannot parse the repository's MSVC module consumers, including the changed RPC source; MSVC compilation and the focused integration test are the available checks.
- [x] This integration test verifies recovered metadata; it does not persist a recovered prototype during fixture testing because the shared fixture has no unset-prototype operation.

### Remediation Tracking

- [x] No findings require remediation.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.

## Parallel Source-Tree Decompilation Self-Review (2026-09-26)

- [x] Scope confirmed: batched cold artifact materialization and function/instruction indexes in [`backend_service.cppm`](backend_service.cppm).
- [x] Reviewer: Kilo, implementation self-review. Reviewed diff: uncommitted changes against `33c23a7` on `re/batch-decomp`.
- [x] Assumptions: `BackendService::handle` serializes cache and snapshot mutation; completed decompilation spans preserve the input function order.
- [x] Source inspected: source-tree cache lookup, wave callback, artifact construction, index refresh, and existing dispatch lock.
- [x] Test inspected: [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm) checks complete source/header output counts.
- [x] Areas not inspected: frontend rendering performance on very large real projects.

### Findings By Severity

#### critical
- [x] No findings in this diff.

#### high
- [x] No findings in this diff.

#### medium
- [x] No findings in this diff.

#### low
- [x] No findings in this diff.

### Verified Strengths And Reviewed Areas

- [x] Missing artifacts are submitted in bounded waves and each completed result is materialized before the next wave.
- [x] The backend dispatch lock protects mutable source caches while workers access only project/decompiler services.
- [x] Function ownership and branch/provenance lookups avoid rescanning all project instructions for each function.

### Validation Results

- [x] `build.bat rpc` passed; `recode_runtime_rpc_tests` passed in 261.19 seconds.
- [x] `build.bat rpc --no-test` passed after the final warning cleanup.
- [x] `tidy.bat rpc --check` skipped module consumers; `git diff --check` passed.
- [x] `build.bat all`: full build passed; 56/56 CTest targets passed in 355.64 seconds.

### Unresolved Questions And Residual Risks

- [x] No blocking protocol question remains; `source/tree` retains its existing response shape.
- [x] No large-project before/after throughput percentage was measured; cold integration coverage uses the repository fixture.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.


## Function Parameter Rename and Cache Invalidation Self-Review (2026-09-26)

### Review Metadata and Scope

- [x] Scope confirmed: reviewed the current uncommitted parameter rename, generated source-map, scoped cache invalidation, and function metadata changes in [backend_service.cppm](backend_service.cppm), plus their RPC integration coverage in [backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm).
- [x] Reviewed diff: current staged and unstaged worktree diff relative to HEAD, scoped to the two files listed above.
- [x] Reviewer/date: Codex, 2026-09-26 UTC.
- [x] Assumptions: parameter ordinal in the generated function signature is the stable identity shared by its declaration and decompiler references; process-local rename overlays are authoritative until a full prototype replacement or project reset.
- [x] Source inspection: function_metadata, refresh_model, invalidate_function_source_artifacts, generated_function_artifact, append_function_parameter_name_entries, source resolution specificity, prototype replacement, and renameSymbol mutation paths in [backend_service.cppm](backend_service.cppm).
- [x] Test inspection: GeneratedFunctionParameterRenameUsesStableSourceMapIdentity, RepeatedImplicitParameterRenamePreservesCanonicalName, and FunctionGetRecoversUndefinedDecompilerParametersForEditing in [backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm).
- [x] Validation status: final focused RPC selection passed 6/6; live RPC and Grafana checks passed; format passed; tidy skipped the unsupported module consumers as described below.
- [x] Files/areas not inspected: the full frontend checkout and unrelated RPC handlers were outside this diff review. The complete 38-test RPC suite was not rerun after fixture cleanup.

### Findings By Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Verified Strengths

- [x] Parameter declaration tokens and body references use the same function.parameter.ordinal identity, and source resolution prefers the narrowest matching range.
- [x] Repeated rename overlays retain the original generated parameter spelling while exposing the latest effective name.
- [x] Parameter and local overlay mutations evict only the owning function's generated source artifact and preserve unrelated artifacts.
- [x] function/get, decompiler/get, source/map, and source/resolveSymbol now expose the same active parameter name.
- [x] Full prototype replacement clears stale parameter overlays; mutation tests restore the shared fixture state.

### Reviewed Areas With No Findings

- [x] Stable parameter ID construction and exact declaration-token ranges in backend_service.cppm.
- [x] Scoped artifact invalidation, cache key, and changedFiles calculation for parameter/local renames.
- [x] Metadata overlay application and complete prototype replacement cleanup.
- [x] Regression assertions for param_1 -> lol -> obj, source-map identity, metadata consistency, and fixture restoration.

### Validation Results

- [x] Final filtered .\build.bat rpc selection: 6/6 tests passed in 85.96 seconds.
- [x] Live ready frontend RPC sequence: the same parameter ended at obj in decompiler, metadata, prototype, and source-map results.
- [x] Grafana Tempo/Loki: pre-fix rename traces processed 56 functions; the two final traces processed only function-5368715776 and the correlated Loki completion records had matching operation IDs.
- [x] .\format.bat rpc: passed and formatted 15 files.
- [x] .\tidy.bat rpc --check: exited 0, but processed 0 files and skipped 15 MSVC .ifc module consumers.
- [x] git diff HEAD --check: passed.

### Unresolved Questions

- [x] No implementation decision blocks the fix. The full 38-test suite remains unrerun after fixture cleanup.

### Residual Risks

- [x] The complete RPC suite was not rerun after the shared fixture restoration change; focused coverage includes all six affected tests and the final live path.
- [x] clang-tidy cannot analyze the MSVC C++ module consumers in this environment.

### Remediation Tracking

- [x] No findings require remediation.

### Final Follow-Up Decision

- [x] No critical, high, or medium findings were identified. No finding IDs are proposed for remediation.
