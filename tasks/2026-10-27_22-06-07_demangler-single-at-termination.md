# Execution Report: Ghidra Qualified-Name End-of-Input Parity

## Task Statement

Work exclusively in `C:\RE\wt\analyzer-oracle-min\re`. Main rejected the native parser's overly strict `@@` guard because the original user requires Java parity. Ghidra 12.3 runtime accepted `.?AUunterminated@name1@` as `struct name1::unterminated`; runtime also showed the suggested empty `.?AU` input returns `struct`, so it is not a valid rejection case. Restore the actual Java qualified-name termination state, including end-of-input after a final single `@`. Preserve the malformed-rejection assertion intent by replacing its vector only with a genuinely invalid case verified rejected by Ghidra 12.3 (`.?AW8Mode@scope@@`, invalid enum base code), and add a separate regression accepting the valid single-`@` end-of-input case with exact struct spelling. Do not weaken or remove the rejection contract.

Only edit this demangler module's source/tests/docs/review and this task report. Do not edit shared files. Do not run builds, tests, formatters, or tidy; main runs builds/tests. Any PyGhidra diagnostic must use `scripts/run_ghidra_python.bat` and the specified Ghidra 12.3 runtime. Update previous reports to remove the incorrect claim of intentional stricter behavior. Final response must state files/fixes, Java evidence, focused filters, and that tests were not run.

## Execution Timeline

- 2026-10-27 22:06:07 UTC: Began correction after main's integration review rejected the documented native/Java deviation.
- 2026-10-27 22:07-22:10 UTC: Runtime-verified `.?AU` returns `struct`, so it is not a valid rejection case. Verified `.?AW8Mode@scope@@` throws `MDException`. Extended the temporary wrapper-driven probe to cover `W8`, empty UDT, single-`@` UDT, and template end-of-input forms; template cases also parse successfully.
- 2026-10-27 22:10-22:15 UTC: Restored fragment/qualification end-of-input parsing for plain and template tagged names, retained rejection with W8, and added exact-output acceptance assertions for empty, single-`@`, and template EOI cases. Corrected README/GHIDRA_PORT and the previous review's false divergence claim.
- 2026-10-27 22:16-22:22 UTC: Re-read source/test/docs and focused diffs, corrected both previous execution/review reports, removed the temporary runtime script, and sent main the Java/runtime evidence and ready status. No native builds/tests were run.
- 2026-10-27 22:26:55 UTC: Final focused diff/status/report review completed; the helper forward declaration was added before its first use. No native builds/tests were run.

## Implementation Details

- The previous task's Ghidra 12.3 runtime result for `.?AUunterminated@name1@` is preserved and independently reverified: Java returns `struct name1::unterminated` in strict mode.
- The native parser now walks fragment separators statefully: a second `@` closes qualification, one terminal `@` is consumed at EOI, and EOI after the last fragment completes the qualified name. Template argument parsing uses the same EOI terminator state.
- Ghidra runtime returned `struct` for empty `.?AU`, returned `struct name1::unterminated` for the single-`@` scope, and accepted `.?AV?$Foo@H@@`, `.?AV?$Foo@H@`, and `.?AV?$Foo@H` as `class Foo<int>`. `.?AW8Mode@scope@@` raised `MDException`, so the rejection assertion uses this verified invalid enum base.
- Added the helper declaration before `parse_tagged_type()` to preserve C++ declaration order; no shared API was changed.
- Main-owned staged/unstaged work in the same module and other repositories remains untouched except for the specific local test/docs adjustments authorized here. Main was notified with verified results and the focused filter `MicrosoftDemanglerTest.ParsesGhidraTaggedTypeVector`.

## Problems and Resolutions

- The prior follow-up report and port guide incorrectly called the single-`@` Java-accepted form malformed and described stricter native behavior as intentional. This was a false compatibility claim; both were corrected to document Java behavior and the restored parser state.
- Approximately eight intermediate `apply_patch` attempts failed context verification while editing broad report/document/source hunks. They applied no changes; smaller exact-context patches succeeded. Estimated retry overhead was about three minutes.
- No native builds/tests will be run by this worker.

## Validation

- Ghidra 12.3 PyGhidra diagnostics ran through `scripts/run_ghidra_python.bat` with explicit `GHIDRA_INSTALL_DIR` set to `ghidra_12.3_DEV` and `pyghidra.start(install_dir=...)`; temporary scripts were removed. Runtime output is summarized above.
- Source diff and tests were read after edits; the previous invalid single-`@` assertion is now a W8 invalid-code assertion, and separate exact-output tests cover empty/single-`@`/template EOI behavior. No native build/test was run.
- The helper is declared before use, the temporary script is absent, and focused status is limited to module/report files.

## Performance and Process Reflection

- Actual UTC task start: 2026-10-27 22:06:07 UTC (user-message timestamp).
- Total wall-clock time through source-only review was approximately 20 minutes 48 seconds (22:06:07-22:26:55 UTC). Estimated allocation: about 6 minutes on Java/runtime source evidence, 7 minutes on parser/test changes, and 7 minutes 48 seconds on docs/review/report correction. Two PyGhidra wrapper runs completed; their individual wall time was not separately captured. Native build/test counts and durations are zero.
- No agent or worktree will be created; main owns build/test execution.

## Final Outcome

- The native type parser follows Java's qualified-name EOI behavior for plain and currently supported template names. The preserved rejection assertion uses the Ghidra-verified invalid enum base W8; single-`@` and template EOI are covered separately. The previous intentional-stricter claim was removed from the earlier report/docs. No native test/build result is claimed; main owns validation.
