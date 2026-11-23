# Decompiler Integration Refactor Plan Execution Report

## Task Statement

Investigate the Ghidra decompiler port and write a detailed, standalone English implementation plan at `services/decompiler/REFACTOR.md`. The native core is a close C++23 module port, but some results differ from the Ghidra oracle. Assess whether the complex input preparation in `decompiler_service.cppm`, the complexity of `src/decompiler_impl.cppm`, and fixes added for individual cases have introduced integration defects or hidden defects in the core. Inspect the local implementation, its runtime consumers and tests, Ghidra's Java-to-native integration, and the history of changes, including internal files such as `interface_runtime.cppm` and `interface_actions.cppm`. Use GPT Luna subagents for bounded evidence gathering; resolve the architecture in the primary session.

Specify how to simplify and unify the integration without losing supported functionality, how to distinguish inputs from core behavior, and how to protect edge cases with tests in `decompiler_datatests.cppm` and `decompiler_integration_tests.cppm`. Require the implementing agents to run the current decompiler tests and backend `tests/integration/end_to_end_tests.cppm`. Do not require byte-for-byte output where intent and behavior are equivalent, or preserve a golden result that evidence proves incorrect. The current task is a plan, not implementation.

## Execution Timeline

- 13:42:19 UTC: Task started. The worktree was clean. Located the module rules and configured upstream source directory, and resolved the requested subagent model.
- 13:42 UTC: Delegated the upstream Java/native bridge, Git history, and runtime/test inventory as independent GPT Luna research tasks. The first two sent early evidence; the runtime inventory moved back to the primary session after rate and credit limits.
- 13:43-13:46 UTC: Traced the four native call sites, per-pass output and scope assembly, project/native adapter contracts, architecture and instruction fallback, metadata installation, source/dependency publication, and representative action changes. Confirmed that two recovery paths replace text without replacing its graph or provenance. Located a separate durable-only range repair and verified the existing focused test registrations.
- 13:46-13:51 UTC: Wrote the main plan, incorporated upstream callback and historical evidence, specified a pinned fact/provider contract, and mapped phased changes to existing and proposed tests.
- 13:51-13:55 UTC: Cross-checked wrapper/CMake modes, exporter options, cited tests and major source links. Added direct upstream versus port evidence for the high-pointer mask and confirmed separate history for text-only recovery and printer-coupled return analysis. Verified the final documentation-only diff and completed this report.

## Implementation Details

