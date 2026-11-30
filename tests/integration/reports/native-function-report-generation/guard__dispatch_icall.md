# Function `guard::dispatch_icall` at `0x14000D730`

## Function information

- **Entry address:** `0x14000D730`
- **Name:** `guard::dispatch_icall`
- **Namespace:** `guard`
- **Signature:** `void_t __cdecl dispatch_icall(void)`
- **Body ranges:** `0x14000D730-0x14000D735`
- **Body address count:** `6`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `11`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [_invalid_parameter_internal.md](_invalid_parameter_internal.md) — `_invalid_parameter_internal` at `0x140002984`
- [_lambda_6e4b09c48022b2350581041d5f6b0c4c__operator.md](_lambda_6e4b09c48022b2350581041d5f6b0c4c__operator.md) — `operator__` at `0x1400031D0`
- [try_cor_exit_process.md](try_cor_exit_process.md) — `try_cor_exit_process` at `0x1400033A4`
- [raise.md](raise.md) — `raise` at `0x14000348C`
- [acrt__AppPolicyGetProcessTerminationMethodInternal.md](acrt__AppPolicyGetProcessTerminationMethodInternal.md) — `AppPolicyGetProcessTerminationMethodInternal` at `0x140003D60`
- [acrt__LCMapStringEx.md](acrt__LCMapStringEx.md) — `LCMapStringEx` at `0x140003DE0`
- [acrt__LocaleNameToLCID.md](acrt__LocaleNameToLCID.md) — `LocaleNameToLCID` at `0x140003ED4`
- [_initterm.md](_initterm.md) — `_initterm` at `0x140005180`
- [_lambda_f03950bc5685219e0bcd2087efbe011e__operator.md](_lambda_f03950bc5685219e0bcd2087efbe011e__operator.md) — `operator_` at `0x1400051F4`
- [terminate.md](terminate.md) — `terminate` at `0x140005350`
- [_callnewh.md](_callnewh.md) — `_callnewh` at `0x1400053E0`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x14000D730` `JMP qword ptr [0x14000e1f0]`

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
#include "functions/FUN_14000D730/FUN_14000D730.h"
#include "types/builtins.h"
#include "globals/rdata/guard/default.h"

namespace guard {

/* WARNING: This is an inlined function */

void_t __cdecl dispatch_icall(void)

{
  (*::re::unverified_call_target(reinterpret_cast<void (*)(void)>(dispatch_icall_fptr)))();
  return;
}
} // namespace guard
```
