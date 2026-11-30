# Function `engine::TextureAsset::size` at `0x140002140`

## Function information

- **Entry address:** `0x140002140`
- **Name:** `engine::TextureAsset::size`
- **Namespace:** `engine::TextureAsset`
- **Signature:** `uint4 __thiscall size(::engine::TextureAsset_* this)`
- **Body ranges:** `0x140002140-0x14000215D`
- **Body address count:** `30`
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

- **Original instructions:** `10`
- **P-code instructions (operations):** `51`

<details>
<summary>Expand low p-code</summary>

### `0x140002140` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002142` `SUB RSP,0x20`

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

### `0x140002146` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140002149` `CALL 0x140002110`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000214E:8)
CALL(ram[0x140002110]:8)
```

### `0x14000214E` `MOV EDX,dword ptr [RBX + 0x14]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x140002151` `IMUL EDX,dword ptr [RBX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_92500:8 = INT_SEXT(EDX)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_92600:8 = INT_SEXT(unique_23D00:4)
unique_92800:8 = INT_MULT(unique_92500:8, unique_92600:8)
EDX = SUBPIECE(unique_92800:8, 0x0:4)
unique_92B00:4 = SUBPIECE(unique_92800:8, 0x4:4)
unique_5A200:8 = INT_SEXT(EDX)
CF = INT_NOTEQUAL(unique_5A200:8, unique_92800:8)
OF = COPY(CF)
RDX = INT_ZEXT(EDX)
```

### `0x140002155` `LEA EAX,[RAX + RDX*0x4]`

```text
unique_9300:8 = INT_MULT(RDX, 0x4:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
EAX = SUBPIECE(unique_9500:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140002158` `ADD RSP,0x20`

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

### `0x14000215C` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000215D` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_7` |
| Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140002140/FUN_140002140.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140002110/FUN_140002110.h"


uint4 __thiscall engine::TextureAsset::size(::engine::TextureAsset_* this_)

{
  uint4 uVar1;

  uVar1 = engine::Asset::size((engine::Asset_*)this_);
  return uVar1 + this_->height * this_->width * 4;
}
```
