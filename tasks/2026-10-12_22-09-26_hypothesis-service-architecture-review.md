# Hypothesis Service Architecture Review

## Task Statement

Research the repository architecture and current hypothesis implementation, then create a maximally detailed English Markdown report with source links evaluating whether substantial hypothesis-system logic now split across core and runtime should move into a dedicated service under services. Explain the arguments for and against, including logic centralization and testing, rule/resolver ownership, ABI endpoint fallback, runtime orchestration, dependency direction, and whether hypotheses can remain conceptually central while their implementation is owned by a feature service. The report must provide a practical architecture assessment detailed enough to guide a decision.

## Execution Timeline

- 2026-10-12 22:09:26 UTC: Task started; report created before substantive investigation.
- 2026-10-12 22:10–22:14 UTC (approx.): Inspected architecture layer rules, core/runtime/services READMEs, CMake target dependencies, hypothesis registry/projection/resolver, graph publication call sites, endpoint rules, existing integration plan/progress/deep-dive documents, and the test target split.
- 2026-10-12 22:14 UTC: Chose to distinguish in-process capability extraction from whole-subsystem relocation and from an out-of-process service; drafted a split-ownership recommendation and staged migration plan.
- 2026-10-12 22:14–22:15 UTC (approx.): Created the source-linked assessment and reviewed its recommendation and source map.
- 2026-10-12 22:15–22:18 UTC (approx.): Resolved PowerShell display-encoding ambiguity, rechecked local links/line anchors and both new Markdown files for whitespace, and reviewed the final worktree state.

## Implementation Details

- Created [HYPOTHESIS_SERVICE_ARCHITECTURE_ASSESSMENT.md](../todo/hyp-system/HYPOTHESIS_SERVICE_ARCHITECTURE_ASSESSMENT.md), a 349-line assessment with 81 local source/document links.
- The report distinguishes an in-process feature service from whole-subsystem relocation and a separate process; separates stable core values/events and runtime lifecycle from producer algorithms; maps current source ownership; and gives arguments for/against, a service contract outline, build/test/telemetry consequences, migration phases, gates, risks, and a source map.
- The recommendation is to incrementally move inference policy to an in-process hypothesis service while keeping canonical models/contracts/events in core and persistence, support, projection, and commit lifecycle in runtime.

## Problems and Resolutions

- Several exploratory shell commands used globs that PowerShell did not expand as expected (`services/*/CMakeLists.txt`, `scripts/build*`); they returned path errors and were replaced by explicit file lists and `rg --files`.
- One PowerShell excerpt command interpolated `$p:` as a drive-qualified variable and failed parsing; changed it to string concatenation before rerunning the source excerpt.
- One validation wrapper indexed the `Promise.all` result incorrectly and raised a JavaScript `TypeError` before printing the completed subprocess outputs; reran the validations with indexed results.
- The first whitespace check was launched from the wrong working directory and could not find the report. Reran it from the repository root. The final check reported no whitespace errors; Git emitted only its line-ending normalization notice.
- PowerShell console output made typographic punctuation appear as mojibake during a visual check. A `Get-Content`-based scan initially produced false positives; a raw UTF-8 file read with the .NET Unicode-category regex established the file contents accurately. The final raw-file scan found zero Cyrillic characters.
- One final compact PowerShell verification command failed to parse because nested interpolation confused a closing parenthesis; split the output into separate statements and reran successfully. It did not execute the file checks.
- These were command/wrapper mistakes, not project or document-content failures. Individual failed calls completed in under one second; aggregate time spent resolving command syntax and display-decoding issues is estimated at about 26 seconds.

## Validation

