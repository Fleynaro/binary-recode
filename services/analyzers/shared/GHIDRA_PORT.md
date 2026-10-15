# Ghidra Port Evidence: Shared Analyzer Runtime

## Scope and status

The shared runtime is a **partial behavioral port** of Ghidra's analysis model. It reproduces selected observable contracts in native C++23 value types and a deterministic event scheduler; it does not recreate Ghidra's database, transaction, or UI layers. This document records the function-body and provider-function behavior most relevant to [`analyzer_context.cppm`](src/analyzer_context.cppm), including the AMD64 chained-unwind correction.

The original sources are under `GHIDRA_SOURCE_DIR`:

- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java`
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java`
- `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java`
- `Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImageRuntimeFunctionEntries_X86.java`
- `Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/PEx64UnwindInfo.java`

## Behavior transferred

- `AnalysisContext` owns decoded instructions, references, data, symbols, functions, body ranges, CFG blocks, and candidate proposals. The exposed data is independent of Ghidra's `ProgramDB` and `Listing` object lifetimes.
- The entry-point disassembler records when an instruction's immutable outgoing flow has been fully expanded. Repeated overlapping seeds reuse that work; a context-local visit epoch avoids allocating per-address tree nodes during flow traversal. Provisional expansion marks are cleared if a traversal is cancelled, hits its instruction budget, or throws before queued successors are visited. These are execution caches only and do not change emitted flow edges or the function-body call-boundary policy.
- Function-body discovery marks visited `InstructionRecord`s with a separate traversal epoch and queues stable instruction-map iterators. This replaces a temporary visited hash table; ordinary fall-through consumes the next iterator only when its address equals the decoded successor; if permissive direct insertion lets an overlapping instruction start intervene, an exact-key lookup preserves the decoded successor without treating map adjacency as code flow. Candidate starts and normalized ranges are also collected in one exact instruction lookup pass. The final body remains ascending and edge order is unchanged.
- Function-entry stops during body traversal use a synchronized hash membership index rather than searching the ordered function map for every reached instruction. The ordered map remains the canonical iteration and ownership structure; provider seeding, function creation, and removal update both representations, and a focused regression protects the removal case.
- During the native Shared Return contiguous-target pass, a bounded cache stores stable iterators for positive instruction lookups and reached body nodes. It is an execution-only optimization: the ordered instruction map remains authoritative, misses are not cached, map insertions preserve existing iterators, and the cache never bypasses function-entry stops or current flow-reference kinds. The progress phase reports cached and uncached target lookups so large runs can show whether repeated graph traversal benefits.
- Reference identity and source-priority indexes replace reference-list scans with keyed lookup while retaining the same relation keys, first-strong-reference rule, and access-evidence merge behavior. Mutable flow-kind overrides transfer the exact-identity index node so later duplicates still resolve to the same stored relation.
- Native data-overlap validation keeps its neighboring-code-unit fast path while code units are disjoint. If permissive direct insertion creates overlapping units, a lazy 4 KiB page index narrows candidates and retains exact inclusive intervals for the final overlap decision; this is an execution optimization with no intended `Listing` behavior change.
- Function body discovery follows decoded fall-through and control-flow references, excludes call destinations from the caller body, and respects explicit call-return overrides. Creation reconciles overlap against existing function entries and rejects offcut entries.
- Provider rows from PE exception metadata seed provisional functions before analyzer scheduling. AMD64 rows with a valid `UNW_FLAG_CHAININFO` tuple are not seeded as independent entries; when the complete tuple matches a parent row, the root provider end is extended through the greatest linked fragment end.
- The root boundary constrains later traversal, while decoded control flow determines the instructions included in the body. This retains non-contiguous cold blocks without claiming unreachable padding.
- Aggregate mutation counts and analyzer spans describe bounded artifact totals. Addresses, raw bytes, and request payloads are not added to telemetry.
- Diagnostic clients can observe coarse per-seed worklist checkpoints and request cooperative cancellation during long flows. The progress callback is best-effort and is isolated from analysis results.
- Short-lived analyzer benchmark contexts may keep exact normalized body ranges and instruction starts without expanding a duplicate tree node for every byte. Body ownership, carving, placeholder detection, and the live oracle continue to use exact ranges; normal project contexts retain expanded byte storage by default.
- The analyzer benchmark also skips retaining full candidate-proposal bodies because it verifies selected bodies synchronously and discards the context. It validates proposal completeness during the instruction-start pass and keeps a pair of rolling digests over proposal metadata, body ranges, and instruction identities. Decoded bytes are immutable for one context, so each instruction start identifies the exact bytes used by production duplicate checks. Ordinary project contexts retain exact evidence and use exact vector equality for duplicate suppression.
- Scheduler event coalescing preserves first-seen address order while using indexed membership for event families that can repeat addresses. New code-address events use a unique-address append path; restricted re-analysis normalizes repeated code addresses to preserve that invariant.

