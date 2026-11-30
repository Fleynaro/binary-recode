# Function `vcrt::getptd_noexit` at `0x140007954`

## Function information

- **Entry address:** `0x140007954`
- **Name:** `vcrt::getptd_noexit`
- **Namespace:** `vcrt`
- **Signature:** `::vcrt::ptd* __cdecl getptd_noexit(void)`
- **Body ranges:** `0x140007954-0x140007A12`
- **Body address count:** `191`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [free.md](free.md) — `free` at `0x140002650`
- [vcrt__FlsGetValue.md](vcrt__FlsGetValue.md) — `FlsGetValue` at `0x14000AD9C`
- [vcrt__FlsSetValue.md](vcrt__FlsSetValue.md) — `FlsSetValue` at `0x14000ADE4`
- [calloc.md](calloc.md) — `calloc` at `0x14000B420`

### Calling functions

- [vcrt__getptd.md](vcrt__getptd.md) — `vcrt::getptd` at `0x140007938`

</details>

## Low p-code

- **Original instructions:** `53`
- **P-code instructions (operations):** `198`

<details>
<summary>Expand low p-code</summary>

### `0x140007954` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140007959` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000795E` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000795F` `SUB RSP,0x20`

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

### `0x140007963` `CMP dword ptr [0x1400197d0],-0x1`

```text
unique_78B00:4 = COPY(ram[0x1400197D0]:4)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFF:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFF:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFF:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000796A` `JNZ 0x140007973`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007973]:8, unique_24F00:1)
```

### `0x14000796C` `XOR EAX,EAX`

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

### `0x14000796E` `JMP 0x140007a03`

```text
BRANCH(ram[0x140007A03]:8)
```

### `0x140007973` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007979:8)
CALLIND(unique_75000:8)
```

### `0x140007979` `MOV ECX,dword ptr [0x1400197d0]`

```text
ECX = COPY(ram[0x1400197D0]:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000797F` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x140007981` `CALL 0x14000ad9c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007986:8)
CALL(ram[0x14000AD9C]:8)
```

### `0x140007986` `OR RDX,-0x1`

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

### `0x14000798A` `XOR ESI,ESI`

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

### `0x14000798C` `CMP RAX,RDX`

```text
unique_7A900:8 = COPY(RDX)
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

### `0x14000798F` `JZ 0x1400079f8`

```text
CBRANCH(ram[0x1400079F8]:8, ZF)
```

### `0x140007991` `TEST RAX,RAX`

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

### `0x140007994` `JZ 0x14000799b`

```text
CBRANCH(ram[0x14000799B]:8, ZF)
```

### `0x140007996` `MOV RSI,RAX`

```text
RSI = COPY(RAX)
```

### `0x140007999` `JMP 0x1400079f8`

```text
BRANCH(ram[0x1400079F8]:8)
```

### `0x14000799B` `MOV ECX,dword ptr [0x1400197d0]`

```text
ECX = COPY(ram[0x1400197D0]:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400079A1` `CALL 0x14000ade4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400079A6:8)
CALL(ram[0x14000ADE4]:8)
```

### `0x1400079A6` `TEST EAX,EAX`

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

### `0x1400079A8` `JZ 0x1400079f8`

```text
CBRANCH(ram[0x1400079F8]:8, ZF)
```

### `0x1400079AA` `MOV EDX,0x80`

```text
RDX = COPY(0x80:8)
```

