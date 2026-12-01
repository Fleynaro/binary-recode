# Function `_recalloc` at `0x140005B40`

## Function information

- **Entry address:** `0x140005B40`
- **Name:** `_recalloc`
- **Namespace:** `Global`
- **Signature:** `void_t* __cdecl _recalloc(void_t* param_1, uint8 param_2, uint8 param_3)`
- **Body ranges:** `0x140005B40-0x140005B44`
- **Body address count:** `5`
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

- [_recalloc_base.md](_recalloc_base.md) — `_recalloc_base` at `0x140005AA0`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x140005B40` `JMP 0x140005aa0`

```text
BRANCH(ram[0x140005AA0]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | `PdbVoidPointer` |
| Parameter `param_2`<br>Parameter `param_3` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140005B40/FUN_140005B40.h"
#include "types/builtins.h"
#include "functions/FUN_140005AA0/FUN_140005AA0.h"


void_t* __cdecl _recalloc(void_t* param_1,uint8 param_2,uint8 param_3)

{
  void_t* pvVar1;

  pvVar1 = _recalloc_base(param_1,param_2,param_3);
  return pvVar1;
}
```
