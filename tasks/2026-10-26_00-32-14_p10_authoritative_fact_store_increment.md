# P10 Authoritative Fact Store Increment

## Task Statement

Continue implementing the Program Semantic Model and its P10 compact-storage requirements. Inspect the remaining storage and build-time duplication gaps, choose a bounded increment that preserves Global DFG provenance and existing snapshot/query semantics, implement it with focused regression coverage, update the service documentation and design-plan progress, and run the narrowest relevant validation. Do not treat one increment as completion of P10 or the overall PSM objective.

## Execution Timeline

- 2026-10-26 00:32:14 UTC - Created this report before selecting the implementation increment.
- 2026-10-26, elapsed about 2 minutes - Audited the machine-data manifest conversion and found linear module lookup plus repeated per-module scans of every region and relocation.
- 2026-10-26, elapsed about 4 minutes - Changed validated module lookup to binary search and replaced repeated scans and per-module pointer vectors with linear row association and compact index ranges.
- 2026-10-26, elapsed about 5 minutes - Added the maximum 4,096-module integration regression and ran the focused build/test once.
- 2026-10-26, elapsed about 7 minutes - Matched coverage accumulation to the previous stop-at-first-gap behavior, updated module docs and the design plan, and ran the focused build/test again.
- 2026-10-26 00:42:37 UTC - Final scoped `git diff --check` returned exit code 0; only Git's LF-to-CRLF notices were emitted. Current working tree also contains broad pre-existing PSM changes, which were left intact.

## Implementation Details

- [class_recovery.cppm](../core/contracts/class_recovery.cppm) now binary-searches the validated source manifest's canonical address-space/load-base order in `semantic_module_for_address`. Lookup cost is O(log M) rather than scanning all M modules.
- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) associates digest-only machine-data regions and relocations with their module in linear passes. Per-module region and relocation membership is kept as begin/end row indexes into the owning sorted vectors. The previous implementation scanned every row for every module and allocated temporary pointer vectors for each module.
- The added `MaximumModuleManifestAggregatesMachineDataWithoutLosingOwnership` regression in [class_recovery_loader_identity_integration_tests.cppm](../services/class-recovery/tests/class_recovery_loader_identity_integration_tests.cppm) exercises all 4,096 allowed mappings, one region and relocation per module, mapped and unmapped boundaries, exact counts/ownership, incomplete coverage, and the build span's aggregate module count.
- [src/README.md](../services/class-recovery/src/README.md), [tests/README.md](../services/class-recovery/tests/README.md), and the [PSM design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) describe the optimization and its limits.
- No persisted model schema or snapshot shape changed. The published `SemanticProgramDataManifest` still owns its region, relocation, and module vectors; this increment reduces lookup/build work but does not page or compact that manifest.

## Problems and Resolutions

- Module binary search relies on canonical sorting. The source-manifest validator enforces address-space/load-base order and non-overlap; the lookup comment now documents that contract, and the regression checks every module plus before-first and end-of-last boundaries.
- The first aggregation rewrite kept adding region sizes after a coverage gap, while the prior code stopped at the first discontinuity. The implementation was corrected to stop advancing the coverage cursor after the first mismatch, preserving the old completeness result and preventing unnecessary range arithmetic.
- No build or test failures occurred. The first focused build rebuilt a broad C++ module dependency set; the second rebuilt the changed service module and its test consumer.
- Remaining limitation: there is no direct before/after benchmark at one million rows per family. The test exercises the maximum module count with 4,096 rows per family and validates exact behavior, not a representative whole-binary throughput or RSS bound.

## Validation

- `.\\build.bat class_recovery_loader_identity --test` - run twice; both builds and CTest executions passed. The first command took about 135 seconds including module rebuilds and reported 1/1 CTest target passed in 0.24 seconds. The second took about 73 seconds and reported 1/1 target passed in 0.60 seconds.
- The focused executable contains the existing PE loader identity cases and the new maximum-module case. The new case passed in both CTest runs.
- `git diff --check -- core/contracts/class_recovery.cppm services/class-recovery/src/class_recovery_service.cppm services/class-recovery/tests/class_recovery_loader_identity_integration_tests.cppm services/class-recovery/src/README.md services/class-recovery/tests/README.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` - passed; Git emitted only its LF-to-CRLF working-copy notices.
- The complete Class Recovery suite and 200,000-function resource workload were not run because this increment changes only source-module lookup and machine-data manifest aggregation; the focused executable covers those paths directly.

## Performance and Process Reflection

- Wall-clock duration is approximately 10 minutes 23 seconds from the recorded 00:32:14 UTC start to 00:42:37 UTC. This is an estimate from the UTC clock; exact edit/investigation boundaries were not separately timed.
- Build/test work took about 208 seconds across two necessary focused invocations: roughly 135 seconds for the first dependency rebuild and 73 seconds after the coverage-cursor correction. The CTest portions were 0.24 and 0.60 seconds. No validation command failed or needed a retry for a code failure.
- Investigation, implementation, documentation, and review used the remaining roughly 6 minutes 55 seconds. No other agents or worktrees were used. The worktree had many unrelated pre-existing changes; narrow file edits avoided disturbing them.
- The code's asymptotic work is now O(N log M) for address mapping and O(N + M) for module association, where N is the number of region/relocation rows and M is capped at 4,096. The extra scratch is O(M) index/range state, estimated below 0.5 MiB at the module limit on 64-bit builds before allocator overhead; no persistent RAM or disk footprint is added. No measured large-data speedup is claimed.
- A similar increment would be faster with a dedicated synthetic benchmark that separately times mapping and grouping on configurable M/N values, but it should follow only after the current whole-build/resource gates identify this family as material. The present focused integration test gives correctness evidence at the module limit without adding an unmeasured permanent benchmark target.

## Final Outcome

Completed this bounded P10 increment: canonical module lookup is logarithmic, machine-data row association is linear, and the maximum-module integration regression passes. The Global DFG remains the source of machine facts and provenance. The machine-data manifest itself is still resident and vector-backed. P10 remains open for whole-build memory bounds, remaining unpaged facts and proof payloads, source-body eviction equivalence, disk/cancellation failure behavior, snapshot coverage, and measured 200,000-function resource and throughput gates. The overall PSM goal is still active.
