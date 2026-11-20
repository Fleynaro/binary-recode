# General Prefix Normalization for Namespace Inference

## Task Statement

Fix repeated-prefix namespace inference so it works for arbitrary frequent prefixes, without special-casing `__crt`. The user attached a screenshot from the currently running `dev:extension:migration` profile showing many flat `__acrt_*` directories and headers with declarations such as `namespace __acrt_get_process_end_policy`, despite nested leaf scopes. Treat namespace nodes as entities when gathering evidence and split their repeated prefixes just like type, function, and global names. Preserve the active migration profile; do not restart it while implementing and validating the fix.

## Execution Timeline

- 2026-11-16 11:53:38 UTC - Started investigation and created this report.
- 2026-11-16 12:01 UTC - Located a hard-coded `__crt`-only leading-underscore normalizer in the shared planner. This caused `__acrt_*`, `__imp_*`, and other prefixed names to fail candidate identifier validation. Confirmed both GZF staging and PDB preflight route namespace nodes and named entities through the shared candidate planner.
- 2026-11-16 12:03 UTC - Generalized normalization to count any leading underscore run and added core coverage for one, two, and three underscores, mixed namespace/type evidence, and `__imp_*` names.
- 2026-11-16 12:04 UTC - Core namespace-inference tests passed. The first GZF integration run found an outdated expectation that a function-definition type remains in the global namespace; the actual inferred `func` namespace is now asserted.
- 2026-11-16 12:06 UTC - GZF migration integration passed after updating that expectation. Updated the PDB adapter regression to cover `__acrt_get_*`, generated `acrt/get` headers, and unchanged source-derived type identity.
- 2026-11-16 12:11 UTC - Final review found a precedence edge case when a full namespace component and its leading prefix are both frequent. Changed the planner to prefer the longest supported leading prefix and added a repeated namespace-node regression.
- 2026-11-16 12:19 UTC - Re-ran core, GZF, and PDB-focused checks after the precedence fix; all passed. `git diff --check` passed, about 33.9 GiB remained free on C:, and the already-running migration backend process (PID 15856) remained alive.

## Implementation Details

The shared planner in [`entity_namespace_inference.cppm`](../core/domain/entity_namespace_inference.cppm) now removes the complete leading underscore run only while deriving a candidate or applying a supported transformation. There is no prefix-family allow-list: `_vendor_codec_*`, `__acrt_get_*`, `___project_plugin_*`, and `__imp_*` all follow the same threshold and identifier rules. Unsupported names retain their original spelling. Existing bounds remain unchanged: at most two leading name tokens are inferred, namespace evidence remains capped at eight path components, and only supported candidates are retained in the immutable plan.

[`domain_tests.cppm`](../core/tests/domain_tests.cppm) adds mixed evidence from namespace nodes and ordinary entities, verifies the `acrt` / `acrt_get` split, exercises one- and three-underscore spellings, and confirms a frequent `__imp` family is treated like any other prefix. [`project_tests.cppm`](../runtime/project/tests/project_tests.cppm) verifies the PDB materializer maps `__acrt_get_material` to `acrt::get::material`, chooses a header below `types/pdb/acrt/get/`, and keeps the source-derived type ID unchanged. [`gzf_migrator_tests.cppm`](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm) asserts the fixture's qualifying `func` namespace result. Both adapters already use the shared planner, so no provider-specific prefix code was needed.

Updated [`entity_prefix_namespace_plan.md`](2026-11-16_02-12-21_entity_prefix_namespace_plan.md) to remove the `__crt` special-case rule and document generic underscore normalization. The separate PDB system-header declaration filter that checks original `__crt` source paths remains unrelated to inference and was not changed.

## Problems and Resolutions

- One early source inspection used the wrong nested path spelling and returned no match; listing the directory exposed the actual `_2___087ed190` path. A separate exploratory `rg` expression was malformed. Both were corrected immediately and did not affect the implementation.
- The first GZF integration test run failed at `callback_signature.namespace_name`: it expected `""` but received `"func"`. The emitted namespace is consistent with applying the generic rule to a qualifying source prefix; the test now asserts that behavior. The rerun passed.
- Review also found that a frequent exact namespace component could win before its more informative two-token prefix. The planner now selects the longest supported prefix first, with a conservative whole-component fallback when only that exact candidate has support; a regression covers six repeated namespace nodes under distinct parents.
- The first `project` test build rebuilt 299 dependency steps after CMake reconfiguration, taking about 112 seconds. This was a build-graph cost, not a source failure; it completed successfully and required no retry.

## Validation

- `.\build.bat core --test --gtest_filter=CoreDomainTest.EntityNamespaceInference*` - passed twice, including after the namespace-precedence fix; command durations 20.1 seconds and 12.0 seconds.
- `.\build.bat migration --test --gtest_filter=GzfArchiveReaderTest.ExtractsNativeProgramEntitiesAndProgress` - ran three times: first run failed only on the stale `func` namespace expectation (test 3.25 seconds); after updating it, the command passed (test 3.16 seconds); after the namespace-precedence fix, it passed again (test 4.10 seconds).
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.ImportedPdbTypeUsesSharedEntityNamespacePlanWithoutChangingItsIdentity` - passed twice, including after the namespace-precedence fix; project dependency build and test commands took about 112 and 120 seconds, with focused tests taking 0.06 and 0.05 seconds.
- `git diff --check` - passed before and after the final code change.
- The active migration backend, PID 15856, was still running at final verification. No `dev:extension:migration` launch, profile restart, or project deletion was performed. The live project's already-migrated entities are unchanged; the new inference takes effect on a subsequent migration or PDB analysis.
- The full backend test suite was not run for this follow-up. The core, GZF, and PDB-focused targets cover the changed planner and both ingestion paths; the project test build already compiled a broad dependency graph. The active profile was intentionally left undisturbed.

## Performance and Process Reflection

Total wall-clock time was about 25.5 minutes, from 11:53:38 to 12:19:12 UTC. Investigation and final review took approximately 9.5 minutes, editing and report maintenance about 5 minutes, and builds/tests about 6.5 minutes; the remaining time was command orchestration and inspection. These phase estimates are approximate, while the command durations below come from the command runner and CTest output.

Core inference ran twice (20.1 and 12.0 seconds), GZF integration ran three times (about 60, 30, and 29 seconds including build orchestration), and the PDB target ran twice (about 112 and 120 seconds). CTest reported GZF test durations of 3.25 seconds for the initial failure, then 3.16 and 4.10 seconds for passing runs; PDB test durations were 0.06 and 0.05 seconds. The final `git diff --check` ran a second time. No full-suite run was attempted. There were no agent/worktree conflicts or blocked files. The main workflow inefficiency was the broad CMake dependency rebuild for project tests; future similar changes would be faster with a preconfigured build tree for the narrowest target and direct test executable invocation after compilation. The inference change adds no retained memory, SQLite rows, or extra dataset pass; it scans the already-bounded candidate spelling and adds no material cost at the documented large-binary baseline.

## Final Outcome

Generic leading-underscore normalization is implemented and covered in the shared core planner, GZF migration integration, and PDB type materialization. Namespace entities contribute evidence under the same rule, and common `__acrt` names now produce `acrt::...` when their prefixes meet the existing six-entity threshold. The open migration profile remains running but reflects its previous migration; rerunning migration after closing it is required to materialize the new organization in that project. No commit was requested or created. Remaining validation is a future profile migration and, if desired, the full backend suite; neither was run in this follow-up to keep the active profile undisturbed and use focused checks for the changed behavior.
