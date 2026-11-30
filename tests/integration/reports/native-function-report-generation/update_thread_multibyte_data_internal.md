# Function `update_thread_multibyte_data_internal_` at `0x140004724`

## Function information

- **Entry address:** `0x140004724`
- **Name:** `update_thread_multibyte_data_internal_`
- **Namespace:** `Global`
- **Signature:** `::crt::multibyte_data* __cdecl update_thread_multibyte_data_internal_(::acrt::ptd* param_1, ::crt::multibyte_data** param_2)`
- **Body ranges:** `0x140004724-0x1400047DA`
- **Body address count:** `183`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [abort.md](abort.md) — `abort` at `0x140002C58`
- [acrt__lock.md](acrt__lock.md) — `lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`

### Calling functions

- [setmbcp_internal.md](setmbcp_internal.md) — `setmbcp_internal_` at `0x1400044B4`
- [acrt__update_thread_multibyte_data.md](acrt__update_thread_multibyte_data.md) — `acrt::update_thread_multibyte_data` at `0x14000483C`

</details>

## Low p-code

- **Original instructions:** `47`
- **P-code instructions (operations):** `208`

<details>
<summary>Expand low p-code</summary>

### `0x140004724` `MOV qword ptr [RSP + 0x10],RBX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140004729` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000472E` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000472F` `SUB RSP,0x20`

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

### `0x140004733` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x140004736` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x140004739` `MOV EAX,dword ptr [0x1400197c0]`

```text
EAX = COPY(ram[0x1400197C0]:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000473F` `TEST dword ptr [RCX + 0x3a8],EAX`

```text
unique_9100:8 = INT_ADD(RCX, 0x3A8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23D00:4 = LOAD(ram, unique_9100:8)
unique_D3300:4 = INT_AND(unique_23D00:4, EAX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004745` `JZ 0x14000475a`

```text
CBRANCH(ram[0x14000475A]:8, ZF)
```

### `0x140004747` `CMP qword ptr [RCX + 0x90],0x0`

```text
unique_9100:8 = INT_ADD(RCX, 0x90:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
unique_78E00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_78E00:8, 0x0:8)
OF = INT_SBORROW(unique_78E00:8, 0x0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000474F` `JZ 0x14000475a`

```text
CBRANCH(ram[0x14000475A]:8, ZF)
```

### `0x140004751` `MOV RBX,qword ptr [RCX + 0x88]`

```text
unique_9100:8 = INT_ADD(RCX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RBX = COPY(unique_23E00:8)
```

### `0x140004758` `JMP 0x1400047be`

```text
BRANCH(ram[0x1400047BE]:8)
```

### `0x14000475A` `MOV ECX,0x5`

```text
RCX = COPY(0x5:8)
```

### `0x14000475F` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004764:8)
CALL(ram[0x140003B74]:8)
```

### `0x140004764` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140004765` `MOV RBX,qword ptr [RDI + 0x88]`

