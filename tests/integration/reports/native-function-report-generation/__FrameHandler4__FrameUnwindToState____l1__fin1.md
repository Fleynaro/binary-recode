# Function `__FrameHandler4::FrameUnwindToState::__l1::fin1` at `0x14000DDAC`

## Function information

- **Entry address:** `0x14000DDAC`
- **Name:** `__FrameHandler4::FrameUnwindToState::__l1::fin1`
- **Namespace:** `__FrameHandler4::FrameUnwindToState::__l1`
- **Signature:** `void_t fin1(void)`
- **Body ranges:** `0x14000DDAC-0x14000DDCD`
- **Body address count:** `34`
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

- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `11`
- **P-code instructions (operations):** `65`

<details>
<summary>Expand low p-code</summary>

### `0x14000DDAC` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DDAE` `SUB RSP,0x30`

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

### `0x14000DDB2` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DDB5` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DDBA:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DDBA` `CMP dword ptr [RAX + 0x30],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x0:4)
OF = INT_SBORROW(unique_78B00:4, 0x0:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x0:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DDBE` `JLE 0x14000ddc8`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000DDC8]:8, unique_25F00:1)
```

### `0x14000DDC0` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DDC5:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DDC5` `DEC dword ptr [RAX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x30:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
OF = INT_SBORROW(unique_D400:4, 0x1:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_SUB(unique_D400:4, 0x1:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DDC8` `ADD RSP,0x30`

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

### `0x14000DDCC` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DDCD` `RET`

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
#include "functions/FUN_14000DDAC/FUN_14000DDAC.h"
#include "types/builtins.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140007938/FUN_140007938.h"

namespace __FrameHandler4 {
namespace FrameUnwindToState {
namespace __l1 {

void_t fin1(void)

{
  vcrt::ptd* pvVar1;

  pvVar1 = vcrt::getptd();
  if (0 < pvVar1->_ProcessingThrow) {
    pvVar1 = vcrt::getptd();
    pvVar1->_ProcessingThrow = pvVar1->_ProcessingThrow + -1;
  }
  return;
}
} // namespace __l1
} // namespace FrameUnwindToState
} // namespace __FrameHandler4
```
