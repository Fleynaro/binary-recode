# Function `engine::ScriptAsset::size` at `0x140002120`

## Function information

- **Entry address:** `0x140002120`
- **Name:** `engine::ScriptAsset::size`
- **Namespace:** `engine::ScriptAsset`
- **Signature:** `uint4 __thiscall size(::engine::ScriptAsset_* this)`
- **Body ranges:** `0x140002120-0x140002136`
- **Body address count:** `23`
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

- [engine__Asset__size.md](engine__Asset__size.md) — `engine::Asset::size` at `0x140002110`

### Calling functions

- [engine__tick.md](engine__tick.md) — `tick` at `0x1400018B0`

</details>

## Low p-code

- **Original instructions:** `8`
- **P-code instructions (operations):** `46`

<details>
<summary>Expand low p-code</summary>

### `0x140002120` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002122` `SUB RSP,0x20`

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

### `0x140002126` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140002129` `CALL 0x140002110`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000212E:8)
CALL(ram[0x140002110]:8)
```

### `0x14000212E` `ADD EAX,dword ptr [RBX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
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

### `0x140002131` `ADD RSP,0x20`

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

### `0x140002135` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140002136` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_6` |
| Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140002120/FUN_140002120.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140002110/FUN_140002110.h"


uint4 __thiscall engine::ScriptAsset::size(::engine::ScriptAsset_* this_)

{
  uint4 uVar1;

  uVar1 = engine::Asset::size((engine::Asset_*)this_);
  return uVar1 + this_->bytes;
}
```
