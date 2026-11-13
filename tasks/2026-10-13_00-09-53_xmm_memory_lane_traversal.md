# XMM Memory Lane Traversal Integration Test

## Task Statement

Add a separate Global DFG integration test that exercises a 16-byte memory load into an XMM register, multiplies the second 4-byte element at byte offset `0x4` by two, and stores the resulting register contents to a different memory location. Generate and verify a Markdown report for the scenario, including clear backward and forward DFG traversal visualizations that make the loaded vector, selected lane, arithmetic, and destination memory flow understandable. Keep the test in the dedicated integration-test file and follow the repository's existing golden-report and telemetry conventions.

### Screenshot Evidence

The user attached a decompiler screenshot showing a `MOVAPS` operation loading 16 bytes from stack memory into `XMM0`, then exposing four 4-byte lanes (`XMM0_Da`, `XMM0_Db`, `XMM0_Dc`, and `XMM0_Dd`). The highlighted lane is `XMM0_Db`, at byte offset `0x4` with width 4 bytes. Nearby operations perform floating-point arithmetic and store XMM values back to memory. This screenshot motivates making the lane's byte offset, width, arithmetic, and later memory store explicit in the generated report.

## Execution Timeline

- 2026-10-13 00:09:53 UTC: Began the task and created this execution report before repository investigation.
- First ~3 minutes: inspected the integration fixture builders, exact-range register composition contract, traversal report API, memory-access facts, and the owning test README. Selected an explicit XMM0 lane-write rule because the service does not infer architecture register aliases.
- Implementation milestone: added one self-contained Low P-code fixture and report test for a 16-byte RAM LOAD, XMM0 copy, `SUBPIECE` at offset `0x4`, `FLOAT_MULT` by binary32 `2.0f`, profile-driven byte preservation, and a 16-byte STORE at a disjoint address. Added three traversal origins and documented the new case.
- Validation iteration 1: the focused build compiled, but the test's initial completeness expectations failed because symbolic pointer inputs had no callers and their memory effects were unknown. Changed the fixture to exact, distinct RAM addresses.
- Validation iteration 2: forward traversal was then complete, while backward traversal correctly stopped at external memory with `unmodeled_dependency_relation`. Kept the service's uncertainty marker and changed the test to assert that boundary explicitly.
- Validation iterations 3 and 4: generated the initial golden, then reran the focused case with golden updates disabled to verify a complete-text comparison.
- Report refinement: changed the C sketch to show a single 16-byte copy in each direction and clarified that the compact memory predecessor list does not imply aliasing between the disjoint exact addresses. Regenerated and re-verified the golden in validation iterations 5 and 6.
- Final validation: ran the full focused `global_dfg` test target again successfully and reviewed the new report's Mermaid section, file layout, whitespace, and working-tree diff.

## Implementation Details

- Added `xmm_second_lane_memory_fixture` and `XmmSecondFloatLaneMemoryRoundTrip` in [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm). The fixture uses one 16-byte `LOAD` from RAM `0x2000`, copies the loaded vector into full-width XMM0, selects `XMM0_Db` with `SUBPIECE` offset `0x4`, multiplies that four-byte lane by the IEEE-754 binary32 encoding of `2.0f` (`0x40000000`), and stores the composed 16-byte XMM0 value at RAM `0x3000`.
- Added an explicit preserve-unwritten-bits profile rule from register slice `register:0x104:4` to full XMM0 `register:0x100:16`. This gives the graph evidence to retain the other twelve bytes through the lane write without inventing an implicit XMM alias rule.
- The test asserts the raw opcodes and operands, both exact 16-byte memory accesses and their distinct addresses, the float constant, the full-width composition, and the lane-to-STORE forward path. Its three traversal origins are the loaded 16-byte value, the multiplied Db lane, and the composed XMM0 value before STORE.
- Added [XmmSecondFloatLaneMemoryRoundTrip.md](../services/global_dfg/tests/reports/XmmSecondFloatLaneMemoryRoundTrip.md). The report includes Low P-code, the local graph, memory facts, and six traversal diagrams (backward and forward for each origin); traversal remains at the end of the report. The backward diagrams mark external RAM contents as an incomplete frontier, while the changed lane's forward traversal is complete to the destination STORE.
- Updated the integration-test inventory in [tests/README.md](../services/global_dfg/tests/README.md).

