# Shared Return Calls Behavioral Fixture

> Generated from actual Ghidra function and flow-state snapshots. The two candidate destinations remain unseeded; source bodies and scan boundaries are setup.

## Input

- **Executable:** `test_shared_return_calls.exe`
- **Executable bytes:** `7680`

## Analysis Configuration

| Enabled boolean option |
| --- |
| `Assume Contiguous Functions Only` |
| `Shared Return Calls` |

The fixture executes `SharedReturnAnalysisCmd` with `assumeContiguousFunctions=true` and `considerConditionalBranches=false`, scoped to `shared_return_gap_source, shared_return_gap_jump_source, shared_return_gap_jump_boundary, shared_return_gap_terminal_source, shared_return_gap_boundary, shared_return_target, shared_return_conditional_gap_source, shared_return_conditional_gap_boundary`.

The command queues function-creation work in Ghidra's analysis manager. The final snapshot is taken after `project.analyze()` drains queued work, so a function created by another analyzer is not attributed to Shared Return Calls from final membership alone.

- **Unconditional candidate with a conditional sibling edge present after all queued work:** `True`. The command filters conditional jump sources, but its contiguous pass still considers the separate unconditional source; final membership also includes any later queued analysis and is not used alone to assign provenance.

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
| `0x0000000140008000` | `FUN_140008000` | Disassembler/fixture prerequisite |
### Jump flow visible before target analysis

| Source | Target | Flow override | Provenance |
| --- | --- | --- | --- |
| `0x000000014000100E` | `0x0000000140002010` | `NONE` | Pre-existing flow state |
| `0x000000014000102E` | `0x0000000140003000` | `NONE` | Pre-existing flow state |
| `0x0000000140001040` | `0x0000000140009000` | `NONE` | Pre-existing flow state |
| `0x00000001400010A0` | `0x0000000140001080` | `NONE` | Pre-existing flow state |
| `0x0000000140005005` | `0x0000000140007000` | `NONE` | Pre-existing flow state |
| `0x0000000140007000` | `0x0000000140001080` | `NONE` | Pre-existing flow state |
| `0x0000000140008002` | `0x0000000140009000` | `NONE` | Pre-existing flow state |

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
| `0x0000000140007000` | `shared_return_target` | Post-target function state |
| `0x0000000140008000` | `FUN_140008000` | Post-target function state |
| `0x0000000140009000` | `FUN_140009000` | Post-target function state |
### Jump flow visible after target analysis

| Source | Target | Flow override | Provenance |
| --- | --- | --- | --- |
| `0x000000014000100E` | `0x0000000140002010` | `NONE` | Post-target flow state |
| `0x000000014000102E` | `0x0000000140003000` | `NONE` | Post-target flow state |
| `0x0000000140001040` | `0x0000000140009000` | `NONE` | Post-target flow state |
| `0x00000001400010A0` | `0x0000000140001080` | `CALL_RETURN` | Post-target flow state |
| `0x0000000140005005` | `0x0000000140007000` | `CALL_RETURN` | Post-target flow state |
| `0x0000000140007000` | `0x0000000140001080` | `CALL_RETURN` | Post-target flow state |
| `0x0000000140008002` | `0x0000000140009000` | `NONE` | Post-target flow state |

## Delta

Seeded destination functions are prerequisites and are classified as pre-existing. The tables show final program-state changes after the command and queued auto-analysis; they do not claim analyzer-specific provenance.

### Function delta

| Change | Entry | Before name | After name |
| --- | --- | --- | --- |
| Added | `0x0000000140007000` | | `shared_return_target` |
| Added | `0x0000000140009000` | | `FUN_140009000` |

### Flow delta

| Change | Source | Target | Before override | After override |
| --- | --- | --- | --- | --- |
| Changed | `0x00000001400010A0` | `0x0000000140001080` | `NONE` | `CALL_RETURN` |
| Changed | `0x0000000140005005` | `0x0000000140007000` | `NONE` | `CALL_RETURN` |
| Changed | `0x0000000140007000` | `0x0000000140001080` | `NONE` | `CALL_RETURN` |

### Delta conclusion

- **Functions added:** `2`; removed: `0`; changed: `0`.
- **Flow rows added:** `0`; removed: `0`; changed: `3`.
- **Flow rows changed to `CALL_RETURN`:** `3`.
