# Function `engine::Asset::Asset` at `0x140001EB0`

## Function information

- **Entry address:** `0x140001EB0`
- **Name:** `engine::Asset::Asset`
- **Namespace:** `engine::Asset`
- **Signature:** `::engine::Asset_* __thiscall Asset(::engine::Asset_* this, uint4 param_1)`
- **Body ranges:** `0x140001EB0-0x140001EC0`
- **Body address count:** `17`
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

- [engine__ScriptAsset__ScriptAsset.md](engine__ScriptAsset__ScriptAsset.md) — `ScriptAsset` at `0x140001F50`
- [engine__TextureAsset__TextureAsset.md](engine__TextureAsset__TextureAsset.md) — `TextureAsset` at `0x140001F80`

</details>

## Low p-code

- **Original instructions:** `5`
- **P-code instructions (operations):** `10`

<details>
<summary>Expand low p-code</summary>

### `0x140001EB0` `LEA RAX,[0x14000e378]`

```text
RAX = COPY(0x14000E378:8)
```

### `0x140001EB7` `MOV dword ptr [RCX + 0x8],EDX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140001EBA` `MOV qword ptr [RCX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RCX, unique_D500:8)
```

### `0x140001EBD` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x140001EC0` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this`<br>Return type | `PdbSignaturePointer_` |
| Parameter `param_1` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140001EB0/FUN_140001EB0.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "globals/rdata/engine/Asset/default.h"


::engine::Asset_* __thiscall engine::Asset::Asset(::engine::Asset_* this_, uint4 param_1)

{
  this_->id = param_1;
  *(PdbFunctionType_4196* **)this_ = engine::Asset::vftable;
  return this_;
}
```
