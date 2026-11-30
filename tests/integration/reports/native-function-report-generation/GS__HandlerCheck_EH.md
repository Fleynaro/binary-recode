# Function `GS::HandlerCheck_EH` at `0x14000D69C`

## Function information

- **Entry address:** `0x14000D69C`
- **Name:** `GS::HandlerCheck_EH`
- **Namespace:** `GS`
- **Signature:** `::_EXCEPTION_DISPOSITION __cdecl HandlerCheck_EH(::_EXCEPTION_RECORD* param_1, void_t* param_2, ::_CONTEXT* param_3, ::_DISPATCHER_CONTEXT* param_4)`
- **Body ranges:** `0x14000D69C-0x14000D71A`
- **Body address count:** `127`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__CxxFrameHandler3.md](__CxxFrameHandler3.md) — `__CxxFrameHandler3` at `0x140006924`
- [GS__HandlerCheckCommon.md](GS__HandlerCheckCommon.md) — `HandlerCheckCommon` at `0x14000B1F4`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `37`
- **P-code instructions (operations):** `145`

<details>
<summary>Expand low p-code</summary>

### `0x14000D69C` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x14000D69F` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D6A3` `MOV qword ptr [RAX + 0x10],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D6A7` `MOV qword ptr [RAX + 0x18],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D6AB` `MOV qword ptr [RAX + 0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D6AF` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000D6B1` `SUB RSP,0x20`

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

### `0x14000D6B5` `MOV RBX,qword ptr [R9 + 0x38]`

```text
unique_8F00:8 = INT_ADD(R9, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000D6B9` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x14000D6BC` `MOV R14,R8`

```text
R14 = COPY(R8)
```

### `0x14000D6BF` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x14000D6C2` `MOV RDX,R9`

```text
RDX = COPY(R9)
```

### `0x14000D6C5` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x14000D6C8` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x14000D6CB` `LEA R8,[RBX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
R8 = COPY(unique_8F00:8)
```

### `0x14000D6CF` `CALL 0x14000b1f4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D6D4:8)
CALL(ram[0x14000B1F4]:8)
```

### `0x14000D6D4` `MOV EAX,dword ptr [RBP + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000D6D7` `AND AL,0x66`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_AND(AL, 0x66:1)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D6D9` `NEG AL`

```text
CF = INT_NOTEQUAL(AL, 0x0:1)
OF = INT_SBORROW(0x0:1, AL)
AL = INT_2COMP(AL)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D6DB` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x14000D6E0` `SBB R8D,R8D`

```text
unique_57700:4 = INT_ZEXT(CF)
CF = INT_LESS(R8D, R8D)
OF = INT_SBORROW(R8D, R8D)
unique_57B00:4 = INT_SUB(R8D, R8D)
unique_57C00:1 = INT_LESS(unique_57B00:4, unique_57700:4)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:4, unique_57700:4)
OF = BOOL_XOR(OF, unique_57E00:1)
R8D = INT_SUB(unique_57B00:4, unique_57700:4)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D6E3` `NEG R8D`

```text
CF = INT_NOTEQUAL(R8D, 0x0:4)
OF = INT_SBORROW(0x0:4, R8D)
R8D = INT_2COMP(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
R8 = INT_ZEXT(R8D)
```

### `0x14000D6E6` `ADD R8D,EAX`

```text
CF = INT_CARRY(R8D, EAX)
OF = INT_SCARRY(R8D, EAX)
R8D = INT_ADD(R8D, EAX)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D6E9` `TEST dword ptr [RBX + 0x4],R8D`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_D3300:4 = INT_AND(unique_23D00:4, R8D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D6ED` `JZ 0x14000d700`

```text
CBRANCH(ram[0x14000D700]:8, ZF)
```

### `0x14000D6EF` `MOV R9,RDI`

```text
R9 = COPY(RDI)
```

### `0x14000D6F2` `MOV R8,R14`

```text
R8 = COPY(R14)
```

### `0x14000D6F5` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000D6F8` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x14000D6FB` `CALL 0x140006924`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D700:8)
CALL(ram[0x140006924]:8)
```

### `0x14000D700` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000D705` `MOV RBP,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000D70A` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000D70F` `MOV RDI,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x14000D714` `ADD RSP,0x20`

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

### `0x14000D718` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000D71A` `RET`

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
| Parameter `param_1` | `PdbFunctionType_4457` |
| Parameter `param_4` | `PdbFunctionType_7787` |
| Parameter `param_2` | `PdbVoidPointer` |

## Decompiled C

```c
#include "functions/FUN_14000D69C/FUN_14000D69C.h"
#include "types/builtins.h"
#include "types/pdb/GS/GS.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140006924/FUN_140006924.h"
#include "functions/FUN_14000B1F4/FUN_14000B1F4.h"

namespace GS {

::_EXCEPTION_DISPOSITION __cdecl HandlerCheck_EH(::_EXCEPTION_RECORD* param_1, void_t* param_2, ::_CONTEXT* param_3, ::_DISPATCHER_CONTEXT* param_4)

{
  _EXCEPTION_DISPOSITION _Var1;
  void_t* pvVar2;

  pvVar2 = param_4->HandlerData;
  GS::HandlerCheckCommon(param_2,param_4,(GS::HANDLER_DATA*)((int8)pvVar2 + 4));
  _Var1 = ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
  if ((*(uint4 *)((int8)pvVar2 + 4) & (uint4)((param_1->ExceptionFlags & 0x66) != 0) + 1) != 0) {
    _Var1 = __CxxFrameHandler3((EHExceptionRecord_*)param_1,(uint8)param_2,param_3,
                               (_xDISPATCHER_CONTEXT*)param_4);
  }
  return _Var1;
}
} // namespace GS
```
