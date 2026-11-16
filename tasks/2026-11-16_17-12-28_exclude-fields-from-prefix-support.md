# Exclude Fields from Namespace Prefix Support

## Task Statement

Investigate why the generated PDB source places `TYPEDESC` in a separate namespace even though the user observes only one relevant entity with that prefix. Ensure namespace-prefix frequency is computed from eligible project entities only: types, functions, globals, and namespace entities. Struct/class fields and other member records must not contribute support. Apply the correction consistently to GZF migration and PDB analysis/materialization, add regression coverage, and preserve the existing frequency threshold and generic prefix inference behavior.

The user attached a screenshot of the generated `types/ghidra/tag/TYPEDESC/TYPEDESC.h`. It shows a `tag` namespace with `ARRAYDESC` and `TYPEDESC_`, plus a nested `TYPEDESC` namespace containing `TYPEDESC_u_0`; the listing shows one struct result, a second nested type result, and eight fields. The screenshot raises the possibility that fields or member-derived names are inflating the prefix count.

The user also stated that `dev:extension:migration` is currently running and they are inspecting it. Do not launch another profile instance as part of this task.

## Execution Timeline

- 2026-11-16 17:12:28 UTC — Started investigation and created this report.

Additional milestones:

- Investigated why `TYPEDESC` gained a nested namespace despite only one relevant aggregate: member fields and repeated containing-namespace path components were contributing support votes.
- Updated shared inference and both ingestion paths (GZF and PDB) to use deduplicated eligible entity observations. Added regression cases for field exclusion, namespace deduplication, and independent prefix evidence.
- Updated affected integration expectations and native function/type report snapshots after corrected namespace assignments changed emitted symbol names and paths.
- Ran the first complete backend suite (`.\build.bat all --test`): build completed, but four tests failed. Iterative focused checks isolated changed expectations and a report canonicalization issue; the PDB/GZF and report checks were then corrected.
- Ran a later complete verify suite (`.\build.bat all --test --snapshot-mode=verify`): 69/71 CTest targets passed in 323.67 seconds. The failures were a GZF test comparing a qualified name after prefixing it twice, and a scheduler-dependent FrameHandler report ABI spelling.
- Fixed the GZF comparison helper to avoid double qualification. Extended report canonicalization to cover both function-body and Markdown signature spellings for equivalent 32-bit and zero-extended 64-bit FrameHandler state results.
- 2026-11-16 19:53 UTC — Focused native report verification passed (1/1 CTest target, 62.93 seconds). The GZF archive RPC check passed (7/7 CTest targets, 44.24 seconds). Started the final full backend suite in verify mode; 60/71 targets had passed at the latest update.
- 2026-11-16 20:02 UTC — Final `.\build.bat all --test --snapshot-mode=verify` passed all 71/71 CTest targets in 404.99 seconds. `git diff --check` returned success. The final implementation and report are ready to commit.
- 2026-11-16 20:04 UTC — Committed the implementation, regression coverage, refreshed report snapshots, and execution report as `e3e05e7f` (`Exclude member fields from prefix namespace support`). The worktree is clean.

## Implementation Details

The shared prefix inference now counts an observation only when it represents an eligible project entity. Namespace path components carried as context by another entity no longer vote repeatedly; namespace nodes are collected and deduplicated as their own entities. The threshold therefore reflects independent types, functions, globals, and namespace entities, not the number of fields or the number of symbols located beneath a namespace. See [entity_namespace_inference.cppm](../core/domain/entity_namespace_inference.cppm) and [domain_tests.cppm](../core/tests/domain_tests.cppm).

GZF migration classifies supported type records and symbols before building prefix evidence. Primitive and wrapper records, member components, and ordinary labels are excluded; actual type, function, global, and deduplicated namespace entities contribute. Namespace evidence uses a temporary SQLite-backed set/query so deduplication does not require an in-memory set proportional to every symbol or a per-symbol scan of saved data. See [gzf_source_file_grouping.cppm](../services/migrators/ghidra/gzf/gzf_source_file_grouping.cppm) and [gzf_entity_extractor.cppm](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm).

PDB analysis derives votes from deduplicated named types, functions, globals, and namespace symbols. It does not count struct/class fields or namespace context duplicated across children. Inferred spelling is applied when resolving imported fallback signatures so references continue to point at moved types. See [legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm) and [project_tests.cppm](../runtime/project/tests/project_tests.cppm).

GZF, PDB, source-map, rename, and report expectations were adjusted for corrected paths. Checked-in native reports were refreshed to match the new entity namespaces. The report snapshot test canonicalizes known scheduler-dependent FrameHandler ABI aliases without changing production output.

