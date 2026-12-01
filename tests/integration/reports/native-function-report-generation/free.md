# Function `free` at `0x140002650`

## Function information

- **Entry address:** `0x140002650`
- **Name:** `free`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl free(void_t* param_1)`
- **Body ranges:** `0x140002650-0x140002654`
- **Body address count:** `5`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `4`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`

### Calling functions

- [operator_delete__1400022A0.md](operator_delete__1400022A0.md) — `operator_delete_` at `0x1400022A0`
- [vcrt__getptd_noexit.md](vcrt__getptd_noexit.md) — `getptd_noexit` at `0x140007954`
- [__std_exception_copy.md](__std_exception_copy.md) — `__std_exception_copy` at `0x14000AF48`
- [__std_exception_destroy.md](__std_exception_destroy.md) — `__std_exception_destroy` at `0x14000AFD8`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x140002650` `JMP 0x140002c00`

```text
BRANCH(ram[0x140002C00]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbVoidPointer` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002650/FUN_140002650.h"
#include "types/builtins.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"


void_t __cdecl free(void_t* param_1)

{
  _free_base(param_1);
  return;
}
```
