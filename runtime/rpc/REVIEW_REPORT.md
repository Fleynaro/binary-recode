# RPC Integration Worktree Review

## Scope And Method

- [x] Review date: 2026-09-22.
- [x] Reviewer: Kilo Code, independent code review.
- [x] Reviewed worktree only: `C:\Users\Fleynaro\Desktop\GTA-5-Android\recode\worktrees\rpc-integration-tests\binary-recode`.
- [x] Reviewed the original staged diff against `HEAD` (`4b95b09`, merge commit `refactor-decompiler-tests-into-shared-module`) and the post-review remediation diff.
- [x] Reviewed `runtime/rpc/backend_service.cppm`, `runtime/rpc/tests/backend_service_integration_tests.cppm`, `runtime/rpc/tests/CMakeLists.txt`, `runtime/rpc/README.md`, `runtime/rpc/main.cpp`, `runtime/rpc/server.cppm`, `runtime/rpc/transport.cppm`, and the existing RPC tests.
- [x] Reviewed the referenced `BACKEND_FRONTEND_INTEGRATION_PLAN.md`, `DATA_TYPE_EDITOR_IMPLEMENTATION_PLAN.md`, `DECOMPILER_SOURCE_MAPPING_IMPLEMENTATION_PLAN.md`, frontend `BACKEND_INTEGRATION.md`, shared TypeScript contracts, real E2E tests, and the real E2E runner in the linked frontend checkout.
- [x] The initial review did not modify source. The follow-up remediation changed the reviewed backend, RPC tests, CMake, README, and paired real-E2E runner files.

### Assumptions

- The staged diff is the candidate change under review; pre-existing code is reported only where it directly violates the reviewed RPC contract or makes the new integration gate misleading.
- The frontend checkout resolved by `scripts/show_project_paths.bat` is the intended paired checkout: `../../binary-recode-vscode` relative to this module.
- The integration plans and `BACKEND_INTEGRATION.md` are authoritative for observable behavior, including executable-level RPC coverage, source navigation, marker isolation, and search categories.
- Review execution was performed on Windows with the repository's prescribed MSVC/vcpkg build wrapper.

### Inaccessible Areas And Limitations

- [x] No requested source file was inaccessible.
- [ ] Frontend real E2E was not launched; frontend behavior was assessed by source inspection and contract tracing.
- [x] Post-remediation full-project build, clang-format, and clang-tidy were run; the clean short-path full build passed all 57 tests and tidy completed without diagnostics.
- [ ] No Ghidra comparison script was needed for the identified RPC and test-harness findings; `GHIDRA_INSTALL_DIR` and `GHIDRA_SOURCE_DIR` were present and valid.

## Validation Performed

- [x] `git status --short`, `git diff --cached --stat`, `git diff --cached --name-status`, and `git diff --cached --check` completed after remediation. The scope includes the RPC backend, integration module/CMake/README, this report, and paired real-E2E runner assertions.
- [x] `GHIDRA_INSTALL_DIR` and `GHIDRA_SOURCE_DIR` were verified to exist. `VCPKG_ROOT` was verified to exist.
- [x] `build.bat rpc` configured and built `recode-backend` and `recode_runtime_rpc_tests`; its CTest invocation passed 18 GoogleTest cases (14 real-backend cases plus 4 baseline RPC cases).
- [x] A clean short-path `build.bat all --clean` rebuilt the backend module cache and passed all 57 registered CTest tests, including `recode_runtime_rpc_tests`.
- [x] CTest registration inspection showed the RPC test target registered in the 57-test configured project.
- [x] After remediation, the produced executable was run directly after the build wrapper exited; `BackendServiceIntegrationTest.ProductionBackendFramesRequests` passed with the stable copied fixture/backend paths.
- [x] `--gtest_filter=BackendServiceIntegrationTest.* --gtest_shuffle --gtest_random_seed=20260922` passed all 14 real-backend tests. Close/reopen uses a fresh temporary project root when shuffle requires recovery.
- [x] Focused CTest and direct runs removed all temporary project roots; teardown now reports removal errors instead of ignoring them.
- [x] Frontend changed E2E files pass Prettier. Workspace `pnpm typecheck` remains blocked by the pre-existing contracts workspace build/linkage and unrelated baseline type errors; the command was not green.

## Route Coverage Assessment

Every dispatch name in `runtime/rpc/backend_service.cppm:33-126` is called at least once by the staged tests, but route invocation is not equivalent to contract coverage.

