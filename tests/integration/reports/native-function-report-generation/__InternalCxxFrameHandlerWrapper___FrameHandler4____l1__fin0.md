# Function `__InternalCxxFrameHandlerWrapper___FrameHandler4::__l1::fin0` at `0x14000DBD6`

## Function information

- **Entry address:** `0x14000DBD6`
- **Name:** `__InternalCxxFrameHandlerWrapper___FrameHandler4::__l1::fin0`
- **Namespace:** `__InternalCxxFrameHandlerWrapper___FrameHandler4::__l1`
- **Signature:** `void_t fin0(void)`
- **Body ranges:** `0x14000DBD6-0x14000DBF0`
- **Body address count:** `27`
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

- **Original instructions:** `8`
- **P-code instructions (operations):** `35`

<details>
<summary>Expand low p-code</summary>

### `0x14000DBD6` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DBD8` `SUB RSP,0x40`

```text
CF = INT_LESS(RSP, 0x40:8)
OF = INT_SBORROW(RSP, 0x40:8)
RSP = INT_SUB(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DBDC` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DBDF` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DBE4:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DBE4` `MOV dword ptr [RAX + 0x78],0xfffffffe`

```text
unique_8F00:8 = INT_ADD(RAX, 0x78:8)
unique_D400:4 = COPY(0xFFFFFFFE:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000DBEB` `ADD RSP,0x40`

```text
CF = INT_CARRY(RSP, 0x40:8)
OF = INT_SCARRY(RSP, 0x40:8)
RSP = INT_ADD(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DBEF` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DBF0` `RET`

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
#include "functions/FUN_14000DBD6/FUN_14000DBD6.h"
#include "types/builtins.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140007938/FUN_140007938.h"

namespace __InternalCxxFrameHandlerWrapper___FrameHandler4 {
namespace __l1 {

void_t fin0(void)

{
  vcrt::ptd* pvVar1;

  pvVar1 = vcrt::getptd();
  pvVar1->_CatchStateInParent = -2;
  return;
}
} // namespace __l1
} // namespace __InternalCxxFrameHandlerWrapper___FrameHandler4
```
