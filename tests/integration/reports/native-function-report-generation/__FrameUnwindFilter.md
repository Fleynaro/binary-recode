# Function `__FrameUnwindFilter` at `0x140006EF0`

## Function information

- **Entry address:** `0x140006EF0`
- **Name:** `__FrameUnwindFilter`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl __FrameUnwindFilter(::_EXCEPTION_POINTERS* param_1)`
- **Body ranges:** `0x140006EF0-0x140006F54`
- **Body address count:** `101`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [terminate.md](terminate.md) — `terminate` at `0x140005350`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`

### Calling functions

- [__FrameHandler3__FrameUnwindToState____l1__filt0.md](__FrameHandler3__FrameUnwindToState____l1__filt0.md) — `filt0` at `0x14000DD5D`
- [__FrameHandler4__FrameUnwindToState____l1__filt0.md](__FrameHandler4__FrameUnwindToState____l1__filt0.md) — `filt0` at `0x14000DD96`

</details>

## Low p-code

- **Original instructions:** `28`
- **P-code instructions (operations):** `138`

<details>
<summary>Expand low p-code</summary>

### `0x140006EF0` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006EF5` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140006EF6` `SUB RSP,0x20`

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

### `0x140006EFA` `MOV RDI,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RDI = COPY(unique_23E00:8)
```

### `0x140006EFD` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140006F00` `CMP dword ptr [RDI],0xe0434352`

```text
unique_23D00:4 = LOAD(ram, RDI)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xE0434352:4)
OF = INT_SBORROW(unique_78200:4, 0xE0434352:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xE0434352:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006F06` `JZ 0x140006f1a`

```text
CBRANCH(ram[0x140006F1A]:8, ZF)
```

### `0x140006F08` `CMP dword ptr [RDI],0xe0434f4d`

```text
unique_23D00:4 = LOAD(ram, RDI)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xE0434F4D:4)
OF = INT_SBORROW(unique_78200:4, 0xE0434F4D:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xE0434F4D:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006F0E` `JZ 0x140006f1a`

```text
CBRANCH(ram[0x140006F1A]:8, ZF)
```

### `0x140006F10` `CMP dword ptr [RDI],0xe06d7363`

```text
unique_23D00:4 = LOAD(ram, RDI)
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

### `0x140006F16` `JZ 0x140006f3a`

```text
CBRANCH(ram[0x140006F3A]:8, ZF)
```

### `0x140006F18` `JMP 0x140006f2d`

```text
BRANCH(ram[0x140006F2D]:8)
```

### `0x140006F1A` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006F1F:8)
CALL(ram[0x140007938]:8)
```

### `0x140006F1F` `CMP dword ptr [RAX + 0x30],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x0:4)
OF = INT_SBORROW(unique_78B00:4, 0x0:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x0:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006F23` `JLE 0x140006f2d`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x140006F2D]:8, unique_25F00:1)
```

### `0x140006F25` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006F2A:8)
CALL(ram[0x140007938]:8)
```

### `0x140006F2A` `DEC dword ptr [RAX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SBORROW(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_SUB(unique_D400:4, 0x1:4)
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

### `0x140006F2D` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140006F32` `XOR EAX,EAX`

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

### `0x140006F34` `ADD RSP,0x20`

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

### `0x140006F38` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140006F39` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006F3A` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006F3F:8)
CALL(ram[0x140007938]:8)
```

### `0x140006F3F` `MOV qword ptr [RAX + 0x20],RDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006F43` `MOV RBX,qword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140006F47` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006F4C:8)
CALL(ram[0x140007938]:8)
```

### `0x140006F4C` `MOV qword ptr [RAX + 0x28],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006F50` `CALL 0x140005350`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006F55:8)
CALL(ram[0x140005350]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbFunctionType_4339` |

## Decompiled C

```c
#include "functions/FUN_140006EF0/FUN_140006EF0.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140005350/FUN_140005350.h"
#include "functions/FUN_140007938/FUN_140007938.h"


int4 __cdecl __FrameUnwindFilter(::_EXCEPTION_POINTERS* param_1)

{
  vcrt::ptd* pvVar1;
  _EXCEPTION_RECORD* p_Var2;
  _CONTEXT* p_Var3;

  p_Var2 = param_1->ExceptionRecord;
  if ((p_Var2->ExceptionCode == 0xe0434352) || (p_Var2->ExceptionCode == 0xe0434f4d)) {
    pvVar1 = vcrt::getptd();
    if (0 < pvVar1->_ProcessingThrow) {
      pvVar1 = vcrt::getptd();
      pvVar1->_ProcessingThrow = pvVar1->_ProcessingThrow + -1;
    }
  }
  else if (p_Var2->ExceptionCode == 0xe06d7363) {
    pvVar1 = vcrt::getptd();
    pvVar1->_curexception = p_Var2;
    p_Var3 = param_1->ContextRecord;
    pvVar1 = vcrt::getptd();
    pvVar1->_curcontext = p_Var3;
                    /* WARNING: Subroutine does not return */
    terminate();
  }
  return 0;
}
```
