# Recording Schema Snapshot Stability

## Task Statement

Investigate why recording-schema snapshot files appear in the current diff and whether their filenames change across test runs, causing duplicate files to accumulate. Determine whether schema snapshots can use stable, human-readable function names, whether this should apply only to tests or to general snapshot behavior, implement the appropriate change if supported by the evidence, and run the relevant tests repeatedly to assess snapshot stability.

## Execution Timeline

- 2026-11-30 11:09:36 UTC - Started investigation and created this report.
- About 11:15 UTC - Traced production schema paths to `trace_test_snapshot_rpc.cppm`: the filename is an FNV-1a hash of the canonical serialized schema bytes. The RPC reuses an identical schema path and creates a new immutable path only when schema content changes.
- About 11:20 UTC - Audited the checked-in integration goldens: 171 hash-named schema files existed, only 64 were referenced by current snapshot JSON, and 107 were orphaned. The current diff added 38 further hash-named files.
- About 11:25 UTC - Changed the integration comparison helper to normalize persisted test-golden links to `schemas/<golden_name>.schema.json`, retaining content-addressed paths in the real RPC output and verifying that actual generated schema file as before.
- About 11:30 UTC - Ran the 30 scenario snapshot tests in REWRITE (all passed, 85.32 seconds) and the 50-function native-report catalog test (passed, 52.12 seconds). Migrated all snapshot goldens to stable linked paths and removed obsolete hash artifacts.
- About 11:34 UTC - Rebuilt the RPC integration target in VERIFY, then ran the complete 31-test recording-schema subset three times. Every run passed; the 255-file corpus fingerprint was identical after runs one and two.
- About 11:43 UTC - Changed native-report golden names from RVAs to sanitized recovered function names; validated the selected 50 names produce unique filename stems. Removed 60 obsolete address-keyed report snapshot pairs and their old linked schema copies.
- About 11:48 UTC - Rebuilt the changed RPC test module, ran the catalog test four times after switching to function names, and ran all 31 focused tests once more. All passed; the final 225-file corpus fingerprint matched before and after the combined run. `git diff --check` passed.

## Implementation Details

- Production snapshot recording remains content-addressed in [runtime/rpc/service/trace_test_snapshot_rpc.cppm](../runtime/rpc/service/trace_test_snapshot_rpc.cppm): the 64-bit FNV-1a hash uses the complete serialized schema bytes. The path remains stable for identical schema content and changes for a genuinely different schema, preserving immutable versions for runtime snapshots that may refer to earlier schema revisions.
- Test golden comparison is now independent of that runtime hash in [backend_service_snapshot_tests.cppm](../services/test_snapshots/tests/integration/backend_service_snapshot_tests.cppm). It validates and reads the actual RPC-linked schema, normalizes only the checked-in snapshot's `schemaPath` to its stable scenario name, and writes one linked schema golden under that name.
- The native-report catalog now derives its 50 golden stems from recovered function names instead of relative entry addresses. A uniqueness assertion prevents collisions in the selected catalog.
- Migrated 85 snapshot JSON files to named linked schema paths, retained 75 active scenario/catalog snapshot sets, deleted 171 content-hash linked schema copies (including 107 pre-existing orphans), and removed 10 obsolete address-keyed catalog snapshot sets. The checked-in `schemas` directory now contains 75 stable linked files and no `recording-schema-<hash>.schema.json` files.

## Problems and Resolutions

- The content-addressing mechanism itself was not causing a new file on every repeated run: it hashes schema bytes and reuses the path for identical content. Repeated fixture/schema changes had accumulated stale content-hash files in the test golden folder because the test helper only wrote the new path and never pruned old copies. Test-only stable scenario/function links remove that repository-level accumulation without changing the runtime artifact contract.
- The native-report catalog originally used relative addresses in golden filenames. The selected 50 recovered function names sanitize to 50 unique filesystem-safe stems; the test now asserts uniqueness at runtime.
- Two early PowerShell fingerprint commands failed in under one second: one had invalid pipeline syntax, and one used `SHA256.HashData`, which is unavailable in the installed PowerShell/.NET runtime. Replaced them with a sorted manifest and `SHA256.Create().ComputeHash`.
- The first `git rm` attempt failed because these generated snapshot files already had staged changes; the non-forced command did not modify files. Re-ran a path-limited forced removal after verifying every hash file was unreferenced. An initial guard expected 180 tracked address-keyed files but found 120; inspection showed the remaining 60 linked copies were untracked outputs, which were then removed by exact path.

