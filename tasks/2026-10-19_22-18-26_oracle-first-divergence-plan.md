# Oracle First-Divergence Verification Plan

## Task Statement

Reassess the exact Java-to-C++ analyzer port strategy and create a detailed English Markdown plan that other, less expensive agents can follow to remove behavioral discrepancies quickly and systematically. The required outcome is equivalent analyzer execution, not compilation alone or matching final counts. Align meaningful native and instrumented Ghidra OpenTelemetry records so the first difference in registration, scheduling, input parameters, state, decisions, and entity mutations can be identified. Use the supplied oracle testing guide and the existing analyzer CLI/oracle worktree as references. Retain complete final function bodies, strings, references and other entity summaries; choose an efficient workflow rather than copying every suggested approach. Explain why the current allegedly exact translation still differs and do not promise an unsupported 100-percent correctness guarantee. This request is planning/documentation work, not authorization to start another implementation or analysis run.

## Execution Timeline

- 2026-10-19 22:18:26 UTC: User redirected work to strategic reassessment and a detailed handoff plan.
- 22:19 UTC: Read the supplied oracle testing guide and current port plan/status. Confirmed the original GTA process remains running; preserved it and did not restart it. No wakeup was pending. The target worktree has existing documentation changes, which are retained.
- 22:23–22:34 UTC: Drafted the English oracle-first handoff workflow, checked it against the current runner/source contracts, and linked it from the existing plan and module README. The workflow separates current tools from proposed instrumentation/stream comparison, adds strict initial-state and scheduling gates, and defines one-owner first-divergence cases rather than broad parallel heuristic fixes.
- 22:27 UTC: Read-only runner audit confirmed hidden registration risks, broad legacy default.json hazards, actual supported CLI flags and the lack of typed native effective-option export. Incorporated these concrete hazards in the document without altering code or launching runs.
- Final independent telemetry-plan check confirmed the current capability table correctly marks missing native JSONL/first-divergence tools; strengthened the Java row to identify its partial event stream, lack of queue/event coverage/integrity footer and offset-only addresses. Added local-JSONL privacy rules and direct existing native/Java hook references. The plan does not claim current Java and native OTel schemas match.

## Implementation Details

- Prepare a dedicated oracle-verification handoff plan under [the analyzer module](../services/analyzers_new/README.md), and connect it to [the existing plan](../services/analyzers_new/PLAN.md).
- Added [ORACLE_VERIFICATION_PLAN.md](../services/analyzers_new/ORACLE_VERIFICATION_PLAN.md) with provenance/initial-state gates, source-aligned OTel/local trace schemas, incremental instrumentation slices, deterministic first-difference repair loop, exact state/final acceptance, existing command skeletons, agent task template and coordinator checklist. The plan does not present proposed flags/trace formats as already implemented.
- Ground the workflow in actual [native scheduler](../services/analyzers_new/shared/analysis/AutoAnalysisManager.cppm), [native telemetry adapter](../services/analyzers_new/shared/src/AnalyzerTelemetry.cppm), [complete exporter](../services/analyzers_new/tests/cli/analyzer_cli.cpp), [oracle exporter](../services/analyzers_new/tests/cli/oracle_entities.py), strict comparator and instrumented Java sources. Distinguish implemented capabilities from proposed tooling.

## Problems and Resolutions

- Current source helpers/runtime are explicitly partial, with different import state, resource versions and telemetry schemas. Compilation proves type/link correctness, not semantic equivalence. The plan must replace result-driven patching with initial-state gates and first-divergence causality.
- A test workflow cannot honestly guarantee universal equivalence for every binary. Define reproducible, fail-closed acceptance for a frozen input/configuration set, retaining unresolved semantic scope and proof obligations.
- The telemetry research child aborted after malformed board_post arguments; resumed once with board communication disabled. This affected research delivery only, not source/runtime state. No implementation work or native/oracle rerun was started for this planning request.
- Client plan-viewer opening was attempted after the file was finalized, but it rejected the target-worktree path because the current editor project is the main checkout. The plan remains in the user-requested worktree and is linked directly; no duplicate copy or UI state modification was made.

## Validation

- Source/runner review: native analyzer registration/dispatch, telemetry adapter, complete exporter/comparator, Java exporter and actual instrumented helper. Cross-checked supplied guide against current CLI; explicitly recorded that old `--oracle` arguments are not supported by the new runner.
- Inspected all relative plan references to currently known module/source/report files and used supported command shapes. New artifact filenames and missing stream/replay capabilities are labeled proposed rather than runnable commands.
- `git diff --check` ran twice (22:27 and22:34UTC), both passed with existing LF-to-CRLF warnings only. No format/static-analysis tools, build or analyzer/oracle run was used; documentation changes do not require recompilation.
- Final plan review added a minimal instrumentation delivery sequence, exact serialization/locale rules, same-runtime repeatability controls, a two-failed-attempt reassessment rule and an agent-facing coordinator checklist. `git diff --check` also passed after the final edits at22:38UTC. ASCII-only validation found no non-ASCII characters in the new English workflow after replacing typographic quote marks.
- Reviewed acceptance for exact field/category/multiplicity preservation, typed options and hidden classes, no count-only proof, no oracle injection, no compensating heuristics, source exception/transaction semantics, instrumented/uninstrumented control and telemetry loss detection.
- Incorporated the late completed telemetry audit: current native hard-coded stage enablement, absent explicit decision callsites, and dequeued-task versus Java added/removed-callback boundary mismatch are now explicit in the handoff. Java synchronous writer/listener effects require neutrality controls. This follow-up changes documentation only; it does not authorize or claim instrumentation implementation.

## Performance and Process Reflection

Start: 22:18:26 UTC. Use bounded source reads and existing runtime evidence; avoid re-running the expensive GTA process or rebuilding Ghidra to answer a planning question. Record planning duration and any tool failures here.
- At22:34:02UTC elapsed15m36s. Approximate effort from tool/message timestamps: 7minutes source/guide investigation,7minutes drafting/editing and1.5minutes document/command validation and coordination; no build/test waiting or new runtime startup. Two independent read-only audits were used, with one child-tool retry rather than repeating its source search. No worktree, merge, rebase or source ownership conflicts occurred. Future workers can start faster from the exact gate/case and command-capability table rather than rediscovering the whole framework.
- At22:38:27UTC elapsed20m01s. Additional approximately4m25s was final source-capability verification and refining the handoff, not compilation or process waiting. Full diff whitespace checks were repeated only after document milestones (no code formatting); all passed. The plan confines future parallelism to independent research or disjoint owner files and requires one causal case before implementation.
- Final review extended the planning interval to roughly25minutes (estimate from message/tool timestamps) for the independent telemetry audit and concrete source-contract annotations. No build, analysis rerun or source edit was introduced. The failed client viewer open is documented above and did not produce a duplicate plan outside the target worktree.
- Final measured checkpoint22:44:03UTC: total25m37s from task start. Final whole-worktree `git diff --check` passed with existing line-ending warnings only, and the new plan contains ASCII English content. Documentation and research were the only work in this task; building/waiting/new runtime execution were0minutes.

## Final Outcome

Completed the requested English handoff plan and connected it to the analyzer module navigation. It explicitly rejects compilation/counts as equivalence proof, identifies the partial-port/current-registration/resource risks, and defines source-aligned process observation, complete import/final gates, one-case first-divergence repair and final fail-closed acceptance. This task made documentation changes only. The broader analyzer/GTA parity goal is not complete, and no new runtime or code fix was performed in this planning task.
