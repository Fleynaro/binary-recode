# Function `_realloc_base` at `0x140005CA0`

## Function information

- **Entry address:** `0x140005CA0`
- **Name:** `_realloc_base`
- **Namespace:** `Global`
- **Signature:** `void_t* __cdecl _realloc_base(void_t* param_1, uint8 param_2)`
- **Body ranges:** `0x140005CA0-0x140005D19`
- **Body address count:** `122`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `5`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`
- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [_malloc_base.md](_malloc_base.md) — `_malloc_base` at `0x140004DE0`
- [_callnewh.md](_callnewh.md) — `_callnewh` at `0x1400053E0`
- [_query_new_mode.md](_query_new_mode.md) — `_query_new_mode` at `0x1400054E0`

### Calling functions

- [_recalloc_base.md](_recalloc_base.md) — `_recalloc_base` at `0x140005AA0`

</details>

## Low p-code

- **Original instructions:** `38`
- **P-code instructions (operations):** `149`

<details>
<summary>Expand low p-code</summary>

### `0x140005CA0` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005CA5` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005CA6` `SUB RSP,0x20`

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

### `0x140005CAA` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x140005CAD` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x140005CB0` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005CB3` `JNZ 0x140005cbf`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005CBF]:8, unique_24F00:1)
```

### `0x140005CB5` `MOV RCX,RDX`

```text
RCX = COPY(RDX)
```

### `0x140005CB8` `CALL 0x140004de0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005CBD:8)
CALL(ram[0x140004DE0]:8)
```

### `0x140005CBD` `JMP 0x140005cde`

```text
BRANCH(ram[0x140005CDE]:8)
```

### `0x140005CBF` `TEST RBX,RBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RBX, RBX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005CC2` `JNZ 0x140005ccb`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005CCB]:8, unique_24F00:1)
```

### `0x140005CC4` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005CC9:8)
CALL(ram[0x140002C00]:8)
```

### `0x140005CC9` `JMP 0x140005cdc`

```text
BRANCH(ram[0x140005CDC]:8)
```

### `0x140005CCB` `CMP RBX,-0x20`

```text
unique_78E00:8 = COPY(RBX)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFE0:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFE0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFE0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005CCF` `JBE 0x140005cfe`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x140005CFE]:8, unique_25100:1)
```

### `0x140005CD1` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005CD6:8)
CALL(ram[0x140002BBC]:8)
```

### `0x140005CD6` `MOV dword ptr [RAX],0xc`

```text
unique_D400:4 = COPY(0xC:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x140005CDC` `XOR EAX,EAX`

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

### `0x140005CDE` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140005CE3` `ADD RSP,0x20`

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

### `0x140005CE7` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140005CE8` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140005CE9` `CALL 0x1400054e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005CEE:8)
CALL(ram[0x1400054E0]:8)
```

### `0x140005CEE` `TEST EAX,EAX`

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

### `0x140005CF0` `JZ 0x140005cd1`

```text
CBRANCH(ram[0x140005CD1]:8, ZF)
```

### `0x140005CF2` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140005CF5` `CALL 0x1400053e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005CFA:8)
CALL(ram[0x1400053E0]:8)
```

### `0x140005CFA` `TEST EAX,EAX`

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

### `0x140005CFC` `JZ 0x140005cd1`

```text
CBRANCH(ram[0x140005CD1]:8, ZF)
```

### `0x140005CFE` `MOV RCX,qword ptr [0x140019af8]`

```text
RCX = COPY(ram[0x140019AF8]:8)
```

### `0x140005D05` `MOV R9,RBX`

```text
R9 = COPY(RBX)
```

### `0x140005D08` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x140005D0B` `XOR EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_XOR(EDX, EDX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005D0D` `CALL qword ptr [0x14000e150]`

```text
unique_75000:8 = COPY(ram[0x14000E150]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005D13:8)
CALLIND(unique_75000:8)
```

### `0x140005D13` `TEST RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005D16` `JZ 0x140005ce9`

```text
CBRANCH(ram[0x140005CE9]:8, ZF)
```

### `0x140005D18` `JMP 0x140005cde`

```text
BRANCH(ram[0x140005CDE]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | `PdbVoidPointer` |
| Parameter `param_2` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140005CA0/FUN_140005CA0.h"
#include "types/builtins.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_140004DE0/FUN_140004DE0.h"
#include "functions/FUN_1400053E0/FUN_1400053E0.h"
#include "functions/FUN_1400054E0/FUN_1400054E0.h"
#include "globals/data/acrt/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t* __cdecl _realloc_base(void_t* param_1,uint8 param_2)

{
  int4 iVar1;
  void_t* pvVar2;
  int4* piVar3;

  if (param_1 == 0) {
    pvVar2 = _malloc_base(param_2);
  }
  else {
    if (param_2 == 0) {
      _free_base(param_1);
    }
    else {
      if (param_2 < 0xffffffffffffffe1) {
        do {
          pvVar2 = (void_t*)__imp_HeapReAlloc(acrt::heap,0,param_1,param_2);
          if (pvVar2 != 0) {
            return pvVar2;
          }
          iVar1 = _query_new_mode();
        } while ((iVar1 != 0) && (iVar1 = _callnewh(param_2), iVar1 != 0));
      }
      piVar3 = _errno();
      *piVar3 = 0xc;
    }
    pvVar2 = 0;
  }
  return pvVar2;
}
```
