# Ghidra Oracle versus Native Function Reports

## Task Statement

Compare every function report in `tests/ghidra_analysis_oracle/data/report/analyzers_integration/` with the corresponding report in `runtime/rpc/tests/reports/native-function-report-generation/`. Identify the important discrepancies, rank them by severity, assign each an importance score, and explain why it matters. Pay particular attention to missing functions, function body boundaries, and whether decompilation is present and faithful. Ignore presentation-only differences such as intentional typedef choices (`uint8` versus `uint64_t` or `long long`) and include directives. The goal is to make the native project behave as much like the Ghidra oracle as practical.

## Scope and Method

- Compared all `FUN_*.md` files by entry-address filename, then checked summary coverage, body ranges, metadata, call-relationship tables, and decompiled C.
- Compared rendered behavior rather than whitespace, include paths, intentional typedefs, or equivalent syntax.
- Scanned function bodies for literal-string differences, incomplete or mismatched signatures, unresolved globals, undefined-width types, and machine-specific user operations.
- Verified representative semantic findings against the analyzer integration fixture source and its bitfield declaration.
- Importance score is 1–10: 10 means a likely severe semantic/ABI distortion; 1 means a small, localized compatibility difference. Severity bands are Critical (10), High (7–9), Medium (4–6), and Low (1–3). No critical issue was confirmed.

## Findings

### Coverage and verified parity

Both corpora contain 356 function reports, and their `FUN_*.md` filename/address sets match exactly. There are no reports present on only one side. Ghidra's summary records 254 local functions before analysis and 356 after analysis; the native summary also records 356 project functions and 356 generated reports. Thus the current snapshots do **not** show a missing-function-count discrepancy.

