# Function `_set_new_handler_` at `0x1400054D0`

## Function information

- **Entry address:** `0x1400054D0`
- **Name:** `_set_new_handler_`
- **Namespace:** `Global`
- **Signature:** `::PdbFunctionType_5863 __cdecl _set_new_handler_(int4 param_1)`
- **Body ranges:** `0x1400054D0-0x1400054DB`
- **Body address count:** `12`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_set_new_handler__140005470.md](_set_new_handler__140005470.md) — `_set_new_handler` at `0x140005470`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `2`
- **P-code instructions (operations):** `2`

<details>
<summary>Expand low p-code</summary>

### `0x1400054D0` `MOV RCX,qword ptr [0x1400197e0]`

```text
RCX = COPY(ram[0x1400197E0]:8)
```

### `0x1400054D7` `JMP 0x140005470`

```text
BRANCH(ram[0x140005470]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`int4`](types/int4.md) |
| Return type | `PdbFunctionType_7188` |

## Decompiled C

```c
#include "functions/FUN_1400054D0/FUN_1400054D0.h"
#include "types/builtins.h"
#include "functions/FUN_140005470/FUN_140005470.h"
#include "globals/data/_global/default.h"


::PdbFunctionType_5863 __cdecl _set_new_handler_(int4 param_1)

{
  PdbFunctionType_5863* pPVar1;

  pPVar1 = _set_new_handler((PdbFunctionType_5863*)recode_global___security_cookie);
  return pPVar1;
}
```
