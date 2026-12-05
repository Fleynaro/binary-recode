# Audit of historical CourierShift runtime repairs

## Task Statement

Verify each repair in the saved CourierShift runtime report against the current MASM materializer and implement any missing general behavior. Continue in the main ReCode checkout and retain the prior constraint against launching development profiles or regenerating project artifacts.

## Execution Timeline

- 2026-12-05 15:12:40 UTC. Read the original runtime report and compared the confirmed repairs with the current source, staged changes, and existing CourierShift output.
- Compared both recorded switch tables with their manual mirrors. Reviewed the TLS symbol path and the stack vector instruction policy.
- Counted the relocated and raw operands for each of the two guard tables in the saved assembly. Queried the existing projection in SQLite read-only mode to distinguish the encoded table base from the concrete element addresses returned by analysis.
- Reproduced a gap in image-base-relative reference reuse with a focused unit test, fixed the eligibility check, and reran the complete source materialization suite.

## Implementation Details

The source evidence is the original [CourierShift runtime report](../build/courier_shift_fixes/CourierShift_Runtime_Fixes.md). Coverage by item follows.

| Item | Coverage |
|---|---|
| 1. Unaligned JSON parser SIMD load | Existing code converts stack-based alignment-sensitive vector moves to their unaligned equivalents. The saved `FUN_1400563C0.asm` uses `MOVUPS XMM0, xmmword ptr [RBP + -20h]` and the unit suite covers this policy. |
| 2. JSON dispatch at `0x140058D28` | Existing switch capture emits a symbolic operand and a ten-entry `DD IMAGEREL` table. All ten case targets in the saved output match the manual mirror in order. |
| 3. Shared JSON dispatch at `0x14008FD6C` | The same switch mechanism emits all ten entries. The saved output matches the manual mirror in order. Case labels consumed by data are emitted with external-to-procedure scope. |
| 4. Guard fallback table references | The current materializer already propagates an exact table-base relocation for the same verified image-base register. Fixed an additional blocker. Only a linkable, applicable projected reference can take precedence over the proven relocation. A missing linker name or an analysis-only external reference leaves the operand eligible. |
| 5. TLS directory | The PE publisher derives `_tls_used` from the directory in the input PE, checks its extent and prevents a section-part split. The saved `rdata_part_18.inc` contains both the public export and the definition. The source suite includes a TLS-like linker label at a chunk boundary. |
| 6. Window title | The manual `ReCodeTest` value identified the debug build. Normal generation preserves the original application title. The marker is not a runtime repair. |

The focused change and shared relocation eligibility check are in [masm_materialization.cppm](../services/source_materialization/src/masm/masm_materialization.cppm). The [module documentation](../services/source_materialization/src/masm/README.md) and [unit tests](../services/source_materialization/tests/masm/masm_materialization_tests.cppm) now describe and cover the distinction between an analysis annotation and an operand relocation.

## Problems and Resolutions

- The saved `FUN_14015D8C0.asm` contains two symbolically relocated operands and 32 remaining raw operands for each of the two RVAs `2A0D00h` and `29E8E0h`. The current indexed reference projection contains the base references at the first accesses and often concrete element addresses on subsequent accesses. Those element references describe data flow. They do not replace the encoded table base in the operand. The existing propagation uses the exact base reference and verified image-base register for those operands. The saved output should not be used as evidence of how the current code renders that function.
- A projected reference matching the original table base used to block propagation based on address alone. If its name was missing or it was analysis-only, the renderer also could not use it, so the displacement stayed numeric. The renderer and propagation now agree about whether a reference is eligible to relocate the operand. The change retains address-space checks, exact displacement checks, and existing call and register-clobber barriers.
- The debugger notes between the numbered fixes describe an unknown indirect transfer, HeapFree calls, and stack-cookie probes. They do not identify an additional independent source defect. The later guard table and TLS repairs are the confirmed fixes documented for those investigations.

## Validation

- Compared the existing assembly payloads for both reported JSON tables against their mirrors. Both returned ten entries and exact target-sequence equality.
- Queried current projections from a read-only SQLite connection for the bounded guard routine address range. The query returned 196 references and used `references_projection_source_key`. The first pair of effective addresses includes both table bases. Later rows include distinct interior slots.
- `build.bat source_materialization --test --gtest_filter=MasmMaterialization.RepairsRepeatedImageBaseOperandsWithUnresolvedProjectedReferences` failed as expected before the change. It propagated zero of two references and emitted an unresolved-operand diagnostic. The invocation took 12.97 seconds and CTest took 0.07 seconds. [Before log](../build/masm-runtime-coverage-before.log)
- `build.bat source_materialization --test` passed after the change, including the new regression and existing tests for reference propagation, vector loads, guarded switches, and TLS-like section symbols. The invocation took 19.25 seconds and CTest took 0.22 seconds. [After log](../build/masm-runtime-coverage-after.log)
- `git -c core.safecrlf=false diff --check` passed. No development profile, regeneration, executable link, or game run was performed for this audit.

## Performance and Process Reflection

- One focused reproduction preceded one full materializer suite. Building the C++ test was the main command cost. The bounded SQLite query and read-only assembly comparison each completed in under two seconds.
- No repository-wide build, parallel worktree, agent delegation, or rebasing was needed. No disposable large artifacts were created.

## Final Outcome

The historical repairs have a corresponding materializer mechanism. This audit closes the additional image-base relocation eligibility gap and verifies it at the renderer level. Fresh CourierShift artifact and executable behavior remain unverified under the current scope.

Total elapsed to the final review: 237 seconds. Ended at 15:16:36 UTC.
