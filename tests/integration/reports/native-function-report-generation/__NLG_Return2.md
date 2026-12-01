# Function `__NLG_Return2` at `0x14000AC10`

## Function information

- **Entry address:** `0x14000AC10`
- **Name:** `__NLG_Return2`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl __NLG_Return2(void)`
- **Body ranges:** `0x14000AC10-0x14000AC10`
- **Body address count:** `1`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `4`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [__C_specific_handler.md](__C_specific_handler.md) — `__C_specific_handler` at `0x140006F64`
- [_CallSettingFrame.md](_CallSettingFrame.md) — `_CallSettingFrame` at `0x14000AE50`
- [_CallSettingFrame_LookupContinuationIndex.md](_CallSettingFrame_LookupContinuationIndex.md) — `_CallSettingFrame_LookupContinuationIndex` at `0x14000AEA0`
- [_CallSettingFrameEncoded.md](_CallSettingFrameEncoded.md) — `_CallSettingFrameEncoded` at `0x14000AF00`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `3`

<details>
<summary>Expand low p-code</summary>

### `0x14000AC10` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000AC10/FUN_14000AC10.h"
#include "types/builtins.h"


void_t __cdecl __NLG_Return2(void)

{
  return;
}
```