## Design decisions and compatibility mappings

| Ghidra behavior | Native implementation |
| --- | --- |
| `Function` and `Listing` records | `Function`, `InstructionRecord`, `Reference`, and related values in [`analyzer_types.cppm`](src/analyzer_types.cppm) |
| `CreateFunctionCmd` flow discovery and overlap subtraction | `follow_function_body`, `create_function`, and `rebuild_function_body` in [`analyzer_context.cppm`](src/analyzer_context.cppm) |
| `Disassembler.disassemble(..., true)` traversal reuse | `InstructionRecord::flow_expanded`, the per-traversal visit epoch, and `AnalysisContext::disassemble_flow` in [`analyzer_types.cppm`](src/analyzer_types.cppm) and [`analyzer_context.cppm`](src/analyzer_context.cppm) |
| PE loader marks only non-chained AMD64 runtime rows as function entries | [`AnalysisContext::seed_provider_functions`](src/analyzer_context.cppm) consumes parent links decoded by [`pe_loader.cppm`](../../pe_loader/src/pe_loader.cppm) |
| `AutoAnalysisManager` event scheduling | [`analyzer_manager.cppm`](src/analyzer_manager.cppm) with deterministic priorities, coalesced events, cancellation, and aggregate telemetry |

## Analysis Support Indexes

- The native [`AnalysisContext`](src/analyzer_context.cppm) maintains stable reference identity and source-priority indexes while relations are emitted. The incoming-target index is built lazily on the first destination query, avoiding hash-table work during entry-point disassembly; subsequent relations extend it with their stable vector positions, preserving insertion order and existing relation identity.
- Function-body worklist membership is held in the decoded instruction records for one sequential walk at a time. A generation counter prevents old visits from leaking between walks, while stable map iterators avoid repeating key lookup for each popped instruction.
- Exact entry membership is held in a context-local hash set synchronized with the canonical ordered map. It is only a fast negative/positive entry test; body ownership, deterministic iteration, and returned results continue to use the existing exact structures.
- Temporary body-dependent analysis indexes use `FunctionBodyMutationObserver` to track committed function additions, body changes, and removals without replacing the synchronous mutation observer used by the CLI oracle. The callback is restored at the end of its owning analyzer invocation.
- These are native performance mechanisms; they do not change Ghidra's listing, reference, body ownership, or event ordering contract. Range owners are resolved against the current function map, and small overlays are periodically rebuilt from that map to discard stale intervals.

For AMD64 chain data, the PE loader retains only the fixed `RUNTIME_FUNCTION` parent tuple needed for ownership. It does not interpret unwind opcodes, exception-handler RVAs, language-specific exception tables, or processor unwind effects. Exact begin/end/unwind tuple matching prevents a corrupted or ambiguous link from carving a real function. Unresolved chained rows remain conservative standalone provider entries.

## Functionality not transferred or intentionally different

