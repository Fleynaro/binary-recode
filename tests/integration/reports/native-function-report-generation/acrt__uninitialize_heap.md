# Function `acrt::uninitialize_heap` at `0x140003170`

## Function information

- **Entry address:** `0x140003170`
- **Name:** `acrt::uninitialize_heap`
- **Namespace:** `acrt`
- **Signature:** `bool __cdecl uninitialize_heap(bool param_1)`
- **Body ranges:** `0x140003170-0x14000317A`
- **Body address count:** `11`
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

- **Original instructions:** `3`
- **P-code instructions (operations):** `13`

<details>
<summary>Expand low p-code</summary>

### `0x140003170` `AND qword ptr [0x140019af8],0x0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ram[0x140019AF8]:8 = INT_AND(ram[0x140019AF8]:8, 0x0:8)
SF = INT_SLESS(ram[0x140019AF8]:8, 0x0:8)
ZF = INT_EQUAL(ram[0x140019AF8]:8, 0x0:8)
unique_58300:8 = INT_AND(ram[0x140019AF8]:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003178` `MOV AL,0x1`

```text
AL = COPY(0x1:1)
```

### `0x14000317A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`bool`](types/bool.md) |

## Decompiled C

```c
#include "functions/FUN_140003170/FUN_140003170.h"
#include "types/builtins.h"
#include "globals/data/acrt/default.h"

namespace acrt {

bool __cdecl uninitialize_heap(bool param_1)

{
  heap = 0;
  return true;
}
} // namespace acrt
```
