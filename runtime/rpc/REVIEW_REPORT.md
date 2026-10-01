# Runtime Refactoring Plan Review — 2026-10-01

## Scope, assumptions, and status

- [x] Scope confirmed: RPC proposals in [`../../REFACTOR.md`](../../REFACTOR.md), sections 4A–4C, 4F–4G, 4I, and the implementation checklist. Supporting source inspection is evidence for plan readiness, not a new production defect audit.
- [x] Reviewer/date: Codex, 2026-10-01 UTC.
- [x] Reviewed version: staged `REFACTOR.md` addition against `HEAD` `929b67e`; preserve the plan unchanged.
- [x] Assumptions: existing `BackendService`/`JsonValue` APIs and wire behavior remain compatible; each primary class occupies a dedicated complete `.cppm` module; dependency adoption remains conditional.
- [x] Source inspection: backend source/type generation and mutation calls, state ownership, JSON container/accessor/codec implementations, telemetry interactions, CMake file sets, and [`AGENTS.md`](AGENTS.md) contracts inspected.
- [x] Test inspection: [`tests/rpc_tests.cppm`](tests/rpc_tests.cppm), [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm), and [`tests/CMakeLists.txt`](tests/CMakeLists.txt).
- [x] Validation status recorded: static review only; no production edits, tests/builds, network endpoint calls, or dependency installation.
- [x] Final follow-up: the revised plan addresses both RPC design gaps in [`../../REFACTOR.md`](../../REFACTOR.md#4-detailed-refactoring-plan). Implementation of the planned boundaries remains outstanding.

The historical implementation reviews below are preserved. Their findings/status are separate from this dated plan review. General telemetry and validation findings are in [`../REVIEW_REPORT.md`](../REVIEW_REPORT.md#runtime-refactoring-plan-review--2026-10-01).

## Findings: critical

No findings in the reviewed plan.

## Findings: high

No findings in the reviewed plan.

## Findings: medium

### MEDIUM-PLAN-001: Proposed type/source ownership still creates reciprocal dependencies

- [x] Remediation status: dependency seam and collaborator ownership defined in [`../../REFACTOR.md`](../../REFACTOR.md#4-detailed-refactoring-plan). Runtime implementation remains outstanding.
- **References:** [`../../REFACTOR.md`](../../REFACTOR.md), section 4A, lines 89–102, especially the generation/types rows at lines 93 and 96; [`backend_service.cppm`](backend_service.cppm), `generated_type_file` (line 3030), type spelling calls (lines 3143, 3212, 3223, 3228), `source_type_spelling_for_id` (line 6059), `type_mutation_result` (line 6580), and type CRUD returns (lines 6728–6994).
- **Affected component:** proposed `service/types.cppm`, `service/source/generation.cppm`, and source mutation coordination.
- **Technical evidence:** the plan assigns type spelling/declarations to the type endpoint module and generated headers/artifact construction to generation. The generator calls type spelling, while type mutation result construction calls `source_tree()` to regenerate files and collect changes. Source mutations also call `type_mutation_result`. Mapping method groups directly therefore yields type endpoints → source generation → type endpoints, with another reverse edge through source mutation helpers.
- **Expected behavior:** a specific acyclic ownership/import graph and explicit shared contracts for type rendering, artifact regeneration, and invalidation exist before moving these methods.
- **Actual plan:** it recognizes cyclic imports as a risk but does not identify this existing reciprocal call path, assign the cross-cutting helpers to a lower layer, name their state owners, or specify who sequences canonical mutation and file reconciliation.
- **Impact:** extraction can stall on module cycles or require broad shared backend references/callbacks that reproduce the current coupling. Mutation ordering and `changedFiles`/`removedFiles`/`invalidatedFiles` reporting can drift when helpers are moved opportunistically.
- **Failure scenario:** follow the types and generation rows literally: generation imports types for spelling; types imports generation for `type_mutation_result`/`source_tree`. Resolving this with unrestricted access to the facade defeats the proposed ownership boundary.
- **Root cause:** grouping endpoints by method domain without a concrete lower-level dependency seam for rendering and mutation reconciliation.
- **Recommended fix:** add a named lower-level type-rendering module, for example `runtime/rpc/service/source/type_rendering.cppm`, that depends only on core type values/read-query contracts and is used by generation and endpoint DTOs. Specify a single generated-artifact owner and who requests regeneration after canonical writes. Keep mutation orchestration above rendering/generation; move `type_mutation_result` into an explicitly owned reconciliation/result builder or the orchestrator rather than creating reciprocal imports. List exact primary classes, their owned fields, narrow constructor collaborators, module names, and import directions. Do not add a generic service locator or framework.
- **Regression risks:** root-relative includes, type dependency ordering, empty-header deletion, artifact cache invalidation, source version, and mutation notification timing.
- **Relevant tests/validation:** retain `TypeUpdateCreatesOrReusesHeaderAndRemovesEmptyOldHeader`, `GeneratedTypeDependenciesUseRootRelativePaths`, `GeneratedSourceMutationsUpdateCanonicalTypes`, `GeneratedAggregateLayoutsCompileAndMatchTheSupportedMsvcAbi`, and write/source-change classification tests; compile after each seam with `build.bat rpc --test` and inspect imports for cycles.

### MEDIUM-PLAN-003: JSON migration needs a representation and wire-compatibility decision

- [x] Remediation status: representation strategy and characterization gate specified in [`../../REFACTOR.md`](../../REFACTOR.md#g-json-library-decision). Runtime implementation remains outstanding.
- **References:** [`../../REFACTOR.md`](../../REFACTOR.md), section 4G, lines 183–187 and checklist lines 262–263; [`json.cppm`](json.cppm), `JsonValue::Array/Object/Storage` (lines 12–14), `storage` (line 44), mutable `object/array` (lines 84–95), `integer` (line 122), parser number conversion (lines 382–391), and `append_value` (lines 490–510); [`high_pcode_simplifier.cppm`](high_pcode_simplifier.cppm), mutation through `object()` (lines 300–301, 377–398); [`debugger_sessions.cppm`](debugger_sessions.cppm), mutable worker parameters (line 2006).
- **Affected component:** public `JsonValue` compatibility surface, codec, and proposed nlohmann adapter.
- **Technical evidence:** this API exposes its actual recursive `std::vector`/`std::map`/`std::variant` representation by reference and pointer; callers mutate returned containers directly. An alternative library DOM cannot directly supply those exact references. Separately, current double serialization uses `std::to_string` (fixed decimal precision), large integer tokens outside signed 64-bit fall back to double, and `integer()` truncates stored doubles. The existing JSON test covers escaped Unicode and duplicate keys, not these representation/number contracts.
- **Expected behavior:** the spike specifies which DOM owns values, how existing reference lifetimes and mutation semantics are preserved, and which numeric/text behavior is contractual versus an independently approved bug fix.
- **Actual plan:** calls the surface narrow and recommends migrating parser/serializer behind it, but supplies no representation strategy and only broad numeric/compact-output criteria. A codec/library substitution can pass the present tests while changing emitted numeric values or public C++ APIs. The conditional spike is a useful safeguard but its acceptance criteria do not resolve these gaps.
- **Impact:** dual-DOM synchronization could add more custom state than it removes; changing container types breaks consumers; replacing float serialization can change wire values despite the behavior-preservation goal.
- **Failure scenario:** wrap a library-owned DOM, then try to return the current mutable `Object&` or `Array&`; alternatively preserve containers but switch serialization and observe that very small or higher-precision doubles no longer follow today's rounding/text behavior.
- **Root cause:** DOM replacement and parser/serializer replacement are treated as one adapter decision although the public API exposes storage ownership.
- **Recommended fix:** explicitly evaluate retaining the current DOM while replacing only parsing via a library SAX builder (or temporary DOM conversion), versus a separately scoped public API migration. Specify alias/reference/mutation/exception compatibility checks and overhead measurements. Characterize double output, integer overflow fallback, fraction-to-integer conversion, nested duplicate keys, raw invalid UTF-8, accepted whitespace, and parse-error mapping before replacement. Decide whether float/Unicode strictness changes are approved correctness fixes; do not silently normalize them during extraction. Do not preserve undefined out-of-range floating-to-integer conversions as an API requirement. Keep the current codec if a simple compatible strategy is unavailable.
- **Regression risks:** request ID precision/type, debugger full-width values, JSON value precision, error categories, mutable references, deterministic key ordering, and memory/compile overhead.
- **Relevant tests/validation:** extend `RuntimeRpcJson.ParsesUnicodeAndRejectsDuplicateKeys` with codec/accessor characterization and compile probes using the original aliases and references. Retain server error/correlation, debugger wire-contract, High P-Code simplifier, and process framing tests; use `build.bat rpc --test`. Dependency/SDK spike was not run in this review.

## Findings: low

No additional RPC-specific findings. See `LOW-PLAN-001` in the parent report for wrapper coverage and validation ordering.

## Verified strengths and areas with no findings

- [x] Broad endpoint decomposition and preserving the full dispatch lock are sensible first steps.
- [x] Explicit canonical-versus-overlay distinction, source-map identity preservation, file permissions, and changed-file reporting address real contracts.
- [x] Shared method metadata and parameter validation are bounded proposals; domain validation remains local.
- [x] JSON dependency adoption is conditional and duplicate-key compatibility is explicitly called out; both library retention and alternatives are considered.
- [x] Mature libraries are not proposed blindly for the worker pool, event format, P-Code transformation, or HTTP server.
- [x] Existing API/TypeScript synchronization, test-name stability, debugger shutdown, and serialized debugger test resources are recognized.

## Validation, unresolved questions, and residual risks

- [x] Source/test/build comparison completed without implementation. Findings describe deficiencies in the proposed design, not experimentally demonstrated new runtime regressions.
- [x] No build/tests/format/tidy run because only Markdown report artifacts changed. Current suite passing status is not asserted.
- [x] The HTTP-style test client directly calls the RPC processor; socket/authentication coverage is not established by that helper. The plan correctly calls for focused HTTP coverage before extraction.
- [x] The revised plan names endpoint/coordinator/repository owners and specifies post-commit sequencing; implementation must verify concrete fields/collaborators while extracting.
- [x] The revised plan retains current JsonValue containers, compares parser-only adapter strategies, and requires codec characterization before deciding on dependency adoption.
- [x] Full frontend/live-debugger behavior, external native import consumers, third-party module compilation, and dependency performance were not exercised.
- [x] Proposed follow-up: user authorized the plan revision. Findings `MEDIUM-PLAN-001`, `MEDIUM-PLAN-003`, and parent findings `MEDIUM-PLAN-002` and `LOW-PLAN-001` are addressed in the plan; production refactoring remains a separate future implementation task.

---

# Historical Runtime RPC Change Review

## Self-Review Addendum: C Selection to High P-Code Subgraph (2026-09-30 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: opt-in C-markup-to-High-P-Code source-map records in [`backend_service.cppm`](backend_service.cppm), the `source/map` contract row in [`API.md`](API.md), and the focused call path from the extension.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-30 UTC.
- [x] Reviewed diff: current task changes relative to this worktree's `HEAD`; no commit was created.
- [x] Assumptions: existing native markup IDs, varnode create IDs, operation sequence IDs, and generated-source ranges remain the backend authority; operation/value IDs are translated by the same helpers as `highPcode/get`.
- [x] Source inspection: artifact construction, source-range generation after rename overlays, Clang markup provenance capture, `source/map` internal consumers, and existing High P-Code serialization inspected.
- [x] Test inspection: current generated-source-map integration coverage and internal `source/map` callers inspected. Tests were not added or run for this task.
- [x] Validation status: the changed C++ module compiled and its RPC static library linked. Final `recode-backend.exe` linking was blocked by LNK1168 because a running backend held the publication executable open.
- [x] Files/areas not inspected or exercised: native source mapping against a live user binary and in-editor selection behavior were not manually exercised.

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

- [x] Detailed node ranges are opt-in through `includeHighPcodeSourceNodes`, so ordinary source-map requests avoid copying the added metadata.
- [x] Exact native `primaryOperationId` and `valueId` are retained alongside statement operation IDs for expression fallback.
- [x] Node ranges use the final generated C source after include, comment, and rename transformations.

### Reviewed Areas with No Findings

- [x] Function headers and unrelated source files omit the optional High P-Code mapping array.
- [x] Existing internal `source_map` callers omit the flag and preserve their prior result shape.
- [x] Malformed non-boolean requests receive JSON-RPC invalid-parameter handling.

### Validation Results

- [x] `format.bat rpc`: passed; the RPC module was formatted after the final C++ source changes.
- [x] `tidy.bat rpc --check`: wrapper passed, but skipped 22 module consumers including `backend_service.cppm` because clang-tidy cannot parse the MSVC IFC arguments; one non-module translation unit was processed.
- [x] `build.bat rpc --no-test`: `backend_service.cppm` compiled and `recode_runtime_rpc.lib` linked; executable linking failed with LNK1168 because the existing process held `recode-backend.exe` open. The wrapper printed a success footer despite Ninja's link failure.
- [x] RPC integration tests were not run, as tests were not requested.

### Unresolved Questions and Residual Risks

- [x] No unresolved implementation question remains.
- [x] Residual validation risk: the executable could not be relinked while the active backend process held the output file; the source module itself compiled successfully.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs require remediation.

## Self-Review Addendum: Decompiled Debugger Variable Storage (2026-09-27 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: the new `HighPcodeValue` source identity/name/type fields, their backend projection, and the `highPcode/get` API contract.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-27 UTC.
- [x] Reviewed diff: current uncommitted changes in [backend_service.cppm](backend_service.cppm) and [API.md](API.md), relative to the task worktree's `HEAD`.
- [x] Assumptions: generated High P-Code provenance is the authority for value storage; global runtime reads remain guarded by the frontend's exact analyzed-image/module mapping.
- [x] Source inspection: symbol identity and rename/type projection, existing global-ID generation, response JSON serialization, and API documentation inspected.
- [x] Test inspection: [backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm) checks RAM address, global ID, size, name, and source type.
- [x] Validation status: final RPC library/backend build and full RPC integration suite passed after the last C++ correction.
- [x] Areas not inspected/executed: live DAP-to-native-memory integration was not executed because no live RPC instance was available; non-Windows debugger behavior is outside this Windows DbgEng path.

### Findings by Severity

#### critical

- [x] No findings in this diff.

#### high

- [x] No findings in this diff.

#### medium

- [x] No findings in this diff.

#### low

- [x] No findings in this diff.

### Verified Strengths

- [x] Each projected addressable High-Pcode value carries its native space, offset, size, source name, and generated identity together; this avoids inferring data symbols from register-name syntax.
- [x] RAM variable names respect the current global rename overlay and the response exposes the best available source type.
- [x] The API reference explicitly requires exact image validation before a preferred-image RAM address is used for runtime process memory.

### Reviewed Areas with No Findings

- [x] Global identity uses the existing `global_symbol_id` format.
- [x] The extra `data_objects` query is reused by the existing generated-global projection rather than duplicated.
- [x] The change adds optional response fields and preserves existing High-Pcode fields and request shape.

### Validation Results

- [x] `build.bat rpc --no-test`: final post-format build passed in 21.64 seconds.
- [x] `build.bat rpc`: final full integration run passed in 263.38 seconds; an earlier full run passed in 264.41 seconds.
- [x] `format.bat rpc`: passed twice during implementation.
- [x] `tidy.bat rpc --check`: passed; the wrapper processed one file and skipped 20 module consumers that clang-tidy cannot parse with MSVC IFC modules.

### Unresolved Questions and Residual Risks

- [x] No confirmed defect or blocking question remains in the reviewed RPC diff.
- [x] Value locations are limited to storage emitted by the current decompiler provenance; complex variable location lists and arbitrary C expression evaluation remain outside this RPC contract.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.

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

## Self-Review Addendum: Default PacketControlFlags Seed (2026-09-30 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: the current uncommitted diff against `5d83081`, covering default data-type seeding, the RPC bitfield integration regression, and module behavior documentation.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-30 UTC.
- [x] Assumptions: `dev:extension:real:ready` creates a fresh project; the existing default `Player` types are intentionally seeded in `types/player.h`; the user assigns the fixture prototype manually after startup.
- [x] Source inspected: [backend_service.cppm](backend_service.cppm) seed descriptors and ordered player-header binding; [backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm) seeded-type RPC assertions and the fixture decompilation path; [README.md](README.md) fresh-project behavior description.
- [x] Test inspection: verified all four field identifiers, bit offsets (0, 1, 4, 8), widths (1, 3, 4, 8), pointer-target assignment in the isolated test, and named generated member references.
- [x] Validation status: focused RPC tests, formatting, tidy check, live `dev:extension:real:ready` launch, RPC reads, generated-header inspection, and diff check passed.
- [x] Areas not inspected: no interactive visual inspection of the WebView was possible through the available desktop inventory; the generated source file and type DTO were inspected directly. The live function prototype was not mutated; the test's prototype assignment occurs only in its isolated test project.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Finding Remediation Status

- [x] No finding IDs are open.

### Verified Strengths and Reviewed Areas With No Findings

- [x] The type uses the fixture's four-byte storage and maps each named field to the correct bit range.
- [x] Fresh project initialization binds the type into the existing ordered `types/player.h` file.
- [x] The focused RPC regression fetches the seeded descriptor, assigns only its pointer type to the fixture function in the test project, and checks `flags->enabled`, `flags->mode`, `flags->retry_count`, and `flags->payload_class` in decompiled C.
- [x] The live real-ready project was inspected with `rpc-agent`; `type/get` returned the expected bit metadata and the generated `recode/types/player.h` contained all four declarations. Only read RPC methods were sent to that live project.

### Validation Results

- [x] `format.bat rpc`: passed; formatted 23 files (2.55 seconds).
- [x] `tidy.bat rpc --check`: exited 0 in 1.99 seconds; one translation unit analyzed, with 22 MSVC `.ifc` module consumers skipped by the repository wrapper.
- [x] `build.bat rpc --gtest_filter=BackendServiceIntegrationTest.BitField*`: passed; RPC target built and its filtered GoogleTest cases passed (CTest entry 56, 38.75 seconds; total wrapper 75.4 seconds).
- [x] `pnpm run dev:extension:real:ready`: passed and launched the isolated real Extension Development Host with the worktree backend (14.62 seconds).
- [x] `rpc-agent discover`, `project/status`, `types/get`, and `type/get`: passed for the live worktree instance; status was open/ready and the type metadata matched the requested layout.
- [x] Generated `recode/types/player.h` inspection: passed; confirmed the `PacketControlFlags` declaration and its 1/3/4/8-bit members.
- [x] `git diff --check`: passed before and after the module README update.

### Unresolved Questions and Residual Risks

- [x] No blocker or open contract question remains for the requested real-ready scenario.
- [x] As with the existing demo types, the new type is included when a project has no user-defined data types; existing projects with saved types are not retroactively seeded. The real-ready launcher creates a fresh project, so this does not affect the requested workflow.
- [x] The user-visible editor panel was not visually inspected; the RPC descriptor and generated header are the persisted source of its type list.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.
## Self-Review Addendum — Offline TTD RPC (2026-09-29 UTC)

### Review scope and method

- [x] Scope confirmed: this task's changes in [debugger_sessions.cppm](debugger_sessions.cppm), [API.md](API.md), [README.md](README.md), and [backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm), compared with task worktree HEAD.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: trace sessions are read-only snapshots; the replay service owns opaque timeline positions and session-local logical code-breakpoint groups.
- [x] Source inspection: RPC dispatch, trace state/thread DTOs, breakpoint owner replacement/rollback, one-shot cleanup, continue telemetry, stack-trace telemetry, and API documentation were inspected.
- [x] Test inspection: the opt-in real-trace RPC test covers open, threads, current thread, registers, stack, modules, memory read/write rejection, code breakpoint continue/reverse, hit count, and close.
- [x] Validation status: focused build.bat rpc --gtest_filter=BackendServiceIntegrationTest.RecordedTraceRpcSupportsReplayInspectionAndContinue passed with a generated real trace; live rpc-agent calls also passed.
- [x] Areas not inspected: no alternate external client implementation or out-of-repository session registry was evaluated.

### Findings by severity

#### critical

- [x] No findings in this diff.

#### high

- [x] No findings in this diff.

#### medium

- [x] No findings in this diff.

#### low

- [x] No findings in this diff.

### Verified strengths

- [x] Replay breakpoints share the live session owner-group contract while avoiding native-process mutation.
- [x] Trace state reports the selected/current thread and cursor instruction pointer; the RPC integration test enforces exactly one current thread.
- [x] Continue returns a concrete watchpoint, exception, or boundary result and keeps trace positions opaque.
- [x] Stack snapshots are bounded and carry a telemetry span without logging register or trace payloads.
- [x] [API.md](API.md) documents replay continue, read-only behavior, and trace breakpoint operations.

### Reviewed areas with no findings

- [x] [debugger_sessions.cppm](debugger_sessions.cppm): trace dispatch, code-breakpoint ownership, stop results, and cleanup.
- [x] [tests/backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm): opt-in real trace coverage and close semantics.
- [x] [API.md](API.md) and [README.md](README.md): public RPC contract and replay scope.
- [x] Frontend RPC DTOs were cross-checked in [contracts/src/index.ts](../../../re-vscode/contracts/src/index.ts).

### Validation results

- [x] Focused RPC build/test passed with the generated TTD fixture; full build.bat all reached CTest but was interrupted at 50/56 completed tests to avoid remaining end-to-end cases.
- [x] format.bat rpc completed. tidy.bat rpc --check processed one translation unit and skipped 22 MSVC module consumers.
- [x] Live rpc-agent validation opened the ready trace, inspected threads/registers/stack/modules/memory, hit a code breakpoint at fixture_entry, reversed to the trace boundary, and closed the session.

### Unresolved questions and residual risks

- [x] No unresolved RPC contract question remains within this task.
- [x] Persistent data breakpoints and memory writes remain unsupported for trace sessions; the frontend advertises that restriction and the API returns a read-only error.
- [x] The full CTest suite remains incomplete because the user excluded e2e tests.

### Remediation tracking and final follow-up

- [x] No critical, high, medium, or low finding IDs are open from this diff.
- [x] No source remediation is proposed for this review.

## Debugger RPC Integration Self-Review (2026-09-27 UTC)

### Review Record

- [x] Scope confirmed: reviewed the debugger session registry, private live worker transport, worker entry point, backend RPC routing, RPC server event transport, build and helper publication, API/reference documentation, and the live launch/attach integration test.
- [x] Reviewer: Codex implementation self-review.
- [x] Reviewed diff: uncommitted debugger integration changes in the isolated backend worktree against 61644c9de16af3743d573ccdb99a71ec36659225.
- [x] Assumptions: each live DbgEng context remains process-isolated; the helper is installed beside the backend executable; the parent backend owns HTTP and public RPC discovery; session IDs are opaque and independent.
- [x] Source inspection: worker framing, correlation, event forwarding, registry initialization, concurrent session lookup/close, asynchronous continue completion, and project-close cleanup were inspected.
- [x] Test inspection: the concurrent launch/attach test uses the shared HTTP JSON-RPC dispatcher and covers failed launch cleanup, concurrent launch visibility, two launches of one executable, attach, notifications, step/register inspection, breakpoint owner deduplication, session isolation, detach, and termination.
- [x] Validation status: focused RPC/debugger integration passed after the final worker lifetime fix; build.bat all passed 56/56 CTest targets in 268.25 seconds.
- [x] Areas not inspected: an actual TCP socket client invoking rpc-agent.bat; frontend real E2E or a headed VS Code GUI session.

### Findings By Severity

#### critical

- [x] No findings.

#### high

- [x] **HIGH-001: Worker could be released from its own notification reader thread. Remediated.**
- [x] Source: [debugger_sessions.cppm:891](debugger_sessions.cppm#L891), [debugger_sessions.cppm:901](debugger_sessions.cppm#L901), and [debugger_sessions.cppm:1704](debugger_sessions.cppm#L1704). Affected component: live worker shutdown and concurrent RPC/event lifetime.
- [x] Technical evidence: before remediation, a notification callback could retain the last SessionRecord reference while close removed the registry record and cleared its worker. Destroying the worker on its reader thread could attempt to join that same thread.
- [x] Expected behavior: close must safely detach or terminate the target and join the worker reader from the RPC caller thread, while in-flight requests retain a valid worker reference.
- [x] Actual behavior before remediation: concurrent close and notification delivery could make worker destruction depend on the reader callback's last shared reference.
- [x] Impact: a timing-dependent self-join/termination failure during close.
- [x] Reproduction scenario: deliver a worker event while another RPC closes that session, with the callback holding the final SessionRecord reference.
- [x] Root cause: worker ownership was read and reset without copying the shared worker handle across the close boundary.
- [x] Recommended fix and status: copy the worker handle under the record mutex, erase the registry entry, clear the record field, and explicitly shut down/join using the close caller's local worker reference. Implemented at [debugger_sessions.cppm:893](debugger_sessions.cppm#L893) through [debugger_sessions.cppm:905](debugger_sessions.cppm#L905).
- [x] Regression risks: concurrent operations can still be in flight while close begins; they retain a handle and fail or complete through the worker's normal shutdown path.
- [x] Relevant validation: focused BackendServiceIntegrationTest.DebuggerSupportsConcurrentLaunchAttachAndBreakpoints passed after the lifecycle change. It verifies per-session close isolation; it does not deterministically force every reader/close interleaving.

#### medium

- [x] **MEDIUM-001: Session enumeration could observe a partially initialized worker record. Remediated.**
- [x] Source: [debugger_sessions.cppm:681](debugger_sessions.cppm#L681), [debugger_sessions.cppm:684](debugger_sessions.cppm#L684), [debugger_sessions.cppm:745](debugger_sessions.cppm#L745), and [backend_service_integration_tests.cppm:2552](tests/backend_service_integration_tests.cppm#L2552). Affected component: registry session publication.
- [x] Technical evidence: launch inserts a record before the child worker has completed launch and been assigned its worker-local session ID. Enumeration previously could inspect an empty live/trace record during that interval.
- [x] Expected behavior: callers see a session only after its operation has initialized the fields required by the session kind.
- [x] Actual behavior before remediation: concurrent debug/sessions could read a record while launch was still preparing it.
- [x] Impact: transient invalid state or null-handle access under concurrent launch and enumeration.
- [x] Reproduction scenario: launch in one RPC task while repeatedly listing sessions from another.
- [x] Root cause: registry ownership became visible before session initialization completed.
- [x] Recommended fix and status: publish readiness with a release store only after launch/attach/trace setup succeeds; enumeration uses an acquire load and skips unready records. Implemented in [debugger_sessions.cppm:684](debugger_sessions.cppm#L684) and [debugger_sessions.cppm:758](debugger_sessions.cppm#L758).
- [x] Regression risks: an initializing session is briefly omitted from enumeration, which is preferable to exposing incomplete state.
- [x] Relevant validation: the integration test launches asynchronously and repeatedly enumerates during initialization at [backend_service_integration_tests.cppm:2552](tests/backend_service_integration_tests.cppm#L2552).

#### low

- [x] No findings.

### Verified Strengths

- [x] Live sessions use one private worker per process, so a continuation or step in one DbgEng context cannot control another target.
- [x] Workers expose no HTTP listener or discovery record; the parent backend remains the single RPC owner.
- [x] Continue is nonblocking in the request dispatcher, while completion and core events are correlated to the owning session.
- [x] Breakpoint owners remain separate while duplicate runtime addresses share one engine breakpoint.
- [x] Failed launch cleanup, detach-by-default for attached targets, and terminate-by-default for launched targets are covered.

### Reviewed Areas With No Findings

- [x] JSON-RPC argument validation and bounded memory/event operations in debugger_sessions.cppm.
- [x] Worker frame parsing, response correlation, and process shutdown in debugger_worker.cppm.
- [x] HTTP and stdio server notification framing in server.cppm.
- [x] Helper target construction and publication in CMakeLists.txt and build.bat.

### Validation Results

- [x] Focused debugger RPC integration passed after the final session-readiness and worker-close fixes.
- [x] RPC formatter and clang-tidy wrapper checks passed; clang-tidy skipped MSVC module consumers because the installed compiler module files are unsupported.
- [x] Final build.bat all passed 56/56 CTest targets; CTest time was 268.25 seconds and the measured wrapper span was 4 minutes 59.45 seconds.
- [x] HTTP test coverage reaches the shared Server JSON-RPC HTTP dispatcher, not a live TCP listener.

### Unresolved Questions

- [x] No blocking RPC contract question remains.

### Residual Risks

- [x] A deterministic stress test forcing notification-reader destruction and close at the same instant would strengthen HIGH-001 coverage.
- [x] Actual socket-level HTTP/rpc-agent transport and frontend real E2E were intentionally not run.

- [x] No blocking RPC contract question remains.
- [x] A deterministic stress test forcing notification-reader destruction and close at the same instant would strengthen HIGH-001 coverage.
- [x] Actual socket-level HTTP/rpc-agent transport and frontend real E2E were intentionally not run.

### Final Follow-Up Decision

- [x] HIGH-001 and MEDIUM-001 are fixed; no critical, high, or medium code fix remains open.
- [x] Final build.bat all passed 56/56 CTest targets; no critical, high, or medium remediation remains open.

## Supplemental Review: Native Process Discovery for Attach (2026-09-27 UTC)

### Review Record

- [x] Scope confirmed: the host-process enumeration added to the debugger RPC registry, its use by the native attach picker, and the HTTP-mode integration assertion.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-27 UTC.
- [x] Reviewed diff: process-discovery additions in the current uncommitted debugger integration against `61644c9de16af3743d573ccdb99a71ec36659225`.
- [x] Assumptions: the attach picker lists processes on the local Windows host; a process can exit or deny image-path access between discovery and attach; `unknown` means the registry has not sampled a debug state for that process.
- [x] Source inspection: [`debugger_sessions.cppm`](debugger_sessions.cppm#L88), [`debugConfiguration.ts`](../../../re-vscode/extension/src/debugConfiguration.ts#L48), and the process-list contract in [`API.md`](API.md).
- [x] Test inspection: [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm#L2509) verifies the HTTP-mode dispatcher returns the current backend PID with a non-empty image and honest `unknown` state.
- [x] Validation status: focused RPC debugger integration passed 1/1 and the final full `build.bat all` passed 56/56 CTest targets in 274.56 seconds.
- [x] Areas not inspected: a headed VS Code picker interaction, OS process visibility under restricted accounts, and non-Windows process discovery execution.

### Findings By Severity

#### critical

- [x] No findings.

#### high

- [x] **HIGH-002: Native attach picker could not enumerate local processes. Remediated.**
- [x] Source: [`debugger_sessions.cppm`](debugger_sessions.cppm#L88), [`debugger_sessions.cppm`](debugger_sessions.cppm#L850), [`debugConfiguration.ts`](../../../re-vscode/extension/src/debugConfiguration.ts#L48), and [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm#L2509). Affected component: `debug/processes` and native DAP attach selection.
- [x] Technical evidence: before remediation, the registry delegated process discovery to a fresh DbgEng session. That API enumerates processes represented by the connected debugging engine; the session had no target, so the RPC picker received an empty list.
- [x] Expected behavior: an attach request without a PID presents visible host processes with stable PIDs and useful executable identity, then reports unknown state until a session observes the target.
- [x] Actual behavior before remediation: `debug/processes` returned no local targets while the backend was unattached, and `pickProcess` ended the native attach flow without allowing a selection.
- [x] Impact: users could not use the standard native VS Code attach picker, despite attach-by-PID being supported by the RPC engine.
- [x] Reproduction scenario: start the backend with no live debug session, invoke `debug/processes` or choose Attach without `processId`, and observe an empty picker.
- [x] Root cause: target enumeration within a debugger engine was used as operating-system process discovery.
- [x] Recommended fix and status: use a Toolhelp process snapshot, optionally query each executable image path with limited rights, convert paths to UTF-8, bound and sort the result, and show unknown state honestly. Implemented in [`debugger_sessions.cppm`](debugger_sessions.cppm#L88); the picker and API docs now describe image paths and unknown state.
- [x] Regression risks: process exit between list and attach remains a normal attach error; access-denied image queries fall back to the executable name; command lines are not queried.
- [x] Relevant validation: the focused `BackendServiceIntegrationTest.DebuggerSupportsConcurrentLaunchAttachAndBreakpoints` passed and asserts that the self PID is present; the final full suite passed 56/56 tests.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Verified Strengths

- [x] Process snapshot handles use scoped ownership and are closed on success and error paths.
- [x] Image-path conversion validates UTF-16 and emits UTF-8 for the JSON API.
- [x] Process discovery does not claim a running/stopped state before DbgEng has observed a target.

### Reviewed Areas With No Findings

- [x] Windows snapshot enumeration, response bounds, deterministic ordering, and image-path fallback.
- [x] Native Quick Pick displays image path, PID, and availability while filtering by process name or PID.
- [x] HTTP-mode RPC integration checks local process discovery through the shared dispatcher.

### Validation Results

- [x] `cmd /c build.bat rpc_debugger`: passed; the focused live launch/attach integration test passed 1/1 (3.569 seconds test process total).
- [x] `cmd /c tidy.bat rpc --check`: passed; one file processed and 20 MSVC module consumers skipped.
- [x] `cmd /c build.bat all`: passed 56/56; CTest reported 274.56 seconds, with an approximately five-minute wrapper span. The original captured log was `build-debugger/Testing/Temporary/build_all_final.log`; that historical build directory is not retained in this worktree.
- [x] Frontend extension typecheck, build, 20 unit tests, ESLint, and targeted Prettier check passed after the process-picker adjustment.

### Unresolved Questions

- [x] No API or UI choice blocks local Windows attach selection.

### Residual Risks

- [x] This integration checks RPC dispatch and process discovery but does not drive the VS Code Quick Pick in a headed GUI.
- [x] OS process visibility and full executable path depend on Windows account permissions; failed image queries fall back to the enumerated executable name.

### Final Follow-Up Decision

- [x] HIGH-002 is remediated and validated by the focused discovery assertion and final 56/56 CTest pass; no critical, high, or medium finding remains open in this review scope.

## Supplemental Review: Live HTTP and rpc-agent Debugger Smoke (2026-09-27 UTC)

### Review Record

- [x] Scope confirmed: started the built native backend as a separate process and exercised the authenticated loopback HTTP listener through the supported `rpc-agent.bat` client.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-27 UTC.
- [x] Reviewed diff: the current debugger RPC worktree changes, including local process discovery, isolated worker launch/attach, session close, and transport shutdown.
- [x] Assumptions: the smoke owns an isolated discovery directory and uses local fixture processes; it is a backend/agent smoke, not a VS Code Extension Host or frontend E2E test.
- [x] Source inspection: [`http_server.cppm`](http_server.cppm), [`debugger_sessions.cppm`](debugger_sessions.cppm), [`debugger_worker.cppm`](debugger_worker.cppm), [`rpc-agent.ps1`](rpc-agent.ps1), and [`API.md`](API.md).
- [x] Test inspection: the historical `debugger_http_agent_smoke.ps1` exercised process discovery, launch/close, attach/detach, session enumeration, and server shutdown against a separate backend process; the temporary script is not retained in this worktree.
- [x] Validation status: the live smoke passed in 4.43 seconds; the backend exited with code zero and emitted no stderr diagnostics.
- [x] Areas not inspected: the headed VS Code Debug view and Quick Pick, real frontend E2E (excluded by user instruction), and remote/non-Windows HTTP hosting.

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

- [x] `rpc-agent.bat discover` selected the live backend by its isolated worktree instance ID without exposing its bearer credential.
- [x] Process discovery returned the backend PID and image path with `unknown` state before a debugger observed it.
- [x] Live launch and attach both created independent RPC sessions; launch close terminated its target, while attach detach left the attached target running.
- [x] The final `debug/sessions` query returned no remaining session, and closing backend stdin with a BOM-free empty stream produced exit code zero.

### Reviewed Areas With No Findings

- [x] Authenticated loopback TCP discovery and `rpc-agent.bat` request routing.
- [x] Process list, live launch, attach, default launch termination, explicit attach detach, and session cleanup.
- [x] Backend shutdown and discovery-manifest cleanup.

### Validation Results

- [x] `powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File build-debugger\Testing\Temporary\debugger_http_agent_smoke.ps1`: passed in 4.43 seconds.
- [x] The original console output was `debugger_http_agent_smoke.log` under the historical temporary build directory; neither that log nor the adjacent backend output is retained in this worktree.
- [x] The final `build.bat all` run passed 56/56 CTest targets, including the HTTP-mode dispatcher integration coverage.

### Unresolved Questions

- [x] No runtime RPC method or lifecycle question remains for the exercised local backend path.

### Residual Risks

- [x] A native VS Code GUI launch/attach interaction was not manually driven; the VS Code adapter is covered by headless tests and API/type checks.
- [x] The smoke uses the checked-in Windows fixture and does not verify every process permission or executable-path fallback scenario.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding from this live RPC smoke requires remediation.

## Review Addendum: PE Image Mapping And Listing Breakpoints (2026-09-27 UTC)

### Review Metadata And Scope

- [x] Scope confirmed: exact analyzed-image identification, preferred-image-VA to runtime-VA conversion, persisted listing breakpoint synchronization, runtime-module range checks, and matching live RPC behavior.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-27 UTC.
- [x] Reviewed diff: current uncommitted backend worktree changes in `backend_service.cppm`, `API.md`, and the related RPC integration test.
- [x] Assumptions: the workspace binary path and preferred image base identify the PE shown by the listing; the selected session PID identifies the target process; module size bounds valid RVAs.
- [x] Source inspection: exact path matching, PID-verified basename fallback, module base/size arithmetic, asynchronous continuation events, and event serialization were inspected.
- [x] Test inspection: the focused integration asserts that a persisted listing breakpoint is installed at its mapped runtime VA, hits there, and step-over advances the instruction pointer.
- [x] Validation status: focused native RPC integration, live `rpc-agent.bat` HTTP calls, and backend formatting passed; clang-tidy module coverage remains limited by the MSVC `.ifc` consumer limitation recorded in the task report.
- [x] Areas not inspected: remote DbgEng targets, every Windows process-access policy, and headed VS Code visual behavior.

### Findings By Severity

#### critical

- [x] No findings in this diff.

#### high

- [x] No findings in this diff.

#### medium

- [x] No findings in this diff.

#### low

- [x] No findings in this diff.

### Verified Strengths

- [x] Listing addresses map as `runtimeBase + (preferredImageVA - preferredImageBase)` only after executable identity and module-range checks.
- [x] A basename-only module is accepted only when the session PID resolves to the exact analyzed process image and the module basename/name match.
- [x] Mapping failure leaves the address unmapped instead of installing a guessed breakpoint in a same-named executable.
- [x] The live HTTP smoke observed `0x140001000` installed and hit at `0x7ff761331000`; the stopped IP matched, and step-over advanced to `0x7ff761331006`.

### Reviewed Areas With No Findings

- [x] Runtime mapping and listing marker synchronization in [`backend_service.cppm`](backend_service.cppm#L2311).
- [x] Address conversion and module identity contract in [`API.md`](API.md#L145).
- [x] RPC continuation and breakpoint event queue contract in [`debugger_sessions.cppm`](debugger_sessions.cppm#L1250).
- [x] Focused regression in [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm#L2540).

### Validation Results

- [x] `build.bat rpc_debugger`: passed after correcting the test's address-space construction; the focused live test passed 1/1 (18.639 seconds in the test body).
- [x] `rpc-agent.bat` against the explicitly selected worktree instance: live launch, module query, native breakpoint query, continue/event polling, step-over, close, and marker cleanup all passed.
- [x] Final worktree RPC state: project ready, no live sessions, and no persisted listing markers.
- [x] `format.bat rpc` and `git diff --check`: passed.
- [x] No frontend real E2E test was run.

### Unresolved Questions And Residual Risks

- [x] No address-mapping decision blocks this change.
- [x] If Windows denies full process-image queries and DbgEng supplies only an unqualified basename, the backend intentionally retains the listing marker without installing a native breakpoint.
- [x] Native GUI visual behavior was not observed because no native app surface was exposed; DAP stop-event state synchronization has focused extension tests.
- [x] Previously recorded review items outside this mapping diff retain their statuses in the earlier sections above.

### Remediation Tracking And Final Follow-Up Decision

- [x] No new critical, high, or medium finding IDs require remediation.
- [x] Previously recorded process-discovery and RPC lifecycle findings remain as documented; this addendum does not reclassify them.

## Self-Review Addendum: Debug Source Map Projection (2026-09-27 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: reviewed current uncommitted changes in [`backend_service.cppm`](backend_service.cppm), [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm), and [`API.md`](API.md).
- [x] Reviewer/date: Codex implementation self-review, 2026-09-27 UTC; diff against current `HEAD` on `re/debugger`.
- [x] Source inspection: checked source-anchor range construction, semantic and coverage map separation, and `source/resolveAddress` fallback order.
- [x] Test inspection: checked generated source map assertions and coverage-address resolution behavior.
- [x] Assumption: debugger-only coverage is not a source-breakpoint candidate; semantic/data-flow mappings retain their existing API role.
- [x] Areas not inspected: unrelated RPC endpoints and prior debugger lifecycle findings documented above.

### Findings by Severity

#### critical

- [x] No new findings in this task diff.

#### high

- [x] No new findings in this task diff.

#### medium

- [x] No new findings in this task diff.

#### low

- [x] No new findings in this task diff.

### Finding Remediation Status

- [x] No new findings require remediation; historical RPC findings retain their existing status.

### Verified Strengths

- [x] Coverage-only addresses are exposed in `instructionCoverageMappings`, separate from source-breakpoint mappings.
- [x] The resolver prefers semantic mappings and falls back to debugger coverage for addresses without a semantic mapping.
- [x] If markup has no statement node, the function declaration range is registered for the function-node source anchor.

### Reviewed Areas With No Findings

- [x] Source-range assembly, coverage serialization, address resolution, API text, and integration assertions.

### Validation

- [x] Final `build.bat rpc`: backend compiled and the RPC CTest target passed 1/1 in 263.56 seconds.
- [x] `build.bat decompiler`: all seven registered CTest targets passed.
- [x] `tidy.bat rpc --check` exited 0; one file was processed and 20 MSVC `.ifc` module consumers were skipped.
- [x] `git diff --check` passed.

### Unresolved Questions and Residual Risks

- [x] No new source-map question remains. Previously recorded process-discovery and RPC lifecycle risks remain unchanged and outside this mapping task.

### Final Follow-Up Decision

- [x] No new critical, high, or medium finding IDs are proposed for remediation.

## Self-Review Addendum: Live Debugger Step Granularity (2026-09-28 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: task diff for debugger-session RPC, worker context propagation, step-event filtering, API reference, and module README.
- [x] Reviewed diff: uncommitted changes on re/debugger-line-stepping based on a45de7c.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-28 UTC.
- [x] Assumptions: frontend sends RAM runtime VAs mapped to the active function and zero-based C line; DAP Step Over begins with a stopped live session.
- [x] Source inspection: method dispatch, bounds validation, active-step guard, actual-IP checks, operation propagation, failure span, and event filtering inspected.
- [x] Test inspection: live RPC integration and shared line-step result contract inspected.
- [x] Validation status: final focused debugger build passed after the last backend change; full RPC and all-target suites passed before that telemetry-only adjustment.
- [x] Excluded areas: native VS Code menu behavior is reviewed in the frontend report; trace line stepping is intentionally outside the live-only contract.

---

## High P-Code Simplification Review (2026-09-28)

### Review Metadata and Scope

- [x] Scope confirmed: reviewed the current uncommitted High P-Code graph simplification diff against this worktree's `HEAD`, limited to `runtime/rpc`.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-28.
- [x] Assumptions: backend-produced graph node and operation IDs are unique; each candidate is a same-width, single-use register/temporary COPY with no source symbol identity.
- [x] Source inspection: [`high_pcode_simplifier.cppm`](high_pcode_simplifier.cppm), [`backend_service.cppm`](backend_service.cppm), [`CMakeLists.txt`](CMakeLists.txt), [`API.md`](API.md), and [`README.md`](README.md).
- [x] Test inspection: synthetic simplifier tests and RPC integration coverage in [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm).
- [x] Areas not inspected: no live Ghidra-driven workload or performance benchmark was run; the task explicitly excludes real-browser E2E and supplies synthetic graph coverage.
- [x] Validation status: final full `cmd.exe /c build.bat all` after the instruction-target fix passed all 56/56 CTest entries (298.92 seconds).

### Findings by Severity

#### critical

- [x] No findings in this task diff.

#### high

- [x] No findings in this task diff.

#### medium

- [x] No findings in this task diff.

#### low

- [x] No findings in this task diff.

### Verified Strengths

- [x] [debugger_sessions.cppm](debugger_sessions.cppm#L1352) checks the real next instruction pointer after each Step Over; it does not assume the next source row follows the current row or install temporary breakpoints.
- [x] The RPC bounds address arrays to 65,536 and each batch to 1-256 operations. The result reports whether execution left the set.
- [x] Worker routing captures the operation context. The backend emits an aggregate span and marks concurrency/backend failures without logging request contents.
- [x] Intermediate stepComplete events are suppressed during a line batch; its result is authoritative.

### Reviewed Areas With No Findings

- [x] [API.md](API.md#L133), [debugger_sessions.cppm](debugger_sessions.cppm#L718), and [contracts/src/index.ts](../../../re-vscode/contracts/src/index.ts#L1704) agree on method and result fields.
- [x] Managed worker dispatch includes stepLine and preserves the operation context.
- [x] [backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm#L3053) checks bound rejection and actual instruction-address departure.

### Validation Results

- [x] cmd /c build.bat rpc_debugger: focused live debugger test passed in 23.80 seconds after the final backend change.
- [x] cmd /c build.bat rpc: RPC CTest target passed 1/1 in 282.19 seconds before the final telemetry-only change.
- [x] cmd /c build.bat all: 56/56 tests passed in 297.96 seconds before the final telemetry-only change.
- [x] cmd /c tidy.bat rpc --check: passed; processed one file and skipped 20 MSVC .ifc module consumers.
- [x] cmd /c format.bat rpc and git diff --check: passed.

### Unresolved Questions and Residual Risks

- [x] No confirmed backend defect remains.
- [x] Native workbench E2E was not run; live RPC was tested with a one-address set, while frontend tests cover address selection and batching.
- [x] A same-line loop is bounded by the frontend 16,384-operation/30-second cap; users can issue Step Over again to continue.

### Critical/High/Medium Fix Plan

- [x] No critical, high, or medium finding IDs were recorded; no remediation IDs are proposed.

### Medium/Low Follow-up

- [x] No low finding was recorded. A native toolbar smoke is optional follow-up validation.

### Validation Coverage

- [x] Live RPC bounds/transition, worker routing, backend builds, tests, format, tidy, and whitespace checks are covered above.

### Reviewer Sign-off

- [x] Reviewed the task diff and found no actionable defect.
- [x] No findings in this diff.

#### high

- [x] No findings in this diff.

#### medium

- [x] Severity: medium. Finding ID and title: MEDIUM-001, simplified instructions could reference a removed intermediate COPY.
- [x] Affected component: instruction-to-operation mapping in simplify_high_pcode_graph.
- [x] Source reference: [high_pcode_simplifier.cppm](high_pcode_simplifier.cppm), the instruction_operation_targets resolution block; regression: [tests/backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm), ContractsCopyChainsAndRetainsStableNodeAndEdgeProvenance.
- [x] Technical evidence and actual behavior before the fix: with copy1 -> copy2 -> add, the mapping stored copy1 -> copy2 and copy2 -> add, but instruction rewriting performed a single lookup. An instruction containing copy1 therefore retained copy2 even though that operation was removed.
- [x] Expected behavior: every operation ID in a simplified instruction must resolve to an operation that survives in the simplified graph.
- [x] Impact: consumers of the instruction map could not resolve the operation for source addresses corresponding to an earlier COPY in a contracted chain.
- [x] Reproduction: create two consecutive removable COPY operations in separate source instructions, then a surviving arithmetic consumer, and simplify the graph.
- [x] Root cause: remapping followed only the immediate consumer rather than the complete chain of removed operations.
- [x] Recommended fix: resolve the mapping to the terminal surviving operation and path-compress every removed operation ID before rewriting instructions.
- [x] Regression risk: an incorrect terminal target could associate a source instruction with a different surviving operation; the regression asserts all three instructions target the consumer and checks stable graph IDs/provenance.
- [x] Relevant validation: the focused native filter passed all 7 selected GoogleTests; final build.bat all passed 56/56 CTest entries.
- [x] Remediation status: fixed in this worktree by path-compressing instruction targets and adding the regression test.

#### low

- [x] No findings in this diff.

### Verified Strengths

- [x] Simplification retains stable IDs for surviving graph nodes and attaches original value/operation and bypassed operation/address provenance.
- [x] Contraction is conservative around fan-out, named storage, memory/call/control/merge/cast boundaries, constants, and cyclic aliases.
- [x] RPC mode validation and operation-count telemetry are explicit and bounded.

### Reviewed Areas With No Findings

- [x] Request default/invalid-mode behavior and Full/Simplified response metadata in [`backend_service.cppm`](backend_service.cppm).
- [x] Candidate selection, cycle handling, edge rewriting, value uses, and operation provenance in [`high_pcode_simplifier.cppm`](high_pcode_simplifier.cppm).
- [x] API documentation and CMake integration in [`API.md`](API.md) and [`CMakeLists.txt`](CMakeLists.txt).

### Validation Results

- [x] Final `cmd.exe /c build.bat all` passed 56/56 CTest entries; the complete CTest suite took 298.92 seconds.
- [x] The focused RPC build/filter after the instruction-remapping correction passed 7 selected GoogleTests.
- [x] `cmd.exe /c format.bat rpc` passed after the correction.
- [x] Earlier `cmd.exe /c tidy.bat rpc --check` passed, but clang-tidy parsed one translation unit and skipped 22 MSVC module consumers.

### Unresolved Questions and Residual Risks

- [x] No unresolved implementation decision remains.
- [x] Real-world High P-Code graphs and large-graph timing were not benchmarked; the contraction policy intentionally favors preserving ambiguous semantics.

### Final Follow-Up Decision

- [x] MEDIUM-001 was corrected and covered in this task; no critical, high, or medium finding IDs remain pending remediation.

---

## Self-Review Addendum: High P-Code Edge-Only Temporaries (2026-09-28 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: reviewed native simplified-value eligibility, response telemetry, RPC documentation, and their synthetic and fixture coverage.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-28 UTC.
- [x] Reviewed diff: current uncommitted changes in `runtime/rpc` against this worktree's `HEAD`.
- [x] Source inspection: [`high_pcode_simplifier.cppm`](high_pcode_simplifier.cppm), [`backend_service.cppm`](backend_service.cppm), [`API.md`](API.md), and [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm).
- [x] Test inspection: conservative COPY tests plus the new edge-only eligibility/fan-out case and `FUN_140001A00` integration assertions.
- [x] Assumptions: semantic operations remain authoritative; `edgeOnlyValueIds` is presentation guidance and the full surviving SSA values/operation references remain in the response.
- [x] Validation status: native RPC modules and test binary compiled; the focused CTest target passed from the isolated build directory; RPC formatting and the read-only tidy check passed.
- [x] Areas not inspected/executed: no full-project CTest run or live UI/native-backend session was performed.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Finding Remediation Status

- [x] No findings require remediation; no finding IDs are open.

### Verified Strengths

- [x] Edge-only eligibility is limited to unnamed unique-space temporaries with an exact surviving producer and at least one consumer.
- [x] `edgeOnlyValueIds` is computed after COPY contraction and value-use rewriting, so edge metadata matches the returned graph.
- [x] Telemetry records the number of values rendered as edges without logging graph payloads.

### Reviewed Areas With No Findings

- [x] COPY-chain contraction and existing semantic boundary behavior remain unchanged.
- [x] The edge-only selection leaves operation/value identities, operation inputs/outputs, and values in the backend response.
- [x] The API entry distinguishes removed COPY operations from temporary values rendered as labeled edges.

### Validation Results

- [x] The isolated `build.bat rpc` build compiled and linked the backend and RPC test binary; its filtered CTest run passed. The wrapper's final publication step returned non-zero because the already-running process held the default publication executable open.
- [x] `GTEST_FILTER='HighPcodeSimplifierTest.*:BackendServiceIntegrationTest.HighPcodeQueryExposesStructuredSsaForKnownFunction' ctest --test-dir build-edge-labels -R '^recode_runtime_rpc_tests$' --output-on-failure`: passed, 1/1 CTest target in 24.38 seconds.
- [x] `format.bat rpc`: passed, 23 files checked/formatted; only the three intended C++ files are changed.
- [x] `tidy.bat rpc --check`: passed; clang-tidy processed 1 file and skipped 22 MSVC module consumers.

### Unresolved Questions and Residual Risks

- [x] No unresolved implementation decision remains.
- [x] A backend executable built before this change will not emit `edgeOnlyValueIds`; the feature requires restarting with an updated native backend. The currently running backend prevented publishing to the default build directory.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs remain open; no remediation IDs are proposed.

---

## Self-Review Addendum: Register COPY Contraction and Infix Labels (2026-09-28 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: reviewed safe register-value edge eligibility, transparent COPY contraction immediately before RETURN, provenance rewriting, API documentation, and backend tests.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-28 UTC.
- [x] Reviewed diff: current uncommitted RPC changes against this worktree's HEAD.
- [x] Source inspection: [high_pcode_simplifier.cppm](high_pcode_simplifier.cppm), [backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm), and [API.md](API.md).
- [x] Test inspection: synthetic register/COPY/RETURN case, boundary matrix, existing loop/fan-out safety cases, and the real HighPcodeQueryExposesStructuredSsaForKnownFunction fixture.
- [x] Assumptions: COPY is a transparent same-width transport operation; RETURN remains a visible semantic node; all bypassed IDs and addresses remain on rewritten input provenance.
- [x] Validation status: focused RPC build and filtered CTest passed, RPC formatting passed, and the read-only tidy wrapper exited successfully.
- [x] Areas not inspected/executed: no full native-project suite or live viewer session was run.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Finding Remediation Status

- [x] No findings require remediation; no finding IDs are open.

### Verified Strengths

- [x] Unnamed register results are marked edge-only only when storage kind/space agree, the producer exactly outputs the value, uses are nonempty and consistent, and no source identity is attached.
- [x] Single-use COPY may bypass directly into RETURN, while PHI, casts, load/store, calls, and branch boundaries keep adjacent copies.
- [x] The focused synthetic case verifies the RAX label path and the bypassed COPY ID/address; the real graph integration case accepts both valid edge-only storage classes.

### Reviewed Areas With No Findings

- [x] Fan-out and shared copies remain explicit; the existing multi-consumer and loop-carried tests still pass.
- [x] Semantic operations stay in the simplified operation list; only the transparent COPY and its alias output are removed.
- [x] RPC docs distinguish edge-only unique temporaries and register-backed values and describe the RETURN exception.

### Validation Results

- [x] The filtered rpc build completed and its CTest target passed the 8 HighPcodeSimplifierTest cases plus HighPcodeQueryExposesStructuredSsaForKnownFunction in 24.28 seconds.
- [x] .\format.bat rpc passed for 23 files.
- [x] .\tidy.bat rpc --check passed; clang-tidy processed one file and skipped 22 MSVC module consumers, including the modified C++ module/test units.

### Unresolved Questions and Residual Risks

- [x] No unresolved simplification decision remains.
- [x] Other control, call, merge, cast, and memory boundary copies intentionally remain visible; widening contraction past those boundaries would need separate semantic evidence and tests.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs remain open; no remediation IDs are proposed.

## Self-Review Addendum: Persisted CFG and Conditional Branches (2026-09-29 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: Reviewed [`backend_service.cppm`](backend_service.cppm), [`API.md`](API.md), and [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm): persisted-graph fallback, typed branch edges, and instruction-to-block ownership.
- [x] Reviewed diff: working-tree changes against HEAD 4352aeb on branch main.
- [x] Reviewer and date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: direct decoded branch targets, valid fallthrough addresses, and persisted instruction facts define the CFG available to the viewer.
- [x] Source and regression-test inspection completed for the scope stated above.
- [x] Validation status recorded below.
- [x] Not inspected: no live user runtime RPC instance was discoverable, so the active VS Code process could not be queried; the checked-in PE fixture exercises the same backend path.
## Self-Review Addendum: Bitfield RPC and Projection (2026-09-29 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: parsing and serializing field bit ranges, integer-backed type validation, generated C++ header projection, and the existing type create/update RPC contract.
- [x] Reviewed diff: current uncommitted paired-worktree changes against HEAD; no commit was created.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: positive bitSize declares a structure bitfield; bitOffset is measured from the allocation unit’s least-significant bit; bitOffset plus bitSize must fit both field length and the native BitRange storage.
- [x] Source inspection: [backend_service.cppm](backend_service.cppm), [API.md](API.md), and [README.md](README.md).
- [x] Test inspection: [backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm), including create/get/edit, invalid overlap/range, regenerated header syntax/comments, and PE-backed decompilation.
- [x] Validation status: final full C++ build/test passed 56/56 CTest suites; focused RPC bitfield integration passed.
- [x] Areas not inspected/executed: no live VS Code host or external client session was run; the task explicitly excluded real frontend E2E.

### Findings by Severity

#### critical

- [x] No findings in this task diff.

#### high

- [x] No findings in this task diff.

#### medium

- [x] No findings in this task diff.

#### low

- [x] No findings in this task diff.

### Verified Strengths

- [x] The fixture function at 0x1400013A0 is split at the conditional branch fallthrough 0x1400013AF and taken target 0x1400013C3.
- [x] Function-state events retain block ownership and topology; projection replay and RPC return those facts.
- [x] The RPC response distinguishes taken and fallthrough edges and reports each instruction's actual owning block.

### Reviewed Areas With No Findings

- [x] Compatibility with older blockless function events is covered by canonical-flow reconstruction.
- [x] CFG facts are available before the optional legacy analysis pass and remain present after projection replay.
- [x] The generated Markdown changes only reflect newly visible block counts and CFG event fields.

### Validation Results

- [x] `RECODE_BUILD_DIR=C:\RE\re\build-cfg-verification .\build.bat all`: full build completed and all 56/56 CTest suites passed (CTest elapsed 349.07 seconds).
- [x] Focused core CFG/event tests passed 2/2; the RPC conditional-branch test passed 1/1; both focused integration scenarios passed 1/1 each.
- [x] `format.bat core`, `format.bat runtime`, `format.bat tests` and read-only `tidy.bat core --check`, `tidy.bat runtime --check`, `tidy.bat tests --check` completed. Clang-tidy skipped MSVC module consumers because it cannot read their `.ifc` imports.
- [x] `git diff --check` passed.

### Unresolved Questions

- [x] None blocking for the checked-in fixture and current event/runtime contracts.
- [x] Live-instance behavior remains unverified because runtime RPC discovery returned no live process.

### Residual Risks

- [x] A legacy event can be reconstructed only when its canonical instruction-flow records remain available; absence of both block facts and instructions leaves no graph to infer.

### Final Follow-up Decision

- [x] No critical, high, or medium finding from this diff requires remediation; unrelated historical findings already recorded elsewhere in this report were not reassessed.
- [x] No findings in this diff.

#### high
- [x] No findings in this diff.

#### medium
- [x] No findings in this diff.

#### low
- [x] No findings in this diff.

### Finding Remediation Status

- [x] No findings require remediation; no finding IDs are open.

### Verified Strengths and Reviewed Areas With No Findings

- [x] RPC type detail round-trips bitOffset/bitSize; field mutation retains stable IDs and regenerates declarations with a width and documented bit offset.
- [x] The parser accepts integer, boolean, enum, and integer-typedef backing types, follows typedef chains without cycling, and rejects ranges wider than the base type.
- [x] The shared data-type validator rejects bit ranges beyond field allocation length and bit overlap.
- [x] The full PE integration test creates a bitfield through RPC, assigns it to a function parameter, and observes a named field in generated decompiled source.
- [x] No new RPC route was added; the implementation reuses the existing type mutation and request-correlation path.
- [x] The generic JSON-RPC server span already records the RPC method and operation ID in [server.cppm](server.cppm#L147); this change adds no payload logging or per-field spans.

### Validation Results

- [x] Final .\build.bat rpc --gtest_filter=BackendServiceIntegrationTest.BitFieldTypesRoundTripAndRegenerateHeaders: passed; selected RPC test took 30.77 seconds.
- [x] Final .\build.bat all: passed 56/56 CTest suites, including the RPC suite in 324.43 seconds.
- [x] .\format.bat rpc: passed.
- [x] .\tidy.bat rpc --check: exited successfully but parsed 1/23 files and skipped module consumers using MSVC .ifc files.
- [x] git diff --check: passed.

### Unresolved Questions and Residual Risks

- [x] No RPC contract decision remains open. Union bitfields are deliberately rejected and reported as structure-only support.
- [x] Runtime RPC does not independently enforce a configured bitfield storage unit’s compiler ABI layout; it preserves explicit offsets and tests the native extraction path.

### Final Summary

- [x] Critical findings: 0.
- [x] High findings: 0.
- [x] Medium findings: 0.
- [x] Low findings: 0.

#### Critical/High/Medium Fix Plan

- [x] No critical, high, or medium findings remain; no remediation IDs are proposed.

#### Medium/Low Follow-up

- [x] No RPC follow-up is required for the implemented structure bitfield contract.

#### Validation Coverage

- [x] RPC model mutation, response serialization, header regeneration, invalid ranges, and real-PE decompiled member rendering were exercised.

#### Reviewer Sign-off

- [x] Review complete. No findings require another remediation pass.

## Self-Review Addendum: Real Bitfield Fixture Decompilation (2026-09-29 UTC)

### Review Metadata and Scope

- [x] **Scope confirmed:** the new RPC integration case and fixture-copy dependency in this module.
- [x] **Reviewed diff:** current task changes relative to the worktree `HEAD`; no commit was created.
- [x] **Date and reviewer:** 2026-09-29 UTC, Codex implementation self-review.
- [x] **Assumptions:** the test's RPC-created structure is the user-authored type contract; successful field access in decompiled source demonstrates its path through prototype assignment, header generation, and native decompilation.
- [x] **Source inspection:** [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm#L2744), [`tests/CMakeLists.txt`](tests/CMakeLists.txt#L16), and [`API.md`](API.md) inspected.
- [x] **Test inspection:** the test finds the real fixture export, creates a 32-bit structure with four ranges, creates and assigns its pointer type, reads the generated source/header, and checks all field names and widths.
- [x] **Validation status:** the focused bitfield RPC integration passed and the final full CTest run passed 56/56; exact commands are in [`../../tasks/2026-09-29_20-45-57_bitfield-integration-fixture.md`](../../tasks/2026-09-29_20-45-57_bitfield-integration-fixture.md).
- [x] **Areas not exercised:** no live VS Code frontend session was run; frontend real E2E was explicitly excluded. The RPC test invokes the backend integration service against the compiled PE.

### Findings by Severity

#### Critical

- [x] No findings in this task diff.

#### High

- [x] No findings in this task diff.

#### Medium

- [x] No findings in this task diff.

#### Low

- [x] No findings in this task diff.

### Finding Remediation Status

- [x] No findings from this addendum require remediation.

### Verified Strengths

- [x] The RPC case uses the compiler-produced mutator instead of synthetic instruction bytes.
- [x] The assigned prototype gives the function parameter a pointer to the RPC-created structure, so the generated code's `flags->field` expressions depend on the user type.
- [x] Header assertions verify all four rendered bitfield widths, while decompiled-source assertions verify every field name is used.
- [x] `LINK_DEPENDS` ensures edits to the checked-in fixture executable relink the test target and refresh its copied fixture.

### Reviewed Areas With No Findings

- [x] RPC type and prototype request construction in the new test.
- [x] Generated header and source assertions.
- [x] Test fixture relink dependency.

### Validation Results

- [x] `build.bat rpc --gtest_filter=BackendServiceIntegrationTest.BitFieldPointerTypeRendersFixtureReadsAndWrites`: passed.
- [x] Final `build.bat all`: passed 56/56 CTest entries, including the RPC suite.
- [x] `format.bat rpc` and `tidy.bat rpc --check`: passed; tidy analyzed one file and skipped MSVC module consumers.
- [x] `git diff --check`: passed.

### Unresolved Questions and Residual Risks

- [x] No RPC-specific contract question remains open for this integration case.
- [x] The assertions prove type propagation and readable source shape; they do not execute the native fixture mutator against sample packet values.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation from this review addendum.

## Self-Review Addendum: PacketControlFlags RPC Integration (2026-09-29 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: `BitFieldPointerTypeRendersFixtureReadsAndWrites` assertions and type-file binding in the uncommitted diff against base `5d83081`.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: `types/player.h` is the intended generated header path for this fixture; the fixture's pointer prototype uses the created four-field bitfield.
- [x] Source inspected: [backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm), including type creation, prototype assignment, source regeneration, and header assertions.
- [x] Test inspection: all four named bitfield member accesses and the incorrect dot form are checked.
- [x] Validation status: focused real RPC integration test passed after rebuilding the test binary.
- [x] Areas not inspected: the frontend's real E2E flow was not run by request; the live ready instance was no longer discoverable after build/test.

### Findings by Severity

#### critical

- [x] No findings in this diff.

#### high

- [x] No findings in this diff.

#### medium

- [x] No findings in this diff.

#### low

- [x] No findings in this diff.

### Finding Remediation Status

- [x] No finding IDs are open in this diff.

### Verified Strengths and Reviewed Areas With No Findings

- [x] The test creates the exact `PacketControlFlags` layout at `types/player.h` and assigns it to the compiled fixture mutator through runtime service RPC.
- [x] Generated decompiled source must contain `flags->enabled`, `flags->mode`, `flags->retry_count`, and `flags->payload_class`, and must not contain `flags.payload_class`.
- [x] Generated header assertions confirm the 1/3/4/8-bit widths.

### Validation Results

- [x] `build.bat rpc --gtest_filter=BackendServiceIntegrationTest.BitFieldPointerTypeRendersFixtureReadsAndWrites`: passed; 1/1 CTest target, 39.80 seconds CTest time.
- [x] `format.bat rpc`: passed for 23 files.
- [x] `tidy.bat rpc --check`: exited 0; 1 translation unit analyzed and 22 MSVC module consumers skipped.
- [x] `git diff --check`: passed.

### Unresolved Questions and Residual Risks

- [x] No question blocks the RPC regression test.
- [x] The RPC-created `recode/types/player.h` was verified in the live ready session. That temporary source directory was removed when the session ended; the current `rpc-agent discover` reports no live instance. The integration test now recreates and verifies the same path for repeatable validation.
- [x] The user can repeat type creation in the next `dev:extension:real:ready` session; no frontend E2E was executed.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.

## Inline Bitfield Width Editing Self-Review (2026-09-30)

### Review Record

- [x] Scope confirmed: exact generated-source width ranges, `source/setBitFieldSize`, RPC write/source-change classification, API documentation, and the backend integration tests.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-30 UTC.
- [x] Reviewed diff: current uncommitted changes relative to this worktree's `HEAD` in [`backend_service.cppm`](backend_service.cppm), [`server.cppm`](server.cppm), [`API.md`](API.md), and [`tests/rpc_tests.cppm`](tests/rpc_tests.cppm) / [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm).
- [x] Assumptions: canonical type descriptors are authoritative; width edits must preserve field identity and commit through the existing type/file event batch; source tokens use zero-based half-open ranges.
- [x] Source inspection: method routing, width-token projection and resolution, width validation, layout validation, type-file regeneration, and generic RPC telemetry/write completion were inspected.
- [x] Test inspection: cursor-range and symbol-resolution coverage, successful RPC mutation and regenerated-header checks, invalid widths/ordinary fields/overlaps, and method classification tests were inspected.
- [x] Validation status: module-focused checks and the complete C++ repository build/test pass passed; one transient file-lock link failure cleared on retry.
- [x] Areas not inspected/executed: no live real-backend VS Code host was available for interactive UI use; the frontend Extension Host test uses the mock RPC backend.

### Findings by Severity

#### critical

- [x] No findings in this diff.

#### high

- [x] No findings in this diff.

#### medium

- [x] No findings in this diff.

#### low

- [x] No findings in this diff.

### Verified Strengths

- The width range is separate from the field-name range and retains the stable field ID.
- Width changes validate both integer storage capacity and the complete structure layout before committing, so neighboring bit ranges cannot overlap.
- The source mutation reuses the existing type-file binding and RPC completion behavior, allowing generated headers and consumers to refresh through established paths.

### Reviewed Areas with No Findings

- `source/resolveSymbol` returns the current width only on the exact width digits.
- `source/setBitFieldSize` is included in the write and source-change method registries.
- `API.md` documents the request, source-map target, and rejection conditions.

### Validation Results

- [x] Focused RPC build/test with four selected cases passed after the final assertion correction.
- [x] Full `build.bat rpc` passed; CTest reported the RPC test target passed in 304.20 seconds.
- [x] `format.bat rpc` passed.
- [x] `tidy.bat rpc --check` exited successfully; clang-tidy parsed 1 file and skipped 22 MSVC `.ifc` module consumers, including the changed module interface.
- [x] `build.bat all` passed: 56/56 CTest targets in 327.23 seconds.

### Unresolved Questions and Residual Risks

- [x] No confirmed critical, high, or medium defect remains in the reviewed diff.
- [x] Clang-tidy could not parse the MSVC module consumers in this environment; native compilation and tests cover the changed C++ behavior.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.

## Self-Review Addendum: TTD Step RPC (2026-09-30 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: trace over/out dispatch and telemetry in [debugger_sessions.cppm](debugger_sessions.cppm), logical trace breakpoint accounting in the same file, the public action documentation in [API.md](API.md), and real-trace coverage in [backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm).
- [x] Reviewer/date: Codex implementation self-review, 2026-09-30 UTC.
- [x] Reviewed diff: current task worktree changes relative to HEAD.
- [x] Assumption: the frontend sends the currently selected trace thread via the existing thread-selection RPC before an over/out request; backend session state remains authoritative.
- [x] Source inspection: checked action validation for live and trace sessions, count handling, step results, trace-breakpoint hit/one-shot bookkeeping, locking, and sanitized span attributes.
- [x] Test inspection: reviewed the new RPC integration test, which opens a real .run trace, hits exported compute_value, steps out, reverses to its CALL, and steps over.
- [x] Validation status: final build.bat ttd_all passed all 56/56 CTest targets, including recode_runtime_rpc_tests (300.24 seconds); tidy.bat rpc --check exited 0.
- [x] Areas not inspected/executed: live debugger DAP calls were not repeated in this task; frontend E2E was intentionally skipped. The frontend unit tests cover action routing.

### Findings by Severity

#### critical

- [x] No findings in this diff.

#### high

- [x] No findings in this diff.

#### medium

- [x] No findings in this diff.

#### low

- [x] No findings in this diff.

### Verified Strengths

- [x] Trace over and out do not consume the user-supplied raw-step count; counted into, forward, and back retain bounded count validation.
- [x] The RPC translates a private step-completion watchpoint into completed, while a matching enabled logical breakpoint becomes watchpoint and is counted/retired according to its one-shot policy.
- [x] Telemetry records the action, executed-step count, and bounded stop-reason category without storing request payloads.
- [x] The RPC integration test exercises the native replay provider instead of mocking its return-address behavior.

### Reviewed Areas With No Findings

- [x] [debugger_sessions.cppm](debugger_sessions.cppm): trace step dispatch, telemetry, and breakpoint hit accounting.
- [x] [API.md](API.md): documented actions and return semantics.
- [x] [backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm): actual TTD replay assertions.

### Validation Results

- [x] Focused build.bat rpc --gtest_filter=BackendServiceIntegrationTest.RecordedTraceRpcStepOverAndOutStayAtCallerBoundaries passed against the generated .run fixture.
- [x] Final cmd /c "build.bat ttd_all" passed all 56/56 CTest targets; the RPC target passed in 300.24 seconds.
- [x] cmd /c "tidy.bat rpc --check" exited 0; clang-tidy processed one file and skipped module consumers requiring MSVC .ifc imports.
- [x] git diff --check passed.

### Unresolved Questions

- [x] None blocking for the RPC action contract and the covered recorded-trace workflow.

### Residual Risks

- [x] Logical breakpoints are recognized after the call-aware operation reaches its completion address. A breakpoint encountered inside a callee is not intended to interrupt Step Over unless the TTD replay callback itself reports it as an event.
- [x] Live action behavior is dispatched through existing live session methods and is compiled in the full suite, but this task's new real-trace RPC scenario targets recorded sessions.

### Remediation Tracking and Final Follow-up Decision

- [x] No critical, high, medium, or low finding IDs are open from this task diff.
- [x] No source remediation is proposed for this review.


---

# Task-Specific Review: Runtime RPC Backend and Projection (2026-09-30)

- Reviewer: Codex agent (/root).
- Scope: uncommitted redesign diff on branch re/type-editors-redesign-20260930, reviewed against its base; paired frontend branch re-vscode/type-editors-redesign-20260930.
- Assumptions: existing model, projection, revision, event and RPC ownership remain canonical; C++ projection is validated against configured MSVC x64 only.

## Review Checklist

- [x] Scope confirmed for this module.
- [x] Source inspection completed: [backend_service.cppm](backend_service.cppm), [API](API.md), [README](README.md), [RPC integration tests](tests/backend_service_integration_tests.cppm)
- [x] Relevant tests inspected: RPC validation, layout code generation, prototype updates, storage reporting, and API/documentation updates were inspected.
- [x] Validation status reviewed and recorded below.
- [x] Finding remediation status recorded; no confirmed defect found in this module's task diff.
- [x] Final follow-up decision recorded.

## Findings

### critical

No findings.

### high

No findings.

### medium

No findings.

### low

No findings.

## Verified Strengths

- [x] API rejects contradictory layouts before mutation and reports computed size/storage where available.
- [x] Generated aggregate headers represent explicit gaps and declared extent, with size/alignment/ordinary-field-offset assertions.
- [x] Reordered parameters do not retain stale ABI locations; the API emits only backend-reported storage.
- [x] Generated arrays, nested declarations, bitfields and unions were compiled and checked against MSVC x64.

## Reviewed Areas with No Findings

RPC validation, layout code generation, prototype updates, storage reporting, and API/documentation updates were inspected.

## Validation Results

Final cmd /c build.bat all passed 56/56 CTest targets in 502.54 s. Core/RPC formatters passed. cmd /c tidy.bat rpc --check exited 0, processed one translation unit, and skipped 22 MSVC IFC module consumers.

## Unresolved Questions

- None blocking the reviewed scope. Generator evidence is for the supported MSVC x64 configuration only. Arbitrary user-defined ABI storage is not accepted by the current native API and remains unavailable in the UI.

## Areas Not Inspected

- No modified file within the listed module scope was deferred; unrelated files and behavior outside this task diff were not reviewed.

## Residual Risks

- Only Windows MSVC x64 was available for generated layout compile/runtime validation.
- Enum storage remains signed 64-bit; unsigned 64-bit values above INT64_MAX are outside the existing persisted model.

## Remediation Tracking and Final Follow-up Decision

- [x] No critical, high, medium, or low finding IDs are open from this task diff.
- [x] No source remediation is proposed for this review.

## Follow-up Review: Type Mutation Validation Gate (2026-09-30 UTC)

### Review Record

- [x] Scope confirmed: inspected the existing RPC validation path for type create/update and the existing bit-field update path while assessing whether this UX task needed backend changes.
- [x] Reviewer: Codex implementation self-review.
- [x] Reviewed diff: read-only inspection of [`backend_service.cppm`](backend_service.cppm); this task made no backend source changes.
- [x] Assumptions: parsed descriptors are the authoritative values passed to create/update; `core::validate_data_type_layout` remains the common consistency contract.
- [x] Source inspection: `parse_type_descriptor` invokes layout validation before return at `backend_service.cppm:6412`; type create/update both use this parser at `:6539` and `:6570`; the bit-field mutation path validates before persistence at `:5424`.
- [x] Test inspection: relevant layout cases in [`data_type_tests.cppm`](../../core/tests/data_type_tests.cppm) were reviewed.
- [x] Validation status: no backend code was changed, so no native build/test command was run for this frontend-focused follow-up.
- [x] Areas not inspected: unrelated RPCs and error mapping outside type descriptor validation.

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

- [x] Invalid type layouts are rejected before the create/update persistence path through the shared validator.
- [x] Field bit ranges and bit-field edits are checked before the edited type is committed.
- [x] The validation errors flow through the existing RPC invalid-parameter error path, allowing the UI to report a rejected mutation.

### Reviewed Areas With No Findings

- [x] Descriptor validation in [`parse_type_descriptor`](backend_service.cppm#L6412).
- [x] Type mutation handlers [`type_create`](backend_service.cppm#L6539) and [`type_update`](backend_service.cppm#L6570).
- [x] Bit-field mutation validation in [`backend_service.cppm`](backend_service.cppm#L5424).

### Validation Results

- [x] Read-only source inspection confirmed the shared validation gate and existing tests; no C++ source or test was modified.
- [x] Native backend build and tests were not run because this task introduced no backend changes.

### Unresolved Questions

- [x] No backend validation question blocks the requested UI behavior.

### Residual Risks

- [x] This review only covers the existing type validation boundary; unrelated RPC behavior was not audited.

### Remediation Tracking and Final Follow-up Decision

- [x] No critical, high, or medium finding IDs are open from this review.
- [x] No low finding requires remediation.
- [x] No backend source remediation is proposed for this task.

## Implementation Self-Review — Analyzer Fixture Type Seeding (2026-09-30 UTC)

### Review Record

- [x] Scope confirmed: fresh-project type seeding and file bindings in [`backend_service.cppm`](backend_service.cppm), fixture layout and assignment coverage in [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm), and behavior documentation in [`README.md`](README.md).
- [x] Reviewed diff: branch `re/integration-analyzer-types`, changes relative to `b2bee75`.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-30 UTC.
- [x] Assumptions: the `dev:extension:real:ready` flow creates a fresh project; the fixture ABI is MSVC x64; current canonical data types represent class layouts as fields but do not model methods or inheritance.
- [x] Source inspection: reviewed `BackendService::ensure_builtin_type_projection`, its type/file upserts, comments, generated file ownership, and changes to the existing packet-control test.
- [x] Test inspection: reviewed `AnalyzerFixtureStructuresAreSeededAndAssignable` and `BitFieldPointerTypeRendersFixtureReadsAndWrites`; both selected cases passed.
- [x] Validation status: focused RPC build/test, format, tidy check, real-ready startup, read-only RPC inspection, generated-header inspection, and diff checks passed.
- [x] Areas not inspected: the TypePicker was not visually inspected. Existing persisted projects were not migrated or mutated; the seed intentionally applies only to projects with no saved data types.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Finding Remediation Status

- [x] No finding IDs are open.

### Verified Strengths

- [x] The nine struct/class declarations in the compiled analyzer fixture are represented in the generated fixture header; `EnginePlayer` is used for `engine::Player` to avoid colliding with the existing sample `Player` declaration.
- [x] Field offsets, sizes, alignments, vtable pointers, and flattened inherited members match the MSVC x64 fixture layout recorded in the RPC descriptors.
- [x] `PacketControlFlags` belongs to `type-file.test_analyzers_integration`, while `types/player.h` remains bound and generated for the existing Player types.
- [x] Pointer descriptors are selectable through the type summary; the isolated RPC test assigns `EntityPointer` to `update_entity_pointer` and verifies the generated prototype includes the new type header.
- [x] The live real-ready backend reported the expected ready project and generated file bindings; direct inspection showed all requested declarations in `types/test_analyzers_integration.h` and retained declarations in `types/player.h`.

### Reviewed Areas With No Findings

- [x] [`backend_service.cppm`](backend_service.cppm): fresh-project data type and type-file seeding, with existing project primitive migration left intact.
- [x] [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm): ABI descriptor checks, file ownership, generated headers, and parameter assignment.
- [x] [`README.md`](README.md): documented flattened class representation and fresh-project scope.

### Validation Results

- [x] `format.bat rpc` passed; 23 files formatted.
- [x] `build.bat rpc --gtest_filter=BackendServiceIntegrationTest.AnalyzerFixtureStructuresAreSeededAndAssignable:BackendServiceIntegrationTest.BitFieldPointerTypeRendersFixtureReadsAndWrites` passed; the RPC CTest target passed with the two selected cases.
- [x] `tidy.bat rpc --check` exited 0; one translation unit was analyzed, and 22 MSVC module consumers were skipped because clang-tidy cannot parse `.ifc` files.
- [x] `pnpm run dev:extension:real:ready` passed and launched the paired worktree's real Extension Development Host; `project/status`, `type/file/list`, `types/get`, and `source/tree` returned the expected data.
- [x] `git diff --check` passed in the backend and frontend worktrees.

### Unresolved Questions

- [x] No implementation question blocks the fresh real-ready workflow.

### Residual Risks

- [x] Existing projects with persisted types do not receive this fixture seed retroactively; this matches the fresh-project ready launcher and is documented in [`README.md`](README.md).
- [x] C++ methods and formal inheritance are not represented by the current type descriptor. The generated structs are data-only views with inherited fields flattened at their verified offsets; this limitation is intentional and documented.
- [x] The new `EnginePlayer` name differs from the fixture-qualified spelling `engine::Player` because generated type headers do not emit namespaces and an existing `Player` type occupies that name.

### Final Follow-up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.

---

# RPC Backend Refactor Review

## Review Scope

- [x] Scope confirmed: working-tree diff against `HEAD` on 2026-10-01 for `BackendService`, JSON adaptation, server method metadata integration, debugger session DTO call sites, RPC CMake/dependency wiring, and API/package documentation.
- [x] Reviewer: Codex. Assumptions: existing JSON-RPC wire shapes, direct dispatch behavior, notification side effects, and the request serialization boundary are compatibility contracts.
- [x] Sources inspected: [`backend_service.cppm`](backend_service.cppm), [`json.cppm`](json.cppm), [`server.cppm`](server.cppm), [`debugger_sessions.cppm`](debugger_sessions.cppm), [`CMakeLists.txt`](CMakeLists.txt), [`API.md`](API.md), and [`README.md`](README.md). Extracted packages and tests have module-local reports beside their sources.
- [x] Tests inspected: [`tests/rpc_tests.cppm`](tests/rpc_tests.cppm) and [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm).
- [x] Validation status: final full build/test and tidy retry passed; C++ module consumers are skipped by the tidy wrapper.
- [x] Areas not inspected: frontend implementation internals; only its method-contract inventory was compared.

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

- [x] Dispatch remains serialized across service state, and direct method metadata coverage is tested against dispatcher names.
- [x] The SAX parser builds the existing `JsonValue` representation, checks duplicate keys before insertion, and retains the current serializer.
- [x] Shared errors remain source-compatible through the existing server export, and parse failures retain the JSON-RPC error boundary.
- [x] CMake makes `nlohmann-json` an explicit vcpkg dependency and links it to the RPC target.

## Reviewed Areas With No Findings

- [x] Changed wire conversions, notification classification, generated-source repository call sites, and error propagation showed no defect in the final full-suite run.
- [x] README/API notes and module registrations match the implemented extraction scope.

## Validation Results

- [x] `build.bat all --test` passed all 56/56 CTest entries; full RPC CTest entry passed in 387.75 s. Log: [`../../build/refactor_all_test.log`](../../build/refactor_all_test.log).
- [x] `tidy.bat runtime --check` exited 0, processing 1 translation unit and skipping 140 MSVC module consumers. Log: [`../../build/refactor_tidy_retry.log`](../../build/refactor_tidy_retry.log).
- [x] `git diff --check` passed.

## Unresolved Questions

- [ ] Endpoint-group extraction, complete API parameter/result/error audit, and source-map/tree ownership remain explicit unchecked plan items in [`../../REFACTOR.md`](../../REFACTOR.md); these are follow-up scope rather than review blockers.

## Residual Risks

- [x] The request handler and many endpoint bodies remain large; this tranche establishes supporting ownership seams but does not complete the refactor roadmap.
- [x] `clang-tidy` cannot parse the MSVC `.ifc` module consumers in this configuration, so successful compilation and runtime tests provide the primary coverage for those files.

## Follow-up Decision

- [x] No critical, high, or medium finding IDs require remediation. Continue with the remaining endpoint and source ownership items.

## Phase 2 Self-Review Addendum (2026-10-01)

### Review Scope and Assumptions

- [x] Scope confirmed: phase-2 RPC diff against `HEAD`, including [backend_service.cppm](backend_service.cppm), [http_server.cppm](http_server.cppm), [CMakeLists.txt](CMakeLists.txt), [README.md](README.md), plus child source, debugger, HTTP, and test reports.
- [x] Reviewer/date: Codex implementation self-review, 2026-10-01.
- [x] Assumption: direct method names, lock serialization, JSON-RPC result/error shapes, notification classification, and HTTP discovery/authentication contracts remain stable.
- [x] Source and tests inspected: project dispatch adapter; HTTP parser/listener call sites; [tests/rpc_tests.cppm](tests/rpc_tests.cppm), [tests/project_endpoint_tests.cppm](tests/project_endpoint_tests.cppm), [tests/debugger_pcode_tests.cppm](tests/debugger_pcode_tests.cppm), and relevant generated-source integration cases.
- [x] Validation: clean full build/test passed 56/56; project endpoint filter passed 3 cases; tidy and diff checks passed.
- [x] Not inspected: frontend internals and direct rpc-agent process interoperability were not revalidated in this phase. Child module details are recorded in [service/REVIEW_REPORT.md](service/REVIEW_REPORT.md), [service/source/REVIEW_REPORT.md](service/source/REVIEW_REPORT.md), [debugger/REVIEW_REPORT.md](debugger/REVIEW_REPORT.md), and [http/REVIEW_REPORT.md](http/REVIEW_REPORT.md).

### Findings by Severity

#### critical

- [x] No findings; no remediation items.

#### high

- [x] No findings; no remediation items.

#### medium

- [x] No findings; no remediation items.

#### low

- [x] No findings; no remediation items.

### Verified Strengths and Reviewed Areas

- [x] Project lifecycle/workspace mapping uses a narrow snapshot and callbacks while project resources remain owned by BackendService.
- [x] Source-map DTO assembly and generated-tree reconciliation are separated from the composition root; source text/decompiler construction and address/symbol resolution are explicitly retained there.
- [x] Replay-only debugger operations now have a dedicated service while the registry retains synchronized session state and worker lifecycle.
- [x] HTTP parsing and token comparison are pure helpers with focused bounds/framing tests.

### Validation Results, Questions, and Residual Risks

- [x] `build.bat all --clean --test`: 56/56 passed; total CTest time 381.06 seconds; wrapper 521.48 seconds.
- [x] `tidy.bat runtime --check`: exit 0; 1 translation unit analyzed, 162 module consumers skipped because MSVC `.ifc` files are unsupported.
- [x] `git diff --check`: passed with line-ending notices only.
- [ ] Remaining endpoint groups, live debugger/breakpoint ownership, full API parameter/result audit, and direct HTTP-agent interoperability remain roadmap work in [../../REFACTOR.md](../../REFACTOR.md).

### Final Follow-up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.
