# Global Isolated DFG Service

This service builds type-independent, function-local DFG/CFG graphs directly from canonical Low P-code and decoded
instruction flow. It keeps each function graph immutable and separate, then composes calls through versioned target
relations and demand-driven state queries. It does not depend on services/decompiler and does not produce C/C++
source.

## Module map

- [GLOBAL_DFG_GUIDE.md](GLOBAL_DFG_GUIDE.md) explains local graph isolation, cross-function resolution, traversal,
  query semantics, service API usage, examples, and precision boundaries.
- [src/README.md](src/README.md) documents the graph builder and service implementation modules.
- [tests/README.md](tests/README.md) documents unit, integration, telemetry, and report verification.
- [CLASS_RECOVERY.md](CLASS_RECOVERY.md) explains the current class-like layout recovery flow, evidence model,
  discriminator handling, nested pointers, limits, and generated reports.
- [CMakeLists.txt](CMakeLists.txt) builds ReCode::GlobalDfg from the C++ module interface files.
- [src/global_dfg_snapshot_codec.cppm](src/global_dfg_snapshot_codec.cppm) implements the versioned, deterministic
  portable JSON snapshot format used to rebuild graphs without persisting derived node IDs or native pointers.
- [tests/reports/](tests/reports/) stores reviewed Markdown snapshots in semantic subdirectories such as `simd/`,
  `bitfields/`, `abi/`, `memory/`, `interprocedural/`, `class_recovery/`, and `control_flow/`.
- [build.bat](build.bat) selects the root focused global_dfg build mode.
- [../../core/contracts/global_dfg.cppm](../../core/contracts/global_dfg.cppm) defines portable input, graph,
  resolver, context, evidence, and service-interface values.
- [../../core/contracts/global_dfg_class_recovery.cppm](../../core/contracts/global_dfg_class_recovery.cppm) defines
  type-neutral recovery candidates, field evidence, recovered layouts, and bounded-uncertainty results.
- [../../todo/global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md](../../todo/global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md)
  is the design basis and acceptance matrix.
- The service depends on ReCode::Core, ReCode::RuntimeTelemetry, ReCode::Std, and the existing vcpkg
  `nlohmann-json` package for portable snapshot JSON.

## Behavior and boundaries

GlobalDataFlowService consumes GlobalDfgFunctionInput snapshots. The builder derives stable function-local operation,
value, block, CFG-edge, call-site, memory-access, and sparse input identities. PHIs retain incoming edge slots, and
local inputs are created only after real Low P-code operands demand them. Calls retain opaque state barriers even when
no target is known. Updating call targets changes only the virtual interprocedural relation and its reverse caller
index; it does not rebuild a local graph. External analysis can publish candidates either by stable call-site ID or
by the owning function and exact transfer instruction address, supplying one or more callee entry addresses without
constructing FunctionKey values. Address candidates remain attached before their bodies are built; unresolved body
or residual-target uncertainty stays explicit until graph publication resolves it. A terminal BRANCHIND with no
recovered local successors has a tail-transfer boundary for this same late target discovery, while a jump table with
explicit local successors stays local control flow.

Calling-convention interpretation is optional and belongs to the service contract, not the decompiler. A client may
set `GlobalDfgServiceOptions::default_calling_convention_profile` for every function built by one service instance or
set `GlobalDfgFunctionInput::calling_convention_profile` for a single function; the function-level value wins. The
Windows x64 factory resolves RCX/RDX/R8/R9 and XMM0-XMM3 scalar floating-point argument alternatives, RAX/XMM0
scalar/vector return locations, and passes 16-byte vector arguments indirectly under the default ABI. It also defines
the 32-byte shadow area, the first entry-RSP stack argument at `0x28`, and the preserved GP plus XMM6-XMM15 ranges through a provider-supplied
register resolver. With a target profile, call-input queries do not bind unrelated register reads as formal
arguments, and call-output queries do not advertise volatile non-return registers as results. A query remains
explicitly Unknown when Low P-code reads such an unassigned location. Incoming stack slices at or above the first
argument boundary remain eligible, including byte subranges; the return-address and shadow-space region is excluded.
Functions with no profile keep the previous broad boundary behavior. Profiles are captured on immutable graph
revisions and in portable snapshots so resolution and reload do not depend on later process configuration changes.
Build spans record the effective profile identity, while call-boundary spans and structured debug records identify
when an input or result was excluded by its convention.

