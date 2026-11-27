# Analyzer Manager Invocation Order

## Task Statement

Explain in detail how the native analyzer context and manager invoke analyzers, including whether execution is a simple sequential pass or a worklist/event-driven process. Trace the implementation and use a concrete example to describe the actual analyzer invocation order and the conditions that cause later analyzers to run again.

## Execution Timeline

- 2026-10-20 09:18 UTC — Began a read-only inspection of the current native analyzer worktree to trace manager scheduling, analyzer callbacks, and worklist draining.
- 2026-10-20 09:19 UTC — Confirmed that the oracle CLI calls the legacy `AutoAnalysisManager`, not the newer project `AnalysisScheduler`; inspected both so the explanation can distinguish them.
- 2026-10-20 09:20 UTC — Read the legacy manager's seed/event/priority-queue loop and checked the actual first analyzer lifecycle events from the latest GTA5 `native-trace.jsonl`.

## Implementation Details

- No implementation changes were made. The CLI constructs `AutoAnalysisManager`, registers the legacy callbacks, loads analyzer enablement into `AnalysisOptions`, and calls `analyze()`.
- `AutoAnalysisManager::analyze()` seeds provider functions and emits initial `memory_added` events for PE memory starts, entry point, exported entries, TLS callbacks, and eligible exception-function starts. It matches each event kind against analyzer descriptor triggers, merges pending events/address batches per analyzer, and enqueues one callback task per analyzer at a time.
- The legacy queue is serial and priority ordered: smallest numeric priority first, then analyzer name and enqueue sequence. After each callback, the manager drains context mutations and dispatches the new events before selecting the next task. New work can therefore preempt already queued higher-numbered work, and the same analyzer can be invoked repeatedly.
- The context is mutable shared state. `AnalysisContext::emit()` batches mutations such as `code_added`, `function_added`, `reference_added`, `data_added`, and `constant_added`; callback return does not discard those events. Duplicate addresses for the same analyzer/event family are coalesced, and a scheduled analyzer can collect more pending inputs before it is popped.
- For the current eight-feature profile, the Function Start option enables multiple registered callbacks (pre-search, main search, and search-in-functions). Relevant priorities are Function Start Pre Search 199, Disassemble Entry Points 200, Call-Fixup Installer 301, Subroutine References 399, Function Start Search 402, Function Start Search In Functions 498, Reference 600, Create Address Tables 899, Aggressive Instruction Finder 901, and ASCII Strings 905.
- The latest GTA5 native trace records this observed opening order: Function Start Pre Search; Disassemble Entry Points; Call-Fixup Installer; Subroutine References; Call-Fixup Installer again; Function Start Search; Call-Fixup Installer again; Subroutine References again; Function Start Search In Functions; Reference; then later Subroutine References, Reference, and Create Address Tables. Recorded first-entry times are approximately 2s, 2s, 100s, 109s, 116s, 116s, 117s, 117s, 117s, 125s, 221s, 221s, and 225s respectively.
- The manager-level queue is distinct from analyzer-internal worklists. For example, disassembly uses an address worklist to follow instruction flow, while the manager's queue contains analyzer callbacks. The newer runtime `AnalysisScheduler` is separate: it topologically orders typed analyzers and awaits each task; the project currently registers only `runtime.entry_materialization`. A manual full project analysis can run that scheduler and then the legacy compatibility profile; the standalone oracle CLI runs the legacy manager directly.

## Problems and Resolutions

- A broad initial source search included a nonexistent `features` directory and returned too much unrelated output; the follow-up searches targeted `services/analyzers` and `runtime/analysis` and found the architecture overview and exact manager code. This was a search-command issue, not a project failure.
- One targeted search also named a nonexistent `analyzer_cli_trace.cppm`; the actual lifecycle trace writer is in `analyzer_cli_runner.cppm` and `analyzer_cli_differential.cppm`. The search was corrected without source changes.
- Analyzer callback lifecycle entries record invocation name and time but do not by themselves identify the precise triggering event addresses. Trigger causes in the illustrative trace are therefore inferred from descriptor subscriptions and nearby mutations, not claimed as direct fields of each enter event.

## Validation

- Read `services/analyzers/shared/src/analyzer_manager.cppm`, `analyzer_context.cppm`, `analyzer_types.cppm`, `services/analyzers/analyzer_builtin.cpp`, CLI runner/configuration sources, `runtime/analysis/analysis_scheduler.cppm`, `runtime/analysis/analyzer_registry.cppm`, and `services/analyzers/ANALYZER_ARCHITECTURE.md`.
- Inspected the saved GTA5 lifecycle events in `build/analyzer_cli_results/current_set_gta5/native/eight_analyzer_aif_known_undefined/diff/native-trace.jsonl`. The initial `rg` filter returned no lines due to an incorrectly escaped expression; a corrected literal alternation found 3,382 lifecycle records and confirmed repeated callbacks and the opening order above.
- No build or tests were run: the request was to explain existing scheduling, and the source plus saved runtime trace provided direct evidence.

## Performance and Process Reflection

- Total wall time through 09:20 UTC was about 2 minutes 24 seconds. Source investigation took about 2 minutes; editing this report took under 10 seconds; there was no build, test, or long-running wait.
- The broad search and one nonexistent-file search each failed quickly (under one second) and were immediately narrowed/corrected. The full analyzer architecture document was more efficient than reconstructing every descriptor independently, and the saved lifecycle trace supplied a real dispatch sequence without rerunning GTA5.
- No worktree conflicts, rebases, or parallel work occurred. A similar investigation can be faster by starting with `ANALYZER_ARCHITECTURE.md`, then checking only the cited manager ranges and the first lifecycle events in the latest native trace.

## Final Outcome

- The current GTA5 oracle CLI uses a serial, event-driven priority worklist over a single mutable `AnalysisContext`; it is not a one-time fixed list of analyzers and it does not run sibling legacy callbacks concurrently.
- A source-backed concrete dispatch sequence and the distinction from the newer runtime scheduler are documented above and ready to explain to the user.
