# Courier Shift Undefined Function Comparison

## Task Statement

Run the `dev:extension:courier_shift` profile in a new project directory, wait for its approximately one-minute migration to complete, run the undefined-function analyzer, and verify that it creates exactly 288 undefined functions. Compare their entry addresses against the undefined functions recognized by Ghidra for the same Courier Shift binary/project and report any differences.

## Execution Timeline

- 2026-12-04 00:27 UTC: Started the profile and Ghidra comparison task; created this report before testing.
- 2026-12-04 00:28 UTC: The `dev:extension:courier_shift` script rebuilt the frontend and reused the unchanged backend, then rejected the extra project-directory argument because the script already supplies one. Ran its underlying migration launcher directly with a unique project directory.
- 2026-12-04 00:29 UTC: Migration completed and the project reported `analysisComplete=true`.
- 2026-12-04 00:30 UTC: Queued only `Undefined Function Coverage`; task 253 completed without error. SQLite reported 6,041 total functions and 288 undefined functions.
- 2026-12-04 00:31 UTC: Used Ghidra's `UndefinedFunction.findFunction` on all 288 ReCode entry addresses; the API returned 288 matches and zero entry mismatches. SHA-256 confirmed both opened binaries are identical.
- 2026-12-04 00:34 UTC: Completed report and final diff check.

## Implementation Details

- No code changes are planned; this is a profile validation and address-set comparison.

## Problems and Resolutions

- The package profile hard-codes a project directory and rejected a second `--project-dir`. To honor the fresh-folder requirement without overwriting an existing project, ran the same prepared `launch-real-extension.mjs --migration` command directly with a unique destination.
- The inline Ghidra script runner emitted compile diagnostics for two stale scripts already in the Ghidra scripts directory, but compiled and ran the comparison script successfully; its final summary reported all 288 lookups found with zero different entries.

## Validation

- `pnpm run dev:extension:courier_shift -- --project-dir <fresh-dir>`: frontend build passed (Vite reported its existing large-chunk advisory), unchanged backend reused successfully, but profile launch rejected the duplicate project-dir option. No project was created by this failed attempt.
- `node tools/launch-real-extension.mjs --migration --source <CourierShift.exe.gzf> --project-dir <fresh-dir>`: launched the migration profile into a new directory. At the 30-second check the project had `analysisComplete=true`; the runtime projection and event log were populated.
- Started only RPC analyzer ID `undefined-function-coverage`. Durable task 253 reached `completed` with an empty error. Read-only SQLite query returned 6,041 total functions and 288 where `undefined=1`.
- Extracted all 288 undefined entry addresses from the ReCode SQLite projection and ran a read-only Ghidra MCP inline script against program `CourierShift.exe` using `ghidra.util.UndefinedFunction.findFunction(currentProgram, address, TaskMonitor.DUMMY)`. Ghidra summary: `input=288`, `found=288`, `missing=0`, `differentEntry=0`.
- SHA-256 of the migrated project executable and the executable path reported by the open Ghidra program matched: `BDCB8508158D3DF08E1CE146C99C8055E3A8B99357DF579241B686687ADBBF50`.
- Comparison was candidate-by-candidate for the 288 ReCode entries. It confirms every ReCode start resolves in Ghidra to the same entry; it does not scan all other executable instructions to search for additional Ghidra-only candidates.

## Performance and Process Reflection

- Total validation took approximately 7 minutes from 00:27 to 00:34 UTC. The migration was complete by the first 30-second status check. Analyzer task completion was observed by the first 30-second check; the Ghidra lookup script completed in about 2 seconds.
- The profile command attempted once. Its only failure was argument handling, not a build or code failure; the frontend build passed and the backend was reused. The underlying launcher was run once successfully. No project-wide full analysis was started; only the requested analyzer was queued.
- Ghidra validation used one inline script over 288 addresses. Compilation warnings belonged to two stale scripts in the Ghidra scripts directory; the comparison script itself returned a successful 288/288 summary.
- The largest delay was the requested migration wait. A future profile improvement would let `dev:extension:courier_shift` accept a project-dir override without duplicating its built-in argument.

## Final Outcome

- Migration completed in a new project directory. The explicit `Undefined Function Coverage` pass created exactly 288 undefined functions. All 288 entry addresses were recognized by Ghidra's `UndefinedFunction.findFunction` API at the same entry addresses, and SHA-256 confirmed the ReCode and Ghidra binaries are identical. No address discrepancies were found in the candidate-by-candidate comparison.
