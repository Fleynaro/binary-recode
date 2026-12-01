# Reanalyze With Undefined Entry References Disabled

## Task Statement

Run the `dev:extension:test_analyzers_integration_no_pdb` migration profile against a fresh project directory, then enqueue a repeat analysis with the Undefined Function Coverage analyzer's required-entry-reference option disabled. Verify that the three NOP locations become function records without the `undefined` flag, and correlate the stored entities with Grafana telemetry.

The user refers to the NOP at `0x14000B6DF` from the prior investigation and expects the other two analogous NOP cases to appear in the same run.

## Execution Timeline

- 2026-11-29 23:37 UTC: Began the profile reproduction; checked the launcher/package command, project paths, archive, prebuilt isolated backend, and disk headroom.
- 2026-11-29 23:38 UTC: Started the migration-mode Extension Development Host against fresh project directory `C:\RE\projects\test_analyzers_integration_no_pdb_flag_off_20261129` using the profile's GZF source archive and the isolated diagnostic backend.
- 2026-11-29 23:39 UTC: Verified the migrated project was ready, then called `analysis/start` for only `undefined-function-coverage` with `requireEntryReference=false`. Task 75 completed on attempt 1; committed revision advanced from 6230 to 6239.
- 2026-11-29 23:40 UTC: Queried the SQLite functions projection and bounded listing ranges, confirming three NOP-backed records have `undefined=0`. Grafana Tempo task 75 showed three coverage fallbacks and four inferred candidates.
- 2026-11-29 23:44 UTC: Completed the execution report. The task timestamp records the actual 23:37 UTC start; report creation was delayed until the reproduction was finished.

## Implementation Details

No source code changed. The package script hardcodes the project directory and rebuilds the regular backend, so the profile was run through the same `launch-real-extension.mjs --migration --source ... --project-dir ...` launcher stage with a fresh directory and the already-built isolated backend at `build-diagnostic2/recode-backend.exe`. This avoided replacing the backend currently locked by the user's running host while exercising the actual migration launch path.

The second pass was submitted through authenticated runtime RPC:

```json
{
  "analyzerIds": ["undefined-function-coverage"],
  "settings": {
    "undefined-function-coverage": {"requireEntryReference": false}
  }
}
```

SQLite query against `.recode/runtime/projection.sqlite` returned seven analyzer-created function records: four with `undefined=1` and exactly three with `undefined=0`:

| Entry | Body end | Listing instruction | `undefined` | Provenance |
|---|---|---|---:|---|
| `0x14000B6DF` | `0x14000B6DF` | `NOP` (`90`) | 0 | `undefined_function_coverage` |
| `0x140008683` | `0x140008683` | `NOP` (`90`) | 0 | `undefined_function_coverage` |
| `0x1400046AB` | `0x1400046AB` | `NOP` (`90`) | 0 | `undefined_function_coverage` |

The listing rows show the first NOP separated from the following body of `FUN_14000B65C`; the second is immediately before a CALL that belongs to `FUN_140008500`; the third is immediately before the existing function header at `0x1400046AC`. All three NOPs are independently owned by one-byte `coverage-fallback` functions.

The other four created functions are at `0x140002090`, `0x1400020A0`, `0x1400020B0`, and `0x1400020C0`; each is persisted with `undefined=1`.

## Problems and Resolutions

- The public `dev:extension:test_analyzers_integration_no_pdb` package command hardcodes its project directory, which could reuse an existing migration. Used the same migration launcher stage with an explicitly fresh sibling directory.
- The normal backend build target is locked by another running process. Used the existing isolated diagnostic backend, which was built from the patched source, instead of stopping or replacing the user's backend.
- The canonical `instructions` SQL table does not directly hold migrated listing rows; the project uses chunked Listing storage. Confirmed the three mnemonic/byte pairs through bounded `listing/resolvePosition` and `listing/range` RPC requests instead.
- A full Grafana trace contains thousands of spans and exceeded the direct output budget. Searched Tempo by `recode.task.id=75`, then extracted only analyzer spans and relevant attributes from the trace. This preserved the useful evidence without flooding the report.

## Validation

- Migration launcher: `node tools/launch-real-extension.mjs --migration --source C:\Users\Fleynaro\test_analyzers_integration_no_pdb.exe.gzf --project-dir C:\RE\projects\test_analyzers_integration_no_pdb_flag_off_20261129`; completed and opened project `migration-project-477626499724700` in ready state.
- RPC `analysis/start`: analyzer `undefined-function-coverage`, `requireEntryReference=false`; returned task 75, later reported `completed`, attempt 1. Runtime was approximately 4.84 seconds from the Grafana `task_queue.analysis_run` span.
- Grafana Tempo trace `4f350d020d2a5afebe18f074ea3de21a`: `analyzer.undefined_function_coverage` records `require_entry_reference=false`; `project_listing_scan` reports 11,110 executable instructions, `coverage_fallback_count=3`, `inferred_function_count=4`, `entry_reference_rejection_count=0`, `uncovered_instruction_count=0`, and `function_creation_failure_count=0`.
- SQLite projection query: seven rows from `functions` with `source_service='undefined_function_coverage'`; three rows have `undefined=0` at the three NOP entries above, four inferred functions have `undefined=1`.
- Bounded Listing RPC: `listing/resolvePosition` plus `listing/range` confirmed each target row is an instruction with mnemonic `NOP` and bytes `90`, and each has its own function ID.
- No build or unit-test command was run; this was a live integration reproduction with the previously compiled isolated backend and the actual migration launcher.

## Performance and Process Reflection

Total wall-clock time was about 7.5 minutes (23:37–23:44:30 UTC). Launcher/profile setup and migration readiness took about 2 minutes, RPC submission/task completion about 5 seconds, SQLite and Listing inspection about 1 minute, Grafana discovery/trace inspection about 1 minute, and report writing the remainder. No build or test durations apply. The report was created at task completion rather than the start, a process miss; the timestamp was retained as the actual start time. One full trace retrieval returned a very large payload and was repeated through the same trace ID with local filtering in the tool wrapper; the latter yielded the necessary spans compactly. Two early direct instruction-table lookups returned no rows because the durable Listing is chunk-backed; the bounded listing RPC resolved this without scanning the project. No agents or worktrees were used. The custom profile's hardcoded project directory and locked normal backend added setup steps; accepting a project-directory override and backend override in the package script would make repeatable profile reproduction faster.

## Final Outcome

Reproduced the user's case: with `requireEntryReference=false`, all three NOP locations receive one-byte fallback function owners that persist with `undefined=0`. The four CFG-inferred functions created in the same run persist with `undefined=1`. Grafana confirms the count and the false option value, while SQLite and Listing RPC confirm the exact entries and NOP bytes. No source files were modified.
