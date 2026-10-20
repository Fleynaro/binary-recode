# Core Fixture Analyzer Trace Investigation

## Task Statement

Perform a read-only telemetry investigation in backend worktree `C:\RE\wt\analyzers-exact\re`. Do not edit source or build code and do not start or stop processes. Examine the saved Grafana Tempo trace output for the core fixture run from `build/analyzers_new/native-core-debug-markup-12.3-1t-20261020-0034`, operation ID `op_bfb4cccae3275a0a60a91976e5730ee8`, trace ID `73a32867716bcb73db145bfaee03790a`. Use targeted inspection rather than printing the complete saved output. Extract the bounded span tree/order, durations, analyzer outcomes and counts, and restart/revisit signals. Pay particular attention to Reference, Data Reference, x86 Constant Reference, ASCII Strings, Function Start Search, Create Function, possible missing starts at `0x1af0`/`0x1b00`, and strings `Entity`/`Player`. Determine whether the trace supports an earliest causal divergence or only stage-level totals, without guessing. Create this English execution report in the target worktree and return its path with a concise summary.

## Execution Timeline

- `2026-10-20 01:07:55 UTC` — Investigation start timestamp supplied for the report filename; began with targeted Grep and Read inspection of the saved trace.
- `01:08` — Grep could not process the minified single-line JSON record because the record exceeded its 65,536-byte limit. Read confirmed one JSON line and returned only its first 2,000 characters.
- `01:08-01:10` — Used local PowerShell JSON parsing to project bounded span fields and calculate analyzer invocation summaries, target-attribute matches, and direct-child order. No process was started or stopped.
- `01:10` — Reviewed the target worktree status, confirmed existing unrelated modifications, and created this report without changing those files.

## Implementation Details

- No source, build, or test code was changed. The only intended worktree addition is this execution report.
- The trace has 127 spans. Root `analyzers_new.cli_run` has duration `296.676 ms`, result `completed_with_omissions`, 71 analyzer invocations, 11 registrations (all 11 enabled), and zero pending tasks. Its span status is unset. The trace contains a loader subtree, PE markup seeding, analyzer resource/pattern setup, and 71 analyzer task spans directly parented by the root.
- Relevant order and stage totals:
  - `Disassemble Entry Points`: invocation 1, `27.602 ms`, changed.
  - `Create Function`: 5 invocations totaling `1.008 ms`; invocation 7 changed, invocations 11–14 unchanged. All five occurred before Function Start Search.
  - `Function Start Search`: invocation 16 at `+185.709 ms`, `6.614 ms`, changed. Pattern constraints and selection loaded/matched beforehand; a `2.394 ms` pattern-resource-resolution span is nested under the task.
  - `x86 Constant Reference Analyzer`: 9 invocations totaling `6.800 ms`, all changed. The first invocation at `+192.334 ms` took `5.970 ms`; eight later invocations were short. Its detailed spans report input-address counts/ranges and aggregate data/function/instruction counts, not individual target addresses.
  - `Reference`: 9 invocations totaling `0.686 ms`, all changed. `Data Reference`: 11 invocations totaling `0.941 ms`, all changed. There are task spans but no analyzer-specific detail spans for these stages.
  - Eight recurring six-task batches appear in invocations 22–69: Subroutine References (priorities 202 and 399), x86 Constant Reference, Reference, Data Reference, and Create Address Tables - One Time. This is evidence of repeated scheduler revisits; there is no explicit restart counter or restart event attribute in the trace.
  - `ASCII Strings`: invocation 70 at `+207.357 ms`, `32.697 ms`, changed. Its algorithm span reports defined-data count increasing from 380 to 390 (`+10`); Data Reference runs again as invocation 71 at `+240.068 ms` for `0.087 ms`.
- A targeted scan of span attributes found no references to `0x1af0`, `0x1b00`, `Entity`, or `Player`. The trace therefore provides stage timing and aggregate outcome/count data, but not per-address function-start decisions or per-string discovery evidence. It also has no comparison trace or expected-result state. It cannot establish an earliest causal divergence. `completed_with_omissions` is present at the root, but this trace does not attach a specific omission cause to it.

## Problems and Resolutions

- The saved trace is one minified JSON line. Grep failed with “Ripgrep JSON record exceeded 65536 bytes”; Read truncated that line at 2,000 characters. Neither could isolate fields by line or offset. Resolved by parsing the local JSON and emitting only bounded span projections and summaries; the complete trace was not printed into the conversation.
- A timestamp helper attempt using PowerShell `Get-Date -AsUTC` failed because Windows PowerShell 5.1 does not support that parameter. Used `[DateTime]::UtcNow.ToString('o')` instead. This did not affect trace analysis.
- The available trace lacks per-target analyzer findings and an oracle/baseline comparison. This is an evidence limitation, not a trace-processing failure; no causal claim was made.

## Validation

- Confirmed the root trace ID and operation ID in the saved payload and inspected the root result/count attributes.
- Parsed 127 spans; projected direct-child timing/order, aggregated analyzer task counts/results/durations, and searched all span attributes for restart/omission/error indicators and the requested addresses/strings.
- The only restart/omission indicator found in attributes was the root result `completed_with_omissions`; no explicit restart field/event or target-specific address/string attribute was present.
- No tests or builds were run, as requested for this read-only telemetry task. No processes were started or stopped.
- `git status --short` showed pre-existing analyzer changes and an existing task report in the worktree. They were not modified. This investigation adds only `tasks/2026-10-20_01-07-55_tempo-core-analyzer-stages.md`.

## Performance and Process Reflection

- Approximate wall-clock duration: 2 minutes 12 seconds, from the supplied `01:07:55 UTC` start timestamp to the final status check at approximately `01:10:07 UTC`.
- Investigation and extraction took approximately 1 minute 45 seconds; report preparation/editing took approximately 25 seconds. Build, test, process wait, and process startup/shutdown time: zero.
- Validation command/tool counts: one Grep attempt (failed on the oversized record), one trace Read preview (truncated by the tool), three bounded PowerShell JSON projections (the first broad projection exceeded the output cap; two subsequent focused projections produced the needed summaries), and one `git status --short` check. The UTC helper was tried twice, with the first attempt failing and the second succeeding.
- The initial broad projection was unnecessarily verbose and was truncated by the command output limit. Focused aggregation and attribute matching were more efficient; parsing the minified JSON once per projection was required because Grep/Read could not slice its single oversized line. No repeated build or test was warranted.
- No parallel agents, worktrees, rebases, blocked files, or duplicated implementation work were involved. Existing dirty files were left untouched.

## Final Outcome

- Completed the requested read-only Tempo trace investigation and recorded the bounded analyzer order, duration totals, outcomes, revisit pattern, and absence of target-specific findings.
- The evidence supports analyzer-stage totals and repeated scheduler revisits only. It does not establish whether or when the missing starts or strings first diverged, nor explain the root omission result.
- No source/build changes, tests, builds, or process control were performed. Further causal attribution would require per-address analyzer evidence and a comparable expected/baseline result, neither of which is present in this trace.
