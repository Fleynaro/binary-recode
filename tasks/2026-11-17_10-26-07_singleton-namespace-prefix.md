# Prevent Single-Entity Namespace Prefixes

## Task Statement

Investigate and fix a namespace inference result shown in the user's screenshot: `tag::PROPVARIANT::u_0` contains only one type, while the type name still begins with `u_0` (`u_0_s_0_u_8`). The inference should not create a child namespace for a one-entity prefix group; if such a namespace is retained because the grouping is valid, the prefix must be removed from the entity name consistently. Trace the source of the mismatch, add regression coverage, and validate the corrected migration output.

The screenshot shows five type search results: `tag::CAPROPVARIANT`, `tag::PROPVARIANT_`, `tag::PROPVARIANT::u_0_`, `tag::PROPVARIANT::u_0_s_0`, and `tag::PROPVARIANT::u_0::u_0_s_0_u_8`; the last result is in a `u_0` directory and reports 73 fields. The user's concern is that one type does not justify a new `u_0` namespace and that `u_0` remains in its name.

## Execution Timeline

- 2026-11-17 10:26 UTC — Started the goal in the existing paired worktree, checked the current staged work from the prior namespace task, and began tracing candidate collection and application paths.
- 2026-11-17 — Queried the active migration RPC instance for `tag::PROPVARIANT`; confirmed the anomalous namespace and fetched the affected type's stored name, namespace, and field count.
- 2026-11-17 — Followed the GZF extraction path and found that the raw category is an ordinal category such as `PROPVARIANT_u_0`; prefix inference first consumes the flattened `tagVARIANT` prefix, leaving the ordinal component in the transformed namespace.
- 2026-11-17 — Added shared inference normalization and regression tests for inference, real GZF extraction, and PDB type import. Corrected an initial test lookup that assumed an unqualified PDB type hash.
- 2026-11-17 11:11 UTC — Re-ran the targeted core, GZF, and PDB validations and performed the final whitespace/debug-marker audit.

## Implementation Details

- In [`core/domain/entity_namespace_inference.cppm`](../core/domain/entity_namespace_inference.cppm), added removal of a final namespace component while keeping the builder's component count and overflow representation consistent. After common-prefix inference, the shared entity path detects a Ghidra ordinal namespace component (`u_N`, `s_N`, or `e_N`) repeated at the start of the remaining entity name, removes that redundant scope component, and strips the matching name prefix. This common path covers types, functions, and globals; it does not use structure fields as evidence.
- Added [`core/tests/domain_tests.cppm`](../core/tests/domain_tests.cppm) coverage for a one-entity ordinal scope, flattened names after inferred-prefix removal, function naming, and preserving a nonempty name when stripping would remove the entire name.
- Extended [`services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm`](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm) to validate the actual GZF extraction case: `u_0_s_0_u_8` becomes `s_0_u_8` in `tag::PROPVARIANT`.
- Added [`runtime/project/tests/project_tests.cppm`](../runtime/project/tests/project_tests.cppm) coverage for the corresponding PDB import path.
- The user-visible mismatch came from GZF category semantics interacting with namespace-prefix inference order, rather than field counts being included in the prefix-frequency calculation. Normalization is applied after inferred prefixes have been consumed, so both sources follow the same corrected naming rule.

## Problems and Resolutions

- The first diagnosis considered only whether the namespace prefix itself had enough repeated entities. That did not explain the migration output: the GZF category contributes `u_0` to the namespace, and prefix inference transforms the flattened entity name before that category can be compared. Resolved by detecting the repeated ordinal component after common-prefix consumption and collapsing it together with the matching name prefix.
- The first PDB regression lookup computed identity from only the local name, but PDB identity also depends on the normalized scope. Resolved by locating the imported descriptor by its expected normalized name and namespace.
- A combined final audit command returned exit code 1 because `rg` correctly found no temporary diagnostic markers; `git diff --check` was then run separately and passed. The working tree reports a Git LF-to-CRLF normalization warning for the edited module, not a whitespace error.

## Validation

- `.\build.bat core --test --gtest_filter=CoreDomainTest.EntityNamespaceInference*` — passed; focused namespace inference suite. The new regression was also run by exact filter and passed.
- `.\build.bat migration --test --gtest_filter=GzfArchiveReaderTest.ExtractsNativeProgramEntitiesAndProgress` — passed; real GZF extraction regression, CTest runtime 3.94 seconds.
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.ImportedPdbTypeCollapsesRepeatedOrdinalScopePrefix` — passed; CTest runtime 0.04 seconds. Its incremental project build rebuilt 248 steps and took about two minutes because the changed core module invalidated downstream modules.
- `git diff --check` — passed (exit code 0).
- Searched the changed implementation and test files for temporary diagnostic markers; no matches were found.
- The live migration project was not regenerated during this task. The behavior was verified at the GZF extraction and PDB import boundaries using the targeted integration tests; a fresh profile run remains a useful end-to-end check if the user needs to inspect newly generated files.

## Performance and Process Reflection

- Wall-clock duration from goal start (10:26 UTC) to final audit (11:11 UTC): about 46 minutes.
- Investigation and implementation took most of the elapsed time; no parallel agents or worktree conflicts were involved. Targeted core and GZF checks completed in roughly seconds to tens of seconds; the GZF test itself took 3.94 seconds. The PDB test took 0.04 seconds, but its required incremental build took about two minutes (248 build steps) due to the core module dependency graph.
- One PDB test attempt failed because the test used the wrong identity lookup assumption; after correcting the test, the same focused command passed. Initial GZF iteration exposed the ordering issue and was followed by the passing final extraction test. A full backend suite was not run because this task changes only namespace normalization and three focused layers cover its source paths.
- The workflow used RPC to confirm the live stored case before changing behavior, then focused tests at shared inference, GZF, and PDB boundaries. This avoided rerunning a full migration or full backend suite while still exercising the affected contracts. A shorter build target for isolated project tests would reduce feedback time for similar core-module changes.

## Final Outcome

- Fixed repeated ordinal namespace/name prefixes in shared namespace inference. The reported `tag::PROPVARIANT::u_0::u_0_s_0_u_8` case now normalizes to `tag::PROPVARIANT::s_0_u_8`; types, functions, and globals use the common path, and structure fields do not contribute to prefix counts.
- Focused core, GZF extraction, PDB import, and whitespace validations pass. No full backend test suite or fresh live migration profile was run; focused regression tests exercise both ingestion paths.
