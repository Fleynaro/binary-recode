# Advanced Low P-Code Boundary Test Planning

## Task Statement

Keep the three previously added Low P-Code integration tests for now. Prepare a plan for 10 to 20
of the most difficult missing boundary scenarios that exercise the decompiler's capabilities
extensively. For each proposed test, describe the input in Low P-Code (pseudocode is acceptable)
and show the approximate expected C alongside it. This follow-up is planning only; do not implement
the proposed tests yet.

Continue in the isolated backend/frontend worktree pair created for the preceding task. All new
task documentation belongs to this worktree.

## Execution Timeline

- **2026-10-09 09:44:26 UTC:** Started this follow-up; inspected the clean worktree and repository
  instructions. Started comparing candidate scenarios with integration and datatest coverage.
- Created this execution report before continuing the investigation.
- **09:48:08 UTC:** Completed the main source-contract investigation: Low P-Code vocabulary,
  relative branch handling, provider metadata, generic architecture, and existing mixed-width,
  volatile and alias/call scenarios.
- Designed 15 combinations with paired input/output listings, explicit widths, metadata,
  boundary vectors and semantic observables.
- **10:06:23 UTC:** Wrote the complete draft with 15 adjacent Low P-Code/C tables.
- **10:07:05 UTC:** Detected and repaired a documentation chunk-writing error; restored exact
  authored content before further review.
- **10:08:38 UTC:** Initial structural/link/content validation passed.
- **10:11:03 UTC:** Refined call scenarios with owned stack frames, SP restoration, preserved
  scalar/pointer storage and post-call local-address recovery.
- **10:13:59 UTC:** Completed the final content, opcode, link and whitespace review.
- **2026-10-09 10:16:31 UTC:** Finalized this execution report.

## Implementation Details

Created [the 15-scenario plan](advanced-low-pcode-decompiler-test-plan.md). Its adjacent-column
listings cover:

| IDs | Contracts |
|---|---|
| LP01-LP03 | Three-entry irreducible CFG; cyclic phi permutation with two latches and negative relative branches; overlapping subregister writes with loop feedback |
| LP04-LP07 | Four-limb carry/borrow; 128-by-64 restoring division with a 65-bit trial; ordered signed saturation; cross-limb variable rotation |
| LP08-LP10 | Guarded dangerous operations; overlap-sensitive movement and ordered checksum; unaligned signed-field RMW in both data byte orders |
| LP11-LP15 | Escaped stack object across an opaque call; volatile read/read/ack/read ordering; IEEE NaN/zero/narrowing; signed computed switch inside a loop; joined hidden structure returns with a no-return exit |

The plan includes a critical review, implementation order, prerequisites and future focused
build commands. It deliberately checks richer output than successful decompilation or a single
substring. It distinguishes graph/C/golden regression evidence from differential execution,
because the inspected harness does not establish an executor for arbitrary low input or printed C.

Relevant source contracts and coverage:

- [Integration tests](../services/decompiler/tests/decompiler_integration_tests.cppm).
- [Ported datatests](../services/decompiler/tests/decompiler_datatests.cppm).
- [Provider/test infrastructure](../services/decompiler/tests/decompiler_test_support.cppm).
- [Low P-Code builder](../core/domain/low_pcode.cppm) and [opcode vocabulary](../core/domain/pcode_opcode.cppm).
- [Public decompiler metadata](../services/decompiler/src/decompiler.cppm).
- [Native relative-branch handling](../services/decompiler/src/interface_runtime.cppm).

No source, build configuration, existing tests, golden reports or module behavior changed.
No Ghidra feature was ported and no new C++ module or dependency was created.

## Problems and Resolutions

1. **Coverage-search noise.** An initial broad search included golden reports and returned excessive
   output. Narrowed subsequent reads to the owning source files and relevant contracts.
2. **Incorrect guessed paths.** Three source-query batches reported nonexistent paths or an invalid
   wildcard path. Used file discovery and the actual services/decompiler/src/decompiler.cppm
   location. These were investigation/tooling errors, not source failures.
3. **Chunk-write truncation.** The first plan write removed the last character of each of six
   chunks because it incorrectly assumed the PowerShell here-string retained its closing newline.
   The file had 55,629 characters instead of 55,635; one damaged token was RETstate).
   Rewrote all chunks without removing a character and confirmed exact authored-content hashing.
