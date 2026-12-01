# Function `snapshot::compare_ints` at `0x140001610`

## Function information

- **Entry address:** `0x140001610`
- **Name:** `snapshot::compare_ints`
- **Namespace:** `snapshot`
- **Signature:** `int4 __cdecl compare_ints(void_t* param_1, void_t* param_2)`
- **Body ranges:** `0x140001610-0x140001624`
- **Body address count:** `21`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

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

- **Original instructions:** `9`
- **P-code instructions (operations):** `47`

<details>
<summary>Expand low p-code</summary>

### `0x140001610` `MOV R8D,dword ptr [RCX]`

```text
unique_23D00:4 = LOAD(ram, RCX)
R8D = COPY(unique_23D00:4)
R8 = INT_ZEXT(R8D)
```

### `0x140001613` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001615` `XOR EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_XOR(EDX, EDX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001617` `MOV EAX,EDX`

```text
EAX = COPY(EDX)
RAX = INT_ZEXT(EAX)
```

### `0x140001619` `CMP R8D,ECX`

```text
unique_7A300:4 = COPY(ECX)
CF = INT_LESS(R8D, unique_7A300:4)
OF = INT_SBORROW(R8D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R8D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000161C` `SETG AL`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
AL = COPY(unique_26300:1)
```

### `0x14000161F` `SETL DL`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
DL = COPY(unique_25A00:1)
```

### `0x140001622` `SUB EAX,EDX`

```text
CF = INT_LESS(EAX, EDX)
OF = INT_SBORROW(EAX, EDX)
EAX = INT_SUB(EAX, EDX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001624` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_1`<br>Parameter `param_2` | `PdbFunctionType_4216` |

## Decompiled C

```c
#include "functions/FUN_140001610/FUN_140001610.h"
#include "types/builtins.h"

namespace snapshot {

int4 __cdecl compare_ints(void_t* param_1, void_t* param_2)

{
  return (uint4)(*(int4 *)param_2 < *(int4 *)param_1) - (uint4)(*(int4 *)param_1 < *(int4 *)param_2)
  ;
}
} // namespace snapshot
```
