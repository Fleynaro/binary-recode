# Oracle Findings Reassessment

## Task Statement

Review and edit the previous Ghidra-versus-native discrepancy report. Reassess finding severity, importance, and confidence using behavioral equivalence rather than textual similarity. In particular, determine whether the native `update_packet_control_flags` decompilation is equivalent to Ghidra and to the executable, and whether it needs a fix. Check the other findings for similar overstatements or valid implementation differences. Work in the existing `decompiler-function-names` worktree.

## Execution Timeline

- 2026-10-11 13:16:04 UTC: Started the reassessment; confirmed the selected worktree is clean and read the previous report and repository instructions.
- 13:16–13:25 UTC: Inspected both packet-flag reports, their instruction streams, the fixture layout/source, all 13 previously listed arity differences, selected tail wrappers, and original Ghidra printer/user-op/compiler-model sources. Executed a bounded native-byte counterexample check.
- 13:25–13:35 UTC: Confirmed that `imageBase` has a documented listing-row contract; distinguished unused parameters from live forwarded inputs and dropped returns; identified five stack-probe cases. Added a reproducible diagnostic and revised the report while retaining finding IDs.
- 13:35–13:37 UTC: Rechecked the diagnostic after adding an x64 architecture guard, validated links and Python documentation, inspected the diff, and lowered the isolated packet-field failure from 9 to 8 while retaining its confirmed status.
- 13:37:41 UTC: Completed substantive investigation and report editing.
- 2026-10-11 13:39:42 UTC: Final checks passed: Markdown links, artifact whitespace, Python syntax, diff scope, and required documentation.

## Implementation Details

- Reassessing [the existing discrepancy report](2026-10-11_12-47-44_analyzer-report-discrepancies.md) in place, retaining finding IDs and explicitly recording corrected conclusions.
- The executable instructions take precedence over either decompiler output when they disagree.
- Reviewed baseline: `38f2eba2` (`docs(tasks): document analyzer report discrepancies`). The report's stable IDs remain traceable; its decision table records original and revised importance.
- [The bounded diagnostic](2026-10-11_13-16-04_packet-flags-equivalence.py) verifies the fixture SHA-256, extracts only the 135-byte leaf at RVA `0x1B40`, executes it against initialized storage, and releases its temporary executable allocation. It evaluates the two decompiler expressions separately; it does not execute the rendered pseudo-C.
- H-01 remains a confirmed non-equivalence but is now 8/10 because the demonstrated case is one exported function outside the fixture entry's call path. Both oracle and native expressions are wrong. Required call operands, live return values, and the new H-04 stack-probe modeling issue remain high priority.
- Unused-parameter reductions and complete guard-stub ranges are not semantic defects. User-op naming is downgraded to 2/10; symbol/type quality to 4/10; relationship differences to 2/10; unknown convention metadata to 1/10. L-04 is withdrawn because the [RPC API](../runtime/rpc/API.md) explicitly distinguishes listing base from preferred PE base.
- Consulted original Ghidra `printc.cc`, `userop.cc`, and `x86-64-win.cspec` under `GHIDRA_SOURCE_DIR`, and native [printer/user-op code](../services/decompiler/src/interface_runtime.cppm). The exact bitfield transformation and callfixup registration failure have not been isolated.

## Problems and Resolutions

- An initial file search used the obsolete `features/decompiler` path; subsequent searches will locate the current module layout. The command returned in under one second.
- A later `rg` search used a wildcard in an explicit Windows path and failed; focused directory/glob queries replaced it. Each affected command returned in under one second. Wide output was reduced after truncation, and Python UTF-8 output avoided legacy-console text corruption.
- One report-edit orchestration attempt failed with `ReferenceError: path is not defined` because function-exec variables do not persist between cells. It returned immediately and made no file changes. The retry declared the path locally and stored the prepared text before applying it.
- An initial return-type screen matched `void` inside argument lists and undercounted candidates. Restricting it to the leading return type produced 21 candidates. The report explicitly treats this as a screening count rather than 21 proven defects.
- The first report inferred defects from differing text and treated the oracle expression as correct. Native execution and ABI/source inspection corrected those assumptions. `WriteFile`'s omitted operand is its fifth overlapped pointer; its fourth output-count pointer is present.

## Validation

- Initial `git status --short --branch`: clean worktree on `re/decompiler-function-names`.
- `python -X utf8 tasks/2026-10-11_13-16-04_packet-flags-equivalence.py`: two persisted-script runs passed. Command times were 0.313 and 0.442 seconds; diagnostic times were 0.122 and 0.237 seconds. The second run checked the added architecture guard. A preceding inline proof also passed (0.388 seconds command time; 0.121 seconds diagnostic time).
- Every diagnostic run checked 65,536 original low-16-bit states with zero mode/retry, four selected non-null cases, and the null-pointer return. Binary result and final storage matched the instruction/source model throughout. For the enumerated domain, the oracle expression matched only 768 cases and native matched 4. Zero flags/inputs produce binary 1 versus both expressions 2; old payload 7 produces binary 8, oracle 9, and native 2.
- Inline report scans found five native `__chkstk`/`extraout_RAX` cases with oracle `alloca_probe` annotations, and 21 candidate void/nonvoid return-interface differences. Selected instructions confirm `__chkstk` preserves RAX and show the constant allocation that native loses.
- Link/path validation with `python -X utf8 -`: all 22 local links in the revised discrepancy report and all four links in this execution report resolve.
- Python `ast.parse` and `ast.get_docstring`: diagnostic syntax is valid; its module and all four functions have purpose/contract documentation. Reviewed allocation ownership, error paths, host architecture guard, hash precondition, and bounded iteration.
- `git diff --check`: passed. Git's LF-to-CRLF notice reflects the checkout convention, not a content failure. Final scope is the revised report, this execution report, and the diagnostic script.
- No backend build, backend test suite, formatting, or static-analysis tool was run. The production implementation and generated reports are unchanged; the focused executable experiment supplies the necessary equivalence evidence.

## Performance and Process Reflection

- Wall-clock duration: 23 minutes 38 seconds (2026-10-11 13:16:04 UTC to 2026-10-11 13:39:42 UTC). Estimated distribution from the timeline: 10 minutes investigation, 9 minutes editing and preparing reproducible evidence, and the remaining time validating/reviewing and completing execution documentation. Backend build/test wait time: zero.
- The native diagnostic ran three times: initial inline proof, saved reproduction, and the changed architecture guard. All commands were under half a second; no repeated expensive check was used. Metadata/source scans likewise completed in under one second per command. No full suite was warranted for report/diagnostic changes.
- Tooling retries cost an estimated 1–2 minutes of the editing/investigation time, principally rebuilding a prepared report-edit cell after its missing local variable. No retry changed production files. Section-aware parsers and storing prepared content before mutation would avoid this delay.
- A faster and more reliable future comparison should start with old/new SSA value versions, tail forwarding, return-register liveness, and documented API contracts. Raw counts and textual differences should generate candidates rather than automatic findings. A reusable corpus parser would also avoid ad hoc signature-screening mistakes.
- No sub-agents are used; all changes remain in the selected worktree.

## Final Outcome

Completed the report reassessment and edited the original report in place. `update_packet_control_flags` needs a semantic fix; copying Ghidra alone would preserve an error. Retained concrete ABI/input/return defects, added the stack-probe issue, and downgraded or retired equivalent/documented differences. The reproduction is available for future fixes. Remaining limitations are the unisolated production root causes, unverified individual return-interface candidates, and the bounded argument domain of the native experiment. Production fixes are outside this report-review task.
