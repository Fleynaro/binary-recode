# Shared Return Calls Behavioral Fixture

> Generated from actual Ghidra function and flow-state snapshots. The two candidate destinations remain unseeded; source bodies and scan boundaries are setup.

## Input

- **Executable:** `test_shared_return_calls.exe`
- **Executable bytes:** `10240`

## Analysis Configuration

| Enabled boolean option |
| --- |
| `Assume Contiguous Functions Only` |
| `Shared Return Calls` |

The fixture executes `SharedReturnAnalysisCmd` with `assumeContiguousFunctions=true` and `considerConditionalBranches=false`, scoped to `shared_return_gap_source, shared_return_gap_jump_source, shared_return_gap_jump_boundary, shared_return_gap_terminal_source, shared_return_gap_boundary, shared_return_target, shared_return_conditional_gap_source, shared_return_conditional_gap_boundary, shared_return_backward_body_owner`.

The command queues function-creation work in Ghidra's analysis manager. The final snapshot is taken after `project.analyze()` drains queued work, so a function created by another analyzer is not attributed to Shared Return Calls from final membership alone.

- **Conditional incoming flow reaches the contiguous candidate target:** `True`.
- **Target function visible immediately after the direct command:** `False`. The command queues function work, so this state is recorded separately from the drained analysis queue.
- **Target function visible after queued project analysis:** `True`. This later inventory state is not assigned to Shared Return Calls without a decision trace.
- **Target receiving a conditional flow after the direct command:** `0x0000000140008000`.
- **That previously queued target function visible after analysis drains:** `True`.

## Before target analysis
### Functions visible before target analysis

| Entry | Name | Provenance |
| --- | --- | --- |
| `0x0000000140001000` | `shared_return_gap_source` | Disassembler/fixture prerequisite |
| `0x0000000140001020` | `shared_return_gap_terminal_source` | Disassembler/fixture prerequisite |
| `0x0000000140001040` | `shared_return_conditional_gap_source` | Disassembler/fixture prerequisite |
| `0x0000000140001050` | `shared_return_gap_boundary` | Disassembler/fixture prerequisite |
| `0x0000000140001070` | `shared_return_conditional_gap_boundary` | Disassembler/fixture prerequisite |
| `0x0000000140001080` | `shared_return_target` | Disassembler/fixture prerequisite |
| `0x00000001400010B0` | `entry` | Disassembler/fixture prerequisite |
| `0x0000000140004000` | `shared_return_gap_jump_before_boundary` | Disassembler/fixture prerequisite |
| `0x0000000140005000` | `shared_return_gap_jump_source` | Disassembler/fixture prerequisite |
| `0x0000000140006000` | `shared_return_gap_jump_boundary` | Disassembler/fixture prerequisite |
| `0x0000000140009000` | `FUN_140009000` | Disassembler/fixture prerequisite |
| `0x000000014000C000` | `shared_return_backward_body_owner` | Disassembler/fixture prerequisite |
### Jump flow visible before target analysis

| Source | Target | Flow override | Provenance |
| --- | --- | --- | --- |
| `0x000000014000100E` | `0x0000000140002010` | `NONE` | Pre-existing flow state |
| `0x000000014000102E` | `0x0000000140003000` | `NONE` | Pre-existing flow state |
| `0x0000000140001040` | `0x000000014000A000` | `NONE` | Pre-existing flow state |
| `0x00000001400010A0` | `0x0000000140001080` | `NONE` | Pre-existing flow state |
| `0x0000000140005005` | `0x0000000140008000` | `NONE` | Pre-existing flow state |
| `0x0000000140007000` | `0x0000000140006000` | `NONE` | Pre-existing flow state |
| `0x0000000140008000` | `0x0000000140001080` | `NONE` | Pre-existing flow state |
| `0x0000000140009002` | `0x000000014000A000` | `NONE` | Pre-existing flow state |
| `0x000000014000C002` | `0x000000014000B000` | `NONE` | Pre-existing flow state |

## After target analysis
### Functions visible after target analysis

