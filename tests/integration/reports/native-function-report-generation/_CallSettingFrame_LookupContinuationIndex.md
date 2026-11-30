# Function `_CallSettingFrame_LookupContinuationIndex` at `0x14000AEA0`

## Function information

- **Entry address:** `0x14000AEA0`
- **Name:** `_CallSettingFrame_LookupContinuationIndex`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _CallSettingFrame_LookupContinuationIndex(void)`
- **Body ranges:** `0x14000AEA0-0x14000AEC9`
- **Body address count:** `42`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_NLG_Notify.md](_NLG_Notify.md) — `_NLG_Notify` at `0x14000ABE0`
- [__NLG_Return2.md](__NLG_Return2.md) — `__NLG_Return2` at `0x14000AC10`

### Calling functions

- [__FrameHandler4__CxxCallCatchBlock.md](__FrameHandler4__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009E48`

</details>

## Low p-code

- **Original instructions:** `11`
- **P-code instructions (operations):** `43`

<details>
<summary>Expand low p-code</summary>

### `0x14000AEA0` `SUB RSP,0x28`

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

### `0x14000AEA4` `MOV qword ptr [RSP + 0x30],RCX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AEA9` `MOV qword ptr [RSP + 0x38],RDX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AEAE` `MOV dword ptr [RSP + 0x40],R8D`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D400:4 = COPY(R8D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000AEB3` `MOV RDX,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RDX = COPY(unique_23E00:8)
```

### `0x14000AEB6` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x14000AEB9` `CALL 0x14000abe0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AEBE:8)
CALL(ram[0x14000ABE0]:8)
```

### `0x14000AEBE` `CALL RAX`

```text
unique_75000:8 = COPY(RAX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AEC0:8)
CALLIND(unique_75000:8)
```

### `0x14000AEC0` `CALL 0x14000ac10`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AEC5:8)
CALL(ram[0x14000AC10]:8)
```

### `0x14000AEC5` `ADD RSP,0x28`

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

### `0x14000AEC9` `RET`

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
#include "functions/FUN_14000AEA0/FUN_14000AEA0.h"
#include "types/builtins.h"
#include "functions/FUN_14000ABE0/FUN_14000ABE0.h"
#include "functions/FUN_14000AC10/FUN_14000AC10.h"


void_t __cdecl _CallSettingFrame_LookupContinuationIndex(void)

{
  code *extraout_RAX;

  _NLG_Notify();
  (*::re::unverified_call_target(reinterpret_cast<void (*)(void)>(extraout_RAX)))();
  __NLG_Return2();
  return;
}
```
