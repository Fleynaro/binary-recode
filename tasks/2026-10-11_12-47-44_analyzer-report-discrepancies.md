# Ghidra Oracle versus Native Function Reports

## Task Statement

Compare every function report in `tests/ghidra_analysis_oracle/data/report/analyzers_integration/` with the corresponding report in `runtime/rpc/tests/reports/native-function-report-generation/`. Identify the important discrepancies, rank them by severity, assign each an importance score, and explain why it matters. Pay particular attention to missing functions, function body boundaries, and whether decompilation is present and faithful. Ignore presentation-only differences such as intentional typedef choices (`uint8` versus `uint64_t` or `long long`) and include directives. The goal is to make the native project behave as much like the Ghidra oracle as practical.

## Scope and Method

- Compared all 356 function reports by entry address. Includes, intentional typedefs, whitespace, and equivalent control-flow spelling are excluded.
- Reassessed on 2026-10-11 at the user's request. The first revision overstated some report differences as behavior bugs. This revision separates demonstrated non-equivalence, incomplete interfaces, readability losses, and legitimate oracle differences.
- The executable is the behavioral authority. Ghidra is a comparison implementation, but its rendered C can also be wrong. Fixes must preserve machine behavior rather than copy an incorrect oracle expression.
- Scores: 0 means retired/non-finding; 1–3 Low; 4–6 Medium; 7–9 High; 10 Critical. Scores represent impact and repair priority; confidence is stated separately.

## Findings

### Reassessment decisions

| ID | Original → revised importance | Current conclusion |
| --- | --- | --- |
| H-01 | 9 → 8 | Confirmed wrong native result. Ghidra's expression is also wrong; repair against machine semantics. |
| H-02 | 9 → 9 | Required API inputs are genuinely absent. Extra trailing operands are weaker evidence. Corrected which `WriteFile` argument is missing. |
| H-03 | 8 → 8 | Retained for lost live inputs and return values. Several unused-parameter reductions are equivalent and excluded as defects. |
| H-04 | New: 8 | Stack-probe modeling leaves an unknown allocation size and damages recovered stack expressions in five reports. |
| M-02 | 6 → 4 | Type and symbol quality gap; inspected raw offsets and IAT calls are not proven behavior errors. |
| M-01 | 6 → 2 | Numbered user-op names obscure meaning; observed p-code operations and operands remain present. No demonstrated deletion of atomic behavior. |
| L-02 | 3 → 2 | Mixed relationship representations. Native destructor edges are valid tail calls; some graph omissions remain candidates. |
| L-03 | 3 → 1 | Unknown stored convention does not prove a wrong effective ABI. |
| L-01 | 3 → 0 | Native covers complete guard-stub instructions. Oracle singleton ranges are not zero-length bodies. |
| L-04 | 3 → 0 | API defines `imageBase` as the first listing row; `preferredImageBase` is separate. |

### Coverage and verified parity

Both corpora contain 356 reports with identical entry-address filename sets. No oracle function report is missing from native, and no native report is extra. Ghidra records 254 local functions before analysis and 356 after it; native records 356 project functions and reports. This establishes report-set parity, not proof that either analyzer finds every real function.

Function kind, thunk, and no-return metadata match at all 356 addresses. Body ranges match at 354. The guard-stub exceptions below account for the instruction/p-code aggregate differences: Ghidra 11,120/50,666; native 11,122/50,668. No other range defect was established.

C string-literal sets match per function after excluding includes, including the fixture message in `FUN_140001C30` and `AppPolicyGetProcessTerminationMethod` in `FUN_140003C30`. No material function-name regression was identified. Native's `0.25`, `1.5`, and `0.5` literals are appropriate replacements for oracle real-constant symbols. Equivalent branch inversions, explicit tail calls versus inlining, and field accesses versus matching raw offsets are not bugs merely because their text differs.

### Critical

No confirmed critical findings.

### High

#### H-02. Calls omit required external API arguments — importance 9/10, confirmed report/interface defect

