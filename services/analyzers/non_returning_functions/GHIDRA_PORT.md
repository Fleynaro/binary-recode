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
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/FunctionSymbolApplier.java`
  copies `AbstractProcedureStartMsSymbol`'s `ProcedureFlags.doesNotReturn()` value into the imported function.
  The native raw-PDB parser and applicator implementing this input are documented in
  [`../pdb_universal/GHIDRA_PORT.md`](../pdb_universal/GHIDRA_PORT.md).
- `Ghidra/Features/PDB/src/main/java/ghidra/app/util/bin/format/pdb2/pdbreader/symbol/ProcedureFlags.java`
  defines the PDB procedure attributes consumed by the symbol applier.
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
- **Complete for explicit raw-PDB procedure metadata:** a PDB function record with `no_return=true` is authoritative
  even when known-name matching is disabled. The native PDB phase stores that fact and emits a PDB-symbol event;
  this analyzer consumes it to apply `CALL_RETURN` to incoming calls and rebuild their callers before continuing
  target-only propagation. A focused unit test checks the call-flow repair, and a real PDB-backed integration test
  protects the six oracle-marked functions plus the separate returning `__vcrt_getptd` path.
- **Complete for supplied call-fixup rules:** `CallFixupInstallerAnalyzer` records the matched fixup name and its
  supplied fall-through property on the native function. The discovered no-return analyzer skips that function as
  a heuristic evidence target when the call-fixup explicitly falls through. The transitive all-calls-no-return pass
  likewise leaves such an explicitly returning function unchanged.
- **Complete:** post-call fall-through traversal has no arbitrary 256-instruction cap. It follows defined sequential
  instructions until it reaches a same-function modeled code/data/control-flow boundary, and a visited-address set
  prevents malformed cyclic instruction records from looping forever.
- **Partial scheduling adaptation:** when the native event-driven pipeline reaches a missing fall-through instruction
  inside executable memory, it defers that candidate instead of treating the temporary decode gap as no-return
  evidence. A later `code_added` event reruns the analysis against the completed listing. Missing instructions outside
  executable memory remain boundary evidence. Ghidra evaluates a populated listing in its analyzer pass; the native
  rule avoids a false positive observed when the analyzer runs before neighboring code is decoded.
- **Partial scheduling adaptation:** the native analyzer retains the post-call instruction paths that justified its own heuristic no-return flags. On later events it rechecks those witnesses against current call-flow state and invalidates a witness when it crosses a different call that has since become terminal. If too few independent witnesses remain and target-only propagation does not support the flag, the analyzer removes its own no-return mark, clears its `CALL_RETURN` overrides, and rebuilds callers. Calls to the candidate itself are ignored during this replay so an inference cannot invalidate its own evidence. Known-name, external-symbol, and non-fall-through call-fixup decisions remain authoritative. Ghidra normally evaluates a more complete listing; this native replay adapts the same evidence rule to staged decoding while preserving direct `INT3` evidence rather than requiring a reachable `RET`.
- **Complete within the shared reference model:** incoming call references into post-call instructions count as
  suspicious, as do data references when the call has no function owner or the source is earlier in the same calling
  function. P-code `LOAD` and `STORE` relations now retain separate read and write access, duplicate evidence merges to
  read/write, and data relations with unknown access are not used as Java read/write indicators. Data references from
  an unrelated function are ignored, matching `hasInconsistentRefsTo()`'s guard.
- **Partial parity:** `targetOnlyCallsNoReturn()` now walks reachable `Function.simple_blocks` from the candidate entry,
  so a disconnected return instruction no longer suppresses no-return inference. Call and jump edges are evaluated
  against the shared function/external no-return state; the Java `CodeBlock.getFlowType()` details are not all modeled.
- **Runtime optimization, behavior preserved:** transitive target-only propagation now stops at the first fixed-point
  pass that marks no new function. Existing call-flow repairs are performed on the initial pass, while newly inferred
  functions are repaired as they are discovered. This avoids repeating full function-graph scans after the monotonic
  no-return state has stopped changing; it does not change the evidence rules or the maximum propagation depth.
- **Runtime optimization, behavior preserved:** each discovered-analysis invocation groups stable reference-vector
  indices by target before walking post-call fallthrough. The evidence helper now visits only incoming references for
  the current address, in their original order, instead of rescanning the complete reference vector. Indexing happens
  after call repairs, and the evidence walk neither appends nor reorders references while the index is used.
- Focused regression coverage is in [`tests/non_returning_functions_tests.cppm`](tests/non_returning_functions_tests.cppm).
  It checks a real discovered-no-return fixture, a call-fixup rule overriding otherwise sufficient fixture evidence,
  a synthetic `INT3` after 300 one-byte instructions, read/write/unspecified access behavior for an unowned call with a
  post-call data relation, and rejection of an unrelated-function write reference. A direct simple-block regression
  verifies that an unreachable `RET` is ignored and becomes disqualifying when connected; another test verifies a
  missing fall-through instruction in executable memory does not prematurely mark its target, and a multi-call fixture verifies that a later terminal call retracts only stale evidence paths and restores the returning caller. The PDB-backed oracle fixture checks `__vcrt_getptd` at [../tests/analyzer_global_integration_tests.cppm](../tests/analyzer_global_integration_tests.cppm); selected report regeneration checks its RPC-visible range and flag in [../../../runtime/rpc/tests/backend_service_integration_tests.cppm](../../../runtime/rpc/tests/integration/backend_service_integration_tests.cppm). The reference PE fixtures and their Ghidra reports live in
  [`../non_returning_functions_known/tests/data/`](../non_returning_functions_known/tests/data/) and
  [`../non_returning_functions_discovered/tests/data/`](../non_returning_functions_discovered/tests/data/).

## Differences, Limitations, and Risks

- **Partial:** `CallFixupRule::fallthrough` is supplied by the adapter; this module does not resolve the active
  compiler-spec payload or derive `InjectPayload.isFallThru()` from compiler-spec XML itself. A caller must provide
  that value accurately. The native decompiler prototype also does not yet receive this analyzer metadata or execute
  a call-fixup payload as part of the listing model.
- **Partial:** the discovered analyzer currently recognizes textual `INT3`, `UD2`, and `debugbreak` indicators,
  non-executable missing-code/data/function boundaries, incoming calls, and P-code-backed read/write data references.
  Executable addresses with no decoded instruction are recorded as deferred telemetry and are not used as durable
  evidence; this can leave a real no-return target undiscovered if executable bytes remain undecodable for the whole
  analysis run.
  Data references whose producer supplies no access classification are intentionally ignored for this indicator.
  Processor-specific flow collections and finer listing code-unit distinctions remain pending. The native graph walk uses its computed simple blocks but
  does not reproduce every `SimpleBlockModel` flow classification or destination iterator edge case.
- **Partial provider coverage:** explicit no-return metadata is parsed from the raw CodeView PDB procedure flags.
  The DIA-backed PDB projection currently does not expose this flag and cannot provide the same authoritative fact.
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
- Remaining follow-up includes compiler-spec-derived fixup metadata,
  architecture-specific listing indicators, full `SimpleBlockModel` flow/destination parity, and comparison against
  paired Java results.
