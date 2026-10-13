# Decompiler Parameter ID Call-Path Investigation

## Task Statement

Determine whether analyzers call the project decompiler, focusing on `services/analyzers/decompiler_parameter_id`. Trace its trigger and implementation, identify the decompiler API or service it invokes, describe the information it consumes and mutations it produces, and distinguish legacy-analysis calls from native runtime scheduling. Update the analyzer architecture report if needed.

## Execution Timeline

- 2026-10-13 19:19:38 UTC — Started a focused source trace of the Decompiler Parameter ID analyzer and its decompiler dependencies.
- 2026-10-13 19:19–19:21 UTC — Confirmed its descriptor, full-profile option, providers, direct frontend call, structured result handling, context mutation, and adapter persistence boundary. Searched all production analyzer modules for direct `Decompiler` construction and found three siblings: Parameter ID, Switch Analysis, and Call Convention ID.
- 2026-10-13 19:22 UTC — Added the direct-call distinction and Parameter ID result lifecycle to the architecture report, then validated relative links and source call-site inventory.

## Implementation Details

- Updated [`../services/analyzers/ANALYZER_ARCHITECTURE.md`](../services/analyzers/ANALYZER_ARCHITECTURE.md) to state that three legacy analyzers invoke the native frontend directly and to trace Parameter ID from providers through structured result commit.
- The Parameter ID callback directly constructs `recode::decompiler::Decompiler` from the `ReCode::DecompilerFrontend` target and synchronously calls `frontend.decompile`; it does not invoke runtime `DecompilerService`.
- It consumes native `parameter_id_inputs` plus `recovered_prototype`, writes the recovered signature and completion state to the temporary `AnalysisContext`, and emits a function-change event when that state changes. The adapter does not convert generic analysis-origin Parameter ID signatures into durable project signature rows; its explicit signature import path is for PDB facts.
- No source code or runtime behavior changed.

## Problems and Resolutions

- An early search assumed `runtime/decompiler` existed; a later dependency search assumed `services/decompiler/decompiler.cppm`. Both paths were wrong and the commands failed in under one second. File inventory located the actual frontend interface at `services/decompiler/src/decompiler.cppm` and the runtime wrapper at `services/decompiler/decompiler_service.cppm`.
- One broad `rg` result exceeded the output budget and was truncated. Follow-up searches were scoped to implementation call sites, result fields, adapter signature conversion, and the decompiler query API; no findings depend on truncated output.

## Validation

- Source search: direct frontend construction found in three production analyzer modules; Parameter ID's `frontend.decompile` and result mutation path were checked against the source implementation and context API.
- Relative Markdown links: 97 checked across both reports, 0 missing targets.
- Main report content check: 801 lines and no Cyrillic characters.
- Direct call-site inventory: three production implementation modules contain `recode::decompiler::Decompiler` construction and `frontend.decompile` calls; tests also exercise the frontend independently.
- No build or tests were run because the task changed documentation only.

## Performance and Process Reflection

- Start: 2026-10-13 19:19:38 UTC. Completion: approximately 2026-10-13 19:22:08 UTC. Total wall-clock duration: about 2 minutes 30 seconds.
- Estimated allocation: investigation 1 minute 30 seconds; report editing 40 seconds; validation 15 seconds; path/search retries 5 seconds. No material waiting time.
- No agents or additional worktrees are being used.

## Final Outcome

- Source investigation and report update are complete. `Decompiler Parameter ID` directly calls the native decompiler frontend, but it runs inside the legacy analyzer pipeline and its generic analysis-origin signature output is not durably promoted by the current adapter.
