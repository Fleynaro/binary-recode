# Function `_query_app_type` at `0x14000D240`

## Function information

- **Entry address:** `0x14000D240`
- **Name:** `_query_app_type`
- **Namespace:** `Global`
- **Signature:** `::crt::app_type __cdecl _query_app_type(void)`
- **Body ranges:** `0x14000D240-0x14000D246`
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

- [_free_osfhnd.md](_free_osfhnd.md) — `_free_osfhnd` at `0x14000C0F8`

</details>

## Low p-code

- **Original instructions:** `2`
- **P-code instructions (operations):** `5`

<details>
<summary>Expand low p-code</summary>

### `0x14000D240` `MOV EAX,dword ptr [0x14001a9d4]`

```text
EAX = COPY(ram[0x14001A9D4]:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000D246` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`crt::app_type`](types/app_type.md) |

## Decompiled C

```c
#include "functions/FUN_14000D240/FUN_14000D240.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "globals/data/acrt/default.h"


::crt::app_type __cdecl _query_app_type(void)

{
  return acrt::app_type;
}
```
