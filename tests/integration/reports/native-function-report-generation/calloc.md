# Function `calloc` at `0x14000B420`

## Function information

- **Entry address:** `0x14000B420`
- **Name:** `calloc`
- **Namespace:** `Global`
- **Signature:** `void_t* __cdecl calloc(uint8 param_1, uint8 param_2)`
- **Body ranges:** `0x14000B420-0x14000B424`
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

- [_calloc_base.md](_calloc_base.md) — `_calloc_base` at `0x1400036F0`

### Calling functions

- [vcrt__getptd_noexit.md](vcrt__getptd_noexit.md) — `getptd_noexit` at `0x140007954`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x14000B420` `JMP 0x1400036f0`

```text
BRANCH(ram[0x1400036F0]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbVoidPointer` |
| Parameter `param_1`<br>Parameter `param_2` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_14000B420/FUN_14000B420.h"
#include "types/builtins.h"
#include "functions/FUN_1400036F0/FUN_1400036F0.h"


void_t* __cdecl calloc(uint8 param_1,uint8 param_2)

{
  void_t* pvVar1;

  pvVar1 = _calloc_base(param_1,param_2);
  return pvVar1;
}
```
