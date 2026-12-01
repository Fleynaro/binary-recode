# Function `__CxxFrameHandler4` at `0x1400069AC`

## Function information

- **Entry address:** `0x1400069AC`
- **Name:** `__CxxFrameHandler4`
- **Namespace:** `Global`
- **Signature:** `::_EXCEPTION_DISPOSITION __cdecl __CxxFrameHandler4(::EHExceptionRecord_* param_1, uint8 param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4)`
- **Body ranges:** `0x1400069AC-0x140006A6A`
- **Body address count:** `191`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [FH4__DecompFuncInfo.md](FH4__DecompFuncInfo.md) — `DecompFuncInfo` at `0x140005EC8`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [__InternalCxxFrameHandlerWrapper___FrameHandler4.md](__InternalCxxFrameHandlerWrapper___FrameHandler4.md) — `__InternalCxxFrameHandlerWrapper___FrameHandler4_` at `0x140009980`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `49`
- **P-code instructions (operations):** `228`

<details>
<summary>Expand low p-code</summary>

### `0x1400069AC` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x1400069AF` `MOV qword ptr [RAX + 0x10],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400069B3` `MOV qword ptr [RAX + 0x18],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400069B7` `MOV qword ptr [RAX + 0x20],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400069BB` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400069BC` `SUB RSP,0x60`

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

### `0x1400069C0` `AND dword ptr [RAX + -0x24],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFDC:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400069C4` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x1400069C7` `AND dword ptr [RAX + -0x20],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFE0:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400069CB` `MOV RSI,R8`

```text
RSI = COPY(R8)
```

### `0x1400069CE` `AND dword ptr [RAX + -0x1c],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFE4:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400069D2` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x1400069D5` `AND dword ptr [RAX + -0x18],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFE8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400069D9` `AND dword ptr [RAX + -0x14],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFEC:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400069DD` `MOV RBX,qword ptr [R9 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R9, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400069E1` `MOV byte ptr [RAX + -0x28],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFD8:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x1400069E5` `MOV qword ptr [RAX + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400069E9` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400069EE:8)
CALL(ram[0x140007938]:8)
```

### `0x1400069EE` `MOV qword ptr [RAX + 0x60],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400069F2` `MOV RBX,qword ptr [RBP + 0x38]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400069F6` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400069FB:8)
CALL(ram[0x140007938]:8)
```

### `0x1400069FB` `MOV qword ptr [RAX + 0x68],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x68:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400069FF` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006A04:8)
CALL(ram[0x140007938]:8)
```

### `0x140006A04` `MOV RCX,qword ptr [RDI + 0x38]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140006A08` `LEA RDX,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x140006A0D` `MOV R8,qword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x140006A11` `MOV byte ptr [RSP + 0x20],0x0`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140006A16` `MOV ECX,dword ptr [RCX]`

```text
unique_23D00:4 = LOAD(ram, RCX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140006A18` `ADD RCX,qword ptr [RAX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(RCX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(RCX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = INT_ADD(RCX, unique_23E00:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006A1C` `MOV RAX,qword ptr [RDI + 0x10]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140006A20` `MOV R9D,dword ptr [RAX]`

```text
unique_23D00:4 = LOAD(ram, RAX)
R9D = COPY(unique_23D00:4)
R9 = INT_ZEXT(R9D)
```

### `0x140006A23` `CALL 0x140005ec8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006A28:8)
CALL(ram[0x140005EC8]:8)
```

### `0x140006A28` `MOV byte ptr [RSP + 0x38],0x0`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140006A2D` `LEA RAX,[RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
RAX = COPY(unique_9D00:8)
```

### `0x140006A32` `AND qword ptr [RSP + 0x30],0x0`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006A38` `LEA RDX,[RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x140006A3D` `AND dword ptr [RSP + 0x28],0x0`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_9D00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006A42` `MOV R9,RDI`

```text
R9 = COPY(RDI)
```

### `0x140006A45` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x140006A48` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006A4D` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x140006A50` `CALL 0x140009980`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006A55:8)
CALL(ram[0x140009980]:8)
```

### `0x140006A55` `LEA R11,[RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
R11 = COPY(unique_9D00:8)
```

### `0x140006A5A` `MOV RBX,qword ptr [R11 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R11, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140006A5E` `MOV RBP,qword ptr [R11 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R11, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140006A62` `MOV RSI,qword ptr [R11 + 0x28]`

```text
unique_8F00:8 = INT_ADD(R11, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140006A66` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x140006A69` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140006A6A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`_EXCEPTION_DISPOSITION`](types/_exception_disposition.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_4` | `PdbFunctionType_8495` |
| Parameter `param_2` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_1400069AC/FUN_1400069AC.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140005EC8/FUN_140005EC8.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_140009980/FUN_140009980.h"


::_EXCEPTION_DISPOSITION __cdecl __CxxFrameHandler4(::EHExceptionRecord_* param_1, uint8 param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4)

{
  _EXCEPTION_DISPOSITION _Var1;
  vcrt::ptd* pvVar2;
  uint8 uVar3;
  void_t* pvVar4;
  uint8 local_res8;
  FH4::FuncInfo4 FStack_28;

  FStack_28.bbtFlags = 0;
  FStack_28.dispUnwindMap = 0;
  FStack_28.dispTryBlockMap = 0;
  FStack_28.dispIPtoStateMap = 0;
  FStack_28.dispFrame = 0;
  uVar3 = param_4->ImageBase;
  FStack_28.header = (FH4::FuncInfoHeader)0x0;
  local_res8 = param_2;
  pvVar2 = vcrt::getptd();
  pvVar2->_ImageBase = uVar3;
  pvVar4 = (param_1->params).pThrowImageBase;
  pvVar2 = vcrt::getptd();
  pvVar2->_ThrowImageBase = (uint8)pvVar4;
  pvVar2 = vcrt::getptd();
  FH4::DecompFuncInfo((uint1*)((uint8)*(uint4 *)param_4->HandlerData + pvVar2->_ImageBase),
                      &FStack_28,param_4->ImageBase,param_4->FunctionEntry->BeginAddress,false);
  _Var1 = __InternalCxxFrameHandlerWrapper___FrameHandler4_
                    (param_1,&local_res8,param_3,param_4,&FStack_28,0,static_cast<uint8*>(nullptr),0)
  ;
  return _Var1;
}
```
