# Address-Backed Global Declarations

## Task Statement

Implement the remaining undeclared address-backed global fixes identified by the latest continuation in `C:\RE\re`, using the current inventory in [the no-PDB compiler error report](2026-11-21_13-50-05_test-analyzers-no-pdb-compiler-errors.md). The requested scope includes every remaining C2065 diagnostic and its cascading C2593 diagnostics. Correctly account for label-only symbols such as `heap*` and `output_only_global`, which can be renamed despite lacking a registered declaration owner, and for `DAT_` SIMD constants whose source provenance points to interior offsets in the same native object. Confirm differing direct-address and field provenance before assigning declarations.

Make a narrow fix based on exact native RAM provenance and proven storage widths/owners. Preserve existing valid output. Do not put fixture names or addresses in production logic and do not edit generated fixtures. The implementation owner is `runtime/rpc/service/source/function_artifact_builder.cppm`, `runtime/rpc/backend_source_rpc_globals.cppm`, and related global-discovery code/tests as needed. Avoid called-function and ABI code. Coordinate through the shared board before editing `source_text_rewriter.cppm` or shared README/version files; version files belong to the main agent.

Add unit tests and appropriate integration coverage with the required meaningful English comments. Maintain this execution report throughout the task. Do not run builds, live RPC, or profiling because the main agent owns those validations. Read-only SQL or fixture/oracle inspection is allowed. Preserve unrelated worktree changes, do not commit, and report edited files and exact test filters.

## Execution Timeline

- 2026-11-21 22:40:53 UTC: Began by checking shared-board coordination, worktree status, the current compiler inventory, and existing focused test/source paths. The worktree already contained an unrelated untracked execution report; it was preserved.

## Implementation Details

Implementation has not started. Initial inventory points to global artifact discovery and global-owner/header membership as the likely boundaries; these will be confirmed against current code and native source provenance before editing.

## Problems and Resolutions

- No implementation blockers identified at task start. The shared worktree contains an unrelated untracked report, which will remain untouched.

## Validation

- Initial read-only inspection: current worktree status, compiler inventory report, and focused global-artifact/global-resolver file paths.
- No builds, tests, live RPC, or profiling have been run, per the task constraint.

## Performance and Process Reflection

- Wall-clock duration at task start: 0 minutes. Editing, build, test, and wait durations will be recorded when measurable. No build or test will be run by this task; focused test filters will be recorded for the main agent to execute.

## Final Outcome

Pending implementation and source-level validation. The main agent will own builds/live RPC/profiling. No fixture generation output or version files will be modified by this task.