| Area | Direct route coverage | Important gaps or weak assertions |
|---|---|---|
| Lifecycle and readiness | All lifecycle routes, including no-project errors, are invoked | Descriptor failure rollback and process restart/recovery remain untested |
| Analysis | Catalog and start are invoked, including empty and unsupported IDs | `pe-load`, duplicate IDs, settings validation, failure recovery, cancellation, and selected-subset semantics are absent |
| Functions, CFG, instructions, decompiler | All routes are invoked | Assertions mostly check non-empty fields; CFG edge kinds, ownership, exact operands, versions, bounds, and deletion contract are not proved |
| Listing and markers | All listing, marker, and settings routes are invoked | Logical ordering, data rows, XRefs, off-window edge semantics, marker attachment to rows, and invalid ownership remain lightly asserted |
| Generated source and maps | Tree, map, resolve, all source mutation routes are invoked | Failed mutation notifications and full parameter-range matrix remain untested |
| Data types and files | All type and type-file routes are invoked | Full file metadata and restart/replay remain untested; shuffled order and duplicate ownership are covered |
| Search | Global and delete are invoked for functions, projected data strings, types, fields, bookmarks, breakpoints, invalid filter, and empty query | Native string results depend on data-symbol projection; the `types` filter's field leakage is not detected |
| Framed RPC | In-memory Server and production executable framing are exercised | Production notification sequencing remains covered only in-process because Server dispatch is concurrent |

## Findings

### Critical

No findings.

### High

#### HIGH-001: Fixture path is compiled with a transient SUBST drive

- [x] Remediation complete: CMake copies the checked-in fixture to a stable build-local path and the test executable was run successfully after the wrapper exited.
- Severity: high.
- Source reference: `runtime/rpc/tests/CMakeLists.txt:11-13`; `runtime/rpc/tests/backend_service_integration_tests.cppm:80-91`.
- Affected component: real-backend native integration test fixture discovery.
- Technical evidence: CMake embeds `CMAKE_SOURCE_DIR` in `RECODE_RUNTIME_RPC_FIXTURE_DIR`. The repository `build.bat` short-path logic configures through a temporary `R:` substitution and removes that mapping before returning. The resulting test binary therefore contains `R:/services/analyzers/tests/data/test_analyzers_integration.exe`.
- Expected behavior: the configured test executable must locate the checked-in fixture when invoked by CTest, an IDE, or a later direct invocation after the build wrapper exits.
- Actual behavior: `build.bat rpc` passes only because CTest runs while `R:` is mapped. A direct rerun of the produced executable after the wrapper exited failed all 13 real-fixture tests with `Real RPC fixture is missing: R:/services\\analyzers\\tests\\data\\test_analyzers_integration.exe`.
- Impact: the new integration gate is not reproducible outside the wrapper's narrow process lifetime. CI reruns, IDE test discovery, and ordinary `ctest --test-dir` use report fixture failures despite a successful build.
- Reproduction: run `build.bat rpc`; then run `C:\Users\Fleynaro\AppData\Local\Temp\recode-build-R\runtime\rpc\tests\recode_runtime_rpc_tests.exe` after `build.bat` returns. The real fixture suite fails before any RPC assertion.
- Root cause: a source-root absolute path is captured at configure time without accounting for the build wrapper's `subst`/`subst /D` lifecycle.
- Recommended fix: pass a stable physical source path, copy or expose the fixture through a stable test-time location, or resolve the fixture through CTest configuration/environment without embedding the temporary drive. Validate the path immediately before test setup and fail with a remediation diagnostic.
- Regression risks: path quoting, spaces, and source-tree relocation must remain supported on Windows; the fix must not silently fall back to a different fixture.
- Relevant validation: `build.bat rpc` passed under the mapped drive; the post-wrapper direct invocation failed as described above.

#### HIGH-002: Project close leaves generated files and process-local state attached to the next project

- [x] Remediation complete: close removes the backend-owned generated root, clears markers/caches/rename state, and the integration test asserts filesystem and in-memory reset.
- Severity: high.
- Source reference: `runtime/rpc/backend_service.cppm:497-510` (`close_project`); project-scoped members at `runtime/rpc/backend_service.cppm:3661-3672`; close test at `runtime/rpc/tests/backend_service_integration_tests.cppm:856-862`.
- Affected component: project lifecycle, generated-source ownership, marker isolation, and cache correctness.
- Technical evidence: `close_project` closes and clears the facade, model vectors, descriptor, image ID, and `analyzed_`, but does not remove `ghidra` files and does not clear `bookmarks_`, `breakpoints_`, `source_artifacts_`, `function_renames_`, `variable_renames_`, `parameter_symbol_names_`, or `source_revision_`. `listing_bookmarks` and `listing_breakpoints` return their arrays without checking that a project is open.
- Expected behavior: `project/close` removes or invalidates generated output and a subsequent project starts with no markers, stale source artifacts, or rename metadata from the previous project. The contract explicitly requires close to remove/invalidate generated output.
- Actual behavior: readonly generated files remain on disk after `project/close`; marker arrays and caches remain process-local and can be returned or reused after close/reopen. A project with matching entity IDs can receive a prior project's renamed source artifact.
- Impact: cross-project data leakage, stale editor files, incorrect marker display, and source-map/decompilation results from a prior image. This also makes the backend unsafe for the frontend's project-switch lifecycle.
- Reproduction: create a project, create a bookmark or breakpoint, generate source, call `project/close`, then call `listing/bookmarks` or `listing/breakpoints` and inspect the generated root. Reopen a project with matching IDs and request `source/map` or `source/tree`.
- Root cause: lifecycle cleanup handles only canonical in-memory analysis vectors and assumes the external test teardown will remove generated files; process-local presentation and artifact maps were not included in the close invariant.
- Recommended fix: clear every project-scoped marker, rename, symbol-name, and artifact cache; make generated-root cleanup writable/atomic and surface failures; publish the required invalidation/removed-file state before returning close success. Preserve only settings that are intentionally extension-persisted.
- Regression risks: cleanup must be restricted to backend-owned generated paths and must not delete user files; reopening the same project must not lose durable canonical state.
- Relevant validation: the staged close test checks only `state`, `analysisStatus`, and `imageId`, so it passes without detecting any of these failures.

