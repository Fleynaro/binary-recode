# Function `_msize` at `0x140005C90`

## Function information

- **Entry address:** `0x140005C90`
- **Name:** `_msize`
- **Namespace:** `Global`
- **Signature:** `uint8 __cdecl _msize(void_t* param_1)`
- **Body ranges:** `0x140005C90-0x140005C94`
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

- [_msize_base.md](_msize_base.md) — `_msize_base` at `0x140005C50`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x140005C90` `JMP 0x140005c50`

```text
BRANCH(ram[0x140005C50]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbVoidPointer` |
| Return type | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140005C90/FUN_140005C90.h"
#include "types/builtins.h"
#include "functions/FUN_140005C50/FUN_140005C50.h"


uint8 __cdecl _msize(void_t* param_1)

{
  uint8 uVar1;

  uVar1 = _msize_base(param_1);
  return uVar1;
}
```