`backward_value_flow` and `forward_value_flow` add an explicit bit-range view over the canonical operation/value graph.
The queries automatically cross modeled COPY/CAST, SUBPIECE, PIECE, integer extensions, masks, shifts, PHIs, register
compositions, arithmetic, resolved memory fragments, and matched call argument/return boundaries. Original P-code
stays in the graph and each compact route retains operation and memory witnesses, source/destination bit intervals,
guards, call-site paths, and precision. Exact identity and extraction/composition relations mean bit equality;
`computed_dependency` means influence only and is never rendered as a copy. Equal-width resolver-proven call effects
preserve selected bits; unsupported opcode behavior, missing byte order, unequal-width call effects, or an unresolved
memory boundary is returned as explicit unresolved flow and marks the result incomplete. Function inputs may carry
`memory_big_endian` so an address-ordered fragment can be projected onto scalar bit coordinates; absence stays
conservative. Query spans record range counts, transitions by precision, and frontier reasons.

Forward and backward slices retain storage, accumulated guards, and matched call frames in their visited-state keys.
Their result includes typed dependency edges for SSA def-use, PHI inputs, memory contents, call-argument bindings, and
call effects, alongside guarded alternatives and an explicit incomplete reason when a relation cannot be modeled.
Transit-only register or stack entry storage stays virtual while the slice crosses a function; the returned path uses
the relevant call operation as a concrete relay, and the public node list remains closed over every returned edge
endpoint.

Effective input-use summaries visit the installed call graph with a finite monotone worklist. A revisited function
does not create a new existential may-use fact, while missing bodies, residual targets, incomplete CFGs, and budgets
remain `Unknown`. Register-preservation summaries use a finite descending worklist over reachable call targets, so
recursive components without a clobber converge to preservation while one clobber invalidates its callers; completed
facts use a bounded cache keyed by the transitive graph and target revision closure. Value-specific return and memory
effect queries still use bounded recursive expansion rather than a general register-value/MemorySSA summary lattice.
For a requested non-preserved register, call-output resolution inspects the callee's modeled exit states and can
return a nested call's concrete value even when a transit function has no local read or copy of that register; its
slice path uses the transit CALL operation instead of inventing an SSA definition. Unwritten or uncertain exit paths
remain explicit unknown alternatives.
Context searches map object storage through each caller, conjoin path guards,
filter definite same-field equality/inequality contradictions, and retain `Unknown` when predicates or bindings are
unsupported. This tag matcher currently recognizes rendered constant `==` and `!=` comparisons on one normalized
object field; unsupported disjunctions and compound negations remain Unknown instead of being split into independent
facts. It does not implement a general predicate DAG or SMT solving.

Replacing a function graph invalidates every explicit target overlay owned by its previous call boundaries before
publishing the replacement. Call-site IDs include their owning graph revision, so stale call handles are rejected
after a body edit; direct targets are derived again from the new body.

The implementation uses exact storage-slice equality for register definitions and conservative unknown results for
partial overlaps. Memory resolution follows compact per-access predecessor links, retains guarded store candidates,
resolves constant pointer chains, and can represent byte-addressed fragments from overlapping local or known-callee
writes. Fragment composition is restricted to bounded straight-line stores with exact absolute addresses; dynamic
aliases, path-dependent writes, endian-ambiguous scalar reconstruction, and unknown calls remain explicit uncertainty.
Normal calls account for the configured return-address width when mapping a stack slot; tail transfers do not add
another return address. Local guards, caller contexts, and discriminator evidence preserve uncertainty instead of
presenting guesses as exact facts.

Backward and forward slices also use an interval index over reachable constant-address LOADs and STOREs from all
installed function graphs. Overlapping accesses connect through a shared global-memory vertex whose address range is
the transitive overlap component; each STORE-to-vertex or vertex-to-LOAD edge retains its exact intersecting bytes.
Consumers can start a slice directly at a `GlobalDfgGlobalMemoryLocation` and walk backward into writers or forward
into readers. Because function execution order is not inferred, these routes remain `May` and retain a
`global_memory_order_unknown` partial frontier. Known direct caller/callee pairs keep their existing matched
call-effect handling, and incomplete CFGs conservatively retain unproven blocks. This supports direct globals and
fixed absolute memory locations, but does not claim alias coverage for symbolic pointers, dynamic addresses, or
arbitrary interprocedural MemorySSA.

