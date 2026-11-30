# Function `acrt::update_multibyte_info` at `0x140005100`

## Function information

- **Entry address:** `0x140005100`
- **Name:** `acrt::update_multibyte_info`
- **Namespace:** `acrt`
- **Signature:** `void_t __cdecl update_multibyte_info(::acrt::ptd* param_1, ::crt::multibyte_data** param_2)`
- **Body ranges:** `0x140005100-0x140005130`
- **Body address count:** `49`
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

- [acrt__update_thread_multibyte_data.md](acrt__update_thread_multibyte_data.md) — `update_thread_multibyte_data` at `0x14000483C`

### Calling functions

- [_LocaleUpdate___LocaleUpdate.md](_LocaleUpdate___LocaleUpdate.md) — `_LocaleUpdate` at `0x140004108`

</details>

## Low p-code

- **Original instructions:** `14`
- **P-code instructions (operations):** `62`

<details>
<summary>Expand low p-code</summary>

### `0x140005100` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005102` `SUB RSP,0x20`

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

### `0x140005106` `MOV RAX,qword ptr [0x140019e68]`

```text
RAX = COPY(ram[0x140019E68]:8)
```

### `0x14000510D` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x140005110` `CMP qword ptr [RDX],RAX`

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

### `0x140005113` `JZ 0x14000512b`

```text
CBRANCH(ram[0x14000512B]:8, ZF)
```

### `0x140005115` `MOV EAX,dword ptr [RCX + 0x3a8]`

```text
unique_9100:8 = INT_ADD(RCX, 0x3A8:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000511B` `TEST dword ptr [0x1400197c0],EAX`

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

### `0x140005121` `JNZ 0x14000512b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000512B]:8, unique_24F00:1)
```

### `0x140005123` `CALL 0x14000483c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005128:8)
CALL(ram[0x14000483C]:8)
```

### `0x140005128` `MOV qword ptr [RBX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RBX, unique_D500:8)
```

### `0x14000512B` `ADD RSP,0x20`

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

### `0x14000512F` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140005130` `RET`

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
| Parameter `param_2` | `PdbFunctionType_6378` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140005100/FUN_140005100.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_14000483C/FUN_14000483C.h"
#include "globals/data/_global/default.h"
#include "globals/data/acrt/default.h"

namespace acrt {

void_t __cdecl update_multibyte_info(::acrt::ptd* param_1, ::crt::multibyte_data** param_2)

{
  crt::multibyte_data* pcVar1;

  if ((*param_2 != reinterpret_cast<crt::multibyte_data*>(current_multibyte_data)) &&
     ((__globallocalestatus & param_1->_own_locale) == 0)) {
    pcVar1 = acrt::update_thread_multibyte_data();
    *param_2 = pcVar1;
  }
  return;
}
} // namespace acrt
```
