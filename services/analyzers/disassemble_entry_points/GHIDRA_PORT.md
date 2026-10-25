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
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java`
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddressSpace.java`
- `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java`

## Behavior transferred

- **Complete for the native entry-seed contract:** the analyzer consumes scheduler point seeds and inclusive
  initialized-memory ranges carried by `memory_added`, sorts and deduplicates work, and applies
  `EntryPointAnalyzer.Respect Execute Flag` to each seed. Range scans inspect function entries only; they do not decode
  every byte in a block. Program-level Disassembler permission is independent and defaults to allowing initialized
  mapped non-executable bytes, matching Ghidra's default `RESTRICT_DISASSEMBLY_TO_EXECUTE_MEMORY_PROPERTY`.
- **Partial for Ghidra's `doDisassembly`:** concrete control-flow targets and fall-through addresses are decoded by
  [`AnalysisContext::disassemble_flow`](../shared/src/analyzer_context.cppm). Concrete call destinations are followed
  in entry-point mode, consistent with `EntryPointAnalyzer.doDisassembly()` calling
  `Disassembler.disassemble(disSet, null, true)` and `Disassembler.processInstructionFlows()` deferring call-flow work
  until the current instruction block has been committed.
- **Complete for the PE export path, partial for general symbol sources:** `define_instruction` publishes decoded
  instructions and references; after flow disassembly, decoded PE export entries become functions when no current body
  owns the exact entry address. Candidate ownership is snapshotted before any candidate function is created, matching
  `EntryPointAnalyzer`'s build-then-apply sequence with one `CreateFunctionCmd(AddressSet)`. Later entries in that batch
  are still created if an earlier candidate temporarily claims their bytes, allowing the shared context to apply
  `CreateFunctionCmd.subtractBodyFromExisting()` and carve the later entry back out. The native function gets the
  non-forwarded export name as imported-symbol metadata; an already-existing exact provider function receives that
  name too. This preserves the name-based compiler-spec target matching that Ghidra gets from its SymbolTable. Other
  function discovery and body construction remain with downstream analyzers.
- **Partial for the exercised Ghidra dummy-function lifecycle:** full image analysis carries block ranges, so functions
  without a decoded entry instruction enter the decode worklist. As in `EntryPointAnalyzer.findDummyFunctions()` and
  `fixDummyFunctionBodies()`, only one-byte bodies are boundary-repaired after their flow completes. Non-chained PE
  runtime rows remain one-byte placeholders until repair so they do not claim bytes that could contain an independent
  export. The repair phase mirrors Ghidra's incoming-reference test and reference-selected caller refreshes, then orders
  the `redoFunctionSet` and `recreateFunctionSet` entries by the current Java `HashSet` bucket traversal for PE `ram`
  addresses. As in Ghidra's `FollowFlow`, only another exact function entry stops traversal; ordinary and chained
  unwind row interiors do not form flow barriers. Rebuilt bodies are reconciled against current function bodies with
  the directional overlap carving used by `CreateFunctionCmd.fixupFunctionBody()`, which assigns shared cold blocks
  to one function whether they lie inside another row, beyond both rows, or before both entries. Point-only caller
  analysis remains bounded to its supplied seeds.
- **Native performance addition:** a completed outgoing-flow expansion is cached on its `InstructionRecord`. Since
  the same instruction can be reached from many provider seeds and call paths, reusing this marker prevents repeated
  walks of the same graph while preserving sorted per-seed traversal order. A cancelled or work-limited traversal
  clears only the marks it created so a later pass can retry the queued successors.
- **Native observability addition:** the benchmark CLI receives bounded seed, worklist, decoded-instruction, and
  reference counts during long flows. The `CancellationToken` is checked within the worklist loop so the CLI's
  50-minute correctness pass limit can stop this analyzer without waiting for one seed to finish.

## Functionality not transferred or intentionally different

- `EntryPointAnalyzer`'s do-now/do-later and suspect-symbol heuristics remain **partial**. Range-backed native repair
  covers one-byte functions inside bulk memory events and selected caller refreshes, but does not reconstruct every
  Java symbol-source, reference-based keep/delete, or program-database transition rule.