#### HIGH-003: Valid search filters silently return incomplete results

- [x] Remediation complete for the native projection: search now returns data-string symbols when present, live bookmarks/breakpoints, and supports marker deletion; tests cover marker search/delete and valid filters. Native string discovery remains limited to projected data symbols.
- Severity: high.
- Source reference: `runtime/rpc/backend_service.cppm:3444-3568` (`search_global`); filter vocabulary at `runtime/rpc/backend_service.cppm:3449-3452`.
- Affected component: global search contract and real frontend search categories.
- Technical evidence: the handler accepts all seven public filters, but its implementation emits only projected functions/symbols and types/fields. There is no strings, bookmarks, or breakpoints search branch. The handler still returns `{isComplete:true}` for those valid filters. The paired mock contains concrete records for these categories, and the TypeScript contract exposes them as required result kinds.
- Expected behavior: `strings`, `bookmarks`, and `breakpoints` searches return matching backend-owned entities with stable IDs and valid listing navigation, as required by `BACKEND_INTEGRATION.md:451-515` and `BACKEND_FRONTEND_INTEGRATION_PLAN.md:620-645`.
- Actual behavior: after creating a marker, `search/global` with `filter:"bookmarks"` or `filter:"breakpoints"` returns an empty successful response; `strings` always has no native index in this handler. `all` is also incomplete.
- Impact: supported Global Search categories appear empty against the real backend, and users cannot navigate to real marker/string entities. The empty result is a false success that prevents frontend fallback or diagnostics.
- Reproduction: after `listing/bookmark/create` or `listing/breakpoint/set`, call `search/global` with a matching query and the corresponding filter. The result array is empty and `isComplete` is true.
- Root cause: the search implementation was extended with filter validation but not with the canonical string/marker indexes required by the integration plan.
- Recommended fix: add canonical search records for strings, bookmarks, and breakpoints, update them on analysis/marker mutations, and test each filter plus `all`; if a capability is intentionally unavailable, reject it explicitly with a documented domain error.
- Regression risks: marker IDs and addresses must remain stable and search ordering must remain deterministic across mutations and analysis revisions.
- Relevant validation: `GlobalSearchReturnsStableEntityCategories` at `runtime/rpc/tests/backend_service_integration_tests.cppm:778-817` covers only imports, types, fields, empty query, invalid filter, and immutable delete; it never exercises the three missing valid categories.

#### HIGH-004: Type and field search navigation always targets line zero

- [x] Remediation complete: type/field navigation is derived from the generated source map and tests assert non-zero declaration positions.
- Severity: high.
- Source reference: `runtime/rpc/backend_service.cppm:3510-3516` (`source_target`) and `runtime/rpc/backend_service.cppm:3532-3557` (`append_type`/`append_field`); frontend consumer `../../binary-recode-vscode/extension/src/globalSearchView.ts:88-102`.
- Affected component: type editor/source navigation from Global Search.
- Technical evidence: every type and field result is returned with the generated header path but `line: 0` and `column: 0`. The frontend constructs a one-character source range from exactly those coordinates and calls `openSourceLocation`; it does not search for the declaration afterward.
- Expected behavior: type and field results open the corresponding header at the exact zero-based declaration range. This is required by `BACKEND_INTEGRATION.md:397-409` and the original search navigation plan.
- Actual behavior: a type header's first line is the generated preamble, and a field declaration is later in the file, so real search navigation opens the wrong location. The staged real smoke test checks type search text but does not click a type or field result.
- Impact: type/field navigation and context actions start at the wrong source token, making the advertised search-to-editor workflow unusable and potentially resolving the wrong symbol.
- Reproduction: run `search/global` for `Player` or `health`, inspect `navigation.line` and `navigation.column`, then select the result through `globalSearchView`; both values are zero regardless of declaration position.
- Root cause: the search adapter knows only the binding relative path and does not reuse the type-file source-map/token index already implemented by `source/map` and `source/resolveSymbol`.
- Recommended fix: calculate the exact declaration token range from the generated source map, return its start line/column, and add real E2E assertions that the selected editor cursor is on the requested type/field.
- Regression risks: renames, comments, multiple types per header, enum values, and pointer/array spelling must invalidate and rebuild the same range index.
- Relevant validation: `GeneratedSourceMapsResolveFunctionsAndTypes` only resolves an arbitrary first map entry at its own returned position (`runtime/rpc/tests/backend_service_integration_tests.cppm:475-515`); it does not validate search navigation coordinates.

