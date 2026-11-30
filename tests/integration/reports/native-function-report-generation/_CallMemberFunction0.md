# Function `_CallMemberFunction0` at `0x140006E98`

## Function information

- **Entry address:** `0x140006E98`
- **Name:** `_CallMemberFunction0`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _CallMemberFunction0(void_t* param_1, void_t* param_2)`
- **Body ranges:** `0x140006E98-0x140006E9A`
- **Body address count:** `3`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [__DestructExceptionObject.md](__DestructExceptionObject.md) — `__DestructExceptionObject` at `0x140006E28`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x140006E98` `JMP RDX`

```text
BRANCHIND(RDX)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2` | `PdbFunctionType_4314` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140006E98/FUN_140006E98.h"
#include "types/builtins.h"


void_t __cdecl _CallMemberFunction0(void_t* param_1, void_t* param_2)

{
                    /* WARNING: Could not recover jumptable at 0x000140006e98. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*::re::unverified_call_target(reinterpret_cast<void (*)(void)>(param_2)))();
  return;
}
```