The clearest examples lose inputs needed by the API. The first four rows are corroborated by fixture declarations/call sites; the remaining rows by oracle C and instruction-level argument setup.

| Function | Oracle call | Native call | Missing contract |
| --- | --- | --- | --- |
| [`FUN_1400013F0`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400013F0.md) | `LoadStringW(..., buffer, 0x40)` | `LoadStringW(..., buffer)` | Fourth buffer-capacity argument. |
| [`FUN_1400014D0`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400014D0.md) | `GetSystemTimeAsFileTime(output)` | `GetSystemTimeAsFileTime()` | Output pointer. |
| [`FUN_140001500`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001500.md) | `LocalAlloc(0x40, 8)` | `LocalAlloc(0x40)` | Allocation byte count. |
| [`FUN_140001550`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001550.md) | Two `LocalAlloc(0x40, 0x10)` calls | Two `LocalAlloc(0x40)` calls | Both allocation sizes. |
| `FUN_1400026B8` | `RtlVirtualUnwind` with 8 operands | 4 operands | Stack-passed portion of the interface. |
| [`FUN_14000A1BC`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000A1BC.md) and CRT writers | `WriteFile(handle, buffer, size, &written, NULL)` | First four operands | Fifth `lpOverlapped`, **not** the fourth output-count pointer. |
| `FUN_14000B270`, `FUN_14000B28C` | `CloseHandle(handle)` | `CloseHandle()` | Handle loaded into RCX before the call. |

A lifted implementation cannot safely invent these omitted inputs. Missing capacities and allocation sizes are observable; a missing explicit null also leaves an incomplete fixed-API contract. Low p-code register setup can remain correct while rendered C drops operands. This finding concerns the recovered C/interface, not misbehavior of the original executable.

The reverse mismatch in [`FUN_140003218`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003218.md) was overstated: native adds two trailing `GetModuleHandleExW` operands while its three meaningful operands agree with Ghidra. Extra unused argument locations do not by themselves change a fixed callee's machine behavior. This is a weaker prototype/source-validity issue.

Ghidra is not uniformly correct either: its `__acrt_MultiByteToWideChar` wrapper renders the imported conversion API with only two operands despite a six-parameter wrapper declaration. Follow entry registers/stack and the target API contract, rather than copying every oracle call verbatim.

#### H-01. Packed-field reads lose the original values — importance 8/10, confirmed

**Fix required: yes. Equivalent to the executable: no. Copying Ghidra's expression would also be incorrect.**

The [native report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001B40.md) adds the updated `enabled`, `mode`, `retry_count`, and `payload_class` twice. The [oracle report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001B40.md) preserves the original `payload_class` through `PVar1`, but also replaces the original enabled/mode/retry values with their updated values. The first revision correctly noticed lost original data in native, but incorrectly treated Ghidra's expression as a valid complete reference.

The instructions load the original packed word into `R9D` at `0x140001B4B`, write the updated word and payload byte at `0x140001B79`/`0x140001B7C`, and load the new word into `R8D` at `0x140001B80`. The return sequence extracts fields from **both** registers. With the [1/3/4/8-bit layout](../services/analyzers/tests/data/test_analyzers_integration_bitfield.h), let `E/M/R/P` be the original enabled/mode/retry/payload values and `e/m/r/p` the updated values:

~~~text
Machine/source: E + M + R + P + e + m + r + p
Oracle C:      P + p + 2*(e + m + r)
Native C:      2*(e + m + r + p)
~~~

Here `e=1`, `m=mode_input & 7`, `r=retry_input & 15`, and `p=(mode_input+retry_input) & 255`. Assigning to the unsigned bitfields supplies the required truncation, so omitted explicit masks in the setters are not a separate bug. The [fixture source](../services/analyzers/tests/data/test_analyzers_integration.cpp) agrees with the machine formula. Ghidra's structure cast is interpreted as its packed storage bits; that pseudo-C cast itself is not standard compilable C++.

