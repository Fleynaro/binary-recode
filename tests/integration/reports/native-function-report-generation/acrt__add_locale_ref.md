# Function `acrt::add_locale_ref` at `0x140003768`

## Function information

- **Entry address:** `0x140003768`
- **Name:** `acrt::add_locale_ref`
- **Namespace:** `acrt`
- **Signature:** `void_t __cdecl add_locale_ref(::crt::locale::data* param_1)`
- **Body ranges:** `0x140003768-0x1400037F2`
- **Body address count:** `139`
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

- [acrt__locale__add_lc_time_reference.md](acrt__locale__add_lc_time_reference.md) — `acrt::locale::add_lc_time_reference` at `0x14000396C`

### Calling functions

- [replace_current_thread_locale_nolock.md](replace_current_thread_locale_nolock.md) — `replace_current_thread_locale_nolock` at `0x140002EC0`
- [_updatetlocinfoEx_nolock.md](_updatetlocinfoEx_nolock.md) — `_updatetlocinfoEx_nolock` at `0x140003B0C`

</details>

## Low p-code

- **Original instructions:** `37`
- **P-code instructions (operations):** `244`

<details>
<summary>Expand low p-code</summary>

### `0x140003768` `INC.LOCK dword ptr [RCX + 0x10]`

```text
CALLOTHER(0x11:4)
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_ADD(unique_D400:4, 0x1:4)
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
CALLOTHER(0x12:4)
```

### `0x14000376C` `MOV RAX,qword ptr [RCX + 0xe0]`

```text
unique_9100:8 = INT_ADD(RCX, 0xE0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140003773` `TEST RAX,RAX`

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

### `0x140003776` `JZ 0x14000377b`

```text
CBRANCH(ram[0x14000377B]:8, ZF)
```

### `0x140003778` `INC.LOCK dword ptr [RAX]`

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

### `0x14000377B` `MOV RAX,qword ptr [RCX + 0xf0]`

```text
unique_9100:8 = INT_ADD(RCX, 0xF0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140003782` `TEST RAX,RAX`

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

### `0x140003785` `JZ 0x14000378a`

```text
CBRANCH(ram[0x14000378A]:8, ZF)
```

### `0x140003787` `INC.LOCK dword ptr [RAX]`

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

### `0x14000378A` `MOV RAX,qword ptr [RCX + 0xe8]`

```text
unique_9100:8 = INT_ADD(RCX, 0xE8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140003791` `TEST RAX,RAX`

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

### `0x140003794` `JZ 0x140003799`

```text
CBRANCH(ram[0x140003799]:8, ZF)
```

### `0x140003796` `INC.LOCK dword ptr [RAX]`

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

### `0x140003799` `MOV RAX,qword ptr [RCX + 0x100]`

```text
unique_9100:8 = INT_ADD(RCX, 0x100:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400037A0` `TEST RAX,RAX`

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

### `0x1400037A3` `JZ 0x1400037a8`

```text
CBRANCH(ram[0x1400037A8]:8, ZF)
```

### `0x1400037A5` `INC.LOCK dword ptr [RAX]`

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

### `0x1400037A8` `LEA RAX,[RCX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x38:8)
RAX = COPY(unique_8F00:8)
```

### `0x1400037AC` `MOV R8D,0x6`

```text
R8 = COPY(0x6:8)
```

### `0x1400037B2` `LEA RDX,[0x1400191d8]`

```text
RDX = COPY(0x1400191D8:8)
```

### `0x1400037B9` `CMP qword ptr [RAX + -0x10],RDX`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFF0:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RDX)
OF = INT_SBORROW(unique_79A00:8, RDX)
unique_79C00:8 = INT_SUB(unique_79A00:8, RDX)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400037BD` `JZ 0x1400037ca`

```text
CBRANCH(ram[0x1400037CA]:8, ZF)
```

