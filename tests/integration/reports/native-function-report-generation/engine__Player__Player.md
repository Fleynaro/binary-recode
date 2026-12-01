# Function `engine::Player::Player` at `0x140001F20`

## Function information

- **Entry address:** `0x140001F20`
- **Name:** `engine::Player::Player`
- **Namespace:** `engine::Player`
- **Signature:** `::engine::Player_* __thiscall Player(::engine::Player_* this, int4 param_1, int1* param_2, int4 param_3, uint4 param_4)`
- **Body ranges:** `0x140001F20-0x140001F47`
- **Body address count:** `40`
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

- [engine__Ped__Ped.md](engine__Ped__Ped.md) — `engine::Ped::Ped` at `0x140001EF0`

### Calling functions

- [engine__tick.md](engine__tick.md) — `tick` at `0x1400018B0`

</details>

## Low p-code

- **Original instructions:** `12`
- **P-code instructions (operations):** `43`

<details>
<summary>Expand low p-code</summary>

### `0x140001F20` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140001F22` `SUB RSP,0x20`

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

### `0x140001F26` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140001F29` `CALL 0x140001ef0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001F2E:8)
CALL(ram[0x140001EF0]:8)
```

### `0x140001F2E` `LEA RAX,[0x14000e360]`

```text
RAX = COPY(0x14000E360:8)
```

### `0x140001F35` `MOV qword ptr [RBX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RBX, unique_D500:8)
```

### `0x140001F38` `MOV EAX,dword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001F3C` `MOV dword ptr [RBX + 0x20],EAX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140001F3F` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140001F42` `ADD RSP,0x20`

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

### `0x140001F46` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140001F47` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_3` | [`int4`](types/int4.md) |
| Parameter `param_2` | `PdbSignaturePointer_2` |
| Parameter `this`<br>Return type | `PdbSignaturePointer_5` |
| Parameter `param_4` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140001F20/FUN_140001F20.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140001EF0/FUN_140001EF0.h"
#include "globals/rdata/engine/Player/default.h"


::engine::Player_* __thiscall engine::Player::Player(::engine::Player_* this_, int4 param_1, int1* param_2, int4 param_3, uint4 param_4)

{
  engine::Ped::Ped((engine::Ped_*)this_,param_1,param_2,param_3);
  *(PdbFunctionType_4196* **)this_ = engine::Player::vftable;
  this_->selected_weapon = param_4;
  return this_;
}
```