Function kind, thunk, and no-return metadata matched at all 356 addresses. Body ranges matched at 354 addresses. The two exceptions are described in [L-01](#l-01-two-guard-dispatch-ranges-differ--importance-3). The per-report instruction and p-code totals sum to 11,120 and 50,666 for Ghidra, and 11,122 and 50,668 for native; the two-instruction difference is fully explained by the two guard-dispatch range exceptions.

No per-function string literal was missing or extra in native after excluding include paths. This includes the literal strings in `FUN_140001C30` and the `AppPolicyGetProcessTerminationMethod` argument in `FUN_140003C30`. The rendered names also showed no material address/name mismatch. Native renders the constants in `FUN_1400010C0` and `FUN_140001130` as `0.25`, `1.5`, and `0.5`, which is at least as readable as the oracle's real-constant symbols. Several branch-shape differences inspected in the abort-path and qsort examples preserve the same condition or result and were not counted as findings.

### Critical

No confirmed critical findings.

### High

#### H-01. Native decompilation loses a pre-update value in `update_packet_control_flags` — importance 9/10

In [Ghidra's report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001B40.md), the decompiler snapshots `PVar1 = *param_1` before writing the new fields, then uses a byte from that snapshot in the return expression. In [the native report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001B40.md), the snapshot variables are declared but not assigned or used; the return expression instead adds the new `payload_class` twice. The fixture source explicitly calculates `previous` before the stores and adds it to the updated fields in [`test_analyzers_integration.cpp`](../services/analyzers/tests/data/test_analyzers_integration.cpp), with the packed layout defined in [`test_analyzers_integration_bitfield.h`](../services/analyzers/tests/data/test_analyzers_integration_bitfield.h).

This is a concrete expression-level mismatch in a function whose purpose is to combine old and new packed flag values. The native output drops the pre-store data dependency, so a reader or downstream source-lifting step can derive a different result. It is the clearest confirmed semantic discrepancy in the fixture reports.

#### H-02. Imported API calls lose or invent arguments — importance 9/10

The native C output does not consistently propagate arguments to external calls, while the oracle shows the expected call operands. Several cases are independently corroborated by declarations and call sites in the fixture source:

| Function | Call in Ghidra | Call in native | Why it matters |
| --- | --- | --- | --- |
| [`FUN_1400013F0`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400013F0.md) `resource_lookup` | `LoadStringW` receives 4 arguments | Receives 3 | The fixture declares a 4-argument API and passes a 64-character buffer capacity. Native omits the capacity, so the recovered call contract is incomplete. |
| [`FUN_1400014D0`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400014D0.md) `snapshot_kernel_filetime` | `GetSystemTimeAsFileTime(output)` | `GetSystemTimeAsFileTime()` | The output pointer is the operation's only argument; omitting it hides where the API writes the file time. |
| [`FUN_140001500`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001500.md) and [`FUN_140001550`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001550.md) | `LocalAlloc(flags, bytes)` | `LocalAlloc(flags)` | The byte count determines allocation size. The fixture source declares both parameters and requests 8- or 16-byte objects. |
| `FUN_1400026B8` | `RtlVirtualUnwind` 8 arguments | 4 arguments | Half of the call interface is absent in the native C rendering. |
| `FUN_14000A1BC` and related CRT writers | `WriteFile` 5 arguments | 4 arguments | The output-count pointer is omitted at multiple write sites, affecting how the call's result is interpreted. |
| `FUN_14000B270`, `FUN_14000B28C` | `CloseHandle` 1 argument | 0 arguments | The handle being closed disappears from the rendered call. |

The mismatches are not all omissions: for example, native renders `GetModuleHandleExW` with 5 arguments where Ghidra renders 3 in [`FUN_140003218`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003218.md). This points to inconsistent call-signature/argument recovery rather than one safe simplification. For a source-lifting project, a call with missing or extra operands can change side effects, resource sizes, pointer writes, and API semantics even when the surrounding control flow looks plausible.

#### H-03. Recovered function prototypes have large arity mismatches — importance 8/10

The rendered C prototypes have different argument counts in 13 function reports. The table lists Ghidra count → native count; parameter type spelling and typedef differences are excluded.

| Address | Function | Ghidra → native parameters |
| --- | --- | ---: |
| `0x140002828` | `_invalid_parameter` | 5 → 0 |
| `0x14000299C` | `_invoke_watson` | 5 → 0 |
| `0x140004ED4` | `__acrt_MultiByteToWideChar` | 6 → 2 |
| `0x1400053A0` | `_set_new_handler` | 1 → 0 |
| `0x140005A98` | `__acrt_WideCharToMultiByte` | 8 → 4 |
| `0x140006008` | `__DestructExceptionObject` | 2 → 1 |
| `0x14000633C` | `_CallSETranslator<__FrameHandler3>` | 8 → 3 |
| `0x140006550` | `__FrameHandler3::GetRangeOfTrysToCheck` | 6 → 5 |
| `0x1400069E8` | `__C_specific_handler_noexcept` | 4 → 3 |
| `0x140007618` | `CatchIt<__FrameHandler3>` | 12 → 8 |
| `0x140008158` | `__InternalCxxFrameHandlerWrapper<__FrameHandler3>` | 8 → 0 |
| `0x1400094E0` | `__crt_mbstring::__mbrtowc_utf8` | 5 → 1 |
| `0x14000A650` | `write_text_ansi_nolock` | 4 → 5 |

Some signatures omit every parameter and others drop several. Even where a function body does not read an argument, losing it damages the recovered interface, call-site matching, and the ability to lift code into a compilable or behavior-preserving implementation. The extra parameter in `write_text_ansi_nolock` is recorded as an oracle difference; this report does not claim the native side is wrong without an ABI-specific follow-up.

### Medium

#### M-01. Atomic operations render as opaque `userop_*` calls — importance 6/10

Twenty-one native C bodies contain `userop_17`, `userop_18`, or another numbered user operation; none of the Ghidra C bodies do. For example, native [`FUN_140003638`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003638.md) surrounds refcount increments with `userop_17()`/`userop_18()`, while Ghidra renders `LOCK()`/`UNLOCK()` around the same increments. Native [`FUN_14000383C`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000383C.md) similarly exposes an opaque pair around an increment that Ghidra identifies as locked. Low p-code still records the machine operations, so this is primarily a decompiler-rendering loss rather than proof that the underlying analysis discarded the instruction. It matters because the emitted C no longer communicates the atomicity that protects shared refcounts; treating the increment as ordinary arithmetic can produce an unsafe lifted implementation.

#### M-02. Global and structure recovery is materially less specific — importance 6/10

The native C bodies contain `DAT_*` names in 39 functions, compared with 9 Ghidra bodies; 35 functions use a `DAT_*` name where the oracle body has no such symbol. Native bodies also contain `undefined1/2/4/8` types in 183 functions, compared with 64 in Ghidra. Examples include native [`FUN_140003A44`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003A44.md), which renders `(*DAT_14000c0c0)(...)`, where the oracle renders `EnterCriticalSection(__acrt_lock_table + index)`, and the `snapshot_*` helpers that access typed fields in Ghidra but use raw offsets in native output.

Raw offsets can be equivalent at the instruction level, and this count alone does not prove incorrect execution. However, losing symbol identity, API meaning, and recovered fields makes the decompilation substantially harder to audit and can hide shared-state relationships or object invariants that a source-lifting workflow needs.

### Low

#### L-01. Two guard-dispatch function ranges differ — importance 3/10

For [`FUN_14000B400`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B400.md), Ghidra reports `0x14000B400-0x14000B400` with no original instruction, while native extends the body through `0x14000B401` and reports one instruction. For [`FUN_14000B420`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B420.md), Ghidra reports a zero-length range at `0x14000B420`; native extends it through `0x14000B425` and reports one instruction. Both are guard-dispatch stubs. This is a real boundary mismatch and changes the aggregate instruction totals by two, but it is localized to tiny stubs and does not explain any missing function entries.

#### L-02. Call-relationship tables disagree on a small set of edges — importance 3/10

The listed called/calling function sets differ in 19 reports' outgoing edges and 13 reports' incoming edges. Examples include Ghidra listing `FUN_140002B20 → FUN_140005040` where native does not, native listing base-destructor edges from `FUN_140002030` and `FUN_140002040` to `FUN_140001FD0`, and Ghidra listing several edges to guard-dispatch stub `FUN_14000B400` that native omits. These differences can affect call-graph consumers and interprocedural analysis, but many are thunk, destructor, or guard-dispatch relationships; the reports alone do not establish that the native control flow is wrong. Treat these as targeted follow-up cases rather than broad semantic failures.

#### L-03. Native convention metadata is unknown in many reports — importance 3/10

The native `Calling convention` field is `unknown` in 116 of 356 reports; Ghidra provides a convention value for every report. This is a metadata-quality gap. It can make ABI analysis less useful and may correlate with the prototype and call-argument mismatches above, but it does not by itself prove that the emitted body is wrong. For example, the qsort-related reports show the convention field difference while the rendered sorting and return logic is broadly equivalent.

#### L-04. The native summary labels the first code address as the image base — importance 3/10

The Ghidra summary reports image base `0x140000000`, while the native summary reports `0x140001000`. The latter equals the `.text` section start shown in the function reports, and all 356 function addresses still match. If the native field is intended to mean the PE preferred image base, the value is off by `0x1000`; if it means the first mapped code address, the label is ambiguous. A consumer using the field to calculate RVAs could be off by one page, so this should be clarified even though no function-address shift is present in these reports. See the [Ghidra summary](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/SUMMARY.md) and [native summary](../runtime/rpc/tests/reports/native-function-report-generation/SUMMARY.md).

## Problems and Resolutions

- The task began in the main checkout before the user specified `C:\RE\wt\decompiler-function-names`. The initial report file was removed from the main checkout; all comparison work and the final report are in the requested backend worktree.
- Some exploratory scripts initially failed because a Python metric attempted to convert a regex match object directly to an integer, and an `rg` command used a Windows-incompatible wildcard path. Both were corrected with a captured-group conversion and `rg -g` filtering. An initial call-graph parser also failed to recognize the report link format; the parser was corrected to read addresses from the relationship links before counting differences.
- A few wide exploratory outputs were truncated or hit the console's legacy encoding; later scans used focused output and UTF-8-safe Python output. These issues did not alter repository data or the final counts.

## Implementation Details

- This is an investigation report only; no source code, generated oracle report, or native report was changed.
- The comparison targets are [`Ghidra SUMMARY.md`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/SUMMARY.md) and [`native SUMMARY.md`](../runtime/rpc/tests/reports/native-function-report-generation/SUMMARY.md). Both identify `services/analyzers/tests/data/test_analyzers_integration.exe`; the Ghidra summary records SHA-256 `0eb606fc5b1ffbeb8aae32a240ce764c8cf731deefb6a31afc3c7f23db9e5532`.
- Representative fixture evidence is linked in H-01 and H-02. Report links point to the exact per-function documents used for the comparison.

## Execution Timeline

- 2026-10-11 12:47:44 UTC — Started the corpus comparison and created this execution report.
- 2026-10-11 12:48 UTC — Confirmed the requested worktree, branch `re/decompiler-function-names`, and both report directories; each contains 356 function reports plus a summary.
- 2026-10-11 12:49–12:56 UTC — Compared file/address coverage, ranges, metadata, rendered C, string literals, call relationships, and selected fixture source contracts. Confirmed the two range discrepancies and ranked the semantic findings.
- 2026-10-11 13:01 UTC — Consolidated findings, checked the source declarations for the fixture API examples, verified report links and string literals, and completed this report.

## Validation

- `git status --short --branch` — confirmed the worktree is `re/decompiler-function-names`; this report is the only task artifact.
- Python corpus scan (`Path.glob('FUN_*.md')`) — 356 reports per side; identical filename/address sets; no address present on only one side.
- Python metadata/range scan — two body-range differences (`FUN_14000B400`, `FUN_14000B420`); per-report sums: Ghidra 11,120 original instructions / 50,666 p-code operations, native 11,122 / 50,668.
- Python body scans — Ghidra/native counts: undefined-width types 64/183, `DAT_*`-using bodies 9/39, `userop_*`-using bodies 0/21. After excluding include directives, no per-function string-literal differences were found.
- Markdown link check — all 19 local links resolve within the repository.
- Python relationship scan — outgoing function-set differences in 19 reports and incoming differences in 13 reports.
- `rg` warning scan — no current native report contains `Function flows out of bounds` or `Halt missing`; generic warning-bearing bodies were 85 in Ghidra and 104 in native, mostly due to overlapping underscore-prefixed global warnings and jump-table recovery comments. Warning count alone was not treated as a semantic finding.
- Source inspection — verified `LoadStringW`'s four-argument declaration and 64-character buffer use, the two-argument `LocalAlloc` declaration and allocation sizes, the `GetSystemTimeAsFileTime` output pointer, and the `update_packet_control_flags` pre-update calculation.
- No build or tests were run: the task changes only a Markdown analysis report and does not change code or behavior.

## Performance and Process Reflection

- Total wall-clock duration: approximately 14 minutes, from 12:47:44 UTC through 13:01:42 UTC. About 9 minutes were spent scanning and checking reports/source, about 4 minutes writing and revising this report, and about 1 minute on final consistency checks. The individual local scan commands completed in under a second; no build or test wait time was incurred.
- The initial worktree correction cost roughly 1 minute and required removing the misplaced report before continuing. No parallel agents, worktree conflicts, or duplicated code work occurred.
- A handful of exploratory commands needed one retry each for quoting, console encoding, wildcard syntax, or parser assumptions; each failed attempt returned in under a second. Focused output and section-aware parsing resolved them without repository side effects.
- Focused corpus scans were appropriate because the deliverable is a differential report. Running tests would not validate the report contents and was intentionally skipped. A reusable report-comparison script with explicit schema parsing would reduce setup and eliminate ad hoc parser retries in a future corpus review.

## Final Outcome

The severity-ranked comparison is complete in this file. It confirms no missing function entries, identifies three high-impact classes of native decompilation mismatch (a lost pre-update value, inconsistent external-call arguments, and prototype arity differences), records medium-quality losses in atomic-operation and symbol/type rendering, and documents low-impact boundary, call-graph, and calling-convention metadata differences. No code fixes were part of this request. The highest-value follow-up is to fix the call-argument/prototype recovery and atomic-operation rendering, then regenerate the focused reports and verify the semantic findings against the same oracle corpus.
