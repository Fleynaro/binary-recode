# Function `type::info::scalar_deleting_destructor` at `0x14000226C`

## Function information

- **Entry address:** `0x14000226C`
- **Name:** `type::info::scalar_deleting_destructor`
- **Namespace:** `type::info`
- **Signature:** `void_t* __thiscall scalar_deleting_destructor(::type::info_* this, uint4 param_1)`
- **Body ranges:** `0x14000226C-0x140002296`
- **Body address count:** `43`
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

- [operator_delete__140002298.md](operator_delete__140002298.md) — `operator_delete` at `0x140002298`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `13`
- **P-code instructions (operations):** `47`

<details>
<summary>Expand low p-code</summary>

### `0x14000226C` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000226E` `SUB RSP,0x20`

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

### `0x140002272` `LEA RAX,[0x14000e3b8]`

```text
RAX = COPY(0x14000E3B8:8)
```

### `0x140002279` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000227C` `MOV qword ptr [RCX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RCX, unique_D500:8)
```

### `0x14000227F` `TEST DL,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(DL, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002282` `JZ 0x14000228e`

```text
CBRANCH(ram[0x14000228E]:8, ZF)
```

### `0x140002284` `MOV EDX,0x18`

```text
RDX = COPY(0x18:8)
```

### `0x140002289` `CALL 0x140002298`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000228E:8)
CALL(ram[0x140002298]:8)
```

### `0x14000228E` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140002291` `ADD RSP,0x20`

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

### `0x140002295` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140002296` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_9` |
| Return type | `PdbSignaturePointer_10` |
| Parameter `param_1` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_14000226C/FUN_14000226C.h"
#include "types/builtins.h"
#include "types/pdb/type/type.h"
#include "functions/FUN_140002298/FUN_140002298.h"
#include "globals/rdata/type/info/default.h"


void_t* __thiscall type::info::scalar_deleting_destructor(::type::info_* this_, uint4 param_1)

{
  *(PdbFunctionType_4196* **)this_ = type::info::vftable;
  if ((param_1 & 1) != 0) {
    operator_delete(this_,0x18);
  }
  return this_;
}
```
