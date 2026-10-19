# Function Start Search: Ghidra Port Ledger

## Status and boundaries

**Partial:** all listed explicit analyzer methods have native source bodies, including nested actions, anonymous pre/post-match callbacks, the delayed creator and all phase companions. The direct source path for processor pattern discovery, language/compiler decision selection, pattern XML restoration, bulk matching, and initialized-memory search is implemented under [dependencies](dependencies/GHIDRA_PORT.md). The activated shared graph has not been built with this closure, and runtime behavior is not yet verified; this document does not claim an equivalent port.

Preserve pattern actions, context changes, protected locations, phase subclasses and delayed possible-function creation.

Original revision: `04c4a202939a2686c95731dc9ffde9ae4233cccf`. Full source and method hashes are in the [locked inventory](../SOURCE_LOCK.json). Native source belongs in [src](src/README.md); build ownership is the [parent configuration](../CMakeLists.txt). [Shared port evidence](../shared/GHIDRA_PORT.md), [runtime validation](../tests/cli/README.md), and [plan](../PLAN.md) describe existing versus missing work.

## Required source transfer

The analyzer implementation is intended to preserve source actions, deferred creation, options, callbacks, and scheduling calls. Resource discovery is deliberately limited to configured unpacked processor module directories; JAR resources and Ghidra modules outside `Ghidra/Processors/*/data/patterns` are unsupported. The decision evaluator handles language wildcard, compiler ID/name, and executable-format constraints, but does not dynamically register arbitrary ProgramConstraint extensions. XML DTD/validation/deprecated locale modes and Java regex beyond the documented literal subset remain unsupported. Runtime behavior, complete source-equivalent scheduler integration, and sequence comparisons remain unverified; no per-analyzer tests have been added.

## Pattern Search Closure

`[Patterns.java](../ghidra-source/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/Patterns.java)` and `ProgramDecisionTree.java` were traced against the direct calls from `FunctionStartAnalyzer.canAnalyze` and `initialize`. The native [`Patterns.cppm`](dependencies/src/Patterns.cppm) discovers processor `data/patterns` directories from `GHIDRA_INSTALL_DIR`, falling back to `GHIDRA_SOURCE_DIR` only when the install root is unavailable. The variables identify alternative Application module layouts and must not be merged: the same module XML is present in both roots, and loading both duplicates property definitions that Ghidra's `DecisionNode.setProperty` correctly rejects. Within the selected root, it loads matching `patternconstraints.xml` or `prepatternconstraints.xml` files in deterministic module order and resolves selected `patternfile` values by the first-existing-directory rule. [`ProgramDecisionTree.cppm`](dependencies/src/ProgramDecisionTree.cppm) parses actual XML decisions, merges equal sibling constraints, evaluates source language `*` components and compiler identity/name constraints, and uses parent property values only when no more-specific branch decides.

[`BytePatterns.cppm`](dependencies/src/BytePatterns.cppm) now provides the primary `analyzers_new.byte_patterns` module and re-exports the dependency partitions, including [`MemoryBytePatternSearcher.cppm`](dependencies/src/MemoryBytePatternSearcher.cppm). It runs the existing `BulkPatternSearcher` state machine over initialized portions of the Program memory set, limits matches to the supplied mark set (and executable set when requested), does not cross memory-block boundaries, supplies bounded 4096-byte main chunks with same-block lookbehind/lookahead, and applies post-rules and pattern actions in match order. The adapter still requires build validation against the current shared model/runtime interfaces.

The supported deployed layout is unpacked `Ghidra/Processors/<module>/data/patterns`. The original `Application.findModuleSubDirectories` may discover JAR-backed and non-processor module resources; those paths are not implemented. Constraint tags outside `language`, `compiler`, `executable_format`, and registered decision properties are rejected. The current installed pattern corpus uses language/compiler decisions; section-regex action conditions still depend on the explicitly partial Java regex module.

Native constraint registration now fails closed: a missing constraint corpus or any module parse error throws a basename-only diagnostic containing the parser cause instead of logging an error and returning a partial decision tree. This intentionally avoids the prior no-op path where invalid processor resources appeared as “no matching patterns.” Upstream `Patterns` catches module errors and logs them; the stricter failure behavior is a compatibility deviation required by the native analyzer's all-or-visible resource contract. The native-core-04 parser failure was traced to merging install/source copies and corrected by one-root selection; root-owned rerun remains necessary to validate the fix and x86 Windows selection.

