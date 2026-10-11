# High-Pcode JSON Serialization

## Task Statement

Implement JSON serialization and deserialization for the decompiler's High-Pcode cache using `nlohmann-json`. Extend `RedecompilesFromCachedHighPcodeAfterParameterTypeChange` with JSON as a third cache source alongside the two existing cached re-decompilations, and compare the complete C source produced by the original decompilation and every re-decompilation. Keep code changes within `services/decompiler`; do not change runtime components.

## Execution Timeline

- 2026-10-11 09:47:00 UTC - Started the task and created this report before inspecting implementation or dependency details.
- 2026-10-11 09:49 UTC - Confirmed `nlohmann-json` is already available through vcpkg. Inspected native `Funcdata` serialization and found that the existing decoder restores metadata but not the encoded AST/P-Code tree.
- 2026-10-11 09:53 UTC - Added a versioned JSON cache API, session-bound graph lookup, and serialize/deserialize spans.
- 2026-10-11 10:04 UTC - Ran the clean focused build after changing the CMake target graph. Compilation succeeded; two telemetry assertions failed because custom span outcomes were normalized to `other`.
- 2026-10-11 10:09 UTC - Changed those outcomes to the established `ok` category, moved restore mode to a bounded span attribute, and passed the focused test run (6 selected CTest entries) and a full decompiler run (7/7).
- 2026-10-11 10:14 UTC (approx.) - Extended the cache registry to retain compact function identity and a SHA-256 snapshot digest after a public handle expires. JSON now restores a fresh handle from the retained graph without needing the source handle.
- 2026-10-11 10:16 UTC (approx.) - A focused run found that the tamper test assumed the function name appeared in printable High-Pcode text. Updated it to mutate a plain character in the JSON string while preserving valid JSON; the focused test and full decompiler suite passed.
- 2026-10-11 10:21 UTC - Added an explicit non-null assertion for the restored handle and completed a full decompiler run (7/7).
- 2026-10-11 10:22 UTC - Added rejection coverage for a changed session marker and reran the full decompiler suite (7/7). Updated module and test documentation to describe handle lifetime and session-local limits.

## Implementation Details

- Added `serialize_high_pcode_cache` and `deserialize_high_pcode_cache` to [`decompiler.cppm`](../services/decompiler/src/decompiler.cppm). The versioned JSON envelope stores a session marker, function/body identity, decimal-string addresses, instruction starts, and the readable High-Pcode snapshot. Parsing validates required fields and is capped at 64 MiB.
- Added JSON implementation and telemetry spans to [`decompiler_impl.cppm`](../services/decompiler/src/decompiler_impl.cppm). Each retained graph record now keeps function identity and a SHA-256 digest of its snapshot. Import checks the session marker, function identity, and digest before registering a distinct weakly tracked cache handle. Expired source handles do not prevent import; a new full decompilation of the same function invalidates its previous record.
- Integrated the existing vcpkg dependency directly into the frontend target in [`CMakeLists.txt`](../services/decompiler/CMakeLists.txt).
- Extended [`decompiler_integration_tests.cppm`](../services/decompiler/tests/decompiler_integration_tests.cppm): the complex branch/loop/global/field/call fixture reuses the cache twice directly, serializes it, destroys the original handle, restores a handle from JSON, and renders a third time. Exact complete source assertions cover the initial source and all three typed renders, including `item->value` and `item->mode`. Additional assertions reject altered snapshots, foreign session markers, malformed JSON, and unsupported versions.
- Updated [`README.md`](../services/decompiler/README.md), [`src/README.md`](../services/decompiler/src/README.md), [`tests/README.md`](../services/decompiler/tests/README.md), and [`GHIDRA_PORT.md`](../services/decompiler/GHIDRA_PORT.md) to document the schema, lifecycle, test contract, and current portability boundary.
- The JSON is a reference to a retained native graph, not a cross-process encoding of all `Funcdata` state. The existing `Funcdata::decode` implementation does not restore the AST/P-Code tree emitted by `encodeTree`/`encodeHigh`, so portable graph restoration remains out of scope and is documented as pending.

## Problems and Resolutions

- Telemetry result assertions initially expected custom outcome labels. The existing telemetry API normalizes unknown labels, so successful JSON spans now report `ok` and distinguish import mode with an attribute.
- The first tamper-test implementation searched for the function name inside the human-readable snapshot. That name is not guaranteed to appear there; the test now safely skips JSON escapes and changes a plain character in the snapshot string.
- Several broad patch attempts did not match the current test context. No partial edits resulted; smaller anchored changes applied successfully.
- C++ compilation continues to report four `C4834` warnings from unrelated existing `EXPECT_THROW` tests that discard `[[nodiscard]]` results. They do not fail the build or tests and were not changed as part of this task.

