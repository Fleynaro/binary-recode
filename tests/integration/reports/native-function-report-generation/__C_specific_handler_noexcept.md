# Function `__C_specific_handler_noexcept` at `0x140007238`

## Function information

- **Entry address:** `0x140007238`
- **Name:** `__C_specific_handler_noexcept`
- **Namespace:** `Global`
- **Signature:** `::_EXCEPTION_DISPOSITION __cdecl __C_specific_handler_noexcept(::_EXCEPTION_RECORD* param_1, void_t* param_2, ::_CONTEXT* param_3, ::_DISPATCHER_CONTEXT* param_4)`
- **Body ranges:** `0x140007238-0x140007281`
- **Body address count:** `74`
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

- [terminate.md](terminate.md) — `terminate` at `0x140005350`
- [__C_specific_handler.md](__C_specific_handler.md) — `__C_specific_handler` at `0x140006F64`
- [vcrt__getptd.md](vcrt__getptd.md) — `vcrt::getptd` at `0x140007938`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `21`
- **P-code instructions (operations):** `91`

<details>
<summary>Expand low p-code</summary>

### `0x140007238` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000723D` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000723E` `SUB RSP,0x20`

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

### `0x140007242` `MOV RDI,R8`

```text
RDI = COPY(R8)
```

### `0x140007245` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140007248` `CALL 0x140006f64`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000724D:8)
CALL(ram[0x140006F64]:8)
```

### `0x14000724D` `TEST byte ptr [RBX + 0x4],0x66`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x66:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007251` `JNZ 0x140007260`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007260]:8, unique_24F00:1)
```

### `0x140007253` `CMP dword ptr [RBX],0xe06d7363`

```text
unique_23D00:4 = LOAD(ram, RBX)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xE06D7363:4)
OF = INT_SBORROW(unique_78200:4, 0xE06D7363:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xE06D7363:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007259` `JNZ 0x140007260`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007260]:8, unique_24F00:1)
```

### `0x14000725B` `CMP EAX,0x1`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x1:4)
OF = INT_SBORROW(unique_78B00:4, 0x1:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x1:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000725E` `JZ 0x14000726b`

```text
CBRANCH(ram[0x14000726B]:8, ZF)
```

### `0x140007260` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140007265` `ADD RSP,0x20`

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

### `0x140007269` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000726A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000726B` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007270:8)
CALL(ram[0x140007938]:8)
```

### `0x140007270` `MOV qword ptr [RAX + 0x20],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140007274` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007279:8)
CALL(ram[0x140007938]:8)
```

### `0x140007279` `MOV qword ptr [RAX + 0x28],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000727D` `CALL 0x140005350`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007282:8)
CALL(ram[0x140005350]:8)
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
#include "functions/FUN_140007238/FUN_140007238.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140005350/FUN_140005350.h"
#include "functions/FUN_140006F64/FUN_140006F64.h"
#include "functions/FUN_140007938/FUN_140007938.h"


::_EXCEPTION_DISPOSITION __cdecl __C_specific_handler_noexcept(::_EXCEPTION_RECORD* param_1, void_t* param_2, ::_CONTEXT* param_3, ::_DISPATCHER_CONTEXT* param_4)

{
  _EXCEPTION_DISPOSITION _Var1;
  vcrt::ptd* pvVar2;

  _Var1 = __C_specific_handler(param_1,param_2,param_3,param_4);
  if ((((param_1->ExceptionFlags & 0x66) == 0) && (param_1->ExceptionCode == 0xe06d7363)) &&
     (_Var1 == ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch)) {
    pvVar2 = vcrt::getptd();
    pvVar2->_curexception = param_1;
    pvVar2 = vcrt::getptd();
    pvVar2->_curcontext = param_3;
                    /* WARNING: Subroutine does not return */
    terminate();
  }
  return _Var1;
}
```
