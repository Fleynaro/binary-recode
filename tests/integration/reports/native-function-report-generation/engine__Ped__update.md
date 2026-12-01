# Function `engine::Ped::update` at `0x140002180`

## Function information

- **Entry address:** `0x140002180`
- **Name:** `engine::Ped::update`
- **Namespace:** `engine::Ped`
- **Signature:** `int4 __thiscall update(::engine::Ped_* this, int4 param_1)`
- **Body ranges:** `0x140002180-0x1400021A1`
- **Body address count:** `34`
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

- [engine__Entity__update.md](engine__Entity__update.md) — `engine::Entity::update` at `0x140002160`

### Calling functions

- [engine__Player__update.md](engine__Player__update.md) — `engine::Player::update` at `0x1400021B0`

</details>

## Low p-code

- **Original instructions:** `12`
- **P-code instructions (operations):** `87`

<details>
<summary>Expand low p-code</summary>

### `0x140002180` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002182` `SUB RSP,0x20`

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

### `0x140002186` `MOV EAX,EDX`

```text
EAX = COPY(EDX)
RAX = INT_ZEXT(EAX)
```

### `0x140002188` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000218B` `XOR EAX,dword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = INT_XOR(EAX, unique_23D00:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000218E` `AND EAX,0x7`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_AND(EAX, 0x7:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002191` `ADD dword ptr [RCX + 0x18],EAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(unique_D400:4, EAX)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_ADD(unique_D400:4, EAX)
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

### `0x140002194` `CALL 0x140002160`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002199:8)
CALL(ram[0x140002160]:8)
```

### `0x140002199` `ADD EAX,dword ptr [RBX + 0x18]`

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

### `0x14000219C` `ADD RSP,0x20`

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

### `0x1400021A0` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x1400021A1` `RET`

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
| Parameter `this` | `PdbSignaturePointer_4` |

## Decompiled C

```c
#include "functions/FUN_140002180/FUN_140002180.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140002160/FUN_140002160.h"


int4 __thiscall engine::Ped::update(::engine::Ped_* this_, int4 param_1)

{
  int4 iVar1;

  this_->health = this_->health + ((param_1 ^ this_->id) & 7U);
  iVar1 = engine::Entity::update((engine::Entity_*)this_,param_1);
  return iVar1 + this_->health;
}
```
