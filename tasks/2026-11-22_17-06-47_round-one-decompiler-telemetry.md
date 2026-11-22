# Round-One Decompiler Telemetry Diagnosis

## Task Statement

Perform a read-only diagnostic, with no product edits, builds, or UI interaction. Use Grafana/Tempo as requested to inspect correlated spans and logs for the round-one generated no-PDB project, profile instance `op_4db7f5843525a8fdb12617bda83430b0`, backend PID 52004, and fresh forced decompilation around 16:54-17:03 UTC. Determine why imported tail `FUN_140003CA0` (native RAM branch `0x140003ca0` / IAT `0x14000c0e0` to opaque Ghidra external `0x500000000000005a` `FlsSetValue`), `FUN_140003C8C` (`FlsGetValue`), `FUN_1400015C0`, and CFG dispatcher `FUN_14000B3E0` still produce void/incomplete call ABI despite changes in `services/decompiler/decompiler_service.cppm`. Inspect `recode.decompiler.imported_tail.*` aggregates, fallback listing/decode stages, and actual startup logging configuration/report availability rather than guessing. Use `rpc-agent` only read-only if needed and do not interfere with the concurrent Luna task regenerating the project. Return one concise evidence-backed root cause and likely targeted repair, or state the actual telemetry limits. Send material findings to the coordinator promptly.

## Execution Timeline

- 2026-11-22 17:06:47 UTC: Started read-only investigation; checked task-report directory, observability documentation, root agent guidance, and Tempo datasource availability.
- 2026-11-22 17:07 UTC (approx.): Initial TraceQL syntax incorrectly placed a span attribute after a spanset pipe; consulted the basic TraceQL reference and corrected the query to put the attribute inside `{ ... }`.
- 2026-11-22 17:09-17:12 UTC (approx.): Found the decompilation trace `a19a93fabe744a0e95d30668fc912a0` and queried matching Loki completion records, imported-tail span aggregates, and startup configuration.
- 2026-11-22 17:13-17:16 UTC (approx.): Compared telemetry to the GZF reference-address normalization, imported-tail resolver, and existing provider regression fixture. Read-only RPC discovery found no live instance, so no project RPC was issued.
- 2026-11-22 17:19:59 UTC: Completed evidence review and finalized this report.

## Implementation Details