A bounded [reproduction script](2026-10-11_13-16-04_packet-flags-equivalence.py) executes the exact 135-byte leaf from the SHA-256-verified fixture. The rendered expressions are evaluated separately as formulas:

| Initial packed word | Mode/retry | Executable | Oracle expression | Native expression |
| --- | --- | ---: | ---: | ---: |
| `0x00000000` | 0 / 0 | 1 | 2 | 2 |
| `0x00000700` | 0 / 0 | 8 | 9 | 2 |
| `0x00000006` | 0 / 0 | 4 | 2 | 2 |
| `0x1234ABCD` | 3 / 10 | 217 | 212 | 54 |

Across all 65,536 initial low-16-bit states with mode=retry=0, the executable matched the old-plus-new model every time. Oracle's expression matched 768 cases and native's matched 4. This bounded counterexample check is sufficient to disprove equivalence; it does not exhaust all 32-bit arguments.

Repair must preserve values before and after stores, including any bitfield transformation that folds a captured load back into a later pointer read. Original Ghidra `printc.cc` and native [PrintC/PullExpression rendering](../services/decompiler/src/interface_runtime.cppm) were inspected, but the exact faulty transformation remains unisolated. The root cause is not yet confirmed. Importance is reduced from 9 to 8 because the demonstrated failure is in one exported function that the fixture entry does not call; its non-equivalence is nevertheless proven. Broader bitfield impact remains to be measured.

#### H-03. Live inputs and return values are absent from recovered interfaces — importance 8/10, confirmed examples

A different formal count alone is insufficient evidence of non-equivalence. Unused inputs may be omitted in an internal reconstruction if callers and exposed ABI stay consistent. A tail jump may nevertheless forward inputs that its wrapper never otherwise reads. The original 13 arity differences have been reassessed:

| Address | Function | Oracle → native count | Reassessment |
| --- | --- | ---: | --- |
| `0x140002828` | `_invalid_parameter` | 5 → 0 | Live forwarded values disappear: oracle passes them to `_invalid_parameter_internal`; native calls it without operands. |
| `0x14000299C` | `_invoke_watson` | 5 → 0 | All five inputs are unused in the inspected failure path. No behavior bug proved by the reduction. |
| `0x140004ED4` | `__acrt_MultiByteToWideChar` | 6 → 2 | Tail transfer must forward conversion operands and return the API result. Native loses that interface; the oracle inner call is also incomplete. |
| `0x1400053A0` | `_set_new_handler` wrapper | 1 → 0 | Incoming RCX is overwritten, so removing that input is valid. Dropping the returned pointer is a separate defect. |
| `0x140005A98` | `__acrt_WideCharToMultiByte` | 8 → 4 | Live stack input appears as `in_stack_00000040`; tail forwarding and return are incomplete. |
| `0x140006008` | `__DestructExceptionObject` | 2 → 1 | Second input is unused in the inspected body. No arity defect established. |
| `0x14000633C` | `_CallSETranslator<__FrameHandler3>` | 8 → 3 | Omitted trailing inputs are unused. No behavior defect established by this count. |
| `0x140006550` | `GetRangeOfTrysToCheck` | 6 → 5 | Both include return storage; omitted final input is unused. This difference alone is harmless. |
| `0x1400069E8` | `__C_specific_handler_noexcept` | 4 → 3 | Native calls `__C_specific_handler()` without forwarded operands and discards its returned exception disposition. |
| `0x140007618` | `CatchIt<__FrameHandler3>` | 12 → 8 | Inputs 9–11 are unused, but input 12 is live as `in_stack_00000060`. Restore the live contract, not the count alone. |
| `0x140008158` | `__InternalCxxFrameHandlerWrapper<__FrameHandler3>` | 8 → 0 | One tail-jump instruction. Oracle inlining versus a native explicit call is valid; omitted forwarded inputs and return are not. |
| `0x1400094E0` | `__mbrtowc_utf8` | 5 → 1 | Forwarded conversion inputs and return value disappear. A native caller still assigns the supposedly void call's result. |
| `0x14000A650` | `write_text_ansi_nolock` | 4 → 5 | Extra input is entangled with H-04; count alone is not its diagnosis. |