#### HIGH-005: Project paths are accepted and returned without absolute/canonical validation

- [x] Remediation complete: project and binary paths are normalized to absolute generic paths before validation/persistence, with absolute-path assertions in the lifecycle test.
- Severity: high.
- Source reference: `runtime/rpc/backend_service.cppm:512-558` (`open_descriptor`); raw descriptor serialization at `runtime/rpc/backend_service.cppm:625-641`.
- Affected component: project creation, generated-root location, and process working-directory independence.
- Technical evidence: `open_descriptor` reads `rootPath` and `binaryPath` as arbitrary non-empty strings, checks the binary with `is_regular_file`, and constructs the project directory directly from the raw root string. `project_status` returns those raw values. No absolute or canonical conversion is performed.
- Expected behavior: the backend must work when launched outside the project directory and must return absolute/canonical project and binary paths, as required by `BACKEND_INTEGRATION.md:76-84` and `:297-300`.
- Actual behavior: relative paths are resolved against the backend process current directory, and relative paths remain relative in status and generated search/source paths. A frontend-launched process can therefore materialize files under an unintended directory.
- Impact: platform-dependent project placement, inability to reopen the reported project, invalid source navigation paths, and possible writes outside the user's selected project when the backend working directory changes.
- Reproduction: call `project/create` with a valid relative `rootPath` and relative `binaryPath` while launching the executable from a directory other than the project. Inspect `project/status`, `workspace/load`, and the generated root.
- Root cause: descriptor validation is limited to required-string checks and file existence; filesystem identity and canonicalization are deferred to implementation details.
- Recommended fix: require absolute paths or canonicalize them before opening, reject paths that cannot be made absolute, persist the canonical values, and add tests with a different process working directory and Windows separators.
- Regression risks: symlink/junction policy, nonexistent project roots, and fixture paths containing spaces must be documented and tested.
- Relevant validation: the staged fixture uses absolute paths, so all normal focused tests pass and do not exercise this branch.

### Medium

#### MEDIUM-001: The native integration suite is order-dependent despite claiming order independence

- [x] Remediation complete for the shared fast fixture design: mutation tests create their own type graph, close recovery creates a fresh temporary root, and the fixed seed shuffle run passed all 14 tests.
- Severity: medium.
- Source reference: shared static fixture at `runtime/rpc/tests/backend_service_integration_tests.cppm:75-147` and static state at `:240-247`; mutating/closing tests at `:518-613`, `:616-679`, `:682-776`, and `:856-862`.
- Affected component: GoogleTest fixture isolation and diagnostic reliability.
- Technical evidence: one `BackendService` and one temporary project are created for the entire suite. `ensure_analyzed` is a static one-time gate, type tests retain created IDs for later tests, and `ProjectCloseReturnsClosedSnapshot` closes the shared service. The fixture comment says tests can be independent of declaration order, but they are not.
- Expected behavior: each test should be runnable alone and under GoogleTest shuffle, or the suite should explicitly use independent fixtures and isolated project roots.
- Actual behavior: a mapped shuffled run with seed `20260922` failed 5 of 13 integration tests. Failures included `Unknown generated symbol: type.rpc.struct`, `No project is open`, empty listing, missing import search results, and analysis-status errors after another test changed the shared state.
- Impact: a failure can cascade into unrelated tests, hidden order assumptions make reruns nondeterministic, and future test additions can silently invalidate existing scenarios.
- Reproduction: map the configured `R:` source drive, run the integration executable with `--gtest_filter=BackendServiceIntegrationTest.* --gtest_shuffle --gtest_random_seed=20260922`, and observe the five failures.
- Root cause: suite-level mutable state is used as a data pipeline between test cases instead of being reset in `SetUp`/`TearDown`.
- Recommended fix: use a unique temporary project and service per test, or split setup/query/mutation phases into explicit fixtures with reset hooks; run the target with shuffle in CI.
- Regression risks: native analysis cost increases if each test reloads the PE; use a safe fixture factory or immutable post-analysis snapshot rather than reusing mutable marker/type state.
- Relevant validation: the ordinary ordered CTest invocation passed; the shuffled run failed as described above.

#### MEDIUM-002: The framed RPC test does not test the production executable or prove frame fidelity

