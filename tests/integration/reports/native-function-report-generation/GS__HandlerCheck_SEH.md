# Function `GS::HandlerCheck_SEH` at `0x14000B38C`

## Function information

- **Entry address:** `0x14000B38C`
- **Name:** `GS::HandlerCheck_SEH`
- **Namespace:** `GS`
- **Signature:** `::_EXCEPTION_DISPOSITION __cdecl HandlerCheck_SEH(::_EXCEPTION_RECORD* param_1, void_t* param_2, ::_CONTEXT* param_3, ::_DISPATCHER_CONTEXT* param_4)`
- **Body ranges:** `0x14000B38C-0x14000B410`
- **Body address count:** `133`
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

- [__C_specific_handler.md](__C_specific_handler.md) — `__C_specific_handler` at `0x140006F64`
- [GS__HandlerCheckCommon.md](GS__HandlerCheckCommon.md) — `GS::HandlerCheckCommon` at `0x14000B1F4`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `40`
- **P-code instructions (operations):** `198`

<details>
<summary>Expand low p-code</summary>

### `0x14000B38C` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x14000B38F` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000B393` `MOV qword ptr [RAX + 0x10],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000B397` `MOV qword ptr [RAX + 0x18],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000B39B` `MOV qword ptr [RAX + 0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000B39F` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B3A1` `SUB RSP,0x20`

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

### `0x14000B3A5` `MOV R10,qword ptr [R9 + 0x38]`

```text
unique_8F00:8 = INT_ADD(R9, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R10 = COPY(unique_23E00:8)
```

### `0x14000B3A9` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x14000B3AC` `MOV R14,R8`

```text
R14 = COPY(R8)
```

### `0x14000B3AF` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x14000B3B2` `MOV RDX,R9`

```text
RDX = COPY(R9)
```

### `0x14000B3B5` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x14000B3B8` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x14000B3BB` `MOV EBX,dword ptr [R10]`

```text
unique_23D00:4 = LOAD(ram, R10)
EBX = COPY(unique_23D00:4)
RBX = INT_ZEXT(EBX)
```

### `0x14000B3BE` `SHL RBX,0x4`

```text
unique_C7500:4 = INT_AND(0x4:4, 0x3F:4)
unique_C7600:8 = COPY(RBX)
RBX = INT_LEFT(RBX, unique_C7500:4)
unique_5B100:1 = INT_EQUAL(unique_C7500:4, 0x0:4)
unique_5B200:4 = INT_SUB(unique_C7500:4, 0x1:4)
unique_5B300:8 = INT_LEFT(unique_C7600:8, unique_5B200:4)
unique_5B400:1 = INT_SLESS(unique_5B300:8, 0x0:8)
unique_0:1 = COPY(unique_5B100:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5B100:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5B400:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5B500:1 = INT_EQUAL(unique_C7500:4, 0x1:4)
unique_5B600:1 = INT_SLESS(RBX, 0x0:8)
unique_5B700:1 = INT_XOR(CF, unique_5B600:1)
unique_0:1 = COPY(unique_5B500:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B700:1)
unique_200:1 = BOOL_NEGATE(unique_5B500:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_C7500:4, 0x0:4)
unique_58A00:1 = INT_SLESS(RBX, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(RBX, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(RBX, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000B3C2` `ADD RBX,R10`

```text
CF = INT_CARRY(RBX, R10)
OF = INT_SCARRY(RBX, R10)
RBX = INT_ADD(RBX, R10)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B3C5` `LEA R8,[RBX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
R8 = COPY(unique_8F00:8)
```

### `0x14000B3C9` `CALL 0x14000b1f4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B3CE:8)
CALL(ram[0x14000B1F4]:8)
```

### `0x14000B3CE` `MOV EAX,dword ptr [RBP + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000B3D1` `AND AL,0x66`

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

### `0x14000B3D3` `NEG AL`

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

### `0x14000B3D5` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x14000B3DA` `SBB EDX,EDX`

```text
unique_57700:4 = INT_ZEXT(CF)
CF = INT_LESS(EDX, EDX)
OF = INT_SBORROW(EDX, EDX)
unique_57B00:4 = INT_SUB(EDX, EDX)
unique_57C00:1 = INT_LESS(unique_57B00:4, unique_57700:4)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:4, unique_57700:4)
OF = BOOL_XOR(OF, unique_57E00:1)
EDX = INT_SUB(unique_57B00:4, unique_57700:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B3DC` `NEG EDX`

```text
CF = INT_NOTEQUAL(EDX, 0x0:4)
OF = INT_SBORROW(0x0:4, EDX)
EDX = INT_2COMP(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
RDX = INT_ZEXT(EDX)
```

### `0x14000B3DE` `ADD EDX,EAX`

```text
CF = INT_CARRY(EDX, EAX)
OF = INT_SCARRY(EDX, EAX)
EDX = INT_ADD(EDX, EAX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B3E0` `TEST dword ptr [RBX + 0x4],EDX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_D3300:4 = INT_AND(unique_23D00:4, EDX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B3E3` `JZ 0x14000b3f6`

```text
CBRANCH(ram[0x14000B3F6]:8, ZF)
```

### `0x14000B3E5` `MOV R9,RDI`

```text
R9 = COPY(RDI)
```

### `0x14000B3E8` `MOV R8,R14`

```text
R8 = COPY(R14)
```

### `0x14000B3EB` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000B3EE` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x14000B3F1` `CALL 0x140006f64`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B3F6:8)
CALL(ram[0x140006F64]:8)
```

### `0x14000B3F6` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000B3FB` `MOV RBP,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000B400` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000B405` `MOV RDI,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x14000B40A` `ADD RSP,0x20`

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

### `0x14000B40E` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000B410` `RET`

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
#include "functions/FUN_14000B38C/FUN_14000B38C.h"
#include "types/builtins.h"
#include "types/pdb/GS/GS.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140006F64/FUN_140006F64.h"
#include "functions/FUN_14000B1F4/FUN_14000B1F4.h"

namespace GS {

::_EXCEPTION_DISPOSITION __cdecl HandlerCheck_SEH(::_EXCEPTION_RECORD* param_1, void_t* param_2, ::_CONTEXT* param_3, ::_DISPATCHER_CONTEXT* param_4)

{
  _EXCEPTION_DISPOSITION _Var1;
  uint4 uVar2;
  uint4 *puVar3;

  puVar3 = static_cast<uint4 *>(param_4->HandlerData);
  uVar2 = *puVar3;
  GS::HandlerCheckCommon(param_2,param_4,(GS::HANDLER_DATA*)(puVar3 + (uint8)uVar2 * 4 + 1));
  _Var1 = ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
  if ((puVar3[(uint8)uVar2 * 4 + 1] & (uint4)((param_1->ExceptionFlags & 0x66) != 0) + 1) != 0) {
    _Var1 = __C_specific_handler(param_1,param_2,param_3,param_4);
  }
  return _Var1;
}
} // namespace GS
```
