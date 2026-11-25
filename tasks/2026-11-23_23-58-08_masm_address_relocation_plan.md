# MASM Reference-Driven Address Relocation Plan — Execution Report

## Task Statement

Create a new detailed English Markdown implementation plan in `C:\RE\wt\masm-compileability-base\re`, treating the old plan as out of scope. Base the plan on `tasks/2026-11-23_23-27-59_masm_absolute_address_case_inventory.md` and cover all grouped cases from its 28 `[1400` matches. Incorporate the user's attached proposal and preferences for `IMAGEREL` and `__ImageBase`. Continue the current substitution/materialization pipeline without a separate assembly-analysis layer. Preserve the existing instruction stream: do not add, remove, replace, or reorder instructions. Modify only reference-proven address operands, and never infer that an unreferenced number is an address. Resolve exact globals and interior fields/elements using existing references and global extents. Rebuild the demonstrated switch table from its references and existing labels using image-relative entries. Include compileability-focused tests and acceptance criteria; runtime equivalence is explicitly outside this foundation task.

## Execution Timeline

- 2026-11-23 23:58:08 UTC — Began the task and created this execution report in the requested worktree.
- Approximately T+4 minutes — Read the current MASM renderer/backend reference substitution, the case inventory, and the attached proposal. Confirmed the existing renderer accepts instruction references and currently performs exact literal replacement.
- Approximately T+6 minutes — Checked official Microsoft MASM/PE documentation for `IMAGEREL`, COFF image-relative relocations, `EXTERN`, and the ML64 compile/link workflow. The plan marks exact operand grammar as a required toolchain-fixture check.
- Approximately T+8 minutes — Drafted the plan with address-evidence rules, bounded owner lookup, rendering rules for every inventory group, jump-table relocation, tests, manual migration E2E criteria, and performance constraints.
- Approximately T+9 minutes — Initial attempt to write the long plan through one PowerShell command failed because Windows rejected the oversized process command line (OS error 206). A second patch attempt failed at JavaScript parsing because Markdown backticks conflicted with a template literal. Neither attempt changed repository files. Switched to `apply_patch` with a comment-delimited payload and wrote the document successfully.
- Approximately T+16 minutes — Validated plan sections, address-case coverage, and repository links. The first link check found that the MASM test file is under `tests/masm/`; corrected the plan link after locating it with `rg --files`.
- 2026-11-24 00:17 UTC — Updated this report and performed the final documentation-only review.

## Implementation Details

Created [the new implementation plan](masm_reference_driven_address_relocation_plan.md). It extends the current design conceptually through `ResolvedReference`, instruction references, global snapshots, and the existing renderer/backend path. It proposes minimal owner/addend metadata and a tiny per-function image-base register fact rather than a separate analysis subsystem.

The plan covers image-base anchors, `__pioinfo` and `module_handles_2` indexed accesses, the two `acrt::initial_multibyte_data` interior references, `_rdataCastGuardVftablesA`, exception/type metadata, type-info arguments, indexed-write bases, paired helper/API pointers, and the `_iob`-adjacent pointer. It proposes reference-proven `__ImageBase + RVA` as a compileability fallback when an in-image target lacks a global owner, while explicitly not claiming runtime layout equivalence.

The switch-table section requires the eight ordered four-byte entries to come from references and existing code labels, emits `DD IMAGEREL` records in the read-only section, and changes only the current load displacement. It also requires a pinned ML64 fixture to validate the exact MASM syntax and COFF relocations before relying on it.

## Problems and Resolutions

- The first large `Set-Content` command exceeded Windows' process command-line limit (OS error 206). Replaced it with a direct patch payload; no source or user data was changed by the failed attempt.
- The first patch payload used an unescaped JavaScript template literal, so embedded Markdown backticks caused a syntax error. Reframed the payload as a function comment and applied it successfully.
- The first documentation-link check assumed the MASM unit test was directly under `tests/`. `rg --files` found the actual `tests/masm/masm_materialization_tests.cppm` path; corrected the plan link and verified it exists.
- One validation run found the worktree's pre-existing staged case-inventory report. It was left untouched; the new plan and execution report are the only task outputs added by this task.

## Validation

- Read the full case inventory and attached proposal; the plan includes the grouped switch/global-array, direct interior-global, named metadata, paired pointer, and unresolved-owner cases.
- A Python check confirmed the new plan is present, has 12 top-level sections, and includes all distinctive inventory addresses/symbol groups checked (`0x1400171F8`, `0x1400172F9`, `0x140013A00`, `0x1400153E8`, `0x140017A30`, `0x140018030`, `0x14000D31C`, `0x14000D2E8`, `0x14000D300`, `0x140010F08`, `0x140010F20`, `0x140017828`, `__pioinfo`, and `module_handles_2`).
- Verified the inventory, renderer, backend RPC, and corrected MASM test links resolve to existing files.
- Reviewed the plan's explicit safeguards: references are mandatory evidence; interior ownership requires extent containment; instruction count/order is invariant; unresolved cases are diagnosed; table targets must map to existing labels.
- No build, gtest, migration profile, or E2E compile was run. This task requested a plan only, and adding/running tests is not part of plan authoring. Those checks are implementation acceptance criteria in the plan.
- No source code or database schema was changed.

## Performance and Process Reflection

Wall-clock duration was approximately 19 minutes, from 23:58:08 UTC on November 23 to about 00:17 UTC on November 24. Estimated effort: about 6 minutes investigating repository/inventory/attachment and official toolchain references; about 9 minutes drafting and applying the plan; about 3 minutes validating coverage/links and correcting the test path; and about 1 minute updating the report. External-document lookup took under a few seconds. No builds or test commands were run, so their duration and run count are zero. Two document-write attempts failed in under one second each due to command construction/tooling, then were resolved without repeated builds. No agents or parallel worktrees were used. For similar long documents, writing through a patch payload from the start avoids Windows command-line limits and embedded-template quoting retries.

## Final Outcome

Completed the new English plan at `tasks/masm_reference_driven_address_relocation_plan.md` in the requested worktree. It is based on the inventory and attached proposal, retains the current reference substitution pipeline, prioritizes compileability, uses `IMAGEREL`/`__ImageBase`, preserves current instructions, covers all grouped examples, and includes unit/integration and manual migration-profile compile/link acceptance criteria. Exact ML64 expression support remains a required implementation-time fixture validation; the plan does not claim runtime equivalence or assert that those toolchain forms were executed during this documentation task.
