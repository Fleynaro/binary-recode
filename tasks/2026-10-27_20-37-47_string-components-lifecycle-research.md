# String Component Lifecycle Research

## Task Statement

Conduct a new authorized, read-only investigation exclusively in `C:\RE\wt\analyzer-oracle-min\re`; do not implement. Investigate the lifecycle of a minimal defined STRING COMPONENT representation for nested strings in PE structure data (MZ `char[2]`, PE `char[4]`, section Name `char[8]`), including data deletion/replacement, cache serialization and restore/export, indexed queries, and CLI StringsOracle inventory. The main agent is implementing header/loader initialization; do not edit shared source, tests, or CLI, and do not duplicate that header extent study. Analyze `analyzer_context.cppm`, `analyzer_context_cache.cppm`, `cache.cpp`, and StringsOracle. Evaluate the proposed sparse `map<owner Address, sorted bounded vector<DataObject>>`: components share their parent address space without becoming top-level overlapping data; `defined_string_at(Address)` should use ordered owner lookup plus bounded local children; aggregate/full-inventory iteration should include ordinary and component strings; do not build a global index by scanning the listing. Inspect all `data_` deletion/replacement and snapshot paths, actual Glaze BEVE schema evolution, required tests and resource estimates at the planning baseline. Consider the provided Ghidra 12.3 StringsOracle evidence at `build/analyzer_parity_audit_20261027/ascii_ghidra_123/strings.json`: records increased from 14 to 21, seven new entries (five nested header strings plus nine imported C strings as worded in the user note). Return exact source-line recommendations, lifecycle pitfalls, and tests/files. Create only this execution report and a detailed supporting design report in `services/analyzers/shared/review/` using a UTC date-time filename. No builds, tests, or source edits.

## Execution Timeline

- 2026-10-27 20:37:47 UTC: Started in the specifically authorized analyzer worktree, read its `AGENTS.md`, recorded HEAD `f9c6dbf4`, and observed staged concurrent changes from the main audit/fix work. No shared file will be edited.
- 2026-10-27 20:38 UTC: Informed the main agent that this pass is limited to data ownership lifecycle, cache/schema paths, and string inventory/query integration; header initialization remains out of scope.
- 2026-10-27 20:39-20:44 UTC: Traced all direct `data_` insert/replace/erase/merge operations, cache snapshot moves and BEVE schema checks, phase cache key and observer replay, StringOracle point/final inventory paths, and the supplied 21-row Ghidra artifact. Sent lifecycle/schema and count reconciliation notes to the main agent.
- 2026-10-27 20:44-20:46 UTC: Wrote the detailed design report with owner/API invariants, cache migration, CLI integration, test recommendations, and bounded storage estimates; verified final worktree status without changing concurrent files.
- 2026-10-27 20:46:06 UTC: Completed the report and final read-only status check.

## Implementation Details

Investigation-only. No source, test, CLI, build, or schema changes are authorized. The only intended additions are this execution report and a detailed Markdown design review under `services/analyzers/shared/review/`. Recommendations will favor bounded, owner-scoped metadata and will name all mutation and serialization lifecycle points that must be updated together.

## Problems and Resolutions

- Initial exact and broad file globs returned no matches for the user-named cache and StringsOracle paths. Reading the actual parent directories and searching source text identified `analyzer_context_cache.cpp`, `analyzer_manager_cache.cpp`, and `StringOracleIndex` in `analyzer_cli_oracle.cppm`. This was a pattern/path mismatch, not an infrastructure or source failure.
- The initial and final `git status --short` showed extensive staged concurrent analyzer changes, including shared source/tests, plus concurrent untracked audit reports. They belong to the main/parity work and are explicitly out of scope; they were preserved. Only the two requested Markdown files are untracked additions from this task.

## Validation

- Source and data-file inspection only. No build, test, CLI execution, formatter, or static analysis will be run, per task instructions.
- Read the supplied `strings.json` as existing evidence only. Confirmed before 14 = five nested header rows plus nine imported `TerminatedCString` rows; after 21 = those 14 plus seven rows in `added`. Oracle/build outputs were not altered.
- Confirmed final status still contains parallel staged changes and exactly two untracked additions from this task: this execution report and the supporting review. No source files were changed by this task.
- Validation result: lifecycle, schema, and integration recommendations are source-level only. Build 0 runs, tests 0 runs, CLI 0 runs; no runtime validation is claimed.

## Performance and Process Reflection

- Start time: 2026-10-27 20:37:47 UTC. End time: 2026-10-27 20:46:06 UTC. Total wall-clock duration: 8 minutes 19 seconds.
- Estimated allocation from tool/session timeline: source/artifact investigation 5 minutes 50 seconds; report editing and cross-checking 2 minutes 15 seconds; waiting/output/status overhead 14 seconds. Build, tests, and CLI work 0 seconds. These phase durations are estimates, not profiled timings.
- Validation command counts: `git status --short` 2 runs (about 1 second each, estimated), `git rev-parse --short HEAD` 1 run (under 1 second), build 0, tests 0, CLI 0, static analysis 0, formatting 0. About 12 unsuccessful filename-pattern searches returned no matches (not command errors, under 1 second each); parent-directory reads and source grep found the actual files, with roughly 30 seconds of search/setup overhead included in the investigation estimate.
- No tests or builds were repeatedly run. Their omission was explicit authorization scope, not infrastructure unavailability. No code command failed. Parallel agents changed/staged shared files while this investigation ran; this task made no overlapping edits, rebases, or blocked-file requests.
- Directory listing plus targeted `grep` was faster and more reliable than repeated guessed filename globs. The inspection stayed on cache/data/CLI integration and the supplied artifact, avoiding duplicate PE header extent work assigned to the main agent.

## Final Outcome

Completed the read-only lifecycle/schema/CLI investigation and created [the supporting design report](../services/analyzers/shared/review/2026-10-27_20-37-47_string-component-lifecycle-design.md). The report provides sparse owner-map/API recommendations, all current mutation/restore sites, BEVE schema/key migration, StringOracle and dossier integration, focused tests, and bounded memory/disk estimates. No source, test, or CLI changes and no runtime validation were performed. Parallel staged work was preserved; no full feature parity claim is made.
