# CourierShift Runtime Crash Diagnosis

## Task Statement

Diagnose only the current CourierShift runtime crash described in [`2026-12-05_20-01-57_couriershift_masm_runtime_handoff.md`](2026-12-05_20-01-57_couriershift_masm_runtime_handoff.md), focusing on `FUN_1400e2ff0` and RAM address `0x140288178`. Work with read-only artifacts and the original project at `C:\RE\mini-gta\dist\CourierShift`. Use targeted CDB CLI, the original Ghidra analysis, and a linker map if it matches; reproduce the crash and identify the first divergence or responsible writer/caller. Compare the equivalent instruction sequence in the git base when useful. Do not build, run generators, edit project source, use UI automation, or terminate unrelated processes. Clean up any process started for this investigation. Send material findings to the shared task board early. Return concrete findings and exact diagnostic commands; the user will handle implementation and RPC.

## Execution Timeline

- 2026-12-05 20:22:27Z: Began investigation and created this report before examining crash artifacts.
- Pending: Inspect handoff/artifact identity, inspect Ghidra and matching map data, reproduce with targeted CDB commands, compare the base instruction sequence, report material evidence.

## Implementation Details

- No implementation is authorized. This is a read-only runtime diagnosis. This report is the only intended repository change.

## Problems and Resolutions

- Pending investigation.

## Validation

- No builds or source-generation commands will be run. Runtime validation will use targeted CDB CLI commands and read-only artifact inspection only.
- Pending exact command/results.

## Performance and Process Reflection

- Wall-clock duration: in progress; exact start time 2026-12-05 20:22:27Z.
- Investigation, editing, validation, and waiting durations: pending measurement/estimation at completion.
- No parallel agents/worktrees are planned. Existing unrelated dirty/generated files in `C:\RE\projects\courier-shift` are out of scope and must remain untouched.

## Final Outcome

- Pending diagnosis. No project source, generated artifact, or runtime state is to be modified; only processes started for diagnostics may be cleaned up.