- No native equivalent exists for `ProgramDB` transactions, database-backed identity, GUI actions, bookmarks UI, or Ghidra's full source-provenance system. Runtime RPC and project persistence own those concerns.
- The native scheduler is deterministic and event-driven but does not reproduce every Ghidra priority, worker, callback, or analyzer lifecycle detail.
- Flow-expansion caching has focused repeated-seed coverage in [`../disassemble_entry_points/tests/disassemble_entry_points_tests.cppm`](../disassemble_entry_points/tests/disassemble_entry_points_tests.cppm). It preserves the existing deterministic worklist order; full GTA5 oracle comparison remains pending.
- AMD64 chained records are recognized, but full `PEx64UnwindInfo` parsing remains pending. ARM-family packed unwind data stays metadata-only and is not grouped through this AMD64 chain path.
- Provider ends are used as traversal bounds in the native model. Ghidra's loader creates a function entry from a non-chained runtime row without setting this explicit native bound; native aggregation of valid chained row ends is a compatibility adaptation that permits the recovered body to include associated cold blocks while preventing traversal past declared fragments.
- Malformed chain tuples are not fatal PE parse errors. The native parser leaves them unclassified, which can preserve an extra function seed where Ghidra would fail exception-directory parsing or omit a chained entry.

## Invariants, limits, and risks

- A chained row is folded only when every tuple component matches a runtime row and a non-chained root is reached without a cycle.
- The root owns only decoded flow reachable within the aggregated provider bound; range membership does not automatically add every byte in that interval.
- Independent exception rows retain their own function entries. The grouping does not merge rows based only on adjacency or PDB symbol size.
- Invalid or unmapped chain data may retain a false standalone entry. This preserves availability but can leave count discrepancies on malformed binaries.
- A valid but unusual chain that references a row absent from the exception table is not seeded independently and cannot widen a root bound; an unreachable fragment can therefore remain absent. Full recursive unwind validation and cross-architecture chain semantics are follow-up work.

## Sources, tests, and build navigation

- Shared source: [`src/analyzer_context.cppm`](src/analyzer_context.cppm), [`src/analyzer_manager.cppm`](src/analyzer_manager.cppm), and [`src/analyzer_types.cppm`](src/analyzer_types.cppm).
- Shared tests: [`tests/function_body_tests.cppm`](tests/function_body_tests.cppm), registered by [`tests/CMakeLists.txt`](tests/CMakeLists.txt); fixture helpers live in [`test_support/analyzer_test_support.cppm`](test_support/analyzer_test_support.cppm) and are registered by [`test_support/CMakeLists.txt`](test_support/CMakeLists.txt).
- PE metadata tests: [`../../pe_loader/tests/pe_loader_tests.cpp`](../../pe_loader/tests/pe_loader_tests.cpp), registered by [`../../pe_loader/tests/CMakeLists.txt`](../../pe_loader/tests/CMakeLists.txt).
- Report-level integration: [`../../../runtime/rpc/tests/backend_service_integration_tests.cppm`](../../../runtime/rpc/tests/backend_service_integration_tests.cppm) and its generated Markdown under [`../../../runtime/rpc/tests/reports/native-function-report-generation/`](../../../runtime/rpc/tests/reports/native-function-report-generation/).
- Runtime dependencies: [`../../pe_loader/`](../../pe_loader/), [`../../sleigh/`](../../sleigh/), and [`../../../observability/cpp/telemetry.cppm`](../../../observability/cpp/telemetry.cppm); GoogleTest is used only by test targets.
- Module overview: [`README.md`](README.md); module build wrapper: [`build.bat`](build.bat); root validation wrapper: [`../../../build.bat`](../../../build.bat).
- The analyzer integration fixture's Ghidra oracle and its analysis script are under [`../../../tests/ghidra_analysis_oracle/`](../../../tests/ghidra_analysis_oracle/). Its PDB sidecar exercises the function-symbol input in the RPC report-generation test.

## Validation and follow-up

The chained-unwind parser tests cover a valid AMD64 parent tuple with odd unwind-code alignment and an unmapped tuple that must not be trusted. The shared test checks that the integration fixture's `0x140002292` row folds into root `0x140002200`, widens its provider bound through `0x140002597`, and does not leave a function at `0x140002578`. The RPC report test compares the regenerated `qsort` body ranges and instruction count with the Ghidra oracle. Run the focused PE and shared analyzer tests first, then the owning RPC integration suite.

Follow-up work should compare more PE fixtures for nested chains and malformed headers, then decide whether to parse additional unwind flags and ARM-family ownership metadata. Do not infer function grouping from contiguous addresses without valid chain evidence.