The more important symptom is **lost return values**, missed by the first revision. `FUN_1400053A0` tail-jumps to a callee returning the previous handler in RAX; `FUN_1400069E8` returns the disposition in EAX; `FUN_1400094E0` returns the conversion result in RAX. Native renders these as void functions with `return;`. The native [caller at `FUN_140009170`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140009170.md) assigns `__mbrtowc_utf8`'s result while [its report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400094E0.md) declares it void. That is an inconsistent interface, not a typedef difference.

A fresh scan found 21 native-void/oracle-nonvoid candidates. This is a screening count, **not 21 individually proven bugs**. Check return-register liveness, tail forwarding, and hidden return storage for each. H-02/H-03 likely share ABI/prototype propagation causes; fix consistent interfaces rather than individual report text.

#### H-04. Stack-probe modeling loses the known allocation size — importance 8/10, confirmed symptom

Five native reports retain `__chkstk();` followed by unresolved `extraout_RAX`, whereas Ghidra applies `alloca_probe`: `FUN_140004D44`, `FUN_140005500`, `FUN_14000A650`, `FUN_14000A758`, and `FUN_14000A874`.

In [`FUN_14000A650`](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000A650.md), instructions set `EAX=0x1450`, call `__chkstk` at `0x14000A663`, then execute `SUB RSP,RAX`. The [actual probe body](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140008F60.md) preserves RAX: its instructions only read it. Native treats the probe as an ordinary call, declares an unassigned `extraout_RAX`, and uses its negation in buffer addresses. This loses a known allocation size and leaves C dependent on an undefined input. The extra apparent parameter is not evidence of a real fifth source argument.

Original Ghidra `Ghidra/Processors/x86/data/languages/x86-64-win.cspec` under `GHIDRA_SOURCE_DIR` assigns `__chkstk` the `alloca_probe` callfixup. Missing or unapplied probe modeling is the leading explanation; the precise provider/model registration failure has not been traced. Repair the RAX-preservation and stack contract or apply the appropriate existing injection, then verify buffer and return-storage recovery. Do not remove other helper calls, such as security-cookie validation, merely because Ghidra models them away.

### Medium

#### M-02. Recovered types and symbols are less informative — importance 4/10, quality gap

Native bodies contain `DAT_*` in 39 functions versus 9 in Ghidra; 35 bodies have such a name where the oracle has none. `undefined1/2/4/8` occurs in 183 native bodies versus 64 oracle bodies. These are quality measures, not semantic-error counts.

For example, native [the lock helper](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003A44.md) calls `(*DAT_14000c0c0)(index*0x28 + base)` while Ghidra names `EnterCriticalSection(__acrt_lock_table + index)`. Calling the matching IAT slot is a valid representation of the same operation, as is indexing 0x28-byte structures by byte offset. Correct pointer offsets in the `snapshot_*` helpers do not need a behavior fix merely to gain field syntax.

Names and recovered structures help readable source lifting, so restoring available metadata is useful. Prioritize specific wrong offsets, signedness, widths, aliases, or call contracts when demonstrated. No general such failure was established from these counts; they should not outrank H-01 through H-04.

### Low

#### M-01. User-op names are opaque, but operations remain present — importance 2/10, downgraded

Twenty-one native bodies contain numbered `userop_*` names versus none in Ghidra. The earlier implication that this proves lost atomicity was too strong. In inspected examples, `userop_17`/`userop_18` are the same low-p-code operations Ghidra names `LOCK`/`UNLOCK`. Native's `userop_335` in `FUN_140005C80` corresponds to `vmovntdq_avx`, with its vector operand and store retained. Both outputs need a correct intrinsic/helper interpretation to become executable source; renaming alone does not supply atomic semantics.

Original `userop.cc` obtains names from the translator. Native [UserOpManage](../services/decompiler/src/interface_runtime.cppm) documents a numbered fallback when provider-backed operations are missing from its translator. Improve name propagation, but no lost operation or changed operand was established here. Promote a case only when semantics, operands, effects, or a required injection are actually missing.

