# No-PDB Return-Type Diagnosis

## Task Statement

Diagnose why no-PDB function `0x1400070E8` is still materialized with a `void` return type even though it calls `0x140007104`, whose result is typed `LPVOID`, tests `RAX`, and reaches only a normal `RET` or abort. Inspect the exact generated C++, the Ghidra oracle, provider code, and Grafana Loki/Tempo telemetry, using `0x1400070E8` in uppercase hexadecimal and any existing or newly visible refresh telemetry. Compare `0x140002E08` only if diagnostics overlap. The analysis is read-only: do not launch a local profile, build, mutate RPC state, or modify the generator. The profile/compile is owned by GPT Luna; do not interfere. Distinguish evidence for a locked prototype, return-SSA guard topology, abort no-return handling, or another blocker. If telemetry is unavailable, do not claim a proven cause. Provide a minimal actionable semantic repair or instrumentation recommendation and any relevant trace IDs. Keep the triage short.

## Execution Timeline

- 2026-11-21 21:20:20 UTC: Started read-only triage and created this execution report before investigation.
- 2026-11-21: Read the generated function/header, its `LPVOID` callee declaration, and the corresponding native function report. Confirmed the generated root is declared `void_t`, does not return `pvVar1`, while the oracle reports `vcrt::ptd*` and returns the pointer.
- 2026-11-21: Inspected `QueryPrototypeProvider` and provider-prototype installation. Found the root-void-to-unknown inference guard and the existing per-install telemetry needed to determine prototype lock state. Started a separate read-only Agent Manager session for Grafana evidence only; it was instructed not to launch profiles/builds/RPC or edit files.
- 2026-11-21: Read [`docs/OBSERVABILITY.md`](../docs/OBSERVABILITY.md) and retrieved the Tempo TraceQL basic-filter reference before selecting address-filtered span queries.
- 2026-11-21: Queried Grafana Tempo and Loki, including an uppercase `0x1400070E8` attempt and lowercase `0x1400070e8`/`ram:0x1400070e8` variants after confirming telemetry normalizes hex to lowercase. Read the structural TraceQL reference before correlating root `metadata.install` and child `prototype.install` spans.
- 2026-11-21: Retrieved delegated Grafana-only findings. Target-address Loki diagnostics at 20:34:25 UTC carry trace ID `38636bd4d632d2badd01ac8b323b290d`; the corresponding Tempo payload lacks a target-function span and has an operation ID different from the target log operation ID. A separate `source_refresh` trace at 21:11:51 UTC was for `bitfield-fixture-integration`, with no link to this function.
- 2026-11-21 21:31:42 UTC: Completed evidence triage. The telemetry establishes an abort-path diagnostic and a PDB-root prototype-lock example, but does not prove the no-PDB root prototype lock or return-SSA candidate outcome.

## Implementation Details

