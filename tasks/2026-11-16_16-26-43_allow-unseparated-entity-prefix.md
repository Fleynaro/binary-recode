# Infer Namespaces from Unseparated Entity Prefixes

## Task Statement

Extend the shared inferred-namespace behavior used by GZF migration and PDB analysis/promotion so recurring prefixes can also be recognized when the name has no underscore separator, as in repeated `tag...` entity names. Preserve general frequency-based behavior across types, functions, globals, and namespace entities, and require every inferred namespace component to contain at least two characters. Do not hard-code `tag` or other particular prefixes. Validate both shared planning and PDB/GZF integration with focused tests, and document the implementation.

The user attached a screenshot of the PDB-generated `_global.h` showing a `tagBSTRBLOB` structure and the surrounding existing `acrt`, `crt`, `demangle`, `engine`, and other generated namespaces. The screenshot highlights `tagBSTRBLOB` as an example of a repeated `tag` prefix that should become a namespace component.

## Execution Timeline

- 2026-11-16 16:26:43 UTC — Started investigation and created this report.
- 2026-11-16 16:27 UTC — Confirmed the shared planner only recognized underscore-delimited name prefixes. Verified GZF feeds its candidate API during import and PDB builds the same plan from type, function, global, and namespace observations before project promotion.
- 2026-11-16 16:28–16:34 UTC — Added generic case-boundary candidates, a two-character minimum for every emitted component, and generalized application of selected prefixes to both names and namespace paths. Added core tests for `tag`, acronyms, digits, namespace nodes, and one-character prefixes.
- 2026-11-16 16:34–16:39 UTC — Core planner tests passed. Added a PDB type-promotion test asserting `tagBSTRBLOB` becomes `tag::BSTRBLOB` and uses a `types/pdb/tag/` header path.
- 2026-11-16 16:39–16:43 UTC — The new PDB test first had an overly specific header filename expectation; corrected it to assert the namespace directory. The full PDB test filter then exposed that ordinary PascalCase `ChildType0` names were being split at `Child`.
- 2026-11-16 16:43–16:45 UTC — Limited lower-to-upper inference to lowercase-leading prefixes (while retaining acronym-to-word detection), added a PascalCase regression, and reran core and all PDB import tests successfully.
- 2026-11-16 16:45–16:47 UTC — Built and ran the GZF migration suite successfully; reviewed the final diff and ran `git diff --check`.
- 2026-11-16 16:48–16:50 UTC — Completed report and documentation review; confirmed the final working diff passes `git diff --check`.
- 2026-11-16 16:50–16:51 UTC — Performed the final repository status, documentation, and whitespace review.
- 2026-11-16 16:51–16:52 UTC — Verified the execution report sections and reran the final whitespace check.

## Implementation Details

- [`entity_namespace_inference.cppm`](../core/domain/entity_namespace_inference.cppm) now extracts one case-boundary candidate from a leading token in addition to existing underscore candidates. It recognizes lower-leading transitions such as `tagBSTRBLOB` → `tag` and acronym-to-word transitions such as `URLDownload` → `URL` / `D3DDevice` → `D3D`; it avoids splitting normal PascalCase names such as `ChildType0`.
- Candidate validation now requires each inferred namespace component to have at least two characters, including underscore-separated multi-component candidates. The existing six-entity frequency threshold and no-prefix allow-list policy remain unchanged.
- Prefix application now computes the consumed boundary generically, so the same selection works for ordinary entity names, namespace entity names, and existing namespace path components.
- GZF and PDB integrations already consume this shared core planner: GZF gathers candidates through the disk-backed source index, and PDB gathers observations before promoting imported types/functions/symbols. No provider-specific prefix list was added.
- Added core planner coverage in [`domain_tests.cppm`](../core/tests/domain_tests.cppm) and a PDB promotion/layout regression in [`project_tests.cppm`](../runtime/project/tests/project_tests.cppm). Updated the corresponding module test READMEs.

## Problems and Resolutions

- The initial PDB header-layout assertion expected the filename to be `BSTRBLOB.h`, while the source-grouping layer emitted `tag.h`. The behavioral contract for this task is the namespace and containing directory; the assertion now checks `types/pdb/tag/` without assuming a separate file-naming policy.
- Running all PDB import tests after the first implementation failed the existing `ImportedPdbTypeNamespaceInferencePreservesClassScopes` case: six `ChildTypeN` names created a false `Child` namespace. The prefix was lexically valid and frequent, but it was a normal PascalCase component. Restricting lower-to-upper inference to names whose first character is lowercase fixed the regression and retained `tagBSTRBLOB` support. The acronym-to-word rule remains separately covered.

## Validation

- `.\build.bat core --test --gtest_filter=CoreDomainTest.EntityNamespaceInference*` — passed after the final rule and regression updates (12.8 seconds).
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.ImportedPdbTypeUsesSharedPlanForUnseparatedCasePrefixes` — first attempt failed only the overly specific filename assertion; after correction it passed.
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.ImportedPdb*` — initial run passed 9 of 10 cases and exposed the PascalCase regression; after the correction, rerun passed all 10 PDB import tests.
- `.\build.bat migration --test` — GZF migrator and its test suite built and passed; CTest target duration was 4.51 seconds.
- `git diff --check` — passed.

## Performance and Process Reflection

- Total wall-clock time was about 25 minutes 51 seconds (16:26:43–16:52:34 UTC). Investigation and changes took about 8 minutes; focused test/build validation took about 7 minutes, with the remainder spent tracing provider call paths, reviewing behavior, and updating the execution report.
- The first PDB integration build was the slowest command at about 3 minutes 39 seconds because runtime/project and analyzer dependencies needed rebuilding. Its single focused test exposed a test expectation issue. The corrected test rerun took about 34 seconds. The post-fix PDB suite rebuild took about 1 minute 44 seconds, followed by a pass; the migration build/test command took about 51 seconds. Core focused runs took approximately 22, 13, and 13 seconds; the first two were during iteration, the last was final validation.
- Candidate recognition examines only the first underscore-delimited token and scans it linearly. Candidate storage remains fixed and bounded: capacity grows from 11 to 20 string views per observation, at most nine additional candidate references when all eight scope components and the entity name each expose a case boundary. At 200,000 observations, that theoretical upper bound adds about 14.4 MB to the in-memory planner's references vector; typical names and paths add fewer candidates. GZF remains disk-backed for frequency aggregation. No large-scale timing benchmark was run.
- The failed intermediate checks were useful: one corrected an over-specific test assertion and another prevented ordinary PascalCase type names from becoming namespaces. No worktree conflicts or environment setup failures occurred.

## Final Outcome

- Repeated unseparated prefixes such as `tag` now become namespace components when supported by six or more entities. The behavior is generic and shared across GZF and PDB paths; every inferred component must have at least two characters.
- Ordinary PascalCase names remain intact, while acronym boundaries such as `URLDownload` and `D3DDevice` are covered. Core, PDB, and GZF focused validations pass, with no known remaining issue.
