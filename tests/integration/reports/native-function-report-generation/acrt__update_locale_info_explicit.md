# Function `acrt::update_locale_info_explicit` at `0x1400050C8`

## Function information

- **Entry address:** `0x1400050C8`
- **Name:** `acrt::update_locale_info_explicit`
- **Namespace:** `acrt`
- **Signature:** `void_t __cdecl update_locale_info_explicit(::acrt::ptd* param_1, ::crt::locale::data** param_2, uint8 param_3)`
- **Body ranges:** `0x1400050C8-0x1400050FC`
- **Body address count:** `53`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__update_thread_locale_data.md](acrt__update_thread_locale_data.md) — `update_thread_locale_data` at `0x140003A9C`

### Calling functions

- [crt__cached_ptd_host__update_locale_slow.md](crt__cached_ptd_host__update_locale_slow.md) — `update_locale_slow` at `0x1400059B0`

</details>

## Low p-code

- **Original instructions:** `15`
- **P-code instructions (operations):** `66`

<details>
<summary>Expand low p-code</summary>

### `0x1400050C8` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400050CA` `SUB RSP,0x20`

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

### `0x1400050CE` `LEA RAX,[0x140019af0]`

```text
RAX = COPY(0x140019AF0:8)
```

### `0x1400050D5` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x1400050D8` `MOV RAX,qword ptr [RAX + R8*0x8]`

```text
unique_9300:8 = INT_MULT(R8, 0x8:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400050DC` `CMP qword ptr [RDX],RAX`

```text
unique_23E00:8 = LOAD(ram, RDX)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RAX)
OF = INT_SBORROW(unique_79A00:8, RAX)
unique_79C00:8 = INT_SUB(unique_79A00:8, RAX)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400050DF` `JZ 0x1400050f7`

```text
CBRANCH(ram[0x1400050F7]:8, ZF)
```

### `0x1400050E1` `MOV EAX,dword ptr [RCX + 0x3a8]`

```text
unique_9100:8 = INT_ADD(RCX, 0x3A8:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400050E7` `TEST dword ptr [0x1400197c0],EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(ram[0x1400197C0]:4, EAX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400050ED` `JNZ 0x1400050f7`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400050F7]:8, unique_24F00:1)
```

### `0x1400050EF` `CALL 0x140003a9c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400050F4:8)
CALL(ram[0x140003A9C]:8)
```

### `0x1400050F4` `MOV qword ptr [RBX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RBX, unique_D500:8)
```

### `0x1400050F7` `ADD RSP,0x20`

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

### `0x1400050FB` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x1400050FC` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4687` |
| Parameter `param_2` | `PdbFunctionType_4995` |
| Parameter `param_3` | [`uint8`](types/uint8.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400050C8/FUN_1400050C8.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140003A9C/FUN_140003A9C.h"
#include "globals/data/_global/default.h"
#include "globals/data/acrt/default.h"

namespace acrt {

void_t __cdecl update_locale_info_explicit(::acrt::ptd* param_1, ::crt::locale::data** param_2, uint8 param_3)

{
  crt::locale::data* pcVar1;

  if ((*param_2 != *(crt::locale::data* *)(param_3 * 8 + 0x140019af0)) &&
     ((__globallocalestatus & param_1->_own_locale) == 0)) {
    pcVar1 = acrt::update_thread_locale_data();
    *param_2 = pcVar1;
  }
  return;
}
} // namespace acrt
```