`GlobalDfgClassRecoveryAnalyzer` consumes immutable local graphs and interprocedural discriminator queries to recover
generic byte-range layouts from pointer-based LOAD/STORE evidence. It follows bounded pointer chains, constant field
displacements, and scaled array indexes; it separates exact tag variants, links nested targets when their pointer path
and field shape agree across candidate families, and preserves provenance and partial reasons. The analyzer accepts
opaque family keys and never reads source declarations, symbols, or decompiler types. Its integration fixture
compares every recovered range with an independent source-model oracle and emits both a class-focused report and the
ordinary DFG/CFG report.

The local graph also contains indexed dominators, terminating-path post-dominators, dominance frontiers, and
edge-specific control dependencies. A loop or incomplete CFG marks post-dominance incomplete rather than treating
diverging paths as normal exits. The scale test builds more than one million combined operation/value nodes in one
function, then installs a second 128-function/127-call chain and measures an indexed effective-input query across it.
Machine-dependent timings, state counts, and memory measurements stay in the build tree outside deterministic goldens.

`save_portable_snapshot` and `load_portable_snapshot` serialize the canonical function inputs and call-target overlays
as schema-versioned JSON. Loading validates and rebuilds into temporary state, then atomically replaces service
indexes; malformed input leaves the published service state intact. The codec preserves optional data byte order so
the same byte-fragment projection is obtained after reload. The codec is a standalone persistence boundary, not
runtime storage integration.

## Current precision limits

This service implements the scoped acceptance gates below; broader binary-lifting requirements remain open:

- Partial-register reads are conservative unknowns unless the machine-effect profile supplies an exact write-slice
  rule. The service models explicit preserve-unwritten-bits and zero-extend-high-bits rules, but no architecture
  adapter currently populates a complete register alias map automatically.
- Stack mapping applies the established call return-address shift and follows exact constant `COPY`, `INT_ADD`, and
  `INT_SUB` SP expressions when incoming `PHI` alternatives agree. It does not interpret arbitrary stack-pointer
  arithmetic, path-dependent SP values, stack realignment, or dynamic-SP expressions.
- Memory queries do not implement general points-to/alias analysis, symbolic range disambiguation, or arbitrary
  interprocedural MemorySSA. Exact pointer chasing follows a bounded, acyclic subset of constant `COPY`/integer
  arithmetic. Partial byte-fragment-to-scalar mapping requires an explicit data byte order; unknown order produces a
  dotted unresolved route. Dynamic selector mappings remain conservative, and unequal-width call-effect ranges
  without a reviewed ABI bit map remain unresolved rather than exact.
- Effective input-use and register-preservation summaries have finite worklists and revision-keyed caches. A shared
  SCC domain for value-specific register outputs and MemorySSA is still absent, so recursive value/effect queries
  return explicit Unknown at their depth/cycle boundary. Backward and forward slices pair call frames, but this is not
  a universal matched-return engine for every query family.
- Context search traverses nested caller chains and filters the tested equality/inequality tag cases. It does not solve
  general Boolean formulas, prove arbitrary memory stability, or compute cyclic contexts to a symbolic fixed point.
- Snapshot reload and a one-million combined-node query benchmark are covered. The benchmark also exercises a
  128-function/127-call chain, but it remains a synthetic focused fixture rather than a broad binary corpus; concurrent
  publication throughput is not measured.
- The report integration cases preserve two demanding fixture shapes from the decompiler suite, but they are portable
  hand-authored Low P-code snapshots rather than compiler-generated binary regressions.

These limits are reflected in `Unknown`/residual query results and in the task execution report. Runtime registration,
RPC endpoints, architecture adapters, compiled-binary corpora, and worker scheduling remain outside this standalone
service task.

## Build and tests

Build and run the focused suite from the repository root with: build.bat global_dfg --test.

The CMake test target is global_dfg_tests; checked-in complete Markdown reports live under semantic subdirectories of
tests/reports/. The report test helper writes generated copies into matching categorized paths in the build tree and
compares their complete text with the repository baselines.
The [class recovery integration](tests/class_recovery_integration_tests.cppm) validates two discriminator
hierarchies, shared nested-pointer structure, untagged layouts, an indexed array, a Win64 fifth stack pointer,
transitive parameters and returns, and bounded implicit recursion.
