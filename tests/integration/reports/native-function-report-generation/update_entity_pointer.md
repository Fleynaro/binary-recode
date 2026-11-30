# Function `update_entity_pointer` at `0x140001300`

## Function information

- **Entry address:** `0x140001300`
- **Name:** `update_entity_pointer`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl update_entity_pointer(::engine::Entity_* param_1, int4 param_2)`
- **Body ranges:** `0x140001300-0x14000130F`
- **Body address count:** `16`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [update_entity.md](update_entity.md) — `update_entity` at `0x1400012B0`

### Calling functions

- [engine__tick.md](engine__tick.md) — `tick` at `0x1400018B0`

</details>

## Low p-code

- **Original instructions:** `6`
- **P-code instructions (operations):** `27`

<details>
<summary>Expand low p-code</summary>

### `0x140001300` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001303` `JNZ 0x140001309`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140001309]:8, unique_24F00:1)
```

### `0x140001305` `LEA EAX,[RCX + -0x1]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFFF:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001308` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140001309` `INC EDX`

```text
OF = INT_SCARRY(EDX, 0x1:4)
EDX = INT_ADD(EDX, 0x1:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000130B` `JMP 0x1400012b0`

```text
BRANCH(ram[0x1400012B0]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbFunctionType_4186` |

## Decompiled C

```c
#include "functions/FUN_140001300/FUN_140001300.h"
#include "types/builtins.h"
#include "types/pdb/engine/engine.h"
#include "functions/FUN_1400012B0/FUN_1400012B0.h"


int4 __cdecl update_entity_pointer(::engine::Entity_* param_1, int4 param_2)

{
  int4 iVar1;

  if (param_1 == 0) {
    return -1;
  }
  iVar1 = update_entity(param_1,param_2 + 1);
  return iVar1;
}
```
