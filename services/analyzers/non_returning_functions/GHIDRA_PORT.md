# Ghidra Port Evidence

This document records the native port status for the early known-name analyzer and the discovered no-return
analyzer. The focused implementation is in [`src/non_returning_functions.cppm`](src/non_returning_functions.cppm),
the test target is registered in [`CMakeLists.txt`](CMakeLists.txt), and the module wrapper is
[`build.bat`](build.bat). Behavior tests are in [`tests/non_returning_functions_tests.cppm`](tests/non_returning_functions_tests.cppm).
The shared function and call-fixup state is defined in
[`../shared/src/analyzer_types.cppm`](../shared/src/analyzer_types.cppm) and
[`../shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm). The supplying adapter is
[`../call_fixup_installer/src/call_fixup_installer.cppm`](../call_fixup_installer/src/call_fixup_installer.cppm).

## Original Sources Studied

Paths below are relative to `GHIDRA_SOURCE_DIR`.

- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/FindNoReturnFunctionsAnalyzer.java`
  supplies `added()`, `detectNoReturn()`, `checkNonReturningIndicators()`,
  `hasCallFixupWithFallThrough()`, `targetOnlyCallsNoReturn()`, and caller-body repair. In particular,
  `detectNoReturn()` skips target candidates whose resolved call-fixup payload explicitly falls through,
  and the indicator check walks the listing fall-through chain without a fixed instruction-count limit.
- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/NoReturnFunctionAnalyzer.java`
  supplies known no-return name loading and application.
- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java`
  supplies the call-fixup matching and flow-repair contract.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/FunctionPrototype.java`
  derives no-return injection state from whether a resolved payload falls through.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/InjectPayload.java`
  defines `isFallThru()`, and `InjectPayloadSleigh.java` computes that property from the final p-code op.

## Transferred Behavior

- **Complete within this module's current value-model scope:** known exported, COFF, and imported no-return names
  are normalized against the configured no-return set; discovered state uses the configurable independent-caller
  threshold; recognized evidence marks the target, applies `CALL_RETURN` to incoming call references, and rebuilds
  affected caller bodies.
- **Complete for supplied call-fixup rules:** `CallFixupInstallerAnalyzer` records the matched fixup name and its
  supplied fall-through property on the native function. The discovered no-return analyzer skips that function as
  a heuristic evidence target when the call-fixup explicitly falls through. The transitive all-calls-no-return pass
  likewise leaves such an explicitly returning function unchanged.
- **Complete:** post-call fall-through traversal has no arbitrary 256-instruction cap. It follows defined sequential
  instructions until it reaches a same-function modeled code/data/control-flow boundary, and a visited-address set
  prevents malformed cyclic instruction records from looping forever.
- Focused regression coverage is in [`tests/non_returning_functions_tests.cppm`](tests/non_returning_functions_tests.cppm).
  It checks a real discovered-no-return fixture, a call-fixup rule overriding otherwise sufficient fixture evidence,
  and a synthetic `INT3` after 300 one-byte instructions. The reference PE fixtures and their Ghidra reports live in
  [`../non_returning_functions_known/tests/data/`](../non_returning_functions_known/tests/data/) and
  [`../non_returning_functions_discovered/tests/data/`](../non_returning_functions_discovered/tests/data/).

## Differences, Limitations, and Risks

- **Partial:** `CallFixupRule::fallthrough` is supplied by the adapter; this module does not resolve the active
  compiler-spec payload or derive `InjectPayload.isFallThru()` from compiler-spec XML itself. A caller must provide
  that value accurately. The native decompiler prototype also does not yet receive this analyzer metadata or execute
  a call-fixup payload as part of the listing model.
- **Partial:** the discovered analyzer currently recognizes textual `INT3`, `UD2`, and `debugbreak` indicators and
  coarse missing-code, data, and function-boundary conditions. Ghidra also checks finer listing code units,
  inconsistent reference classes, same-function data references, processor-specific behavior, and flow collections.
  The native analyzer does not yet preserve all those Java-side distinctions, and `targetOnlyCallsNoReturn()` uses
  the native function instruction set rather than Ghidra `SimpleBlockModel` traversal.
- **Behavioral difference:** `UD2` and `debugbreak` text are accepted by the native helper across its currently
  modeled processors, while the inspected Java indicator path has explicit x86 `INT3` handling and additional
  architecture-independent listing/reference indicators. Exact architecture-aware parity remains pending.
- **Not transferred:** Ghidra's reason-list lifecycle and location-specific diagnostics are not represented as native
  analyzer output. The native analyzer stores function flags, bookmarks, references, and body changes only.
- **Risk:** incorrect upstream `fallthrough` metadata can suppress a valid no-return inference. Validate the adapter
  against the selected compiler-spec payload before enabling it for broader processor coverage.

## Validation and Follow-up

- The focused CTest target is `analyzer_non_returning_functions_tests`; run it through
  `cmd /c build.bat non_returning_functions --test`.
- C++ formatting and static analysis use the repository wrappers documented in
  [`../../../AGENTS.md`](../../../AGENTS.md); the normal focused build is also described in
  [`../../../README.md`](../../../README.md).
- Remaining follow-up includes compiler-spec-derived fixup metadata, full Ghidra indicator/reference rules,
  architecture-specific behavior, exact `SimpleBlockModel` traversal, and comparison against paired Java results.