### `0x1400037BF` `MOV RDX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RDX = COPY(unique_23E00:8)
```

### `0x1400037C2` `TEST RDX,RDX`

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

### `0x1400037C5` `JZ 0x1400037ca`

```text
CBRANCH(ram[0x1400037CA]:8, ZF)
```

### `0x1400037C7` `INC.LOCK dword ptr [RDX]`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RDX)
OF = INT_SCARRY(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, RDX)
unique_D400:4 = INT_ADD(unique_D400:4, 0x1:4)
STORE(ram, RDX, unique_D400:4)
unique_D400:4 = LOAD(ram, RDX)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RDX)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RDX)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
CALLOTHER(0x12:4)
```

### `0x1400037CA` `CMP qword ptr [RAX + -0x18],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFE8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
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

### `0x1400037CF` `JZ 0x1400037dd`

```text
CBRANCH(ram[0x1400037DD]:8, ZF)
```

### `0x1400037D1` `MOV RDX,qword ptr [RAX + -0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFF8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x1400037D5` `TEST RDX,RDX`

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

### `0x1400037D8` `JZ 0x1400037dd`

```text
CBRANCH(ram[0x1400037DD]:8, ZF)
```

### `0x1400037DA` `INC.LOCK dword ptr [RDX]`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RDX)
OF = INT_SCARRY(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, RDX)
unique_D400:4 = INT_ADD(unique_D400:4, 0x1:4)
STORE(ram, RDX, unique_D400:4)
unique_D400:4 = LOAD(ram, RDX)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RDX)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RDX)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
CALLOTHER(0x12:4)
```

### `0x1400037DD` `ADD RAX,0x20`

```text
CF = INT_CARRY(RAX, 0x20:8)
OF = INT_SCARRY(RAX, 0x20:8)
RAX = INT_ADD(RAX, 0x20:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400037E1` `SUB R8,0x1`

```text
CF = INT_LESS(R8, 0x1:8)
OF = INT_SBORROW(R8, 0x1:8)
R8 = INT_SUB(R8, 0x1:8)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400037E5` `JNZ 0x1400037b2`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400037B2]:8, unique_24F00:1)
```

### `0x1400037E7` `MOV RCX,qword ptr [RCX + 0x120]`

```text
unique_9100:8 = INT_ADD(RCX, 0x120:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400037EE` `JMP 0x14000396c`

```text
BRANCH(ram[0x14000396C]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4221` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140003768/FUN_140003768.h"
#include "types/builtins.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_14000396C/FUN_14000396C.h"
#include "globals/data/acrt/default.h"

namespace acrt {

void_t __cdecl add_locale_ref(::crt::locale::data* param_1)

{
  int4* *ppiVar1;
  int8 iVar2;
  int4* piVar3;

  LOCK();
  param_1->refcount = param_1->refcount + 1;
  UNLOCK();
  piVar3 = param_1->lconv_intl_refcount;
  if (piVar3 != 0) {
    LOCK();
    *piVar3 = *piVar3 + 1;
    UNLOCK();
  }
  piVar3 = param_1->lconv_mon_refcount;
  if (piVar3 != 0) {
    LOCK();
    *piVar3 = *piVar3 + 1;
    UNLOCK();
  }
  piVar3 = param_1->lconv_num_refcount;
  if (piVar3 != 0) {
    LOCK();
    *piVar3 = *piVar3 + 1;
    UNLOCK();
  }
  piVar3 = param_1->ctype1_refcount;
  if (piVar3 != 0) {
    LOCK();
    *piVar3 = *piVar3 + 1;
    UNLOCK();
  }
  ppiVar1 = &param_1->lc_category[0].wrefcount;
  iVar2 = 6;
  do {
    if (((wchar_t*)ppiVar1[-2] != (wchar_t*)0x1400191d8) && (piVar3 = *ppiVar1, piVar3 != 0)) {
      LOCK();
      *piVar3 = *piVar3 + 1;
      UNLOCK();
    }
    if ((((crt::locale::refcount *)(ppiVar1 + -3))->locale != 0) &&
       (piVar3 = ppiVar1[-1], piVar3 != 0)) {
      LOCK();
      *piVar3 = *piVar3 + 1;
      UNLOCK();
    }
    ppiVar1 = ppiVar1 + 4;
    iVar2 = iVar2 + -1;
  } while (iVar2 != 0);
  acrt::locale::add_lc_time_reference(param_1->lc_time_curr);
  return;
}
} // namespace acrt
```
