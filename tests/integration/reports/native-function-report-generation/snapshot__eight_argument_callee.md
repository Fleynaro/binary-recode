# Function `snapshot::eight_argument_callee` at `0x140001BD0`

## Function information

- **Entry address:** `0x140001BD0`
- **Name:** `snapshot::eight_argument_callee`
- **Namespace:** `snapshot`
- **Signature:** `uint4 __cdecl eight_argument_callee(uint4 param_1, uint4 param_2, uint4 param_3, uint4 param_4, uint4 param_5, uint4 param_6, uint4 param_7, uint4 param_8)`
- **Body ranges:** `0x140001BD0-0x140001BE9`
- **Body address count:** `26`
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

- [snapshot__eight_argument_caller.md](snapshot__eight_argument_caller.md) — `snapshot::eight_argument_caller` at `0x140001BF0`

</details>

## Low p-code

- **Original instructions:** `8`
- **P-code instructions (operations):** `83`

<details>
<summary>Expand low p-code</summary>

### `0x140001BD0` `LEA EAX,[RCX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
EAX = SUBPIECE(unique_9500:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001BD3` `ADD EAX,R8D`

```text
CF = INT_CARRY(EAX, R8D)
OF = INT_SCARRY(EAX, R8D)
EAX = INT_ADD(EAX, R8D)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001BD6` `ADD EAX,R9D`

```text
CF = INT_CARRY(EAX, R9D)
OF = INT_SCARRY(EAX, R9D)
EAX = INT_ADD(EAX, R9D)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001BD9` `ADD EAX,dword ptr [RSP + 0x28]`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
CF = INT_CARRY(EAX, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
OF = INT_SCARRY(EAX, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
EAX = INT_ADD(EAX, unique_23D00:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001BDD` `ADD EAX,dword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
CF = INT_CARRY(EAX, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
OF = INT_SCARRY(EAX, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
EAX = INT_ADD(EAX, unique_23D00:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001BE1` `ADD EAX,dword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
CF = INT_CARRY(EAX, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
OF = INT_SCARRY(EAX, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
EAX = INT_ADD(EAX, unique_23D00:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001BE5` `ADD EAX,dword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
CF = INT_CARRY(EAX, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
OF = INT_SCARRY(EAX, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
EAX = INT_ADD(EAX, unique_23D00:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001BE9` `RET`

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
#include "functions/FUN_140001BD0/FUN_140001BD0.h"
#include "types/builtins.h"

namespace snapshot {

uint4 __cdecl eight_argument_callee(uint4 param_1, uint4 param_2, uint4 param_3, uint4 param_4, uint4 param_5, uint4 param_6, uint4 param_7, uint4 param_8)

{
  return param_1 + param_2 + param_3 + param_4 + param_5 + param_6 + param_7 + param_8;
}
} // namespace snapshot
```
