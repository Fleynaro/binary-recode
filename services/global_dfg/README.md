# Global Isolated DFG Service

This service builds type-independent, function-local DFG/CFG graphs directly from canonical Low P-code and decoded
instruction flow. It keeps each function graph immutable and separate, then composes calls through versioned target
relations and demand-driven state queries. It does not depend on services/decompiler and does not produce C/C++
source.

## Module map

- [src/README.md](src/README.md) documents the graph builder and service implementation modules.
- [tests/README.md](tests/README.md) documents unit, integration, telemetry, and report verification.
- [CMakeLists.txt](CMakeLists.txt) builds ReCode::GlobalDfg from the C++ module interface files.
- [build.bat](build.bat) selects the root focused global_dfg build mode.
- [../../core/contracts/global_dfg.cppm](../../core/contracts/global_dfg.cppm) defines portable input, graph,
  resolver, context, evidence, and service-interface values.
- [../../todo/global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md](../../todo/global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md)
  is the design basis and acceptance matrix.
- The service depends on ReCode::Core, ReCode::RuntimeTelemetry, and ReCode::Std; no external library is added.

## Behavior and boundaries

GlobalDataFlowService consumes GlobalDfgFunctionInput snapshots. The builder derives stable function-local operation,
value, block, CFG-edge, call-site, memory-access, and sparse input identities. PHIs retain incoming edge slots, and
local inputs are created only after real Low P-code operands demand them. Calls retain opaque state barriers even when
no target is known. Updating call targets changes only the virtual interprocedural relation and its reverse caller
index; it does not rebuild a local graph.

Forward and backward slices retain storage, accumulated guards, and matched call frames in their visited-state keys.
Their result includes typed dependency edges for SSA def-use, PHI inputs, memory contents, call-argument bindings, and
call effects, alongside guarded alternatives and an explicit incomplete reason when a relation cannot be modeled.

Replacing a function graph invalidates every explicit target overlay owned by its previous call boundaries before
publishing the replacement. The call ID can remain stable across a body edit, but target evidence is tied to the old
machine snapshot and must be revalidated against the replacement; direct targets are derived again from the new body.

The implementation uses exact storage-slice equality for register definitions and conservative unknown results for
partial overlaps. Memory resolution follows predecessor paths and retains guarded exact-store candidates, while dynamic
aliases, partial-byte composition, and unknown calls remain explicit uncertainty. Normal calls account for the
configured return-address width when mapping a stack slot; tail transfers do not add another return address. Local
guards, caller contexts, and discriminator evidence preserve uncertainty instead of presenting guesses as exact facts.

## Current precision limits

This service is a standalone first implementation of the design, and several design acceptance gates remain open:

- Partial-register reads are conservative unknowns unless the machine-effect profile supplies an exact write-slice
  rule. The service models explicit preserve-unwritten-bits and zero-extend-high-bits rules, but no architecture
  adapter currently populates a complete register alias map automatically.
- Stack mapping applies the established call return-address shift and follows exact constant `COPY`, `INT_ADD`, and
  `INT_SUB` SP expressions when incoming `PHI` alternatives agree. It does not interpret arbitrary stack-pointer
  arithmetic, path-dependent SP values, stack realignment, or dynamic-SP expressions.
- Memory queries retain exact and guarded whole-value store candidates, but do not implement general points-to alias
  analysis, pointer chasing, or overlapping byte-level memory composition. Exact store matching currently requires an
  absolute `const`-space query address; register/unique pointer expressions remain Unknown until their address SSA
  relation is resolved. Call-output memory queries also remain Unknown because register-preservation profiles do not
  summarize callee `STORE` effects. This can be refined when sound per-callee memory summaries are available.
- Interprocedural summaries are bounded recursive queries, not an SCC fixed-point engine. Return continuations are not
  paired into a context-sensitive cross-return graph.
- Contextual discriminator evidence covers direct caller guards and object bindings, but not complete nested-context
  guard translation, context-specific internal branch filtering, or cyclic-context fixed points. Dominator/post-dominator
  and general control-dependence indexes are also not built.
- Call-target updates publish immutable target revisions under the service lock. Persistent serialization, targeted
  cache invalidation, and a measured million-node benchmark are not included.
- The report integration cases preserve two demanding fixture shapes from the decompiler suite, but they are portable
  hand-authored Low P-code snapshots rather than compiler-generated binary regressions.

These limits are reflected in `Unknown`/residual query results and in the task execution report. Runtime registration,
RPC endpoints, persistence, and worker scheduling remain outside this standalone service task.

## Build and tests

Build and run the focused suite from the repository root with: build.bat global_dfg --test.

The CMake test target is global_dfg_tests; checked-in complete Markdown reports live under tests/reports/. The report
test helper writes generated copies into the build tree and compares their complete text with the repository baselines.
