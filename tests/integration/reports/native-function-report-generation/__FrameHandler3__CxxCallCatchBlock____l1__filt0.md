# Function `__FrameHandler3::CxxCallCatchBlock::__l1::filt0` at `0x14000DBF2`

## Function information

- **Entry address:** `0x14000DBF2`
- **Name:** `__FrameHandler3::CxxCallCatchBlock::__l1::filt0`
- **Namespace:** `__FrameHandler3::CxxCallCatchBlock::__l1`
- **Signature:** `void_t filt0(_EXCEPTION_POINTERS* param_1, int8 param_2)`
- **Body ranges:** `0x14000DBF2-0x14000DC15`
- **Body address count:** `36`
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

- [ExFilterRethrow.md](ExFilterRethrow.md) — `ExFilterRethrow` at `0x14000A22C`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `11`
- **P-code instructions (operations):** `40`

<details>
<summary>Expand low p-code</summary>

### `0x14000DBF2` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DBF4` `SUB RSP,0x20`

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

### `0x14000DBF8` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DBFB` `MOV qword ptr [RBP + 0x58],RCX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x58:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DBFF` `LEA R8,[RBP + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
R8 = COPY(unique_8F00:8)
```

### `0x14000DC03` `MOV RDX,qword ptr [RBP + 0xb8]`

```text
unique_9100:8 = INT_ADD(RBP, 0xB8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000DC0A` `CALL 0x14000a22c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DC0F:8)
CALL(ram[0x14000A22C]:8)
```

### `0x14000DC0F` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000DC10` `ADD RSP,0x20`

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

### `0x14000DC14` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DC15` `RET`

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
#include "functions/FUN_14000DBF2/FUN_14000DBF2.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_14000A22C/FUN_14000A22C.h"

namespace __FrameHandler3 {
namespace CxxCallCatchBlock {
namespace __l1 {

void_t filt0(_EXCEPTION_POINTERS *param_1, int8 param_2)

{
  *(_EXCEPTION_POINTERS* *)(param_2 + 0x58) = param_1;
  ExFilterRethrow(param_1,*(EHExceptionRecord_* *)(param_2 + 0xb8),(int4*)(param_2 + 0x20));
  return;
}
} // namespace __l1
} // namespace CxxCallCatchBlock
} // namespace __FrameHandler3
```
