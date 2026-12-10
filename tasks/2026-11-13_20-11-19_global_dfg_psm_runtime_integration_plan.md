# Execution Report: Plan Global DFG and PSM Runtime Integration

## Task Statement

Prepare a detailed, carefully reasoned English Markdown plan for integrating the Global DFG and Program Semantic Model (PSM/class recovery) services into the ReCode runtime and exposing corresponding RPC APIs. Re-read `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, review the present DFG/PSM implementation and relevant runtime, task queue, storage, RPC, and High-P-Code graph architecture, and propose a practical integration design. Address durable storage and bounded in-memory residency, whole-program task scheduling, cross-function traversal and graph visualization, a local interactive PSM inspector, API contracts, observability, correctness, migration/reset implications, performance/resource budgets, testing, rollout, and risks. Critically review the draft plan for architectural or operational flaws, revise it, and briefly explain the key decisions to the user. Do not implement the integration.

## Execution Timeline

- 2026-11-13 20:11 UTC: inspected the workspace and existing backend worktrees; began this report before design investigation. The main checkout lacked the merged Global DFG/PSM implementation, so the deliverable was placed in the current integration backend worktree `worker-20261113-new`; unrelated changes in the main checkout were preserved.
- 2026-11-13 20:12–20:20 UTC: reviewed the PSM design, Global DFG and PSM module documentation/contracts, project session, task queue, SQLite sidecar/object-store rules, RPC API, High P-Code webview, and stress-test configuration. Identified the runtime Low P-code provider, durable repository, page-query, task checkpoint, and object-retention gaps.
- 2026-11-13 20:20–20:26 UTC: drafted the integration plan; challenged its storage, task recovery, generation publication, memory, API, and UI assumptions; revised it to distinguish a renderer reuse from graph-model reuse and to account for cross-database crash recovery.
- 2026-11-13 20:26–20:29 UTC: validated all plan and report links and checked required sections, fenced blocks, trailing whitespace, and repository whitespace diagnostics.

## Implementation Details

Created [`todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md`](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md), a detailed English integration plan covering:

- a pinned source epoch and stable process-independent DFG anchors;
- one durable project-level `build_program_semantics` task that checkpoints through bounded DFG and PSM stages;
- a dedicated `analysis.sqlite` index/catalog paired with immutable, chunked ObjectStore graph and PSM fact pages;
- byte-bounded graph/page leases, cache limits, spill budgets, single-function size limits, and local indexed reads;
- crash recovery and idempotent publication across the queue DB, analysis DB, and immutable object store;
- bounded generation-pinned DFG, transparent value-flow, PSM, provenance, and status RPCs;
- a shared neutral graph renderer with distinct High P-Code and Global DFG adapters, plus a separate local PSM inspector;
- telemetry, correctness invariants, a test/acceptance matrix, phased implementation gates, and a critical review of likely failure modes.

Key design revisions from the critical review: do not persist a whole PSM snapshot as the sole interactive store; do not assume the existing GraphLease API is already a durable on-demand repository; make the current PSM builder emit/query typed pages without full-model hydration; make cross-database publication recoverable rather than claiming a distributed transaction; and add reference-aware ObjectStore retention before repeated production builds.

## Problems and Resolutions

- **Workspace mismatch:** the initially active checkout was `C:\RE\re`, which does not contain the current PSM design/service integration. The current backend integration worktree does. Resolution: write only the new plan and its execution report to `worker-20261113-new`; do not touch the main checkout's unrelated staged or untracked listing work.
- **Low P-code runtime source was not established by the integration docs:** Global DFG accepts decoded Low P-code snapshots, but the reviewed Runtime source did not expose an obvious ready-made project-session provider. Resolution: make tracing/extracting that provider the first implementation spike and an explicit release gate; forbid substituting High P-code artifacts.
- **A single persistent snapshot does not satisfy local PSM access:** the existing PSM snapshot path is immutable and compact but still represents a complete model rather than a runtime indexed page reader. Resolution: require a storage-neutral page sink/reader contract and persistent indexed query surface.
- **No atomic transaction spans task queue SQLite, analysis SQLite, and ObjectStore files:** a process can stop between any of their commits. Resolution: publish the active generation through one analysis-catalog transaction, journal every stage, and make queue settlement/recovery idempotent with crash-point tests.
- **ObjectStore currently lacks reference-aware garbage collection:** abandoned staging or superseded generations could consume unbounded disk. Resolution: make bounded background retention/cleanup a prerequisite for repeated builds and preserve current, last-good, building, and leased generations.
- No implementation or test failure occurred; this task produces a plan only.

## Validation

- Reviewed the source design and integration points with targeted `Get-Content` and `rg` commands in `worker-20261113-new`, including `RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, `global_dfg.cppm`, `class_recovery.cppm`, `project_session.cppm`, task queue, object store, runtime RPC docs, and `DfgViewer.tsx`/`highPcode.ts` in the frontend checkout.
- Ran a PowerShell local-link check against the new plan: **13 Markdown links checked, all resolved**.
- Ran a Markdown structure check: **8 fenced-code delimiters (4 balanced blocks)**, no trailing whitespace in the plan or report, all required plan headings present; plan length 323 lines / about 53 KB.
- Ran `git diff --check`; no whitespace diagnostics. (The new files are untracked, so the dedicated content checks above validated them directly.)
- No build or tests were run because this request is documentation/planning only and changes no executable code.

## Performance and Process Reflection

The task took about **18 minutes wall-clock** from the report start at 20:11:19 UTC to final review (measured from the execution clock; rounded). Roughly **9 minutes were investigation** and **9 minutes were drafting, critical review, and validation**; these phase splits are estimates from the command/tool timeline. No build or test wait time was incurred. The work used about eight targeted source-inspection command batches plus two focused plan-validation commands; broad searches were constrained by path and output limits after an initial combined search produced excessive output. No parallel agents, worktree conflicts, rebases, or duplicated implementation work occurred. A similar planning task would be faster if the active integration worktree and its frontend sibling were established before the first repository inspection, and if the relevant runtime Low P-code provider were documented in one architecture index.

## Final Outcome

Delivered the requested detailed English plan in the backend worktree's `todo/class-recovery` directory and critically reviewed its storage, scheduling, runtime, RPC, visualization, recovery, and scaling choices. The plan is not an implementation and makes no claim that DFG/PSM runtime integration, tests, or performance gates already exist. No code tests/build were run. Remaining work is the implementation sequence and acceptance gates documented in the plan.
