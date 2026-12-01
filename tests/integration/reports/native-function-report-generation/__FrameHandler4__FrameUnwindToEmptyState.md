# Function `__FrameHandler4::FrameUnwindToEmptyState` at `0x140006084`

## Function information

- **Entry address:** `0x140006084`
- **Name:** `__FrameHandler4::FrameUnwindToEmptyState`
- **Namespace:** `__FrameHandler4`
- **Signature:** `void_t __cdecl FrameUnwindToEmptyState(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::FH4::FuncInfo4* param_3)`
- **Body ranges:** `0x140006084-0x1400060B5`
- **Body address count:** `50`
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

- [__FrameHandler4__FrameUnwindToState.md](__FrameHandler4__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A470`

### Calling functions

- [__InternalCxxFrameHandler___FrameHandler4.md](__InternalCxxFrameHandler___FrameHandler4.md) — `__InternalCxxFrameHandler___FrameHandler4` at `0x1400096E4`

</details>

## Low p-code

- **Original instructions:** `13`
- **P-code instructions (operations):** `63`

<details>
<summary>Expand low p-code</summary>

### `0x140006084` `SUB RSP,0x28`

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

### `0x140006088` `TEST byte ptr [R8],0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, R8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000608C` `MOV RCX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RCX = COPY(unique_23E00:8)
```

### `0x14000608F` `MOV qword ptr [RSP + 0x30],RCX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006094` `JZ 0x1400060a3`

```text
CBRANCH(ram[0x1400060A3]:8, ZF)
```

### `0x140006096` `MOV EAX,dword ptr [R8 + 0x14]`

```text
unique_8F00:8 = INT_ADD(R8, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000609A` `MOV RCX,qword ptr [RAX + RCX*0x1]`

```text
unique_9300:8 = INT_MULT(RCX, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000609E` `MOV qword ptr [RSP + 0x30],RCX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400060A3` `OR R9D,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9D = INT_OR(R9D, 0xFFFFFFFF:4)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400060A7` `LEA RCX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x1400060AC` `CALL 0x14000a470`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400060B1:8)
CALL(ram[0x14000A470]:8)
```

### `0x1400060B1` `ADD RSP,0x28`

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

### `0x1400060B5` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2` | `PdbFunctionType_8495` |
| Parameter `param_3` | `PdbFunctionType_8899` |
| Parameter `param_1` | `PdbSimplePointer_6` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140006084/FUN_140006084.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_14000A470/FUN_14000A470.h"

namespace __FrameHandler4 {

void_t __cdecl FrameUnwindToEmptyState(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::FH4::FuncInfo4* param_3)

{
  uint8 local_res8 [4];

  local_res8[0] = *param_1;
  if (((uint1)param_3->header & 1) != 0) {
    local_res8[0] = *(uint8 *)(param_3->dispFrame + local_res8[0]);
  }
  __FrameHandler4::FrameUnwindToState_(local_res8,param_2,param_3,-1);
  return;
}
} // namespace __FrameHandler4
```
