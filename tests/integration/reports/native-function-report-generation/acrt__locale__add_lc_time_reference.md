# Function `acrt::locale::add_lc_time_reference` at `0x14000396C`

## Function information

- **Entry address:** `0x14000396C`
- **Name:** `acrt::locale::add_lc_time_reference`
- **Namespace:** `acrt::locale`
- **Signature:** `int4 __cdecl add_lc_time_reference(::crt::lc_time_data* param_1)`
- **Body ranges:** `0x14000396C-0x140003992`
- **Body address count:** `39`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [acrt__add_locale_ref.md](acrt__add_locale_ref.md) — `acrt::add_locale_ref` at `0x140003768`

</details>

## Low p-code

- **Original instructions:** `11`
- **P-code instructions (operations):** `58`

<details>
<summary>Expand low p-code</summary>

### `0x14000396C` `TEST RCX,RCX`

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

### `0x14000396F` `JZ 0x14000398d`

```text
CBRANCH(ram[0x14000398D]:8, ZF)
```

### `0x140003971` `LEA RAX,[0x14000e5a0]`

```text
RAX = COPY(0x14000E5A0:8)
```

### `0x140003978` `CMP RCX,RAX`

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

### `0x14000397B` `JZ 0x14000398d`

```text
CBRANCH(ram[0x14000398D]:8, ZF)
```

### `0x14000397D` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x140003982` `XADD.LOCK dword ptr [RCX + 0x15c],EAX`

```text
CALLOTHER(0x11:4)
unique_9100:8 = INT_ADD(RCX, 0x15C:8)
unique_D400:4 = LOAD(ram, unique_9100:8)
CF = INT_CARRY(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, unique_9100:8)
OF = INT_SCARRY(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_19D600:4 = INT_ADD(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, unique_9100:8)
EAX = COPY(unique_D400:4)
unique_D400:4 = COPY(unique_19D600:4)
STORE(ram, unique_9100:8, unique_D400:4)
SF = INT_SLESS(unique_19D600:4, 0x0:4)
ZF = INT_EQUAL(unique_19D600:4, 0x0:4)
unique_58300:4 = INT_AND(unique_19D600:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
CALLOTHER(0x12:4)
```

### `0x14000398A` `INC EAX`

```text
OF = INT_SCARRY(EAX, 0x1:4)
EAX = INT_ADD(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000398C` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000398D` `MOV EAX,0x7fffffff`

```text
RAX = COPY(0x7FFFFFFF:8)
```

### `0x140003992` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbFunctionType_4665` |

## Decompiled C

```c
#include "functions/FUN_14000396C/FUN_14000396C.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"

namespace acrt {
namespace locale {

int4 __cdecl add_lc_time_reference(::crt::lc_time_data* param_1)

{
  int4 *piVar1;
  int4 iVar2;

  if ((param_1 == 0) || (param_1 == (crt::lc_time_data*)0x14000e5a0)) {
    return 0x7fffffff;
  }
  LOCK();
  piVar1 = &param_1->refcount;
  iVar2 = *piVar1;
  *piVar1 = *piVar1 + 1;
  UNLOCK();
  return iVar2 + 1;
}
} // namespace locale
} // namespace acrt
```
