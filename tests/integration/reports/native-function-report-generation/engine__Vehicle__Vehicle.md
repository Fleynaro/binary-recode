# Function `engine::Vehicle::Vehicle` at `0x140001FC0`

## Function information

- **Entry address:** `0x140001FC0`
- **Name:** `engine::Vehicle::Vehicle`
- **Namespace:** `engine::Vehicle`
- **Signature:** `::engine::Vehicle_* __thiscall Vehicle(::engine::Vehicle_* this, int4 param_1, int1* param_2, int4 param_3)`
- **Body ranges:** `0x140001FC0-0x140001FEF`
- **Body address count:** `48`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [engine__Entity__Entity.md](engine__Entity__Entity.md) — `Entity` at `0x140001ED0`

### Calling functions

- [engine__tick.md](engine__tick.md) — `tick` at `0x1400018B0`

</details>

## Low p-code

- **Original instructions:** `14`
- **P-code instructions (operations):** `47`

<details>
<summary>Expand low p-code</summary>

### `0x140001FC0` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140001FC5` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140001FC6` `SUB RSP,0x20`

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

### `0x140001FCA` `MOV EDI,R9D`

```text
EDI = COPY(R9D)
RDI = INT_ZEXT(EDI)
```

### `0x140001FCD` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140001FD0` `CALL 0x140001ed0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001FD5:8)
CALL(ram[0x140001ED0]:8)
```

### `0x140001FD5` `LEA RAX,[0x14000e330]`

```text
RAX = COPY(0x14000E330:8)
```

### `0x140001FDC` `MOV dword ptr [RBX + 0x18],EDI`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140001FDF` `MOV qword ptr [RBX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RBX, unique_D500:8)
```

### `0x140001FE2` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140001FE5` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140001FEA` `ADD RSP,0x20`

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

### `0x140001FEE` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140001FEF` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_3` | [`int4`](types/int4.md) |
| Parameter `param_2` | `PdbSignaturePointer_2` |
| Parameter `this`<br>Return type | `PdbSignaturePointer_8` |

## Decompiled C

```c
#include "functions/FUN_140001FC0/FUN_140001FC0.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_140001ED0/FUN_140001ED0.h"
#include "globals/rdata/engine/Vehicle/default.h"


::engine::Vehicle_* __thiscall engine::Vehicle::Vehicle(::engine::Vehicle_* this_, int4 param_1, int1* param_2, int4 param_3)

{
  engine::Entity::Entity((engine::Entity_*)this_,param_1,param_2);
  this_->fuel = param_3;
  *(PdbFunctionType_4196* **)this_ = engine::Vehicle::vftable;
  return this_;
}
```
