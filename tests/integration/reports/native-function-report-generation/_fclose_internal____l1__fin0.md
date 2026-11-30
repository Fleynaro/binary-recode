# Function `_fclose_internal::__l1::fin0` at `0x14000DE41`

## Function information

- **Entry address:** `0x14000DE41`
- **Name:** `_fclose_internal::__l1::fin0`
- **Namespace:** `_fclose_internal::__l1`
- **Signature:** `void_t fin0(::undefined8 param_1, int8 param_2)`
- **Body ranges:** `0x14000DE41-0x14000DE57`
- **Body address count:** `23`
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

- [_unlock_file.md](_unlock_file.md) — `_unlock_file` at `0x14000BBE0`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `7`
- **P-code instructions (operations):** `30`

<details>
<summary>Expand low p-code</summary>

### `0x14000DE41` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DE43` `SUB RSP,0x30`

```text
CF = INT_LESS(RSP, 0x30:8)
OF = INT_SBORROW(RSP, 0x30:8)
RSP = INT_SUB(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DE47` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DE4A` `MOV RCX,qword ptr [RBP + 0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DE4E` `ADD RSP,0x30`

```text
CF = INT_CARRY(RSP, 0x30:8)
OF = INT_SCARRY(RSP, 0x30:8)
RSP = INT_ADD(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DE52` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DE53` `JMP 0x14000bbe0`

```text
BRANCH(ram[0x14000BBE0]:8)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_14000DE41/FUN_14000DE41.h"
#include "types/builtins.h"
#include "functions/FUN_14000BBE0/FUN_14000BBE0.h"

namespace _fclose_internal {
namespace __l1 {

void_t fin0(::undefined8 param_1, int8 param_2)

{
  _unlock_file(*(_iobuf* *)(param_2 + 0x40));
  return;
}
} // namespace __l1
} // namespace _fclose_internal
```