| Entry | Name | Provenance |
| --- | --- | --- |
| `0x0000000140001000` | `shared_return_gap_source` | Post-target function state |
| `0x0000000140001020` | `shared_return_gap_terminal_source` | Post-target function state |
| `0x0000000140001040` | `shared_return_conditional_gap_source` | Post-target function state |
| `0x0000000140001050` | `shared_return_gap_boundary` | Post-target function state |
| `0x0000000140001070` | `shared_return_conditional_gap_boundary` | Post-target function state |
| `0x0000000140001080` | `shared_return_target` | Post-target function state |
| `0x00000001400010B0` | `entry` | Post-target function state |
| `0x0000000140004000` | `shared_return_gap_jump_before_boundary` | Post-target function state |
| `0x0000000140005000` | `shared_return_gap_jump_source` | Post-target function state |
| `0x0000000140006000` | `shared_return_gap_jump_boundary` | Post-target function state |
| `0x0000000140008000` | `shared_return_target` | Post-target function state |
| `0x0000000140009000` | `FUN_140009000` | Post-target function state |
| `0x000000014000A000` | `FUN_14000a000` | Post-target function state |
| `0x000000014000B000` | `FUN_14000b000` | Post-target function state |
| `0x000000014000C000` | `shared_return_backward_body_owner` | Post-target function state |
### Jump flow visible after target analysis

| Source | Target | Flow override | Provenance |
| --- | --- | --- | --- |
| `0x000000014000100E` | `0x0000000140002010` | `NONE` | Post-target flow state |
| `0x000000014000102E` | `0x0000000140003000` | `NONE` | Post-target flow state |
| `0x0000000140001040` | `0x000000014000A000` | `NONE` | Post-target flow state |
| `0x00000001400010A0` | `0x0000000140001080` | `CALL_RETURN` | Post-target flow state |
| `0x0000000140005005` | `0x0000000140008000` | `CALL_RETURN` | Post-target flow state |
| `0x0000000140007000` | `0x0000000140006000` | `CALL_RETURN` | Post-target flow state |
| `0x0000000140008000` | `0x0000000140001080` | `CALL_RETURN` | Post-target flow state |
| `0x0000000140009002` | `0x0000000140008000` | `NONE` | Post-target flow state |
| `0x0000000140009002` | `0x000000014000A000` | `NONE` | Post-target flow state |
| `0x000000014000C002` | `0x000000014000B000` | `CALL_RETURN` | Post-target flow state |

## Delta

Seeded destination functions are prerequisites and are classified as pre-existing. The tables show final program-state changes after the command and queued auto-analysis; they do not claim analyzer-specific provenance.

### Function delta

| Change | Entry | Before name | After name |
| --- | --- | --- | --- |
| Added | `0x0000000140008000` | | `shared_return_target` |
| Added | `0x000000014000A000` | | `FUN_14000a000` |
| Added | `0x000000014000B000` | | `FUN_14000b000` |

### Flow delta

| Change | Source | Target | Before override | After override |
| --- | --- | --- | --- | --- |
| Added | `0x0000000140009002` | `0x0000000140008000` | | `NONE` |
| Changed | `0x00000001400010A0` | `0x0000000140001080` | `NONE` | `CALL_RETURN` |
| Changed | `0x0000000140005005` | `0x0000000140008000` | `NONE` | `CALL_RETURN` |
| Changed | `0x0000000140007000` | `0x0000000140006000` | `NONE` | `CALL_RETURN` |
| Changed | `0x0000000140008000` | `0x0000000140001080` | `NONE` | `CALL_RETURN` |
| Changed | `0x000000014000C002` | `0x000000014000B000` | `NONE` | `CALL_RETURN` |

### Delta conclusion

- **Functions added:** `3`; removed: `0`; changed: `0`.
- **Flow rows added:** `1`; removed: `0`; changed: `5`.
- **Flow rows changed to `CALL_RETURN`:** `5`.

## Backward JMP Into a Disjoint Owner Body

- Owner entry: `0x000000014000C000`.
- Backward jump target: `0x000000014000B000`.
- Before Shared Return, the target belonged to one of the owner's `2` body ranges and had no exact function.
- Target function immediately after `SharedReturnAnalysisCmd`: `False`.
- Owner still contained the target immediately after `SharedReturnAnalysisCmd`: `True`.
- Target function after queued analysis: `0x000000014000B000`.
- Owner body still contains the target: `False`.

## Cached Boundary History With a Conditional Sibling

- Earlier unconditional seed jump: `0x0000000140003009` to `0x0000000140002002`.
- The seed destination also has a conditional incoming jump; the default Java command still processes the unconditional source for boundary-cache state.
- Intervening forward jump: `0x0000000140004001` to terminal target `0x0000000140005000`.
- Later backward jump: `0x0000000140004006` to `0x0000000140002000`.
- After queued analysis drains, the later target remains without a function because the cached previous boundary is still the earlier entry.

## Instruction Analyzer Callback Scope

- Code-added trigger: `0x0000000140007000`.
- Existing function reached by the trigger: `0x0000000140006000`.
- Unseeded jump found in that function's adjacent scan range: `0x0000000140008000`.
- The target remained absent immediately after the callback and appeared after queued Ghidra work drained.
- All global boolean analysis options were disabled while draining the queue, isolating this result to the explicit `SharedReturnJumpAnalyzer.added()` callback and its queued `CreateFunctionCmd`.

