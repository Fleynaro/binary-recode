# Program Semantic Model P10/P11 Continuation

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service described by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including Global DFG extensions, Core contracts, observability, automatic whole-program analysis, durable compact indexing, and all required unit, integration, and stress tests from `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Keep the full objective active. Revalidate the current worktree and plan, then select and implement a substantive remaining requirement with focused regression coverage and update documentation. The user also asked why SQLite and rename had been mentioned; current-state findings must remain evidence-based.

## Execution Timeline

- 2026-10-27 02:57:41 UTC: Created this report before re-auditing the post-`bb369424` worktree and P10/P11 gates.
- Reconfirmed that the active implementation gap was P8/G06 mutual recursive memory solving; the current diff contains no SQLite changes and no renamed paths. SQLite is existing repository projection infrastructure referenced by `AGENTS.md` resource rules.
- Added a three-function regression where A and B recurse mutually, each has a guarded base return, B stores `0xB2`, A overwrites it with `0xA1`, and the caller seeds the exact memory range with `0x77`.
- Implemented a bounded two-member exact-overwrite summary, wired it before the existing single-member solver, and corrected GraphHandle/telemetry API usage after the first compile attempt failed.
- Regenerated the categorized Markdown report and documented the narrow coverage in the Global DFG test README and P8/G06 progress notes. P8 remains open.

## Implementation Details

`solve_grounded_mutual_recursive_memory_overwrite_locked` in `services/global_dfg/src/global_dfg_service.cppm` recognizes a deliberately narrow two-member direct-call SCC over one exact absolute memory range. Both local CFGs must be complete and acyclic; each member must have one exact call to the other member, a separately reachable guarded base return, and a constant exact STORE immediately followed by RETURN on the recursive continuation. The proof starts from grounded entry-memory states, composes each member's overwrite, returns the root member's own final value, and retains an Unknown recursion frontier with both call sites in provenance. The resolver still falls back to the existing one-member solver or conservative generic resolution when the proof shape does not match.

`GlobalDfgLowPcodeReports.MutualRecursiveMemoryWritesComposeAtTheRootContinuation` asserts that the result contains caller seed `0x77` and root overwrite `0xA1`, excludes intermediate `0xB2`, preserves the mutual-cycle witness, and emits the two-member solver span. The generated report is [MutualRecursiveMemoryWritesComposeAtTheRootContinuation.md](../services/global_dfg/tests/reports/memory/MutualRecursiveMemoryWritesComposeAtTheRootContinuation.md). The scope and remaining recursive-memory limitations are recorded in [the Global DFG test README](../services/global_dfg/tests/README.md) and [the semantic-model plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

The user asked where SQLite and a rename came from. The current `git diff --name-status` contains modifications to existing source/test/docs and new report/task files only; no rename or SQLite implementation change is present. SQLite was referenced only because repository-wide `AGENTS.md` describes the already-existing SQLite projection architecture.

## Problems and Resolutions

- The first post-edit compile failed because the new helper treated `GraphHandle` (`shared_ptr<const GlobalDfgLocalGraph>`) as an optional result and used one malformed telemetry call. Replaced those accesses with the repository's `shared_ptr` conventions and reran the focused build successfully.
- The regression initially reproduced the existing gap: generic resolution reported `no_dominating_exact_store` and did not provide the mutual-cycle memory summary. The bounded SCC proof now produces the caller-entry and root-overwrite alternatives while excluding the partner overwrite.
- The proof intentionally rejects multi-member SCCs larger than two, symbolic/variable ranges, partial stores, local loops, uncertain targets, and nonconstant writes; these remain open G06/P8 work.

## Validation

- Before the implementation was wired in, `services\global_dfg\build.bat --test --gtest_filter=GlobalDfgLowPcodeReports.MutualRecursiveMemoryWritesComposeAtTheRootContinuation` built and ran the new regression, which failed as expected on the missing mutual memory summary (`no_dominating_exact_store`). This established the gap.
- The same focused `build.bat` command was first rerun after implementation and failed compilation (about 8 seconds); after the GraphHandle/API fixes it passed (about 87 seconds including the tool's two bounded waits), compiling the service and test executable and running the new case.
- `services\global_dfg\build.bat --test --gtest_filter=GlobalDfgLowPcodeReports.*RecursiveMemory*` passed incrementally in about 2.2 seconds.
- Direct GoogleTest run `build\services\global_dfg\tests\global_dfg_tests.exe --gtest_filter=GlobalDfgLowPcodeReports.*RecursiveMemory*` ran all three relevant tests: the one-member writer, the new mutual writer, and disjoint-range preservation; all 3 passed in 18 ms.
- The test regenerated the categorized report at `services/global_dfg/tests/reports/memory/MutualRecursiveMemoryWritesComposeAtTheRootContinuation.md`; report content shows A↔B plus caller, their local CFG/DFGs, and the asserted memory alternatives in the query-observation section.
- `git diff --check` passed. Git emitted only its configured LF-to-CRLF advisory for the edited design-plan Markdown file; there were no whitespace errors.
- Full Global DFG, Class Recovery, and whole-plan suites were not run in this increment.

## Performance and Process Reflection

Elapsed wall-clock time from report creation to this update is about 11 minutes. Investigation/review took about 5 minutes; code, regression, and documentation edits took about 3 minutes; builds and tests took about 1 minute 40 seconds, with roughly 30 seconds spent in tool wait overhead beyond the actual build progress. The focused build/test command was run three times including the pre-fix reproducer; the additional wildcard-filtered build was run once, and the direct three-case GoogleTest command once. The full suites were intentionally skipped because the change is isolated to the recursive-memory query and the relevant three cases exercise both new and adjacent existing summaries. No parallel agents, worktree conflicts, rebases, or duplicated edits occurred. For a similar change, first checking the exact `GraphHandle` and telemetry signatures before drafting the helper would have avoided the compile-failure/rebuild cycle.

## Final Outcome

This increment adds and verifies a narrow two-member recursive-memory overwrite summary, a regression, a generated categorized report, and matching plan/test documentation. The user's SQLite/rename question is answered by the current diff evidence: neither was introduced here. General recursive MemorySSA, broader SCC solving, deterministic widening/certification invalidation, and the rest of the Program Semantic Model acceptance plan remain incomplete; the overall goal remains active.
