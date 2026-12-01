# Function `engine::Player::update` at `0x1400021B0`

## Function information

- **Entry address:** `0x1400021B0`
- **Name:** `engine::Player::update`
- **Namespace:** `engine::Player`
- **Signature:** `int4 __thiscall update(::engine::Player_* this, int4 param_1)`
- **Body ranges:** `0x1400021B0-0x1400021DF`
- **Body address count:** `48`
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

- [engine__Ped__update.md](engine__Ped__update.md) — `engine::Ped::update` at `0x140002180`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `14`
- **P-code instructions (operations):** `71`

<details>
<summary>Expand low p-code</summary>

### `0x1400021B0` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400021B2` `SUB RSP,0x20`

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

### `0x1400021B6` `MOV EAX,dword ptr [RCX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400021B9` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x1400021BC` `MOV R8,qword ptr [0x140019ad0]`

```text
R8 = COPY(ram[0x140019AD0]:8)
```

### `0x1400021C3` `ADD EAX,EDX`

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

### `0x1400021C5` `XOR R8,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8 = INT_XOR(R8, RAX)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400021C8` `MOV qword ptr [0x140019ad0],R8`

```text
ram[0x140019AD0]:8 = COPY(R8)
```

### `0x1400021CF` `CALL 0x140002180`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400021D4:8)
CALL(ram[0x140002180]:8)
```

### `0x1400021D4` `MOVZX ECX,byte ptr [RBX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400021D8` `ADD EAX,ECX`

```text
CF = INT_CARRY(EAX, ECX)
OF = INT_SCARRY(EAX, ECX)
EAX = INT_ADD(EAX, ECX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400021DA` `ADD RSP,0x20`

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

### `0x1400021DE` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x1400021DF` `RET`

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
| Parameter `this` | `PdbSignaturePointer_5` |

## Decompiled C

```c
#include "functions/FUN_1400021B0/FUN_1400021B0.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140002180/FUN_140002180.h"
#include "globals/data/engine/default.h"


int4 __thiscall engine::Player::update(::engine::Player_* this_, int4 param_1)

{
  int4 iVar1;

  global_ticks = global_ticks ^ this_->selected_weapon + param_1;
  iVar1 = engine::Ped::update((engine::Ped_*)this_,param_1);
  return iVar1 + (uint4)(uint1)this_->selected_weapon;
}
```