- Deliverable: [Refactor the Ghidra Decompiler Integration](../services/decompiler/REFACTOR.md), written in English and scoped to planning. Local source baseline `fc7409a80`; Ghidra source HEAD `2b2c3797a2ce265edfe93b01cd313edd28983d75`. The latter checkout has tracked local changes outside the decompiler, processor, and modeling paths inspected for this plan.
- [Service recovery](../services/decompiler/decompiler_service.cppm#L9038), [durable admission](../runtime/project/project_session.cppm#L6421), [native ABI action](../services/decompiler/src/interface_actions.cppm#L29230), and [artifact dependency extraction](../runtime/decompilation_index/decompilation_snapshot.cppm#L1303) explain where semantics and presentation can diverge. The plan prioritizes atomic selection, one owner per input decision, and evidence-based triage before changes to core algorithms.
- [Ghidra bridge investigation](2026-11-23_13-42-52_ghidra-decompiler-upstream-oracle.md), [Git history audit](2026-11-23_13-42-52_bulk-git-decompiler-history-audit.md), and [partial runtime inventory](2026-11-23_13-42-52_decompiler-runtime-test-map.md) record delegated evidence. The main plan independently identifies runtime source/dependency consumers and validates current test names and commands.
- Seven implementation batches have explicit gates. The 14 fixture specifications cover machine bytes, scripted Low P-Code, metadata and scope, recovery artifact coherence, cache/currentness, and backend publication. Oracle comparison starts with input/provider facts, then normalized graph and ABI/effects, before passing judgment on source formatting or golden changes.

## Problems and Resolutions

- Windows PowerShell 5.1 does not support `Get-Date -AsUTC`; `[DateTime]::UtcNow.ToString('yyyy-MM-dd_HH-mm-ss')` confirmed the clock. The filename uses the supplied UTC task-start timestamp.
- `rg` is not on the shell PATH. The dedicated grep tool and `git grep -c '^'` provided the required source inventory.
- The runtime/test inventory subagent hit a GPT Luna token rate limit and a credits gate on a listed Luna fallback. The primary session inspected the runtime callers and test registrations directly; the worker later finalized its partial report. The two other investigations completed and supplied evidence.
- One content search sent an invalid unused `limit` of zero and was rejected immediately; actual wrapper and CMake checks used valid searches. The first new-file whitespace check flagged two Markdown hard-break spaces; removed them and repeated the document-only check. The remaining Git CRLF warning was a checkout setting, not a content issue; the final command used a one-command override without changing config.

## Validation

- `git status --short`: clean at task start.
- CTest enumeration ran twice: `ctest --test-dir build -N -R '^(decompiler_cli_help|decompiler_tests|native_.*_tests|.*end_to_end_tests)$'` for initial discovery, then `ctest --test-dir build -N -R '^(decompiler_cli_help|decompiler_tests|native_paramstore_tests|native_circlerange_tests|native_funcproto_tests|decompiler_architecture_tests|metadata_provider_tests|architecture_end_to_end_tests)$'` for the exact eight entries. Both were discovery only (on the order of seconds), not test execution.
- Checked [`build.bat`](../build.bat), [decompiler test CMake](../services/decompiler/tests/CMakeLists.txt), and [backend end-to-end CMake](../tests/integration/CMakeLists.txt) and matched the suggested filters to actual test declarations. Checked the documented/found oracle exporter flags and correct local artifact links by source and path inspection. No oracle executable was invoked.
- `git diff --check` and `git diff --name-only HEAD`: no tracked changes. `git -c core.autocrlf=false diff --no-index --check -- /dev/null services/decompiler/REFACTOR.md`: no whitespace diagnostics. `git status --short --untracked-files=all`: only the requested plan and four task execution reports.

## Performance and Process Reflection

- Primary elapsed wall clock: approximately 12 minutes 36 seconds (13:42:19 to the final clock sample at 13:54:55 UTC), plus final report/check overhead. Estimates from phase transitions: about 4 minutes of initial source investigation, about 5 minutes of drafting, and about 4 minutes of final verification and edits; some inspections overlapped drafting. Exact active tool time was not available. The two scoped CTest listings and the Git diff checks were short metadata commands. Build, test execution, oracle execution, runtime wait, and build/test retries: zero.
- The first workspace checks and two failed worker dispatches cost seconds of direct interaction; the interrupted worker was not on the critical path because its required runtime inventory was handled in the primary session. No new worktree, rebase, file conflict, dependency setup, or generated build artifacts. The initial failed Windows UTC and shell `rg` commands were immediate/short (estimated under a few seconds); no repeated expensive command.
- Keeping Java/cache contracts and Git history in parallel GPT Luna research let the main session trace the concrete provider and publication paths independently. Starting the main audit with the result-selection sites was effective; for a similar task, also check the exporter result type and validate exact test/filter names before drafting the examples. A long build or unfiltered test run was intentionally omitted because this change only documents future work.

## Final Outcome

- The requested English implementation plan is complete. It includes confirmed findings and separately labeled hypotheses, the Ghidra oracle/replay methodology, an ordered refactor with ownership/acceptance rules, edge-case test designs, and mandatory unfiltered decompiler plus backend end-to-end runs for implementation. Source, test code, and goldens were not changed. Real-binary parity, generated-source verification, and scalability remain implementation gates, not results of this planning task.
