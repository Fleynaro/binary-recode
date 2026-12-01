# Function `acrt::update_thread_multibyte_data` at `0x14000483C`

## Function information

- **Entry address:** `0x14000483C`
- **Name:** `acrt::update_thread_multibyte_data`
- **Namespace:** `acrt`
- **Signature:** `::crt::multibyte_data* __cdecl update_thread_multibyte_data(void)`
- **Body ranges:** `0x14000483C-0x140004857`
- **Body address count:** `28`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__getptd.md](acrt__getptd.md) — `getptd` at `0x140002F28`
- [update_thread_multibyte_data_internal.md](update_thread_multibyte_data_internal.md) — `update_thread_multibyte_data_internal_` at `0x140004724`

### Calling functions

- [acrt__update_multibyte_info.md](acrt__update_multibyte_info.md) — `update_multibyte_info` at `0x140005100`
- [acrt__update_multibyte_info_explicit.md](acrt__update_multibyte_info_explicit.md) — `update_multibyte_info_explicit` at `0x140005134`

</details>

## Low p-code

- **Original instructions:** `6`
- **P-code instructions (operations):** `24`

<details>
<summary>Expand low p-code</summary>

### `0x14000483C` `SUB RSP,0x28`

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

### `0x140004840` `CALL 0x140002f28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004845:8)
CALL(ram[0x140002F28]:8)
```

### `0x140004845` `LEA RDX,[0x140019e68]`

```text
RDX = COPY(0x140019E68:8)
```

### `0x14000484C` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x14000484F` `ADD RSP,0x28`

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

### `0x140004853` `JMP 0x140004724`

```text
BRANCH(ram[0x140004724]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbFunctionType_4227` |

## Decompiled C

```c
#include "functions/FUN_14000483C/FUN_14000483C.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002F28/FUN_140002F28.h"
#include "functions/FUN_140004724/FUN_140004724.h"
#include "globals/data/acrt/default.h"

namespace acrt {

::crt::multibyte_data* __cdecl update_thread_multibyte_data(void)

{
  acrt::ptd* paVar1;
  crt::multibyte_data* pcVar2;

  paVar1 = acrt::getptd();
  pcVar2 = update_thread_multibyte_data_internal_(paVar1,(crt::multibyte_data**)0x140019e68);
  return pcVar2;
}
} // namespace acrt
```
