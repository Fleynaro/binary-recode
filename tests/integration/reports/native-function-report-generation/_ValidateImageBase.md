# Function `_ValidateImageBase` at `0x14000B360`

## Function information

- **Entry address:** `0x14000B360`
- **Name:** `_ValidateImageBase`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _ValidateImageBase(uint1* param_1)`
- **Body ranges:** `0x14000B360-0x14000B38A`
- **Body address count:** `43`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [_IsNonwritableInCurrentImage.md](_IsNonwritableInCurrentImage.md) — `_IsNonwritableInCurrentImage` at `0x14000B310`

</details>

## Low p-code

- **Original instructions:** `14`
- **P-code instructions (operations):** `79`

<details>
<summary>Expand low p-code</summary>

### `0x14000B360` `MOV EAX,0x5a4d`

```text
RAX = COPY(0x5A4D:8)
```

### `0x14000B365` `CMP word ptr [RCX],AX`

```text
unique_23C00:2 = LOAD(ram, RCX)
unique_79400:2 = COPY(unique_23C00:2)
CF = INT_LESS(unique_79400:2, AX)
OF = INT_SBORROW(unique_79400:2, AX)
unique_79600:2 = INT_SUB(unique_79400:2, AX)
SF = INT_SLESS(unique_79600:2, 0x0:2)
ZF = INT_EQUAL(unique_79600:2, 0x0:2)
unique_58300:2 = INT_AND(unique_79600:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B368` `JNZ 0x14000b388`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B388]:8, unique_24F00:1)
```

### `0x14000B36A` `MOVSXD RDX,dword ptr [RCX + 0x3c]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x3C:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x14000B36E` `ADD RDX,RCX`

```text
CF = INT_CARRY(RDX, RCX)
OF = INT_SCARRY(RDX, RCX)
RDX = INT_ADD(RDX, RCX)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B371` `CMP dword ptr [RDX],0x4550`

```text
unique_23D00:4 = LOAD(ram, RDX)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0x4550:4)
OF = INT_SBORROW(unique_78200:4, 0x4550:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x4550:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B377` `JNZ 0x14000b388`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B388]:8, unique_24F00:1)
```

### `0x14000B379` `XOR EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, EAX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B37B` `MOV ECX,0x20b`

```text
RCX = COPY(0x20B:8)
```

### `0x14000B380` `CMP word ptr [RDX + 0x18],CX`

```text
unique_8F00:8 = INT_ADD(RDX, 0x18:8)
unique_23C00:2 = LOAD(ram, unique_8F00:8)
unique_79400:2 = COPY(unique_23C00:2)
CF = INT_LESS(unique_79400:2, CX)
OF = INT_SBORROW(unique_79400:2, CX)
unique_79600:2 = INT_SUB(unique_79400:2, CX)
SF = INT_SLESS(unique_79600:2, 0x0:2)
ZF = INT_EQUAL(unique_79600:2, 0x0:2)
unique_58300:2 = INT_AND(unique_79600:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B384` `SETZ AL`

```text
AL = COPY(ZF)
```

### `0x14000B387` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000B388` `XOR EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, EAX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B38A` `RET`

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
| Parameter `param_1` | `PdbSimplePointer_3` |

## Decompiled C

```c
#include "functions/FUN_14000B360/FUN_14000B360.h"
#include "types/builtins.h"


int4 __cdecl _ValidateImageBase(uint1* param_1)

{
  if ((*(int2 *)param_1 == 0x5a4d) && (*(int4 *)(param_1 + *(int4 *)(param_1 + 0x3c)) == 0x4550)) {
    return (int4)(*(int2 *)(param_1 + *(int4 *)(param_1 + 0x3c) + 0x18) == 0x20b);
  }
  return 0;
}
```
