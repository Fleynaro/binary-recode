# Function `engine::TextureAsset::TextureAsset` at `0x140001F80`

## Function information

- **Entry address:** `0x140001F80`
- **Name:** `engine::TextureAsset::TextureAsset`
- **Namespace:** `engine::TextureAsset`
- **Signature:** `::engine::TextureAsset_* __thiscall TextureAsset(::engine::TextureAsset_* this, uint4 param_1, uint4 param_2, uint4 param_3)`
- **Body ranges:** `0x140001F80-0x140001FBF`
- **Body address count:** `64`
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

- [engine__Asset__Asset.md](engine__Asset__Asset.md) — `Asset` at `0x140001EB0`

### Calling functions

- [engine__tick.md](engine__tick.md) — `tick` at `0x1400018B0`

</details>

## Low p-code

- **Original instructions:** `18`
- **P-code instructions (operations):** `58`

<details>
<summary>Expand low p-code</summary>

### `0x140001F80` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140001F85` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140001F8A` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140001F8B` `SUB RSP,0x20`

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

### `0x140001F8F` `MOV ESI,R9D`

```text
ESI = COPY(R9D)
RSI = INT_ZEXT(ESI)
```

### `0x140001F92` `MOV EBX,R8D`

```text
EBX = COPY(R8D)
RBX = INT_ZEXT(EBX)
```

### `0x140001F95` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x140001F98` `CALL 0x140001eb0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001F9D:8)
CALL(ram[0x140001EB0]:8)
```

### `0x140001F9D` `LEA RAX,[0x14000e380]`

```text
RAX = COPY(0x14000E380:8)
```

### `0x140001FA4` `MOV dword ptr [RDI + 0x10],EBX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x10:8)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140001FA7` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140001FAC` `MOV qword ptr [RDI],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RDI, unique_D500:8)
```

### `0x140001FAF` `MOV RAX,RDI`

```text
RAX = COPY(RDI)
```

### `0x140001FB2` `MOV dword ptr [RDI + 0x14],ESI`

```text
unique_8F00:8 = INT_ADD(RDI, 0x14:8)
unique_D400:4 = COPY(ESI)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140001FB5` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140001FBA` `ADD RSP,0x20`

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

### `0x140001FBE` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140001FBF` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this`<br>Return type | `PdbSignaturePointer_7` |
| Parameter `param_1`<br>Parameter `param_2`<br>Parameter `param_3` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140001F80/FUN_140001F80.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140001EB0/FUN_140001EB0.h"
#include "globals/rdata/engine/TextureAsset/default.h"


::engine::TextureAsset_* __thiscall engine::TextureAsset::TextureAsset(::engine::TextureAsset_* this_, uint4 param_1, uint4 param_2, uint4 param_3)

{
  engine::Asset::Asset((engine::Asset_*)this_,param_1);
  this_->width = param_2;
  *(PdbFunctionType_4196* **)this_ = engine::TextureAsset::vftable;
  this_->height = param_3;
  return this_;
}
```
