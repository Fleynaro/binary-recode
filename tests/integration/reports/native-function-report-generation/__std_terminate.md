# Function `__std_terminate` at `0x140006F58`

## Function information

- **Entry address:** `0x140006F58`
- **Name:** `__std_terminate`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl __std_terminate(void)`
- **Body ranges:** `0x140006F58-0x140006F60`
- **Body address count:** `9`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `true`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [terminate.md](terminate.md) — `terminate` at `0x140005350`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `2`
- **P-code instructions (operations):** `12`

<details>
<summary>Expand low p-code</summary>

### `0x140006F58` `SUB RSP,0x28`

```text
CF = INT_LESS(RSP, 0x28:8)
OF = INT_SBORROW(RSP, 0x28:8)
RSP = INT_SUB(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006F5C` `CALL 0x140005350`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006F61:8)
CALL(ram[0x140005350]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140006F58/FUN_140006F58.h"
#include "types/builtins.h"
#include "functions/FUN_140005350/FUN_140005350.h"


[[noreturn]] void_t __cdecl __std_terminate(void)

{
                    /* WARNING: Subroutine does not return */
  terminate();
}
```
