# Function `engine::ScriptAsset::ScriptAsset` at `0x140001F50`

## Function information

- **Entry address:** `0x140001F50`
- **Name:** `engine::ScriptAsset::ScriptAsset`
- **Namespace:** `engine::ScriptAsset`
- **Signature:** `::engine::ScriptAsset_* __thiscall ScriptAsset(::engine::ScriptAsset_* this, uint4 param_1, uint4 param_2)`
- **Body ranges:** `0x140001F50-0x140001F7F`
- **Body address count:** `48`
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

- **Original instructions:** `14`
- **P-code instructions (operations):** `47`

<details>
<summary>Expand low p-code</summary>

### `0x140001F50` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140001F55` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140001F56` `SUB RSP,0x20`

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

### `0x140001F5A` `MOV EDI,R8D`

```text
EDI = COPY(R8D)
RDI = INT_ZEXT(EDI)
```

### `0x140001F5D` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140001F60` `CALL 0x140001eb0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001F65:8)
CALL(ram[0x140001EB0]:8)
```

### `0x140001F65` `LEA RAX,[0x14000e388]`

```text
RAX = COPY(0x14000E388:8)
```

### `0x140001F6C` `MOV dword ptr [RBX + 0x10],EDI`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140001F6F` `MOV qword ptr [RBX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RBX, unique_D500:8)
```

### `0x140001F72` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140001F75` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140001F7A` `ADD RSP,0x20`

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

### `0x140001F7E` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140001F7F` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this`<br>Return type | `PdbSignaturePointer_6` |
| Parameter `param_1`<br>Parameter `param_2` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140001F50/FUN_140001F50.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140001EB0/FUN_140001EB0.h"
#include "globals/rdata/engine/ScriptAsset/default.h"


::engine::ScriptAsset_* __thiscall engine::ScriptAsset::ScriptAsset(::engine::ScriptAsset_* this_, uint4 param_1, uint4 param_2)

{
  engine::Asset::Asset((engine::Asset_*)this_,param_1);
  this_->bytes = param_2;
  *(PdbFunctionType_4196* **)this_ = engine::ScriptAsset::vftable;
  return this_;
}
```
