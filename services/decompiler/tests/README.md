# Decompiler Tests

This directory contains Google Test coverage for the standalone provider frontend and the
ported native engine. [`decompiler_integration_tests.cppm`](decompiler_integration_tests.cppm) uses a deterministic
provider to exercise raw p-code materialization. `Example1StringLengthWorkerWEndToEnd`,
`Example2BsearchEndToEnd`, `Example3TypedChildCallEndToEnd`,
`Example4VectorConstructorIteratorEndToEnd`, `Example5SlotAppendEndToEnd`, and
`Example6MetricSpentOnBankInterestEndToEnd` through `Example11GlobalSlotRegistrationEndToEnd`
use explicit machine-code bytes and run through the compiled Sleigh fixture at
the module-level [`../../sleigh_runtime/specifications/x86-64.sla`](../../sleigh_runtime/specifications/x86-64.sla), then
run the real native flow, SSA, actions, and C printer.
Every report-producing integration test writes one compact English Markdown report and compares it with a checked-in golden. Reports begin with **Overview** and **Exact function bytes**, then use collapsible sections for input symbols/signature/types, paired per-instruction ASM and readable Low P-Code, a Mermaid-only High P-Code SSA graph, and the original Raw Clang markup XML. **Decompiled C** is shown expanded by default. Direct Low P-Code fixtures explicitly state that machine bytes and decoded ASM do not apply. Generated reports are written as `build/test-reports/decompiler_examples/<test-name>.md`; checked-in baselines are kept individually under [`reports/decompiler_examples`](reports/decompiler_examples). A focused Google Test filter compares each selected report independently.

The `DecompilerLowPcode` cases in [`decompiler_integration_tests.cppm`](decompiler_integration_tests.cppm) pass hand-authored `recode::core::low_pcode` operations through `ScriptedPcodeProvider` directly to the decompiler, without constructing a `SleighPcodeProvider`. They cover typed arithmetic and memory, provider-assigned stack structures, a stack array whose signed element type must cast an indexed `STORE`, wide stack/register locals, isolated unique-space locals whose selected integer type must retain pointer casts at `LOAD` uses, and the default-off/opt-in C++ printer mode. String fixtures verify literal rendering and that an untyped selected string returned by an undefined function recovers a `char *` return type. That C++ case checks a required `void*` conversion, an unrelated object-pointer conversion through `void*`, and the legal reverse conversion that must stay uncast. The array and mapped unique-local regressions check complete C output with `report::verify_function_report`; their reports are [`DirectLowPcodeTypedStackArrayIndexedStore.md`](reports/decompiler_examples/DirectLowPcodeTypedStackArrayIndexedStore.md) and [`DirectLowPcodeMappedUniquePointerLocalCastUses.md`](reports/decompiler_examples/DirectLowPcodeMappedUniquePointerLocalCastUses.md). These reports preserve direct Low P-Code inputs and make the Sleigh bypass explicit.

`DecompilerFrontend.RedecompilesFromCachedHighPcodeAfterParameterTypeChange` builds a root function and a separately defined helper, then exercises loops, conditions, global memory, struct-field loads/stores, and a call with two arguments. It performs a complete native decompilation, changes one explicitly stored parameter from opaque `void *` to `CacheWidget *` at the same width, and renders C twice from the original High-Pcode handle. It serializes the untouched graph to a temporary file, destroys the producing `Decompiler`, reloads those bytes, then imports the JSON into a fresh instance and renders C again. Complete C goldens compare the full source for the original, both direct cached renders, and the JSON-backed render; typed renderings require `item->value` and `item->mode`. The serialized DTO explicitly contains distinct `BRANCH` and `CBRANCH` enum names because both display as `goto`; provider-read and span assertions prove all three reuse paths skip decoding and raw-flow analysis. The JSON stores the graph DTO but omits the human-readable native diagnostic listing because it may contain process-local pointers. The portable graph digest rejects JSON corruption, and absence checks ensure session IDs and pointer diagnostics are not embedded in the persisted payload. Malformed JSON and unsupported schema versions are rejected by the public importer.

