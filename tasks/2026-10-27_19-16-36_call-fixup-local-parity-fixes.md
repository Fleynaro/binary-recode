# Call-Fixup Installer Local Parity Fixes

## Task Statement

Implement the confirmed local Call-Fixup Installer fixes CFI-006, CFI-007, and CFI-008, plus the local portion of CFI-002, in `C:\RE\wt\analyzer-oracle-min\re`. Re-verify the relevant Ghidra 12.3 Java source. Work only within `services/analyzers/call_fixup_installer` for source, tests, README, GHIDRA_PORT, and review changes; do not edit shared infrastructure, registration, other analyzers, or root profiles. Preserve the current native descriptor, priority, and triggers pending the coordinator's scheduler migration. Do not implement shared/scheduler findings CFI-001, CFI-003, CFI-004, or CFI-005; state their required APIs separately.

Use existing shared APIs to preserve an already assigned call fixup, avoid setting the independent function no-return flag solely from a terminal fixup, avoid creating synthetic primary symbols, and match compiler target names in Java's exact/underscore precedence. Add focused regression tests. Existing tests that assert behavior contradicted by Java may be updated only with the discrepancy explained and the main agent notified; do not weaken assertions to make code pass. Use `apply_patch` for manual edits. Do not run builds, tests, CMake, Ninja, analyzer CLI, format, or tidy; the main agent owns serialized validation. Update the original audit report with implemented versus unverified status. Create and maintain an English execution report with the actual UTC start time.

## Execution Timeline

- 2026-10-27 19:16:36 UTC — Captured task start time with `(Get-Date).ToUniversalTime().ToString('yyyy-MM-dd_HH-mm-ss')`; confirmed current HEAD is `f9c6dbf4` and read existing CFI audit, implementation, tests, and documentation.
- 2026-10-27 19:16 UTC — Re-read `CallFixupAnalyzer.addedCore`, target matching, no-return branch, and `setNoFallThru`; informed the coordinator that an existing focused test asserts Java-incompatible no-return mutation and synthetic-symbol behavior, and will be updated to explicit Java parity expectations.
- 2026-10-27 19:17–19:20 UTC — Updated local rule matching, existing-fixup preservation and caller terminal-flow decisions; added focused regression scenarios; synchronized README, GHIDRA_PORT and original CFI audit with fixed, partial, and pending status.
- 2026-10-27 19:21 UTC — Reviewed authorized diffs and ran `git diff --check` for the Call-Fixup module and this task report. It passed with only repository LF-to-CRLF working-copy warnings. Notified the coordinator of changed tests and the remaining shared API needs.

## Implementation Details

- [Call-Fixup Installer source](../services/analyzers/call_fixup_installer/src/call_fixup_installer.cppm) now preserves any nonempty attached fixup, uses its stored fallthrough state for repair, and no longer sets `Function::no_return` from `CallFixupRule::no_return` or creates a synthetic `call_fixup` symbol. Reference-event handling also recognizes an attached terminal fixup while retaining the existing descriptor contract.
- Target normalization now removes every `libID_conflict_` occurrence, matching Java `String.replace`; rule lookup probes exact, `_`, then `__` spellings so vector ordering cannot override specificity.
- [Focused tests](../services/analyzers/call_fixup_installer/tests/call_fixup_installer_tests.cppm) cover the corrected no-return/symbol expectations, pre-existing fixup preservation, repair using an existing terminal fixup without a matching target rule, and exact-name precedence over an earlier underscored mapping.
- [README](../services/analyzers/call_fixup_installer/README.md), [port evidence](../services/analyzers/call_fixup_installer/GHIDRA_PORT.md), and [CFI parity audit](../services/analyzers/call_fixup_installer/review/2026-10-27_18-41-41_ghidra-12.3-parity-audit.md) now distinguish implemented local behavior from unverified and shared-dependent behavior.
- No shared infrastructure, registration, other analyzer, or root profile was changed. CFI-001/003/004/005 remain pending; arbitrary existing payload resolution for CFI-002 also awaits a shared compiler-spec API.

## Problems and Resolutions

- Resolved the incompatible `AppliesCompilerSpecRule` expectations by informing the coordinator, confirming Java's behavior at `CallFixupAnalyzer.java` lines 99–125, and changing the assertions to require installed function metadata while preserving false no-return state and an empty symbol collection. This is a behavior correction, not weakened coverage.
- The authorized shared API exposes a stored fixup name and fallthrough bit but no general payload lookup. Preserved and used the existing stored metadata; documented that full payload resolution, including Java's null-payload fallthrough default, remains pending shared compiler-spec integration.

## Validation

- `git diff --check -- services/analyzers/call_fixup_installer tasks/2026-10-27_19-16-36_call-fixup-local-parity-fixes.md` — run once; passed with line-ending conversion warnings only.
- Manual source review — run once; reviewed changed analyzer logic, each new/changed test assertion, README, GHIDRA_PORT, and audit status. Java source was re-read directly; no dynamic run was attempted.
- Builds/tests/CMake/Ninja/CLI/format/tidy — each run zero times by instruction. Main-owned focused validation remains pending: `build.bat analyzer --test --gtest_filter=CallFixupInstallerAnalyzerTest.*`; cases are `AppliesCompilerSpecRule`, `ReadsCompilerSpecMappingFromAnalysisOptions`, `PreservesExistingFixupForMatchedTarget`, `RepairsCallerForExistingTerminalFixup`, `PrefersExactTargetNameOverUnderscoreFallback`, and `DoesNotGuessMissingCompilerSpecRules`.

## Performance and Process Reflection

- Wall-clock duration: approximately 8 minutes (19:16:36–19:24:34 UTC final review). Estimated time split from the interaction timeline: investigation/Java recheck about 1 minute 45 seconds; implementation and doc/report updates about 5 minutes 20 seconds; final source/diff review and coordinator update about 53 seconds. No test/build wait time.
- Each test/build command duration: 0 seconds because none was run; total build/test command count is zero. `git diff --check` was run once and completed during final review; exact elapsed time was not separately captured. No failed command, retry, setup delay, conflict, or duplicated implementation work occurred. Concurrent agents changed other module/shared paths in this worktree; those edits did not overlap the authorized Call-Fixup paths and were left untouched.
- The focused analyzer test filter is proposed instead of the full suite because all code changes are module-local and the main agent owns build serialization.
- A similar task would be faster with a shared payload-resolution API that distinguishes existing fixup identity/fallthrough from independent no-return state, plus a module-local test fixture helper for synthetic instructions.

## Final Outcome

Implemented local fixes for CFI-006/007/008 and the available-API portion of CFI-002. Focused tests and documentation are updated. The current descriptor priority/triggers are intentionally unchanged. CFI-001/003/004/005 remain unimplemented pending shared scheduler, flow semantics, reverse-thunk lookup, and listing damage-repair/notification APIs; CFI-002's arbitrary payload resolution also remains pending. All build/test validation is pending the main agent; no runtime parity claim is made.
