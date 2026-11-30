# Function `engine::Player::select_weapon` at `0x140002100`

## Function information

- **Entry address:** `0x140002100`
- **Name:** `engine::Player::select_weapon`
- **Namespace:** `engine::Player`
- **Signature:** `void_t __thiscall select_weapon(::engine::Player_* this, uint4 param_1)`
- **Body ranges:** `0x140002100-0x140002103`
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
- **P-code instructions (operations):** `6`

<details>
<summary>Expand low p-code</summary>

### `0x140002100` `MOV dword ptr [RCX + 0x20],EDX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140002103` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_5` |
| Parameter `param_1` | [`uint4`](types/uint4.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002100/FUN_140002100.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"


void_t __thiscall engine::Player::select_weapon(::engine::Player_* this_, uint4 param_1)

{
  this_->selected_weapon = param_1;
  return;
}
```