The resource boundary emits `analyzer.function_start.pattern_constraints`, `analyzer.function_start.pattern_selection`, and `analyzer.function_start.pattern_resource_resolution` spans. Attributes contain only constraint/pattern basenames, language/compiler IDs, bounded counts, and result categories, never absolute paths. This makes registration and selection independently verifiable when the analyzer short-circuits before its byte-search task.

`[AnalyzerAdapter.java](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerAdapter.java)` is implemented in [`dependencies/src/AnalyzerAdapter.cppm`](dependencies/src/AnalyzerAdapter.cppm) for `PossibleDelayedFunctionCreator`. Its constructor preserves the supplied name, null description, and priority; the C++ `AbstractAnalyzer` API requires a non-null `AnalyzerType`, so `DATA_ANALYZER` is used as an inert compatibility value. The source adapter passes null, but the headless `scheduleOneTimeAnalysis` path invokes the callback directly and never dispatches on type. The translated base `added` and default-enablement methods both return false, as in Ghidra.

## Original method ledger

### FunctionStartAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java). File SHA-256 (LF): `b5eacccdb057da1ea8013c8a31fceae9eb4f709084219ff0bae19326614e3720`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `FunctionStartAnalyzer` | `ProgramDecisionTree initializePatternDecisionTree()` | 88?93 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `ProgramDecisionTree getPatternDecisionTree()` | 95?97 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `<init>()` | 99?101 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `<init>(String name, AnalyzerType analyzerType)` | 103?106 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `<init>(String name, String description, AnalyzerType analyzerType)` | 108?114 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `void setExplicitState(BulkPatternSearcher<Pattern> searcher)` | 122?124 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `void clearExplicitState()` | 129?131 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `void setCurrentContext(Program program, Address addr)` | 133?153 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `void setDisassemblerContext(Program program, PseudoDisassemblerContext pcont, Address addr)` | 155?165 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.CodeBoundaryAction` | `void apply(Program program, Address addr, Match<Pattern> match)` | 169?185 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.CodeBoundaryAction` | `void restoreXml(XmlPullParser parser)` | 187?191 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.FunctionStartAction` | `void apply(Program program, Address addr, Match<Pattern> match)` | 211?221 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.FunctionStartAction` | `boolean checkPreRequisites(Program program, Address addr)` | 223?287 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.FunctionStartAction` | `void applyActionToSet(Program program, Address addr, AddressSet resultSet, Match<Pattern> match)` | 289?348 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.FunctionStartAction` | `boolean setFunctionLabel(Program program, Address addr, String labelStr)` | 350?373 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.FunctionStartAction` | `boolean checkAfterName(Program program, Address addr)` | 379?445 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.FunctionStartAction` | `boolean pureDataReferencesOnly(Program program, Address addrToCheck)` | 454?474 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.FunctionStartAction` | `boolean checkAlreadyInFunctionAbove(Program program, Address addr)` | 482?485 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.FunctionStartAction` | `boolean checkAlreadyInFunctionAbove(Program program, Address addr, Function funcAbove)` | 491?530 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.FunctionStartAction` | `Function getFunctionAbove(Program program, Address addr)` | 538?547 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.FunctionStartAction` | `void bookmarkAction(Program program, Address addr, Match<Pattern> match)` | 549?555 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.FunctionStartAction` | `void restoreXml(XmlPullParser parser)` | 557?562 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.FunctionStartAction` | `void restoreXmlAttributes(XmlElement el)` | 564?679 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.PossibleFunctionStartAction` | `void apply(Program program, Address addr, Match<Pattern> match)` | 684?690 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.PossibleFunctionStartAction` | `void bookmarkAction(Program program, Address addr, Match<Pattern> match)` | 692?699 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.PossibleFunctionStartAction` | `void restoreXml(XmlPullParser parser)` | 701?706 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.ContextAction` | `<init>()` | 713?715 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.ContextAction` | `<init>(String register, BigInteger value)` | 717?720 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.ContextAction` | `void apply(Program program, Address addr, Match<Pattern> match)` | 722?743 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.ContextAction` | `void restoreXml(XmlPullParser parser)` | 745?752 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.ContextAction` | `String getName()` | 754?756 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.ContextAction` | `BigInteger getValue()` | 758?760 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `boolean canAnalyze(Program program)` | 764?770 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `AddressSetPropertyMap getOrCreatePotentialMatchPropertyMap(Program program)` | 772?792 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `boolean added(Program program, AddressSetView set, TaskMonitor monitor, MessageLog log)` | 794?862 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.<anonymous@814>` | `void preMatchApply(MatchAction[] actions, Address addr)` | 816?819 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer.<anonymous@814>` | `void postMatchApply(MatchAction[] actions, Address addr)` | 821?829 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `boolean checkForExecuteBlock(Program program)` | 867?876 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `void registerOptions(Options options, Program program)` | 878?886 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `void optionsChanged(Options options, Program program)` | 888?895 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `BulkPatternSearcher<Pattern> initialize(Program program)` | 897?935 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `ArrayList<Pattern> readPatterns(ResourceFile[] filelist, Program program)` | 937?953 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `MatchAction getMatchActionByName(String nm)` | 955?970 | Translated; dependency/build validation pending |
| `FunctionStartAnalyzer` | `PostRule getPostRuleByName(String nm)` | 972?978 | Translated; dependency/build validation pending |
| `PossibleDelayedFunctionCreator` | `<init>()` | 988?991 | Translated; dependency/build validation pending |
| `PossibleDelayedFunctionCreator` | `boolean added(Program addedProgram, AddressSetView addedSet, TaskMonitor addedMonitor, MessageLog addedLog)` | 993?1024 | Translated; dependency/build validation pending |
| `PossibleDelayedFunctionCreator` | `boolean hasConditionalReferences(Program addedProgram, Address address)` | 1026?1036 | Translated; dependency/build validation pending |

### FunctionStartPreFuncAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPreFuncAnalyzer.java). File SHA-256 (LF): `3ee81a5a5b4961565920c994c309150983d7cb1a34528897c7bd72a049317312`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `FunctionStartPreFuncAnalyzer` | `ProgramDecisionTree initializePatternDecisionTree()` | 32?37 | Translated; dependency/build validation pending |
| `FunctionStartPreFuncAnalyzer` | `ProgramDecisionTree getPatternDecisionTree()` | 39?42 | Translated; dependency/build validation pending |
| `FunctionStartPreFuncAnalyzer` | `<init>()` | 44?50 | Translated; dependency/build validation pending |

### FunctionStartFuncAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartFuncAnalyzer.java). File SHA-256 (LF): `d2830207a0f7ee22c37779452f9f9a1496b829eaffdbd954038505e3d3ee3f9f`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `FunctionStartFuncAnalyzer` | `<init>()` | 32?36 | Translated; dependency/build validation pending |
| `FunctionStartFuncAnalyzer` | `boolean added(Program program, AddressSetView set, TaskMonitor monitor, MessageLog log)` | 38?54 | Translated; dependency/build validation pending |
| `FunctionStartFuncAnalyzer` | `boolean canAnalyze(Program program)` | 56?71 | Translated; dependency/build validation pending |

### FunctionStartPostAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPostAnalyzer.java). File SHA-256 (LF): `f3272977f3e298ee9fefeb0a96aa903915c6741991a8b4d3b945de82ab5ee258`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `FunctionStartPostAnalyzer` | `<init>()` | 27?31 | Translated; dependency/build validation pending |
| `FunctionStartPostAnalyzer` | `boolean canAnalyze(Program program)` | 33?48 | Translated; dependency/build validation pending |

### FunctionStartDataPostAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartDataPostAnalyzer.java). File SHA-256 (LF): `364346a173b318026c2063dc1ad02b18bb88f4e8e77f0680f16760d087ff4bbe`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `FunctionStartDataPostAnalyzer` | `<init>()` | 27?31 | Translated; dependency/build validation pending |
| `FunctionStartDataPostAnalyzer` | `boolean canAnalyze(Program program)` | 33?48 | Translated; dependency/build validation pending |

## Risks, unsupported cases and follow-up

All native cases are unsupported until the implementation and required engine dependencies exist. Preserve original Java numeric/identity/null semantics and platform distinctions documented in the parent dependency ledger. No temporary dependency on the old analyzer context has been introduced. Compile the real target, execute the matched integration PE, then compare complete GTA V entities and semantic scheduling events before declaring completion.