`DecompilerTelemetry` uses a shared warning-parity assertion over generated C comments, required WARN logs, typed `decompiler.diagnostic` span events, function/address identity, stable codes, and reconciled output/render counts. Its deterministic fixtures cover out-of-bounds flow, configured instruction-limit truncation, an unimplemented instruction, a bad instruction reached during native flow, and the C printer's cast-suppression warning. A separate indirect-branch fixture checks that failed jump-table recovery retains a bounded mode and reason on its stage span. The service-provider fixtures also verify a missing memory contract emits one ERROR on a failed request span, invalid architecture setup produces a failed listing fallback with distinct request and initialization span outcomes, callback rejection records a failed completion span and one required ERROR, and cancellation at publication returns a cancelled result without invoking the callback. In-memory telemetry capture buffers are propagated with the queued test context so these assertions observe worker-thread records after the task joins.

`DecompilerTelemetry.StageSpansExposeFunctionComplexity` runs a straight-line function with provenance enabled and captures finished spans in memory. It checks pre/post-structure graph stages, type-summary attributes, p-code operation-count profiles, and timed native/render/materialization boundaries without asserting unstable duration thresholds.

[`decompiler_report_generator.cppm`](decompiler_report_generator.cppm) owns the deterministic report renderer, provider-input projection, basic-block construction, P-Code graph, Markdown normalization, and per-test golden comparison.

[`decompiler_test_support.cppm`](decompiler_test_support.cppm) contains the shared test-only
infrastructure: table/callback metadata providers, deterministic p-code providers, architecture
and Sleigh-context factories, compact metadata bricks (`MetadataBuilder`, storage/parameter/local
builders, and type factories), embedded/scripted fixture runners, and semantic result assertions.
Non-report unit scenarios keep fixture-specific expected values and assertions next to their owning
tests. The requested refactoring scope and preservation rules are recorded in
[`REFACTOR_PLAN.md`](REFACTOR_PLAN.md).

[`native_funcproto_tests.cppm`](native_funcproto_tests.cppm) independently initializes a Toy-like
native `Architecture`, decodes the three compiler-spec models used by
[`Ghidra/Features/Decompiler/src/decompile/unittests/testfuncproto.cc`](../../../../Ghidra/Features/Decompiler/src/decompile/unittests/testfuncproto.cc),
and drives the real `recode.decompiler.grammar`, `ProtoModel`, and `ParamActive` algorithms.
Its table-driven cases preserve the original storage-assignment and input-recovery scenarios
without depending on the legacy test harness.

[`native_paramstore_tests.cppm`](native_paramstore_tests.cppm) ports
`Ghidra/Features/Decompiler/src/decompile/unittests/testparamstore.cc` without its XML
capability or test harness. It supplies processor spaces and register aliases through a
provider translator, loads the module-local compiler-spec fixtures from
[`data/compiler_specs`](data/compiler_specs), and invokes the exported
`ghidra::parse_C`, `ghidra::parse_protopieces`, and `ghidra::ProtoModel::assignParameterStorage`
algorithms directly. The x64, PPC64 big-endian, MIPS32 big-endian, and AArch64 cases are
kept as exact storage assertions; endian-aware subregister justification and architecture-
specific joins are not skipped or weakened.

[`decompiler_architecture_tests.cppm`](decompiler_architecture_tests.cppm) adds a focused
provider-boundary inventory for MIPS32, ARM32, AArch64, PPC32, 68000, 8051, Toy, and x86-32.
It constructs every `ArchitectureDescription` without external files and decodes the real SLA
fixtures stored in [`../../sleigh_runtime/specifications`](../../sleigh_runtime/specifications).
The selected source mappings are recorded in
[`../../sleigh_runtime/specifications/README.md`](../../sleigh_runtime/specifications/README.md).

The x86-64 end-to-end regressions in [`decompiler_integration_tests.cppm`](decompiler_integration_tests.cppm) verify that a
`__fastcall` third parameter is bound to the `R8` register at offset `0x80`, mixed integer/floating
arguments use positional GP/XMM slots, and the fifth integer argument starts in stack storage at
offset 40. They also check that small-aggregate hidden-return rules apply to fastcall but not
`__thiscall`, Windows `wchar_t` is two bytes, and the default model reports `__fastcall` without
printing an explicit token. ParamID checks retain measured native float type/storage; the suite also
verifies readable `in_R8` fallback names and that all Windows x64 calling-convention choices exposed
by the prototype editor resolve without an unknown-model warning.

