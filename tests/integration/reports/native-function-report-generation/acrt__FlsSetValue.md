# Function `acrt::FlsSetValue` at `0x140003DD0`

## Function information

- **Entry address:** `0x140003DD0`
- **Name:** `acrt::FlsSetValue`
- **Namespace:** `acrt`
- **Signature:** `int4 __cdecl FlsSetValue(uint4 param_1, void_t* param_2)`
- **Body ranges:** `0x140003DD0-0x140003DD6`
- **Body address count:** `7`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [internal_get_ptd_head_slow.md](internal_get_ptd_head_slow.md) — `internal_get_ptd_head_slow` at `0x140002E08`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x140003DD0` `JMP qword ptr [0x14000e0e8]`

```text
BRANCHIND(ram[0x14000E0E8]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_2` | `PdbVoidPointer` |
| Parameter `param_1` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140003DD0/FUN_140003DD0.h"
#include "types/builtins.h"

namespace acrt {

int4 __cdecl FlsSetValue(uint4 param_1, void_t* param_2)

{
  int4 iVar1;

  iVar1 = ::FlsSetValue(param_1,param_2);
  return iVar1;
}
} // namespace acrt
```
