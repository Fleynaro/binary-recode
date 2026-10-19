# Behavioral Dependency Ledger

Reference revision: `04c4a202939a2686c95731dc9ffde9ae4233cccf`. The current discovered source lock contains 230 original Java files and 4,467 explicit methods, including helpers and nested methods. This remains an **open** dependency inventory rather than a closed behavior graph or completed analyzer port; see [the source manifest](SOURCES.txt) and [method/hash lock](SOURCE_LOCK.json). The summary table below is a selected analyzer/engine subset and does not enumerate all 230 locked sources. The [plan](PLAN.md), [shared port evidence](shared/GHIDRA_PORT.md) and [execution report](../../tasks/2026-10-19_11-55-18_exact-analyzer-port.md) govern status.

## Source and method inventory

| Original source | Explicit methods including nested classes | Native transfer status |
|---|---:|---|
| [EntryPointAnalyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java) | 18 | Pending translation |
| [FunctionAnalyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/FunctionAnalyzer.java) | 4 | Pending translation |
| [CreateThunkAnalyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/CreateThunkAnalyzer.java) | 4 | Pending translation |
| [FunctionStartAnalyzer.java](ghidra-source/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java) | 47 | Pending translation |
| [FunctionStartPreFuncAnalyzer.java](ghidra-source/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPreFuncAnalyzer.java) | 3 | Pending translation |
| [FunctionStartFuncAnalyzer.java](ghidra-source/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartFuncAnalyzer.java) | 3 | Pending translation |
| [FunctionStartPostAnalyzer.java](ghidra-source/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPostAnalyzer.java) | 2 | Pending translation |
| [FunctionStartDataPostAnalyzer.java](ghidra-source/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartDataPostAnalyzer.java) | 2 | Pending translation |
| [AddressTableAnalyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java) | 15 | Pending translation |
| [AddressTable.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java) | 42 | Pending translation |
| [OperandReferenceAnalyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java) | 31 | Pending translation |
| [DataOperandReferenceAnalyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/DataOperandReferenceAnalyzer.java) | 2 | Pending translation |
| [ConstantPropagationAnalyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java) | 19 | Pending translation |
| [X86Analyzer.java](ghidra-source/Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java) | 5 | Pending translation |
| [StringsAnalyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java) | 25 | Pending translation |
| [CallFixupAnalyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java) | 17 | Pending translation |
| [CallFixupChangeAnalyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupChangeAnalyzer.java) | 1 | Pending translation |
| [SharedReturnAnalyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java) | 6 | Pending translation |
| [SharedReturnAnalysisCmd.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java) | 13 | Pending translation |
| [Analyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/services/Analyzer.java) | 14 | Pending translation |
| [AbstractAnalyzer.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/services/AbstractAnalyzer.java) | 21 | Pending translation |
| [AnalyzerType.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerType.java) | 4 | Transferred; source differential probe passed: [shared/src/AnalyzerType.cppm](shared/src/AnalyzerType.cppm) |
| [AnalysisPriority.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java) | 8 | Transferred; source differential probe passed: [shared/src/AnalysisPriority.cppm](shared/src/AnalysisPriority.cppm) |
| [AutoAnalysisManager.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java) | 125 | Pending translation |
| [AnalysisScheduler.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java) | 18 | Pending translation |
| [AnalysisTaskList.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisTaskList.java) | 13 | Pending translation |
| [CreateFunctionCmd.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java) | 25 | Pending translation |
| [CreateThunkFunctionCmd.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java) | 26 | Pending translation |
| [Msg.java](ghidra-source/Ghidra/Framework/Utility/src/main/java/ghidra/util/Msg.java) | 18 | Three direct analyzer overloads build in [shared/src/Msg.cppm](shared/src/Msg.cppm); remaining APIs and logger-output differential are pending. |
| [SequenceNumber.java](ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java) | 12 | Raw address/time/order methods exist in [SequenceNumber.cppm](shared/model/SequenceNumber.cppm); stream codec methods remain pending outside the current call path. |
| [Varnode.java](ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/Varnode.java) | 39 | Raw storage, classification and value operations exist in [Varnode.cppm](shared/model/Varnode.cppm); stream decoding, AST graph APIs and PcodeOp definition remain incomplete. |
| [DisassembleCommand.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/DisassembleCommand.java) | 16 | Pending translation |
| [PseudoDisassembler.java](ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java) | 33 | Pending translation |
| [Disassembler.java](ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java) | 78 | Pending translation |
| [SymbolicPropogator.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java) | 68 | Pending translation |
| [AddressSet.java](ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/AddressSet.java) | 83 | Pending translation |
| [GenericAddress.java](ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/address/GenericAddress.java) | 47 | Pending translation |
| [RefType.java](ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java) | 21 | Transferred; source differential probe passed: [shared/src/RefType.cppm](shared/src/RefType.cppm) |
| [FlowType.java](ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/FlowType.java) | 19 | Transferred; source differential probe passed: [shared/src/FlowType.cppm](shared/src/FlowType.cppm) |
| [DataRefType.java](ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/DataRefType.java) | 5 | Transferred; source differential probe passed: [shared/src/DataRefType.cppm](shared/src/DataRefType.cppm) |
| [SourceType.java](ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/SourceType.java) | 9 | Transferred; source differential probe passed: [shared/src/SourceType.cppm](shared/src/SourceType.cppm) |
| [ReferenceManager.java](ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java) | 40 | Pending translation |
| [PriorityQueue.java](ghidra-source/Ghidra/Framework/Generic/src/main/java/ghidra/util/datastruct/PriorityQueue.java) | 10 | Transferred; source differential probe passed: [shared/src/PriorityQueue.cppm](shared/src/PriorityQueue.cppm) |
| [AnalysisTask.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisTask.java) | 3 | Pending translation |
| [OneShotAnalysisCommand.java](ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OneShotAnalysisCommand.java) | 4 | Pending translation |

