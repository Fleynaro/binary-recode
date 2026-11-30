# Function `__FrameHandler3::FrameUnwindToState::__l1::filt0` at `0x14000DD5D`

## Function information

- **Entry address:** `0x14000DD5D`
- **Name:** `__FrameHandler3::FrameUnwindToState::__l1::filt0`
- **Namespace:** `__FrameHandler3::FrameUnwindToState::__l1`
- **Signature:** `void_t filt0(_EXCEPTION_POINTERS* param_1)`
- **Body ranges:** `0x14000DD5D-0x14000DD71`
- **Body address count:** `21`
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

- [__FrameUnwindFilter.md](__FrameUnwindFilter.md) — `__FrameUnwindFilter` at `0x140006EF0`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `8`
- **P-code instructions (operations):** `32`

<details>
<summary>Expand low p-code</summary>

### `0x14000DD5D` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DD5F` `SUB RSP,0x20`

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

### `0x14000DD63` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DD66` `CALL 0x140006ef0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DD6B:8)
CALL(ram[0x140006EF0]:8)
```

### `0x14000DD6B` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000DD6C` `ADD RSP,0x20`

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

### `0x14000DD70` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DD71` `RET`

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
#include "functions/FUN_14000DD5D/FUN_14000DD5D.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140006EF0/FUN_140006EF0.h"

namespace __FrameHandler3 {
namespace FrameUnwindToState {
namespace __l1 {

void_t filt0(_EXCEPTION_POINTERS *param_1)

{
  __FrameUnwindFilter(param_1);
  return;
}
} // namespace __l1
} // namespace FrameUnwindToState
} // namespace __FrameHandler3
```
