# Function `std::bad::exception::_bad_exception` at `0x140009BC0`

## Function information

- **Entry address:** `0x140009BC0`
- **Name:** `std::bad::exception::_bad_exception`
- **Namespace:** `std::bad::exception`
- **Signature:** `void_t __thiscall _bad_exception(::std_::bad::exception_* this)`
- **Body ranges:** `0x140009BC0-0x140009BD2`
- **Body address count:** `19`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__std_exception_destroy.md](__std_exception_destroy.md) — `__std_exception_destroy` at `0x14000AFD8`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `4`
- **P-code instructions (operations):** `13`

<details>
<summary>Expand low p-code</summary>

### `0x140009BC0` `LEA RAX,[0x140012f38]`

```text
RAX = COPY(0x140012F38:8)
```

### `0x140009BC7` `MOV qword ptr [RCX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RCX, unique_D500:8)
```

### `0x140009BCA` `ADD RCX,0x8`

```text
CF = INT_CARRY(RCX, 0x8:8)
OF = INT_SCARRY(RCX, 0x8:8)
RCX = INT_ADD(RCX, 0x8:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009BCE` `JMP 0x14000afd8`

```text
BRANCH(ram[0x14000AFD8]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_39` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140009BC0/FUN_140009BC0.h"
#include "types/builtins.h"
#include "functions/FUN_14000AFD8/FUN_14000AFD8.h"
#include "globals/rdata/std/exception/default.h"


void_t __thiscall std_::bad::exception::_bad_exception(::std_::bad::exception_* this_)

{
  *(PdbFunctionType_4196* **)this_ = std_::exception::vftable;
  __std_exception_destroy(&this_->_Data);
  return;
}
```
