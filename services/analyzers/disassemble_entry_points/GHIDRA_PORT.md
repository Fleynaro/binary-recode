# Ghidra Port Evidence: Disassemble Entry Points

## Scope and status

This module is a **partial behavioral port** of Ghidra's entry-point disassembly stage. It transfers event-driven seed
collection, executable-memory filtering, recursive flow disassembly, and instruction/reference publication into the
native analyzer context. It does not recreate Ghidra's program database, symbol table, UI task monitor, or the complete
entry-point classification workflow.

Original sources were inspected under `GHIDRA_SOURCE_DIR`:

- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java`
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java`
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java`
- `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java`

## Behavior transferred

- **Complete for the native entry-seed contract:** the analyzer consumes the scheduler's `memory_added` event
  addresses, sorts and deduplicates them, and ignores addresses outside permitted executable memory.
- **Partial for Ghidra's `doDisassembly`:** concrete control-flow targets and fall-through addresses are decoded by
  [`AnalysisContext::disassemble_flow`](../shared/src/analyzer_context.cppm). Concrete call destinations are followed
  in entry-point mode, consistent with `EntryPointAnalyzer.doDisassembly()` calling
  `Disassembler.disassemble(disSet, null, true)` and `Disassembler.processInstructionFlows()` deferring call-flow work
  until the current instruction block has been committed.
- **Complete for artifact ownership:** `define_instruction` publishes decoded instructions, direct references, and
  `code_added` events into the shared context. This analyzer never creates a `Function`; later analyzers own function
  discovery and body construction.
- **Native performance addition:** a completed outgoing-flow expansion is cached on its `InstructionRecord`. Since
  the same instruction can be reached from many provider seeds and call paths, reusing this marker prevents repeated
  walks of the same graph while preserving sorted per-seed traversal order. A cancelled or work-limited traversal
  clears only the marks it created so a later pass can retry the queued successors.
- **Native observability addition:** the benchmark CLI receives bounded seed, worklist, decoded-instruction, and
  reference counts during long flows. The `CancellationToken` is checked within the worklist loop so the CLI's
  15-minute pass limit can stop this analyzer without waiting for one seed to finish.

## Functionality not transferred or intentionally different

- `EntryPointAnalyzer`'s dummy-function discovery and repair (`findDummyFunctions`, `fixDummyFunctionBodies`) are
  **pending**. The native context does not yet have equivalent user-defined symbol/function state transitions.
- Ghidra's code-symbol discovery, do-now/do-later partitioning, suspect-symbol checks, delayed reanalysis scheduling,
  and external-entry-point promotion are **not transferred**. The native analyzer uses the current scheduler's
  provider and image seed events instead of reconstructing those Java symbol-table sets.
- The descriptor declares both `memory_added` and `external_added` triggers for compatibility, but the implementation
  currently takes seeds only from `memory_added`; `external_added` is not independently processed. This is an explicit
  limitation and should be revisited when the native scheduler gains equivalent external-entry batching.
- Ghidra's `TaskMonitor`, cancellation messages, GUI analysis status, and language-specific disassembler context
  propagation are **replaced** by a native cooperative token and optional CLI progress callbacks. The progress counts
  report worklist addresses examined; they are not a percentage or a count of unique decoded instructions.
- Ghidra's call-flow scheduling can apply no-return knowledge and flow overrides while disassembling. The native
  disassembler uses the decoded Sleigh flow target and fall-through metadata available at that point; it does not
  implement the full Java deferred-flow state machine or all processor-specific delay-slot behavior.
- Flow expansion is cached per decoded instruction because the native `AnalysisContext` keeps instruction flow
  metadata immutable after decode. If a future implementation mutates decoded flow metadata, it must invalidate the
  associated expansion marker before reusing that instruction.

## Design decisions, compatibility mappings, and invariants

| Ghidra behavior | Native implementation |
| --- | --- |
| `EntryPointAnalyzer.added()` receives newly added memory and entry metadata | `AutoAnalysisManager` schedules coalesced `memory_added` events; [`DisassembleEntryPointsAnalyzer::analyze`](src/disassemble_entry_points.cppm) consumes their addresses |
| `EntryPointAnalyzer.doDisassembly()` builds an address set and asks the disassembler to follow flow | `std::set<Address>` preserves deterministic ordering; [`AnalysisContext::disassemble_flow`](../shared/src/analyzer_context.cppm) follows decoded flow and records artifacts |
| `Disassembler.processInstructionFlows()` queues calls after committing the current instruction block | Native instruction insertion commits references/events before the flow target is queued |
| `CreateFunctionCmd` excludes call destinations from the caller's body | [`follow_function_body`](../shared/src/analyzer_context.cppm) applies function-body boundaries separately; entry-point disassembly may still decode the callee |
| `TaskMonitor` cancellation and status | [`CancellationToken`](../shared/src/analyzer_cancellation_token.cppm) plus bounded [`DisassemblyFlowProgress`](../shared/src/analyzer_types.cppm) checkpoints |

The expansion marker is valid only after all worklist successors for that instruction were queued. A seed stopped by
cancellation, the instruction cap, or pending work rolls back marks created by that seed; previously completed marks
remain valid. The decoder's instruction bytes and flow metadata are unchanged by the marker, and repeated traversal
does not emit new instructions or references.

## Known limitations and risks

- The entry analyzer's seed sequence is deterministic but does not reproduce Ghidra's do-now/do-later classification.
  That difference can affect which metadata seeds are accepted or deferred on ambiguous binaries.
- The shared flow cache assumes one immutable decoded flow graph per `AnalysisContext`. Any future flow-override path
  that changes instruction destinations must explicitly invalidate cached expansion state.
- Cancellation is cooperative. This analyzer checks inside large flow walks, but a different analyzer that does not
  check its token can delay the CLI's stop request; such a stage needs its own bounded cancellation points.
- The newly added progress counters distinguish flow worklist addresses from decoded instruction records. Consumers
  must not interpret the former as unique instructions or a completion percentage.
- No separate per-edge flow provenance is stored. The cache answers only whether the static outgoing edges of one
  decoded instruction were expanded, not which analyzer or root first reached it.

## Sources, implementation, tests, and build navigation

- Native implementation: [`src/disassemble_entry_points.cppm`](src/disassemble_entry_points.cppm) and
  [`../shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm).
