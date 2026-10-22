# PSM Continuation: Audit Remaining FunctionWork Payload Lifetimes

## Task Statement

Continue the Program Semantic Model / Class Recovery implementation after checkpoint `ad7d765e`. Audit the remaining per-function `FunctionWork` payloads for their complete consumer sets and last-use boundaries, choose the next safely reclaimable or compactable payload, and implement that change without altering semantic facts, determinism, cancellation, or budget behavior. Add focused regression and lifecycle telemetry, update module documentation and the PSM design ledger, run focused and full Class Recovery VERIFY checks, commit the checkpoint, and continue toward the complete PSM objective.

## Execution Timeline

- 2026-10-22 05:03:27 UTC - Started a follow-on residency audit after releasing consumed preserved call-effect input maps.
- 2026-10-22 05:05 UTC - Audited `address_values_by_function`: it is read only in the inferred type-evidence pass and local operation-relation pass. The latter is the final read; all later dynamic-dispatch, memory-state, normalization, and publication stages use already-materialized facts or other inputs.
- 2026-10-22 05:07 UTC - Replaced the per-function tree map with dense slots and made discovery write directly into the final set, eliminating duplicate set ownership. Added explicit post-relation reclamation and release-span/log instrumentation; the relative-pointer stress case now checks address-role semantics and the release counters.
- 2026-10-22 05:09 UTC - The focused VERIFY wrapper rebuilt the service and dependent test modules, then passed the filtered relative-pointer case and Mermaid validation. Total wrapper time was about 134 seconds; GoogleTest took 0.07 seconds and Mermaid validation 19.89 seconds.
- 2026-10-22 05:10 UTC - The full Class Recovery VERIFY wrapper completed without rebuilding and passed the unfiltered Class Recovery test executable plus Mermaid report validation: 13.67 seconds and 19.62 seconds respectively, 33.32 seconds total CTest time.

## Implementation Details

The next target is the whole-program `address_values_by_function` directory. Its current type is a tree map from dense frozen function indexes to sets of address-expression value IDs. Inventory proves the key domain is exactly `0..work.size()` because `FunctionWork::function_index` is assigned from the sorted vector position, and the map inserts one entry for every work row. One extra copy of each local set is currently made at insertion while the source set remains live for that function's quantity scan. The selected change will store the sets directly in a dense vector slot, moving discovery output into its sole owner; bounds-checked lookup semantics will remain conservative, and the vector/set directory will be released immediately after the final local operation-relation/PHI scan.

The release boundary will report function rows, nonempty functions, exact address-value rows, an explicitly scoped outer-vector-plus-ID-payload estimate (excluding per-set tree-node links/allocator metadata), avoided map rows, and a measured empty remainder. A relative-pointer fixture is suitable regression coverage because its computed address must keep `address_calculation` transformation and its payload field after the directory release.

## Problems and Resolutions

No implementation problem encountered. The dense vector replacement preserves the old map-miss fallback with an explicit index bounds check; the vector row ordering relies only on the already-verified dense work index invariant.

## Validation

`git diff --check` passed before the focused run. `services/class-recovery/build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryStress.RelativePointerKeepsEncodedOffsetAndPointeeViewSeparate` passed both registered checks: the filtered GoogleTest executable (0.07 seconds) and Mermaid report validation (19.89 seconds), 20.09 seconds reported CTest time. Wrapper wall time was about 134 seconds because CMake reconfigured and rebuilt dependent C++ module/test units. The full command `services/class-recovery/build.bat --test --snapshot-mode=VERIFY` passed both registered checks: the unfiltered Class Recovery test executable (13.67 seconds) and Mermaid report validation (19.62 seconds), 33.32 seconds total CTest time. Final diff review and commit remain.

## Performance and Process Reflection

Total wall-clock from 05:03:27 to the last verification at 05:10:34 was about 7 minutes 7 seconds. Investigation, editing, and documentation took roughly 4 minutes 19 seconds; validation took about 2 minutes 48 seconds. The focused wrapper ran once in about 134 seconds and the full wrapper once in about 33.7 seconds. Most focused-run time was CMake/vcpkg reconfiguration and dependent-module rebuild; the full run had no rebuild. Command-runner yields were 30 seconds or less and required only completion checks. The initial code audit examined every map reference before choosing its release point; no retries, agents, worktree conflicts, or duplicated edits occurred. Future similar work is faster if the preserved Ninja graph remains stable across focused wrapper invocations, since fresh reconfiguration caused broad module rebuilds.

## Final Outcome

The address-value map was replaced by direct dense-slot ownership and released after its last consumer. Telemetry, regression coverage, documentation, focused and full VERIFY checks are complete. The estimate intentionally excludes per-set implementation-specific tree-node links and allocator overhead. Commit remains as the final action for this checkpoint.
