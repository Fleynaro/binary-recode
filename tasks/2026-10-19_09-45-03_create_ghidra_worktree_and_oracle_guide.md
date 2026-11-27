# Prepare Ghidra Worktree and Oracle Testing Guide

## Task Statement

Create a separate worktree for the Ghidra repository used for analyzer comparisons, based on the same Ghidra branch and source state used for the ongoing work. Also write a detailed Markdown guide explaining how to test native analyzers against Ghidra oracles, including Ghidra build and run setup, logs and OpenTelemetry, report generation, and practical commands. Save the guide in the user's Downloads folder. Preserve the current AIF-only focus in the existing backend worktree.

## Execution Timeline

- 2026-10-19 09:45 UTC — Inspected the Ghidra repository at `C:\Users\Fleynaro\Desktop\GTA-5-Android\ghidra`; its current branch is `analyzer` at `bcb56e4743`, with a clean worktree.
- 2026-10-19 09:46 UTC — Read the Ghidra repository's `AGENTS.md` and checked the project's native CLI, oracle workflow, headless report extension, and observability documentation for current command syntax.
- 2026-10-19 09:47 UTC — Created the Ghidra linked worktree under the paired analyzer worktree group. Since Git cannot attach the already-checked-out local `analyzer` branch to two worktrees, created branch `analyzer-other-stages` at the exact same base commit, `bcb56e4743`.
- 2026-10-19 09:48 UTC — Authored the oracle-testing guide in the Windows Downloads folder; verified its size, headings, and balanced fenced code blocks.
- 2026-10-19 09:50 UTC — Rechecked the Ghidra worktree branch/HEAD/clean status and confirmed the guide exists. Returned to the existing AIF-only investigation after finishing these deliverables.
- 2026-10-19 09:55 UTC — While querying the existing AIF traces, tested the guide's Tempo TraceQL example against Grafana. The documentation's pipe form returned a parser error; replaced it with the equivalent validated span-attribute predicate inside the selector and checked the updated file.

## Implementation Details

- Created the Ghidra worktree at `../../wt/analyzer-other-stages/ghidra` relative to the current paired worktree group. It is on `analyzer-other-stages` at `bcb56e4743`, matching the original `analyzer` branch's exact source state. The original checkout remains clean and on `analyzer`.
- Wrote `Downloads/analyzer-oracle-testing-guide.md` (20,306 bytes, 214 lines). It documents matched analyzer sets/options, native build and CLI profiles, Ghidra Gradle builds, PyGhidra and headless oracle export, realtime native oracle verification, repeats and reports, string/bookmark comparison, progress files, and Loki/Tempo queries.
- The guide records the no-persistence contract for benchmark runs and gives a staged workflow for large binaries. Commands and telemetry patterns were checked against the current CLI help, `services/analyzers/tests/cli/README.md`, `tests/ghidra_analysis_oracle/README.md`, `docs/OBSERVABILITY.md`, the Ghidra report script help, and Ghidra's `AGENTS.md`.
- No source changes were made to either repository for this worktree/documentation task. The ongoing AIF implementation and its tests remain in the original backend task worktree and are not copied into the user's parallel analyzer worktree.

## Problems and Resolutions

- The `analyzer` branch was already checked out in the original Ghidra checkout, so a second linked worktree could not use that same local branch name. Resolved by creating a distinct branch at the identical commit; both worktrees now represent the same source tree state without moving or changing the original checkout.
- The first guide-write attempt failed with a JavaScript orchestrator syntax error before touching the destination file. Reissued the write using a PowerShell here-string and verified the resulting Markdown file; no partial file or repository mutation remained from the failed attempt.
- The Ghidra source contains local telemetry/build instructions and its own uncommitted-state constraints. Those were reviewed before worktree creation; the source checkout was clean and no protected state or telemetry data was modified.

## Validation

- Ghidra source checkout: `git status --short`, `git branch --show-current`, `git rev-parse HEAD`, and `git worktree list` confirmed clean source branch `analyzer` at `bcb56e4743` and the additional linked worktree.
- New Ghidra worktree: `git status --short`, `git branch --show-current`, and `git rev-parse HEAD` confirmed clean branch `analyzer-other-stages` at `bcb56e4743`.
- Guide: checked that the Downloads file exists, is 20,306 bytes and 214 lines, has all 11 expected section headings, and has 34 balanced Markdown fence markers. Reviewed the opening and final workflow/checklist sections for readability. Tested the Tempo TraceQL query against Grafana; after the initial pipe-form parser error, the selector predicate form succeeded and the guide was updated.
- No build or tests were run: this task changes neither analyzer source nor executable behavior. Ghidra build/oracle commands are described in the guide but were not executed as part of this documentation/worktree task.

## Performance and Process Reflection

- Total wall-clock duration was about 10 minutes from 09:45:03 UTC to the final 09:55 UTC verification. Initial repository inspection took less than one second; Ghidra worktree creation took about 13.4 seconds; initial guide validation took about 2.6 seconds. Testing the actual Tempo query exposed one documentation error and took about five additional minutes including the correlated-trace inspection and guide correction. The guide write also needed one retry after a pre-write orchestration syntax error, costing less than one second.
- No builds or tests were applicable. No parallel agents were used. The branch-name conflict was expected Git worktree behavior and was resolved once by using a new branch at the same commit.
- A faster similar task would reuse the CLI and observability command references already assembled in the existing analyzer task report and directly write/validate the guide in one PowerShell operation, while retaining the exact source and output checks.

## Final Outcome

- Completed: a clean Ghidra worktree exists at the same source commit as the original `analyzer` branch, and the detailed oracle-testing guide is available in the user's Downloads folder.
- Intentionally omitted: building Ghidra and running another oracle analysis, since neither was requested for this worktree/documentation task and no source behavior changed.
- The main AIF-only correctness investigation remains active in the original backend task worktree; this task did not change its analyzer set or implementation.
