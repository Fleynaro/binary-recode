# Function `CatchIt___FrameHandler3` at `0x1400081A0`

## Function information

- **Entry address:** `0x1400081A0`
- **Name:** `CatchIt___FrameHandler3`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl CatchIt___FrameHandler3(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::_s_FuncInfo* param_5, ::_s_HandlerType* param_6, ::_s_CatchableType* param_7, ::_s_TryBlockMapEntry* param_8, int4 param_9, uint8* param_10, uint1 param_11, uint1 param_12)`
- **Body ranges:** `0x1400081A0-0x140008270`
- **Body address count:** `209`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__FrameHandler3__GetEstablisherFrame.md](__FrameHandler3__GetEstablisherFrame.md) — `GetEstablisherFrame` at `0x1400060B8`
- [__FrameHandler3__UnwindNestedFrames.md](__FrameHandler3__UnwindNestedFrames.md) — `UnwindNestedFrames` at `0x140006454`
- [_GetImageBase.md](_GetImageBase.md) — `_GetImageBase` at `0x1400068CC`
- [BuildCatchObjectInternal___FrameHandler3.md](BuildCatchObjectInternal___FrameHandler3.md) — `BuildCatchObjectInternal___FrameHandler3` at `0x14000801C`

### Calling functions

- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [FindHandlerForForeignException___FrameHandler3.md](FindHandlerForForeignException___FrameHandler3.md) — `FindHandlerForForeignException___FrameHandler3` at `0x140008D1C`

</details>

## Low p-code

- **Original instructions:** `58`
- **P-code instructions (operations):** `175`

<details>
<summary>Expand low p-code</summary>

### `0x1400081A0` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x1400081A3` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400081A7` `MOV qword ptr [RAX + 0x18],R8`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400081AB` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400081AC` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400081AD` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400081AE` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400081B0` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400081B2` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400081B4` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400081B6` `SUB RSP,0x60`

```text
CF = INT_LESS(RSP, 0x60:8)
OF = INT_SBORROW(RSP, 0x60:8)
RSP = INT_SUB(RSP, 0x60:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400081BA` `MOV R13,qword ptr [RSP + 0xc0]`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
R13 = COPY(unique_23E00:8)
```

### `0x1400081C2` `MOV R15,R9`

```text
R15 = COPY(R9)
```

### `0x1400081C5` `MOV R12,RDX`

```text
R12 = COPY(RDX)
```

### `0x1400081C8` `LEA R9,[RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
R9 = COPY(unique_8F00:8)
```

### `0x1400081CC` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x1400081CF` `MOV R8,R13`

```text
R8 = COPY(R13)
```

### `0x1400081D2` `MOV RDX,R15`

```text
RDX = COPY(R15)
```

### `0x1400081D5` `MOV RCX,R12`

```text
RCX = COPY(R12)
```

### `0x1400081D8` `CALL 0x1400060b8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400081DD:8)
CALL(ram[0x1400060B8]:8)
```

### `0x1400081DD` `MOV R9,qword ptr [RSP + 0xd0]`

```text
unique_A600:8 = INT_ADD(0xD0:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
R9 = COPY(unique_23E00:8)
```

### `0x1400081E5` `MOV R14,RAX`

```text
R14 = COPY(RAX)
```

### `0x1400081E8` `MOV RSI,qword ptr [RSP + 0xc8]`

```text
unique_A600:8 = INT_ADD(0xC8:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400081F0` `TEST R9,R9`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R9, R9)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400081F3` `JZ 0x140008203`

```text
CBRANCH(ram[0x140008203]:8, ZF)
```

### `0x1400081F5` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x1400081F8` `MOV RDX,RAX`

```text
RDX = COPY(RAX)
```

### `0x1400081FB` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x1400081FE` `CALL 0x14000801c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008203:8)
CALL(ram[0x14000801C]:8)
```

### `0x140008203` `MOV RCX,qword ptr [RSP + 0xd8]`

```text
unique_A600:8 = INT_ADD(0xD8:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000820B` `MOV EBX,dword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EBX = COPY(unique_23D00:4)
RBX = INT_ZEXT(EBX)
```

### `0x14000820E` `MOV EDI,dword ptr [RCX]`

```text
unique_23D00:4 = LOAD(ram, RCX)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x140008210` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008215:8)
CALL(ram[0x1400068CC]:8)
```

### `0x140008215` `MOVSXD RCX,dword ptr [RSI + 0xc]`

```text
unique_8F00:8 = INT_ADD(RSI, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x140008219` `MOV R9,R14`

```text
R9 = COPY(R14)
```

### `0x14000821C` `MOV R8,qword ptr [RSP + 0xb0]`

```text
unique_A600:8 = INT_ADD(0xB0:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
R8 = COPY(unique_23E00:8)
```

### `0x140008224` `ADD RAX,RCX`

```text
CF = INT_CARRY(RAX, RCX)
OF = INT_SCARRY(RAX, RCX)
RAX = INT_ADD(RAX, RCX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008227` `MOV CL,byte ptr [RSP + 0xf8]`

```text
unique_A600:8 = INT_ADD(0xF8:8, RSP)
unique_23B00:1 = LOAD(ram, unique_A600:8)
CL = COPY(unique_23B00:1)
```

### `0x14000822E` `MOV RDX,RBP`

```text
RDX = COPY(RBP)
```

### `0x140008231` `MOV byte ptr [RSP + 0x50],CL`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_D200:1 = COPY(CL)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140008235` `MOV RCX,R12`

```text
RCX = COPY(R12)
```

### `0x140008238` `MOV qword ptr [RSP + 0x48],R15`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_D500:8 = COPY(R15)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000823D` `MOV qword ptr [RSP + 0x40],RSI`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008242` `MOV dword ptr [RSP + 0x38],EBX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140008246` `MOV dword ptr [RSP + 0x30],EDI`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000824A` `MOV qword ptr [RSP + 0x28],R13`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(R13)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000824F` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008254` `CALL 0x140006454`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008259:8)
CALL(ram[0x140006454]:8)
```

### `0x140008259` `MOV RBX,qword ptr [RSP + 0xa0]`

```text
unique_A600:8 = INT_ADD(0xA0:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RBX = COPY(unique_23E00:8)
```

### `0x140008261` `ADD RSP,0x60`

```text
CF = INT_CARRY(RSP, 0x60:8)
OF = INT_SCARRY(RSP, 0x60:8)
RSP = INT_ADD(RSP, 0x60:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008265` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x140008267` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x140008269` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x14000826B` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000826D` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000826E` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000826F` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x140008270` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_9` | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_8` | `PdbFunctionType_8480` |
| Parameter `param_5` | `PdbFunctionType_8486` |
| Parameter `param_4` | `PdbFunctionType_8495` |
| Parameter `param_6` | `PdbFunctionType_8519` |
| Parameter `param_7` | `PdbFunctionType_8523` |
| Parameter `param_10`<br>Parameter `param_2` | `PdbSimplePointer_6` |
| Parameter `param_11`<br>Parameter `param_12` | [`uint1`](types/uint1.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400081A0/FUN_1400081A0.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_1400060B8/FUN_1400060B8.h"
#include "functions/FUN_140006454/FUN_140006454.h"
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "functions/FUN_14000801C/FUN_14000801C.h"


void_t __cdecl CatchIt___FrameHandler3(::EHExceptionRecord_* param_1, uint8* param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4, ::_s_FuncInfo* param_5, ::_s_HandlerType* param_6, ::_s_CatchableType* param_7, ::_s_TryBlockMapEntry* param_8, int4 param_9, uint8* param_10, uint1 param_11, uint1 param_12)

{
  uint8* puVar1;
  uint8 uVar2;
  int4 iVar3;
  int4 iVar4;
  uint8 local_res10;
  _CONTEXT* local_res18;

  local_res18 = param_3;
  puVar1 = FrameHandler3_ns::GetEstablisherFrame(param_2,param_4,param_5,&local_res10);
  if (param_7 != 0) {
    BuildCatchObjectInternal___FrameHandler3(param_1,puVar1,param_6,param_7);
  }
  iVar3 = param_8->catchHigh;
  iVar4 = param_8->tryLow;
  uVar2 = _GetImageBase();
  FrameHandler3_ns::UnwindNestedFrames
            (param_2,param_1,local_res18,puVar1,(void_t*)(uVar2 + (int8)param_6->dispOfHandler),
             param_5,iVar4,iVar3,param_6,param_4,param_12);
  return;
}
```
