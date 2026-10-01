---
name: project-architecture-overview
description: Create or refresh a polished English overview of the ReCode backend architecture, runtime flow, and repository folder structure from its README files, architecture documentation, and current source.
---

# Project Architecture Overview

Use this skill when asked to explain the whole backend, map its folders, describe how analysis flows through the system, or update the existing [project overview](../../../PROJECT_OVERVIEW.md).

## Outcome

Produce a self-contained, readable English Markdown guide. Unless the user specifies another path, create or update `PROJECT_OVERVIEW.md` at the backend repository root. Cover the purpose of the project, architectural layers, end-to-end binary workflow, persistence and runtime behavior, important interfaces, implemented service families, tests/build entry points, and a navigable folder map. Use Mermaid diagrams when they make dependencies or runtime flow clearer.

## Research Workflow

1. Read the repository `AGENTS.md` and create the required task execution report under `tasks/` at the beginning of any non-trivial update.
2. Establish the current repository root and inventory repository-owned `README.md` files recursively. Prefer `git ls-files -co --exclude-standard -- '*README.md'`; use `rg --files` to find untracked documentation when needed. Exclude generated build trees and restored third-party dependency trees from the repository documentation count. Read the README content by subsystem, including nested test and fixture READMEs; group repetitive fixture provenance instead of copying fixture inventories into the overview.
3. Read `docs/ARCHITECTURE.md` end to end. Separate target architecture and design decisions from statements about the current implementation. This document spans migration stages and may contain historical status statements.
4. Verify architecture and status claims against current CMake and source. At minimum inspect `CMakeLists.txt`, the relevant service/runtime CMake files, core values/contracts/events, project lifecycle/loading/analysis, event storage and projections, the public C++ facade, the real process entry point, and representative PE/Sleigh/decompiler/analyzer/debugger adapters.
5. Trace a real end-to-end path: project creation/open, PE load, architecture/resource setup, decode and seed, analysis, optional canonical mutation, event append/projection update, query/decompilation, and client/RPC presentation. Explain any compatibility adapter or staged migration that changes this path.
6. Build the folder map from the current filesystem, not from a proposed architecture tree. Describe the purpose of top-level directories and the important child packages. List analyzer families and name the analyzer directories so readers can locate their implementations, focused tests, fixtures, and `GHIDRA_PORT.md` evidence.
7. Write the guide in English with source-relative Markdown links. Use diagrams with an explicit arrow legend when dependency direction could be ambiguous. Label target design, implementation fact, and inference distinctly. Do not call a partial migration complete or claim that a document describes current behavior when code contradicts it.

## Repository-Specific Facts to Recheck

- The active architectural roots are `core`, `runtime`, `services`, and `bindings`; `features` is not the current service tree.
- `runtime/project` composes the core runtime and services. Inspect `ProjectSession`, `PrimaryBinaryLoader`, `AnalysisCoordinator`, and `LegacyAnalysisAdapter` to describe which work is canonical and which still uses the legacy analyzer context.
- `runtime/event_store` owns durable event history, `runtime/projections` owns current query state, and `runtime/storage` persists the SQLite projection. Verify the commit order and opening/replay behavior in the current source.
- `services/translation_engine` is a migration boundary. Check its README and the Sleigh/decompiler source sets before claiming that their low-level native code has been consolidated.
- `bindings/cpp` is the native facade. Python, JavaScript, and Go bindings are not implemented unless the current tree says otherwise.
- `src/main.cpp` is a demo/smoke and compatibility entry point; `runtime/rpc/main.cpp` owns the `recode-backend` process. Verify the current root CMake targets before describing which executable is production-facing.

These facts are prompts for verification, not a substitute for inspecting the current checkout.

## Writing and Validation

- Prefer an overview with a short summary, layer/dependency diagram, end-to-end flow, component tables, folder map, implementation-status notes, and links to deeper documentation. Avoid pasting README text wholesale.
- Include all major repository-owned folders and their role. Keep generated outputs, vendored/restored dependencies, and process-report folders clearly distinguished from runtime code.
- Cite source files and READMEs with relative links. Check every link added to the overview, and verify any directory inventory against `rg --files` or `Get-ChildItem`.
- Record how many repository-owned README files were inventoried and which source areas were inspected. Never invent review counts or validation results.
- For a documentation-only refresh, validate Markdown structure and local links and run the skill validator when available. Do not run unrelated C++ builds or tests solely for a prose update. Update the task execution report with the commands, results, limitations, and actual elapsed-time estimate.
- Preserve unrelated user changes. If the overview already exists, inspect its current content and status before editing it.
