# First-Class Dynamic GZF Data Types

## Task Statement

Investigate the recent GZF datatype migration fix and diagnose why imported `UNWIND` records appear as one-byte entries in ReCode Listing while Ghidra displays their complete fields. Inspect Ghidra's original source and the `dev:extension:migration` profile; use `rpc-agent.bat` and generated project files to verify the result. Grafana, Tempo, and additional spans or logs are available if they help.

Explain what Ghidra means by a dynamic datatype and when an imported type belongs on the ordinary fixed-layout path versus the per-instance dynamic path. Design a first-class ReCode `DynamicDataType` in the appropriate domain layer, keep provider-specific parsing out of `backend_service.cppm`, and preserve dynamic identities through GZF migration. Generalize registration and Listing resolution so another provider does not need a backend-specific branch. Support the structural dynamic types in the active GZF fixture, add unit tests, and add migration/Listing integration coverage. The user rejected the earlier ad hoc implementation, stashed it for reference, and asked for a clean redesign.

The user attached screenshots. The first shows ReCode Listing at `0x140017858` and `0x140017860` rendering `::PEx64_UnwindInfo` as one-byte rows followed by unannotated bytes. The second shows Ghidra expanding `UNWIND_INFO_140017860` into Version, Flags, SizeOfProlog, CountOfUnwindCodes, frame fields, and indexed UnwindCodes with nested opcode fields. A later screenshot shows the generated `UNWIND.h` already contains `UNWIND::CODE_s_0` and `UNWIND::CODE_`, pointing to Listing resolution as the main defect.

## Execution Timeline

- 2026-11-30 16:11:08 UTC — Started the task and created this report.
- 2026-11-30 16:35 UTC — Found commit `6a85fe1be` (`feat(gzf): render dynamic unwind info in Listing`), which put a PEx64-specific parser in `BackendService`; inspected earlier commit `797490534` (`feat(gzf): recover dynamic and referenced datatype layouts`), which inferred shared Rich layouts by scanning Data instances.
- 2026-11-30 17:10 UTC — Replaced the per-type RPC parser approach with a core-domain provider contract, GZF providers, a generic Listing adapter, and schema-7 persistence of dynamic identity. Removed the Data-table layout-inference pass.
- 2026-11-30 17:30 UTC — Added domain/provider, migration, and Listing tests; added the frontend `dynamic` wire kind; updated GZF documentation.
- 2026-11-30 17:43–17:53 UTC — Ran focused core/GZF/RPC validation. Fixed a faulty bitfield assertion, a missing `return lookup;` exposed by a GZF extraction crash, and a missing RPC type alias exposed by compilation.
- About 18:03 UTC — Ran `pnpm run dev:extension:migration`. The bundled GZF fixture migrated into a temporary project. The first RPC discovery happened during backend startup; the next found the live endpoint.
- About 18:04 UTC — Queried `workspace/load`, `listing/resolvePosition`, and `listing/range` with `rpc-agent.bat`. Both UNWIND roots returned their full per-instance layouts. Checked the event log, generated `UNWIND.h`, and project marker.
- About 18:15 UTC — Moved provider catalog wiring out of `BackendService`: `main.cpp` injects the immutable catalog, and the integration test injects it explicitly. Updated port documentation.
- About 18:17 UTC — A final test build initially failed because the task-launched backend held a build DLL open. Verified the executable path, stopped only that temporary backend process, and reran the build.
- About 18:21 UTC — Final RPC build and CTest passed: 7/7 registered CTest entries.

## Implementation Details

