# Function `_CallSettingFrame_NotifyContinuationAddr` at `0x14000AED0`

## Function information

- **Entry address:** `0x14000AED0`
- **Name:** `_CallSettingFrame_NotifyContinuationAddr`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _CallSettingFrame_NotifyContinuationAddr(void)`
- **Body ranges:** `0x14000AED0-0x14000AEF5`
- **Body address count:** `38`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_NLG_Notify.md](_NLG_Notify.md) — `_NLG_Notify` at `0x14000ABE0`

### Calling functions

- [__FrameHandler4__CxxCallCatchBlock.md](__FrameHandler4__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009E48`

</details>

## Low p-code

- **Original instructions:** `9`
- **P-code instructions (operations):** `36`

<details>
<summary>Expand low p-code</summary>

### `0x14000AED0` `SUB RSP,0x28`

```text
CF = INT_LESS(RSP, 0x28:8)
OF = INT_SBORROW(RSP, 0x28:8)
RSP = INT_SUB(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AED4` `MOV qword ptr [RSP + 0x30],RCX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AED9` `MOV qword ptr [RSP + 0x38],RDX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AEDE` `MOV RDX,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000AEE3` `MOV RDX,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RDX = COPY(unique_23E00:8)
```

### `0x14000AEE6` `MOV R8D,0x2`

```text
R8 = COPY(0x2:8)
```

### `0x14000AEEC` `CALL 0x14000abe0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AEF1:8)
CALL(ram[0x14000ABE0]:8)
```

### `0x14000AEF1` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AEF5` `RET`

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
#include "functions/FUN_14000AED0/FUN_14000AED0.h"
#include "types/builtins.h"
#include "functions/FUN_14000ABE0/FUN_14000ABE0.h"


void_t __cdecl _CallSettingFrame_NotifyContinuationAddr(void)

{
  _NLG_Notify();
  return;
}
```
