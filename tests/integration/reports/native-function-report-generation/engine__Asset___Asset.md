# Function `engine::Asset::_Asset` at `0x140001FF0`

## Function information

- **Entry address:** `0x140001FF0`
- **Name:** `engine::Asset::_Asset`
- **Namespace:** `engine::Asset`
- **Signature:** `void_t __thiscall _Asset(::engine::Asset_* this)`
- **Body ranges:** `0x140001FF0-0x140001FFA`
- **Body address count:** `11`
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

- [engine__ScriptAsset___ScriptAsset.md](engine__ScriptAsset___ScriptAsset.md) — `engine::ScriptAsset::_ScriptAsset` at `0x140002050`
- [engine__TextureAsset___TextureAsset.md](engine__TextureAsset___TextureAsset.md) — `engine::TextureAsset::_TextureAsset` at `0x140002060`

</details>

## Low p-code

- **Original instructions:** `3`
- **P-code instructions (operations):** `6`

<details>
<summary>Expand low p-code</summary>

### `0x140001FF0` `LEA RAX,[0x14000e378]`

```text
RAX = COPY(0x14000E378:8)
```

### `0x140001FF7` `MOV qword ptr [RCX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RCX, unique_D500:8)
```

### `0x140001FFA` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140001FF0/FUN_140001FF0.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "globals/rdata/engine/Asset/default.h"


void_t __thiscall engine::Asset::_Asset(::engine::Asset_* this_)

{
  *(PdbFunctionType_4196* **)this_ = engine::Asset::vftable;
  return;
}
```
