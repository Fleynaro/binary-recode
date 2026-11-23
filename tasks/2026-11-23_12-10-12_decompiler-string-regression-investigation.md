# Native Decompiler String Regression Investigation

## Task Statement
Determine which recent commit caused the native-decompiler regression from a string to `(int1*)(std_::bad::exception::vftable + 2)` in the staged `FUN_1400088B8.md` and `FUN_14000819C.md` integration reports. Inspect Git history and diffs, and consult original Ghidra sources under `GHIDRA_SOURCE_DIR` where useful. Identify the root-cause code and safest fix that preserves previous fixes. Keep all project sources, snapshots, and other files read-only; do not run builds or tests because validation belongs to the root agent. Send actionable evidence early through the shared board and conserve tokens.

## Execution Timeline
- 2026-11-23 12:10:12 UTC: Began repository/history investigation. Observed that both named integration reports are staged modifications and a separate investigation report already exists; preserve all such pre-existing changes.
- 2026-11-23 12:10 UTC: Compared staged report diffs and identified the common wrong-pointer rendering; sent the snapshot evidence to the root session through the shared board.
- 2026-11-23 12:12 UTC: Traced pointer-container logic with Git history/blame, inspected the original Ghidra `ActionConstantPtr::isPointer`, and sent the implicated commit hunk and safe-fix boundary to the root session.
- 2026-11-23 12:14:01 UTC: Finished source/history review and verified worktree status. No implementation or snapshot files were changed by this investigation.

## Implementation Details
- The direct regression is commit [`9a5cc43ea`](../services/decompiler/src/interface_actions.cppm#L28278), `fix(decompiler): resolve referenced globals in migrated output` (2026-11-21). In `ActionConstantPtr::isPointer`, that commit replaced a no-high-pointer exception requiring a non-null container at the exact address and an array type with a broad exception for any containing `TYPE_ARRAY`. That admits offcut addresses inside non-character arrays; when an address for a string literal falls within a named vtable array, the decompiler can print the vtable symbol plus an offset instead of preserving the string literal.
- The staged [`FUN_14000819C.md`](../tests/integration/reports/native-function-report-generation/FUN_14000819C.md) changes `(this_->_Data)._What = "bad exception"` into `(int1*)(std_::bad::exception::vftable + 2)`. [`FUN_1400088B8.md`](../tests/integration/reports/native-function-report-generation/FUN_1400088B8.md) similarly changes the default return from `"Unknown exception"` into the base exception vtable plus offset. Their low-p-code shows the relevant address constants, while the decompiled C shows the erroneous name resolution.
- Before `9a5cc43ea`, the same guard required `entry->getAddr() == rampoint` for the array exception. This retained the earlier exact-start typed-array behavior while refusing offcuts; the commit's provider-side reference and typed-label features are separable and need not be reverted wholesale.
- The safest narrow fix is to restore the exact-address condition for the typed-array exception. Preserve any needed direct-reference feature by separately allowing only explicit, request-scoped reference evidence at the proven exact target; do not let a containing vtable array authorize arbitrary interior addresses. Review the existing stash proposal carefully: its test explicitly expects these two string literals and no `vftable + 2`, but the broad typed-array bypass itself should not remain unless its revised provider inputs make offcut matching impossible.
- Original Ghidra source [`coreaction.cc`](GHIDRA_SOURCE_DIR/Ghidra/Features/Decompiler/src/decompile/cpp/coreaction.cc#L1153) first rejects addresses for which `highPtrPossible(1)` is false. After a possible symbol-container hit, it allows an offcut only for character arrays (`#L1157-L1169`). This supports retaining high-pointer gating and the character-array-only interior-string rule rather than allowing arbitrary vtable-array offcuts.
- The staged snapshots and another in-progress task report were present before this investigation. This report was created as a separate file; all those files and the existing stash were left untouched. The root session was notified early with the snapshot evidence, then with the exact `9a5cc43ea` hunk and fix boundary.

## Problems and Resolutions
- One read-only PowerShell shell pipeline attempted `rg`, which is not available on this environment's shell `PATH`. No project state changed. Git history/blame output, repository `Grep`, and direct source reads provided the needed evidence instead.
- Multiple task reports and staged snapshots were present concurrently. None were overwritten or modified; final status shows only this report was added by this investigation.

## Validation
- Read-only checks: `git status --short --branch`; staged report diff; `git log`, `git show`, and `git blame` for decompiler history; source searches/reads; and original Ghidra source inspection.
- Final `git status --short --branch` showed the two staged snapshots and two other untracked task reports already present at task start/during concurrent work, plus this new report. No implementation files or snapshots were changed by this worker.
- Builds and tests were intentionally not run, as requested; validation ownership remains with the root session.

## Performance and Process Reflection
- Wall-clock duration: 3 minutes 49 seconds (12:10:12–12:14:01 UTC). Estimated active time: about 3 minutes investigating history/source and under 1 minute creating/updating this report and sending two board updates. No build/test time or waiting time.
- One shell inspection pipeline failed because `rg` was unavailable; recovery via Git output and dedicated repository tools took an estimated 10–20 seconds. No retry of that shell pipeline was needed. No build/test commands were run, as explicitly prohibited.
- No worktree or merge conflict occurred. Other task reports appeared concurrently and were kept distinct and untouched. Early board updates reduced duplicated investigation for the root agent.
- A similarly scoped investigation could be faster by starting with `git blame` on the exact guard, then checking the prior version and Ghidra behavior before broad commit browsing.

## Final Outcome
- Root cause identified at the broadened offcut-array acceptance in `9a5cc43ea`, with supporting staged-output evidence and original-Ghidra behavior. Recommended repair is to restore the exact-address typed-array condition while preserving the new provider/reference feature via precise evidence rather than broad container matching.
- No implementation or snapshot edits, builds, or tests were performed. The root session owns repair and validation.