#### L-02. Relationship differences need direct/tail/indirect normalization — importance 2/10, mixed

Outgoing sets differ in 19 reports and incoming sets in 13; this does not imply 32 bad functions. At `FUN_140002030` and `FUN_140002040`, the only instruction jumps to `FUN_140001FD0`. Native records/renders the base-destructor call; Ghidra expands its vtable store. The native-only edges correctly represent the executable and should be retained.

At `FUN_140002B20`, native C still calls address `0x140005040` despite an omitted relationship edge. This is a graph-completeness candidate, not absent control flow. Guard-dispatch edges also depend on indirect-call/injection representation. Normalize relationship kinds and check consumer requirements before declaring the remaining differences bugs; do not delete valid native edges to imitate the oracle.

#### L-03. Unknown stored convention does not prove a wrong ABI — importance 1/10, metadata only

Native stores `unknown` in 116 reports while Ghidra supplies a convention. The effective compiler-default model can still recover the same Windows x64 register/stack ABI; the original compiler specification also aliases named conventions. Actual call/return failures are covered by H-02/H-03 and need concrete diagnosis. Changing a label alone is not a behavioral fix.

### Retired findings and expected differences

#### L-01. Complete native guard-stub ranges — importance 0/10, no fix justified

The first revision incorrectly called Ghidra's `start=end` ranges zero-length. Ranges are inclusive: each oracle body has **one address**. Native covers the full two-byte `JMP RAX` at `0x14000B400` and six-byte indirect jump at `0x14000B420`, with body counts 2 and 6. Ghidra reports no original instruction in those singleton bodies but decompiles dispatch behavior. Both entries exist. Complete native instruction ranges are not evidence of a boundary bug and should not be shortened to match totals.

#### L-04. Listing base and preferred PE base have distinct contracts — importance 0/10, withdrawn

[Runtime RPC API documentation](../runtime/rpc/API.md) explicitly defines `imageBase` as the first listing row and `preferredImageBase` as a separate field. The native summary reads `imageBase`; Ghidra reports the PE preferred image base. Thus `0x140001000` versus `0x140000000` is expected under the two contracts. An optional summary-label clarification is cosmetic; no mapping or relocation bug was demonstrated.

## Problems and Resolutions

- The task began in the main checkout before the user specified `C:\RE\wt\decompiler-function-names`. The initial report file was removed from the main checkout; all comparison work and the final report are in the requested backend worktree.
- Some exploratory scripts initially failed because a Python metric attempted to convert a regex match object directly to an integer, and an `rg` command used a Windows-incompatible wildcard path. Both were corrected with a captured-group conversion and `rg -g` filtering. An initial call-graph parser also failed to recognize the report link format; the parser was corrected to read addresses from the relationship links before counting differences.
- A few wide exploratory outputs were truncated or hit the console's legacy encoding; later scans used focused output and UTF-8-safe Python output. These issues did not alter repository data or the final counts.

## Implementation Details

- The initial task was an investigation only. Reassessment edits this report and adds a bounded diagnostic script; production code and generated function reports remain untouched.
- The comparison targets are [`Ghidra SUMMARY.md`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/SUMMARY.md) and [`native SUMMARY.md`](../runtime/rpc/tests/reports/native-function-report-generation/SUMMARY.md). Both identify `services/analyzers/tests/data/test_analyzers_integration.exe`; the Ghidra summary records SHA-256 `0eb606fc5b1ffbeb8aae32a240ce764c8cf731deefb6a31afc3c7f23db9e5532`.
- Representative fixture evidence is linked in H-01 and H-02. Report links point to the exact per-function documents used for the comparison.

## Execution Timeline