## Validation

- `.\build.bat decompiler --clean --test --gtest_filter=DecompilerFrontend.RedecompilesFromCachedHighPcodeAfterParameterTypeChange` - clean configuration and compilation succeeded, but the fixture initially failed on the two telemetry outcome expectations; the other five selected CTest entries passed. Command duration was approximately 109.25 seconds; CTest reported 0.94 seconds.
- `.\build.bat decompiler --test --gtest_filter=DecompilerFrontend.RedecompilesFromCachedHighPcodeAfterParameterTypeChange` - passed all 6 selected CTest entries after the telemetry fix. Command duration: 41.59 seconds; CTest: 0.20 seconds.
- `.\build.bat decompiler --test` - passed all 7/7 entries before the final negative-case additions. Command duration: 9.65 seconds; CTest: 7.69 seconds.
- `.\build.bat decompiler --test --gtest_filter=DecompilerFrontend.RedecompilesFromCachedHighPcodeAfterParameterTypeChange` - after adding handle-independent JSON import, the first attempt failed because the tamper test searched for a function name absent from the snapshot. Compilation succeeded and the other five selected CTest entries passed. Command duration: 56.90 seconds; CTest: 0.19 seconds.
- `.\build.bat decompiler --test --gtest_filter=DecompilerFrontend.RedecompilesFromCachedHighPcodeAfterParameterTypeChange` - passed all 6 selected CTest entries after fixing snapshot mutation. Command duration: 23.10 seconds; CTest: 0.19 seconds.
- `.\build.bat decompiler --test` - passed all 7/7 entries with the new independent JSON-handle assertions. Command duration: 10.47 seconds; CTest: 7.77 seconds.
- `.\build.bat decompiler --test` - final run after adding the non-null cache-handle assertion and revising source comments; passed all 7/7 entries. Command duration: 52.74 seconds; CTest: 9.32 seconds.
- `.\build.bat decompiler --test` - final run after adding foreign-session-marker rejection; passed all 7/7 entries. Command duration: 44.34 seconds; CTest: 11.22 seconds.
- `git diff --check` - passed with no whitespace errors. Final scope review showed only `services/decompiler` changes plus this required task report; no runtime files changed.
- Formatting and static-analysis wrappers were not run because the repository instructions prohibit them unless explicitly requested.

## Performance and Process Reflection

- Total wall-clock duration was approximately 37 minutes 20 seconds, from 09:47:00 UTC to 10:24:20 UTC. Estimated effort: about 8 minutes investigating the native graph and decoder lifecycle, 19 minutes implementing and reviewing source/tests/docs, 5 minutes 48 seconds in build/test commands, and roughly 4 minutes 30 seconds in final review/report work. Editing/investigation estimates are approximate; build command durations are summed from tool-reported elapsed times.
- Eight build/test invocations were run. Their combined command wall time was about 5 minutes 48 seconds, including command waits; CTest time across those runs totaled about 37.5 seconds. The clean build was appropriate after introducing a direct CMake dependency. Full decompiler mode was rerun after the final fixture changes to verify the whole feature suite.
- Long build commands yielded automatically at the runner's 30-second limit and were resumed once per command when needed. The initial clean build required three continuations; later long runs required one each. No repeated sleep loop, parallel agent, worktree conflict, or dependency installation occurred.
- The main avoidable delay was writing the first tamper assertion against assumed snapshot text. A future test should mutate a structurally known JSON field while preserving JSON syntax. Applying the telemetry system's accepted `ok` outcome from the start would also avoid one test retry.

## Final Outcome

- Implemented JSON serialization/deserialization and verified it as a third reusable cache source. The fixture proves the JSON path still works after the original cache handle expires, skips provider decoding and raw-flow analysis, and produces the same complete expected typed C source as both direct cached re-renders.
- JSON import is intentionally restricted to the same live `Decompiler` session while its graph remains retained. Restoring the native graph across processes or decompiler sessions remains pending a full AST/P-Code graph decoder; the current JSON snapshot alone is not a portable `Funcdata` archive.
- No runtime work was performed. No further follow-up is required for the implemented same-session contract; portable graph restoration is a separate future task.
