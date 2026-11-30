# Function `_IsExceptionObjectToBeDestroyed` at `0x140006E9C`

## Function information

- **Entry address:** `0x140006E9C`
- **Name:** `_IsExceptionObjectToBeDestroyed`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _IsExceptionObjectToBeDestroyed(void_t* param_1)`
- **Body ranges:** `0x140006E9C-0x140006ECA`
- **Body address count:** `47`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `4`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`

### Calling functions

- [__FrameHandler3__CxxCallCatchBlock.md](__FrameHandler3__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009C5C`
- [__FrameHandler4__CxxCallCatchBlock.md](__FrameHandler4__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009E48`
- [__FrameHandler3__CxxCallCatchBlock____l1__fin1.md](__FrameHandler3__CxxCallCatchBlock____l1__fin1.md) — `fin1` at `0x14000DC17`
- [__FrameHandler4__CxxCallCatchBlock____l1__fin1.md](__FrameHandler4__CxxCallCatchBlock____l1__fin1.md) — `fin1` at `0x14000DCCC`

</details>

## Low p-code

- **Original instructions:** `17`
- **P-code instructions (operations):** `76`

<details>
<summary>Expand low p-code</summary>

### `0x140006E9C` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140006E9E` `SUB RSP,0x20`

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

### `0x140006EA2` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140006EA5` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006EAA:8)
CALL(ram[0x140007938]:8)
```

### `0x140006EAA` `MOV RDX,qword ptr [RAX + 0x58]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x58:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140006EAE` `JMP 0x140006eb9`

```text
BRANCH(ram[0x140006EB9]:8)
```

### `0x140006EB0` `CMP qword ptr [RDX],RBX`

```text
unique_23E00:8 = LOAD(ram, RDX)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RBX)
OF = INT_SBORROW(unique_79A00:8, RBX)
unique_79C00:8 = INT_SUB(unique_79A00:8, RBX)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006EB3` `JZ 0x140006ec7`

```text
CBRANCH(ram[0x140006EC7]:8, ZF)
```

### `0x140006EB5` `MOV RDX,qword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140006EB9` `TEST RDX,RDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDX, RDX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006EBC` `JNZ 0x140006eb0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140006EB0]:8, unique_24F00:1)
```

### `0x140006EBE` `LEA EAX,[RDX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140006EC1` `ADD RSP,0x20`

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

### `0x140006EC5` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140006EC6` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140006EC7` `XOR EAX,EAX`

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

### `0x140006EC9` `JMP 0x140006ec1`

```text
BRANCH(ram[0x140006EC1]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbVoidPointer` |

## Decompiled C

```c
#include "functions/FUN_140006E9C/FUN_140006E9C.h"
#include "types/builtins.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140007938/FUN_140007938.h"


int4 __cdecl _IsExceptionObjectToBeDestroyed(void_t* param_1)

{
  vcrt::ptd* pvVar1;
  undefined8 *pxVar2;

  pvVar1 = vcrt::getptd();
  pxVar2 = static_cast<undefined8 *>(pvVar1->_pFrameInfoChain);
  while( true ) {
    if (pxVar2 == 0) {
      return 1;
    }
    if ((void_t*)*pxVar2 == param_1) break;
    pxVar2 = (undefined8 *)pxVar2[1];
  }
  return 0;
}
```