- [x] Remediation partially complete: the production executable is now launched as a child process, two frames are parsed by declared byte length, response IDs/error codes are checked, and stdout/stderr separation is asserted. The in-process test still owns notification-hook coverage because the production server intentionally dispatches requests concurrently and cannot safely chain a mutation in one redirected stdin stream.
- Severity: medium.
- Source reference: `runtime/rpc/tests/backend_service_integration_tests.cppm:819-853`; production wiring in `runtime/rpc/main.cpp:7-30`.
- Affected component: direct-versus-framed RPC integration and notification publication.
- Technical evidence: the test constructs an in-memory `Transport` and `Server`, calls `service().handle` through a lambda, and installs its own notification hook. It checks only that output starts with `Content-Length: ` and contains string fragments for `"id":71` and `"method":"source/changed"`; it never parses the declared length, JSON body, response ID, notification parameters, stderr, or the production `main.cpp` hook.
- Expected behavior: the executable-level gate should prove Windows binary stdio, process startup/EOF, exact request correlation, valid Content-Length byte counts, error framing, stdout purity, and the notification behavior actually installed by `main.cpp`.
- Actual behavior: the staged test can pass while the executable entry point, frame length, response ordering, or notification field lists are wrong. `ghidra_backend_smoke` only launches the executable without requests and therefore does not close this gap.
- Impact: transport regressions can reach the frontend even though the new integration target is green; direct handler success is mistaken for process-level RPC compatibility.
- Reproduction: change only production `main.cpp` notification filtering or frame serialization and rerun the in-memory test; it still exercises its local hook and weak substring checks.
- Root cause: the test uses the adapter classes directly and duplicates production wiring instead of treating the executable as the system under test.
- Recommended fix: launch the built executable, send a framed request and failure request, parse output frames by byte count, assert exact response/notification JSON, capture stderr, and compare a direct result with the framed result.
- Regression risks: child process cleanup, Windows pipe inheritance, and asynchronous response ordering require bounded timeouts and deterministic frame parsing.
- Relevant validation: `build.bat rpc` passed the in-memory test; no executable-level request exchange was run by the staged suite.

#### MEDIUM-003: Cleanup, readonly protection, and invalidation assertions are mostly absent and teardown errors are ignored

- [x] Remediation complete for the covered Windows path: teardown failures fail the suite, generated readonly bits are asserted, removed/invalidated file DTOs are checked, and close-root absence is asserted.
- Severity: medium.
- Source reference: `runtime/rpc/tests/backend_service_integration_tests.cppm:57-72` and `:113-118`; lifecycle assertions at `:270-286` and `:856-862`.
- Affected component: fixture cleanup and filesystem ownership verification.
- Technical evidence: `make_tree_writable` silently breaks on iterator errors, and `TearDownTestSuite` ignores the `remove_all` error code. The tests verify only that `.ghidra/project.json` and some files exist; they do not assert readonly attributes, stale-file removal, `removedFiles`, `invalidatedFiles`, or generated-root absence after close.
- Expected behavior: every backend-owned generated file is readonly after publication, stale files are removed and reported, close invalidates/removes output, and any cleanup failure is visible.
- Actual behavior: a test can pass while readonly protection is missing, stale generated files remain, or teardown leaves a locked project root. The fixed temp directory then affects the next run.
- Impact: false green integration results, cross-run contamination, and failure to detect the exact filesystem regressions the plan calls out.
- Reproduction: make removal or permission changes fail, or leave an old header under `ghidra/types`; the helper suppresses the error and assertions still check only positive file existence.
- Root cause: cleanup is treated as best-effort test harness work rather than an RPC contract invariant.
- Recommended fix: assert platform-appropriate readonly attributes, call `source/tree` after mutations and close to verify removals, use unique test roots, and fail teardown on unexpected cleanup errors while preserving diagnostics.
- Regression risks: Windows readonly attributes and POSIX permission bits need separate checks; cleanup must not mask the original test failure.
- Relevant validation: normal CTest passed, but no readonly or stale-file assertion ran.

#### MEDIUM-004: Real E2E cases share setup state and cannot be selected independently

- [ ] Remediation pending: create/tear down a project in a suite hook or make every real E2E case self-contained.
- Severity: medium.
- Source reference: `../../binary-recode-vscode/e2e/real-backend-smoke.test.ts:44-58`, `:60-336`, `:338-661`, and `:663-813`.
- Affected component: frontend real E2E fixture isolation and runner filtering.
- Technical evidence: `realProjectRoot` is assigned only inside the first test at line 96. The second and third tests assert/use it without creating a project, and they reuse files mutated by earlier cases. There is no suite teardown that closes/removes the project.
- Expected behavior: each selectable real E2E scenario must establish its own backend/project preconditions, especially because `run-real-e2e.mjs` supports `--test-file` and test filtering is used during focused debugging.
- Actual behavior: selecting the type or expression cases without the smoke case first fails on `realProjectRoot` or stale editor/source state; execution order is an implicit dependency.
- Impact: focused runs do not diagnose one capability, failures cascade from an earlier UI case, and a failed run can leave a backend/project alive for later cases.
- Reproduction: run the real runner against the file with a filter that selects only the second or third test. The project-root precondition is unmet.
- Root cause: project creation is embedded in one test body instead of a reusable fixture lifecycle.
- Recommended fix: use a `before`/`beforeEach` setup with unique roots and a guaranteed `after` cleanup, or keep each scenario in a separate test file with explicit setup.
- Regression risks: repeated real analysis is expensive; preserve artifacts on failure while avoiding shared mutable workspaces.
- Relevant validation: frontend files were inspected but not executed in this review.

