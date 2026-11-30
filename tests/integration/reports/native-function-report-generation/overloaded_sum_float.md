# Function `overloaded_sum_float` at `0x140001130`

## Function information

- **Entry address:** `0x140001130`
- **Name:** `overloaded_sum_float`
- **Namespace:** `Global`
- **Signature:** `float __cdecl overloaded_sum_float(float param_1, float param_2)`
- **Body ranges:** `0x140001130-0x140001144`
- **Body address count:** `21`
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

- **Original instructions:** `4`
- **P-code instructions (operations):** `6`

<details>
<summary>Expand low p-code</summary>

### `0x140001130` `MULSS XMM0, dword ptr [0x14000e398]`

```text
XMM0_Da = FLOAT_MULT(XMM0_Da, ram[0x14000E398]:4)
```

### `0x140001138` `MULSS XMM1, dword ptr [0x14000e394]`

```text
XMM1_Da = FLOAT_MULT(XMM1_Da, ram[0x14000E394]:4)
```

### `0x140001140` `ADDSS XMM0, XMM1`

```text
XMM0_Da = FLOAT_ADD(XMM0_Da, XMM1_Da)
```

### `0x140001144` `RET`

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
#include "functions/FUN_140001130/FUN_140001130.h"
#include "types/builtins.h"


float __cdecl overloaded_sum_float(float param_1, float param_2)

{
  return param_1 * 1.5 + param_2 * 0.5;
}
```
