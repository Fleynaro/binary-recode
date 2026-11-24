# MASM Global Address Resolution - Execution Report

## Task Statement

Fix MASM materialization so a confirmed reference to an address represented by a generated C++ global resolves to that real global's MSVC linker name, including fields and array elements at offsets beyond the global's declared size. The user requires that emitted MASM never contain `__ImageBase + <offset>`: for every address with a usable preceding generated global, use that global identity plus the address addend. References are established only by database references; the materializer must not interpret arbitrary constants as addresses. Do not fabricate placeholder variables or storage. When no usable generated global can be resolved, retain a diagnostic and do not claim the artifact is compile-ready. Keep this work bounded and index-driven for large projects, and add unit and integration coverage.

The user-provided screenshot shows `L_ram_140001d84` with a comment naming `__xmm_00000009000000170000000700000029`, while the generated instruction uses `[__ImageBase + 0c3a0h]`. The prior investigation found this imported label has no generated C++ definition; the preceding generated global `__real_40000000` at `0x14000c39c` is four bytes before it. The desired owner is therefore the real preceding generated global with addend `4`, regardless of its declared extent.

## Execution Timeline

- 2026-11-24 11:55 UTC - Started the task in the paired backend worktree and created this report.
- 11:55-12:01 UTC - Traced the MASM reference pipeline and confirmed unresolved global identities fell back to `__ImageBase + RVA`; nearest-owner selection also rejected out-of-size offsets.
- 12:01-12:06 UTC - Added an indexed nearest-generated-global query through the project query, SQLite entity query, and software model projection layers; connected the results to MASM identity loading and removed the declared-size rejection.
- 12:06 UTC - Removed the `__ImageBase + RVA` operand fallback and made unresolved linker identities set `compile_ready=false`.
- 12:06-12:10 UTC - Added MASM unit assertions and a SQLite integration fixture; initial runtime test compilation found an `EntityId`/string fixture mismatch, which was corrected.
- 12:10-12:17 UTC - Built the MASM unit suite and runtime query integration target; corrected two pre-existing expectations that conflicted with reporting unresolved references as non-compile-ready and with mixed function/global MASM files.
- 12:17-12:20 UTC - Built the RPC test target and ran the migration integration test covering `invoke_callback`/`engine_callbacks`; inspected the new SQL query plan on a migration project database.
- 12:20-12:25 UTC - Removed an unbounded in-memory symbol-scan fallback from the new query path, rebuilt runtime tests and backend, and reran the SQLite regression test against the final code.

## Implementation Details

