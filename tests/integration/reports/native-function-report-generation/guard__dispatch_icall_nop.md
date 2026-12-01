# Function `guard::dispatch_icall_nop` at `0x14000D750`

## Function information

- **Entry address:** `0x14000D750`
- **Name:** `guard::dispatch_icall_nop`
- **Namespace:** `guard`
- **Signature:** `void_t __cdecl dispatch_icall_nop(void)`
- **Body ranges:** `0x14000D750-0x14000D751`
- **Body address count:** `2`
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
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x14000D750` `JMP RAX`

```text
BRANCHIND(RAX)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000D750/FUN_14000D750.h"
#include "types/builtins.h"

namespace guard {

/* WARNING: This is an inlined function */

void_t __cdecl dispatch_icall_nop(void)

{
  code *UNRECOVERED_JUMPTABLE;

                    /* WARNING: Could not recover jumptable at 0x00014000d750. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*::re::unverified_call_target(reinterpret_cast<void (*)(void)>(UNRECOVERED_JUMPTABLE)))();
  return;
}
} // namespace guard
```
