# Function `std::bad::exception::exception_` at `0x140009B6C`

## Function information

- **Entry address:** `0x140009B6C`
- **Name:** `std::bad::exception::exception_`
- **Namespace:** `std::bad::exception`
- **Signature:** `::std_::bad::exception_* __thiscall exception_(::std_::bad::exception_* this)`
- **Body ranges:** `0x140009B6C-0x140009B89`
- **Body address count:** `30`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`

</details>

## Low p-code

- **Original instructions:** `7`
- **P-code instructions (operations):** `26`

<details>
<summary>Expand low p-code</summary>

### `0x140009B6C` `AND qword ptr [RCX + 0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_8F00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009B71` `LEA RAX,[0x140012f78]`

```text
RAX = COPY(0x140012F78:8)
```

### `0x140009B78` `MOV qword ptr [RCX + 0x8],RAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009B7C` `LEA RAX,[0x140012f68]`

```text
RAX = COPY(0x140012F68:8)
```

### `0x140009B83` `MOV qword ptr [RCX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RCX, unique_D500:8)
```

### `0x140009B86` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x140009B89` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this`<br>Return type | `PdbSignaturePointer_39` |

## Decompiled C

```c
#include "functions/FUN_140009B6C/FUN_140009B6C.h"
#include "types/builtins.h"
#include "globals/rdata/std/bad/exception/default.h"


::std_::bad::exception_* __thiscall std_::bad::exception::exception_(::std_::bad::exception_* this_)

{
  *(undefined8 *)&(this_->_Data)._DoFree = 0;
  (this_->_Data)._What = "bad exception";
  *(PdbFunctionType_4196* **)this_ = std_::bad::exception::vftable;
  return this_;
}
```
