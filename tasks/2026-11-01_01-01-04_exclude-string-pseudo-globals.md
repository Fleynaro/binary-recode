# Task Execution Report: Exclude String Pseudo-Globals

## Task Statement

Keep string-backed data objects in the listing as string values rather than presenting them as global variables named after the string. Do not emit those string objects as declarations in generated `.h` files. Determine whether the database currently stores the string contents as a symbol name, and make the necessary distinction explicit in the implementation.

The user attached a screenshot of ReCode with a Global Search query `fri` and string results such as `Fri` and `Friday`. In the `.rdata` listing, an address row around `0x14000C980` is labeled `TerminatedCString`, but its operand/value displays `s_dddd_MMMM_dd_yyyy = s_dddd_MMMM_dd_yyyy` instead of the string contents. The adjacent `default.h` contains `extern std::uint8_t s_...[];` declarations with `Symbols:<id>` comments; red arrows point to these generated symbol names. The request is to keep the literal as listing data and omit it from generated headers.

## Execution Timeline

- 2026-11-01 01:01:04 UTC: Started source investigation and created this report.
- 2026-11-01 01:11:36 UTC: Confirmed the database separates `Symbol.name` from `DataObject.value/display`; source headers consume the former, while string search/listing uses the latter. Began filtering generated header text by selected string-object addresses and hiding only the string's symbol label in Listing.
- 2026-11-01 about 01:15 UTC: The first compile found that core `DataTypeKind` has no string enumerator. Switched classification to the persisted `DataObject.string_value` fact, which is the model's authoritative string marker.
- 2026-11-01 about 01:24 UTC: Added address-batched string metadata, the header renderer filter, literal-only listing presentation, a generated-header manifest schema bump, and unit/GZF integration coverage.
- 2026-11-01 01:50 UTC: Final focused RPC build and tests passed.
- 2026-11-01 01:51 UTC: Completed the final diff, disk, and report review.

## Implementation Details

The project persists a stable symbol identity and `Symbol.name` separately from the string object's `DataObject.value` and `display`. `backend_source_rpc.cppm` merges address-backed typed `Symbol` records into the source inventory, and `text_builder.cppm` renders that inventory as `extern` declarations. The implementation now loads selected string-object roots from typed-global addresses in batches of at most 512 through the `data_objects_by_range` index, keeps only resulting string addresses in the bounded source-metadata snapshot, and filters only generated header text; symbol identities remain in the repository for reference resolution.

The listing decorator now treats selected `DataObject.string_value` records as literal rows: it removes the generated `symbolName`/`globalId` label and matching automatic end-of-line symbol comment while preserving the decoded `value`. The data and symbol records are not renamed or deleted. The generated global-header manifest schema is version 2 so the next shared-header publication will not accept a version-1 renderer cache. Unit and GZF integration tests verify header omission, ordinary-global preservation, schema-version output, and literal-only listing presentation.

## Problems and Resolutions

- An initial implementation tried to classify strings with `core::DataTypeKind::string`, but the core enum has no such value; stringness is a separate `DataObject.string_value` flag. The compile failure was corrected by using the persisted flag and an address-indexed metadata lookup.
- An experimental stale-manifest test used a direct `std::ofstream` against a generated read-only file; `GeneratedSourceRepository::write_generated` is required to preserve the generated-file permission contract. Further tests showed that passive project open, `workspace/initialize`, and `source/tree` inventory reads do not themselves call `publish_project_headers` when there is no queued source work. The test was narrowed to verify schema-2 manifest output during header publication rather than claim that a passive tree read refreshes an existing header.
- A later temporary integration-test variant held the generated manifest open while the publisher tried to replace it, causing a Windows `Access is denied` error. The open handle was corrected during investigation; stale-file mutation assertions were ultimately removed after identifying the actual publication lifecycle.
- The preserved CMake/Ninja tree continues to emit nonfatal module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`; focused build and test execution completes successfully.

## Validation

Validation commands and outcomes:

- `build.bat rpc --test --gtest_filter=RuntimeRpcTypeRendering.OmitsStringBackedGlobalDeclarations:BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive`: the final run passed in 27.25 seconds; CTest reported 3/3 tests passed and the RPC integration executable completed in 11.89 seconds. The GZF test verifies `engine_banner` is omitted while `engine_state` remains, a string listing row has no `symbolName`/`globalId` and retains its decoded value, and a newly generated header manifest records schema version 2.
- The filtered native build/test command was invoked 10 times across implementation iterations. The first compile failure took about 25 seconds; temporary manifest test failures took roughly 10–31 seconds each and included a read-only file, a duplicate local variable, and attempts to refresh through project/tree operations that do not publish headers when no source task is queued. These were corrected or removed as test setup assumptions; the final source-specific cases passed.
- `git diff --check`: passed on final review; Git emitted only LF-to-CRLF working-copy warnings for backend files.
- No frontend files changed. No full RPC suite, all-target C++ build, or 200,000-function/10-million-instruction/500,000-reference benchmark was run.
- Source-metadata string lookup cost is `ceil(T / 512)` exact-address SQL batches for `T` typed global symbols; each result batch is at most 512 selected objects and uses the leading address columns of `data_objects_by_range`. Only string-root keys are retained in the metadata cache, and their estimated memory is included in its existing budget. No unbounded DataObject scan or disk growth is introduced.

## Performance and Process Reflection

- Total wall-clock duration: approximately 50 minutes 39 seconds, from 2026-11-01 01:01:04 UTC to 2026-11-01 01:51:43 UTC.
- Time by phase estimated from milestone intervals: investigation approximately 10 minutes; implementation and test iteration approximately 29 minutes; native builds/tests approximately 10 minutes in aggregate; final report/diff closure approximately 1 minute. Precise edit-versus-investigation time was not separately instrumented.
- Validation remained focused on the header renderer and actual GZF string/listing path. The filtered native build command ran ten times; the first full target rebuild took about 4 minutes 3 seconds, subsequent retries were incremental, and the final run took 27.25 seconds. No full suite was run.
- Free disk was approximately 87.9 GB before native retries and 81.7 GB at final review. The existing build tree was retained; temporary GZF directories were cleaned by the integration fixture.
- Development overhead was dominated by an incorrect type-model assumption and an over-scoped legacy-manifest test. The CMake module-location diagnostics were nonfatal. No worktree or merge conflict occurred; previously staged changes were left untouched.
- A similar task would be faster by confirming string identity in `DataObject.string_value` and tracing the shared-header publication trigger before designing a project-reopen refresh test. A separate asynchronous refresh path for idle projects needs its own lifecycle/performance design rather than forcing global header work into project open or a synchronous RPC.

## Final Outcome

The generated `default.h` omits declarations at selected string-data addresses while retaining those symbols and references in the database. Listing string rows show the literal value without exposing `symbolName` or `globalId`. The database identity was not changed: `Symbol.name` contains the synthesized identifier such as `s_dddd_MMMM_dd_yyyy`, and the actual text is stored separately in `DataObject.value/display`.

The global-header manifest schema is now version 2, so the next `publish_project_headers` invocation will not reuse a version-1 cache. Existing generated headers are not refreshed by passive `project/open`, `workspace/initialize`, or `source/tree` inventory reads when no source work is queued; they update on the next shared-header publication, such as migration or a decompilation publication. No new background refresh task was added because that would require a separate queue/lifecycle design and could put project-wide symbol work on the interactive open/RPC path.
