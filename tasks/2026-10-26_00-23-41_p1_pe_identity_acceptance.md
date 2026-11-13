# P1 PE Image Identity Acceptance

## Task Statement

Continue the active Program Semantic Model implementation in [the design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Verify whether the PE-loader-to-Global-DFG path proves P1 requirements for complete image identity, relocation-normalized identity, and stable Low P-code node references across rebasing. Audit the integration tests against the acceptance gate; add missing checks where evidence reveals a gap; preserve explicit partial or unknown outcomes for incomplete loader data; update the plan with verified scope; and run focused validation. Keep the overall PSM goal active unless every plan gate is proven complete.

## Execution Timeline

- 2026-10-26 00:23:41 UTC — Created this report before the PE identity acceptance audit.
- 2026-10-26 00:24–00:27 UTC — Rechecked the current dirty worktree, P1 acceptance text, PE image bridge, loader contracts, and the integration cases for mapped entries, image gaps, relocation handling, and coverage.
- 2026-10-26 00:27 UTC — Confirmed `IPELoader` is the only current executable-image loader contract; `PrimaryBinaryLoader` uses the PE service. The class-recovery source-manifest adapter is currently exercised directly by tests, not wired into runtime project loading.
- 2026-10-26 00:28 UTC — Added a regression for both supported PE base-relocation formulas at the preferred, upward-rebased, and downward-rebased bases.
- 2026-10-26 00:28 UTC — First focused run exposed an invalid test assumption that a PE snapshot would contain only the two synthetic relocations. The fixture contributes over a thousand real records; narrowed the assertion to the two exact synthetic places.
- 2026-10-26 00:29 UTC — Focused validation passed all six loader identity integration cases; updated the P1 plan with the covered scope and remaining gaps.

## Implementation Details

- Added `SupportedRelocationFormsUseWidthModularBaseDelta` in [class_recovery_loader_identity_integration_tests.cppm](../services/class-recovery/tests/class_recovery_loader_identity_integration_tests.cppm). It places a known-width HIGHLOW (PE relocation type 3, four bytes) and DIR64 (type 10, eight bytes) over exact bytes from a safe fixture region. It checks the effective target with modular arithmetic at the preferred base, an upward rebase, and a downward rebase.
- Existing cases in that file continue to verify every HIGHLOW/DIR64 record present in the actual fixture, module-relative function/node identity across rebasing, source-data coverage and relocation-normalized image identity, an RVA gap with no exact region row, partial inventory rejection, and conservative handling of unsupported/unknown-width relocation records.
- Updated the P1 history in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The gate remains open: runtime project loading does not currently invoke the PSM source-manifest builder, and an address outside every supplied module mapping has no independent stable source coordinate and intentionally keeps absolute fallback identity.

## Problems and Resolutions

- **Invalid test count assumption:** The initial test expected the snapshot to contain exactly two relocations. The real PE fixture contains more than one thousand records. The implementation was not at fault; the test now locates and validates the exact two synthetic relocation places without constraining unrelated fixture records.
- **P1 is not fully closed:** Stable module-relative identity is proven for addresses inside the supplied image extent, including gaps in exact byte-region inventory. The service cannot safely infer a stable source coordinate for a function outside every module mapping from its body digest or opaque entity label. The runtime/project loader path also does not yet build and pass the PSM source manifest. These remain explicit follow-up requirements rather than guessed identities.

## Validation

- `.\build.bat class_recovery_loader_identity --test` — five runs during this report's task window. The first three incremental runs passed the then-current five-case CTest target (reported durations: 12.65 s, 12.20 s, and 11.43 s). The fourth run compiled successfully but failed the newly added case on its incorrect exact-count assertion (13.68 s). After correcting the assertion, the fifth run passed all six cases (11.74 s; CTest itself 0.15 s).
- `git diff --check -- services/class-recovery/tests/class_recovery_loader_identity_integration_tests.cppm todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` — passed. Git emitted only its expected LF-to-CRLF normalization warning for the plan file.
- Targeted trailing-whitespace scan of the changed test and plan — no matches.
- Loader inventory searches across `core/contracts`, `services`, and `runtime` — found `IPELoader` as the current executable-image loader contract and `PrimaryBinaryLoader` using the PE service. Runtime PSM-manifest ingestion was not found.
- The full class-recovery suite and full PSM gates were not run; this increment changes one focused integration test and leaves the overall PSM implementation incomplete.

## Performance and Process Reflection

The task ran from 00:23:41 through approximately 00:29:45 UTC, about 6 minutes 4 seconds. Investigation and current-state verification took about 2.5 minutes; editing and updating documentation took about 1 minute; five target builds/tests consumed about 61.7 seconds total; remaining time was spent reviewing diffs and recording results. The focused target was appropriate because only the PE identity integration fixture changed. One failed run cost 13.68 seconds and exposed an over-constrained test assertion; inspecting the real fixture's relocation inventory led to a precise fix without broadening the test. No full build, full suite, agents, worktree creation, or format/tidy tools were used. A similar audit would be faster if test helpers exposed a small explicitly synthetic relocation-only image fixture, though retaining at least one real-PE integration case remains useful.

## Final Outcome

The current PE relocation formulas are now directly tested for both supported widths and both rebase directions, and the focused integration target passes 6/6 cases. P1 and the overall Program Semantic Model goal remain active: automatic runtime/project source-manifest ingestion and stable identities for addresses outside all known module mappings are not yet implemented or proven. No unrelated worktree changes were modified.
