# Function `std::bad::exception::scalar_deleting_destructor` at `0x140009BD4`

## Function information

- **Entry address:** `0x140009BD4`
- **Name:** `std::bad::exception::scalar_deleting_destructor`
- **Namespace:** `std::bad::exception`
- **Signature:** `void_t* __thiscall scalar_deleting_destructor(::std_::bad::exception_* this, uint4 param_1)`
- **Body ranges:** `0x140009BD4-0x140009C15`
- **Body address count:** `66`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [operator_delete__140002298.md](operator_delete__140002298.md) — `operator_delete` at `0x140002298`
- [__std_exception_destroy.md](__std_exception_destroy.md) — `__std_exception_destroy` at `0x14000AFD8`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `19`
- **P-code instructions (operations):** `68`

<details>
<summary>Expand low p-code</summary>

### `0x140009BD4` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140009BD9` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140009BDA` `SUB RSP,0x20`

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

### `0x140009BDE` `LEA RAX,[0x140012f38]`

```text
RAX = COPY(0x140012F38:8)
```

### `0x140009BE5` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x140009BE8` `MOV qword ptr [RCX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RCX, unique_D500:8)
```

### `0x140009BEB` `MOV EBX,EDX`

```text
EBX = COPY(EDX)
RBX = INT_ZEXT(EBX)
```

### `0x140009BED` `ADD RCX,0x8`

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

### `0x140009BF1` `CALL 0x14000afd8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009BF6:8)
CALL(ram[0x14000AFD8]:8)
```

### `0x140009BF6` `TEST BL,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(BL, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009BF9` `JZ 0x140009c08`

```text
CBRANCH(ram[0x140009C08]:8, ZF)
```

### `0x140009BFB` `MOV EDX,0x18`

```text
RDX = COPY(0x18:8)
```

### `0x140009C00` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x140009C03` `CALL 0x140002298`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009C08:8)
CALL(ram[0x140002298]:8)
```

### `0x140009C08` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140009C0D` `MOV RAX,RDI`

```text
RAX = COPY(RDI)
```

### `0x140009C10` `ADD RSP,0x20`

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

### `0x140009C14` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140009C15` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_39` |
| Return type | `PdbSignaturePointer_10` |
| Parameter `param_1` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140009BD4/FUN_140009BD4.h"
#include "types/builtins.h"
#include "functions/FUN_140002298/FUN_140002298.h"
#include "functions/FUN_14000AFD8/FUN_14000AFD8.h"
#include "globals/rdata/std/exception/default.h"


void_t* __thiscall std_::bad::exception::scalar_deleting_destructor(::std_::bad::exception_* this_, uint4 param_1)

{
  *(PdbFunctionType_4196* **)this_ = std_::exception::vftable;
  __std_exception_destroy(&this_->_Data);
  if ((param_1 & 1) != 0) {
    operator_delete(this_,0x18);
  }
  return this_;
}
```