- Ghidra's code-symbol discovery, do-now/do-later partitioning, suspect-symbol checks, and delayed reanalysis
  scheduling are **not transferred**. PE export-name transfer is implemented for a unique named export at an address;
  selecting Ghidra's primary label among multiple export aliases and importing other Java symbol sources remains
  **partial**.
- The descriptor handles `memory_added` and `external_entry_added`. `external_added` remains declared for scheduler
  compatibility but refers to imported external symbols and is not used as a code seed. Bulk memory ranges are
  scanned against the PE export set to match Java's external-entry iterator filtering by the added address set.
- Ghidra's `TaskMonitor`, cancellation messages, GUI analysis status, and language-specific disassembler context
  propagation are **replaced** by a native cooperative token and optional CLI progress callbacks. The progress counts
  report worklist addresses examined; they are not a percentage or a count of unique decoded instructions.
- Ghidra's call-flow scheduling can apply no-return knowledge and flow overrides while disassembling. The native
  disassembler now keeps direct calls in a sorted deferred-seed set and drains branch/fall-through work first, but it
  still uses the decoded Sleigh flow target and fall-through metadata available at that point; it does not implement
  the complete Java instruction-set state machine, all dynamic flow overrides, or processor-specific delay slots.
- Flow expansion is cached per decoded instruction because the native `AnalysisContext` keeps instruction flow
  metadata immutable after decode. If a future implementation mutates decoded flow metadata, it must invalidate the
  associated expansion marker before reusing that instruction.

## Design decisions, compatibility mappings, and invariants

| Ghidra behavior | Native implementation |
| --- | --- |
| `EntryPointAnalyzer.added()` receives newly added memory and entry metadata | `AutoAnalysisManager` schedules coalesced `memory_added` point seeds plus bulk initialized-memory ranges; [`DisassembleEntryPointsAnalyzer::analyze`](src/disassemble_entry_points.cppm) finds placeholder entries and PE exports in those ranges |
| `EntryPointAnalyzer.doDisassembly()` builds an address set and asks the disassembler to follow flow | `std::set<Address>` preserves deterministic ordering; [`AnalysisContext::disassemble_flow`](../shared/src/analyzer_context.cppm) follows decoded flow and records artifacts |
| `findDummyFunctions()` marks one-byte bodies; `fixDummyFunctionBodies()` builds `redoFunctionSet` and reference-selected `recreateFunctionSet`, then re-creates their bodies | Native repair mirrors incoming-reference/caller selection and the current Java `HashSet` bucket order for PE `ram` addresses; [`AnalysisContext::rebuild_function_body`](../shared/src/analyzer_context.cppm) follows exact entry barriers and directionally carves overlapping bodies |
| `Disassembler.processInstructionFlows()` queues calls after committing the current instruction block | Native instruction insertion commits references/events, defers direct call targets in a sorted seed set, then visits them only after non-call work drains |
| `EntryPointAnalyzer.doDisassembly()` snapshots all decoded external entries with no owner, then applies one `CreateFunctionCmd(AddressSet)` | Native PE exports are selected in one pass and created in a second pass; later batch members may carve bytes from an earlier member's body; non-PE symbol-source filtering remains unsupported |
| Ghidra's PE export label is the local Function's primary symbol name | The entry analyzer applies a named PE export to a promoted or exact pre-existing function with `SymbolSource::imported`, enabling name-based compiler-spec matching |
| `CreateFunctionCmd` excludes call destinations from the caller's body | [`follow_function_body`](../shared/src/analyzer_context.cppm) applies function-body boundaries separately; entry-point disassembly may still decode the callee |
| `TaskMonitor` cancellation and status | [`CancellationToken`](../shared/src/analyzer_cancellation_token.cppm) plus bounded [`DisassemblyFlowProgress`](../shared/src/analyzer_types.cppm) checkpoints |

The expansion marker is valid only after all worklist successors for that instruction were queued. A seed stopped by
cancellation, the instruction cap, or pending work rolls back marks created by that seed; previously completed marks
remain valid. The decoder's instruction bytes and flow metadata are unchanged by the marker, and repeated traversal
does not emit new instructions or references.

## Known limitations and risks

