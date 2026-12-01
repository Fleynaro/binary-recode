# Function `_calloc_base` at `0x1400036F0`

## Function information

- **Entry address:** `0x1400036F0`
- **Name:** `_calloc_base`
- **Namespace:** `Global`
- **Signature:** `void_t* __cdecl _calloc_base(uint8 param_1, uint8 param_2)`
- **Body ranges:** `0x1400036F0-0x140003764`
- **Body address count:** `117`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`
- [_callnewh.md](_callnewh.md) — `_callnewh` at `0x1400053E0`
- [_query_new_mode.md](_query_new_mode.md) — `_query_new_mode` at `0x1400054E0`

### Calling functions

- [internal_get_ptd_head_slow.md](internal_get_ptd_head_slow.md) — `internal_get_ptd_head_slow` at `0x140002E08`
- [calloc.md](calloc.md) — `calloc` at `0x14000B420`
- [acrt__initialize_stdio.md](acrt__initialize_stdio.md) — `initialize_stdio` at `0x14000BA58`

</details>

## Low p-code

- **Original instructions:** `36`
- **P-code instructions (operations):** `155`

<details>
<summary>Expand low p-code</summary>

### `0x1400036F0` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400036F2` `SUB RSP,0x20`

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

### `0x1400036F6` `MOV R8,RDX`

```text
R8 = COPY(RDX)
```

### `0x1400036F9` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x1400036FC` `TEST RCX,RCX`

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

### `0x1400036FF` `JZ 0x14000370f`

```text
CBRANCH(ram[0x14000370F]:8, ZF)
```

### `0x140003701` `XOR EDX,EDX`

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

### `0x140003703` `LEA RAX,[RDX + -0x20]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFE0:8)
RAX = COPY(unique_8F00:8)
```

### `0x140003707` `DIV RBX`

```text
unique_83F00:16 = INT_ZEXT(RBX)
unique_84000:16 = INT_ZEXT(RDX)
unique_84100:16 = INT_LEFT(unique_84000:16, 0x40:4)
unique_84200:16 = INT_ZEXT(RAX)
unique_84400:16 = INT_OR(unique_84100:16, unique_84200:16)
unique_84600:16 = INT_DIV(unique_84400:16, unique_83F00:16)
RAX = SUBPIECE(unique_84600:16, 0x0:4)
unique_84900:16 = INT_REM(unique_84400:16, unique_83F00:16)
RDX = SUBPIECE(unique_84900:16, 0x0:4)
```

### `0x14000370A` `CMP RAX,R8`

```text
unique_7A900:8 = COPY(R8)
CF = INT_LESS(RAX, unique_7A900:8)
OF = INT_SBORROW(RAX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RAX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000370D` `JC 0x140003752`

```text
CBRANCH(ram[0x140003752]:8, CF)
```

### `0x14000370F` `IMUL RBX,R8`

```text
unique_92C00:16 = INT_SEXT(RBX)
unique_92D00:16 = INT_SEXT(R8)
unique_92F00:16 = INT_MULT(unique_92C00:16, unique_92D00:16)
RBX = INT_MULT(RBX, R8)
unique_93200:8 = SUBPIECE(unique_92F00:16, 0x8:4)
unique_5A200:16 = INT_SEXT(RBX)
CF = INT_NOTEQUAL(unique_5A200:16, unique_92F00:16)
OF = COPY(CF)
```

### `0x140003713` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x140003718` `TEST RBX,RBX`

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

### `0x14000371B` `CMOVZ RBX,RAX`

```text
unique_77200:8 = COPY(RAX)
unique_77300:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000371F]:8, unique_77300:1)
RBX = COPY(unique_77200:8)
```

### `0x14000371F` `JMP 0x140003736`

```text
BRANCH(ram[0x140003736]:8)
```

### `0x140003721` `CALL 0x1400054e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003726:8)
CALL(ram[0x1400054E0]:8)
```

### `0x140003726` `TEST EAX,EAX`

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

### `0x140003728` `JZ 0x140003752`

```text
CBRANCH(ram[0x140003752]:8, ZF)
```

### `0x14000372A` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000372D` `CALL 0x1400053e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003732:8)
CALL(ram[0x1400053E0]:8)
```

### `0x140003732` `TEST EAX,EAX`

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

### `0x140003734` `JZ 0x140003752`

```text
CBRANCH(ram[0x140003752]:8, ZF)
```

### `0x140003736` `MOV RCX,qword ptr [0x140019af8]`

```text
RCX = COPY(ram[0x140019AF8]:8)
```

### `0x14000373D` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x140003740` `MOV EDX,0x8`

```text
RDX = COPY(0x8:8)
```

### `0x140003745` `CALL qword ptr [0x14000e0c0]`

```text
unique_75000:8 = COPY(ram[0x14000E0C0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000374B:8)
CALLIND(unique_75000:8)
```

### `0x14000374B` `TEST RAX,RAX`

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

### `0x14000374E` `JZ 0x140003721`

```text
CBRANCH(ram[0x140003721]:8, ZF)
```

### `0x140003750` `JMP 0x14000375f`

```text
BRANCH(ram[0x14000375F]:8)
```

### `0x140003752` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003757:8)
CALL(ram[0x140002BBC]:8)
```

### `0x140003757` `MOV dword ptr [RAX],0xc`

```text
unique_D400:4 = COPY(0xC:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x14000375D` `XOR EAX,EAX`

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

### `0x14000375F` `ADD RSP,0x20`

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

### `0x140003763` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140003764` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbVoidPointer` |
| Parameter `param_1`<br>Parameter `param_2` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_1400036F0/FUN_1400036F0.h"
#include "types/builtins.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "functions/FUN_1400053E0/FUN_1400053E0.h"
#include "functions/FUN_1400054E0/FUN_1400054E0.h"
#include "globals/data/acrt/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t* __cdecl _calloc_base(uint8 param_1,uint8 param_2)

{
  int4 iVar1;
  void_t* pvVar2;
  int4* piVar3;

  if ((param_1 == 0) || (param_2 <= 0xffffffffffffffe0 / param_1)) {
    param_1 = param_1 * param_2;
    if (param_1 == 0) {
      param_1 = 1;
    }
    do {
      pvVar2 = (void_t*)__imp_HeapAlloc(acrt::heap,8,param_1);
      if (pvVar2 != 0) {
        return pvVar2;
      }
      iVar1 = _query_new_mode();
    } while ((iVar1 != 0) && (iVar1 = _callnewh(param_1), iVar1 != 0));
  }
  piVar3 = _errno();
  *piVar3 = 0xc;
  return 0;
}
```
