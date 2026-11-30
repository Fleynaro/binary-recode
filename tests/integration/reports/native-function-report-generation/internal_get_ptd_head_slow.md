# Function `internal_get_ptd_head_slow` at `0x140002E08`

## Function information

- **Entry address:** `0x140002E08`
- **Name:** `internal_get_ptd_head_slow`
- **Namespace:** `Global`
- **Signature:** `::acrt::ptd* __cdecl internal_get_ptd_head_slow(void)`
- **Body ranges:** `0x140002E08-0x140002EBC`
- **Body address count:** `181`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [construct_ptd_array.md](construct_ptd_array.md) — `construct_ptd_array` at `0x140002D38`
- [_calloc_base.md](_calloc_base.md) — `_calloc_base` at `0x1400036F0`
- [acrt__FlsSetValue.md](acrt__FlsSetValue.md) — `FlsSetValue` at `0x140003DD0`

### Calling functions

- [acrt__getptd_head.md](acrt__getptd_head.md) — `acrt::getptd_head` at `0x140002F44`
- [acrt__getptd_noexit.md](acrt__getptd_noexit.md) — `acrt::getptd_noexit` at `0x140002F88`
- [acrt__getptd_noexit_explicit.md](acrt__getptd_noexit_explicit.md) — `acrt::getptd_noexit_explicit` at `0x140003018`

</details>

## Low p-code

- **Original instructions:** `51`
- **P-code instructions (operations):** `204`

<details>
<summary>Expand low p-code</summary>

### `0x140002E08` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002E0D` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002E12` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002E13` `SUB RSP,0x20`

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

### `0x140002E17` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002E1D:8)
CALLIND(unique_75000:8)
```

### `0x140002E1D` `MOV ECX,dword ptr [0x14001906c]`

```text
ECX = COPY(ram[0x14001906C]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002E23` `OR RDX,-0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RDX = INT_OR(RDX, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002E27` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x140002E29` `CALL 0x140003dd0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002E2E:8)
CALL(ram[0x140003DD0]:8)
```

### `0x140002E2E` `XOR ESI,ESI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ESI = INT_XOR(ESI, ESI)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002E30` `TEST EAX,EAX`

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

### `0x140002E32` `JNZ 0x140002e40`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002E40]:8, unique_24F00:1)
```

### `0x140002E34` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x140002E36` `CALL qword ptr [0x14000e070]`

```text
unique_75000:8 = COPY(ram[0x14000E070]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002E3C:8)
CALLIND(unique_75000:8)
```

### `0x140002E3C` `XOR EAX,EAX`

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

### `0x140002E3E` `JMP 0x140002ead`

```text
BRANCH(ram[0x140002EAD]:8)
```

### `0x140002E40` `MOV EDX,0x3c8`

```text
RDX = COPY(0x3C8:8)
```

### `0x140002E45` `MOV ECX,0x1`

```text
RCX = COPY(0x1:8)
```

### `0x140002E4A` `CALL 0x1400036f0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002E4F:8)
CALL(ram[0x1400036F0]:8)
```

### `0x140002E4F` `MOV ECX,dword ptr [0x14001906c]`

```text
ECX = COPY(ram[0x14001906C]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002E55` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x140002E58` `TEST RAX,RAX`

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

### `0x140002E5B` `JNZ 0x140002e6d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002E6D]:8, unique_24F00:1)
```

### `0x140002E5D` `XOR EDX,EDX`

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

### `0x140002E5F` `CALL 0x140003dd0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002E64:8)
CALL(ram[0x140003DD0]:8)
```

### `0x140002E64` `XOR ECX,ECX`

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

### `0x140002E66` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002E6B:8)
CALL(ram[0x140002C00]:8)
```

### `0x140002E6B` `JMP 0x140002e34`

```text
BRANCH(ram[0x140002E34]:8)
```

### `0x140002E6D` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x140002E70` `CALL 0x140003dd0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002E75:8)
CALL(ram[0x140003DD0]:8)
```

### `0x140002E75` `TEST EAX,EAX`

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

### `0x140002E77` `JNZ 0x140002e90`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002E90]:8, unique_24F00:1)
```

### `0x140002E79` `MOV ECX,dword ptr [0x14001906c]`

```text
ECX = COPY(ram[0x14001906C]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002E7F` `XOR EDX,EDX`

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

### `0x140002E81` `CALL 0x140003dd0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002E86:8)
CALL(ram[0x140003DD0]:8)
```

### `0x140002E86` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140002E89` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002E8E:8)
CALL(ram[0x140002C00]:8)
```

### `0x140002E8E` `JMP 0x140002ea2`

```text
BRANCH(ram[0x140002EA2]:8)
```

### `0x140002E90` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140002E93` `CALL 0x140002d38`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002E98:8)
CALL(ram[0x140002D38]:8)
```

### `0x140002E98` `XOR ECX,ECX`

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

### `0x140002E9A` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002E9F:8)
CALL(ram[0x140002C00]:8)
```

### `0x140002E9F` `MOV RSI,RBX`

```text
RSI = COPY(RBX)
```

### `0x140002EA2` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x140002EA4` `CALL qword ptr [0x14000e070]`

```text
unique_75000:8 = COPY(ram[0x14000E070]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002EAA:8)
CALLIND(unique_75000:8)
```

### `0x140002EAA` `MOV RAX,RSI`

```text
RAX = COPY(RSI)
```

### `0x140002EAD` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140002EB2` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140002EB7` `ADD RSP,0x20`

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

### `0x140002EBB` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140002EBC` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbFunctionType_4508` |

## Decompiled C

```c
#include "functions/FUN_140002E08/FUN_140002E08.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_140002D38/FUN_140002D38.h"
#include "functions/FUN_1400036F0/FUN_1400036F0.h"
#include "functions/FUN_140003DD0/FUN_140003DD0.h"
#include "globals/data/acrt/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

::acrt::ptd* __cdecl internal_get_ptd_head_slow(void)

{
  undefined4 xVar1;
  int4 iVar2;
  acrt::ptd* paVar3;

  xVar1 = __imp_GetLastError();
  iVar2 = acrt::FlsSetValue(acrt::flsindex,(void_t*)0xffffffffffffffff);
  if (iVar2 != 0) {
    paVar3 = static_cast<acrt::ptd*>(_calloc_base(1,0x3c8));
    if (paVar3 != 0) {
      iVar2 = acrt::FlsSetValue(acrt::flsindex,paVar3);
      if (iVar2 == 0) {
        acrt::FlsSetValue(acrt::flsindex,static_cast<void_t*>(nullptr));
        _free_base(paVar3);
        paVar3 = 0;
      }
      else {
        construct_ptd_array(paVar3);
        _free_base(static_cast<void_t*>(nullptr));
      }
      __imp_SetLastError(xVar1);
      return paVar3;
    }
    acrt::FlsSetValue(acrt::flsindex,static_cast<void_t*>(nullptr));
    _free_base(static_cast<void_t*>(nullptr));
  }
  __imp_SetLastError(xVar1);
  return 0;
}
```
