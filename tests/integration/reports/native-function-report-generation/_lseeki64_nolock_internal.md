# Function `_lseeki64_nolock_internal` at `0x14000D238`

## Function information

- **Entry address:** `0x14000D238`
- **Name:** `_lseeki64_nolock_internal`
- **Namespace:** `Global`
- **Signature:** `int8 __cdecl _lseeki64_nolock_internal(int4 param_1, int8 param_2, int4 param_3, ::crt::cached_ptd_host_* param_4)`
- **Body ranges:** `0x14000D238-0x14000D23C`
- **Body address count:** `5`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [common__lseek_nolock___int64.md](common__lseek_nolock___int64.md) — `common::lseek_nolock___int64` at `0x14000D188`

### Calling functions

- [_write_nolock.md](_write_nolock.md) — `_write_nolock` at `0x14000CE58`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x14000D238` `JMP 0x14000d188`

```text
BRANCH(ram[0x14000D188]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_3` | [`int4`](types/int4.md) |
| Parameter `param_2`<br>Return type | [`int8`](types/int8.md) |
| Parameter `param_4` | `PdbFunctionType_4266` |

## Decompiled C

```c
#include "functions/FUN_14000D238/FUN_14000D238.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_14000D188/FUN_14000D188.h"


int8 __cdecl _lseeki64_nolock_internal(int4 param_1, int8 param_2, int4 param_3, ::crt::cached_ptd_host_* param_4)

{
  int8 iVar1;

  iVar1 = common::lseek_nolock___int64(param_1,param_2,param_3,param_4);
  return iVar1;
}
```
