# Function `std::exception::what` at `0x14000ABB4`

## Function information

- **Entry address:** `0x14000ABB4`
- **Name:** `std::exception::what`
- **Namespace:** `std::exception`
- **Signature:** `int1* __thiscall what(::std_::exception_* this)`
- **Body ranges:** `0x14000ABB4-0x14000ABC5`
- **Body address count:** `18`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `4`
- **P-code instructions (operations):** `23`

<details>
<summary>Expand low p-code</summary>

### `0x14000ABB4` `CMP qword ptr [RCX + 0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_78E00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_78E00:8, 0x0:8)
OF = INT_SBORROW(unique_78E00:8, 0x0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000ABB9` `LEA RAX,[0x140012f48]`

```text
RAX = COPY(0x140012F48:8)
```

### `0x14000ABC0` `CMOVNZ RAX,qword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_77200:8 = COPY(unique_23E00:8)
unique_77300:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x14000ABC5]:8, unique_77300:1)
RAX = COPY(unique_77200:8)
```

### `0x14000ABC5` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbSignaturePointer_2` |
| Parameter `this` | `PdbSignaturePointer_40` |

## Decompiled C

```c
#include "functions/FUN_14000ABB4/FUN_14000ABB4.h"
#include "types/builtins.h"


int1* __thiscall std_::exception::what(::std_::exception_* this_)

{
  int1* piVar1;

  piVar1 = reinterpret_cast<int1*>(const_cast<char*>("Unknown exception"));
  if ((this_->_Data)._What != 0) {
    piVar1 = (this_->_Data)._What;
  }
  return piVar1;
}
```
