# Function `raisefin0` at `0x14000D92B`

## Function information

- **Entry address:** `0x14000D92B`
- **Name:** `raisefin0`
- **Namespace:** `Global`
- **Signature:** `void_t raisefin0(::undefined8 param_1, int8 param_2)`
- **Body ranges:** `0x14000D92B-0x14000D94A`
- **Body address count:** `32`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `11`
- **P-code instructions (operations):** `46`

<details>
<summary>Expand low p-code</summary>

### `0x14000D92B` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000D92D` `SUB RSP,0x20`

```text
CF = INT_LESS(RSP, 0x20:8)
OF = INT_SBORROW(RSP, 0x20:8)
RSP = INT_SUB(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D931` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000D934` `CMP byte ptr [RBP + 0x70],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0x70:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x0:1)
OF = INT_SBORROW(unique_77C00:1, 0x0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D938` `JZ 0x14000d945`

```text
CBRANCH(ram[0x14000D945]:8, ZF)
```

### `0x14000D93A` `MOV ECX,0x3`

```text
RCX = COPY(0x3:8)
```

### `0x14000D93F` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D944:8)
CALL(ram[0x140003B90]:8)
```

### `0x14000D944` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000D945` `ADD RSP,0x20`

```text
CF = INT_CARRY(RSP, 0x20:8)
OF = INT_SCARRY(RSP, 0x20:8)
RSP = INT_ADD(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D949` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000D94A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_14000D92B/FUN_14000D92B.h"
#include "types/builtins.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"


void_t raisefin0(::undefined8 param_1, int8 param_2)

{
  if (*(char *)(param_2 + 0x70) != '\0') {
    acrt::unlock(::acrt::lock_id::__acrt_signal_lock);
  }
  return;
}
```
