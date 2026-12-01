# Function `__FrameHandler4::CxxCallCatchBlock::__l1::filt0` at `0x14000DC9D`

## Function information

- **Entry address:** `0x14000DC9D`
- **Name:** `__FrameHandler4::CxxCallCatchBlock::__l1::filt0`
- **Namespace:** `__FrameHandler4::CxxCallCatchBlock::__l1`
- **Signature:** `void_t filt0(_EXCEPTION_POINTERS* param_1, int8 param_2)`
- **Body ranges:** `0x14000DC9D-0x14000DCCA`
- **Body address count:** `46`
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

- [ExFilterRethrowFH4.md](ExFilterRethrowFH4.md) — `ExFilterRethrowFH4` at `0x14000A2B4`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `12`
- **P-code instructions (operations):** `44`

<details>
<summary>Expand low p-code</summary>

### `0x14000DC9D` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DC9F` `SUB RSP,0x20`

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

### `0x14000DCA3` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DCA6` `MOV qword ptr [RBP + 0x80],RCX`

```text
unique_9100:8 = INT_ADD(RBP, 0x80:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x14000DCAD` `LEA R9,[RBP + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000DCB1` `MOV R8D,dword ptr [RBP + 0xe8]`

```text
unique_9100:8 = INT_ADD(RBP, 0xE8:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
R8D = COPY(unique_23D00:4)
R8 = INT_ZEXT(R8D)
```

### `0x14000DCB8` `MOV RDX,qword ptr [RBP + 0xf8]`

```text
unique_9100:8 = INT_ADD(RBP, 0xF8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000DCBF` `CALL 0x14000a2b4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DCC4:8)
CALL(ram[0x14000A2B4]:8)
```

### `0x14000DCC4` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000DCC5` `ADD RSP,0x20`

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

### `0x14000DCC9` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DCCA` `RET`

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
#include "functions/FUN_14000DC9D/FUN_14000DC9D.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_14000A2B4/FUN_14000A2B4.h"

namespace __FrameHandler4 {
namespace CxxCallCatchBlock {
namespace __l1 {

void_t filt0(_EXCEPTION_POINTERS *param_1, int8 param_2)

{
  *(_EXCEPTION_POINTERS* *)(param_2 + 0x80) = param_1;
  ExFilterRethrowFH4(param_1,*(EHExceptionRecord_* *)(param_2 + 0xf8),*(int4 *)(param_2 + 0xe8),
                     (int4*)(param_2 + 0x20));
  return;
}
} // namespace __l1
} // namespace CxxCallCatchBlock
} // namespace __FrameHandler4
```
