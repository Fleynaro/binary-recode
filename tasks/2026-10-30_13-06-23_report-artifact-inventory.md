# Report Artifact Retention Audit

## Task Statement

Identify generated analyzer traces, reports, and other run artifacts in the active analyzer-oracle-min worktree that are no longer needed for the current GTA 5 native-versus-Ghidra investigation. Report exact paths, sizes, and reasons so the user can decide what to delete. Do not delete any files.

## Execution Timeline

- **2026-10-30 13:06:23 UTC:** Started a read-only inventory of generated run artifacts in the active worktree.
- **2026-10-30 13:07–13:10 UTC:** Measured report-like files in both the native and Ghidra worktree build outputs, checked which current GTA comparison paths still exist, and grouped stale experiment folders by prefix.

## Implementation Details

- No source or generated artifact files are modified or deleted by this audit.
- Native worktree: `C:\RE\wt\analyzer-oracle-min\re\build` contains about 1.303 GiB of `.jsonl`, `.json`, `.md`, `.log`, and `.txt` report-like files across 14,316 files.
- Ghidra worktree: `C:\RE\wt\analyzer-oracle-min\ghidra-12.3-jsonl\build` contains about 196.7 MiB of those report-like types. Most sizable output is under old analyzer trace parity and oracle trace folders.
- The fresh native GTA trace root `build/analyzer_step_equivalence_gta5_20261029` and the isolated Ghidra GTA trace root `build/analyzer_step_equivalence_gta5_20261028/ghidra-trace-repairflow-isolated` are absent. The only residue under the old native GTA run is `build/analyzer_step_equivalence_gta5_20261028/native-trace/run-1793224472640-0/analyzer-invocations.jsonl` (289.4 MiB); its `details` directory is also absent, so it cannot reproduce the detailed step comparison.
- Candidate families are limited to generated `build` outputs. Source files, checked-in reports, the active Ghidra 12.3 runtime, and task execution reports are not deletion candidates.

## Problems and Resolutions

- Three initial one-line Python inspection attempts had quoting errors before execution (under one second each); replaced them with short temporary diagnostic scripts under the generated build directory and completed the inventory.
- Some report-like JSON files in the Ghidra source/runtime tree are bundled Go type-information data, not run reports. They were excluded from deletion recommendations.

## Validation

- Read-only PowerShell inventories covered report-like files in native build outputs (about 8.6 seconds for the family summary) and Ghidra build outputs (about 7.4 seconds for the extension scan and about 2 seconds for grouped report folders).
- Checked C: free space: **2,953 MiB** (about **2.89 GiB**) at the time of inventory.
- Confirmed the current native/Ghidra six-analyzer GTA trace roots are missing; no files were removed and no builds/tests were run.

## Performance and Process Reflection

- Wall-clock duration: about 3 minutes 43 seconds, from 13:06:23 to 13:10:06 UTC. Investigation and filesystem enumeration took essentially all of it; editing was limited to creating and updating this report.
- No build or test was warranted for a read-only storage audit. The native report scan took about 5–9 seconds per grouped pass; the Ghidra recursive scan took 7–12 seconds. No retries of the scans were needed.
- Three malformed diagnostic command strings cost less than a second apiece; using a short script would have avoided those quoting retries. No agents, rebases, worktree conflicts, or duplicate analysis occurred.

## Final Outcome

- Completed: generated report/trace families that are not needed by the current six-analyzer GTA comparison are identified for the user to remove at their discretion. No cleanup was performed.
- The current matched GTA trace pair is already absent, so retaining the lone 289.4 MiB invocation stream does not enable a detailed comparison. Continuing the analyzer-equivalence task will require fresh runs.
