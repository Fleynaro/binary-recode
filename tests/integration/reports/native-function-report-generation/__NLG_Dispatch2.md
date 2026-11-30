# Function `__NLG_Dispatch2` at `0x14000AC00`

## Function information

- **Entry address:** `0x14000AC00`
- **Name:** `__NLG_Dispatch2`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl __NLG_Dispatch2(void)`
- **Body ranges:** `0x14000AC00-0x14000AC00`
- **Body address count:** `1`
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

- [_NLG_Notify.md](_NLG_Notify.md) — `_NLG_Notify` at `0x14000ABE0`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `3`

<details>
<summary>Expand low p-code</summary>

### `0x14000AC00` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000AC00/FUN_14000AC00.h"
#include "types/builtins.h"


void_t __cdecl __NLG_Dispatch2(void)

{
  return;
}
```