The target is registered by [`CMakeLists.txt`](CMakeLists.txt) and is invoked from the parent
feature build.

The additional native ports are split by responsibility: [`native_scalar_tests.cppm`](native_scalar_tests.cppm)
covers `testmultiprec.cc` and `testfloatemu.cc`; [`native_marshal_tests.cppm`](native_marshal_tests.cppm)
covers `testmarshal.cc`; [`native_circlerange_tests.cppm`](native_circlerange_tests.cppm) covers
`testcirclerange.cc`; and [`native_type_tests.cppm`](native_type_tests.cppm) covers `testtypes.cc`.
The shared decompiler target also includes [`decompiler_datatests.cppm`](decompiler_datatests.cppm),
which uses embedded x86-64 bytes and the real `Decompiler`, `SleighPcodeProvider`, SSA, and C printer.
Its focused provider-metadata cases additionally exercise recursive structure fields and fixed arrays,
overlapping unions, named enum constants, packed bitfields, provider volatile ranges, counted-loop
restructuring, and ordered aggregate storage. The aggregate cases cover `concatsplit.xml`,
`piecestruct.xml`, `multiret.xml`, `stackreturn.xml`, and `mixfloatint.xml` through real x86 Sleigh
decoding and the native join, call, SSA, and C-printer algorithms. The volatile case uses the production
`MemoryProvider::volatile_ranges()` contract and keeps an unused LOAD alive as required by the native
side-effect model.

`PortedLongDoubleFloat10CoreBehavior` runs the original x86 `writeLongDouble` bytes through Sleigh and
the native Decompiler, checks real `float10` Varnodes and `FLOAT_ADD`, and validates the mapped IEEE
double constant with `FloatFormat`. `PortedDisplayFormatForcedIntegerConstants` runs the original global
stores and checks native dynamic one-byte hex plus four-byte octal and binary output. The long-double
manifest entry intentionally records core coverage only; all 15 original `stringmatch` cases remain
unresolved because their full function/data/ABI setup is not yet represented by the provider boundary.

[`metadata_provider_tests.cppm`](metadata_provider_tests.cppm) drives the same native pipeline with a
provider-only p-code body. It verifies recursive typedef, array, structure, union, enum, and bitfield
materialization, a namespaced address-tied data symbol with a forced hexadecimal display format, and
an offcut load through that mapped data object.

[`decompiler_service_provider_tests.cppm`](decompiler_service_provider_tests.cppm) checks the production
`QueryPrototypeProvider` adapter directly. It verifies root-signature behavior without requiring a project query,
ordered split parameter and return storage, scalar parameter storage, calling convention, no-return, inline and
variadic and indirect-storage flags, and an explicit miss for a different function address; a native datatest verifies that the indirect-storage flag reaches native parameter modeling. The shared `decompiler_tests` target links
[`ReCode::DecompilerService`](../CMakeLists.txt) for this service-boundary coverage. It also links
[`ReCode::Runtime`](../../runtime/CMakeLists.txt) so a live software-model projection can verify that one
decompilation reuses a single pinned query while its symbol and type providers run.

The same provider adapter tests prove that an indirect unconditional jump resolves only when its `BRANCHIND` operand
matches a project symbol classified as an imported external. They also verify `CALLIND <- COPY(IAT slot)` matching
and prefer a matching persisted `call_return` reference; the terminal-call fallback requires an already no-return
function and the imported call to be its final instruction. The embedded
native datatest checks the imported API name, the wrapper's argument list, and the returned call value. The RPC
integration case regenerates PE IAT wrapper reports and the selected `shutdown_engine` and
`exit_or_terminate_process` reports through `function/reports/generate`; it checks PDB prototypes, named imported calls,
argument forwarding, result propagation, and absence of unresolved-indirect-jump or false out-of-bounds warnings.

