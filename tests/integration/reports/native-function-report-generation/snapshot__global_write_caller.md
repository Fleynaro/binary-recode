# Function `snapshot::global_write_caller` at `0x1400015F0`

## Function information

- **Entry address:** `0x1400015F0`
- **Name:** `snapshot::global_write_caller`
- **Namespace:** `snapshot`
- **Signature:** `uint4 __cdecl global_write_caller(uint4 param_1)`
- **Body ranges:** `0x1400015F0-0x140001600`
- **Body address count:** `17`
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

- [snapshot__global_write_helper.md](snapshot__global_write_helper.md) — `snapshot::global_write_helper` at `0x1400015D0`

### Calling functions

- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `5`
- **P-code instructions (operations):** `34`

<details>
<summary>Expand low p-code</summary>

### `0x1400015F0` `SUB RSP,0x28`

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

### `0x1400015F4` `CALL 0x1400015d0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400015F9:8)
CALL(ram[0x1400015D0]:8)
```

### `0x1400015F9` `ADD EAX,0x3`

```text
CF = INT_CARRY(EAX, 0x3:4)
OF = INT_SCARRY(EAX, 0x3:4)
EAX = INT_ADD(EAX, 0x3:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400015FC` `ADD RSP,0x28`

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

### `0x140001600` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_1400015F0/FUN_1400015F0.h"
#include "types/builtins.h"
#include "functions/FUN_1400015D0/FUN_1400015D0.h"

namespace snapshot {

uint4 __cdecl global_write_caller(uint4 param_1)

{
  uint4 uVar1;

  uVar1 = snapshot::global_write_helper(param_1);
  return uVar1 + 3;
}
} // namespace snapshot
```
