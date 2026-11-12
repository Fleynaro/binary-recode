# End-to-End Integration

[`end_to_end_tests.cppm`](end_to_end_tests.cppm) uses [`services/analyzers/tests/data/test_analyzers_integration.exe`](../../services/analyzers/tests/data/test_analyzers_integration.exe) as the primary executable fixture. It opens a project through the native facade, loads PE state and exported function seeds, decodes instruction bodies through the Sleigh service, runs scheduler-backed analysis, queries the current projection, and submits a stable-random sample of up to 10 `Task<Result<Decompilation>>` operations. Its exact `FUN_1400013A0` regression verifies that the `JZ` target at `0x1400013C3` survives event persistence as a separate block with branch and fallthrough successors.

[`report_generator.cppm`](report_generator.cppm) owns the shared report structure, SQLite extraction, deterministic seed/sampling, limits, signatures, variables, bytes, instruction metadata, regions, symbols, event payloads, references, data objects, control flow, diagnostics, and decompilation source. The current limits are 50 functions, 10 decompilations, 1000 decoded instructions, 200 SQLite instruction rows, 100 event records, 100 characters per text cell, and 10000 characters per decompilation artifact.

The test writes [`full_pipeline_report.md`](../../build/test-reports/full_pipeline_report.md), retains the inspected project at [`project/projection.sqlite`](../../build/test-reports/project/projection.sqlite), and checks the complete generated Markdown against [`FullPeRuntimePipelineProducesProjectionAndReport.md`](reports/FullPeRuntimePipelineProducesProjectionAndReport.md) through the shared snapshot helper. The writer uses canonical LF newlines and removes trailing whitespace. Snapshot mode and first-run baseline behavior are documented in [`../README.md`](../README.md).

[`end_to_end_tests.cppm`](end_to_end_tests.cppm) also contains the full native function-report generation scenario
previously owned by runtime RPC tests. Its `NativeFunctionReportGenerationTest` fixture creates an isolated production
`BackendService`, runs the selected analyzers against the full PE and adjacent PDB, and writes all function reports,
current type reports, and `SUMMARY.md` to `build/test-reports/native-function-report-generation`, where it compares
every Markdown artifact with the checked-in snapshots in
[`reports/native-function-report-generation`](reports/native-function-report-generation). Type reports are generated
through bounded 64-descriptor pages and stored under `types/`. Pointer and array wrappers are omitted. Filenames use
lowercase sanitized type names, and descriptors that collide after sanitization are combined into one Markdown file.
Function reports link to reportable return, parameter, and variable types by display name; pointer and array uses stay
readable without links. Type pages link field and signature uses by name without showing stable IDs, omit revision and
the `Referenced types` section, and end with C++ rendered by the same type-header builder used for source artifacts,
restricted to the report's single type even when its project header is shared with other entities.
The fixture verifies relative links, collision merging, stale report removal in rewrite mode, and the final generated
code section for each type.
The integration executable links `ReCode::RuntimeRpc` so this architecture-level test exercises the runtime report
endpoints directly. Per-function reports omit `Memory blocks` and show direct caller/callee counts above the expandable
relationship links. Snapshot mode is shared with the decompiler and runtime tests.
Snapshot comparison canonicalizes the documented scheduler-dependent ABI spellings for locale and FLS helper calls;
the raw generated reports under `build/test-reports` retain the recovered spelling from that run.
