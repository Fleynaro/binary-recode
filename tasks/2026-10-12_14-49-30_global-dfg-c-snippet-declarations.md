# Adjust C Snippet Declarations in Global DFG Reports

## Task Statement

Remove `#include <stdint.h>` from the C source sketches shown in Global DFG reports. In the transit-function sketches, move function prototypes and the `extern uint64_t RCX` declaration from function bodies to global scope. Regenerate the affected golden reports and validate the focused suite.

## Execution Timeline

- 2026-10-12 14:49:30 UTC: Started in the isolated Global DFG worktree and located the embedded C snippets and generated Markdown copies.
- 14:49 UTC: Removed the `stdint.h` include from all five hard-coded sketches and moved `RCX`, `transit_B`, and `transit_C` declarations before their respective function bodies.
- 14:49 UTC: Focused build compiled successfully. The first test run reported only the three expected golden text mismatches; generated reports were reviewed and copied to the checked-in baselines.
- 14:49 UTC: Re-ran the focused suite successfully and verified that no report or fixture sketch contains the removed include.

## Implementation Details

- Edited the C sketch strings in [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm): removed includes and placed transit declarations at file scope in each displayed snippet.
- Regenerated all three Markdown baselines under [reports/](../services/global_dfg/tests/reports/) from the report generator.

## Problems and Resolutions

- The first test run found expected full-text golden differences after the requested source-text changes. Inspected the generated transit snippets to confirm declarations precede function bodies and there are no includes, then updated the baselines and reran the suite successfully.

## Validation

- ` .\build.bat global_dfg --test` — first invocation compiled successfully and ran all 42 tests; 39 passed, while the three report tests failed solely because their goldens had not yet been regenerated (6.4 seconds total).
- Updated the three checked-in reports from `build/test-reports/global_dfg/` after inspecting the transit snippets.
- ` .\build.bat global_dfg --test` — second invocation passed: CTest 1/1 target, 42 GoogleTests passed, 0.08 seconds test time, 2.3 seconds total command time.
- A content scan found zero `#include <stdint.h>` directives in the fixture source or any of the three reports.
- `git diff --check` — passed; only Git's line-ending normalization notices were emitted.

## Performance and Process Reflection

- Total wall-clock duration: about 42 seconds (14:49:30–14:50:12 UTC).
- The first compile/test pass and golden refresh took about 6.4 seconds; the second incremental validation completed in 2.3 seconds. Two focused suite invocations were used; there were no environment failures, retries, parallel work, or worktree conflicts.
- Report generation provided an exact baseline update path, avoiding hand-edited report drift.

## Final Outcome

All C sketches omit `#include <stdint.h>`. Transit declarations now appear at global scope before the corresponding function bodies. The generated Markdown baselines match the generator and the focused Global DFG suite passes.