- No application code or fixture inventory changes are authorized. This report is the only intended file change.
- [`C:\RE\projects\test_analyzers_integration_no_pdb\recode\functions\FUN_1400070E8\FUN_1400070E8.cpp`](../../projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400070E8/FUN_1400070E8.cpp) and its header show `void_t FUN_1400070e8(void)`, a typed `LPVOID pvVar1 = __vcrt_getptd_noexit()`, a null check followed by noreturn `abort()`, and a bare `return;` on the non-null path. The callee header declares `LPVOID` return.
- The Ghidra oracle is [`tests/integration/reports/native-function-report-generation/FUN_1400070E8.md`](../tests/integration/reports/native-function-report-generation/FUN_1400070E8.md): root `No return: false`, signature `::vcrt::ptd* __cdecl getptd(void)`, and decompiled C returns `pvVar1`. Its call and branch addresses match the target body (`CALL 0x140007104`, `TEST RAX,RAX`, conditional branch to the abort path).
- The generated abort declaration [`FUN_140002B38.h`](../../projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B38/FUN_140002B38.h) is `[[noreturn]]`, so rendered source treats the failure branch as terminal.
- [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm#L5082) supplies the root prototype. For an existing signature, it changes a `type.void` root return to the architecture-width unknown only when the root is non-external/returning, `infer_inputs` is true, ABI provenance is non-authoritative/unknown, and there is no explicit return storage. This condition is a candidate explanation, not proof of the fixture's persisted metadata.
- [`services/decompiler/src/decompiler_impl.cppm`](../services/decompiler/src/decompiler_impl.cppm#L4782) emits `decompiler.prototype.install` telemetry with prototype return type, input inference, no-return state, output type lock, and root return-storage inference status. The same file captures the recovered native return type in the in-memory result after native analysis, while `decompiler.type_recovery.summary` reports aggregate type-lock/unknown counts. This identifies a telemetry limitation: the summary does not name the recovered root return/SSA candidate.
- Target Loki evidence at 2026-11-21 20:34:25 UTC logs `flow.nonreturning_call` at `ram:0x1400070fb` with `recode_diagnostic_affects_output=true`; decompilation reported 7 raw instructions, 6 P-code operations, 206 output bytes, one output-warning comment, and zero output errors. The reconciliation event is `output_warning_without_native_diagnostic`. The log names `FUN_1400070e8` and carries operation ID `op_24afb3f9c075d61e8e4abea63829a2ca` and trace ID `38636bd4d632d2badd01ac8b323b290d`.
- Tempo correlation for that trace is incomplete: its root operation ID is `op_0ea5923a09c6e525e8a130d81c166666`, differs from the target log operation ID, and its spans do not name/address `FUN_1400070E8`. It does contain a prototype span for abort target `0x140002b38` with `no_return=true`; this supports correct abort classification in that operation but does not establish target-root prototype/SSA state.
- A separate target-root decompilation trace, `fc40f29dc3a0f2dd5060a01870249444`, records root return type `type.pdb.node.7942` and `output_type_locked=true`; its Loki decompilation log names `FUN_1400070E8`. This is PDB-backed evidence and cannot establish the no-PDB root state. The recent source-refresh trace `ad4014df4617478a1b3f6d919c542edc` belongs to `bitfield-fixture-integration`, with no link to the target function.
- No telemetry exposed return-SSA exit candidates for the no-PDB root. The generated source and oracle establish the success/failure topology, but not the active provider metadata for the no-PDB refresh. `0x140002E08` was not compared because no diagnostic overlaps it.

## Problems and Resolutions

- No application issue was modified. Runtime evidence for the no-PDB root remains incomplete: the target log and Tempo trace disagree on operation correlation and Tempo omits target-address spans; the root-prototype trace that does match is PDB-backed.
- An uppercase Tempo equality search returned no matches because telemetry stores `0x1400070e8` lowercase; retrying the equivalent lowercase span attribute resolved the formatting mismatch.
- A fixture-wide text search for a project ID failed because ripgrep rejected a JSON record larger than 65,536 bytes. The result was not used and no project data was changed.

## Validation

- Source/oracle review completed with read-only `read`, `grep`, and `glob` calls. Grafana validation used read-only Tempo searches/get-trace calls and Loki stats/log queries; query size was checked before narrow time-window and trace-ID filters.
- Confirmed trace IDs: target Loki correlation candidate `38636bd4d632d2badd01ac8b323b290d`; PDB-root prototype `fc40f29dc3a0f2dd5060a01870249444`; unrelated refresh `ad4014df4617478a1b3f6d919c542edc`.
- No tests, builds, profiles, local application launches, RPC calls, or source/generator edits were performed.

## Performance and Process Reflection

- Total wall-clock duration: approximately 11 minutes 22 seconds (2026-11-21 21:20:20 to 21:31:42 UTC).
- Investigation/Grafana review took approximately 10 minutes; report editing took approximately 1 minute. These are estimates from the wall-clock interval; exact per-tool durations were not consistently exposed.
- Builds, tests, profiles, local application launches, and RPC calls: zero runs, as required. No test duration applies. One timestamp command using unsupported PowerShell `Get-Date -AsUTC` failed immediately; `[DateTime]::UtcNow.ToString('o')` succeeded as its replacement.
- One Agent Manager local session was started for Grafana-only evidence and completed idle. No worktree was created and no code conflicts occurred. The parent performed additional read-only Tempo correlation after the child report to distinguish root-prototype spans from callee prototypes; this repeated part of the address search but prevented a false attribution.
- The exact-uppercase Tempo filter missed because the backend stores lowercase hexadecimal; one bounded retry corrected the case. A project-ID text search also failed on an oversized JSON record and was abandoned instead of broadening the scan.

## Final Outcome

- Completed read-only triage. The generated no-PDB source has a `void` root prototype despite a typed pointer-returning call, null guard, and successful bare return; the Ghidra oracle returns `vcrt::ptd*`.
- Abort no-return handling is supported by generated `[[noreturn]]` and target-address logs warning that the abort call at `0x1400070FB` does not return. Incomplete Tempo correlation prevents a definitive statement about the exact no-PDB decompilation.
- A locked PDB return prototype is directly observed in a distinct root trace, but no usable no-PDB root `prototype.install` or return-SSA telemetry was found. The no-PDB cause remains unproven: a provisional `void` output lock is plausible; failed SSA recovery also remains possible.
- Minimal next semantic step: on the next authorized fresh no-PDB decompile, correlate the target root's prototype source/return type/`infer_inputs`/`output_type_locked` with final return-storage/type recovery. If a non-authoritative `void` prototype is locked, separate output-return inference from calling-convention/input inference and infer only when a value reaches normal `RET` while alternative exits are proven no-return; carry the call's `LPVOID`/`void*` type, not the PDB-only `vcrt::ptd*`. If unlocked, add aggregate accepted/rejected return-SSA candidate and exit-path telemetry before changing semantics.
