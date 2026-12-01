# Function `__FrameHandler3::GetUnwindTryBlock` at `0x140007A3C`

## Function information

- **Entry address:** `0x140007A3C`
- **Name:** `__FrameHandler3::GetUnwindTryBlock`
- **Namespace:** `__FrameHandler3`
- **Signature:** `int4 __cdecl GetUnwindTryBlock(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3)`
- **Body ranges:** `0x140007A3C-0x140007A64`
- **Body address count:** `41`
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

- [__FrameHandler3__GetEstablisherFrame.md](__FrameHandler3__GetEstablisherFrame.md) — `GetEstablisherFrame` at `0x1400060B8`

### Calling functions

- [__FrameHandler3__GetHandlerSearchState.md](__FrameHandler3__GetHandlerSearchState.md) — `GetHandlerSearchState` at `0x14000A76C`

</details>

## Low p-code

- **Original instructions:** `12`
- **P-code instructions (operations):** `48`

<details>
<summary>Expand low p-code</summary>

### `0x140007A3C` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140007A3E` `SUB RSP,0x20`

```text
CF = INT_LESS(RSP, 0x20:8)
OF = INT_SBORROW(RSP, 0x20:8)
RSP = INT_SUB(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007A42` `LEA R9,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x140007A47` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x140007A4A` `CALL 0x1400060b8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007A4F:8)
CALL(ram[0x1400060B8]:8)
```

### `0x140007A4F` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x140007A52` `MOVSXD RAX,dword ptr [RBX + 0x1c]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x1C:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x140007A56` `MOV qword ptr [RSP + 0x40],RCX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140007A5B` `MOV EAX,dword ptr [RAX + RCX*0x1 + 0x4]`

```text
unique_9E00:8 = INT_ADD(0x4:8, RAX)
unique_9F00:8 = INT_MULT(RCX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140007A5F` `ADD RSP,0x20`

```text
CF = INT_CARRY(RSP, 0x20:8)
OF = INT_SCARRY(RSP, 0x20:8)
RSP = INT_ADD(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007A63` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140007A64` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_8486` |
| Parameter `param_2` | `PdbFunctionType_8495` |
| Parameter `param_1` | `PdbSimplePointer_6` |

## Decompiled C

```c
#include "functions/FUN_140007A3C/FUN_140007A3C.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_1400060B8/FUN_1400060B8.h"

namespace __FrameHandler3 {

int4 __cdecl GetUnwindTryBlock(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3)

{
  uint8* puVar1;
  uint8 local_res18 [2];

  puVar1 = FrameHandler3_ns::GetEstablisherFrame(param_1,param_2,param_3,local_res18);
  return *(int4 *)((int8)param_3->dispUwindHelp + 4 + *puVar1);
}
} // namespace __FrameHandler3
```
