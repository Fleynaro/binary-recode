# Function `__std_exception_destroy` at `0x14000AFD8`

## Function information

- **Entry address:** `0x14000AFD8`
- **Name:** `__std_exception_destroy`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl __std_exception_destroy(::__std_exception_data* param_1)`
- **Body ranges:** `0x14000AFD8-0x14000AFFC`
- **Body address count:** `37`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [free.md](free.md) — `free` at `0x140002650`

### Calling functions

- [std__bad__exception___bad_exception.md](std__bad__exception___bad_exception.md) — `_bad_exception` at `0x140009BC0`
- [std__bad__exception__scalar_deleting_destructor.md](std__bad__exception__scalar_deleting_destructor.md) — `scalar_deleting_destructor` at `0x140009BD4`
- [std__exception__scalar_deleting_destructor.md](std__exception__scalar_deleting_destructor.md) — `scalar_deleting_destructor` at `0x140009C18`

</details>

## Low p-code

- **Original instructions:** `12`
- **P-code instructions (operations):** `64`

<details>
<summary>Expand low p-code</summary>

### `0x14000AFD8` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AFDA` `SUB RSP,0x20`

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

### `0x14000AFDE` `CMP byte ptr [RCX + 0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x0:1)
OF = INT_SBORROW(unique_77C00:1, 0x0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AFE2` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000AFE5` `JZ 0x14000afef`

```text
CBRANCH(ram[0x14000AFEF]:8, ZF)
```

### `0x14000AFE7` `MOV RCX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RCX = COPY(unique_23E00:8)
```

### `0x14000AFEA` `CALL 0x140002650`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AFEF:8)
CALL(ram[0x140002650]:8)
```

### `0x14000AFEF` `AND qword ptr [RBX],0x0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, RBX)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, RBX, unique_D500:8)
unique_D500:8 = LOAD(ram, RBX)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, RBX)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, RBX)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AFF3` `MOV byte ptr [RBX + 0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000AFF7` `ADD RSP,0x20`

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

### `0x14000AFFB` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000AFFC` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_9246` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000AFD8/FUN_14000AFD8.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140002650/FUN_140002650.h"


void_t __cdecl __std_exception_destroy(::__std_exception_data* param_1)

{
  if (param_1->_DoFree != false) {
    free(param_1->_What);
  }
  param_1->_What = 0;
  param_1->_DoFree = false;
  return;
}
```