[`provider_contract_tests.cppm`](provider_contract_tests.cppm) covers production-boundary regressions:
fixed p-code arity is rejected before native operand indexing, and a non-default address space survives
the backward-compatible `MemoryProvider` API and `ProviderLoadImage` path.

[`provenance_mapping_tests.cppm`](provenance_mapping_tests.cppm) checks the exact bidirectional Clang/p-code/ASM
provenance and the separate debugger line-coverage map. The global read-modify-write fixture confirms that an
optimized-away `MOV` is recovered through its raw global storage operand, while `PUSH`/`POP` remain coverage-only
associations and do not mutate exact native operation provenance. A one-instruction void-function case also checks that a
minimal function still receives a source anchor when statement markup is absent.

`decompiler_datatests.cppm` contains the executable category ports and a manifest of all 89 original
XML datatests. The manifest records the remaining cases that require legacy XML commands, non-x86
processor contexts, injection/override commands, or database-backed global mappings; aggregate fields,
arrays, unions, bitfields, enums, volatile ranges, ordered ABI pieces, and control flow now have focused
embedded-provider coverage where the public boundary can express their semantics. No original XML
fixture or legacy test runner is loaded at runtime.

The compiled SLA files are binary artifacts and are marked `binary` in the repository root
`.gitattributes`; this prevents Windows line-ending conversion from corrupting zlib streams. The
fixture paths are resolved relative to the CTest working directory configured in [`../CMakeLists.txt`](../CMakeLists.txt).
The feature-level build configuration is defined by [`../../CMakeLists.txt`](../../CMakeLists.txt), while the
Google Test dependency comes from [`../../../vcpkg.json`](../../../vcpkg.json).

The focused string ports in `decompiler_datatests.cppm` cover the narrow and UTF-16 heap-store
patterns from `heapstring.xml` cases #1 and #6, plus the narrow and native UTF-32 stack-array
patterns from `stackstring.xml` cases #2 and #6. Each case feeds compact x86-64 bytes through
`SleighPcodeProvider` and checks the real `StringManager`/`HeapSequence` result, including
`builtin_strncpy`, `builtin_memcpy`, or `builtin_wcsncpy`, the recovered literal, and its count.

[`provider_contract_tests.cppm`](provider_contract_tests.cppm) also verifies that a candidate
with two disjoint body intervals is decoded only at its recorded instruction starts. The test
asserts both the native instruction snapshot and every provider request, so an accidental decode
from the gap fails even if native flow recovery later discards that instruction.
`FollowsBranchesBetweenDisjointBodyRangesWithoutDecodingGap` additionally proves that one native
branch can reach the second owned interval without an out-of-bounds warning, while no provider read
is issued for the intervening gap.

`Example2BsearchEndToEnd` checks the transformed native High CFG, paired edge slots, and each
`MULTIEQUAL` operand's predecessor against the captured graph edges. Its complete Markdown golden
reports this High CFG separately from the decoded machine CFG and lists phi input ordinals with
their predecessor edge slots. This guards against reconstructing SSA routes from display order or
conflating decoded and optimized block identities. The same native case verifies that CBRANCH edges
retain their exact condition Varnode, Ghidra true-output classification, Boolean-flip flag, and
fall-through flag while tolerating terminators omitted from the alive PcodeOp stream.

The decompiler integration tests also capture the returned indirect-branch recovery mode and recovered case count from a synthetic switch. This keeps the branch-level telemetry contract covered with a real native recovery path. The no-return call fixture also checks a bounded DEBUG flow-decision event with its stable category.

Focused stage-span coverage avoids timing thresholds and checks straight-line complexity, switch recovery, an irreducible three-entry state machine, a hidden-return/type-heavy call graph, and a real ARM32 function decoded through `ARM8_le.sla`. Each shape asserts stage presence or count consistency so regressions remain deterministic across machines.

[`BodylessFunctionProducesCompileOnlySourceFallback`](decompiler_service_provider_tests.cppm) verifies that a local imported function with no body ranges returns an explicitly labeled empty source body plus an `unsupported` diagnostic. The fallback exists for complete source publication and is not semantic decompilation.
