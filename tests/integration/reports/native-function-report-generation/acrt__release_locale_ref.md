# Function `acrt::release_locale_ref` at `0x1400039F4`

## Function information

- **Entry address:** `0x1400039F4`
- **Name:** `acrt::release_locale_ref`
- **Namespace:** `acrt`
- **Signature:** `void_t __cdecl release_locale_ref(::crt::locale::data* param_1)`
- **Body ranges:** `0x1400039F4-0x140003A9B`
- **Body address count:** `168`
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

- [acrt__locale__release_lc_time_reference.md](acrt__locale__release_lc_time_reference.md) — `acrt::locale::release_lc_time_reference` at `0x1400039CC`

### Calling functions

- [replace_current_thread_locale_nolock.md](replace_current_thread_locale_nolock.md) — `replace_current_thread_locale_nolock` at `0x140002EC0`
- [_updatetlocinfoEx_nolock.md](_updatetlocinfoEx_nolock.md) — `_updatetlocinfoEx_nolock` at `0x140003B0C`

</details>

## Low p-code

- **Original instructions:** `43`
- **P-code instructions (operations):** `301`

<details>
<summary>Expand low p-code</summary>

### `0x1400039F4` `SUB RSP,0x28`

```text
CF = INT_LESS(RSP, 0x28:8)
OF = INT_SBORROW(RSP, 0x28:8)
RSP = INT_SUB(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400039F8` `TEST RCX,RCX`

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

### `0x1400039FB` `JZ 0x140003a97`

```text
CBRANCH(ram[0x140003A97]:8, ZF)
```

### `0x140003A01` `OR R9D,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9D = INT_OR(R9D, 0xFFFFFFFF:4)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003A05` `ADD.LOCK dword ptr [RCX + 0x10],R9D`