- Source review: read the current architecture section on in-process services and layer rules, CMake files for core/runtime/services/runtime-project, relevant READMEs, hypothesis model/event/store/projection/resolver/currentness modules, graph and ABI producer call sites, and current hypothesis plan/progress/deep-dive documents.
- Local Markdown link audit: the following inline PowerShell validator resolved 81 assessment links and verified that every referenced `#L<n>` anchor is within the target file. A final run checked both files (81 assessment links and 2 task-report links). Result: all resolved.

  ```powershell
  $p='todo/hyp-system/HYPOTHESIS_SERVICE_ARCHITECTURE_ASSESSMENT.md'; $base=(Resolve-Path (Split-Path $p)).Path; $links=[regex]::Matches((Get-Content $p -Raw),'\[[^\]]+\]\(([^)]+)\)'); $bad=@(); foreach($m in $links){$href=$m.Groups[1].Value; if($href -match '^(https?://|mailto:)'){continue}; $parts=$href -split '#',2; $target=Join-Path $base $parts[0]; if(-not (Test-Path -LiteralPath $target)){ $bad += "MISSING $href"; continue }; if($parts.Count -gt 1 -and $parts[1] -match '^L(\d+)$'){ $line=[int]$Matches[1]; $n=(Get-Content -LiteralPath $target).Count; if($line -gt $n){$bad += "LINE-OUT-OF-RANGE $href ($n lines)"} } }; "Local links checked: $($links.Count)"; if($bad.Count){$bad; exit 1}else{'All local links and line anchors resolve.'}
  ```

- Language scan: `$p=(Resolve-Path 'todo/hyp-system/HYPOTHESIS_SERVICE_ARCHITECTURE_ASSESSMENT.md').Path; [regex]::Matches([System.IO.File]::ReadAllText($p),'\p{IsCyrillic}').Count`. Result: zero Cyrillic characters.
- Whitespace validation: `git diff --no-index --check -- /dev/null todo/hyp-system/HYPOTHESIS_SERVICE_ARCHITECTURE_ASSESSMENT.md`, run from `C:\RE\re`. Result: no whitespace errors; Git printed an LF-to-CRLF normalization notice for the working copy.
- Final worktree review: `git status --short` showed only the expected task report and requested assessment as untracked files.
- No build or test commands were run. This task changes documentation only; executable checks would not validate the architecture claims better than the targeted source, dependency, link, and whitespace review.

## Performance and Process Reflection

- Start time: 2026-10-12 22:09:26 UTC. The user-local date was 2026-10-13; the task filename correctly uses the UTC date. Total elapsed time through final validation at approximately 22:18:48 UTC was approximately 9 minutes 22 seconds.
- Time allocation estimate: approximately 4 minutes investigating source/architecture, 2 minutes 45 seconds drafting/editing, 2 minutes 11 seconds validating the deliverables, and 26 seconds of command/wrapper recovery. Estimates use the UTC start/end timestamps and the investigation, drafting, and validation milestones; no per-stage profiler was used. There were no builds or tests, so each had zero runs and zero runtime.
- Validation was focused rather than broad because only Markdown documentation changed. The local-link audit ran twice (first on the assessment, then on both files); the whitespace wrapper was attempted five times (two attempts failed before checking content, while three completed: one assessment-only check and two final checks over both files); the raw-file language scan was run on the assessment and then on both files. These checks were chosen to match the deliverables.
- No agents, worktrees, merges, rebases, or file conflicts were involved. No long-running commands or waits occurred.
- For a similar assessment, use explicit PowerShell file lists instead of shell globs, read UTF-8 files through a known decoder when validating Unicode, and print each subprocess result before indexing batched validation results; this would avoid the command retries and display-encoding investigation observed here.

## Final Outcome

- Completed. The source-linked assessment is available at [todo/hyp-system/HYPOTHESIS_SERVICE_ARCHITECTURE_ASSESSMENT.md](../todo/hyp-system/HYPOTHESIS_SERVICE_ARCHITECTURE_ASSESSMENT.md). It concludes that extracting inference rules into an in-process feature service is promising, while moving the domain model, durable event vocabulary, registry/support lifecycle, projections, and project commit behavior would violate current ownership boundaries. No implementation or test changes were requested or made.
