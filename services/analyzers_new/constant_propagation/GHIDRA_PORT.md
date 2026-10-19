# Constant Propagation: Ghidra Port Ledger

## Status and boundaries

**Partial:** top-level analyzer methods and a direct p-code engine slice have C++23 bodies; focused compilation and PE-backed native execution remain pending root validation. This is not an equivalent Ghidra analyzer. Unsupported behaviors are listed in the [dependency port](dependencies/GHIDRA_PORT.md), not hidden behind successful stubs.

Preserve symbolic p-code flow, architecture-specific evaluation, function-body restrictions and reference production.

Original revision: `04c4a202939a2686c95731dc9ffde9ae4233cccf`. Full source and method hashes are in the [locked inventory](../SOURCE_LOCK.json). Native source belongs in [src](src/README.md); build ownership is the [parent configuration](../CMakeLists.txt). [Shared port evidence](../shared/GHIDRA_PORT.md), [runtime validation](../tests/cli/README.md), and [plan](../PLAN.md) describe existing versus missing work.

## Required source transfer

The direct compilation/runtime slice is intentionally narrower than the full Java feature. Every omission and behavioral difference must remain explicit in the [dependency port](dependencies/GHIDRA_PORT.md); no storage-only compatibility implementation may be described as behavioral equivalence. All runtime outputs and sequence comparisons remain unverified; no per-analyzer tests have been added.

## Original method ledger

### ConstantPropagationAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java). File SHA-256 (LF): `2edc2cf8eb5006c1821c6a73452111371a1a32984db7bbb8252197c6837ad7b8`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `ConstantPropagationAnalyzer` | `<init>()` | 112?114 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `<init>(String processorName)` | 116?121 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `<init>(String processorName, AnalyzerType type)` | 123?125 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `void claimProcessor(String processorName)` | 132?134 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `boolean isClaimedProcessor(String processorName)` | 141?143 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `boolean canAnalyze(Program program)` | 145?172 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `boolean added(Program program, AddressSetView set, TaskMonitor monitor, MessageLog log)` | 174?211 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `void removeUninitializedBlocks(Program program, AddressSet set)` | 220?236 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `void findLocationsRemoveFunctionBodies(Program program, AddressSet set, Set<Address> locations, TaskMonitor monitor)` | 248?307 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `AddressSetView runAddressAnalysis(final Program program, final Set<Address> locations, final TaskMonitor monitor)` | 321?378 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer.<anonymous@335>` | `AddressSetView process(Address loc, TaskMonitor taskMonitor)` | 336?357 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `void analyzeSet(Program program, AddressSet todoSet, TaskMonitor monitor)` | 389?444 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `AddressSetView analyzeLocation(final Program program, Address start, AddressSetView set, final TaskMonitor monitor)` | 457?491 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `AddressSetView flowConstants(final Program program, Address flowStart, AddressSetView flowSet, final SymbolicPropogator symEval, final TaskMonitor monitor)` | 503?515 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `void markDataAsConstant(Data data)` | 517?526 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `void createData(Program program, Address address, int size)` | 528?556 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `boolean getDefaultEnablement(Program p)` | 558?563 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `void registerOptions(Options options, Program program)` | 565?590 | Translated; dependencies pending |
| `ConstantPropagationAnalyzer` | `void optionsChanged(Options options, Program program)` | 592?613 | Translated; dependencies pending |

### X86Analyzer.java

[Original source](../ghidra-source/Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java). File SHA-256 (LF): `480e223c09140141c33f3c33fb42006cd9fb59913a03c07ea378fb657e22e0d4`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `X86Analyzer` | `<init>()` | 36?38 | Translated; dependencies pending |
| `X86Analyzer` | `boolean canAnalyze(Program program)` | 40?44 | Translated; dependencies pending |
| `X86Analyzer` | `AddressSetView flowConstants(final Program program, Address flowStart, AddressSetView flowSet, final SymbolicPropogator symEval, final TaskMonitor monitor)` | 46?99 | Translated; dependencies pending |
| `X86Analyzer.<anonymous@52>` | `boolean evaluateContext(VarnodeContext context, Instruction instr)` | 54?74 | Translated; dependencies pending |
| `X86Analyzer.<anonymous@52>` | `boolean evaluateReference(VarnodeContext context, Instruction instr, int pcodeop, Address address, int size, DataType dataType, RefType refType)` | 76?87 | Translated; dependencies pending |

