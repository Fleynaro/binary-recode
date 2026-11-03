# Execution Report: Source Materialization Service Extraction Study

## Task Statement

Assess whether the existing source-materialization logic in runtime should move into a separate service under services, and write a detailed English Markdown report under todo. Study the current implementation end to end, including the current inventory and artifact model; how artifacts are updated and regenerated; how decompiled function code is processed; how include-based dependencies are built and used; and how materialized-source mappings identify where each entity appears so VS Code navigation can map cursor locations back to functions, fields, and other entities.

The report must propose a service contract in core/contracts and core/domain that can receive the required inputs, including globals, data types, and decompiled function bodies; generate compilable C++ with namespaces and includes; and update outputs incrementally. The design must account for very large projects (about 200,000 functions and 40,000 types) and prioritize speed: a changed entity must invalidate or regenerate only its actual dependents. The report must assess moving source mappings into the service as part of the boundary. The architectural motivation is to keep runtime a simple service orchestrator while this substantially grown feature becomes its own service. Preserve behavior and build/navigation validity of recovered source as core acceptance criteria.

## Execution Timeline

- 2026-11-02 19:17:57 UTC вЂ” Started the investigation and recorded the pre-existing worktree state. The checkout already contained extensive unrelated modifications; those files were preserved.
- 19:18вЂ“19:25 UTC (approx.) вЂ” Traced the source RPC implementation, generated-source domain/projection, decompilation snapshots, dependency index, project/task wiring, source README, CMake service composition, and VS Code mapping consumers.
- 19:25вЂ“19:28 UTC (approx.) вЂ” Synthesized the inventory, regeneration flows, two dependency graph models, source-map lifecycle, extraction boundary, incremental contract, scale budgets, and migration stages.
- 19:28вЂ“19:29 UTC (approx.) вЂ” Wrote the architecture report. An initial write attempt failed during command parsing because Markdown backticks were embedded in a JavaScript template; a subsequent oversized tool response did not create the target file. Confirmed the missing file, then wrote it successfully.
- 19:29:43 UTC вЂ” Corrected two frontend repository links after the first link check found that they resolved inside the backend checkout.
- 19:29:44 UTC вЂ” Rechecked report sections, all 24 local Markdown links, report file presence, and scoped git status.

## Implementation Details

- No product code changes were made. The deliverables are this execution report and [the architecture report](../todo/source-materialization-service-extraction.md).
- The architecture report inventories the current source modules and bounded catalog behavior; traces decompilation inputs through function artifact construction and file publication; describes semantic dependency invalidation separately from render-time include planning; documents source-map generation and VS Code cursor resolution; and proposes core domain/contracts for an in-process source-materialization service.
- The report recommends retaining runtime ownership of RPC, project lifecycle, native decompilation, and task scheduling while moving rendering, source maps, manifests/publication, and materialization invalidation behind service interfaces.
- The report includes proposed bounded API operations, revision/generation fencing, build-profile metadata, storage/index guidance, large-project cost estimates, staged migration, risks, and acceptance criteria.
- Key inspected references include [the source package README](../runtime/rpc/service/source/README.md), [generated-source domain](../core/domain/generated_source.cppm), [decompilation domain](../core/domain/decompilation.cppm), [dependency index](../runtime/decompilation_index/dependency_index.cppm), [service composition](../services/CMakeLists.txt), and the frontend source-map adapters in the sibling VS Code checkout.

## Problems and Resolutions

- The worktree was already dirty across unrelated backend/frontend files. The investigation was read-only apart from the two report files, and the final scoped status contains only those report files as untracked.
- The first attempt to create the large report failed at JavaScript parsing because literal Markdown backticks terminated the command template. It made no file changes. The report was rewritten without those delimiters and created successfully.
- The first local-link validation found two VS Code links used the wrong relative path from todo. Both were corrected to point to the sibling re-vscode checkout; the subsequent check passed all 24 local Markdown links.
- No code/build/test failure occurred. No product build or tests were run because the task produced documentation only.

## Validation

- Inspected the report headings and confirmed the architecture report contains all 13 intended sections, including inventory, artifacts, regeneration, dependency models, mappings, service contracts, incrementality, migration, risks, acceptance criteria, and recommendation.
- Ran a PowerShell Markdown-link check resolving all local links relative to the report file. The first run found two incorrect frontend links; after correction, all 24 links resolved.
- Confirmed the execution report has all seven required sections.
- Confirmed the scoped git status reports only this execution report and the architecture report as untracked. Existing unrelated modifications were not changed.
- No compiler, test, benchmark, or runtime-RPC validation was run. Large-scale latency, memory, disk, and query-plan figures in the architecture report are explicitly described as targets or estimates, not measured outcomes.

## Performance and Process Reflection

- Total wall-clock duration: approximately 12 minutes 19 seconds, from 19:17:57 to 19:30:16 UTC.
- Estimated time: investigation about 8 minutes; report synthesis/editing about 2 minutes 30 seconds; validation and final adjustments about 45 seconds. These are estimates from milestone times, not per-command timers.
- Builds and tests: zero runs; deliberately skipped because this was an investigation/documentation task with no code changes.
- Validation: the focused local-link/section/status checks were run once successfully after fixes. The link check was run twice total; the first run exposed two frontend path mistakes. No full-project checks were applicable.
- Tooling/retry overhead: approximately 30вЂ“60 seconds for the failed document-write attempts and correction; no long-running command waits or environment setup.
- Parallel agents/worktrees/conflicts: none.
- A similar report could be finished faster by drafting the report into a checked-in file in smaller sections or using a file-writing channel that does not require embedding Markdown delimiters in JavaScript source. A final relative-link check caught a cross-repository path mistake efficiently.

## Final Outcome

- Completed the detailed English architecture report at [todo/source-materialization-service-extraction.md](../todo/source-materialization-service-extraction.md).
- The report recommends an in-process service extraction, defines a proposed core domain/contract boundary, covers inventory and regeneration, distinguishes semantic and include graphs, includes source mapping in the service, and sets incremental/scalability acceptance criteria.
- No code behavior changed. Remaining follow-up is implementation and empirical validation at representative scale; cold-open latency, peak RAM, disk growth, SQL plans, RPC latency, and generated-target compilation were not measured in this investigation.

