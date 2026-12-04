## Task Statement

Inspect why a generated continuation file such as `rdata_part_2.inc` declares `EXTERN recode_rdata_start:BYTE` even though it is included by the preceding part after the root section start is defined, and remove redundant declarations for symbols defined anywhere in the current section's include chain. Keep `EXTERN` declarations for symbols belonging to other sections or external objects. The user attached a screenshot showing the `.inc` header, this `EXTERN`, the section body, and `CHECK_OFFSET recode_rdata_start, ...` references.

## Execution Timeline

- 2026-12-03 00:24 UTC - Started read-only review in the MASM data-sections worktree; confirmed the previously canceled policy patch is absent from the working tree.
- 2026-12-03 00:24 UTC - Located the declaration emission and chained-include checks; investigating MASM's behavior for an external declaration after the symbol's definition in the containing translation unit.
- 2026-12-03 00:25 UTC - Confirmed with installed `ml64` that `EXTERN recode_rdata_start:BYTE` after a prior `PUBLIC` definition fails with A2005; `EXTERNDEF` or no declaration assembles.
- 2026-12-03 00:26 UTC - User clarified other-section externals must remain extern and authorized removing the redundant current-section declaration.
- 2026-12-03 00:27 UTC - Updated the section renderer to distinguish symbols defined anywhere in the section from true external targets; retained external declarations for names absent from the current section.
- 2026-12-03 00:28 UTC - Added regression assertions and passed the focused section-chain test. A first standalone assembler probe used an incorrect expected offset (8h instead of 10h); corrected the test fixture and confirmed the chain assembles with the external declaration for `outside_global` intact.
- 2026-12-03 00:30 UTC - Reviewed the final diff and passed `git diff --check`.

## Implementation Details

The renderer emits `INCLUDE asm\\rdata_part_N.inc` at the end of each non-final part. Since includes are textual, all part definitions share one MASM assembly module. The renderer previously built a part-local `defined_names` set and used it to decide which relocation targets needed `EXTERN`. That incorrectly classified globals defined in another part of the same section as external. It also explicitly added the current section's start anchor to `external_names` for every continuation because each continuation uses it in `CHECK_OFFSET`.

Changed [`data_section_materialization.cppm`](../services/source_materialization/src/masm/data_section_materialization.cppm) to use the already captured whole-section `section_defined_names` when collecting relocation externals. This omits both the current section start anchor and any global defined by another part of this same section. Names absent from the current section remain `EXTERN`, including targets in other sections. Expanded [`data_section_materialization_tests.cppm`](../services/source_materialization/tests/masm/data_section_materialization_tests.cppm) to assert both behaviors, and synchronized [`README.md`](../services/source_materialization/tests/masm/README.md).

## Problems and Resolutions

- The first `ml64` combined-chain probe used `CHECK_OFFSET ..., 8h` although the synthetic preceding part occupied 10h bytes. The assembler correctly reported A2054 for the intentionally wrong expected offset; correcting the test fixture to 10h made it pass. This was probe-data error, not a generator defect.
- A separate negative-control probe with `EXTERN recode_rdata_start:BYTE` after its `PUBLIC` definition failed with `ml64` A2005 `symbol redefinition`, directly reproducing the screenshot issue. The no-declaration variant assembled successfully.

## Validation

- `ml64 /nologo /c` negative-control assembly with `EXTERN recode_rdata_start:BYTE` after a `PUBLIC recode_rdata_start` definition - failed as expected in under one second with A2005 symbol redefinition.
- `ml64 /nologo /c` equivalent include-chain assembly without current-section externals, retaining `EXTERN outside_global:BYTE` and relocations to both a same-section prior-part label and the external target - passed in under one second. An initial probe with the wrong expected offset (`8h`, where the synthetic preceding part occupied `10h`) failed with the expected `.ERRNZ`; it was corrected and rerun successfully.
- `.\\build.bat source_materialization --test --gtest_filter=MasmDataSectionChunking.RendersIndependentChainPartsWithExactByteCoverage` - passed; source-materialization test executable passed in 0.05 seconds, command wall time 27.6 seconds including configure/build.
- `git diff --check` - passed.

## Performance and Process Reflection

Total wall-clock time was approximately six minutes. Investigation and editing took about three minutes; the focused test/build took 27.6 seconds; assembler probes completed under one second each. One intentionally negative `ml64` probe confirmed the duplicate declaration failure, and one synthetic probe was corrected after using an expected offset that did not match its fixture. No parallel worktree changes or conflicts occurred. The focused renderer test exercises include-part external collection; a minimal real `ml64` chain probe verifies assembler behavior independently. The final review and diff check took under one minute.

## Final Outcome

Removed redundant `EXTERN` declarations for both the current section anchor and symbols defined elsewhere within that section's part chain. The renderer still emits `EXTERN` for targets absent from the current section, including other-section symbols. The focused test, real assembler chain probe, and diff check passed. No broader test suite was run because the change is limited to section-symbol external collection.