- Added `IProjectQuery::nearest_generated_global_symbols_at_or_before` in [`core/contracts/project_query.cppm`](../core/contracts/project_query.cppm). The query contract returns only generated C++ definition owners and deliberately permits address addends beyond declared size.
- Implemented a batch query in [`runtime/storage/sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm). It accepts at most 128 target addresses per SQL statement, uses `symbols_by_kind_address` to seek preceding data symbols, and checks generated global definition membership through SQLite's current-membership indexes. No project-wide symbols are hydrated into RAM.
- Forwarded and hydrated the bounded query in [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm). If an indexed SQLite entity query is unavailable, it returns a resource diagnostic rather than scanning the whole symbol set.
- Updated [`runtime/rpc/backend_source_rpc_masm.cppm`](../runtime/rpc/backend_source_rpc_masm.cppm) to add nearest generated-global identities to its bounded descriptor/link-name batch. Removed the owner-size rejection so the resulting instruction reference can use `?global@@... + addend` for fields or array elements beyond the declared extent.
- Removed `__ImageBase + RVA` emission in [`services/source_materialization/src/masm/masm_materialization.cppm`](../services/source_materialization/src/masm/masm_materialization.cppm). Exact `LEA [__ImageBase]` anchors and symbolic `IMAGEREL` jump-table handling remain. When a data reference lacks a usable decorated name, its operand remains unresolved and the artifact is marked not compile-ready.
- Added a MASM regression asserting unresolved address references never emit an image-base offset and are not reported compile-ready in [`services/source_materialization/tests/masm/masm_materialization_tests.cppm`](../services/source_materialization/tests/masm/masm_materialization_tests.cppm).
- Added a SQLite integration test proving a nearby data label without generated C++ definition is skipped in favor of a farther generated global in [`runtime/tests/event_projection_runtime_tests.cppm`](../runtime/tests/event_projection_runtime_tests.cppm).

## Problems and Resolutions

- Initial build invocation could not find `source_materialization_tests` because the worktree had been configured with `BUILD_TESTING=OFF`. Reconfigured with testing enabled.
- The first CMake configure attempt failed because the VS Insiders linker environment lacked Windows SDK library paths (`LNK1104: kernel32.lib`). The next build attempt mixed VS 2022 standard-library headers with the VS Insiders compiler and failed in STL modules. Running configure/build from the VS Insiders `vcvars64.bat` environment resolved both toolchain issues.
- The first MASM unit run had two failures: one assertion incorrectly expected a mixed function/global output to contain no `.data` segment, and another expected an unresolved decorated function reference to remain compile-ready. Updated the assertions to match actual mixed-file semantics and compileability reporting. The focused suite then passed.
- The first runtime test compile failed because the generated-source membership fixture passed `EntityId` where the model requires `std::string`; changed it to `owner.id.value()`.
- Query-plan inspection showed `symbols_by_kind_address` is used for both the requested symbol address and the correlated preceding-address seek. Membership, file, and current-event joins use their primary-key indexes. The SQL returns at most one generated owner per distinct target address, within the fixed 128-target batch.

## Validation

- `cmake -S . -B build -DBUILD_TESTING=ON` - passed when run from the VS Insiders developer environment; configure took about 7 seconds. An earlier attempt outside that environment failed at compiler-link validation because `kernel32.lib` was unavailable; this was an environment/setup failure.
- `cmake --build build --target source_materialization_tests -j 8` - passed under VS Insiders; initial focused build took about 45 seconds, with a later incremental build completing in about 10 seconds.
- `build\services\source_materialization\source_materialization_tests.exe --gtest_filter=MasmMaterialization.*` - passed, 18/18 tests; runtime under 1 second.
- `cmake --build build --target recode_runtime_tests recode-backend -j 8` - passed after the final query-contract change; broad rebuild took about 3 minutes because a public C++ module contract changed and the worktree needed dependent modules rebuilt.
- `build\runtime\tests\recode_runtime_tests.exe --gtest_filter=RuntimeInfrastructureTest.SqliteNearestGeneratedGlobalLookupUsesIdentityAndIndexedAddressOrder` - passed, 1/1 test; 110 ms.
- `cmake --build build --target recode_runtime_rpc_tests -j 8` - passed; target rebuild took about 1 minute 40 seconds.
- `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationUsesCanonicalEntityAndListingProjections` - passed, including regeneration and checks for `invoke_callback` and `engine_callbacks`; test body took 11.8 seconds (13.3 seconds process wall time).
- `EXPLAIN QUERY PLAN` against the migration project's SQLite projection confirmed indexed searches via `symbols_by_kind_address`, `current_generated_source_members` primary key, `generated_source_files` primary key, and `current_entity_events` primary key. The correlated address seek is bounded by the indexed target range and stops at the nearest qualifying generated owner.
- `git diff --check` - passed. A source search found no emitted `__ImageBase +` fallback in the MASM renderer or MASM RPC code.

## Performance and Process Reflection

- Total wall-clock duration: approximately 30 minutes, from 11:55 to 12:25 UTC.
- Investigation and editing: approximately 8 minutes; implementation was localized to one query contract, its SQLite/projection path, MASM reference resolution/rendering, tests, and this report.
- Build and test waiting: approximately 18 minutes, primarily due to rebuilding C++ module dependents after changing the public project-query interface. The broad target was run once after the final public-contract change; it was not repeated for intermediate edits.
- Validation durations: MASM unit build about 45 seconds initially and about 10 seconds incrementally; MASM unit execution under 1 second; runtime test/backend rebuild about 3 minutes; runtime query regression 110 ms; RPC test rebuild about 1 minute 40 seconds; migration integration test 11.8 seconds.
- Failed attempts: one configure/build sequence outside the correct Developer Prompt failed on missing Windows SDK linker paths and mixed standard-library headers, consuming about 30 seconds. One runtime test build failed on the test fixture's type mismatch, consuming about 70 seconds before correction. The initial unit run exposed two stale expectations and completed in under 1 second.
- No parallel agents or worktree conflicts occurred. The paired worktree remained isolated.
- Future work can save time by starting this worktree from a testing-enabled build directory and invoking all CMake operations under the same VS Insiders developer environment. Public project-query interface changes require a broad module rebuild, so narrow internal hooks should be preferred when they satisfy layering and testability.

## Final Outcome

The MASM generator no longer emits `__ImageBase + Offset`. Confirmed references use the nearest generated C++ global identity and preserve their address addend even when it exceeds the global's declared size. The lookup is bounded and indexed; it does not materialize the project-wide symbol catalog. References without a usable generated global remain diagnosable and cause `compile_ready=false` rather than producing a fabricated variable or pretending the artifact is compile-ready.

Focused MASM unit tests, the SQLite nearest-global integration test, the backend build, and the migration RPC integration test passed. No MASM assembler or final executable build was run for this task. Exact original runtime placement and behavior remain outside this compileability-focused change.