## Instruction Callback Visibility Window

- Trigger source: `0x0000000140007000`.
- Existing boundary reached by the trigger: `0x0000000140006000`.
- Adjacent unknown jump target: `0x0000000140008000`.
- The callback invoked while the trigger instruction was absent left the target absent.
- Restoring the instruction without a callback still left the target absent.
- A callback after the instruction was present queued the target, which appeared after manager work drained.
- This isolates instruction visibility as a prerequisite; it does not establish why a production callback was or was not reissued after disassembly.

## Separate Code-Added Callback Scopes

- Earlier known-target trigger: `0x0000000140007000`.
- Delayed jump source and target: `0x0000000140005000` -> `0x0000000140008000`.
- The first callback ran before the delayed jump instruction existed and left the target absent.
- The second callback saw only a jump to an unknown target and also left it absent.
- The existing `Instruction Analyzer Callback Scope` positive fixture creates this target when its known-target callback runs after the jump reference is present.

## Function Callback Batching and New Boundary

- Split callbacks: new boundary exists `True`; owner target becomes a function `False`; new-boundary body: `[[14000101e, 140001032]]`.
- Merged function callback: new boundary exists `True`; owner target becomes a function `True`; new-boundary body: `[[14000101e, 140001032]]`.
- The current native unit-test expectation matches the Java split/merged outcomes: `True`.
- The fixture normalizes the new boundary to one body range after Ghidra initially follows the backward edge into the owner's disjoint range. This keeps the callback-batching contract independent of body expansion.
- Passing this fixture establishes the targeted Java split/merged behavior; it does not by itself prove which production GTA5 callback sequence caused the mismatch.

## Lower Candidate Versus Higher Owner Body Overlap

- Candidate entry: `140001000`.
- Existing owner entry: `14000100f`.
- Shared conditional target: `14000101e`.
- Owner body after setup: `[[14000100f, 140001015] [14000101e, 14000101e]]`.
- Candidate body after creation: `[[140001000, 140001006]]`.
- Ghidra retained the forward disjoint range on the higher owner and excluded it from the lower candidate.

## Thunk Placeholder Body Repair

- Wrapper entry: `140001000`.
- Placeholder source: `manually seeded by the fixture probe`.
- Target before repair: `14000100d`; exact function absent; primary symbol: `Label:FUN_14000100d`.
- Ghidra candidate body before `fixupFunctionBody()`: `[[140001000, 140001004] [14000100d, 140001013] [14000101c, 140001020] [140001029, 140001029]]`.
- Conditional target below wrapper: `None`.
- Ghidra `fixupFunctionBody()` result: `True`.
- Wrapper after repair: thunk `True`; body `[[140001000, 140001004]]`.
- Target function body after repair: `[[14000100d, 140001013] [14000101c, 140001020] [140001029, 140001029]]`.
- The target function, when present, was created as part of repairing the wrapper placeholder.

## Backward Target Flow During Thunk Placeholder Repair

- Wrapper entry: `140001009`.
- Placeholder source: `PE-imported one-byte provider placeholder`.
- Target before repair: `140001016`; exact function absent; primary symbol: `Label:FUN_140001016`.
- Ghidra candidate body before `fixupFunctionBody()`: `[[140001000, 140001000] [140001009, 14000100d] [140001016, 14000101c]]`.
- Conditional target below wrapper: `140001000`.
- Ghidra `fixupFunctionBody()` result: `True`.
- Wrapper after repair: thunk `True`; body `[[140001009, 14000100d]]`.
- Target function body after repair: `[[140001000, 140001000] [140001016, 14000101c]]`.
- The target function, when present, was created as part of repairing the wrapper placeholder.

## Late Incoming Reference Callback Visibility

- Early callback source: `0x0000000140007000`; its selected function was `0x0000000140006000`.
- Decoded indirect-jump source: `0x000000014000D000`.
- The early callback converted its existing jump to `CALL_RETURN` and its command queue drained.
- A computed jump reference from the second source was added only after that callback.
- The second source remained `NONE`, proving the earlier command did not consume the later edge.

## Late Reference Cannot Widen an Old Instruction Callback

- Callback source: `0x000000014000D000`; no flow reference existed during its Java callback.
- Existing function reached by the late computed edge: `0x0000000140006000`.
- Neighboring unowned jump destination: `0x0000000140008000`.
- The candidate stayed absent after the callback completed and after the computed edge was added.
- The fixture keeps all automatic boolean analyzers disabled while draining queued work, so only the
  explicitly submitted Java callback and its commands can change the candidate.
