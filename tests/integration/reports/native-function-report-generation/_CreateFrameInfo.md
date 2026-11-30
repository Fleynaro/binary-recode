# Function `_CreateFrameInfo` at `0x14000683C`

## Function information

- **Entry address:** `0x14000683C`
- **Name:** `_CreateFrameInfo`
- **Namespace:** `Global`
- **Signature:** `::FrameInfo* __cdecl _CreateFrameInfo(::FrameInfo* param_1, void_t* param_2)`
- **Body ranges:** `0x14000683C-0x140006875`
- **Body address count:** `58`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`

### Calling functions

- [__FrameHandler3__CxxCallCatchBlock.md](__FrameHandler3__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009C5C`
- [__FrameHandler4__CxxCallCatchBlock.md](__FrameHandler4__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009E48`

</details>

## Low p-code

- **Original instructions:** `18`
- **P-code instructions (operations):** `75`

<details>
<summary>Expand low p-code</summary>

### `0x14000683C` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000683E` `SUB RSP,0x20`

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

### `0x140006842` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140006845` `MOV qword ptr [RCX],RDX`

```text
unique_D500:8 = COPY(RDX)
STORE(ram, RCX, unique_D500:8)
```

### `0x140006848` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000684D:8)
CALL(ram[0x140007938]:8)
```

### `0x14000684D` `CMP RBX,qword ptr [RAX + 0x58]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x58:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RBX, unique_7A900:8)
OF = INT_SBORROW(RBX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RBX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006851` `JNC 0x14000685e`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000685E]:8, unique_24D00:1)
```

### `0x140006853` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006858:8)
CALL(ram[0x140007938]:8)
```

### `0x140006858` `MOV RCX,qword ptr [RAX + 0x58]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x58:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000685C` `JMP 0x140006860`

```text
BRANCH(ram[0x140006860]:8)
```

### `0x14000685E` `XOR ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, ECX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006860` `MOV qword ptr [RBX + 0x8],RCX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140006864` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006869:8)
CALL(ram[0x140007938]:8)
```

### `0x140006869` `MOV qword ptr [RAX + 0x58],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x58:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000686D` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140006870` `ADD RSP,0x20`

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

### `0x140006874` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140006875` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | `PdbFunctionType_8978` |
| Parameter `param_2` | `PdbVoidPointer` |

## Decompiled C

```c
#include "functions/FUN_14000683C/FUN_14000683C.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140007938/FUN_140007938.h"


::FrameInfo* __cdecl _CreateFrameInfo(::FrameInfo* param_1, void_t* param_2)

{
  vcrt::ptd* pvVar1;
  FrameInfo* pFVar2;

  param_1->pExceptionObject = param_2;
  pvVar1 = vcrt::getptd();
  if (param_1 < static_cast<FrameInfo*>(pvVar1->_pFrameInfoChain)) {
    pvVar1 = vcrt::getptd();
    pFVar2 = static_cast<FrameInfo*>(pvVar1->_pFrameInfoChain);
  }
  else {
    pFVar2 = 0;
  }
  param_1->pNext = pFVar2;
  pvVar1 = vcrt::getptd();
  pvVar1->_pFrameInfoChain = param_1;
  return param_1;
}
```