- Native flow/progress values: [`../shared/src/analyzer_types.cppm`](../shared/src/analyzer_types.cppm) and
  [`../shared/src/analyzer_cancellation_token.cppm`](../shared/src/analyzer_cancellation_token.cppm).
- Focused tests: [`tests/disassemble_entry_points_tests.cppm`](tests/disassemble_entry_points_tests.cppm), registered
  through [`tests/CMakeLists.txt`](tests/CMakeLists.txt), with fixtures under [`tests/data/`](tests/data/).
- Module target: [`CMakeLists.txt`](CMakeLists.txt); module wrapper: [`build.bat`](build.bat); repository build entry
  point: [`../../../build.bat`](../../../build.bat).
- Shared dependencies: [`../shared/`](../shared/), [`../../pe_loader/`](../../pe_loader/),
  [`../../sleigh/`](../../sleigh/), and [`../../../observability/cpp/telemetry.cppm`](../../../observability/cpp/telemetry.cppm).
- Module overview and related analyzers: [`README.md`](README.md) and [`../README.md`](../README.md).

## Validation and follow-up

The focused test `AnalysisContextTest.ReusesCompletedFlowForRepeatedSeeds` verifies that the first traversal decodes
and publishes state, while repeating a completed seed performs no new work and changes no instruction/reference
counts. The GTA5 CLI pass provides the large-binary timing and progress check; its report paths and actual outcome are
recorded in the task execution report under [`../../../tasks/`](../../../tasks/).

Follow-up work should compare the remaining entry classification against Ghidra's do-now/do-later sets, cover
processor-specific flow overrides, and add cancellation checks to any other analyzer shown by a timed run to exceed
the 15-minute pass budget.
