# Revise the Runtime Refactoring Plan

## Task Statement

Update the existing root [`../REFACTOR.md`](../REFACTOR.md) to address the review findings in [`../runtime/REVIEW_REPORT.md`](../runtime/REVIEW_REPORT.md) and [`../runtime/rpc/REVIEW_REPORT.md`](../runtime/rpc/REVIEW_REPORT.md). Clarify the RPC source/type module dependency graph, map telemetry classes to complete one-class-per-module files and define their private collaboration, strengthen the optional JSON-library migration gate to preserve current APIs and characterize wire behavior, and correct the validation checklist for the actual build/format/tidy wrappers. This is a planning/documentation task. Do not change production code.

## Execution Timeline

- 2026-10-01 09:44:02 UTC: recorded task start and checked the current tree and review finding IDs.
- 2026-10-01 09:44–09:56 UTC: edited the RPC service split table/dependency direction, telemetry package/module/access plan, JSON library gate, writer behavior note, checklist, and expected outcome. Updated both review reports' remediation tracking after the plan addressed their findings.
- 2026-10-01 09:57 UTC: corrected a link-check command that assumed every report had a containing directory. Re-ran it with an absolute parent path; it confirmed all new plan/report/task links resolve. Three unresolved links are historical ignored RPC build artifacts.
- 2026-10-01 10:03 UTC: on the user's repeat request, rechecked the plan against the same review. Clarified the private `ContextSnapshot` factory as well as its opaque-context accessor, and made the public facade's selective re-export rule explicit.
- 2026-10-01 10:03:59 UTC: reran plan-text assertions, link validation, and `git diff HEAD --check`; all passed.

## Implementation Details

- Target: [`../REFACTOR.md`](../REFACTOR.md).
- Source findings: [`../runtime/REVIEW_REPORT.md`](../runtime/REVIEW_REPORT.md#findings-medium) and [`../runtime/rpc/REVIEW_REPORT.md`](../runtime/rpc/REVIEW_REPORT.md#findings-medium).
- Clarified the directed RPC flow and named `TypeRenderer`, `SourceMutationCoordinator`, `GeneratedSourceRepository`, and immutable artifact/change-set modules. Assigned backend endpoint handler owners and specified artifact consumers.
- Mapped telemetry classes into one complete `.cppm` each, named their module interfaces, specified a type-erased internal context bridge, and kept the original module as a selective API facade.
- Kept `JsonValue`'s exposed STL containers as the compatibility boundary. Made the parser-only library adapter the first experiment, characterized serializer/API behavior, separated potential correctness changes, and added a library-owned DOM as a separate API migration.
- Made wrapper commands and tidy's `.cppm` skip behavior explicit; format before focused builds, record tidy coverage, then run the full test gate.
- Corrected the generated-file temporary rename fallback description: it removes the existing destination after rename failure, so the plan no longer promises uninterrupted atomic replacement.
- On the repeat check, identified that `context.cppm` capture/extract functions would lack a way to call the snapshot's private constructor across module boundaries. Added a friend `detail::make_snapshot` factory in the snapshot's owning module, alongside the `detail::snapshot_context` accessor.
- Marked plan review findings addressed in the two module-local reports. Production modules remain untouched.

## Problems and Resolutions

- One early local-link check passed an empty `Join-Path` parent for root-level `REFACTOR.md`, emitting path-binding errors. Reworked the check to derive an absolute parent directory and reran it; the corrected run reported no missing links in new sections.
- One initial `apply_patch` attempt referenced a nonexistent heading spelling and failed without changing any file; subsequent patches used the existing section anchors successfully.
- A repeated plan-coverage assertion initially required the exact phrase `Parser-only nlohmann`, although the plan says `parser-only nlohmann/vcpkg spike`; the case-sensitive phrase check stopped before link/diff checks. Corrected the assertion to match the actual checklist text and reran all checks successfully.
- Three links to absent temporary build logs remain in the historical RPC report. They are unrelated to the new sections and were preserved as historical review evidence.

## Validation

- `git diff --check` (once) and `git diff HEAD --check` (twice, with the latter final run covering staged and unstaged plan/report changes): passed; Git printed only LF-to-CRLF normalization notices.
- PowerShell local-link checker: final corrected invocation passed for `REFACTOR.md`, both module review reports, and this task report. New links all resolve; it reports three absent historical artifact links in the old RPC report section only.
- Inline PowerShell plan coverage check: passed for the RPC seam, telemetry modules, JSON compatibility gate, build/tidy guidance, and writer fallback. Confirmed 55 unchecked implementation items remain.
- Reviewed the final changed sections, confirmed each of four plan findings has explicit guidance/checklist coverage and each report tracks its plan-level remediation.
- Production build/tests/format/tidy not run: the change is documentation only. The plan now requires those implementation-phase checks but makes no claim that they passed here.

## Performance and Process Reflection

- Total wall-clock duration about 20 minutes (09:44:02–10:03:59 UTC), including the user's repeat request and follow-up check. Approximately 11–12 minutes went to planning edits/reconciliation, 5 minutes to source/review reinspection, and 2–3 minutes to validation; estimates from command timestamps. No builds, tests, formatter, tidy, or long waits were run.
- Validation commands: three local-link checker attempts (first emitted path-binding errors due to root path handling, next two passed); `git diff --check` once and `git diff HEAD --check` three times; plan-coverage assertions three times (one case-sensitive phrase mismatch, two passes); changed paths/status inspected once. Individual command runs were below one second.
- One patch anchor retry and one link-check correction cost approximately 30–45 seconds combined. No dependency setup, worktree conflict, parallel agent, or duplicated implementation.
- Future revisions would be faster if root-relative Markdown link validation used an absolute base path from the start and edits were grouped by plan section before patching.

## Final Outcome

- Completed the plan corrections and review-report status updates. The plan now has the class-level module map, acyclic RPC call direction, compatibility-first JSON gate, and accurate validation sequence requested by the review. Runtime refactoring remains unimplemented.
