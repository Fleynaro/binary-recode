# CourierShift MASM Regeneration Diagnostic

## Task Statement

In the main checkout `C:\RE`, diagnose why a forced full regeneration of the existing CourierShift project left committed direct `.asm` edits unchanged, even though a genuine regeneration should replace direct artifact patches and produce a diff. Use Grafana/Tempo and inspect the MASM companion queue/pipeline. Establish the exact root cause with evidence. If a safe supported path exists, run it against `C:\RE\projects\courier-shift` and verify the resulting `.asm` diff. Do not create another project folder.

## Execution Timeline

- 2026-12-05 01:46 UTC — Started investigation and created this report before source/queue inspection.

## Implementation Details

Pending investigation of task routing, artifact freshness, and generation output paths.

## Problems and Resolutions

Pending.

## Validation

Pending.

## Performance and Process Reflection

Pending.

## Final Outcome

In progress.

- 2026-12-05 02:40 UTC — Rebuilt and relaunched `pnpm dev:extension:courier_shift` against the existing project. The new main-backend instance (`op_0b6c3c83960d586d9cc0c9c642366b09`, revision `539eb52a8e67`) confirmed `C:/RE/projects/courier-shift` is open and ready. The formerly running backend used revision `a0b28dbda9c9` and returned `-32601 Unknown method` for `taskQueue/regenerateAllSources`; Tempo trace `2876e7c9eca1856efc210929389f115f` confirms that old process classified the method as unknown.
- 2026-12-05 02:40 UTC — Submitted `taskQueue/regenerateAllSources {}` to the new backend. It accepted durable task `28290` (run `46112`, input fingerprint `96593;source-only-full-regeneration`); enqueue trace: `83311070f70fda0d04e8dc5021fffb18`.
- Tempo trace `981ae5ac331037e13e08f2bbc146fe81` from the earlier forced `taskQueue/enqueueFunctions` run reports `force_native_decompilation=true` but `republish_generated_source=false`; its queued work is `decompile_function`. This operation did not request source or MASM companion regeneration. By contrast, task trace `56f5b3bfb2df92b1ffd1e582665a8b68` for task `28290` shows `source_refresh` (`source_only=true`), `regenerate_source_file` publishing children, and the dedicated `regenerate_masm_companion` tasks publishing companions.
- 2026-12-05 02:44 UTC — The in-progress run had modified 1,284 `.asm`/`.inc` paths in the existing project. The committed `FUN_1400563C0.asm` now differs from HEAD: its manual `COURIERSHIFT_FIX` / `MOVUPS` edit was removed and generated `MOVAPS` restored. The coordinator had processed 3,000 source-file units; 3,644 source-file task rows and 1,822 companion task rows had been updated/completed in this run. PE-section regeneration was not yet enqueued. Full completion and final diff counts remain pending.