- The entry analyzer's seed sequence is deterministic but does not reproduce Ghidra's do-now/do-later classification.
  That difference can affect which metadata seeds are accepted or deferred on ambiguous binaries.
- Java `HashSet` iteration is not a public ordering contract. The native compatibility helper mirrors current JDK
  `HashMap` hash spreading, default load factor, power-of-two capacity growth, and list-bin traversal for Ghidra's
  generic `ram` address space. Treeified collision bins, other address spaces, or a future JDK change may produce a
  different order; the dedicated PE oracle fixture protects the supported path.
- The shared flow cache assumes one immutable decoded flow graph per `AnalysisContext`. Any future flow-override path
  that changes instruction destinations must explicitly invalidate cached expansion state.
- Cancellation is cooperative. This analyzer checks inside large flow walks, but a different analyzer that does not
  check its token can delay the CLI's stop request; such a stage needs its own bounded cancellation points.
- The newly added progress counters distinguish flow worklist addresses from decoded instruction records. Consumers
  must not interpret the former as unique instructions or a completion percentage.
- Placeholder repair skips entries whose instruction is absent, whose flow was not completed, or whose analysis was
  cancelled. Caller selection uses the native reference and thunk indexes; it cannot see references or fall-through
  state that an upstream analyzer has not yet published.
- No separate per-edge flow provenance is stored. The cache answers only whether the static outgoing edges of one
  decoded instruction were expanded, not which analyzer or root first reached it.

## Sources, implementation, tests, and build navigation

- Native implementation: [`src/disassemble_entry_points.cppm`](src/disassemble_entry_points.cppm) and
  [`../shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm).
- Native flow/progress values: [`../shared/src/analyzer_types.cppm`](../shared/src/analyzer_types.cppm) and
  [`../shared/src/analyzer_cancellation_token.cppm`](../shared/src/analyzer_cancellation_token.cppm).
- Focused tests: [`tests/disassemble_entry_points_tests.cppm`](tests/disassemble_entry_points_tests.cppm), including
  `CreatesAdjacentExternalEntriesFromOneCandidateSnapshot` for the two-phase candidate/body-carve behavior, registered
  through [`tests/CMakeLists.txt`](tests/CMakeLists.txt), with fixtures under [`tests/data/`](tests/data/).
- Repair-order regression: [`MatchesGhidraRepairSetOrderForSharedBackwardBody`](tests/disassemble_entry_points_tests.cppm)
  uses [`test_body_repair_order.asm`](../shared/tests/data/test_body_repair_order.asm), built by
  [`build_body_repair_order.bat`](../shared/tests/data/build_body_repair_order.bat). Fifteen provider functions force
  Java's 16-bucket table to resize; the Ghidra oracle gives a shared backward block to the higher candidate, exposing
  native address-sorted repair.
- Module target: [`CMakeLists.txt`](CMakeLists.txt); module wrapper: [`build.bat`](build.bat); repository build entry
  point: [`../../../build.bat`](../../../build.bat).
- Shared dependencies: [`../shared/`](../shared/), [`../../pe_loader/`](../../pe_loader/),
  [`../../sleigh/`](../../sleigh/), and [`../../../observability/cpp/telemetry.cppm`](../../../observability/cpp/telemetry.cppm).
- Module overview and related analyzers: [`README.md`](README.md) and [`../README.md`](../README.md).

## Validation and follow-up

The focused tests `AnalyzerPipelineTest.RepairsUnreferencedProviderPlaceholderAfterDisassembly`,
`AnalysisContextTest.ReusesCompletedFlowForRepeatedSeeds`, and
`AnalysisContextTest.DefersCallTargetsUntilCallerFallthroughIsDecoded` cover the oracle-derived unreferenced `.pdata`
body, flow-cache invariants, and caller-before-callee decode order. The GTA5 CLI pass provides the large-binary timing
and progress check; its report paths and actual outcome are recorded in the task execution report under
[`../../../tasks/`](../../../tasks/).

Follow-up work should compare the remaining entry classification against Ghidra's do-now/do-later sets, cover
processor-specific flow overrides, and add cancellation checks to any other analyzer shown by a timed run to exceed
the current 50-minute correctness-run limit.
