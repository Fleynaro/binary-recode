# Function `acrt::InitializeCriticalSectionEx` at `0x140003DD8`

## Function information

- **Entry address:** `0x140003DD8`
- **Name:** `acrt::InitializeCriticalSectionEx`
- **Namespace:** `acrt`
- **Signature:** `int4 __cdecl InitializeCriticalSectionEx(::RTL::CRITICAL_SECTION* param_1, uint4 param_2, uint4 param_3)`
- **Body ranges:** `0x140003DD8-0x140003DDE`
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

- [acrt__initialize_stdio.md](acrt__initialize_stdio.md) — `initialize_stdio` at `0x14000BA58`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x140003DD8` `JMP qword ptr [0x14000e0f0]`

```text
BRANCHIND(ram[0x14000E0F0]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbFunctionType_5889` |
| Parameter `param_2`<br>Parameter `param_3` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140003DD8/FUN_140003DD8.h"
#include "types/builtins.h"
#include "types/pdb/RTL/RTL.h"

namespace acrt {

int4 __cdecl InitializeCriticalSectionEx(::RTL::CRITICAL_SECTION* param_1, uint4 param_2, uint4 param_3)

{
  int4 iVar1;

  iVar1 = ::InitializeCriticalSectionEx(param_1,param_2,param_3);
  return iVar1;
}
} // namespace acrt
```
