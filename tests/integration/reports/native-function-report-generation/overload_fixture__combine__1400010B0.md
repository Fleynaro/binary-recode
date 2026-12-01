# Function `overload_fixture::combine` at `0x1400010B0`

## Function information

- **Entry address:** `0x1400010B0`
- **Name:** `overload_fixture::combine`
- **Namespace:** `overload_fixture`
- **Signature:** `int4 __cdecl combine(int4 param_1, int4 param_2)`
- **Body ranges:** `0x1400010B0-0x1400010B5`
- **Body address count:** `6`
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

- [engine__tick.md](engine__tick.md) — `tick` at `0x1400018B0`

</details>

## Low p-code

- **Original instructions:** `3`
- **P-code instructions (operations):** `16`

<details>
<summary>Expand low p-code</summary>

### `0x1400010B0` `LEA EAX,[RDX + 0x7]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x7:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400010B3` `ADD EAX,ECX`

```text
CF = INT_CARRY(EAX, ECX)
OF = INT_SCARRY(EAX, ECX)
EAX = INT_ADD(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400010B5` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2`<br>Return type | [`int4`](types/int4.md) |

## Decompiled C

```c
#include "functions/FUN_1400010B0/FUN_1400010B0.h"
#include "types/builtins.h"

namespace overload_fixture {

int4 __cdecl combine(int4 param_1, int4 param_2)

{
  return param_2 + 7 + param_1;
}
} // namespace overload_fixture
```
