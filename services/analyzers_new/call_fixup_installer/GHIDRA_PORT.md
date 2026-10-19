# Call-Fixup Installer: Ghidra Port Ledger

## Status and boundaries

**Partial:** all listed analyzer/command methods now have C++23 translations. Compilation, transitive dependency closure, source-by-source review, and native execution remain pending; this is not an equivalent-port claim.

Install compiler fixups and repair no-return/fixup callers, bodies and event feedback for both function trigger categories.

Original revision: `04c4a202939a2686c95731dc9ffde9ae4233cccf`. Full source and method hashes are in the [locked inventory](../SOURCE_LOCK.json). Native source belongs in [src](src/README.md); build ownership is the [parent configuration](../CMakeLists.txt). [Shared port evidence](../shared/GHIDRA_PORT.md), [runtime validation](../tests/cli/README.md), and [plan](../PLAN.md) describe existing versus missing work.

## Required source transfer

No original behavior is intentionally omitted. Every pending method, exception branch, option, mutation, iterator ordering rule, callback and command dependency must be transferred or given an explicit storage-only compatibility implementation before this analyzer can be marked complete. All runtime outputs and sequence comparisons remain unverified; no per-analyzer tests have been added.

## Original method ledger

### CallFixupAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java). File SHA-256 (LF): `4ae04826e681de1ddb97be8520393cde753d95aa8b4ece6b6e43cf2896e1305a`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `CallFixupAnalyzer` | `<init>()` | 43?45 | Translated; integration pending |
| `CallFixupAnalyzer` | `<init>(String name, AnalyzerType analyzerType, boolean supportsOneTimeAnalysis)` | 47?55 | Translated; integration pending |
| `CallFixupAnalyzer` | `boolean added(Program program, AddressSetView set, TaskMonitor monitor, MessageLog log)` | 57?175 | Translated; integration pending |
| `CallFixupAnalyzer` | `void addInThunkedFunctionsToList(Program program, AddressSetView initialSet, Function function, AddressSet functionAddresses)` | 177?198 | Translated; integration pending |
| `CallFixupAnalyzer` | `String getCallFixupNameForFunction(Map<String, String> targetFixupMap, Function function)` | 200?222 | Translated; integration pending |
| `CallFixupAnalyzer` | `AddressSet repairLocationsForNonReturningFunction(Program program, Function func, Address entry, TaskMonitor monitor)` | 234?254 | Translated; integration pending |
| `CallFixupAnalyzer` | `void repairDamage(Program program, AddressSet repairedCallLocations, AddressSet protectedLocs, TaskMonitor monitor)` | 256?265 | Translated; integration pending |
| `CallFixupAnalyzer` | `AddressSet setNoFallThru(Program program, Address nonReturningFunctionEntry)` | 275?304 | Translated; integration pending |
| `CallFixupAnalyzer` | `AddressSet fixCallingFunctionBody(Program program, AddressSet callLocations, TaskMonitor monitor)` | 317?346 | Translated; integration pending |
| `CallFixupAnalyzer` | `void clearAndRepairFlows(Program program, AddressSet repairedCallLocations, AddressSet protectedLocs, TaskMonitor monitor)` | 348?422 | Translated; integration pending |
| `CallFixupAnalyzer` | `boolean hasFlowRefInto(Program program, Address addr)` | 424?434 | Translated; integration pending |
| `CallFixupAnalyzer` | `Map<String, String> getTargetFixupMap(Program program)` | 436?459 | Translated; integration pending |
| `CallFixupAnalyzer.SubMonitor` | `<init>(TaskMonitor parentMonitor)` | 468?470 | Translated; integration pending |
| `CallFixupAnalyzer.SubMonitor` | `boolean isCancelled()` | 472?476 | Translated; integration pending |
| `CallFixupAnalyzer.SubMonitor` | `void checkCancelled()` | 478?482 | Translated; integration pending |
| `CallFixupAnalyzer.SubMonitor` | `void cancel()` | 484?488 | Translated; integration pending |
| `CallFixupAnalyzer.SubMonitor` | `void setMessage(String message)` | 490?494 | Translated; integration pending |

### CallFixupChangeAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupChangeAnalyzer.java). File SHA-256 (LF): `f022450dc17012612472b30592c81fa3de3b998aaa370af68e932b77387bc3a2`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `CallFixupChangeAnalyzer` | `<init>()` | 25?27 | Translated; integration pending |

## Risks, unsupported cases and follow-up

Native execution is unsupported until the required model, command, and scheduler dependencies compile and preserve their complete observable side effects. Preserve original Java numeric/identity/null semantics and platform distinctions documented in the parent dependency ledger. No temporary dependency on the old analyzer context has been introduced. Compile the real target, execute the matched integration PE, then compare complete GTA V entities and semantic scheduling events before declaring completion.

## Compatibility mappings and current gaps

[CallFixupAnalyzer](src/CallFixupAnalyzer.cppm) retains installation order, both compiler/language cache keys, underscore-name fallbacks, global conflict-prefix replacement, original post-add thunk recursion guard, nonreturning call overrides, containing-body fixups, protection, fallout repair, and feedback notification order. [CallFixupChangeAnalyzer](src/CallFixupChangeAnalyzer.cppm) remains a separate registration with the same displayed name, function-modifier category, and one-shot disabled. `SubMonitor` forwards cancellation and HTML-prefixed messages while preserving aggregate progress; null messages concatenate as Java `null`. `CreateFunctionCmd` and `ClearFlowAndRepairCmd` remain required native dependencies; no empty successful replacements are provided. The nonfixed-function identity set uses a unique pointer vector; its iteration only deletes addresses from local sets and does not emit model mutations. Static compiler-cache race behavior needs scheduler review because Java synchronizes the instance method despite static fields; the native instance mutex is meaningful only under the original serial callback contract. The central telemetry stage name/completion text matches the patched oracle; detailed events and actual runtime comparison remain pending.

The source unit now directly imports `analyzers_new.DataUtilities` and `analyzers_new.ClearFlowAndRepairCmd`; the latter's implementation belongs to the structural peer. Its primary model import also needs the complete [`InjectPayloadCallfixup`](../shared/compiler_injections/InjectPayloadCallfixup.cppm) contract so the original dynamic cast and ordered `getTargets()` access compile; root owns that model partition's CMake/facade registration. Concrete cspec target loading belongs to [shared compiler injections](../shared/compiler_injections/README.md), not this analyzer directory. This preserves explicit module dependencies rather than relying on transitive import visibility.