## Confirmed contracts that must survive the engine port

- `AnalysisTaskList` registers by numeric priority then analyzer name; `PriorityQueue` executes equal-priority commands in insertion order. These are different ordering rules.
- `AnalysisScheduler.runAnalyzer` detaches both pending sets and clears `scheduled` before callbacks, allowing the active analyzer to schedule its next invocation.
- `CreateThunkAnalyzer` and `FunctionAnalyzer` share the displayed name Subroutine References, at priorities 202 and 399. `CallFixupChangeAnalyzer` and `CallFixupAnalyzer` likewise share a displayed name but subscribe to different function events.
- `reAnalyzeAll(null)` calls `externalAdded(null)` before ordinary memory notification. On the measured GTA V import, 76,060,160 mapped bytes plus the entire 4,294,967,296-address EXTERNAL space produce the first 4,371,027,456-address byte callback in three ranges. This exact count was observed in Loki/JSONL and follows the original source; it is not a four-gigabyte file mapping.
- The original loader already creates 85,231 GTA V function records before auto-analysis. Import-created placeholder bodies and code maps are required initial state, not analyzer output to synthesize from oracle results.
- `EntryPointAnalyzer` compares BLOCK_ANALYSIS by singleton identity. A new priority with the same integer must not take that branch.
- `SourceType.AI` and ANALYSIS have equal precedence but different serialized identities.
- Reference type predicates are independent: terminal calls, conditional terminal instructions and computed flows cannot be collapsed to one instruction category.
- `SharedReturnAnalysisCmd` snapshots incoming jump references before flow overrides can mutate the reference graph. Its existing single-flow checks, conditional-target exclusion and cold-entry exclusions must be preserved.
- `AddressTableAnalyzer` uses transaction identity and one-shot remainder scheduling. Its original four-byte stride in a table check must be transferred as written, even for an eight-byte default pointer width.
- `CallFixupAnalyzer.addInThunkedFunctionsToList` contains a guard after adding the thunk address; preserve the actual original branch while investigating parity rather than silently repairing it.
- Constant propagation defaults to two workers. Final inventory equality and deterministic process-trace equality are separate gates; a single-worker diagnostic profile must be recorded explicitly in both engines.

## Remaining dependency families

The independent native Program, address spaces/ranges/sets, listing, symbol and reference managers, exact function bodies, memory/context, options/monitor/log APIs, command/event scheduler, disassembler/pseudo-disassembler, pattern engine, symbolic propagator, n-gram string engine and repair commands remain pending. The existing PE mapper reports every mapped region initialized; the observed Ghidra BINKBSS block is uninitialized. Reusing existing loader flags without auditing this difference would violate the import-state gate. This is a confirmed representation difference, not a demonstrated cause of previous analyzer mismatches.

The 15 changed files between original and instrumented oracle must still receive a complete instrumentation-only semantic audit. The 27 identical inventory files match by full LF-normalized SHA-256. The staged instrumented runtime and successful fixture export are reproducible candidate-oracle evidence, not a proof that all original/instrumented algorithms are identical.