- Ghidra's `DynamicDataType` computes components for a specific memory buffer and has no fixed object length. GZF stores its implementation class identity, but not the Java resolver or the computed instance layout. ReCode therefore preserves the identity and resolves each selected Listing instance from bounded bytes.
- Added [`core/domain/dynamic_data_type.cppm`](../core/domain/dynamic_data_type.cppm): domain provider interface, instance context, nested components, immutable registry, and layout validation. Provider sample reads are capped at 64 KiB, layout trees at 512 nodes, and nesting at 16 levels.
- Added [`services/migrators/ghidra/gzf/gzf_dynamic_data_types.cppm`](../services/migrators/ghidra/gzf/gzf_dynamic_data_types.cppm) with providers for every structural dynamic identity found in the active fixture: PE x64 UNWIND_INFO, DialogResource, MenuResource, and PERichTable. Arbitrary Ghidra Java behavior cannot be reconstructed from its class name alone; new behavior needs a provider implementation through the shared contract.
- Added [`runtime/rpc/service/dynamic_data_type_listing.cppm`](../runtime/rpc/service/dynamic_data_type_listing.cppm), a generic adapter from domain components to Listing fields. [`runtime/rpc/main.cpp`](../runtime/rpc/main.cpp) injects the GZF provider catalog. `backend_service.cppm` contains no dynamic type IDs or provider-specific parsing.
- Added `DataTypeDescriptor.dynamic_type_id` and persisted it through type event schema 7, event replay, project session, fingerprints, and the SQLite-backed entity event path. Old schema-6-only development project histories must be recreated and reimported under the repository's development-data policy.
- GZF ordinary fixed-layout types continue to use the regular datatype graph. The imported `UNWIND::INFO` remains an ordinary structure. The variable-length PEx64 DynamicDataType remains dynamic; its generated source alias is intentionally opaque because it has no fixed C++ object size. Listing resolves each instance separately.
- Removed the old project-wide Data scan used to infer a reusable Rich structure. Listing performs bounded work for the requested page: the existing page byte budget is 256 KiB, an individual dynamic read is at most 64 KiB, and the provider tree shares the 512-node bound.
- Added a frontend Listing test and `dynamic` wire kind in the sibling repository. Updated the GZF [README](../services/migrators/ghidra/gzf/README.md) and [GHIDRA_PORT.md](../services/migrators/ghidra/gzf/GHIDRA_PORT.md).

## Problems and Resolutions

- The earlier implementation placed type-specific parsing in `backend_service.cppm`; the user rejected it and stashed that work. This work defines a domain interface and provider registry instead.
- GZF does not contain arbitrary Java provider implementations. The shared contract generalizes registration and dispatch, while each distinct layout algorithm still requires one native implementation. The active fixture contains exactly four registered structural dynamic identities.
- The first `CoreDynamicDataTypeTest` run had one incorrect assertion (66/67 passed); corrected the test setup and the focused suite passed.
- Removing the old Data scan also removed a required `return lookup;`, causing the first GZF extraction test to crash. Restoring the return fixed the targeted test and the complete GZF test target.
- The first RPC compile found a missing `DynamicDataTypeListing` alias; added it and reran the RPC target successfully.
- Two initial one-line Python/SQLite inspections failed with quote-related `SyntaxError` under PowerShell (about 0.2 seconds each). A PowerShell here-string piped to Python worked.
- `rpc-agent.bat --help` failed in about 0.5 seconds because the script requires a positional mode. Read its usage and used the documented `discover` and `call-base64` modes.
- The final RPC build first failed in about 0.7 seconds because the temporary migration backend held `abseil_dll.dll` open. Verified that PID belonged to the task-launched backend, stopped only that process, and rebuilt. No unrelated backend process was stopped.
- The initial migration profile discovery raced backend startup and found no endpoint; the next discovery found the live process. The migration and RPC checks then completed normally.

## Validation

