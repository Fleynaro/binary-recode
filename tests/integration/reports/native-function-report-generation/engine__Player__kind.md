# Function `engine::Player::kind` at `0x1400020D0`

## Function information

- **Entry address:** `0x1400020D0`
- **Name:** `engine::Player::kind`
- **Namespace:** `engine::Player`
- **Signature:** `int1* __thiscall kind(::engine::Player_* this)`
- **Body ranges:** `0x1400020D0-0x1400020D7`
- **Body address count:** `8`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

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
- **P-code instructions (operations):** `4`

<details>
<summary>Expand low p-code</summary>

### `0x1400020D0` `LEA RAX,[0x14000e370]`

```text
RAX = COPY(0x14000E370:8)
```

### `0x1400020D7` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbSignaturePointer_2` |
| Parameter `this` | `PdbSignaturePointer_5` |

## Decompiled C

```c
#include "functions/FUN_1400020D0/FUN_1400020D0.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"


int1* __thiscall engine::Player::kind(::engine::Player_* this_)

{
  return "Player";
}
```