## Problems and Resolutions

- The first fixture used RDI/RSI-based symbolic addresses. The service correctly marked the slices partial because the integration graph had no callers to resolve those register entries and could not prove arbitrary pointer aliasing. Replaced those pointers with separate exact RAM addresses so the memory effects and forward consumer path are bounded and precise.
- Even with exact addresses, backward traversal from the transformed lane is partial at the source LOAD because the fixture does not provide a preceding STORE that defines the contents of external RAM. This is an expected service boundary, so the final test checks the `unmodeled_dependency_relation` marker and the report explains it rather than claiming complete provenance.
- A PowerShell one-liner for checking trailing whitespace did not parse because the inline `foreach` result was piped directly to formatting. The corrected command assigned the loop output first and confirmed zero trailing-whitespace lines in both Markdown artifacts; this was a validation-command syntax issue, not a source or report defect.
- `mmdc` is not installed in the environment. The generated report was checked by the integration helper's Mermaid edge-label safety assertion and golden comparison; no separate Mermaid renderer was available for an independent browser render.

## Validation

| Command | Runs | Duration | Result |
|---|---:|---:|---|
| `build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.XmmSecondFloatLaneMemoryRoundTrip` | 6 | 53.7 s, 8.94 s, 8.26 s, 8.35 s, 8.23 s, 8.04 s | First run compiled but failed on initial expectations for symbolic pointer traversal; second failed because the test treated external RAM provenance as complete. Runs three and four passed while generating and then verifying the initial golden; runs five and six passed while regenerating the clarified report and verifying exact report equality. |
| `build.bat global_dfg --test` | 2 | 6.26 s and 6.07 s total; CTest reported 4.43 s and 4.34 s | Both runs passed the complete focused Global DFG test target; the second was after the final report refinement. |
| `git diff --check` | 4 | <1 s each | All passed; Git emitted only its working-tree LF/CRLF normalization notices. |
| PowerShell trailing-whitespace inspection of the task and golden Markdown reports | 2 | 0.16 s, 0.14 s | First attempt failed to parse because of the one-line pipeline syntax; the corrected run passed with zero trailing-whitespace lines in both files. |

The first build reconfigured the existing CMake tree and checked the vcpkg environment; it completed successfully and did not require a clean build. The integration report contains eight Mermaid blocks total, including three pairs of traversal diagrams. The test also retains the report helper's unsafe Mermaid link-label check. No standalone Mermaid CLI was present, so validation did not include an independent render.

## Performance and Process Reflection

Measured task wall-clock time was 9 minutes 3 seconds through the final diff check at 2026-10-13 00:18:56 UTC. The eight build/test commands took 107.9 seconds in total; their test runs were short, while the first command spent about 9.3 seconds in CMake generation and another 23.7 seconds in the one required wait after the Windows command runner returned a session. Phase estimates are about 2 minutes 45 seconds investigating, 3 minutes 20 seconds editing and updating artifacts, 1 minute 48 seconds building/testing, and 1 minute 10 seconds for final review/reporting. There were two failed focused test iterations and one failed whitespace-check command; none involved environment, dependency, or worktree conflicts. Starting with fixed addresses and explicitly expecting the external-memory frontier would have avoided both test failures; running the targeted test before each full focused suite kept feedback quick.

## Final Outcome

Completed the requested integration scenario, traversal assertions, deterministic Markdown golden, and test-directory documentation. The full focused Global DFG test target passes. The backward graphs deliberately retain a partial marker at the external RAM LOAD because no input memory definition is supplied; the forward lane traversal is complete through the composed XMM0 value to the distinct 16-byte STORE. No runtime integration or service behavior was changed.