- `git diff --check` passed in both backend and frontend worktrees after final edits.
- `.\build.bat core` — passed in about 16.8 seconds.
- First `.\build.bat core --test` — 66/67 tests passed in about 22.2 seconds; the new test assertion was corrected. `.\build.bat core --test --gtest_filter=CoreDynamicDataTypeTest.*` — passed in about 9.1 seconds.
- First `.\build.bat migration --test` — the extraction test crashed after about 43 seconds due to the missing return described above. `.\build.bat migration --test --gtest_filter=GzfArchiveReaderTest.ExtractsNativeProgramEntitiesAndProgress` — passed in about 38.8 seconds after the fix. `.\build.bat migration --test` — the full GZF migration executable passed in about 6.5 seconds.
- First focused RPC build took about 90 seconds before the missing type alias compile error. Final command `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GzfListingExpandsDynamicUnwindInfoPerInstance` passed after the catalog injection refactor. CTest: 7/7 entries passed; RPC tests took 12.93 seconds, total CTest time 13.54 seconds. The final build configured and compiled 538 build actions plus 643 module/test actions, taking about 2 minutes 48 seconds including tests.
- In `C:\RE\re-vscode`, `pnpm --filter @recode/contracts build` passed in about 3.5 seconds; focused test `pnpm --filter @recode/webview exec vitest run tests/codeDataListing.test.tsx -t "renders fields returned for a per-instance dynamic datatype" --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` passed (1 passed, 82 skipped) in about 3.1 seconds. `pnpm --filter @recode/webview typecheck` passed in about 13.2 seconds; `pnpm typecheck` passed in about 14 seconds.
- The broad `codeDataListing.test.tsx` run was cancelled after about 60 seconds because it was executing the full 83-test file; the changed behavior was covered by the focused case instead.
- `pnpm run dev:extension:migration` completed, built the extension/backend, and migrated the bundled `test_analyzers_integration.exe.gzf` fixture. `rpc-agent.bat discover` found a live endpoint. `workspace/load` reported the project ready with 455 functions.
- Live `listing/resolvePosition` and `listing/range` calls at `0x140017858` and `0x140017860` showed `dataTypeKind: dynamic`, 6-byte/one-code and 24-byte/ten-code extents, the full seven root components, and 28 continuation rows covered by data types. One 41-row `listing/range` call completed in about 1 second through `rpc-agent`; this is a fixture sample, not a large-binary benchmark. Its trace ID was `608cc9c3e70526fea95d5f2932eb891f`.
- File checks confirmed `.recode/project.json` names `ghidra.gzf`, the event log contains all four registered `dynamic_type_id` identities, and `recode/types/ghidra/UNWIND/UNWIND.h` contains the ordinary `UNWIND::INFO` structure and fields. `PEx64_UnwindInfo` remains an opaque generated-source alias while its Listing representation is dynamic.

## Performance and Process Reflection

- Total wall-clock duration was about 130 minutes, from 2026-11-30 16:11:08 UTC through about 18:21 UTC. Estimated time: roughly 55 minutes investigating prior commits, Ghidra source, and the stash; 30 minutes editing/reworking the domain and provider boundaries; 45 minutes building, testing, and checking the profile. Phase figures are estimates from milestone timestamps, not stopwatch measurements.
- Validation used focused core, GZF, and RPC tests rather than a full repository suite. Each focused suite ran after the changes it covers; core and migration suites were rerun after their respective test/code failures. The final RPC target was rebuilt after dependency injection changed.
- The broad UI test file was attempted once and cancelled after 60 seconds; a focused replacement passed. The final RPC configure/build/test took about 2 minutes 48 seconds, mostly C++ module and test compilation; CTest itself took 13.54 seconds. The migration profile launch took roughly 70 seconds including its production backend build.
- Dynamic Listing cost is bounded by the requested page, at most 256 KiB of image reads per page, a maximum 64 KiB per individual provider read, and 512 returned component nodes. No project-wide Data walk or per-project dynamic-layout index is built. No representative 200,000-function benchmark was run; the dynamic resolver's work is independent of unrelated function count, but the live latency measurement used the bundled fixture only.
- Tooling/setup cost included two PowerShell quoting retries, one early RPC compile fix, and one DLL-lock retry. These were recorded above. No parallel agents, worktrees, rebases, or shared-file conflicts occurred. The user-created stash was left untouched; the task report exists only in this worktree.

## Final Outcome

- Implemented a first-class domain `DynamicDataType` and bounded registry, four GZF providers for all structural dynamic identities in the active fixture, durable identity persistence, generic Listing rendering, and frontend wire/test support.
- The ordinary/dynamic split follows Ghidra behavior: fixed-layout datatypes such as `UNWIND::INFO` migrate through the ordinary graph; PEx64 `UNWIND_INFO` remains dynamic and is expanded from each instance's bytes. Both live Listing checks now show full fields and correct coverage.
- Provider-specific parser code is outside `backend_service.cppm`; provider registration is injected by the executable composition root. Focused C++/frontend checks and the real migration profile passed.
- Development projects containing only type event schema 6 histories need recreation and reimport under schema 7. No old ReCode development-project compatibility layer was added.
- Remaining limitation: arbitrary third-party Ghidra dynamic Java classes cannot be recreated from a GZF class identity alone. The active fixture's four structural classes are covered; additional layout algorithms can be added through the domain provider contract without a backend-specific parser branch.