# Function `_NLG_Notify` at `0x14000ABE0`

## Function information

- **Entry address:** `0x14000ABE0`
- **Name:** `_NLG_Notify`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _NLG_Notify(void)`
- **Body ranges:** `0x14000ABE0-0x14000ABF7`
- **Body address count:** `24`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `5`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__NLG_Dispatch2.md](__NLG_Dispatch2.md) — `__NLG_Dispatch2` at `0x14000AC00`

### Calling functions

- [__C_specific_handler.md](__C_specific_handler.md) — `__C_specific_handler` at `0x140006F64`
- [_CallSettingFrame.md](_CallSettingFrame.md) — `_CallSettingFrame` at `0x14000AE50`
- [_CallSettingFrame_LookupContinuationIndex.md](_CallSettingFrame_LookupContinuationIndex.md) — `_CallSettingFrame_LookupContinuationIndex` at `0x14000AEA0`
- [_CallSettingFrame_NotifyContinuationAddr.md](_CallSettingFrame_NotifyContinuationAddr.md) — `_CallSettingFrame_NotifyContinuationAddr` at `0x14000AED0`
- [_CallSettingFrameEncoded.md](_CallSettingFrameEncoded.md) — `_CallSettingFrameEncoded` at `0x14000AF00`

</details>

## Low p-code

- **Original instructions:** `5`
- **P-code instructions (operations):** `11`

<details>
<summary>Expand low p-code</summary>

### `0x14000ABE0` `MOV qword ptr [RSP + 0x8],RCX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000ABE5` `MOV qword ptr [RSP + 0x18],RDX`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000ABEA` `MOV dword ptr [RSP + 0x10],R8D`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D400:4 = COPY(R8D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000ABEF` `MOV R9,0x19930520`

```text
R9 = COPY(0x19930520:8)
```

### `0x14000ABF6` `JMP 0x14000ac00`

```text
BRANCH(ram[0x14000AC00]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000ABE0/FUN_14000ABE0.h"
#include "types/builtins.h"
#include "functions/FUN_14000AC00/FUN_14000AC00.h"


void_t __cdecl _NLG_Notify(void)

{
  __NLG_Dispatch2();
  return;
}
```
