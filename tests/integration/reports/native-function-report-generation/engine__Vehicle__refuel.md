# Function `engine::Vehicle::refuel` at `0x1400020F0`

## Function information

- **Entry address:** `0x1400020F0`
- **Name:** `engine::Vehicle::refuel`
- **Namespace:** `engine::Vehicle`
- **Signature:** `void_t __thiscall refuel(::engine::Vehicle_* this, int4 param_1)`
- **Body ranges:** `0x1400020F0-0x1400020F3`
- **Body address count:** `4`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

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

- **Original instructions:** `2`
- **P-code instructions (operations):** `20`

<details>
<summary>Expand low p-code</summary>

### `0x1400020F0` `ADD dword ptr [RCX + 0x18],EDX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(unique_D400:4, EDX)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(unique_D400:4, EDX)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_ADD(unique_D400:4, EDX)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400020F3` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`int4`](types/int4.md) |
| Parameter `this` | `PdbSignaturePointer_8` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400020F0/FUN_1400020F0.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"


void_t __thiscall engine::Vehicle::refuel(::engine::Vehicle_* this_, int4 param_1)

{
  this_->fuel = this_->fuel + param_1;
  return;
}
```
