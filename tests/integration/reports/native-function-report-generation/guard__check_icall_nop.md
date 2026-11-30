# Function `guard::check_icall_nop` at `0x140005170`

## Function information

- **Entry address:** `0x140005170`
- **Name:** `guard::check_icall_nop`
- **Namespace:** `guard`
- **Signature:** `void_t __cdecl check_icall_nop(uint8 param_1)`
- **Body ranges:** `0x140005170-0x140005172`
- **Body address count:** `3`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `4`

<details>
<summary>Expand low p-code</summary>

### `0x140005170` `RET 0x0`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSP = INT_ADD(RSP, 0x0:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`uint8`](types/uint8.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140005170/FUN_140005170.h"
#include "types/builtins.h"

namespace guard {

void_t __cdecl check_icall_nop(uint8 param_1)

{
  return;
}
} // namespace guard
```