4. **False overlap in the first LP03 draft.** Offsets +1:2 and +3:4 are adjacent. Changed the second
   slice to +2:4 and corrected the C mask/shift, creating a real one-byte overlap.
5. **ABI assumptions.** Made LP11/LP15 frame ownership, SP preservation, live-value preservation and
   post-call reloads explicit. The existing generic factory is 32-bit and needs a test-only expanded
   architecture/compiler-profile setup for these planned cases.
6. **Unsupported function-pointer metadata.** The public TypeKind has no function-prototype type.
   Selected conditional direct calls for LP15 instead of claiming a fully described indirect
   hidden-return factory was already expressible.
7. **Oracle limits.** MemoryProvider supplies analysis memory metadata rather than device execution
   traces. The plan identifies the runtime execution infrastructure needed for stronger semantic
   claims; it does not pretend that a checked-in golden proves equivalence.

Failed source-query batches, with measured batch durations:

| Command | Duration | Result |
|---|---|---|
| rg -n 'struct (ArchitectureDescription\|FlowDescription\|RegisterDescription\|VariableStorage\|PcodeOp)\|volatile\|clobber\|jump_table\|JumpTable\|FlowOverride' core/domain/decompiler* services/decompiler/decompiler.cppm services/decompiler/tests/decompiler_test_support.cppm | 0.147 s | Invalid wildcard path and missing decompiler.cppm; later commands in that batch masked the rg status |
| rg -n 'struct FlowDescription\|struct ArchitectureDescription\|struct RegisterDescription\|struct PrototypeDescription\|unaffected\|killed_by_call\|clobber\|jump_table' core/domain services/decompiler/api services/decompiler/tests/decompiler_test_support.cppm | 0.615 s | Missing api directory; batch exit 1 |
| rg -n 'struct FlowDescription\|struct ArchitectureDescription\|struct RegisterDescription\|struct PrototypeDescription\|jump_table\|clobber\|killed_by_call' services/decompiler/decompiler_provider.cppm services/decompiler/decompiler_api.cppm | 0.734 s | Both guessed paths missing; batch exit 1 |

The backslash escapes above protect Markdown table separators; the shell patterns used ordinary
regex alternation characters.

## Validation

- Reviewed all 15 Low P-Code/C pairs for branch polarity, return-target semantics, byte widths,
  carry/borrow direction, partial-register masks, memory ordering, call storage, signedness and
  defined reference-C evaluation.
- Ran the structural/content/link check twice: once for the first corrected draft and once after
  final ABI and notation revisions. Final check measured **0.150 s**
  inside PowerShell (0.283 s command wall time).
- Final results: **15 unique scenarios, 15 paired tables, 24 valid Markdown links, zero missing
  links, zero unknown opcodes, zero trailing-whitespace matches, and zero non-ASCII characters**.
- Compared an in-memory hash of the authored plan with the file hash: exact match across all
  56,837 characters.
- Ran the new-file whitespace review once:

```powershell
git diff --no-index --check -- /dev/null tasks/advanced-low-pcode-decompiler-test-plan.md
```

  No whitespace error was reported. Exit 1 represents the added-file difference. Git emitted its
  existing LF-to-CRLF normalization notice.
- Reviewed git status: exactly the two new task Markdown files; no source or pre-existing file diff.
- No builds, test execution, formatting or static analysis were run. The latest request is a
  documentation-only plan, so compile/runtime validation is intentionally reserved for the
  implementation phase. C listings are approximate contracts, not compiled translation units.

Exact final structural/content/link/opcode check:

