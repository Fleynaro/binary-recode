# Function `operator_delete` at `0x140002298`

## Function information

- **Entry address:** `0x140002298`
- **Name:** `operator_delete`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl operator_delete(void_t* param_1, uint8 param_2)`
- **Body ranges:** `0x140002298-0x14000229C`
- **Body address count:** `5`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [operator_delete__1400022A0.md](operator_delete__1400022A0.md) — `operator_delete_` at `0x1400022A0`

### Calling functions

- [type__info__scalar_deleting_destructor.md](type__info__scalar_deleting_destructor.md) — `type::info::scalar_deleting_destructor` at `0x14000226C`
- [std__bad__exception__scalar_deleting_destructor.md](std__bad__exception__scalar_deleting_destructor.md) — `scalar_deleting_destructor` at `0x140009BD4`
- [std__exception__scalar_deleting_destructor.md](std__exception__scalar_deleting_destructor.md) — `scalar_deleting_destructor` at `0x140009C18`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x140002298` `JMP 0x1400022a0`

```text
BRANCH(ram[0x1400022A0]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbVoidPointer` |
| Parameter `param_2` | [`uint8`](types/uint8.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002298/FUN_140002298.h"
#include "types/builtins.h"
#include "functions/FUN_1400022A0/FUN_1400022A0.h"


void_t __cdecl operator_delete(void_t* param_1, uint8 param_2)

{
  operator_delete_(param_1);
  return;
}
```
