# Function `__FrameHandler3::GetHandlerSearchState` at `0x14000A76C`

## Function information

- **Entry address:** `0x14000A76C`
- **Name:** `__FrameHandler3::GetHandlerSearchState`
- **Namespace:** `__FrameHandler3`
- **Signature:** `int4 __cdecl GetHandlerSearchState(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3)`
- **Body ranges:** `0x14000A76C-0x14000A801`
- **Body address count:** `150`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `5`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__FrameHandler3__GetEstablisherFrame.md](__FrameHandler3__GetEstablisherFrame.md) — `GetEstablisherFrame` at `0x1400060B8`
- [__FrameHandler3__GetUnwindTryBlock.md](__FrameHandler3__GetUnwindTryBlock.md) — `GetUnwindTryBlock` at `0x140007A3C`
- [__FrameHandler3__SetState.md](__FrameHandler3__SetState.md) — `SetState` at `0x140007A68`
- [__FrameHandler3__SetUnwindTryBlock.md](__FrameHandler3__SetUnwindTryBlock.md) — `SetUnwindTryBlock` at `0x140007A74`
- [__FrameHandler3__StateFromControlPc.md](__FrameHandler3__StateFromControlPc.md) — `StateFromControlPc` at `0x140007AB0`

### Calling functions

- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`

</details>

## Low p-code

- **Original instructions:** `44`
- **P-code instructions (operations):** `109`

<details>
<summary>Expand low p-code</summary>

### `0x14000A76C` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A771` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A776` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A77B` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A77C` `SUB RSP,0x20`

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

### `0x14000A780` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x14000A783` `MOV RDI,R8`

```text
RDI = COPY(R8)
```

### `0x14000A786` `MOV RCX,R8`

```text
RCX = COPY(R8)
```

### `0x14000A789` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x14000A78C` `CALL 0x140007ab0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A791:8)
CALL(ram[0x140007AB0]:8)
```

### `0x14000A791` `LEA R9,[RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x14000A796` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x14000A799` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000A79C` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x14000A79F` `MOV EBX,EAX`

```text
EBX = COPY(EAX)
RBX = INT_ZEXT(EBX)
```

### `0x14000A7A1` `CALL 0x1400060b8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A7A6:8)
CALL(ram[0x1400060B8]:8)
```

### `0x14000A7A6` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x14000A7A9` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000A7AC` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x14000A7AF` `CALL 0x140007a3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A7B4:8)
CALL(ram[0x140007A3C]:8)
```

### `0x14000A7B4` `CMP EBX,EAX`

```text
unique_7A300:4 = COPY(EAX)
CF = INT_LESS(EBX, unique_7A300:4)
OF = INT_SBORROW(EBX, unique_7A300:4)
unique_7A500:4 = INT_SUB(EBX, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A7B6` `JLE 0x14000a7db`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000A7DB]:8, unique_25F00:1)
```

### `0x14000A7B8` `MOV R8D,EBX`

```text
R8D = COPY(EBX)
R8 = INT_ZEXT(R8D)
```

### `0x14000A7BB` `LEA RCX,[RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x14000A7C0` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x14000A7C3` `CALL 0x140007a68`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A7C8:8)
CALL(ram[0x140007A68]:8)
```

### `0x14000A7C8` `MOV R9D,EBX`

```text
R9D = COPY(EBX)
R9 = INT_ZEXT(R9D)
```

### `0x14000A7CB` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x14000A7CE` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000A7D1` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x14000A7D4` `CALL 0x140007a74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A7D9:8)
CALL(ram[0x140007A74]:8)
```

### `0x14000A7D9` `JMP 0x14000a7eb`

```text
BRANCH(ram[0x14000A7EB]:8)
```

### `0x14000A7DB` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x14000A7DE` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000A7E1` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x14000A7E4` `CALL 0x140007a3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A7E9:8)
CALL(ram[0x140007A3C]:8)
```

### `0x14000A7E9` `MOV EBX,EAX`

```text
EBX = COPY(EAX)
RBX = INT_ZEXT(EBX)
```

### `0x14000A7EB` `MOV RBP,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000A7F0` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x14000A7F2` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000A7F7` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000A7FC` `ADD RSP,0x20`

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

### `0x14000A800` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000A801` `RET`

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
#include "functions/FUN_14000A76C/FUN_14000A76C.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_1400060B8/FUN_1400060B8.h"
#include "functions/FUN_140007A3C/FUN_140007A3C.h"
#include "functions/FUN_140007A68/FUN_140007A68.h"
#include "functions/FUN_140007A74/FUN_140007A74.h"
#include "functions/FUN_140007AB0/FUN_140007AB0.h"

namespace __FrameHandler3 {

int4 __cdecl GetHandlerSearchState(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3)

{
  int4 iVar1;
  int4 iVar2;
  uint8 local_res20;

  iVar1 = FrameHandler3_ns::StateFromControlPc(param_3,param_2);
  FrameHandler3_ns::GetEstablisherFrame(param_1,param_2,param_3,&local_res20);
  iVar2 = FrameHandler3_ns::GetUnwindTryBlock(param_1,param_2,param_3);
  if (iVar2 < iVar1) {
    FrameHandler3_ns::SetState(&local_res20,param_3,iVar1);
    FrameHandler3_ns::SetUnwindTryBlock(param_1,param_2,param_3,iVar1);
  }
  else {
    iVar1 = FrameHandler3_ns::GetUnwindTryBlock(param_1,param_2,param_3);
  }
  return iVar1;
}
} // namespace __FrameHandler3
```
