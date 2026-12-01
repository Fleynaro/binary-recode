# Function `_get_heap_handle` at `0x140003130`

## Function information

- **Entry address:** `0x140003130`
- **Name:** `_get_heap_handle`
- **Namespace:** `Global`
- **Signature:** `int8 __cdecl _get_heap_handle(void)`
- **Body ranges:** `0x140003130-0x140003137`
- **Body address count:** `8`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `2`
- **P-code instructions (operations):** `4`

<details>
<summary>Expand low p-code</summary>

### `0x140003130` `MOV RAX,qword ptr [0x140019af8]`

```text
RAX = COPY(ram[0x140019AF8]:8)
```

### `0x140003137` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int8`](types/int8.md) |

## Decompiled C

```c
#include "functions/FUN_140003130/FUN_140003130.h"
#include "types/builtins.h"
#include "globals/data/acrt/default.h"


int8 __cdecl _get_heap_handle(void)

{
  return (int8)acrt::heap;
}
```
