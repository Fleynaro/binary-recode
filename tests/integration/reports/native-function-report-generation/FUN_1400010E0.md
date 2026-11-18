# Function `callback_add` at `0x1400010E0`

## Function information

- **Entry address:** `0x1400010E0`
- **Name:** `callback_add`
- **Namespace:** `Global`
- **Signature:** `uint4 __cdecl callback_add(uint4 param_1)`
- **Body ranges:** `0x1400010E0-0x1400010E3`
- **Body address count:** `4`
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

- **Original instructions:** `2`
- **P-code instructions (operations):** `6`

<details>
<summary>Expand low p-code</summary>

### `0x1400010E0` `LEA EAX,[RCX + 0x11]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x11:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400010E3` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_1400010E0/FUN_1400010E0.h"
#include "types/builtins.h"


uint4 __cdecl callback_add(uint4 param_1)

{
  return param_1 + 0x11;
}
```