```text
CALLOTHER(0x11:4)
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_ADD(unique_D400:4, R9D)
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

### `0x140003A0A` `MOV RAX,qword ptr [RCX + 0xe0]`

```text
unique_9100:8 = INT_ADD(RCX, 0xE0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140003A11` `TEST RAX,RAX`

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

### `0x140003A14` `JZ 0x140003a1a`

```text
CBRANCH(ram[0x140003A1A]:8, ZF)
```

### `0x140003A16` `ADD.LOCK dword ptr [RAX],R9D`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RAX)
CF = INT_CARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, RAX)
OF = INT_SCARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, RAX)
unique_D400:4 = INT_ADD(unique_D400:4, R9D)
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

### `0x140003A1A` `MOV RAX,qword ptr [RCX + 0xf0]`

```text
unique_9100:8 = INT_ADD(RCX, 0xF0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140003A21` `TEST RAX,RAX`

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

### `0x140003A24` `JZ 0x140003a2a`

```text
CBRANCH(ram[0x140003A2A]:8, ZF)
```

### `0x140003A26` `ADD.LOCK dword ptr [RAX],R9D`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RAX)
CF = INT_CARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, RAX)
OF = INT_SCARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, RAX)
unique_D400:4 = INT_ADD(unique_D400:4, R9D)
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

### `0x140003A2A` `MOV RAX,qword ptr [RCX + 0xe8]`

```text
unique_9100:8 = INT_ADD(RCX, 0xE8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140003A31` `TEST RAX,RAX`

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

### `0x140003A34` `JZ 0x140003a3a`

```text
CBRANCH(ram[0x140003A3A]:8, ZF)
```

### `0x140003A36` `ADD.LOCK dword ptr [RAX],R9D`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RAX)
CF = INT_CARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, RAX)
OF = INT_SCARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, RAX)
unique_D400:4 = INT_ADD(unique_D400:4, R9D)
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

### `0x140003A3A` `MOV RAX,qword ptr [RCX + 0x100]`

```text
unique_9100:8 = INT_ADD(RCX, 0x100:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x140003A41` `TEST RAX,RAX`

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

### `0x140003A44` `JZ 0x140003a4a`

```text
CBRANCH(ram[0x140003A4A]:8, ZF)
```

### `0x140003A46` `ADD.LOCK dword ptr [RAX],R9D`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RAX)
CF = INT_CARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, RAX)
OF = INT_SCARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, RAX)
unique_D400:4 = INT_ADD(unique_D400:4, R9D)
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

### `0x140003A4A` `LEA RAX,[RCX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x38:8)
RAX = COPY(unique_8F00:8)
```

### `0x140003A4E` `MOV R8D,0x6`

```text
R8 = COPY(0x6:8)
```

### `0x140003A54` `LEA RDX,[0x1400191d8]`

```text
RDX = COPY(0x1400191D8:8)
```

### `0x140003A5B` `CMP qword ptr [RAX + -0x10],RDX`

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

### `0x140003A5F` `JZ 0x140003a6d`

```text
CBRANCH(ram[0x140003A6D]:8, ZF)
```

### `0x140003A61` `MOV RDX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RDX = COPY(unique_23E00:8)
```

### `0x140003A64` `TEST RDX,RDX`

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

### `0x140003A67` `JZ 0x140003a6d`

```text
CBRANCH(ram[0x140003A6D]:8, ZF)
```

### `0x140003A69` `ADD.LOCK dword ptr [RDX],R9D`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RDX)
CF = INT_CARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, RDX)
OF = INT_SCARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, RDX)
unique_D400:4 = INT_ADD(unique_D400:4, R9D)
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

### `0x140003A6D` `CMP qword ptr [RAX + -0x18],0x0`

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

### `0x140003A72` `JZ 0x140003a81`

```text
CBRANCH(ram[0x140003A81]:8, ZF)
```

### `0x140003A74` `MOV RDX,qword ptr [RAX + -0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFF8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140003A78` `TEST RDX,RDX`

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

### `0x140003A7B` `JZ 0x140003a81`

```text
CBRANCH(ram[0x140003A81]:8, ZF)
```

### `0x140003A7D` `ADD.LOCK dword ptr [RDX],R9D`

```text
CALLOTHER(0x11:4)
unique_D400:4 = LOAD(ram, RDX)
CF = INT_CARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, RDX)
OF = INT_SCARRY(unique_D400:4, R9D)
unique_D400:4 = LOAD(ram, RDX)
unique_D400:4 = INT_ADD(unique_D400:4, R9D)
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

### `0x140003A81` `ADD RAX,0x20`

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

### `0x140003A85` `SUB R8,0x1`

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

### `0x140003A89` `JNZ 0x140003a54`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003A54]:8, unique_24F00:1)
```

### `0x140003A8B` `MOV RCX,qword ptr [RCX + 0x120]`

```text
unique_9100:8 = INT_ADD(RCX, 0x120:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140003A92` `CALL 0x1400039cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003A97:8)
CALL(ram[0x1400039CC]:8)
```

### `0x140003A97` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003A9B` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4221` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400039F4/FUN_1400039F4.h"
#include "types/builtins.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_1400039CC/FUN_1400039CC.h"
#include "globals/data/acrt/default.h"

namespace acrt {

void_t __cdecl release_locale_ref(::crt::locale::data* param_1)

{
  int4* *ppiVar1;
  int8 iVar2;
  int4* piVar3;

  if (param_1 != 0) {
    LOCK();
    param_1->refcount = param_1->refcount + -1;
    UNLOCK();
    piVar3 = param_1->lconv_intl_refcount;
    if (piVar3 != 0) {
      LOCK();
      *piVar3 = *piVar3 + -1;
      UNLOCK();
    }
    piVar3 = param_1->lconv_mon_refcount;
    if (piVar3 != 0) {
      LOCK();
      *piVar3 = *piVar3 + -1;
      UNLOCK();
    }
    piVar3 = param_1->lconv_num_refcount;
    if (piVar3 != 0) {
      LOCK();
      *piVar3 = *piVar3 + -1;
      UNLOCK();
    }
    piVar3 = param_1->ctype1_refcount;
    if (piVar3 != 0) {
      LOCK();
      *piVar3 = *piVar3 + -1;
      UNLOCK();
    }
    ppiVar1 = &param_1->lc_category[0].wrefcount;
    iVar2 = 6;
    do {
      if (((wchar_t*)ppiVar1[-2] != (wchar_t*)0x1400191d8) && (piVar3 = *ppiVar1, piVar3 != 0)) {
        LOCK();
        *piVar3 = *piVar3 + -1;
        UNLOCK();
      }
      if ((((crt::locale::refcount *)(ppiVar1 + -3))->locale != 0) &&
         (piVar3 = ppiVar1[-1], piVar3 != 0)) {
        LOCK();
        *piVar3 = *piVar3 + -1;
        UNLOCK();
      }
      ppiVar1 = ppiVar1 + 4;
      iVar2 = iVar2 + -1;
    } while (iVar2 != 0);
    acrt::locale::release_lc_time_reference(param_1->lc_time_curr);
  }
  return;
}
} // namespace acrt
```
