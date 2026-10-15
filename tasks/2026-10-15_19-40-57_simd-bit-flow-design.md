# SIMD and Packed Bit Flow Design

## Task Statement

Investigate the current Global DFG implementation and propose integration tests and an algorithm design for structure copies and packed bit flows. Cover copying memory in 8-byte and 16-byte chunks followed by narrower 4-byte reads, including SUBPIECE-style extraction; also cover adjacent, unaligned bit fields such as 3-bit and 7-bit values, extraction, arithmetic, and writing the results back. Evaluate fine-grained nodes and edges versus retaining SUBPIECE and related operations, and recommend a model that lets downstream analyses follow values without requiring source-level bit-field knowledge. Deliver a detailed English Markdown report and implementation plan. Do not implement code or tests in this task.

## Execution Timeline

- 2026-10-15 19:40:57 UTC: Started the design task in the existing Global DFG implementation worktree, branch re/global-isolated-dfg at 8f9d4644. The only pre-existing untracked path is the previous test execution report.
- Created this execution report before source investigation.
- Reviewed the portable graph/query contracts, overlapping storage resolution, byte-fragment memory resolver, traversal state, existing SIMD tests, and report generator.
- Checked original Ghidra P-code behavior and x86 MOVAPS/MOVDQU SLEIGH definitions through GHIDRA_SOURCE_DIR; also checked the official P-code reference.
- Drafted the design report with a sparse range-transfer recommendation and source-supported current precision gaps.
- Completed 16 proposed integration scenarios, byte-order/representation variants, independent oracles, report/traversal requirements, telemetry, and five implementation stages.
- Added the plan to the tests README and reviewed the final document, expected file changes, local links, code fences, and scenario count.
- 2026-10-15 20:09:39 UTC: Completed the documentation task.

## Implementation Details

- The design retains canonical Low P-code operations and proposes sparse bit-range mappings, typed derived views, program-point-specific memory fragments, and range-aware traversal.
- The main report is [SIMD and packed-bit flow plan](../services/global_dfg/review/2026-10-15_19-40-57_simd-bit-range-flow-plan.md).
- The [tests README](../services/global_dfg/tests/README.md) now links to the proposal and explicitly distinguishes it from implemented coverage.

## Problems and Resolutions

- Several broad source reads exceeded the tool output budget; subsequent reads selected smaller symbol-specific ranges.
- One exploratory rg search used a wildcard in a Windows path and failed with an invalid filename diagnostic (about 1.5 seconds). Replaced it with rg --files and directory-scoped searches using globs.
- No product-code or test failure was reproduced; current limitations are supported by source inspection and clearly marked as design/precision gaps.

## Validation

- Reviewed source evidence at commit 8f9d4644 and original Ghidra sources at 752c760dd0bf94b1e87379500b9111c02f6b6fc5.
- Manually checked little/big-endian fragment coordinates, the 0xfc00/0xfc07 packing masks, unsigned seven-bit wraparound, signed seven-bit extraction, and the A=7/B=5 whole-word carry example.
- Ran one read-only PowerShell document check (0.50 seconds):
  - Extracted Markdown targets with [regex]::Matches(content, '\[[^\]]+\]\(([^)]+)\)'), stripped anchors, skipped URLs, and resolved each local target using Test-Path.
  - Result: 30 relative Markdown links checked; zero missing files.
  - Counted fence openings/closings and scenario headings using anchored regular expressions.
  - Result: five balanced fenced blocks; 16 distinct scenario sections.
- Reviewed git diff for the README and git status for all artifacts: this task adds the plan and execution report and updates only the tests README. The previous untracked test execution report is preserved.
- No build, product tests, benchmarks, formatter, C++ static analysis, or live runtime/RPC validation was run. This task changes documentation only, and the user explicitly excluded implementation.
- Mermaid diagrams were manually inspected for quoted labels and simple supported syntax; no Mermaid renderer/parser was executed.

## Performance and Process Reflection

- Total wall-clock duration: 28 minutes 42 seconds, measured from 19:40:57 UTC to 2026-10-15 20:09:39 UTC.
- Estimated allocation from milestones: source/semantic investigation about 13 minutes; design and document editing about 11 minutes; remaining time in document review, link checks, and final reporting. These phase figures include reasoning time and are estimates.
- Build invocations: zero. Product test invocations: zero. Document-validation script: one invocation, 0.50 seconds.
- One failed exploratory command took about 1.5 seconds; narrowing repeated/truncated source reads cost an estimated two minutes within investigation.
- No explicit waits, package setup, parallel agents, new worktrees, conflicts, rebases, or duplicated implementation work occurred.
- A faster similar review would start with contract and symbol searches, keep reads under the aggregate output budget, and immediately inspect real decoder-emitted SIMD shapes.

## Final Outcome

- Completed the requested Markdown report/plan, including the recommended DFG/range-query model, current source-supported gaps, 16 prioritized integration scenarios, semantic and traversal assertions, visualization guidance, telemetry, and staged acceptance criteria.
- No product implementation or new tests were added.
- Remaining uncertainty is explicit: proposed failures were not reproduced, and exact aliases, arbitrary SIMD userops, and cyclic value-specific memory flow remain future implementation/validation concerns.
