# Hypothesis System Documentation Task Report

## Task Statement

Research the current hypothesis system across the project and create a detailed English Markdown document explaining what exists and how it works. Use **todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md** as the current progress record and **todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md** as the original plan. Enumerate the current hypotheses and explain how and when each is generated; explain how CFG/DFG hypotheses arise during candidate function decompilation and whether struct-field analysis runs immediately afterward; trace ABI CALL ENDPOINT and ABI CALL RETURN, including the fallback used when caller DFG argument candidates are absent; explain SameType and guard hypotheses in depth; and document support, storage, deletion/withdrawal, and invalidation. The resulting document must also be a source-linked map to the relevant subsystems.

## Execution Timeline

- **2026-10-12 16:48:29 UTC:** Task started. Created this report before substantive investigation.
- **Early investigation:** Ran **scripts\show_project_paths.bat** and identified the backend and sibling VS Code checkout. Attempted **scripts\setup_multi_workspace.bat**; it reported the frontend checkout existed, prompted about a differing workspace file, received no valid Y/N response, retained the existing workspace, and completed its readiness message. No workspace files were changed by this task.
- **Investigation:** Read the supplied progress report through checkpoint 81, the integration plan, current subsystem READMEs, production identity constructors, and focused code paths in graph export, project publication, endpoint derivation, hypothesis storage, RPC, and the frontend viewer.
- **Documentation:** Created **todo/hyp-system/HYPOTHESIS_SYSTEM_DEEP_DIVE.md**, a 526-line English source map covering the current catalogue, candidate-decompilation lifecycle, ABI endpoint rules and fallback, struct/array fields, SameType, guards, aggregates, support/persistence/invalidation, RPC/UI, limitations, and source navigation.
- **Validation:** Validated 166 local Markdown links, target files, numeric line anchors, and heading anchors; checked new Markdown for trailing whitespace and Cyrillic text; and inspected the source-control status. Final review completed at approximately 2026-10-12 17:10 UTC.

## Implementation Details

- The deliverable is [HYPOTHESIS_SYSTEM_DEEP_DIVE.md](../todo/hyp-system/HYPOTHESIS_SYSTEM_DEEP_DIVE.md).
- Key findings include:
  - CFG/DFG hypotheses are created from the same complete candidate-aware decompilation result; a second decompilation is not needed for graph creation.
  - The graph publication hook immediately calls function-entry StructField and ArrayField derivation. Endpoint-rooted field/array work waits for the exact endpoint/callee graph evidence.
  - The ABI fallback applies only when the caller has no High DFG call-argument candidates at that call instruction. It can use complete raw entry-backed call-boundary bytes, but still needs an exact callee entry DFG value. It does not fill a single unmatched slot when other High argument candidates are present.
  - SameType is a level-specific, scoped, proof-carrying relation. Current ABI rules create narrowly supported call-context links; the query preserves route and context rather than merging subjects globally.
  - Hypothesis propositions and lifecycle changes are event-backed. The runtime registry is a replayed copy-on-write projection; withdrawal removes active support without destructively deleting immutable history.
  - Explicit selected-layout materialization exists, while automatic full-layout inference and broader migration/acceptance gates remain incomplete.
- The document links the relevant domain, project, registry, event-store, RPC, test, and sibling frontend sources.

## Problems and Resolutions

- Broad recursive **rg** searches produced output larger than the tool's display budget and were truncated. Narrowed searches to specific symbols/files and used focused README excerpts; no source data was lost.
- Several **apply_patch** payloads were rejected because unescaped Markdown backticks terminated their JavaScript template literals. One report-rewrite attempt had deleted the starter report before its replacement payload failed; the report was immediately recreated at its original timestamped path and maintained with the complete required sections. The final deep dive uses Markdown emphasis for identifiers and no embedded code-span delimiters.
- The first Markdown link checker reported three line anchors as out of range because PowerShell **Measure-Object -Line** undercounted the source files. Replacing the count with **[IO.File]::ReadAllLines(...).Length** validated the numeric anchors and file targets. A later heading-anchor check exposed a bad hand-written slug for the CamelCase heading **SameType**; changed the links to GitHub's **sametype** slug and reran the full check successfully.
- The first hygiene-check PowerShell command failed to parse a **$file:** interpolation. Changed it to **$($file):...** and reran successfully. These were documentation-tooling errors, not source or implementation failures.

## Validation

- **scripts\show_project_paths.bat** — completed; backend and sibling frontend paths identified.
- **scripts\setup_multi_workspace.bat** — readiness completed with the pre-existing workspace retained after the noninteractive prompt received no valid response; no files changed.
- PowerShell Markdown-link scan using **Resolve-Path**, **Test-Path**, and **ReadAllLines** — **166 local links validated**, all linked files exist, and all numeric line and heading anchors resolve.
- PowerShell hygiene scan over the deep-dive and this report — **no trailing whitespace and no Cyrillic text**.
- **git diff --check** — completed with no diagnostics. Because both deliverables are untracked, the separate hygiene scan was used to inspect their contents directly.
- No build or tests were run. This task changes documentation only, and the repository instructions prohibit running tests unless requested.

## Performance and Process Reflection

- **Total wall-clock duration:** approximately 22 minutes, measured from the recorded start at 16:48:29 UTC to final review near 17:10 UTC.
- **Estimated effort:** about 9 minutes investigating sources/status, 9 minutes drafting/editing the deep dive and execution report, 2 minutes link/content validation, and about 2 minutes for workspace/tool setup and retries. These are rounded estimates because source-reading and writing time were not instrumented separately.
- **Build/test time and runs:** no builds or tests were run; each therefore has zero runs and zero duration. A focused documentation check was appropriate for this documentation-only change.
- **Validation command timings:** the first link scan took about 1.50 seconds and failed due to its line-count method; the corrected file/line scan took about 0.21 seconds. The first full heading-anchor pass took about 0.53 seconds and found the SameType slug mismatch; the corrected full scan took about 0.30 seconds and passed. The failed hygiene parser took about 0.08 seconds; the corrected scan took about 0.07 seconds. **git diff --check** completed in under one second.
- **Retries and output management:** one broad search output was truncated, then replaced with targeted searches. Several patch payloads and two PowerShell validation scripts needed syntax/measurement fixes. No time was spent waiting on builds, tests, external services, or agents.
- **Parallel work/worktrees:** none. No subagents were used and no files were changed in another worktree.
- **Process improvement:** start with bounded source-symbol searches, and use a link checker that counts file lines through the filesystem API. For a similar documentation task, extracting all source references before drafting would also reduce late link corrections.

## Final Outcome

- Completed the requested detailed, source-linked hypothesis-system guide at [todo/hyp-system/HYPOTHESIS_SYSTEM_DEEP_DIVE.md](../todo/hyp-system/HYPOTHESIS_SYSTEM_DEEP_DIVE.md).
- The report distinguishes current implementation from the original design plan and records the limitations and pending integration work visible in the current source/progress history.
- No implementation code changed. Builds and tests remain intentionally unrun for this documentation-only task.
