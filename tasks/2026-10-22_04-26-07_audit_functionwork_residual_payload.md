# PSM Continuation: Audit Residual FunctionWork Payloads

## Task Statement

Continue implementing the Program Semantic Model described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` after checkpoint `7be38609`. Audit remaining per-function staging payloads for redundant residency and safe last-use release. Select and implement the next narrowly scoped, measurable residency reduction that preserves deterministic output and diagnostics, add focused coverage and aggregate telemetry where appropriate, update documentation and the plan ledger, run focused and complete Class Recovery VERIFY validation, commit the checkpoint, and continue toward the full PSM objective.

## Execution Timeline

- 2026-10-22 04:26:07 UTC - Started the next P2 whole-build residency audit after checkpoint `7be38609`.
- 2026-10-22 04:27 UTC (approx.) - Audited every `FunctionWork::field_indexes` access. The sorted access-ID-to-field-row vector has consumers in packed LOAD/STORE projection and one final lookup during contextual discriminator projection; no later build stage reads it.
- 2026-10-22 04:28 UTC (approx.) - Added a release boundary after discriminator projection and before memory-state projection. The stage span, build span, and lifecycle log expose exact owner/row counts, vector-capacity estimate scope, selected strategy, and observed zero-row remainder. Extended the existing three-LOAD test to verify all observations remain intact and release ordering/counters match.
- 2026-10-22 04:29 UTC (approx.) - The first focused build failed at compile time because the telemetry API's `Span` has no `reset()` member. Replaced the local span with `std::optional<Span>` so the child span can be explicitly closed at the boundary.
- 2026-10-22 04:31 UTC (approx.) - Focused VERIFY passed after the correction, including Mermaid validation.
- 2026-10-22 04:32 UTC (approx.) - Full Class Recovery VERIFY passed; reviewing and checkpointing the final diff.
- 2026-10-22 04:33 UTC - Working and staged diff checks passed; the report and implementation are ready in one checkpoint commit.

## Implementation Details

`FunctionWork::field_indexes` is a sorted temporary relation from local memory-access ID to the initial durable field-row index. Its last lookup occurs while same-object discriminator evidence is rebound to its original memory field; all subsequent memory-state, call-route, and field-projection stages use durable field occurrences or group postings. The builder now swaps out each per-function vector immediately after that discriminator pass, before allocating current-memory projection state.

The new `class_recovery.release_consumed_field_indexes` span and its structured lifecycle log report the number of nonempty function owners, released association rows, pair-vector capacity bytes, the `swap_after_discriminator_projection` strategy, and a measured zero-row remainder. The capacity estimate is explicitly scoped to the vector buffer and is not an RSS estimate. The existing three-LOAD regression now verifies all three exact-address observations remain in the output, the release row count equals the compact-index row count, and release precedes the memory-state span. Updated [service README](../services/class-recovery/README.md), [source README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [PSM design ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

The first focused validation attempt failed during compilation with MSVC C2039 because `telemetry::Span` does not expose `reset()`. No tests ran in that attempt. The existing service convention uses an optional span for stage-bounded lifetime, so the implementation was changed to `std::optional<telemetry::Span>` and explicitly reset after recording span attributes and the lifecycle log. The corrected build and test run passed. No semantic or regression failure occurred.

## Validation

- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryResidencyTest.FieldAccessIndexUsesCompactRowsAndPreservesObservations` - first run failed at compile time with C2039; wrapper duration was about 50 seconds, including CMake regeneration and partial rebuild, and no tests ran. After the fix, the same command passed: 27 Ninja tasks rebuilt, the selected C++ test passed, Mermaid validation passed, CTest total was 21.94 seconds, and wrapper duration was about 107 seconds.
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - passed; no Ninja work was needed. The Class Recovery executable took 13.32 seconds, Mermaid validation 20.90 seconds, CTest total 34.25 seconds, and wrapper duration about 35 seconds.
- `git diff --check` and `git diff --cached --check` - both passed after the implementation, test, documentation, ledger, and execution report were staged for review.
- No full-project suite, formatter, or static analysis was run. The behavior change is confined to Class Recovery's staging lifetime and its regression test, and the full focused service VERIFY includes both the complete Class Recovery executable and generated Mermaid validation.

## Performance and Process Reflection

Elapsed time from the recorded start to final review was about 7 minutes 20 seconds. Consumer audit and source-scope inspection took roughly 2 minutes; code, test, documentation, and ledger edits took about 2 minutes; one failed compile took about 50 seconds; the successful focused wrapper took about 107 seconds (including a 27-task module/test rebuild and 21.94 seconds of CTest); and the complete incremental VERIFY took about 35 seconds. The focused command was run twice, once failing compilation and once passing; the full service VERIFY was run once. CMake regenerated once and vcpkg reported dependencies already installed. The failed build cost roughly 50 seconds but identified a straightforward API mismatch; after switching to the established optional-span pattern, only the expected module/test dependency rebuild was needed. No agents, worktree conflicts, rebases, or duplicated work were involved. The narrow service mode avoided an unrelated full-project build/test run.

## Final Outcome

The per-function access-to-field staging vectors are released immediately after their final discriminator consumer, reducing their lifetime overlap with current-memory analysis. Three machine-backed field observations remain unchanged, release metrics and log parity are covered, and both focused and complete Class Recovery VERIFY checks pass. Broader P2 whole-build memory bounds, remaining model-owned evidence, Global DFG reload/locking paths, and P10 spill/persistence remain open; this checkpoint does not complete the PSM objective.
