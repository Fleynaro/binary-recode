# Function `snapshot::eight_argument_caller` at `0x140001BF0`

## Function information

- **Entry address:** `0x140001BF0`
- **Name:** `snapshot::eight_argument_caller`
- **Namespace:** `snapshot`
- **Signature:** `uint4 __cdecl eight_argument_caller(uint4 param_1, uint4 param_2, uint4 param_3, uint4 param_4, uint4 param_5, uint4 param_6, uint4 param_7, uint4 param_8)`
- **Body ranges:** `0x140001BF0-0x140001C25`
- **Body address count:** `54`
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

- [snapshot__eight_argument_callee.md](snapshot__eight_argument_callee.md) — `snapshot::eight_argument_callee` at `0x140001BD0`

### Calling functions

- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `13`
- **P-code instructions (operations):** `61`

<details>
<summary>Expand low p-code</summary>

### `0x140001BF0` `SUB RSP,0x48`

```text
CF = INT_LESS(RSP, 0x48:8)
OF = INT_SBORROW(RSP, 0x48:8)
RSP = INT_SUB(RSP, 0x48:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001BF4` `MOV EAX,dword ptr [RSP + 0x88]`

```text
unique_A600:8 = INT_ADD(0x88:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001BFB` `MOV dword ptr [RSP + 0x38],EAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140001BFF` `MOV EAX,dword ptr [RSP + 0x80]`

```text
unique_A600:8 = INT_ADD(0x80:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001C06` `MOV dword ptr [RSP + 0x30],EAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140001C0A` `MOV EAX,dword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001C0E` `MOV dword ptr [RSP + 0x28],EAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140001C12` `MOV EAX,dword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001C16` `MOV dword ptr [RSP + 0x20],EAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140001C1A` `CALL 0x140001bd0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001C1F:8)
CALL(ram[0x140001BD0]:8)
```

### `0x140001C1F` `INC EAX`

```text
OF = INT_SCARRY(EAX, 0x1:4)
EAX = INT_ADD(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001C21` `ADD RSP,0x48`

```text
CF = INT_CARRY(RSP, 0x48:8)
OF = INT_SCARRY(RSP, 0x48:8)
RSP = INT_ADD(RSP, 0x48:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001C25` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2`<br>Parameter `param_3`<br>Parameter `param_4`<br>Parameter `param_5`<br>Parameter `param_6`<br>Parameter `param_7`<br>Parameter `param_8`<br>Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140001BF0/FUN_140001BF0.h"
#include "types/builtins.h"
#include "functions/FUN_140001BD0/FUN_140001BD0.h"

namespace snapshot {

uint4 __cdecl eight_argument_caller(uint4 param_1, uint4 param_2, uint4 param_3, uint4 param_4, uint4 param_5, uint4 param_6, uint4 param_7, uint4 param_8)

{
  uint4 uVar1;

  uVar1 = snapshot::eight_argument_callee(param_1,param_2,param_3,param_4,param_5,param_6,param_7,param_8);
  return uVar1 + 1;
}
} // namespace snapshot
```