#### MEDIUM-005: Real E2E deliberately skips search and accepts analysis completion without ready-state proof

- [x] Remediation complete in the inspected flows: the ready wait requires snapshot `analysisStatus === "ready"`, and Global Search discovery/assertions are mandatory. Frontend E2E execution remains pending.
- Severity: medium.
- Source reference: `../../binary-recode-vscode/e2e/real-backend-smoke.test.ts:139-187`; equivalent completion fallback in `../../binary-recode-vscode/e2e/real-type-expression.test.ts:126-149`; requirements in `../../binary-recode-vscode/BACKEND_INTEGRATION.md:743-754`.
- Affected component: real E2E assertion quality for search and analysis lifecycle.
- Technical evidence before remediation: the wait accepted response/event completion and the missing Global Search WebView entered a source-file fallback. The remediation removed those fallback branches.
- Expected behavior: a real-backend E2E gate must prove the post-analysis project is ready and that imported/post-analysis entities are searchable and navigable.
- Actual behavior after remediation: the test waits for projected ready state and fails when Global Search cannot be opened or returns no required result.
- Impact: false positives around the exact lifecycle and search regressions this work claims to integrate.
- Reproduction before remediation: make search frame discovery fail or keep the workspace snapshot `not-analyzed` while returning a completed response. The current test now fails at that capability.
- Root cause: flaky UI recovery was implemented as a silent capability skip rather than a bounded retry followed by a required assertion.
- Recommended fix: retry frame discovery, then fail with preserved logs if search is absent; separately assert `project/status`/`workspace/load` ready state after analysis before accepting the run.
- Regression risks: analyzer WebView recreation can require fresh frame handles, but retries must not convert missing contract coverage into success.
- Relevant validation: changed files pass Prettier; no frontend real E2E was run, and workspace typecheck is blocked by existing contracts/type errors.

#### MEDIUM-006: Listing settings are echoed without validation or normalization

- [x] Remediation complete: settings now validate the complete DTO and clamp documented numeric ranges; tests cover normalized bounds and malformed partial objects.
- Severity: medium.
- Source reference: `runtime/rpc/backend_service.cppm:1188-1199` (`settings_get`/`settings_set`); staged test at `runtime/rpc/tests/backend_service_integration_tests.cppm:466-472`.
- Affected component: listing settings RPC compatibility.
- Technical evidence: `settings_set` checks only `is_object`, assigns the request object verbatim, and returns it. It accepts missing booleans, missing `columnWidths`, wrong member types, and out-of-range values. The contract requires the complete settings object and documented clamping at `../../binary-recode-vscode/BACKEND_INTEGRATION.md:686-703`.
- Expected behavior: the backend rejects malformed settings and normalizes bounds such as `maxPCodeLines` and column widths before returning/persisting the effective complete DTO.
- Actual behavior: a partial object such as the staged test's `{"showPCode":false,"maxPCodeLines":3}` becomes the stored response, and an out-of-range value is not clamped.
- Impact: extension validators can reject the real response, UI settings can disappear after a refresh, and malformed widths can break rendering.
- Reproduction: call `listing/settings/set` with a partial or out-of-range object and then `listing/settings/get`; the same invalid shape/value is returned.
- Root cause: the production adapter treats settings as opaque presentation state rather than enforcing the shared DTO contract.
- Recommended fix: parse every member, merge with defaults where compatibility permits, clamp documented bounds, and test invalid types and all normalization limits.
- Regression risks: extension persistence sends complete settings and should remain unchanged; normalization must be deterministic across process restarts.
- Relevant validation: the staged test checks only one boolean and one integer, so it does not detect incomplete or unnormalized responses.

#### MEDIUM-007: Source resolver does not enforce negative-position and unknown-document error semantics

- [x] Remediation complete: source resolver validates numeric/non-negative positions, exact document identity, and unknown-document errors; tests cover both negative and unknown requests.
- Severity: medium.
- Source reference: `runtime/rpc/backend_service.cppm:2029-2035` and fallback behavior at `:2246-2280`; contract `../../binary-recode-vscode/BACKEND_INTEGRATION.md:397-409`.
- Affected component: source-map cursor resolution and native editor context actions.
- Technical evidence: `source_resolve_symbol` checks only that the three keys exist, then calls `.integer()` without checking numeric type or non-negativity. For a known function document, a negative/unmapped position reaches the generic function fallback; an unknown document can return `null` instead of a domain error.
- Expected behavior: negative line/character, malformed positions, and unknown documents are errors; `null` is reserved for a valid cursor that is not on a mapped symbol.
- Actual behavior: invalid positions can produce a successful fallback function symbol or a nullable success, and unknown paths are not consistently rejected.
- Impact: F2/context actions may target the wrong function, while path typos are hidden as ordinary no-symbol results.
- Reproduction: call `source/resolveSymbol` for a known generated function with `line:-1`, or use `documentPath:"missing.h"` with numeric coordinates.
- Root cause: the resolver relies on downstream range comparison instead of validating the request and document identity first.
- Recommended fix: validate type/range, normalize and exact-match the generated document, return `-32602` for invalid/unknown input, and reserve `null` for an in-range unmapped cursor.
- Regression risks: preserve half-open range semantics and Windows separator normalization for valid absolute/relative aliases.
- Relevant validation: staged source-map tests resolve only positions taken from a returned map entry and never exercise negative or unknown documents.

