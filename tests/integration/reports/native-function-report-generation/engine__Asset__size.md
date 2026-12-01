# Function `engine::Asset::size` at `0x140002110`

## Function information

- **Entry address:** `0x140002110`
- **Name:** `engine::Asset::size`
- **Namespace:** `engine::Asset`
- **Signature:** `uint4 __thiscall size(::engine::Asset_* this)`
- **Body ranges:** `0x140002110-0x140002114`
- **Body address count:** `5`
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

- [engine__ScriptAsset__size.md](engine__ScriptAsset__size.md) — `engine::ScriptAsset::size` at `0x140002120`
- [engine__TextureAsset__size.md](engine__TextureAsset__size.md) — `engine::TextureAsset::size` at `0x140002140`

</details>

## Low p-code

- **Original instructions:** `2`
- **P-code instructions (operations):** `7`

<details>
<summary>Expand low p-code</summary>

### `0x140002110` `MOVZX EAX,byte ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x140002114` `RET`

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
| Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140002110/FUN_140002110.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"


uint4 __thiscall engine::Asset::size(::engine::Asset_* this_)

{
  return (uint4)(uint1)this_->id;
}
```
