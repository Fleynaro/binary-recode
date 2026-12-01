# Function `engine::Ped::_Ped` at `0x140002010`

## Function information

- **Entry address:** `0x140002010`
- **Name:** `engine::Ped::_Ped`
- **Namespace:** `engine::Ped`
- **Signature:** `void_t __thiscall _Ped(::engine::Ped_* this)`
- **Body ranges:** `0x140002010-0x140002025`
- **Body address count:** `22`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [engine__Entity___Entity.md](engine__Entity___Entity.md) — `engine::Entity::_Entity` at `0x140002000`

### Calling functions

- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`
- [engine__Player___Player.md](engine__Player___Player.md) — `engine::Player::_Player` at `0x140002030`

</details>

## Low p-code

- **Original instructions:** `4`
- **P-code instructions (operations):** `7`

<details>
<summary>Expand low p-code</summary>

### `0x140002010` `LEA RAX,[0x14000e348]`

```text
RAX = COPY(0x14000E348:8)
```

### `0x140002017` `MOV dword ptr [RCX + 0x18],0x0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_D400:4 = COPY(0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000201E` `MOV qword ptr [RCX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RCX, unique_D500:8)
```

### `0x140002021` `JMP 0x140002000`

```text
BRANCH(ram[0x140002000]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_4` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002010/FUN_140002010.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140002000/FUN_140002000.h"
#include "globals/rdata/engine/Ped/default.h"


void_t __thiscall engine::Ped::_Ped(::engine::Ped_* this_)

{
  this_->health = 0;
  *(PdbFunctionType_4196* **)this_ = engine::Ped::vftable;
  engine::Entity::_Entity((engine::Entity_*)this_);
  return;
}
```