#### MEDIUM-008: Several integration assertions can pass on the wrong native facts

- [x] Remediation improved: tests now assert generated readonly state, exact marker/search IDs, navigation coordinates, DTO normalization, removed files, and stable analyzer IDs. Residual analyzer-specific instruction/CFG invariants remain documented below.
- Severity: medium.
- Source reference: `runtime/rpc/tests/backend_service_integration_tests.cppm:308-368`, `:372-417`, and `:475-515`.
- Affected component: regression-detection quality of function, listing, and source-map tests.
- Technical evidence: the function test accepts any non-empty decompiler source and only checks that dependencies are non-null; the listing test checks page-size bounds and edge count but not row identity/order or edge endpoint/kind semantics; the source-map test marks success when any entry resolves and checks only that the first function entry has `entityType:"function"`.
- Expected behavior: assertions should prove the native fixture's stable identity and the contract's exact fields, including real addresses, instruction ownership, half-open ranges, and edge endpoints.
- Actual behavior: a wrong function can still return non-empty C, a fabricated bounded listing can satisfy size checks, or a type/comment token can satisfy the source-map boolean without proving the requested symbol range.
- Impact: regressions in direct-vs-native projection, source-map precision, and listing semantics can remain green until frontend use exposes them.
- Reproduction: replace a result with another valid function, reorder rows while preserving counts, or resolve a different map entry; the current assertions do not consistently fail.
- Root cause: the suite emphasizes route reachability and non-empty DTOs over fixture-specific semantic invariants.
- Recommended fix: use the fixture report's documented addresses/functions, assert exact stable IDs and expected ranges, verify unique ordered positions, inspect edge metadata, and assert mutation results in canonical queries and files.
- Regression risks: avoid overfitting to incidental analyzer ordering; anchor assertions to documented fixture invariants and stable IDs.
- Relevant validation: ordinary focused CTest passed despite the coverage limitations; the route matrix above records the missing branches.

### Low

#### LOW-001: Analyzer catalog test is brittle to valid catalog growth or ordering changes

- [x] Remediation complete: catalog tests locate required analyzer IDs without assuming count or ordering.
- Severity: low.
- Source reference: `runtime/rpc/tests/backend_service_integration_tests.cppm:289-305`.
- Affected component: analysis catalog regression test.
- Technical evidence: the test requires exactly two entries and requires `pe-load` at index zero and `native-analysis` at index one. The contract defines analyzer descriptors but does not make array order or a permanent two-entry catalog an invariant.
- Expected behavior: the test should prove the required IDs and their meaningful fields while allowing the registered catalog to gain supported analyzers.
- Actual behavior: adding a valid analyzer or changing deterministic ordering causes a false test failure.
- Impact: maintainers may avoid legitimate analyzer expansion or weaken the catalog implementation to satisfy the test.
- Reproduction: add a third valid catalog descriptor or reorder the two descriptors.
- Root cause: fixture-specific array shape was asserted instead of the documented required subset.
- Recommended fix: locate entries by ID and assert uniqueness, required settings, and supported selection behavior.
- Regression risks: retain a deterministic ordering assertion only if the frontend explicitly consumes ordered catalog presentation.
- Relevant validation: no additional catalog implementation was changed in this review.

#### LOW-002: Real E2E executable discovery omits documented `bin` layouts

- [x] Remediation complete for current layouts: runner candidates now include runtime/rpc and NEW/runtime/rpc outputs, and executable-root fixture walking supports deeper build nesting.
- Severity: low.
- Source reference: `../../binary-recode-vscode/tools/run-real-e2e.mjs:39-57`; documented candidates at `../../binary-recode-vscode/BACKEND_INTEGRATION.md:20-35`.
- Affected component: opt-in real E2E runner path resolution.
- Technical evidence: the documentation lists `build/bin/recode-backend`, `NEW/build/bin/recode-backend`, and their configuration variants, while `run-real-e2e.mjs` searches only root, `Release`, and `Debug` paths.
- Expected behavior: every documented build output layout should be discoverable, or the documentation should be narrowed to the actual runner behavior.
- Actual behavior: a valid executable placed under a documented `bin` directory is reported missing unless `BINARY_RECODE_BACKEND_PATH` is set.
- Impact: focused real E2E fails before startup on a supported packaging layout; this is primarily a developer/CI discoverability problem.
- Reproduction: build or copy `recode-backend.exe` to a documented `build/bin` path and run `pnpm test:e2e:real` without an override.
- Root cause: candidate lists in the runner and integration documentation drifted.
- Recommended fix: add the missing candidates or remove them from the documented contract and add a path-resolution test for each supported layout.
- Regression risks: preserve explicit override precedence and Windows `.exe` handling.
- Relevant validation: runner source was inspected; real E2E was not launched.

