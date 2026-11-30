# Function `snapshot::damage` at `0x140001320`

## Function information

- **Entry address:** `0x140001320`
- **Name:** `snapshot::damage`
- **Namespace:** `snapshot`
- **Signature:** `int4 __cdecl damage(::engine::Ped_* param_1, int4 param_2)`
- **Body ranges:** `0x140001320-0x140001333`
- **Body address count:** `20`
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

- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `8`
- **P-code instructions (operations):** `35`

<details>
<summary>Expand low p-code</summary>

### `0x140001320` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001323` `JNZ 0x14000132b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000132B]:8, unique_24F00:1)
```

### `0x140001325` `MOV EAX,0xffffffff`

```text
RAX = COPY(0xFFFFFFFF:8)
```

### `0x14000132A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000132B` `MOV EAX,dword ptr [RCX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000132E` `SUB EAX,EDX`

```text
CF = INT_LESS(EAX, EDX)
OF = INT_SBORROW(EAX, EDX)
EAX = INT_SUB(EAX, EDX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001330` `MOV dword ptr [RCX + 0x18],EAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140001333` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbFunctionType_4191` |

## Decompiled C

```c
#include "functions/FUN_140001320/FUN_140001320.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"

namespace snapshot {

int4 __cdecl damage(::engine::Ped_* param_1, int4 param_2)

{
  if (param_1 == 0) {
    return -1;
  }
  param_2 = param_1->health - param_2;
  param_1->health = param_2;
  return param_2;
}
} // namespace snapshot
```