```text
unique_9100:8 = INT_ADD(RDI, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000476C` `MOV qword ptr [RSP + 0x30],RBX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140004771` `CMP RBX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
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

### `0x140004774` `JZ 0x1400047b4`

```text
CBRANCH(ram[0x1400047B4]:8, ZF)
```

### `0x140004776` `TEST RBX,RBX`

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

### `0x140004779` `JZ 0x14000479d`

```text
CBRANCH(ram[0x14000479D]:8, ZF)
```

### `0x14000477B` `OR EAX,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_OR(EAX, 0xFFFFFFFF:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000477E` `XADD.LOCK dword ptr [RBX],EAX`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RBX)
CF = INT_CARRY(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, RBX)
OF = INT_SCARRY(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, RBX)
unique_19D600:4 = INT_ADD(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, RBX)
EAX = COPY(unique_D400:4)
unique_D400:4 = COPY(unique_19D600:4)
STORE(ram, RBX, unique_D400:4)
SF = INT_SLESS(unique_19D600:4, 0x0:4)
ZF = INT_EQUAL(unique_19D600:4, 0x0:4)
unique_58300:4 = INT_AND(unique_19D600:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
CALLOTHER(0x12:4)
```

### `0x140004782` `CMP EAX,0x1`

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

### `0x140004785` `JNZ 0x14000479d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000479D]:8, unique_24F00:1)
```

### `0x140004787` `LEA RAX,[0x1400191e0]`

```text
RAX = COPY(0x1400191E0:8)
```

### `0x14000478E` `MOV RCX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004793` `CMP RCX,RAX`

```text
unique_7A900:8 = COPY(RAX)
CF = INT_LESS(RCX, unique_7A900:8)
OF = INT_SBORROW(RCX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RCX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004796` `JZ 0x14000479d`

```text
CBRANCH(ram[0x14000479D]:8, ZF)
```

### `0x140004798` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000479D:8)
CALL(ram[0x140002C00]:8)
```

### `0x14000479D` `MOV RAX,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
RAX = COPY(unique_23E00:8)
```

### `0x1400047A0` `MOV qword ptr [RDI + 0x88],RAX`

```text
unique_9100:8 = INT_ADD(RDI, 0x88:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x1400047A7` `MOV qword ptr [RSP + 0x30],RAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400047AC` `INC.LOCK dword ptr [RAX]`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RAX)
OF = INT_SCARRY(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, RAX)
unique_D400:4 = INT_ADD(unique_D400:4, 0x1:4)
STORE(ram, RAX, unique_D400:4)
unique_D400:4 = LOAD(ram, RAX)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RAX)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RAX)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
CALLOTHER(0x12:4)
```

### `0x1400047AF` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400047B4` `MOV ECX,0x5`

```text
RCX = COPY(0x5:8)
```

### `0x1400047B9` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400047BE:8)
CALL(ram[0x140003B90]:8)
```

### `0x1400047BE` `TEST RBX,RBX`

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

### `0x1400047C1` `JZ 0x1400047d6`

```text
CBRANCH(ram[0x1400047D6]:8, ZF)
```

### `0x1400047C3` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x1400047C6` `MOV RBX,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400047CB` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400047D0` `ADD RSP,0x20`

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

### `0x1400047D4` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400047D5` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400047D6` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400047DB:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbFunctionType_4227` |
| Parameter `param_1` | `PdbFunctionType_4687` |
| Parameter `param_2` | `PdbFunctionType_6378` |

## Decompiled C

```c
#include "functions/FUN_140004724/FUN_140004724.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"
#include "globals/data/_global/default.h"
#include "globals/data/acrt/default.h"


::crt::multibyte_data* __cdecl update_thread_multibyte_data_internal_(::acrt::ptd* param_1, ::crt::multibyte_data** param_2)

{
  crt::multibyte_data* pcVar1;
  int4 iVar2;

  if (((param_1->_own_locale & __globallocalestatus) == 0) || (param_1->_locale_info == 0)) {
    acrt::lock(::acrt::lock_id::__acrt_multibyte_cp_lock);
    pcVar1 = param_1->_multibyte_info;
    if (pcVar1 != *param_2) {
      if (pcVar1 != 0) {
        LOCK();
        iVar2 = pcVar1->refcount;
        pcVar1->refcount = pcVar1->refcount + -1;
        UNLOCK();
        if ((iVar2 == 1) && (pcVar1 != (crt::multibyte_data*)0x1400191e0)) {
          _free_base(pcVar1);
        }
      }
      pcVar1 = *param_2;
      param_1->_multibyte_info = pcVar1;
      LOCK();
      pcVar1->refcount = pcVar1->refcount + 1;
      UNLOCK();
    }
    acrt::unlock(::acrt::lock_id::__acrt_multibyte_cp_lock);
  }
  else {
    pcVar1 = param_1->_multibyte_info;
  }
  if (pcVar1 == 0) {
                    /* WARNING: Subroutine does not return */
    abort();
  }
  return pcVar1;
}
```
