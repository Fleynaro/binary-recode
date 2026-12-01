# Function `engine::Vehicle::_Vehicle` at `0x140002070`

## Function information

- **Entry address:** `0x140002070`
- **Name:** `engine::Vehicle::_Vehicle`
- **Namespace:** `engine::Vehicle`
- **Signature:** `void_t __thiscall _Vehicle(::engine::Vehicle_* this)`
- **Body ranges:** `0x140002070-0x140002085`
- **Body address count:** `22`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [engine__Entity___Entity.md](engine__Entity___Entity.md) — `engine::Entity::_Entity` at `0x140002000`

### Calling functions

- [engine__tick.md](engine__tick.md) — `tick` at `0x1400018B0`

</details>

## Low p-code

- **Original instructions:** `4`
- **P-code instructions (operations):** `7`

<details>
<summary>Expand low p-code</summary>

### `0x140002070` `LEA RAX,[0x14000e330]`

```text
RAX = COPY(0x14000E330:8)
```

### `0x140002077` `MOV dword ptr [RCX + 0x18],0x0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_D400:4 = COPY(0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000207E` `MOV qword ptr [RCX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RCX, unique_D500:8)
```

### `0x140002081` `JMP 0x140002000`

```text
BRANCH(ram[0x140002000]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_8` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002070/FUN_140002070.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140002000/FUN_140002000.h"
#include "globals/rdata/engine/Vehicle/default.h"


void_t __thiscall engine::Vehicle::_Vehicle(::engine::Vehicle_* this_)

{
  this_->fuel = 0;
  *(PdbFunctionType_4196* **)this_ = engine::Vehicle::vftable;
  engine::Entity::_Entity((engine::Entity_*)this_);
  return;
}
```