- 2026-10-11 12:47:44 UTC — Started the corpus comparison and created this execution report.
- 2026-10-11 12:48 UTC — Confirmed the requested worktree, branch `re/decompiler-function-names`, and both report directories; each contains 356 function reports plus a summary.
- 2026-10-11 12:49–12:56 UTC — Compared file/address coverage, ranges, metadata, rendered C, string literals, call relationships, and selected fixture source contracts. Confirmed the two range discrepancies and ranked the semantic findings.
- 2026-10-11 13:01 UTC — Completed the initial comparison.
- 2026-10-11 13:16 UTC onward — Reassessed findings at the user's request; executed the packet-flag leaf against 65,536 initial states, checked live/unused inputs and returned registers, consulted Ghidra models, and corrected this revision. See [the reassessment execution report](2026-10-11_13-16-04_oracle-findings-reassessment.md).

## Validation

- `git status --short --branch` — confirmed the worktree is `re/decompiler-function-names`; this report is the only task artifact.
- Python corpus scan (`Path.glob('FUN_*.md')`) — 356 reports per side; identical filename/address sets; no address present on only one side.
- Python metadata/range scan — two body-range differences (`FUN_14000B400`, `FUN_14000B420`); per-report sums: Ghidra 11,120 original instructions / 50,666 p-code operations, native 11,122 / 50,668.
- Python body scans — Ghidra/native counts: undefined-width types 64/183, `DAT_*`-using bodies 9/39, `userop_*`-using bodies 0/21. After excluding include directives, no per-function string-literal differences were found.
- Original link check: all 19 local links resolved. Reassessment links are validated separately in its execution report.
- Python relationship scan — outgoing function-set differences in 19 reports and incoming differences in 13 reports.
- `rg` warning scan — no current native report contains `Function flows out of bounds` or `Halt missing`; generic warning-bearing bodies were 85 in Ghidra and 104 in native, mostly due to overlapping underscore-prefixed global warnings and jump-table recovery comments. Warning count alone was not treated as a semantic finding.
- Source inspection — verified `LoadStringW`'s four-argument declaration and 64-character buffer use, the two-argument `LocalAlloc` declaration and allocation sizes, the `GetSystemTimeAsFileTime` output pointer, and the `update_packet_control_flags` pre-update calculation.
- Initial comparison: no backend builds or tests. Reassessment: `python -X utf8 tasks/2026-10-11_13-16-04_packet-flags-equivalence.py` passed (two persisted-script runs: command times 0.313/0.442 seconds, diagnostic times 0.122/0.237 seconds; the second run validates the added x64 architecture guard). This executes a bounded fixture leaf, not a backend suite. Original Ghidra `printc.cc`, `userop.cc`, `x86-64-win.cspec`, native printer/provider code, and the RPC base contract were inspected. No production behavior changed.

## Performance and Process Reflection

- Total wall-clock duration: approximately 14 minutes, from 12:47:44 UTC through 13:01:42 UTC. About 9 minutes were spent scanning and checking reports/source, about 4 minutes writing and revising this report, and about 1 minute on final consistency checks. The individual local scan commands completed in under a second; no build or test wait time was incurred.
- The initial worktree correction cost roughly 1 minute and required removing the misplaced report before continuing. No parallel agents, worktree conflicts, or duplicated code work occurred.
- A handful of exploratory commands needed one retry each for quoting, console encoding, wildcard syntax, or parser assumptions; each failed attempt returned in under a second. Focused output and section-aware parsing resolved them without repository side effects.
- Focused corpus scans were appropriate because the deliverable is a differential report. Running tests would not validate the report contents and was intentionally skipped. A reusable report-comparison script with explicit schema parsing would reduce setup and eliminate ad hoc parser retries in a future corpus review.

## Final Outcome

Reassessment confirms that `update_packet_control_flags` needs a semantic fix, but Ghidra's expression is also incorrect. Required call inputs, live return values, and stack-probe modeling remain the main repair targets. Unused-input reductions, valid tail-call edges, complete guard-stub ranges, and the documented listing-base contract should not be changed merely to match Ghidra. Numbered user-op names and generic types have lower priority unless concrete semantic loss is shown. No production fix or full backend test run was part of this reassessment.
