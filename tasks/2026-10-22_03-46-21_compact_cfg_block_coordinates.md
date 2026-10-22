# PSM Continuation: Compact Detached CFG Block Coordinates

## Task Statement

Continue the PSM P2 detached-projection residency audit after checkpoint `3a82509a`. Audit every Class Recovery use of per-block instruction-address lists and retain only the smallest address/membership facts required for durable block identity, phi identity, branch-target validation, and function-entry lifetime analysis. Preserve those behaviors exactly, expose omitted-row telemetry, add a multi-block regression, update module docs and the PSM ledger, run focused and complete Class Recovery VERIFY checks, commit the change, and continue the larger PSM objective.

## Execution Timeline

- 2026-10-22 03:46:21 UTC - Confirmed checkpoint `3a82509a` and a clean worktree; started the CFG block-coordinate audit.
- 2026-10-22 03:47 UTC - Audited all block instruction-list reads: Class Recovery uses only `.front()` for block-head identity/branch validation and membership of `graph.function.entry` during lifetime reachability. The design retains both facts, preserving the original head and any distinct entry address while omitting the rest.
- 2026-10-22 03:48 UTC - Implemented block-head/entry-only address staging and aggregate span/log row and payload counters; expanded the CFG regression and test fixture.
- 2026-10-22 03:50 UTC - The first focused run showed the reused branch fixture had exactly one instruction address per block, so the new omission precondition was not exercised. Replaced it with a dedicated Low P-code fixture whose guarded payload block has three sequential instruction addresses.
- 2026-10-22 03:52 UTC - Corrected focused VERIFY passed; the targeted test and Mermaid validation passed.
- 2026-10-22 03:53 UTC - Complete Class Recovery VERIFY passed (all C++ cases and Mermaid validation); final diff and whitespace checks passed.
- 2026-10-22 03:54 UTC - Committed the compact detached CFG coordinate projection as `369c4ee8 perf(class-recovery): compact detached CFG coordinates`; the worktree was clean.

## Implementation Details

Updated `make_function_work_graph_projection` in [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) to retain each source block's first instruction address and, when different, the function-entry address if present in that block. The first address remains the identity coordinate used by CFG edges, PHI joins, and direct-branch-target validation; retaining the exact entry address keeps the lifetime reachability membership check unchanged even for a non-head entry. Operation membership order, loop-header state, and canonical CFG edges are still copied. Handoff span attributes and the structured log now report source, retained, and omitted instruction-address row counts, omitted row-payload bytes, and the staging strategy. Added [cfg_projection_lifetime_fixture](../services/class-recovery/tests/class_recovery_tests.cppm), a guarded Low P-code branch with a three-instruction payload block. `ConsumedCfgBlocksAreReleasedBeforeMemoryProjection` derives all expected counts from the original Global DFG body, checks log/span parity, preserves every edge identity and the guarded +0x10 field, and verifies the compact blocks are released after lifetime analysis. Updated the source/test/service READMEs and [PSM design ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

The first focused test run failed its new fixture precondition (`expected_instruction_rows == expected_retained_instruction_rows == 3`). The previously reused guard fixture had one address per block, so it could not demonstrate address-row savings; production compilation and Mermaid parsing had succeeded. Replaced it with a dedicated Low P-code fixture containing a guarded payload block spanning three instructions, then reran the focused and full validation successfully. This was a test-fixture coverage gap, not a production behavior regression.

## Validation

- `git diff --check` - passed; Git printed only the repository's expected LF-to-CRLF notices.
- First `\.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryResidencyTest.ConsumedCfgBlocksAreReleasedBeforeMemoryProjection` - build succeeded, but the single selected GoogleTest failed the fixture precondition described above; Mermaid validation passed. Wrapper elapsed time was about 142 seconds, with CMake regenerating and rebuilding 54 Ninja tasks.
- Corrected `\.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryResidencyTest.ConsumedCfgBlocksAreReleasedBeforeMemoryProjection` - passed the targeted C++ test and Mermaid validation (21.31 seconds), CTest total 21.40 seconds. The test-only dependency rebuild completed 22 Ninja tasks; wrapper elapsed time was about 113 seconds.
- `\.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - passed the full Class Recovery C++ test executable (14.42 seconds) and Mermaid validation (21.10 seconds); CTest total 35.55 seconds. Ninja reported no work to build; wrapper elapsed time was about 36 seconds.
- No full-project suite, formatter, or static-analysis command was run.

## Performance and Process Reflection

This continuation took about 7 minutes 37 seconds from 03:46:21 through 03:53:58 UTC. The consumer audit and fixture analysis took about 1 minute; code, regression, telemetry, and docs editing took around 2 minutes; the first focused wrapper used 142 seconds before the fixture assertion failed; the corrected focused wrapper took about 113 seconds; complete incremental verification took about 36 seconds; and diff/report work used about 1 minute. The first wrapper regenerated CMake and rebuilt 54 Ninja tasks; the corrected fixture caused a 22-task test-module rebuild. The runner's 30-second command cap required four bounded waits for the first run, three for the corrected run, and one for complete verification. The fixture precondition was the only failed validation assertion; after correction, the focused and full service checks each passed once. Full Class Recovery verification was appropriate because the projection feeds durable CFG identities and lifetime reachability. All vcpkg dependencies were already installed; the long CMake package summary was informational. No worktree conflicts, dependency changes, format/static-analysis runs, or duplicated work occurred. Reusing an existing multi-instruction branch fixture would have avoided the first extra rebuild, but none directly provided the required guarded field and exact omissions.

## Final Outcome

The detached CFG projection now stores only block-head and distinct function-entry addresses, preserving all Class Recovery consumers while dropping unused per-block instruction-address rows. Span/log telemetry, a multi-instruction guarded branch regression, documentation, and the PSM ledger are updated. Focused and complete Class Recovery VERIFY plus Mermaid validation pass. Checkpoint `369c4ee8` contains the change. Full graph projections, model-owned facts, broader P2 bounds, and P10 persistence remain unfinished; the larger PSM objective continues.