## Problems and Resolutions

- **Fields inflated prefix support.** Member-derived names were treated as separate signals. Resolved by collecting evidence only from eligible independent entity families and adding field-exclusion tests.
- **Namespace paths were repeatedly counted through descendants.** Namespace components had been inferred from every child spelling. Resolved by counting namespace records once as entities and treating containing paths only as context.
- **GZF archive test double-qualified an already-qualified expected name.** Its helper unconditionally prepended `::` to `engine::Entity_`, producing `::::engine::Entity` while output was correct. Resolved by adding the prefix only when the spelling is not already qualified.
- **Report verification varied with parallel FrameHandler decompilation order.** Equivalent `int4` and zero-extended `uint8` state signatures produced different report metadata and bodies. Resolved with a narrow test normalizer and regression comparison covering the report signature and body; production report generation remains unchanged.
- **An early full-suite run failed four tests.** The later 69/71 run narrowed remaining failures to the two issues above; targeted reruns after correction passed. Final full-suite result is pending.
- **RPC build emitted CMake module-location disagreement diagnostics during the focused GZF run.** The build continued, produced the RPC test executable, and exited successfully with all seven selected CTest targets passing. No repository change was needed for that tooling diagnostic.

## Validation

- Passed focused `EntityNamespaceInference` domain tests for independent-prefix votes, namespace de-duplication, and exclusion of field/member observations.
- Passed GZF migrator tests and the archive migration integration test after the eligibility changes.
- Passed focused PDB imported-signature checks, including resolution of inferred namespace-qualified fallback types.
- Passed focused RPC checks for source-map lookup, type editing, and namespace rename after updating inferred paths.
- Refreshed native report snapshots in rewrite mode and ran the complete native report-generation check.
- Initial complete run: `.\build.bat all --test` — build completed; 4 tests failed before subsequent focused fixes. Elapsed 462.69 seconds.
- Complete pre-final verify run: `.\build.bat all --test --snapshot-mode=verify` — 69/71 CTest targets passed; CTest elapsed 323.67 seconds. The two failures and fixes are recorded above.
- Passed `.\build.bat integration --test --snapshot-mode=verify --gtest_filter=ReportSnapshotCanonicalizationTest.FrameHandlerAbiSpellingsNormalizeConsistently:NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` — 1/1 CTest target, 62.93 seconds.
- Passed `.\build.bat rpc --test --snapshot-mode=verify --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` — 7/7 CTest targets, 44.24 seconds.
- Final `.\build.bat all --test --snapshot-mode=verify` — passed all 71/71 CTest targets; CTest elapsed 404.99 seconds.
- `git diff --check` passed; Git printed only its configured LF-to-CRLF notices for changed files.
- The user said `dev:extension:migration` was already running; this task did not start, stop, or interact with that profile.

## Performance and Process Reflection

The task began at 2026-11-16 17:12:28 UTC and was committed at 20:04:10 UTC, for 2 hours 51 minutes 42 seconds. Most elapsed time was investigation, implementation, and waiting for broad validation. Full backend command counts and measured times: `.\build.bat all --test` ran once and took 462.69 seconds before focused corrections (four failures); `.\build.bat all --test --snapshot-mode=verify` ran twice, with the first CTest phase taking 323.67 seconds (69/71) and the final CTest phase taking 404.99 seconds (71/71). The native report integration command ran twice: an initial 48.30-second CTest failure exposed missing signature-line canonicalization, and the corrected run passed in 62.93 seconds. The focused GZF archive RPC command passed once in 44.24 seconds. Focused domain, GZF, PDB, source-map, type-edit, and rename checks were each used during iteration; their individual timings were not retained in the command output. The initial full run was expensive but appropriate to expose cross-module effects; later iterations used focused targets, then one final full suite. The report test processes hundreds of generated reports and takes about a minute, so it was rerun only after canonicalizer edits were complete. No parallel agents or worktree conflicts were used. Free C: space was approximately 21.46 GB before the final suite. The active migration profile was left untouched.

The main avoidable cost was discovering test-only report nondeterminism after the broad suite. A faster iteration would isolate and stabilize the changed report fixture before the first full backend run, then run focused GZF/PDB/report gates followed by one final complete suite.

## Final Outcome

All requested counting corrections are implemented for both GZF migration and PDB analysis. The final backend suite passed 71/71, focused migration and report checks passed, the required report is complete, and the work is committed as `e3e05e7f`.
