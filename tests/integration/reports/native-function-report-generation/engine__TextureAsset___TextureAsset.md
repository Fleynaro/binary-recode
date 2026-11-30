# Function `engine::TextureAsset::_TextureAsset` at `0x140002060`

## Function information

- **Entry address:** `0x140002060`
- **Name:** `engine::TextureAsset::_TextureAsset`
- **Namespace:** `engine::TextureAsset`
- **Signature:** `void_t __thiscall _TextureAsset(::engine::TextureAsset_* this)`
- **Body ranges:** `0x140002060-0x140002064`
- **Body address count:** `5`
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

- [engine__Asset___Asset.md](engine__Asset___Asset.md) — `engine::Asset::_Asset` at `0x140001FF0`

### Calling functions

- [engine__tick.md](engine__tick.md) — `tick` at `0x1400018B0`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x140002060` `JMP 0x140001ff0`

```text
BRANCH(ram[0x140001FF0]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_7` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002060/FUN_140002060.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140001FF0/FUN_140001FF0.h"


void_t __thiscall engine::TextureAsset::_TextureAsset(::engine::TextureAsset_* this_)

{
  engine::Asset::_Asset(static_cast<::engine::Asset_*>(static_cast<void*>(this_)));
  return;
}
```