- No product source, generated project data, build output, or UI was changed or operated. This report is the only intended file change.
- Tempo trace search found root trace `a19a93fabe744a0e95d30668fc912a0` (`rpc.http.request`, 3,436 backend spans) beginning at 17:02:07 UTC. Its one-span match for `FUN_1400015C0` reported `candidate_jump_count=1`, `import_symbol_count=65`, `same_space_import_count=0`, and `matching_slot_count=0`; the matching request also had `root_instruction_count=1`, `branch_indirect_count=1`, a complete fallback scan, and `imported_tail_targets=0`. Across 16 matching request spans, fallback scans were complete, imported targets were zero, and Windows x64 guard-dispatch call-fixup construction was enabled.
- Loki completion records for `FUN_1400015C0`, `FUN_140003C8C`, `FUN_140003CA0`, and `FUN_14000B3E0` were correlated to that trace. Each completed through native decompilation with `fallback_scan_used=true`, `fallback_scan_complete=true`, one fallback small-body instruction, and zero native output errors. The first three emitted 127-139 bytes and four P-code operations; `FUN_14000B3E0` emitted 233 bytes, two P-code operations, and one output warning comment. The dispatcher record did not show listing fallback or decode failure.
- Source inspection establishes the mismatch: [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) and [`services/migrators/ghidra/gzf/gzf_entity_extractor.cppm`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm) parse GZF opaque reference endpoints into the `ghidra-key` address space, while [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm) requires the imported-slot reference target space to be exactly `ghidra-external` in `migrated_import_symbol_at_slot()`. The actual GZF reference therefore fails before the correct `ghidra-key:0x...` symbol identity can be compared. `hex_offset()` includes the `0x` prefix, so identity formatting is not the mismatch.
- The existing regression fixture in [`services/decompiler/tests/decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm) constructs its reference target in `ghidra-external`, unlike the migration parser's `ghidra-key` reference representation; this is why it does not catch the boundary mismatch.
- CFG evidence is narrower: `guard_dispatch_callfixup_enabled=true` on 16 request spans, but no span in the window matched `guard_dispatch_noop_callreturn_count > 0`. Seven request spans had `indirect_transfer_skipped_count=4`. The `FUN_1400015C0` span recorded two small terminal indirect-tail call-return rewrites and `tail_dispatch_expansion_skipped_for_indirect_wrapper=true`. Tempo did not return a span for an exact `function.id=FUN_14000B3E0` query, so the no-op counter cannot be attributed to that function specifically.
- Likely repair is to normalize the external reference's `ghidra-key` address-space tag in the imported-slot resolver, gated by `reference.external`, exact slot source, and exact external offset, then add a regression using the actual migrator representation. Do not broaden address-space equivalence globally.
- Startup logs at 16:48:19 UTC identify instance `op_4db7f5843525a8fdb12617bda83430b0`, build revision `80b6526a905b`, and `RelWithDebInfo`. They report global TRACE from dotenv, component-level configuration from dotenv including `decompiler=TRACE` and 15 overrides, no malformed/invalid severities, and one undocumented `hypothesis` override warning. Startup, project-open, generated-source, and decompilation log records are available in Loki; correlated spans are available in Tempo. The exporter startup state was `providers_created_connection_unverified`, but subsequent Loki/Tempo data confirms telemetry was exported.
- Followed [`docs/OBSERVABILITY.md`](../docs/OBSERVABILITY.md), root [`AGENTS.md`](../AGENTS.md), and [`runtime/rpc/AGENTS.md`](../runtime/rpc/AGENTS.md) for trace correlation, startup-level verification, and read-only RPC constraints.

## Problems and Resolutions

- The first TraceQL attempt returned a 400 parse error because TraceQL does not accept the attempted post-spanset `| span...` form. The basic TraceQL reference showed the filter belongs inside the spanset; corrected queries returned the target trace.
- Searching for the profile instance ID as `recode.operation_id` returned no trace because it is an instance identity, not a per-request operation ID. Correlated by the startup listener's `recode.instance_id`, the narrow time range, function ID, and Loki `trace_id` instead.
- Loki index statistics reported zero storage entries for a window where direct Loki log queries returned startup and decompilation records. Treated query results as authoritative for record availability and did not use the inconsistent stats response as absence evidence.
- `runtime/rpc/rpc-agent.bat discover` returned no live instances. No project RPC or direct database query was attempted, avoiding interference with the concurrent regeneration/relink work.
- A PowerShell timestamp command using Unix-style single-quote escaping failed to parse. Re-ran with `[DateTime]::UtcNow.ToString('o')`, which returned `2026-11-22T17:18:38.0808421Z`.

## Validation

- Queried Tempo datasource `tempo` and Loki datasource `loki` over 2026-11-22 16:48-17:04 UTC. Tempo root trace: `a19a93fabe744a0e95d30668fc912a0`; search identified 16 decompiler request spans and 3,436 total backend spans.
- Queried per-function Loki completions for all four functions; confirmed native output completion, complete fallback scans, zero output errors, and per-function output/P-code/warning counts listed above.
- Queried imported-tail aggregates. For `FUN_1400015C0`, observed one root instruction, one candidate/indirect branch, 65 import symbols, zero same-space symbols, zero matching slots, and zero imported-tail targets. On the correlated request set, all 16 fallback scans completed, all 16 had zero imported-tail targets, and all 16 had the guard-dispatch fixup enabled.
- Queried CFG flow aggregates: no `guard_dispatch_noop_callreturn_count > 0` spans were returned; seven spans matched `indirect_transfer_skipped_count > 0` with count 4. Exact B3E0 span attribution remains unavailable through the Tempo function-ID search.
- Queried the startup record at 16:48:19 UTC. It proves the actual global logging level was TRACE from dotenv and `decompiler=TRACE` was active; startup and generated-source records are present.
- Read `services/decompiler/tests/decompiler_service_provider_tests.cppm` lines 5360-5403 and verified the fixture uses `ghidra-external`, while GZF reference parsing uses `ghidra-key`.
- Read-only `rpc-agent discover` returned no live instances; no RPC calls were made. No builds, tests, source changes, generated-project writes, or UI operations were performed, as required.

## Performance and Process Reflection

- Total wall-clock duration was 13 minutes 12 seconds (17:06:47-17:19:59 UTC). Estimated time: 10-11 minutes investigating/correlating, under 2 minutes editing this report, under 1 minute in setup/tool overhead, and zero waiting, builds, or tests.
- No build or test command was run (0 builds, 0 tests; therefore no test/build durations). This is intentional because the task was strictly read-only and prohibited builds/product edits.
- Used parallel reads and independent Grafana queries to shorten feedback. Approximately two query/command retries were required: one TraceQL syntax correction and one PowerShell timestamp syntax correction; each was resolved in one retry. The supplied instance ID was also corrected from an assumed operation-ID filter to time/trace correlation.
- Loki statistics disagreed with direct log results, and `rpc-agent discover` had no live instance; these cost roughly a minute of verification and led to explicitly bounded claims rather than more intrusive database/RPC inspection.
- No files were blocked and no worktree edits conflicted. A concurrent worker handled the project/build lifecycle; this investigation performed no action against it.
- A focused telemetry/source-boundary investigation was the appropriate validation instead of builds or integration tests. A future fix can be validated faster with one provider test using the actual `ghidra-key` reference target, plus a narrow migration integration check.

## Final Outcome

- Root cause for the imported-tail ABI path: migrated external references are represented in address space `ghidra-key`, but the decompiler's IAT-slot resolver accepts only `ghidra-external`. The resolver therefore drops the exact external edge, leaving no imported tail target/prototype even though branch recovery, import catalog loading, fallback decoding, and guard-dispatch fixup registration ran.
- Likely targeted repair: accept/normalize the actual GZF `ghidra-key` reference representation at `migrated_import_symbol_at_slot()` while preserving exact source-slot, `external` flag, offset, and ambiguity checks; add a test using the real migrated representation.
- `FUN_14000B3E0` completed without listing/decode failure and had one output warning. Guard call-fixup registration was active, but no guard-dispatch no-op flow override appeared in the searched request spans; Tempo did not expose its exact function span, so further per-function CFG classification remains unverified.
- No product code, generated project, build, test, or UI operation was changed or run. Remaining follow-up belongs to the authorized product-fix task, not this diagnostic.
