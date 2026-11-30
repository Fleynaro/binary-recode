# Function `_CallSettingFrame` at `0x14000AE50`

## Function information

- **Entry address:** `0x14000AE50`
- **Name:** `_CallSettingFrame`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _CallSettingFrame(void)`
- **Body ranges:** `0x14000AE50-0x14000AE8F`
- **Body address count:** `64`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_NLG_Notify.md](_NLG_Notify.md) — `_NLG_Notify` at `0x14000ABE0`
- [__NLG_Return2.md](__NLG_Return2.md) — `__NLG_Return2` at `0x14000AC10`

### Calling functions

- [__FrameHandler3__CxxCallCatchBlock.md](__FrameHandler3__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009C5C`
- [__FrameHandler3__FrameUnwindToState.md](__FrameHandler3__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A2E4`
- [__FrameHandler4__FrameUnwindToState.md](__FrameHandler4__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A470`

</details>

## Low p-code

- **Original instructions:** `16`
- **P-code instructions (operations):** `53`

<details>
<summary>Expand low p-code</summary>

### `0x14000AE50` `SUB RSP,0x28`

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

### `0x14000AE54` `MOV qword ptr [RSP + 0x30],RCX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AE59` `MOV qword ptr [RSP + 0x38],RDX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AE5E` `MOV dword ptr [RSP + 0x40],R8D`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D400:4 = COPY(R8D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000AE63` `MOV RDX,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RDX = COPY(unique_23E00:8)
```

### `0x14000AE66` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x14000AE69` `CALL 0x14000abe0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AE6E:8)
CALL(ram[0x14000ABE0]:8)
```

### `0x14000AE6E` `CALL RAX`

```text
unique_75000:8 = COPY(RAX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AE70:8)
CALLIND(unique_75000:8)
```

### `0x14000AE70` `CALL 0x14000ac10`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AE75:8)
CALL(ram[0x14000AC10]:8)
```

### `0x14000AE75` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x14000AE78` `MOV RDX,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000AE7D` `MOV RDX,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RDX = COPY(unique_23E00:8)
```

### `0x14000AE80` `MOV R8D,0x2`

```text
R8 = COPY(0x2:8)
```

### `0x14000AE86` `CALL 0x14000abe0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AE8B:8)
CALL(ram[0x14000ABE0]:8)
```

### `0x14000AE8B` `ADD RSP,0x28`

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

### `0x14000AE8F` `RET`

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
#include "functions/FUN_14000AE50/FUN_14000AE50.h"
#include "types/builtins.h"
#include "functions/FUN_14000ABE0/FUN_14000ABE0.h"
#include "functions/FUN_14000AC10/FUN_14000AC10.h"


void_t __cdecl _CallSettingFrame(void)

{
  code *extraout_RAX;

  _NLG_Notify();
  (*::re::unverified_call_target(reinterpret_cast<void (*)(void)>(extraout_RAX)))();
  __NLG_Return2();
  _NLG_Notify();
  return;
}
```
