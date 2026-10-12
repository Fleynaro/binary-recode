# Global DFG Tests

This directory contains contract tests for sparse local graphs, CFG edge identity, SSA values, conservative effects,
late target links, profile-driven partial-register composition, stack-boundary conservatism, byte-addressed memory
fragments, contextual tag filtering, persistence, scale, telemetry, and report output.

- [CMakeLists.txt](CMakeLists.txt) creates global_dfg_tests, links the service and GoogleTest, and supplies generated
  and checked-in report roots.
- [global_dfg_tests.cppm](global_dfg_tests.cppm) covers the portable core contract and service/query behaviors.
  Focused cases cover body-edit target-overlay invalidation, pointer chasing, caller/callee overlap fragments, input
  May/Must transfer, SP-relative stack memory, call-effect barriers, recursive input and preservation-summary
  convergence, nested and compound-negation tag compatibility, dominance/control dependence, and malformed
  persistence rollback. Context cases retain Unknown for disjunctions and compound negations the tag matcher cannot
  solve. The scale case builds more than one million combined operation/value nodes, then queries
  across a separate 128-function/127-call chain; it writes nondeterministic timing/counter data to
  `build/test-reports/global_dfg/MillionNodeIndexedQueries.performance.md`.
- [global_dfg_integration_tests.cppm](global_dfg_integration_tests.cppm) adapts the irreducible-loop and overlapping-
  subregister Low P-code fixtures from the decompiler integration suite and adds a three-function transit case, an
  edge-indexed PHI diamond, and a six-argument Microsoft x64 `__fastcall` call with a floating-point second argument,
  SP-relative caller STOREs, and callee LOADs for its two outgoing stack arguments. It also reports a local Entity discriminator split into Vehicle and Ped field
  reads, plus separate Vehicle/Ped callers guarded by distinct `type` values before calling one shared Entity
  function. The latter deliberately builds and renders only the three local graphs; it does not aggregate caller
  discriminator evidence or infer a class family. Each report test hard-codes a commented C source sketch beside
  its Low P-code fixture so reports can explain the behavior in familiar terms. These sketches are explanatory
  only; graph inputs are rebuilt as portable service fixtures and do not depend on decompiler state or recovered
  type metadata.
- [global_dfg_report_generator.cppm](global_dfg_report_generator.cppm) implements verify_function_report, which
  renders each fixture's commented C source sketch immediately before its Low P-code, plus complete graph data,
  Mermaid CFG/DFG views, call boundaries, guards, and selected resolution traces. Its input-read table links
  entry-origin byte slices to the consuming operation, SSA value, and raw Low P-code operand; its certainty table
  shows fixture aliases with exact byte coordinates and groups adjacent byte facts only when their proof states agree.
  Typed contextual query envelopes show call chains, accumulated caller predicates, local callee guards, definite
  incompatibility counts,
  object-binding certainty, and graph/target revisions. Local DFG diagrams collapse ordinary operation-output
  storage vertices into direct, destination-labeled edges while retaining explicit PHI and register-composition
  vertices.
- [reports/](reports/) stores deterministic Markdown goldens; generated copies are written below the build directory.
- Parent build and module registration are in [../CMakeLists.txt](../CMakeLists.txt). Tests use the existing
  ReCode::Core, ReCode::RuntimeTelemetry, GoogleTest, and ReCode::GlobalDfg dependencies.

Each test and helper documents the contract it verifies and why its assertions protect the graph or query semantics.
The focused suite verifies checked-in reports byte-for-byte. The integration cases extend coverage for multi-edge PHI
identity and cross-function argument provenance; they do not claim to exhaust every ABI or control-flow shape.
