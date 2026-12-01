# Function `__FrameHandler3::SetUnwindTryBlock` at `0x140007A74`

## Function information

- **Entry address:** `0x140007A74`
- **Name:** `__FrameHandler3::SetUnwindTryBlock`
- **Namespace:** `__FrameHandler3`
- **Signature:** `void_t __cdecl SetUnwindTryBlock(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3, int4 param_4)`
- **Body ranges:** `0x140007A74-0x140007AAE`
- **Body address count:** `59`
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

- **Original instructions:** `17`
- **P-code instructions (operations):** `72`

<details>
<summary>Expand low p-code</summary>

### `0x140007A74` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140007A79` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140007A7A` `SUB RSP,0x20`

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

### `0x140007A7E` `MOV EDI,R9D`

```text
EDI = COPY(R9D)
RDI = INT_ZEXT(EDI)
```

### `0x140007A81` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x140007A84` `LEA R9,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x140007A89` `CALL 0x1400060b8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007A8E:8)
CALL(ram[0x1400060B8]:8)
```

### `0x140007A8E` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x140007A91` `MOVSXD RAX,dword ptr [RBX + 0x1c]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x1C:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x140007A95` `MOV qword ptr [RSP + 0x40],RCX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140007A9A` `CMP EDI,dword ptr [RAX + RCX*0x1 + 0x4]`

```text
unique_9E00:8 = INT_ADD(0x4:8, RAX)
unique_9F00:8 = INT_MULT(RCX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D400:4 = LOAD(ram, unique_A100:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EDI, unique_7A600:4)
OF = INT_SBORROW(EDI, unique_7A600:4)
unique_7A800:4 = INT_SUB(EDI, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007A9E` `JLE 0x140007aa4`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x140007AA4]:8, unique_25F00:1)
```

### `0x140007AA0` `MOV dword ptr [RAX + RCX*0x1 + 0x4],EDI`

```text
unique_9E00:8 = INT_ADD(0x4:8, RAX)
unique_9F00:8 = INT_MULT(RCX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_A100:8, unique_D400:4)
```

### `0x140007AA4` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140007AA9` `ADD RSP,0x20`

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

### `0x140007AAD` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140007AAE` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_4` | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_8486` |
| Parameter `param_2` | `PdbFunctionType_8495` |
| Parameter `param_1` | `PdbSimplePointer_6` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140007A74/FUN_140007A74.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_1400060B8/FUN_1400060B8.h"

namespace __FrameHandler3 {

void_t __cdecl SetUnwindTryBlock(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3, int4 param_4)

{
  uint8* puVar1;
  uint8 local_res18 [2];

  puVar1 = FrameHandler3_ns::GetEstablisherFrame(param_1,param_2,param_3,local_res18);
  if (*(int4 *)((int8)param_3->dispUwindHelp + 4 + *puVar1) < param_4) {
    *(int4 *)((int8)param_3->dispUwindHelp + 4 + *puVar1) = param_4;
  }
  return;
}
} // namespace __FrameHandler3
```
