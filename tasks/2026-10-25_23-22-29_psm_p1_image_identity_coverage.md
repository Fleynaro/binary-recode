# PSM P1: Whole-Program Image Identity Coverage

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including required Global DFG extensions, contracts, service behavior, observability, automatic whole-program analysis, durable compact indexing, and all planned unit/integration/stress tests using `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`.

This continuation targets the still-unchecked P1 requirement to prove whole-program image identities through supported loader ingestion paths and relocation forms, and to establish stable Low P-code identities beyond the currently modeled mapped-region inventory. Inspect the current code and tests first, identify a concrete uncovered ingestion or identity case, implement it with a focused regression, document the behavior, and keep the overall PSM goal active until all plan gates pass.

## Execution Timeline

- 2026-10-25 23:22:29 UTC — Began by checking the current worktree and live plan gates. P1's whole-program image identity requirement remains unchecked.
- 2026-10-25 23:24 UTC — Traced the PE service's `PeLoadResult.relocations` conversion and compared it with the parser's raw base-relocation records. Found that ABSOLUTE padding entries were exported as fixups and every fixup was assigned the image pointer width.
- 2026-10-25 23:25 UTC — Updated the loader conversion to omit ABSOLUTE padding, assign widths only to modeled forms, and retain zero width for machine-specific forms whose extent is not represented. Added parser handling for HIGHADJ's paired signed addend word.
- 2026-10-25 23:26 UTC — The first focused test run failed because the synthetic PE fixture mapped the relocation directory into the virtual tail instead of raw section bytes. Switched those tests to the existing extended-section fixture; reran the focus successfully.
- 2026-10-25 23:27 UTC — Ran the complete PE loader test mode and a focused whitespace check; all validation passed.
- 2026-10-25 23:28 UTC — Added an overflow guard before computing HIGHADJ's paired-word RVA, then reran the full PE mode after recompilation; both parser and service suites passed again.

## Implementation Details

- The governing design is [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- The previous continuation report records verified Core and Class Recovery storage tests at [PSM continuation report](2026-10-25_23-03-04_psm_continue_fact_storage.md).
- [`services/pe_loader/src/pe_loader.cppm`](../services/pe_loader/src/pe_loader.cppm) now consumes the second word of `IMAGE_REL_BASED_HIGHADJ` as a signed adjustment, attaches it to the relocation row, and rejects a truncated pair. This prevents the parser from inventing a second target from the addend bits.
- [`services/pe_loader/pe_loader_service.cppm`](../services/pe_loader/pe_loader_service.cppm) omits `IMAGE_REL_BASED_ABSOLUTE` padding rows, reports known widths for `HIGH`, `LOW`, `HIGHADJ`, `HIGHLOW`, and `DIR64`, and leaves machine-specific unmodeled extents at width zero. Its relocation span reports parser-entry, padding, and unknown-width totals.
- [`core/domain/relocation.cppm`](../core/domain/relocation.cppm) documents zero width as preserved relocation evidence with unknown extent.
- [`services/pe_loader/tests/pe_loader_tests.cpp`](../services/pe_loader/tests/pe_loader_tests.cpp) adds valid and truncated HIGHADJ pair coverage. [`services/pe_loader/tests/pe_loader_service_tests.cppm`](../services/pe_loader/tests/pe_loader_service_tests.cppm) checks that padding is omitted and materialized records retain their modeled width.
- [`services/pe_loader/README.md`](../services/pe_loader/README.md) documents these semantics and the related coverage.

## Problems and Resolutions

- The initial repository status was broad and truncated because the worktree already contains the ongoing PSM implementation. Searches were narrowed to the PE loader, source-manifest contract, and P1 gate.
- The first focused test run failed because the new synthetic relocation directory sat in a virtual-only tail that has no raw bytes. The parser correctly did not materialize it. The test was corrected to use the existing extended PE builder with raw section coverage; the same regression then passed.
- The loader-neutral relocation model does not encode every machine-specific PE fixup formula. This increment avoids claiming an exact width for those forms, but it does not yet prove every PE relocation form or every loader-to-PSM ingestion path.

## Validation

- `.\build.bat pe --test --gtest_filter=PeLoaderSynthetic.ParsesHighadjPairAsOneRelocation:PeLoaderSynthetic.RejectsHighadjWithoutPairedAdjustmentWord:PeLoaderServiceRelocations.OmitsPaddingAndPreservesKnownFieldWidths` — first run failed in 13.99 s due the synthetic fixture's virtual-only tail; after correction, passed in 5.92 s (both registered PE test executables started, selected cases passed).
- `.\build.bat pe --test` — passed twice. The first incremental run took 2.07 s; the final run after the HIGHADJ overflow guard rebuilt the affected PE targets and took 12.80 s. Both parser and service test executables passed (final CTest 2/2, 0.16 s).
- `git diff --check` scoped to the six implementation/documentation files and this task report — passed twice.
- No full-project build or suite was run; the change is confined to PE loader relocation parsing/materialization and the focused PE mode covers both affected executables.

## Performance and Process Reflection

- Task start: 2026-10-25 23:22:29 UTC; final validation completed at 23:28:44 UTC, for about 6 minutes 15 seconds total wall time.
- Estimated time: 2.5 minutes investigating the P1 loader path and plan; 2 minutes editing/tests; 34.8 seconds in build/test commands; about 14 seconds in the first failing filter run, with the remaining time spent reviewing and recording results. No infrastructure wait occurred.
- Validation commands: focused PE filter run twice (one fixture-setup failure, one pass), complete PE test mode twice (both passed), and scoped `git diff --check` twice. The complete PE suite was rerun after the final parser change; unrelated services and the expensive 200k stress test were not rebuilt or rerun.
- No parallel agents or additional worktrees are being used.
- The first focused build rebuilt 52 PE/Core/translation-engine tasks because a Core contract module changed; later validation was incremental. For a similar narrow follow-up, prefer putting loader-only unknown-width semantics in the PE service DTO boundary if the Core type contract need not change.

## Final Outcome

- This increment fixes two PE relocation identity hazards and adds regressions for them. All PE tests pass.
- The overall PSM goal and P1 gate remain incomplete. Remaining P1 work includes proving identity through every supported loader ingestion path, covering machine-specific PE relocation equations without false precision, and establishing stable Low P-code identity when addresses are outside the current mapped-region inventory. The broader P0-P12 plan remains active.
