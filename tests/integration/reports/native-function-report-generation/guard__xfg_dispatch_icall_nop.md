# Function `guard::xfg_dispatch_icall_nop` at `0x14000D770`

## Function information

- **Entry address:** `0x14000D770`
- **Name:** `guard::xfg_dispatch_icall_nop`
- **Namespace:** `guard`
- **Signature:** `void_t __cdecl xfg_dispatch_icall_nop(void)`
- **Body ranges:** `0x14000D770-0x14000D775`
- **Body address count:** `6`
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

### `0x14000D770` `JMP qword ptr [0x14000e1f0]`

```text
BRANCHIND(ram[0x14000E1F0]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000D770/FUN_14000D770.h"
#include "types/builtins.h"
#include "globals/rdata/guard/default.h"

namespace guard {

void_t __cdecl xfg_dispatch_icall_nop(void)

{
  (*::re::unverified_call_target(reinterpret_cast<void (*)(void)>(dispatch_icall_fptr)))();
  return;
}
} // namespace guard
```
