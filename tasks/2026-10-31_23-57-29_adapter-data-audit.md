# Execution Report: Analyzer Adapter Data Audit

## Task Statement

Audit whether the current analyzer adapter persists every entity produced by `services/analyzers`, with particular attention to whether it writes the same data objects exposed by `AnalysisContext` or skips some. Compare analyzer-owned output collections and fields with the adapter's promotion logic, identify conditional paths and omissions, and report the findings. This is an investigation-only task: do not change implementation or tests.

## Execution Timeline

- 2026-10-31 23:57:29 UTC: Started the read-only audit, recorded the clean worktree, and created this report before source investigation.
- Inspected `AnalysisContext` mutation methods and output getters, compared them with every collection read by `LegacyAnalysisAdapter::run`, and traced representative analyzer data producers.
- 2026-11-01 00:00:55 UTC: Finalized findings and checked the worktree. An unrelated untracked report, `tasks/2026-10-31_23-58-34_listing-address-backed-data.md`, had appeared after the initial clean status; it was left untouched.

## Implementation Details

- **Conclusion: the adapter is not a full mirror of `AnalysisContext`, and its `DataObject` conversion is intentionally partial.** `AnalysisContext::add_string()` first adds a legacy `DataObject` to the `data_` map, then also appends a `StringRecord` to `strings_` (`../services/analyzers/shared/src/analyzer_context.cppm`, lines 2937-3005). `LegacyAnalysisAdapter::run()` reads `legacy_context.strings()` and synthesizes a new `core::DataObject`, but never iterates `legacy_context.data()` (`../runtime/project/analysis/legacy_analysis_adapter.cppm`, lines 530-560). The returned `LegacyAnalysisOutput` contains event drafts and an optional reference publication, not the context itself (same file, lines 161-174 and 917-919), so unconverted context records are discarded when the run ends.
- The new core string object is not byte-for-byte or field-for-field the same legacy data object. `StringRecord` carries address, size, character width, value, type, termination, alignment, and an `existing` flag (`../services/analyzers/shared/src/analyzer_types.cppm`, lines 292-302). The adapter maps address/extent, value, and alignment; it generates a new ID, sets selected/string/provenance fields, and leaves core type state/type at their defaults. It does not preserve legacy type, character width, termination, or `existing`.
- The omitted non-string `data_` entries are produced by real analyzers: relocated-pointer objects in `../services/analyzers/data_reference/src/data_reference.cppm` (line 236), alignment objects in `../services/analyzers/condense_filler_bytes/src/condense_filler_bytes.cppm` (line 247), PDB data in `../services/analyzers/pdb_msdia/src/pdb_msdia.cppm` (line 559), and parsed Microsoft global data in `../services/analyzers/demangler_microsoft/src/demangler_microsoft.cppm` (line 1277). `AnalysisContext::add_address_table()` also creates pointer `DataObject`s and references (same context module, lines 3173-3194); `add_embedded_media()` creates both data and an `EmbeddedMediaRecord` (lines 3199-3217). The adapter does not read `data()`, `address_tables()`, or `embedded_media()`; complete-profile references may still be published separately.
- Other context collections not consumed by `LegacyAnalysisAdapter::run()` include general `symbols()`, `external_symbols()`, `constant_facts()`, `data_archives()`, `external_entries()`, and delayed function-start candidates/properties (`../services/analyzers/shared/src/analyzer_context.cppm`, lines 3777-3855). The adapter has special handling for PDB types and PDB symbols, and names/signatures embedded in function records; that is not equivalent to exporting all generic symbols or all other collections. Some facts may also be represented by separate native loader/analysis paths, which this audit does not claim to exclude.
- Function promotion is also a projection, not a field-for-field copy. It maps identity, name/namespace, no-return, body ranges, instruction starts, blocks, and supported imported PDB signatures; it does not consume legacy stack variables/frame layout, external/thunk metadata, or generic committed signatures. A selected-profile run starts from the existing canonical snapshot and can preserve prior facts, but a complete-profile run starts from a fresh snapshot. Function events are omitted entirely when the resulting body is empty (`../runtime/project/analysis/legacy_analysis_adapter.cppm`, lines 641-758; compare the source `Function` fields in `../services/analyzers/shared/src/analyzer_types.cppm`, lines 218-262 with `../core/domain/function.cppm`, lines 27-69).
- The adapter does promote bookmarks and strings only inside `if (config.promote_legacy_analysis)` (adapter lines 502-560). References are moved to durable set publication only for `complete_profile` (lines 895-915), not a selected partial profile. Function snapshots are only emitted when their resulting body is nonempty (line 755-758).
- `AnalysisContext` itself filters attempted records before they reach any adapter: `add_data()` rejects zero-size, overflowing, unmapped, code-overlapping, overlapping, or duplicate/non-enlarging data (context module, lines 2937-2976). `add_string()` rejects empty/invalid-width/undersized or duplicate strings and stores the string only if `add_data()` accepts its corresponding record (lines 2979-3005). These are analyzer-model admission rules, distinct from the adapter's omission of accepted non-string data.
- No implementation or test files were changed. This report is the only file created by this audit.

## Problems and Resolutions

- None. The audit was read-only apart from this required execution report.

## Validation

- Source comparison only; no build or tests were run because no implementation behavior was changed.
- Initial `git status --short` was clean. Final `git status --short` showed this report and the unrelated untracked report noted above; no implementation or test files were modified.

## Performance and Process Reflection

- Total wall-clock duration: 3 minutes 26 seconds, from 2026-10-31 23:57:29 UTC to 2026-11-01 00:00:55 UTC.
- Estimated time by phase: source investigation, about 2 minutes; report writing and final status check, about 1 minute. The shell runner does not expose per-read timing.
- No builds, tests, retries, tool setup, external waits, parallel agents, or worktree operations were used.
- One unrelated untracked report appeared during the audit. It did not conflict with the inspected source or this report and was preserved without inspection, modification, or deletion.

## Final Outcome

- The adapter does not persist every `AnalysisContext` output. It persists string records as reduced canonical `DataObject`s, but skips the rest of `legacy_context.data()` and several other analyzer-owned collections. The report gives concrete producers, field losses, and profile conditions.
- No implementation changes were made, as requested. Follow-up implementation work is intentionally out of scope for this task.