### SymbolicPropogator.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java). File SHA-256 (LF): `4a2b5c85c0d10241e2789bde59edb12131c308cd3487bb693d0dcda35177b7f0`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `SymbolicPropogator` | `<init>(Program program)` | 116?118 | Pending |
| `SymbolicPropogator` | `<init>(Program program, boolean recordStartEndState)` | 132?146 | Implemented; snapshots are flow-local and not persisted |
| `SymbolicPropogator` | `void setDebug(boolean debug)` | 148?151 | Pending |
| `SymbolicPropogator` | `void setPointerMask(Program program)` | 157?165 | Pending |
| `SymbolicPropogator` | `AddressSet flowConstants(Address startAddr, AddressSetView restrictSet, ContextEvaluator eval, boolean saveContext, TaskMonitor monitor)` | 179?226 | Partially implemented; direct p-code, register/memory facts, references and flow edges |
| `SymbolicPropogator` | `void initValidAddressSpaces()` | 231?264 | Pending |
| `SymbolicPropogator` | `VarnodeContext saveOffCurrentContext(Address startAddr)` | 273?285 | Pending |
| `SymbolicPropogator.Value` | `<init>(Register relativeRegister, long value)` | 295?298 | Pending |
| `SymbolicPropogator.Value` | `<init>(long value)` | 300?303 | Pending |
| `SymbolicPropogator.Value` | `long getValue()` | 309?317 | Pending |
| `SymbolicPropogator.Value` | `boolean isRegisterRelativeValue()` | 323?325 | Pending |
| `SymbolicPropogator.Value` | `Register getRelativeRegister()` | 330?332 | Pending |
| `SymbolicPropogator` | `Value getRegisterValue(Address toAddr, Register reg)` | 346?364 | Pending |
| `SymbolicPropogator` | `Value getEndRegisterValue(Address toAddr, Register reg)` | 377?395 | Pending |
| `SymbolicPropogator` | `String getRegisterValueRepresentation(Address addr, Register reg)` | 405?428 | Pending |
| `SymbolicPropogator` | `void setRegister(Address addr, Register stackReg)` | 430?437 | Pending |
| `SymbolicPropogator.SavedFlowState` | `<init>(VarnodeContext vContext, FlowType flowType, Address source, Address destination, int continueAfterHittingFlow)` | 443?447 | Pending |
| `SymbolicPropogator.SavedFlowState` | `<init>(VarnodeContext vContext, FlowType flowType, Address source, Address destination, int pcodeIndex, int continueAfterHittingFlow)` | 449?459 | Pending |
| `SymbolicPropogator.SavedFlowState` | `boolean isContinueAfterHittingFlow()` | 461?463 | Pending |
| `SymbolicPropogator.SavedFlowState` | `void restoreState()` | 465?467 | Pending |
| `SymbolicPropogator` | `AddressSet flowConstants(Address startAddr, AddressSetView restrictSet, ContextEvaluator eval, VarnodeContext vContext, TaskMonitor monitor)` | 480?484 | Pending |
| `SymbolicPropogator` | `AddressSet flowConstants(Address fromAddr, Address startAddr, AddressSetView restrictSet, ContextEvaluator eval, VarnodeContext vContext, TaskMonitor monitor)` | 486?708 | Pending |
| `SymbolicPropogator` | `boolean isSimpleFallThrough(FlowType instrFlow)` | 710?713 | Pending |
| `SymbolicPropogator` | `boolean checkSameInstructionRun(Instruction instr)` | 721?760 | Pending |
| `SymbolicPropogator` | `PcodeOp[] getInstructionPcode(Instruction instruction)` | 762?769 | Pending |
| `SymbolicPropogator` | `Instruction getInstructionAt(Address addr)` | 771?783 | Pending |
| `SymbolicPropogator` | `Function getFunctionAt(Address addr)` | 785?797 | Pending |
| `SymbolicPropogator` | `void cacheInstruction(Address addr, Instruction instr)` | 799?806 | Pending |
| `SymbolicPropogator` | `Instruction getInstructionContaining(Address addr)` | 808?826 | Pending |
| `SymbolicPropogator` | `Address[] getInstructionFlows(Instruction instruction)` | 828?838 | Pending |
| `SymbolicPropogator` | `boolean applyPcode(Stack<SavedFlowState> contextStack, VarnodeContext vContext, Instruction instruction, int startIndex, int continueAfterHittingFlow, TaskMonitor monitor)` | 851?1653 | Partially implemented as the instruction-order interpreter; injection and merge behavior pending |
| `SymbolicPropogator` | `Varnode getConstantOrExternal(VarnodeContext vContext, Address minInstrAddress, Varnode val1)` | 1655?1669 | Pending |
| `SymbolicPropogator` | `Varnode getStoredLocation(VarnodeContext vContext, Varnode space, Varnode offset, Varnode size)` | 1671?1682 | Pending |
| `SymbolicPropogator` | `void handleFunctionSideEffects(Instruction instruction, Address target, TaskMonitor monitor)` | 1684?1776 | Pending |
| `SymbolicPropogator` | `boolean isBranch(PcodeOp pcodeOp)` | 1778?1787 | Pending |
| `SymbolicPropogator` | `Address resolveFunctionReference(Address addr)` | 1789?1802 | Pending |
| `SymbolicPropogator` | `PcodeOp[] checkForCallFixup(Program prog, Function func, Instruction instr)` | 1804?1831 | Pending |
| `SymbolicPropogator` | `PcodeOp[] checkForUponReturnCallMechanismInjection(Program prog, Function func, Address target, Instruction instr)` | 1833?1864 | Pending |
| `SymbolicPropogator` | `PcodeOp[] injectPcode(PcodeOp[] currentPcode, int pcodeIndex, PcodeOp[] replacePcode)` | 1866?1884 | Pending |
| `SymbolicPropogator` | `PcodeOp[] doCallOtherPcodeInjection(Instruction instr, Varnode[] ins, Varnode out)` | 1895?1931 | Pending |
| `SymbolicPropogator` | `PcodeOp[] checkSegmentCallOther(InjectPayload payload, Instruction instr, Varnode[] ins, Varnode out)` | 1933?1955 | Pending |
| `SymbolicPropogator` | `InjectPayload findPcodeInjection(Program prog, PcodeInjectLibrary snippetLibrary, long callOtherIndex)` | 1957?1985 | Pending |
| `SymbolicPropogator` | `int getFunctionPurge(Program prog, Function function)` | 1998?2012 | Pending |
| `SymbolicPropogator` | `int getDefaultStackDepthChange(Program prog, PrototypeModel model, int depth)` | 2021?2042 | Pending |
| `SymbolicPropogator` | `int addStackOverride(Program prog, Address addr, int purge)` | 2052?2064 | Pending |
| `SymbolicPropogator` | `void addParamReferences(Function func, Address callTarget, Instruction instruction, VarnodeContext varnodeContext, TaskMonitor monitor)` | 2066?2170 | Pending |
| `SymbolicPropogator` | `void addReturnReferences(Instruction instruction, VarnodeContext varnodeContext, TaskMonitor monitor)` | 2172?2191 | Pending |
| `SymbolicPropogator` | `void addLoadStoreReference(VarnodeContext vContext, Instruction instruction, int pcodeType, Varnode refLocation, Varnode targetSpaceID, Varnode assigningVarnode, RefType reftype, boolean knownReference, TaskMonitor monitor)` | 2193?2236 | Partially implemented through bounded LOAD/STORE location and value evaluation |
| `SymbolicPropogator` | `int findOperandWithVarnodeAssignment(Instruction instruction, Varnode assigningVarnode)` | 2245?2263 | Pending |
| `SymbolicPropogator` | `boolean checkPossibleOffsetAddr(long offset)` | 2271?2278 | Pending |
| `SymbolicPropogator` | `void addStoredReferences(VarnodeContext vContext, Instruction instruction, Varnode storageLocation, Varnode valueToStore, TaskMonitor monitor)` | 2280?2304 | Pending |
| `SymbolicPropogator` | `void createVariableStorageReference(Instruction instruction, VarnodeContext varnodeContext, TaskMonitor monitor, PrototypeModel conv, VariableStorage storage, DataType dataType, long callOffset)` | 2306?2381 | Pending |
| `SymbolicPropogator` | `void makeVariableStorageReference(VariableStorage storage, Instruction instruction, VarnodeContext varnodeContext, TaskMonitor monitor, long callOffset, DataType dataType, Address lastSetAddr, BigInteger bval)` | 2383?2447 | Pending |
| `SymbolicPropogator` | `Object getPointerDataTypeValue(DataType dataType, Address lastSetAddr, BigInteger bval)` | 2449?2468 | Pending |
| `SymbolicPropogator` | `VariableStorage getReturnLocationStorage(Function func)` | 2474?2497 | Pending |
| `SymbolicPropogator` | `int getReferenceSpaceID(Instruction instruction, long offset)` | 2507?2588 | Pending |
| `SymbolicPropogator` | `Address makeReference(VarnodeContext varnodeContext, Instruction instruction, int opIndex, Varnode vt, DataType dataType, RefType refType, int pcodeop, boolean knownReference, TaskMonitor monitor)` | 2603?2617 | Partially implemented; accepted references are attached at mnemonic scope |
| `SymbolicPropogator` | `Address makeReference(VarnodeContext vContext, Instruction instruction, int opIndex, long knownSpaceID, long wordOffset, int size, DataType dataType, RefType refType, int pcodeop, boolean knownReference, boolean preExisting, TaskMonitor monitor)` | 2641?2783 | Pending |
| `SymbolicPropogator` | `Address evaluateReference(VarnodeContext vContext, Instruction instruction, long knownSpaceID, long wordOffset, int size, DataType dataType, RefType refType, int pcodeop, boolean knownReference, Address target)` | 2785?2814 | Pending |
| `SymbolicPropogator` | `boolean evaluatePureDataRef(Instruction instruction, long wordOffset, RefType refType, Address target)` | 2826?2871 | Pending |
| `SymbolicPropogator` | `int findOpIndexForRef(VarnodeContext vcontext, Instruction instruction, int opIndex, long wordOffset, RefType refType)` | 2873?2975 | Pending |
| `SymbolicPropogator` | `boolean checkOffByOne(Register reg, long wordOffset)` | 2984?2994 | Pending |
| `SymbolicPropogator` | `boolean encounteredBranch()` | 2999?3001 | Pending |
| `SymbolicPropogator` | `boolean readExecutable()` | 3006?3008 | Pending |
| `SymbolicPropogator` | `void setParamRefCheck(boolean checkParamRefsOption)` | 3015?3017 | Pending |
| `SymbolicPropogator` | `void setParamPointerRefCheck(boolean checkParamRefsOption)` | 3025?3027 | Pending |
| `SymbolicPropogator` | `void setReturnRefCheck(boolean checkReturnRefsOption)` | 3034?3036 | Pending |
| `SymbolicPropogator` | `void setStoredRefCheck(boolean checkStoredRefsOption)` | 3043?3045 | Pending |

## Risks, unsupported cases and follow-up

The direct constant/register/branch path now has native source, but is not compiled or run yet. Preserve original Java numeric/identity/null semantics and platform distinctions documented in the parent dependency ledger. No temporary dependency on the old analyzer context has been introduced. Root must compile the real target and execute the matched integration PE; complete GTA V entity and scheduler equivalence remain later acceptance work.

## Narrowed direct execution scope

The user requested a stop to broad dependency expansion. The [direct-path audit](DIRECT_PATH_AUDIT.md) identifies reusable decoder/p-code APIs and confirms algorithm differences in older analyzers. The [two analyzer modules](src/README.md) retain constructor quirks, processor selection, location partition, parallel/sequential ordering, option refresh, and x86 in-context callbacks. The [dependency modules](dependencies/GHIDRA_PORT.md) now provide width-aware p-code facts, path-local register/memory state, flow snapshots, and computed-reference decisions. `find_function_end` is not present in the configured original Ghidra Java sources or current repository; the direct source path ends on RETURN p-code and instruction-flow metadata, so no guessed helper is substituted. A native propagation result is still pending root compilation/runtime validation.
