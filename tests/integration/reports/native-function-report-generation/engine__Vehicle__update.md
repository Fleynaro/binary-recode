# Function `engine::Vehicle::update` at `0x1400021E0`

## Function information

- **Entry address:** `0x1400021E0`
- **Name:** `engine::Vehicle::update`
- **Namespace:** `engine::Vehicle`
- **Signature:** `int4 __thiscall update(::engine::Vehicle_* this, int4 param_1)`
- **Body ranges:** `0x1400021E0-0x140002210`
- **Body address count:** `49`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [engine__Entity__update.md](engine__Entity__update.md) — `engine::Entity::update` at `0x140002160`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `14`
- **P-code instructions (operations):** `92`

<details>
<summary>Expand low p-code</summary>

### `0x1400021E0` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400021E2` `SUB RSP,0x20`

```text
CF = INT_LESS(RSP, 0x20:8)
OF = INT_SBORROW(RSP, 0x20:8)
RSP = INT_SUB(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400021E6` `MOV R8D,EDX`

```text
R8D = COPY(EDX)
R8 = INT_ZEXT(R8D)
```

### `0x1400021E9` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x1400021EC` `AND R8D,0x3`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8D = INT_AND(R8D, 0x3:4)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400021F0` `SUB dword ptr [RCX + 0x18],R8D`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
CF = INT_LESS(unique_D400:4, R8D)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SBORROW(unique_D400:4, R8D)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_SUB(unique_D400:4, R8D)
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

### `0x1400021F4` `MOV EAX,dword ptr [0x140019ac4]`

```text
EAX = COPY(ram[0x140019AC4]:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400021FA` `ADD EAX,dword ptr [RCX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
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

### `0x1400021FD` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x140002203` `CALL 0x140002160`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002208:8)
CALL(ram[0x140002160]:8)
```

### `0x140002208` `ADD EAX,dword ptr [RBX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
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

### `0x14000220B` `ADD RSP,0x20`

```text
CF = INT_CARRY(RSP, 0x20:8)
OF = INT_SCARRY(RSP, 0x20:8)
RSP = INT_ADD(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000220F` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140002210` `RET`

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
| Parameter `this` | `PdbSignaturePointer_8` |

## Decompiled C

```c
#include "functions/FUN_1400021E0/FUN_1400021E0.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140002160/FUN_140002160.h"
#include "globals/data/engine/default.h"


int4 __thiscall engine::Vehicle::update(::engine::Vehicle_* this_, int4 param_1)

{
  int4 iVar1;

  this_->fuel = this_->fuel - (param_1 & 3U);
  state = state + this_->fuel;
  iVar1 = engine::Entity::update((engine::Entity_*)this_,param_1);
  return iVar1 + this_->fuel;
}
```