```powershell
$timer = [Diagnostics.Stopwatch]::StartNew()
$planPath = 'tasks/advanced-low-pcode-decompiler-test-plan.md'
$planText = [IO.File]::ReadAllText((Join-Path (Get-Location) $planPath))
$planHash = [uint64]2166136261
foreach ($character in $planText.ToCharArray()) { $planHash = (($planHash -bxor [uint64][char]$character) * [uint64]16777619) -band [uint64]4294967295 }
$headers = @([regex]::Matches($planText, '(?m)^## LP(\d{2}):') | ForEach-Object { $_.Groups[1].Value })
$anchors = @([regex]::Matches($planText, '<a id="(lp\d{2})"></a>') | ForEach-Object { $_.Groups[1].Value })
$missingLinks = @()
$linkCount = 0
foreach ($match in [regex]::Matches($planText, '\]\(([^)]+)\)')) { $linkCount++; $target = $match.Groups[1].Value; if ($target.StartsWith('#')) { if ($anchors -notcontains $target.Substring(1)) { $missingLinks += $target } } elseif (-not (Test-Path -LiteralPath (Join-Path 'tasks' $target))) { $missingLinks += $target } }
$opcodeSource = [IO.File]::ReadAllText((Join-Path (Get-Location) 'core/domain/pcode_opcode.cppm'))
$invalidOpcodes = @(@('BOOL_AND','BOOL_OR','BRANCH','BRANCHIND','CALL','CBRANCH','COPY','FLOAT2FLOAT','FLOAT_DIV','FLOAT_EQUAL','FLOAT_LESS','FLOAT_NAN','FLOAT_SUB','INT_ADD','INT_AND','INT_CARRY','INT_EQUAL','INT_LEFT','INT_LESS','INT_LESSEQUAL','INT_MULT','INT_NOTEQUAL','INT_OR','INT_RIGHT','INT_SBORROW','INT_SCARRY','INT_SDIV','INT_SEXT','INT_SLESS','INT_SREM','INT_SRIGHT','INT_SUB','INT_XOR','INT_ZEXT','LOAD','PIECE','STORE','SUBPIECE') | Where-Object { -not $opcodeSource.Contains('"' + $_ + '"') })
$timer.Stop()
$result = [PSCustomObject]@{Characters=$planText.Length; Hash=$planHash; Cases=$headers.Count; UniqueCases=(@($headers | Select-Object -Unique)).Count; PairedTables=([regex]::Matches($planText, '<thead><tr><th>Low P-Code')).Count; ClosingTables=([regex]::Matches($planText, '</table>')).Count; MarkdownLinks=$linkCount; MissingLinks=$missingLinks; InvalidOpcodes=$invalidOpcodes; TrailingWhitespace=([regex]::Matches($planText, '(?m)[ \t]+$')).Count; NonAscii=([regex]::Matches($planText, '[^\x00-\x7F]')).Count; Seconds=$timer.Elapsed.TotalSeconds}
$result | ConvertTo-Json -Compress
if ($headers.Count -ne 15 -or $anchors.Count -ne 15 -or $missingLinks.Count -ne 0 -or $invalidOpcodes.Count -ne 0) { exit 1 }
```

## Performance and Process Reflection

- Elapsed wall time through this final report update: **32 min 5 s**.
- Main investigation: **3 min 42 s** (task start to 09:48:08).
- Scenario design and initial document authoring: **18 min 15 s** (09:48:08 to 10:06:23).
- Critical revisions and document validation: **7 min 36 s** (10:06:23 to 10:13:59).
- Final reporting consumed the remaining elapsed time above. These phase ranges include reasoning,
  tool overhead and review; editing versus reading inside each phase was not separately timed.
- Builds/tests: **0 runs, 0 s**. External waits: **0**. No asynchronous command polling was used.
- Structural/link validation: **2 runs**; initial tool cell approximately 1.7 s, final command
  duration above. Character-count probes: **2 runs**, 0.087 s and 0.059 s. New-file diff review:
  **1 run**, 0.057 s.
- Plan writes: **19 short synchronous commands**: six initial chunks, six truncation repairs,
  six ABI-review chunks, and one final notation update. The report was created at task start
  and finalized here.
- Retry/setup loss: approximately **1-2 min**, estimated from the source-query and chunk-repair
  UTC intervals; this time is included in the phase totals. No code/build failure occurred.
- No parallel agents, competing worktree edits, rebases, blocked files or duplicated implementation.
- A similar task would be faster by discovering exact source paths before contract searches,
  limiting coverage scans to source files initially, and using correct here-string semantics on
  the first write. A structured scenario template helped keep all 15 cases comparable.

## Final Outcome

Completed the requested planning phase: 15 difficult boundary scenarios, Low P-Code pseudocode
paired with approximate expected C, metadata assumptions, boundary vectors, semantic checks,
critical review and a future implementation/validation order.

The earlier three tests remain intact. Implementation and execution of the proposed tests are
pending a subsequent implementation request. The plan explicitly records the expanded generic
fixture/compiler-profile and execution-oracle prerequisites.