## Validation

- `cmake -S . -B build -DBUILD_TESTING=ON -DRECODE_TEST_SNAPSHOT_MODE=REWRITE` - passed in 8.73 seconds. `cmd /c build\run-target-vsenv.bat recode_runtime_rpc_tests` - passed in about 157 seconds, 432 build steps.
- `cmd /c build\run-one-gtest-vsenv.bat C:\RE\re\build\runtime\rpc\tests\recode_runtime_rpc_tests.exe "SchemaSnapshotIntegrationTest.*:AdditionalAnalyzerSnapshotExamples/*:RestoredSnapshotScenarios/*"` - REWRITE pass, 30/30 in 85.32 seconds.
- `cmd /c build\run-one-gtest-vsenv.bat C:\RE\re\build\runtime\rpc\tests\recode_runtime_rpc_tests.exe BackendServiceIntegrationTest.SnapshotCreationNativeReportCatalogContainsFiftyTraceExecutedFunctions` - REWRITE pass, 50 report/schema pairs in 52.12 seconds.
- `cmake -S . -B build -DBUILD_TESTING=ON -DRECODE_TEST_SNAPSHOT_MODE=VERIFY` - passed in 5.69 seconds. `cmd /c build\run-target-vsenv.bat recode_runtime_rpc_tests` - passed in about 157 seconds, 432 build steps.
- The combined VERIFY filter `SchemaSnapshotIntegrationTest.*:AdditionalAnalyzerSnapshotExamples/*:RestoredSnapshotScenarios/*:BackendServiceIntegrationTest.SnapshotCreationNativeReportCatalogContainsFiftyTraceExecutedFunctions` passed 31/31 three consecutive times in 139.35, 160.88, and 171.36 seconds. The 255-file manifest fingerprint after runs one and two was `6CFDD30CD1A04E03E876902A146DD5C0ABE9863E7731F392E68EB2D67FE9E459`.
- After changing native-report stems to function names, `cmd /c build\run-target-vsenv.bat recode_runtime_rpc_tests` passed incrementally in 19.10 seconds. The single 50-function catalog test passed four times (one VERIFY baseline creation followed by three repeated VERIFY runs: 57.88, 53.99, 61.34, and 52.14 seconds); a final combined 31-test VERIFY pass completed in 168.93 seconds.
- The final 225-file manifest (75 snapshots, 75 root schema goldens, and 75 stable linked schema files) fingerprint was `5E26BA02EF78358F0245C0ECA97ECAA32457D987EC0359984B1E89773CE613F7` before and after the final combined run. All 75 snapshot links resolved; zero hash links, broken links, or address-keyed catalog names remained. The native-report catalog contained 50 named goldens. `git diff --check` passed.

## Performance and Process Reflection

- Total wall-clock duration was about 39 minutes 16 seconds (11:09:36-11:48:52 UTC). Investigation and artifact/reference audit took about 10 minutes; implementation and golden migration about 6 minutes; CMake configuration and builds about 5.5 minutes; the focused test executions consumed 1003.3 seconds (16 minutes 43 seconds). Remaining elapsed time was tool/runtime overhead and waiting on the same sequential test process.
- The initial code change caused one broad CMake rebuild in REWRITE (about 157 seconds) and one in VERIFY (about 157 seconds); the subsequent naming-only source edit rebuilt the RPC test target incrementally in 19.10 seconds. The three complete 31-test VERIFY passes were intentionally sequential; the native-report catalog received additional isolated repetitions after its filename strategy changed.
- Each of the 30 scenario cases passed in REWRITE once and in the three complete VERIFY rounds before the catalog-only naming adjustment. The 50-function catalog passed in REWRITE once, then in three complete VERIFY rounds, then four focused VERIFY runs and the final combined VERIFY run. No concurrent tests or agent/worktree conflicts occurred.
- A faster iteration could keep separate build trees for REWRITE and VERIFY to avoid recompiling dependencies when changing the snapshot compile definition; this task reused the existing configured build, so the two mode switches each triggered a broad rebuild.

## Final Outcome

- Production RPC recording schemas retain content-addressed immutable filenames; identical schema bytes reuse the same path. The accumulating files were stale test goldens, not a fresh file generated on every identical run.
- Test snapshots now link to stable scenario/function-named schemas. Native-report snapshot names use recovered function names, and obsolete hash/address-based golden files were removed.
- Repeated recording-schema tests passed and produced byte-identical goldens across repeated runs. No production behavior changed, and no commit was created.
