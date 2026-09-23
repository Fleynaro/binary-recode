# Execution Report: Decompiler Module Line Counts

## Task Statement

Count the physical source lines in every C++ module file under `services/decompiler/src/` and present the modules ranked by size so the user can assess whether implementation code is evenly distributed. Include each module in the result, identify the largest modules, and explain the counting convention. This is a read-only measurement task; do not modify source or build configuration.

## Execution Timeline

- 2026-09-23 21:00:26 UTC: Task start; created this report before source inventory.
- 2026-09-23: Enumerated `.cppm` files under the decompiler source tree and measured each file's physical line count.
- 2026-09-23: Ranked the results and prepared an interface/implementation size comparison; no repository code was changed.

## Implementation Details

- Scope: all `*.cppm` files below `services/decompiler/src/`, including the primary module facade, the twelve exported interface partitions, sibling named modules, nested CLI modules, and private implementation units.
- Counting convention: physical lines reported by the line-numbered Read tool; requesting offset 100,000 returns the exact total line count without emitting file contents. Blank lines and comments count.
- Source edits, CMake changes, and builds: none.

### Ranked `.cppm` Files

All 46 current C++ module files under `services/decompiler/src/` are included, sorted by descending physical line count.

| Rank | Module file | Lines |
|---:|---|---:|
| 1 | `interface_actions.cppm` | 33,813 |
| 2 | `interface_runtime.cppm` | 28,771 |
| 3 | `interface_dataflow.cppm` | 6,755 |
| 4 | `fspec.cppm` | 5,495 |
| 5 | `type.cppm` | 4,928 |
| 6 | `interface_pcode.cppm` | 4,792 |
| 7 | `interface_analysis.cppm` | 3,526 |
| 8 | `interface_prototypes.cppm` | 3,496 |
| 9 | `grammar.cppm` | 3,260 |
| 10 | `database.cppm` | 3,210 |
| 11 | `decompiler_impl.cppm` | 2,714 |
| 12 | `jumptable.cppm` | 2,712 |
| 13 | `interface_rendering.cppm` | 2,544 |
| 14 | `typeop.cppm` | 2,422 |
| 15 | `blockaction.cppm` | 2,374 |
| 16 | `varnode.cppm` | 1,958 |
| 17 | `interface_datatypes.cppm` | 1,810 |
| 18 | `interface_serialization.cppm` | 1,794 |
| 19 | `varmap.cppm` | 1,697 |
| 20 | `merge.cppm` | 1,696 |
| 21 | `modelrules.cppm` | 1,545 |
| 22 | `interface_foundation.cppm` | 1,459 |
| 23 | `signature.cppm` | 1,290 |
| 24 | `interface_address.cppm` | 1,244 |
| 25 | `unionresolve.cppm` | 1,241 |
| 26 | `op.cppm` | 1,199 |
| 27 | `prettyprint.cppm` | 1,141 |
| 28 | `marshal.cppm` | 1,091 |
| 29 | `address.cppm` | 1,088 |
| 30 | `interface_memory.cppm` | 1,081 |
| 31 | `dynamic.cppm` | 788 |
| 32 | `printlanguage.cppm` | 781 |
| 33 | `decompiler.cppm` | 742 |
| 34 | `space.cppm` | 654 |
| 35 | `rangeutil.cppm` | 650 |
| 36 | `cover.cppm` | 622 |
| 37 | `override.cppm` | 581 |
| 38 | `cast.cppm` | 543 |
| 39 | `graph.cppm` | 498 |
| 40 | `comment.cppm` | 366 |
| 41 | `paramid.cppm` | 348 |
| 42 | `emulateutil.cppm` | 329 |
| 43 | `block_switch.cppm` | 272 |
| 44 | `emulate.cppm` | 134 |
| 45 | `printc.cppm` | 102 |
| 46 | `ghidra_decompiler.cppm` | 28 |

### Distribution Summary

- Total: 139,584 physical lines across 46 `.cppm` files.
- Mean: 3,034.4 lines per file; median: 1,267 lines.
- Range: 28-33,813 lines, a 1,207x largest-to-smallest ratio.
- The twelve exported interface partitions account for 91,085 lines (65.3%); the two largest (`interface_actions.cppm` and `interface_runtime.cppm`) account for 62,584 lines (44.8% of the full source tree).
- The current split is not even: the distribution is strongly right-skewed, with two high-level aggregation partitions much larger than the remaining modules.

## Problems and Resolutions

- None encountered. The line-count measurement is read-only.

## Validation

- Inventory source: `Glob` over `services/decompiler/src/**/*.cppm`, covering root and nested source modules.
- Count source: line-numbered Read offsets beyond each file's end; the tool reported the exact file total for each path. Counts were sampled from the separated worktree after the refactor/brace cleanup.
- A final status check confirms this task introduced no source/build-file changes.

## Performance and Process Reflection

- Total wall-clock duration: 4 minutes 58 seconds (21:00:26-21:05:24 UTC).
- Search/count/report work was performed in one read-only pass; no build or test wait was required.
- The count includes blank/comment lines because the user asked for file-size distribution, not executable-code-only LOC. Parsing AST or excluding comments would answer a different metric.
- No agents, retries, worktree conflicts, or duplicated work were involved.

## Final Outcome

- Complete. The full ranked list and distribution metrics are recorded above and are ready to present.