### `0x1400079AF` `LEA ECX,[RDX + -0x7f]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFF81:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400079B2` `CALL 0x14000b420`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400079B7:8)
CALL(ram[0x14000B420]:8)
```

### `0x1400079B7` `MOV ECX,dword ptr [0x1400197d0]`

```text
ECX = COPY(ram[0x1400197D0]:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400079BD` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x1400079C0` `TEST RAX,RAX`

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

### `0x1400079C3` `JZ 0x1400079e9`

```text
CBRANCH(ram[0x1400079E9]:8, ZF)
```

### `0x1400079C5` `MOV RDX,RAX`

```text
RDX = COPY(RAX)
```

### `0x1400079C8` `CALL 0x14000ade4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400079CD:8)
CALL(ram[0x14000ADE4]:8)
```

### `0x1400079CD` `TEST EAX,EAX`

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

### `0x1400079CF` `JZ 0x1400079e3`

```text
CBRANCH(ram[0x1400079E3]:8, ZF)
```

### `0x1400079D1` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x1400079D4` `MOV dword ptr [RBX + 0x78],0xfffffffe`

```text
unique_8F00:8 = INT_ADD(RBX, 0x78:8)
unique_D400:4 = COPY(0xFFFFFFFE:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x1400079DB` `MOV RBX,RSI`

```text
RBX = COPY(RSI)
```

### `0x1400079DE` `MOV RSI,RAX`

```text
RSI = COPY(RAX)
```

### `0x1400079E1` `JMP 0x1400079f0`

```text
BRANCH(ram[0x1400079F0]:8)
```

### `0x1400079E3` `MOV ECX,dword ptr [0x1400197d0]`

```text
ECX = COPY(ram[0x1400197D0]:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400079E9` `XOR EDX,EDX`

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

### `0x1400079EB` `CALL 0x14000ade4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400079F0:8)
CALL(ram[0x14000ADE4]:8)
```

### `0x1400079F0` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x1400079F3` `CALL 0x140002650`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400079F8:8)
CALL(ram[0x140002650]:8)
```

### `0x1400079F8` `MOV ECX,EDI`

```text
ECX = COPY(EDI)
RCX = INT_ZEXT(ECX)
```

### `0x1400079FA` `CALL qword ptr [0x14000e070]`

```text
unique_75000:8 = COPY(ram[0x14000E070]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007A00:8)
CALLIND(unique_75000:8)
```

### `0x140007A00` `MOV RAX,RSI`

```text
RAX = COPY(RSI)
```

### `0x140007A03` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140007A08` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140007A0D` `ADD RSP,0x20`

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

### `0x140007A11` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140007A12` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbFunctionType_7942` |

## Decompiled C

```c
#include "functions/FUN_140007954/FUN_140007954.h"
#include "types/builtins.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140002650/FUN_140002650.h"
#include "functions/FUN_14000AD9C/FUN_14000AD9C.h"
#include "functions/FUN_14000ADE4/FUN_14000ADE4.h"
#include "functions/FUN_14000B420/FUN_14000B420.h"
#include "globals/data/vcrt/default.h"

namespace vcrt {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

::vcrt::ptd* __cdecl getptd_noexit(void)

{
  undefined4 xVar1;
  int4 iVar2;
  vcrt::ptd* pvVar3;
  vcrt::ptd* pvVar4;
  vcrt::ptd* pvVar5;

  if (flsindex == 0xffffffff) {
    pvVar3 = 0;
  }
  else {
    xVar1 = __imp_GetLastError();
    pvVar4 = static_cast<vcrt::ptd*>(vcrt::FlsGetValue(flsindex));
    pvVar3 = 0;
    if (pvVar4 != (vcrt::ptd*)0xffffffffffffffff) {
      if (pvVar4 == 0) {
        iVar2 = vcrt::FlsSetValue(flsindex,(void_t*)0xffffffffffffffff);
        if (iVar2 != 0) {
          pvVar4 = static_cast<vcrt::ptd*>(calloc(1,0x80));
          if ((pvVar4 == 0) || (iVar2 = vcrt::FlsSetValue(flsindex,pvVar4), iVar2 == 0)) {
            vcrt::FlsSetValue(flsindex,static_cast<void_t*>(nullptr));
            pvVar5 = pvVar4;
          }
          else {
            pvVar4->_CatchStateInParent = -2;
            pvVar5 = 0;
            pvVar3 = pvVar4;
          }
          free(pvVar5);
        }
      }
      else {
        pvVar3 = pvVar4;
      }
    }
    __imp_SetLastError(xVar1);
  }
  return pvVar3;
}
} // namespace vcrt
```
