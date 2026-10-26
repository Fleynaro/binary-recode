# PSM P10 Build Residency Hotspot

## Task Statement

Continue the active Program Semantic Model implementation using the latest 200,000-function VERIFY evidence. The current artifact identifies the function-manifest vector as the largest remaining wholly resident metadata directory: 79,634,688 bytes of row capacity for 200,000 functions, excluding per-string allocations. This directory stores function identity, source-body digests, ABI/effect profile references, and byte-order metadata; it is not itself field/type evidence such as a LOAD/STORE observation. Replace it with a compact fixed-row manifest directory and flat text/profile references, page-back its fixed rows and text under the existing bounded application-controlled cache, and preserve owning manifest materialization, deterministic identity, snapshots, query behavior, and mutation semantics. Add focused tests for round trips, eviction, retained-view safety, append/reload, and model copies. Run narrow validation and the representative 200,000-function stress gate. Record structural and process measurements without claiming uncontrolled RSS changes as attributable. Keep P10 open unless all whole-program residency requirements are actually satisfied.

## Execution Timeline

- 2026-10-25 22:05:13 UTC: began after the profile-interning increment passed focused tests and 200k VERIFY, while the measured semantic-build peak remained 6,027,763,712 private bytes and 5,781,000,192 working-set bytes.
- 2026-10-25 22:12:11 UTC: clarified the distinction between canonical semantic evidence (uses, field/bit-range observations, value/type relations, contexts, pointer/lifetime routes, and provenance) and supporting function-manifest metadata; corrected the task wording accordingly.
- 2026-10-25 22:32 UTC: replaced the model's owning function-manifest vector with a compact fixed-row/flat-text table and threaded the new table through spill, snapshots, and service publication. Began paging its rows and text through the existing fact-page store and added a spill regression; focused build is pending.
- 2026-10-25 22:35 UTC: `services/class-recovery/build.bat --test` compiled Core, Global DFG, and the class-recovery library, then failed while compiling existing tests because the compatibility table lacked `front()`. Added owning `front()`/`back()` accessors and changed the one test that intentionally mutates a manifest to use `modify()`; rerun pending.

## Implementation Details

The current [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) requires a paged function manifest, separate string/function identity tables, bounded working sets, and a 200k baseline. The latest [`TwoHundredThousandFunctionInventory.performance.md`](../build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md) accounts 79,634,688 resident bytes in the `functions` table alone, and explicitly excludes nested allocations. `ProgramSemanticModel::functions` now uses [`SemanticFunctionManifestTable`](../core/contracts/semantic_function_manifest_table.cppm), which stores fixed-width rows, one flat text arena, and model-local shared profile dictionaries. Spill integration pages the row and text segments through the existing `SemanticPagedRowView`/fact-store path; profile dictionaries stay resident and are included in spill-threshold accounting. All five build/resume/projection/decode spill call sites pass the manifest table. The focused spill test now checks a page-backed round trip and telemetry.

Terminology clarification: canonical semantic evidence includes operation/value-use observations, field and bit-range accesses, value-flow/type relations, guarded alternatives, points-to/escape/lifetime routes, and provenance handles. A stable function manifest is supporting identity/source metadata, not one of those semantic evidence facts. Rebuildable query postings and derived class/layout summaries are separate layers and must not be conflated with either category.

## Problems and Resolutions

The initial combined inspection command attempted two file paths under `core/contracts/` that do not exist (`address.cppm` and `identifiers.cppm`); the shell reported those read failures, while the later search in the same command still completed. A separate `rg` searched for the ABI modules under `core/contracts/` and found none; the actual modules are under `core/domain/`. No source was changed by either failed search. A PowerShell inspection command also used POSIX `tail`, failed, and was rerun with PowerShell-native selection. The first clean feature build failed because snapshot batch append still targeted `std::vector`; it was changed to the table's `append_from`. The first core test invocation omitted PowerShell's `.` command prefix and failed at shell lookup; the corrected run first exposed a missing direct contract-module import, which was added. Core tests then passed.

The current spill change keeps the profile dictionaries resident because `SemanticFunctionManifestTable` can page only its fixed rows and flat text. Their capacity and payload are now included in resident estimates and reported separately. Content-interned profile payload size is still an estimate and does not include all allocator/container overhead. Function manifests are supporting identity/source metadata, not the semantic field/value facts described in the design.

## Validation

Prior milestone validation recorded before the current spill integration:

- `services/class-recovery/build.bat --clean` — failed once after about 101 seconds because snapshot batch append used vector-only APIs; the call site was fixed.
- `services/class-recovery/build.bat` — passed after about 95 seconds.
- `build.bat core --test` — command lookup failed in about 0.3 seconds because PowerShell requires `.` for a local script.
- `.uild.bat core --test` — failed once after about 26.8 seconds due to a missing direct import in the new test module; fixed.
- `.uild.bat core --test` — passed after about 53.7 seconds total; CTest reported `core_domain_tests` passed (about 1.05 seconds).

`services/class-recovery/build.bat --test` ran once after the spill integration and failed after about 117 seconds during test-source compilation because `SemanticFunctionManifestTable` lacked `.front()`; the service library compiled successfully. The table now supplies owning `front()`/`back()` reads, and an existing intentional mutation uses the explicit `modify()` API. `git diff --check` passed before that build. Rerun the focused feature build/tests and the diff check before claiming this increment validated. The 200k VERIFY gate has not been rerun, so no current memory improvement is claimed.

## Performance and Process Reflection

Elapsed wall time at the latest check (2026-10-25 22:35 UTC) is about 30 minutes from the recorded start. Investigation/reading has taken an estimated 14-17 minutes; implementation/report edits about 9-11 minutes; build/test waiting about 6.5 minutes including the failed class-recovery attempt, based on measured command durations above. This has involved no agent, worktree, rebase, or merge conflicts. The investigation loop was slower than needed because several broad `Get-Content` slices produced truncated output and required narrower rereads; subsequent edits were split into smaller patches after one large patch failed context matching. The current spill wiring still needs compile/test validation and a 200k gate. A faster follow-up would add the table and its spill test in one focused feature iteration, then run the 200k command once after correctness passes rather than repeatedly inspecting the same large source ranges.

## Final Outcome

The compact function-manifest table and bounded spill wiring are implemented, with a focused regression added. They remain unvalidated after the latest change until the class-recovery feature build/test passes. ABI/effect profiles remain resident, and no 200k post-change performance result is available. This increment does not implement the authoritative semantic evidence-fact index itself; the overall PSM design goal remains active.
