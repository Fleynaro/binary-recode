# Function `operator_delete_` at `0x1400022A0`

## Function information

- **Entry address:** `0x1400022A0`
- **Name:** `operator_delete_`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl operator_delete_(void_t* param_1)`
- **Body ranges:** `0x1400022A0-0x1400022A4`
- **Body address count:** `5`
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

- [free.md](free.md) — `free` at `0x140002650`

### Calling functions

- [operator_delete__140002298.md](operator_delete__140002298.md) — `operator_delete` at `0x140002298`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x1400022A0` `JMP 0x140002650`

```text
BRANCH(ram[0x140002650]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbVoidPointer` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400022A0/FUN_1400022A0.h"
#include "types/builtins.h"
#include "functions/FUN_140002650/FUN_140002650.h"


void_t __cdecl operator_delete_(void_t* param_1)

{
  free(param_1);
  return;
}
```
