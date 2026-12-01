# Function `_query_new_mode` at `0x1400054E0`

## Function information

- **Entry address:** `0x1400054E0`
- **Name:** `_query_new_mode`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _query_new_mode(void)`
- **Body ranges:** `0x1400054E0-0x1400054E7`
- **Body address count:** `8`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [_calloc_base.md](_calloc_base.md) — `_calloc_base` at `0x1400036F0`
- [_malloc_base.md](_malloc_base.md) — `_malloc_base` at `0x140004DE0`
- [_realloc_base.md](_realloc_base.md) — `_realloc_base` at `0x140005CA0`

</details>

## Low p-code

- **Original instructions:** `3`
- **P-code instructions (operations):** `5`

<details>
<summary>Expand low p-code</summary>

### `0x1400054E0` `MOV EAX,dword ptr [0x140019eb8]`

```text
EAX = COPY(ram[0x140019EB8]:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400054E6` `NOP`

```text
<instruction has no p-code operations>
```

### `0x1400054E7` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |

## Decompiled C

```c
#include "functions/FUN_1400054E0/FUN_1400054E0.h"
#include "types/builtins.h"
#include "globals/data/acrt/default.h"


int4 __cdecl _query_new_mode(void)

{
  return acrt::global_new_mode;
}
```
