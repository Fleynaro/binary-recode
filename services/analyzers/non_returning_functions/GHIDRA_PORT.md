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
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java` defines
  `isFallthrough()` as the pure `FALL_THROUGH` reference type; `FlowType.java` separately exposes whether a flow
  merely has a fallthrough edge. This distinction controls which post-call instructions the heuristic may inspect.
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
- **Native late-name scheduling adaptation:** Function ID can rename an already-created function after the early
  memory pass. The known-name phase now subscribes to the dedicated `function_name_changed` event, checks only the
  affected entry, and lazily builds its reference-target index only after a known name actually changes a no-return fact.
  This closes the observed `abort` gap without rescanning every function or rebuilding a multi-million-reference index
  on unrelated name changes. Ghidra's `NoReturnFunctionAnalyzer` scans primary symbols when memory ranges arrive; this
  event adaptation covers native staged naming while keeping the same catalog and caller-repair semantics.
- **Complete for unresolved imported calls:** operand analysis represents indirect IAT calls as external references so
  the known-name pass can repair callers of explicitly listed imports. The discovered heuristic excludes those
  external references as evidence targets. In Java, `FindNoReturnFunctionsAnalyzer.getAllFlows()` only returns a
  direct flow or a read-reference address that resolves to a function; an unresolved IAT slot therefore cannot
  accumulate evidence. The regression fixture and unit test protect this distinction while retaining known-name
  repair for imports.
- **Complete for target-only fallback scope:** Ghidra checks `targetOnlyCallsNoReturn()` only after a call target has
  suspicious post-call evidence but remains below the repeated-caller threshold. The native analyzer now applies the
  fallback to that candidate set rather than scanning every function globally. It skips targets with an explicit
  fall-through call-fixup and reports bounded fallback-check and marking counters.
- **Complete for explicit raw-PDB procedure metadata:** a PDB function record with `no_return=true` is authoritative
  even when known-name matching is disabled. The native PDB phase stores that fact and emits a PDB-symbol event;
  this analyzer consumes it to apply `CALL_RETURN` to incoming calls and rebuild their callers before later evidence
  callbacks. A focused unit test checks the call-flow repair, and a real PDB-backed integration test
  protects the six oracle-marked functions plus the separate returning `__vcrt_getptd` path.
- **Complete for supplied call-fixup rules:** `CallFixupInstallerAnalyzer` records the matched fixup name and its
  supplied fall-through property on the native function. The discovered no-return analyzer skips that function as
  a heuristic evidence target when the call-fixup explicitly falls through. The target-only fallback likewise skips
  an explicitly returning function.
- **Complete for listing boundary ownership:** post-call fall-through traversal has no arbitrary 256-instruction cap.
  It follows defined sequential instructions only while the decoded flow kind is pure fall-through, stopping at the
  next function entry when it equals the current address or lies inside the current code unit. This follows
  `getFunctionAfter()` plus `CodeUnit.contains()` in `checkNonReturningIndicators()`; an address covered by an
  overlapping body whose entry is earlier is not itself a function boundary. A visited-address set prevents malformed
  cyclic instruction records from looping forever. The x86 instruction indicator remains limited to `INT3`, matching
  `checkForX86()` and the Java test.
- **Partial scheduling adaptation:** when the native event-driven pipeline reaches a missing fall-through instruction
  inside executable memory, it defers that candidate instead of treating the temporary decode gap as no-return
  evidence. A later `code_added` event reruns the analysis against the completed listing. Missing instructions outside
  executable memory remain boundary evidence. Ghidra evaluates a populated listing in its analyzer pass; the native
  rule avoids a false positive observed when the analyzer runs before neighboring code is decoded.
- **Partial scheduling adaptation:** the native analyzer retains the post-call instruction paths that justified its own heuristic no-return flags. On later events it rechecks those witnesses against current call-flow state and invalidates a witness when it crosses a different call that has since become terminal. If too few independent witnesses remain and the candidate no longer qualifies for the scoped target-only fallback, the analyzer removes its own no-return mark, clears its `CALL_RETURN` overrides, and rebuilds callers. Calls to the candidate itself are ignored during this replay so an inference cannot invalidate its own evidence. Known-name, external-symbol, and non-fall-through call-fixup decisions remain authoritative. Ghidra normally evaluates a more complete listing; this native replay adapts the same evidence rule to staged decoding while preserving direct `INT3` evidence rather than requiring a reachable `RET`.
- **Complete within the shared reference model:** incoming call references into post-call instructions count as
  suspicious, as do data references when the call has no function owner or the source is earlier in the same calling
  function. P-code `LOAD` and `STORE` relations now retain separate read and write access, duplicate evidence merges to
  read/write, and data relations with unknown access are not used as Java read/write indicators. Data references from
  an unrelated function are ignored, matching `hasInconsistentRefsTo()`'s guard.
- **Partial parity:** `targetOnlyCallsNoReturn()` now walks reachable `Function.simple_blocks` from the candidate entry,
  so a disconnected return instruction no longer suppresses no-return inference. Call and jump edges are evaluated
  against the shared function/external no-return state; the Java `CodeBlock.getFlowType()` details are not all modeled.
- **Parity correction and runtime reduction:** the former global fixed-point scan marked every function whose reachable
  blocks only called known no-return targets, even when no call site targeting that candidate showed suspicious
  post-call behavior. Ghidra's `detectNoReturn()` never makes that global query. Removing the sweep narrows the
  candidate set to the original evidence-driven contract and avoids repeated whole-program graph traversals; later
  native events revisit candidates when new references or flow facts arrive.
- **Runtime optimization, behavior preserved:** each discovered-analysis invocation groups stable reference-vector
  indices by target before walking post-call fallthrough. The evidence helper now visits only incoming references for
  the current address, in their original order, instead of rescanning the complete reference vector. Indexing happens
  after call repairs, and the evidence walk neither appends nor reorders references while the index is used.
- Focused regression coverage is in [`tests/non_returning_functions_tests.cppm`](tests/non_returning_functions_tests.cppm).
  It checks a real discovered-no-return fixture, a call-fixup rule overriding otherwise sufficient fixture evidence,
  a synthetic `INT3` after 300 one-byte instructions, read/write/unspecified access behavior for an unowned call with a
  post-call data relation, rejection of an unrelated-function write reference, below-threshold target-only fallback,
  absence of global wrapper propagation, and call/conditional-flow and trap-mnemonic boundaries. A direct simple-block regression
  verifies that an unreachable `RET` is ignored and becomes disqualifying when connected; another test verifies a
  missing fall-through instruction in executable memory does not prematurely mark its target, and a multi-call fixture verifies that a later terminal call retracts only stale evidence paths and restores the returning caller. The PDB-backed oracle fixture checks `__vcrt_getptd` at [../tests/analyzer_global_integration_tests.cppm](../tests/analyzer_global_integration_tests.cppm); selected report regeneration checks its RPC-visible range and flag in [../../../runtime/rpc/tests/backend_service_integration_tests.cppm](../../../runtime/rpc/tests/backend_service_integration_tests.cppm). The reference PE fixtures and their Ghidra reports live in
  [`../non_returning_functions_known/tests/data/`](../non_returning_functions_known/tests/data/) and
  [`../non_returning_functions_discovered/tests/data/`](../non_returning_functions_discovered/tests/data/).
  `EarlierOverlappingBodyDoesNotCreateNoReturnEvidence` pins the `getFunctionAfter()` rule: an earlier function body
  that overlaps a call fall-through cannot replace the next-function-entry check. `DoesNotInferNoReturnFromIndirectExternalCallEvidence`
  pins the distinction between imported IAT operands and Java flow targets; its standalone Ghidra-generated fixture
  includes three `GetModuleHandleA` calls followed by `INT3` and leaves those unresolved import calls returning.

## Differences, Limitations, and Risks

- **Native execution adaptation:** Java evaluates post-call evidence serially. The native `non_returning_evidence_workers`
  option defaults to one; larger values partition only the read-only evidence walk, retain worker-local findings, and
  merge them in original call-reference order before any context mutation. This preserves the serial witness precedence
  and keeps progress callbacks on the manager thread. A 600-call synthetic regression compares no-return flags, flow
  overrides, and bookmarks between one and two workers. The parallel path remains opt-in pending full GTA5 oracle and
  timing validation.

- **Partial:** `CallFixupRule::fallthrough` is supplied by the adapter; this module does not resolve the active
  compiler-spec payload or derive `InjectPayload.isFallThru()` from compiler-spec XML itself. A caller must provide
  that value accurately. The native decompiler prototype also does not yet receive this analyzer metadata or execute
  a call-fixup payload as part of the listing model.
- **Partial:** the discovered analyzer currently recognizes x86 `INT3`, non-executable missing-code/data/function
  boundaries, incoming calls, and P-code-backed read/write data references.
  Executable addresses with no decoded instruction are recorded as deferred telemetry and are not used as durable
  evidence; this can leave a real no-return target undiscovered if executable bytes remain undecodable for the whole
  analysis run.
  Data references whose producer supplies no access classification are intentionally ignored for this indicator.
  Processor-specific flow collections and finer listing code-unit distinctions remain pending. The native graph walk uses its computed simple blocks but
  does not reproduce every `SimpleBlockModel` flow classification or destination iterator edge case.
- **Modeled distinction:** a `ReferenceKind::external` record is a native operand-level relation to an imported IAT slot,
  not evidence that Ghidra's instruction flow resolves to an external function. The discovered analyzer must not use
  this relation to infer a no-return target; explicit known-name and PDB metadata paths remain authoritative.
- **Partial provider coverage:** explicit no-return metadata is parsed from the raw CodeView PDB procedure flags.
  The DIA-backed PDB projection currently does not expose this flag and cannot provide the same authoritative fact.
- **Partial parity:** the native model checks `pe::Machine::i386` and `amd64` to enable the x86 `INT3` indicator.
  Other processor aliases and the full Java `Processor` identity lookup remain unsupported; architecture-independent
  listing/reference indicators continue to be handled separately.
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
