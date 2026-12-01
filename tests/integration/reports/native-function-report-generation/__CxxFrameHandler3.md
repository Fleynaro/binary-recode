# Function `__CxxFrameHandler3` at `0x140006924`

## Function information

- **Entry address:** `0x140006924`
- **Name:** `__CxxFrameHandler3`
- **Namespace:** `Global`
- **Signature:** `::_EXCEPTION_DISPOSITION __cdecl __CxxFrameHandler3(::EHExceptionRecord_* param_1, uint8 param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4)`
- **Body ranges:** `0x140006924-0x1400069A9`
- **Body address count:** `134`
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

- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [__InternalCxxFrameHandlerWrapper___FrameHandler3.md](__InternalCxxFrameHandlerWrapper___FrameHandler3.md) — `__InternalCxxFrameHandlerWrapper___FrameHandler3` at `0x140009978`

### Calling functions

- [GS__HandlerCheck_EH.md](GS__HandlerCheck_EH.md) — `HandlerCheck_EH` at `0x14000D69C`

</details>

## Low p-code

- **Original instructions:** `36`
- **P-code instructions (operations):** `123`

<details>
<summary>Expand low p-code</summary>

### `0x140006924` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x140006927` `MOV qword ptr [RAX + 0x10],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000692B` `MOV qword ptr [RAX + 0x18],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000692F` `MOV qword ptr [RAX + 0x20],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006933` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140006934` `SUB RSP,0x40`

```text
CF = INT_LESS(RSP, 0x40:8)
OF = INT_SBORROW(RSP, 0x40:8)
RSP = INT_SUB(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006938` `MOV RBX,qword ptr [R9 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R9, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000693C` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x14000693F` `MOV RSI,R8`

```text
RSI = COPY(R8)
```

### `0x140006942` `MOV qword ptr [RAX + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006946` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x140006949` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000694E:8)
CALL(ram[0x140007938]:8)
```

### `0x14000694E` `MOV qword ptr [RAX + 0x60],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006952` `MOV RBX,qword ptr [RBP + 0x38]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140006956` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000695B:8)
CALL(ram[0x140007938]:8)
```

### `0x14000695B` `MOV qword ptr [RAX + 0x68],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x68:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000695F` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006964:8)
CALL(ram[0x140007938]:8)
```

### `0x140006964` `MOV RCX,qword ptr [RDI + 0x38]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140006968` `MOV R9,RDI`

```text
R9 = COPY(RDI)
```

### `0x14000696B` `MOV R8,RSI`

```text
R8 = COPY(RSI)
```

### `0x14000696E` `MOV EDX,dword ptr [RCX]`

```text
unique_23D00:4 = LOAD(ram, RCX)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x140006970` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x140006973` `ADD RDX,qword ptr [RAX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = INT_ADD(RDX, unique_23E00:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006977` `XOR EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, EAX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006979` `MOV byte ptr [RSP + 0x38],AL`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D200:1 = COPY(AL)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x14000697D` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006982` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140006986` `MOV qword ptr [RSP + 0x20],RDX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000698B` `LEA RDX,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x140006990` `CALL 0x140009978`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006995:8)
CALL(ram[0x140009978]:8)
```

### `0x140006995` `MOV RBX,qword ptr [RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000699A` `MOV RBP,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000699F` `MOV RSI,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400069A4` `ADD RSP,0x40`

```text
CF = INT_CARRY(RSP, 0x40:8)
OF = INT_SCARRY(RSP, 0x40:8)
RSP = INT_ADD(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400069A8` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400069A9` `RET`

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
#include "functions/FUN_140006924/FUN_140006924.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_140009978/FUN_140009978.h"


::_EXCEPTION_DISPOSITION __cdecl __CxxFrameHandler3(::EHExceptionRecord_* param_1, uint8 param_2, ::_CONTEXT* param_3, ::_xDISPATCHER_CONTEXT* param_4)

{
  _EXCEPTION_DISPOSITION _Var1;
  vcrt::ptd* pvVar2;
  uint8 uVar3;
  void_t* pvVar4;
  uint8 local_res8;

  uVar3 = param_4->ImageBase;
  local_res8 = param_2;
  pvVar2 = vcrt::getptd();
  pvVar2->_ImageBase = uVar3;
  pvVar4 = (param_1->params).pThrowImageBase;
  pvVar2 = vcrt::getptd();
  pvVar2->_ThrowImageBase = (uint8)pvVar4;
  pvVar2 = vcrt::getptd();
  _Var1 = __InternalCxxFrameHandlerWrapper___FrameHandler3
                    (param_1,&local_res8,param_3,param_4,
                     (_s_FuncInfo*)((uint8)*(uint4 *)param_4->HandlerData + pvVar2->_ImageBase),0,
                     static_cast<uint8*>(nullptr),0);
  return _Var1;
}
```
