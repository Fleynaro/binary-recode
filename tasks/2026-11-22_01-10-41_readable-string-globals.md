# Render Recovered String Globals as Readable Text

## Task Statement

Investigate whether materialized string globals that currently appear as sequences of octal escapes can be emitted as readable text, and implement the improvement when it can preserve exact bytes and produce valid C++. Add regression coverage and validate the change in `C:\RE\wt\materialized-global-init-plan`.

The user attached a screenshot of `globals/default.cpp` where string globals such as `s__Base_Class_Array`, `s__Base_Class_Descriptor_at__`, and `s__Type_Descriptor` are emitted as long octal-escaped byte strings. The visible byte sequences appear to encode readable RTTI names.

## Execution Timeline

- 2026-11-22 01:10 UTC — Created this report and started investigating the string initializer generation path.
- 2026-11-22 01:11 UTC — Located `GlobalInitializerPlanner::render_terminated_c_string_literal`; it emitted every byte as an octal escape, including printable ASCII.
- 2026-11-22 01:11 UTC — Changed narrow string literal rendering to write printable ASCII characters directly while escaping `"`, `\\`, controls, and non-ASCII bytes.
- 2026-11-22 01:14 UTC — Added regression tests for a readable RTTI name and byte-preserving escape behavior. Focused source-materialization test target passed.

## Implementation Details

Updated [`global_initializer_planner.cppm`](../services/source_materialization/src/global_initializer_planner.cppm). The renderer now emits bytes from `0x20` through `0x7e` directly, except quotes and backslashes, which receive C++ string-literal escapes. Control bytes, DEL, and bytes above ASCII remain fixed-width three-digit octal escapes. The terminating NUL remains implicit in the C++ string literal, as before. This makes the screenshot's RTTI byte sequence readable (for example, `" Base Class Array'"`) while preserving exact storage bytes and avoiding compiler-dependent interpretation of non-ASCII source text.

Added tests in [`global_initializer_planner_tests.cppm`](../services/source_materialization/tests/global_initializer_planner_tests.cppm) for readable ASCII RTTI text, escaped quote/backslash behavior, and fixed-width octal output for non-ASCII/control bytes.

## Problems and Resolutions

One exploratory `rg` command used a malformed alternation/quoting pattern and failed after about 11 seconds; reran the inspection with simpler exact terms and found the planner and its existing test. No implementation or test failures occurred.

## Validation

- Passed from `C:\RE\wt\materialized-global-init-plan\re`:
  `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat source_materialization --test --gtest_filter="GlobalInitializerPlanner.EmitsPrintableAsciiDirectlyAndEscapesNarrowStringBytesExactly:GlobalInitializerPlanner.RendersAsciiRttiNamesAsReadableStringLiterals:GlobalInitializerPlanner.EscapesQuotesAndLeavesNonAsciiBytesAsFixedWidthOctal"`
  Result: `source_materialization_tests` passed (CTest test time 0.07 s; total test time 0.85 s). The target rebuilt 29 steps and took about 88 seconds after configuration. Ran once.
- `git diff --check` passed; Git printed only its existing LF-to-CRLF working-copy notices.
- Did not rerun the full migration profile or compile the entire materialized project. The focused planner tests validate the exact output and byte-preserving escape cases; broader generated-project validation was outside this small renderer change.

## Performance and Process Reflection

Wall-clock duration was about 4 minutes from goal/report creation to final verification. Investigation took about 30 seconds; implementation and tests took about 1 minute; the focused build/test command took about 88 seconds, with most time compiling dependent C++ modules. One failed exploratory search cost about 11 seconds. No full backend or migration build was repeated because the change is isolated to a deterministic literal renderer and the focused source-materialization target covers it. A fixed-string search would have avoided the malformed `rg` expression.

## Final Outcome

Implemented readable output for printable ASCII string bytes while retaining byte-exact escapes for syntax-sensitive, control, and non-ASCII bytes. Added and passed three focused regression cases. No known issues remain; full migration-profile and whole-project compilation checks were not run for this change.
