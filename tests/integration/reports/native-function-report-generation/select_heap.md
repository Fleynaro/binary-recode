# Function `select_heap` at `0x140002C50`

## Function information

- **Entry address:** `0x140002C50`
- **Name:** `select_heap`
- **Namespace:** `Global`
- **Signature:** `void_t* __cdecl select_heap(void_t* param_1)`
- **Body ranges:** `0x140002C50-0x140002C57`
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

### `0x140002C50` `MOV RAX,qword ptr [0x140019af8]`

```text
RAX = COPY(ram[0x140019AF8]:8)
```

### `0x140002C57` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4314` |
| Return type | `PdbVoidPointer` |

## Decompiled C

```c
#include "functions/FUN_140002C50/FUN_140002C50.h"
#include "types/builtins.h"
#include "globals/data/acrt/default.h"


void_t* __cdecl select_heap(void_t* param_1)

{
  return acrt::heap;
}
```
