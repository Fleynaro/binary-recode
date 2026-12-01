# Function `engine::Entity::Entity` at `0x140001ED0`

## Function information

- **Entry address:** `0x140001ED0`
- **Name:** `engine::Entity::Entity`
- **Namespace:** `engine::Entity`
- **Signature:** `::engine::Entity_* __thiscall Entity(::engine::Entity_* this, int4 param_1, int1* param_2)`
- **Body ranges:** `0x140001ED0-0x140001EE4`
- **Body address count:** `21`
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

- [engine__Ped__Ped.md](engine__Ped__Ped.md) — `Ped` at `0x140001EF0`
- [engine__Vehicle__Vehicle.md](engine__Vehicle__Vehicle.md) — `Vehicle` at `0x140001FC0`

</details>

## Low p-code

- **Original instructions:** `6`
- **P-code instructions (operations):** `13`

<details>
<summary>Expand low p-code</summary>

### `0x140001ED0` `LEA RAX,[0x14000e318]`

```text
RAX = COPY(0x14000E318:8)
```

### `0x140001ED7` `MOV dword ptr [RCX + 0x8],EDX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140001EDA` `MOV qword ptr [RCX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RCX, unique_D500:8)
```

### `0x140001EDD` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x140001EE0` `MOV qword ptr [RCX + 0x10],R8`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140001EE4` `RET`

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
| Parameter `param_2` | `PdbSignaturePointer_2` |
| Parameter `this`<br>Return type | `PdbSignaturePointer_3` |

## Decompiled C

```c
#include "functions/FUN_140001ED0/FUN_140001ED0.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "globals/rdata/engine/Entity/default.h"


::engine::Entity_* __thiscall engine::Entity::Entity(::engine::Entity_* this_, int4 param_1, int1* param_2)

{
  this_->id = param_1;
  *(PdbFunctionType_4196* **)this_ = engine::Entity::vftable;
  this_->name = param_2;
  return this_;
}
```