## Post-Remediation Status

- [x] HIGH-001, HIGH-002, HIGH-003, HIGH-004, and HIGH-005 were addressed in the RPC backend/test harness and validated by focused, direct, and shuffled runs.
- [x] MEDIUM-001, MEDIUM-003, MEDIUM-006, MEDIUM-007, MEDIUM-008, LOW-001, and LOW-002 were addressed with isolation, cleanup, DTO, resolver, assertion, catalog, and runner changes.
- [x] MEDIUM-002 is partially addressed: the production executable and exact response/error framing are now tested; notification behavior remains covered by the in-process server test because a redirected multi-request process stream is concurrent by design.
- [ ] MEDIUM-004 remains open: the three frontend real-backend scenarios still share one project setup and need a reusable project fixture/teardown for independent selection.
- [x] MEDIUM-005 is addressed for the inspected real smoke/type flows: analysis completion now requires snapshot `ready`, and missing Global Search is a failure rather than an optional fallback. The frontend real E2E was not executed in this environment.

## Verified Strengths

- [x] The staged CMake change registers the new module in the existing RPC GoogleTest target without creating a second unregistered test executable.
- [x] The real fixture is a checked-in PE copied byte-for-byte to a stable build-local path; focused, direct, and shuffled runs exercised native loading, analysis, generated source, type CRUD, markers, and framed adapter code rather than using the mock model.
- [x] The dispatch table reaches all 47 named routes at least once in the staged suite, which is useful route smoke coverage even where semantic assertions are incomplete.
- [x] Type-file tests cover normalized-path rejection, unknown type references, optimistic revision rejection, ordered bindings, reassignment, and duplicate ownership counts.
- [x] The backend source generator uses generated type markers and half-open ranges rather than the removed sentinel line scheme; this is a meaningful improvement over the prior type source-map implementation.
- [x] Baseline transport tests continue to cover binary framing presentation, stderr separation, response IDs, unknown methods, and clean EOF.
- [x] New helper, fixture, test, and class declarations have English documentation comments consistent with the repository's mandatory comment policy.
- [x] The frontend real runner remains opt-in, includes the runtime/rpc build layout, and resolves the fixture from the selected backend repository rather than replacing mock E2E defaults.

## Reviewed Areas With No Additional Findings

- [x] The staged diff has no whitespace errors according to `git diff --cached --check`.
- [x] CMake target wiring and C++23 module compilation are valid under the prescribed `build.bat rpc` workflow.
- [x] Unknown-method and no-project readiness errors are explicitly exercised.
- [x] Bookmark color validation, breakpoint boolean validation, invalid listing ranges, stale type/type-file revisions, and invalid type-file paths have direct negative assertions.
- [x] The report records the post-review remediation state and explicitly retains MEDIUM-004 and the MEDIUM-002 notification limitation as follow-up work.

## Unresolved Questions

- [ ] Is the project policy that developers must always invoke CTest through `build.bat`, or must the produced test binary remain independently runnable? The current wrapper behavior makes this distinction material because of HIGH-001.
- [ ] Should `project/close` preserve listing settings as extension-persisted state while clearing markers and all generated-source caches? The contract supports persisted settings but requires project/image state reset.
- [ ] Are strings, bookmarks, and breakpoints intentionally unsupported in the native projection, or are they required for this integration milestone? The public contract currently presents them as supported filters.
- [ ] Should search-delete remain an immutable-native error for every result kind, or should marker/string result deletion be defined consistently with the frontend dialog contract?

## Residual Risks

- [ ] No frontend real E2E, process restart/recovery, cancellation, or failure-injection run was performed; the production frame test intentionally covers only concurrent process requests that do not require project sequencing.
- [ ] Native analysis and decompiler execution are fixture/provider dependent; the ordered test pass does not prove behavior for another PE, architecture, or missing provider.
- [ ] The suite's roughly 4-minute native integration runtime makes fresh-per-test isolation expensive; the current suite uses one normal fixture load and fresh-root recovery only after a shuffled close.
- [ ] Readonly and cleanup behavior may differ between Windows file attributes and POSIX permission bits; both need platform-specific validation.

## Final Follow-Up Decision

- [x] Review complete with a remediation pass and updated validation evidence.
- [x] HIGH-001 through HIGH-005 are fixed and verified.
- [x] MEDIUM-001, MEDIUM-003, MEDIUM-005 through MEDIUM-008, LOW-001, and LOW-002 are fixed or explicitly bounded as documented above.
- [ ] Follow-up remains for MEDIUM-004 (independent frontend project fixtures) and the production-process notification limitation documented under MEDIUM-002.
