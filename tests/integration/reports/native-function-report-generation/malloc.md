# Function `malloc` at `0x14000B430`

## Function information

- **Entry address:** `0x14000B430`
- **Name:** `malloc`
- **Namespace:** `Global`
- **Signature:** `void_t* __cdecl malloc(uint8 param_1)`
- **Body ranges:** `0x14000B430-0x14000B434`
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

- [_malloc_base.md](_malloc_base.md) — `_malloc_base` at `0x140004DE0`

### Calling functions

- [__std_exception_copy.md](__std_exception_copy.md) — `__std_exception_copy` at `0x14000AF48`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x14000B430` `JMP 0x140004de0`

```text
BRANCH(ram[0x140004DE0]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbVoidPointer` |
| Parameter `param_1` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_14000B430/FUN_14000B430.h"
#include "types/builtins.h"
#include "functions/FUN_140004DE0/FUN_140004DE0.h"


void_t* __cdecl malloc(uint8 param_1)

{
  void_t* pvVar1;

  pvVar1 = _malloc_base(param_1);
  return pvVar1;
}
```
