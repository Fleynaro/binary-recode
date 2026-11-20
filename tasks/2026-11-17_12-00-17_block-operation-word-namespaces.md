# Block Operation Words as Inferred Namespace Prefixes

## Task Statement

Prevent common operation words such as `get`, `set`, and `find` from becoming inferred namespace components. In particular, names such as `getTime` must not be rewritten to the namespace `get` with the entity name `time`. Apply the rule consistently during prefix planning and when externally precomputed supported prefixes are loaded. Add regression coverage and validate the focused inference tests.

## Execution Timeline

- 2026-11-17 12:00 UTC — Began by inspecting the shared namespace inference planner and existing tests for case-boundary and underscore-delimited prefixes.
- 2026-11-17 12:01 UTC — Added a sorted denylist of common operation words to namespace candidate validation, which is shared by in-memory planning, case-boundary selection, and precomputed supported-prefix loading.
- 2026-11-17 12:01 UTC — Updated existing `__acrt_get...` expectations so `get` remains in the entity or namespace-node name beneath `acrt`, and added regressions for camel-case, underscore-delimited, and precomputed candidates.
- 2026-11-17 12:01 UTC — Ran the focused core namespace inference suite; build and test passed.
- 2026-11-17 12:02 UTC — After correcting denylist lexical ordering, the wrapper exceeded its 30-second wait while compiling dependent core modules. Confirmed the build processes had exited, then directly ran the rebuilt focused test executable; all 17 selected tests passed.
- 2026-11-17 12:03 UTC — Ran the final whitespace check; passed.

## Implementation Details

- In [`core/domain/entity_namespace_inference.cppm`](../core/domain/entity_namespace_inference.cppm), added `is_operation_word` and made identifier validation reject a sorted set of common action verbs. It covers getters/setters/search, CRUD, lifecycle, I/O, registration, state checks, and related operation names. Because `valid_candidate` checks each underscore-separated token and `from_supported_prefixes` uses the same validation, operation words are excluded consistently from inferred and precomputed candidates.
- Updated [`core/tests/domain_tests.cppm`](../core/tests/domain_tests.cppm) to assert `get`, `set`, `find`, and `is` do not become supported prefixes even with repeated evidence; names such as `getTime`, `setValue`, `findUser`, and `isReady` remain intact. Updated existing `__acrt_get...` coverage to ensure `get` stays attached to the remaining entity text rather than becoming its own namespace component. Added coverage for externally supplied prefix lists.

## Problems and Resolutions

- The prior `__acrt_get...` regression encoded the behavior now being prohibited (`acrt::get`). Updated the expected shape to preserve `get` inside the remaining name while still allowing the independent `acrt` prefix.
- Operation-like namespace words are deliberately blocked only as standalone candidate components; other domain terms are not globally reserved.

## Validation

- `.\build.bat core --test --gtest_filter=CoreDomainTest.EntityNamespaceInference*` — passed once (exit code 0); compiled the shared planner and core tests, then ran the focused CTest target. Wall time 25.7 seconds including CMake configure/build; CTest reported 0.48 seconds total and the test executable 0.04 seconds.
- Repeated `.\build.bat core --test --gtest_filter=CoreDomainTest.EntityNamespaceInference*` after sorting the static operation-word list — command exceeded the 30-second wait (30.4 seconds observed) while compiling dependent modules; no build error was reported. Once processes exited, ran `.\build\core\tests\core_domain_tests.exe --gtest_filter=CoreDomainTest.EntityNamespaceInference*` — passed all 17 tests in 0.38 seconds.
- `git diff --check` — passed (exit code 0).

## Performance and Process Reflection

- Wall-clock duration: about 3 minutes from 12:00 UTC to final audit. Investigation and editing were brief; the successful build/test command took 25.7 seconds. A second wrapper wait hit its 30-second limit during dependent module compilation, so the already-built test executable was used for the final 17-test verification. No task-related parallel work or worktree conflicts occurred.
- Used the narrow core test filter rather than running the full backend suite because the behavior is localized to the shared candidate validator and its inference tests. The sorted static denylist adds bounded logarithmic lookup per candidate token and no project-wide data scan or retained dynamic memory.

## Final Outcome

- Operation-like prefixes including `get`, `set`, `find`, and `is` are excluded from inferred namespace components. Existing `acrt` inference continues, with `get...` retained in the remaining name. Focused inference tests and the whitespace audit pass. No full backend suite was run.
