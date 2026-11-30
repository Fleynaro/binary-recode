# Function `overload_fixture::combine_` at `0x1400010C0`

## Function information

- **Entry address:** `0x1400010C0`
- **Name:** `overload_fixture::combine_`
- **Namespace:** `overload_fixture`
- **Signature:** `float __cdecl combine_(float param_1, float param_2)`
- **Body ranges:** `0x1400010C0-0x1400010D0`
- **Body address count:** `17`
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

- **Original instructions:** `4`
- **P-code instructions (operations):** `6`

<details>
<summary>Expand low p-code</summary>

### `0x1400010C0` `MULSS XMM1, dword ptr [0x14000e390]`

```text
XMM1_Da = FLOAT_MULT(XMM1_Da, ram[0x14000E390]:4)
```

### `0x1400010C8` `ADDSS XMM0, XMM0`

```text
XMM0_Da = FLOAT_ADD(XMM0_Da, XMM0_Da)
```

### `0x1400010CC` `ADDSS XMM0, XMM1`

```text
XMM0_Da = FLOAT_ADD(XMM0_Da, XMM1_Da)
```

### `0x1400010D0` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2`<br>Return type | [`float`](types/float.md) |

## Decompiled C

```c
#include "functions/FUN_1400010C0/FUN_1400010C0.h"
#include "types/builtins.h"

namespace overload_fixture {

float __cdecl combine_(float param_1, float param_2)

{
  return param_1 + param_1 + param_2 * 0.25;
}
} // namespace overload_fixture
```
