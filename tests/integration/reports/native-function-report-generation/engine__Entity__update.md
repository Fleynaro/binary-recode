# Function `engine::Entity::update` at `0x140002160`

## Function information

- **Entry address:** `0x140002160`
- **Name:** `engine::Entity::update`
- **Namespace:** `engine::Entity`
- **Signature:** `int4 __thiscall update(::engine::Entity_* this, int4 param_1)`
- **Body ranges:** `0x140002160-0x140002176`
- **Body address count:** `23`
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

- [engine__Ped__update.md](engine__Ped__update.md) — `engine::Ped::update` at `0x140002180`
- [engine__Vehicle__update.md](engine__Vehicle__update.md) — `engine::Vehicle::update` at `0x1400021E0`

</details>

## Low p-code

- **Original instructions:** `7`
- **P-code instructions (operations):** `44`

<details>
<summary>Expand low p-code</summary>

### `0x140002160` `MOV EAX,dword ptr [0x140019ac4]`

```text
EAX = COPY(ram[0x140019AC4]:4)
RAX = INT_ZEXT(EAX)
```

### `0x140002166` `ADD EAX,EDX`

```text
CF = INT_CARRY(EAX, EDX)
OF = INT_SCARRY(EAX, EDX)
EAX = INT_ADD(EAX, EDX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002168` `ADD EAX,dword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(EAX, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(EAX, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = INT_ADD(EAX, unique_23D00:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000216B` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140002171` `MOV EAX,dword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140002174` `ADD EAX,EDX`

```text
CF = INT_CARRY(EAX, EDX)
OF = INT_SCARRY(EAX, EDX)
EAX = INT_ADD(EAX, EDX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002176` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`int4`](types/int4.md) |
| Parameter `this` | `PdbSignaturePointer_3` |

## Decompiled C

```c
#include "functions/FUN_140002160/FUN_140002160.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "globals/data/engine/default.h"


int4 __thiscall engine::Entity::update(::engine::Entity_* this_, int4 param_1)

{
  state = state + param_1 + this_->id;
  return this_->id + param_1;
}
```
