# Function `ExFilterRethrowFH4` at `0x14000A2B4`

## Function information

- **Entry address:** `0x14000A2B4`
- **Name:** `ExFilterRethrowFH4`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl ExFilterRethrowFH4(::_EXCEPTION_POINTERS* param_1, ::EHExceptionRecord_* param_2, int4 param_3, int4* param_4)`
- **Body ranges:** `0x14000A2B4-0x14000A2E3`
- **Body address count:** `48`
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
- [ExFilterRethrow.md](ExFilterRethrow.md) — `ExFilterRethrow` at `0x14000A22C`

### Calling functions

- [__FrameHandler4__CxxCallCatchBlock____l1__filt0.md](__FrameHandler4__CxxCallCatchBlock____l1__filt0.md) — `filt0` at `0x14000DC9D`

</details>

## Low p-code

- **Original instructions:** `16`
- **P-code instructions (operations):** `61`

<details>
<summary>Expand low p-code</summary>

### `0x14000A2B4` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A2B9` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A2BA` `SUB RSP,0x20`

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

### `0x14000A2BE` `MOV EDI,R8D`

```text
EDI = COPY(R8D)
RDI = INT_ZEXT(EDI)
```

### `0x14000A2C1` `MOV R8,R9`

```text
R8 = COPY(R9)
```

### `0x14000A2C4` `CALL 0x14000a22c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A2C9:8)
CALL(ram[0x14000A22C]:8)
```

### `0x14000A2C9` `MOV EBX,EAX`

```text
EBX = COPY(EAX)
RBX = INT_ZEXT(EBX)
```

### `0x14000A2CB` `TEST EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A2CD` `JNZ 0x14000a2d7`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A2D7]:8, unique_24F00:1)
```

### `0x14000A2CF` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A2D4:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A2D4` `MOV dword ptr [RAX + 0x78],EDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x78:8)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A2D7` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x14000A2D9` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000A2DE` `ADD RSP,0x20`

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

### `0x14000A2E2` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000A2E3` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_3`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbFunctionType_4339` |
| Parameter `param_2` | `PdbFunctionType_7579` |
| Parameter `param_4` | `PdbSimplePointer_11` |

## Decompiled C

```c
#include "functions/FUN_14000A2B4/FUN_14000A2B4.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_14000A22C/FUN_14000A22C.h"


int4 __cdecl ExFilterRethrowFH4(::_EXCEPTION_POINTERS* param_1, ::EHExceptionRecord_* param_2, int4 param_3, int4* param_4)

{
  int4 iVar1;
  vcrt::ptd* pvVar2;

  iVar1 = ExFilterRethrow(param_1,param_2,param_4);
  if (iVar1 == 0) {
    pvVar2 = vcrt::getptd();
    pvVar2->_CatchStateInParent = param_3;
  }
  return iVar1;
}
```
