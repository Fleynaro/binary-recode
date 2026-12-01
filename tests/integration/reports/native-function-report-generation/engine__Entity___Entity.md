# Function `engine::Entity::_Entity` at `0x140002000`

## Function information

- **Entry address:** `0x140002000`
- **Name:** `engine::Entity::_Entity`
- **Namespace:** `engine::Entity`
- **Signature:** `void_t __thiscall _Entity(::engine::Entity_* this)`
- **Body ranges:** `0x140002000-0x14000200A`
- **Body address count:** `11`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [engine__Ped___Ped.md](engine__Ped___Ped.md) — `engine::Ped::_Ped` at `0x140002010`
- [engine__Vehicle___Vehicle.md](engine__Vehicle___Vehicle.md) — `engine::Vehicle::_Vehicle` at `0x140002070`

</details>

## Low p-code

- **Original instructions:** `3`
- **P-code instructions (operations):** `6`

<details>
<summary>Expand low p-code</summary>

### `0x140002000` `LEA RAX,[0x14000e318]`

```text
RAX = COPY(0x14000E318:8)
```

### `0x140002007` `MOV qword ptr [RCX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RCX, unique_D500:8)
```

### `0x14000200A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_3` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002000/FUN_140002000.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "globals/rdata/engine/Entity/default.h"


void_t __thiscall engine::Entity::_Entity(::engine::Entity_* this_)

{
  *(PdbFunctionType_4196* **)this_ = engine::Entity::vftable;
  return;
}
```
