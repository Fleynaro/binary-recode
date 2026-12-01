# Function `acrt::initialize_heap` at `0x140003140`

## Function information

- **Entry address:** `0x140003140`
- **Name:** `acrt::initialize_heap`
- **Namespace:** `acrt`
- **Signature:** `bool __cdecl initialize_heap(void)`
- **Body ranges:** `0x140003140-0x14000315B`
- **Body address count:** `28`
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

- **Original instructions:** `7`
- **P-code instructions (operations):** `37`

<details>
<summary>Expand low p-code</summary>

### `0x140003140` `SUB RSP,0x28`

```text
CF = INT_LESS(RSP, 0x28:8)
OF = INT_SBORROW(RSP, 0x28:8)
RSP = INT_SUB(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003144` `CALL qword ptr [0x14000e098]`

```text
unique_75000:8 = COPY(ram[0x14000E098]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000314A:8)
CALLIND(unique_75000:8)
```

### `0x14000314A` `TEST RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000314D` `MOV qword ptr [0x140019af8],RAX`

```text
ram[0x140019AF8]:8 = COPY(RAX)
```

### `0x140003154` `SETNZ AL`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
AL = COPY(unique_24F00:1)
```

### `0x140003157` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000315B` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`bool`](types/bool.md) |

## Decompiled C

```c
#include "functions/FUN_140003140/FUN_140003140.h"
#include "types/builtins.h"
#include "globals/data/acrt/default.h"

namespace acrt {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

bool __cdecl initialize_heap(void)

{
  acrt::heap = (void_t*)__imp_GetProcessHeap();
  return acrt::heap != 0;
}
} // namespace acrt
```
