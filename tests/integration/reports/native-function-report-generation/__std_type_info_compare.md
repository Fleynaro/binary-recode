# Function `__std_type_info_compare` at `0x14000B000`

## Function information

- **Entry address:** `0x14000B000`
- **Name:** `__std_type_info_compare`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl __std_type_info_compare(::__std_type_info_data* param_1, ::__std_type_info_data* param_2)`
- **Body ranges:** `0x14000B000-0x14000B026`
- **Body address count:** `39`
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

- [Is_bad_exception_allowed.md](Is_bad_exception_allowed.md) — `Is_bad_exception_allowed` at `0x14000A8F4`

</details>

## Low p-code

- **Original instructions:** `16`
- **P-code instructions (operations):** `109`

<details>
<summary>Expand low p-code</summary>

### `0x14000B000` `CMP RCX,RDX`

```text
unique_7A900:8 = COPY(RDX)
CF = INT_LESS(RCX, unique_7A900:8)
OF = INT_SBORROW(RCX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RCX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B003` `JZ 0x14000b01e`

```text
CBRANCH(ram[0x14000B01E]:8, ZF)
```

### `0x14000B005` `ADD RDX,0x9`

```text
CF = INT_CARRY(RDX, 0x9:8)
OF = INT_SCARRY(RDX, 0x9:8)
RDX = INT_ADD(RDX, 0x9:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B009` `LEA RAX,[RCX + 0x9]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x9:8)
RAX = COPY(unique_8F00:8)
```

### `0x14000B00D` `SUB RDX,RAX`

```text
CF = INT_LESS(RDX, RAX)
OF = INT_SBORROW(RDX, RAX)
RDX = INT_SUB(RDX, RAX)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B010` `MOV CL,byte ptr [RAX]`

```text
unique_23B00:1 = LOAD(ram, RAX)
CL = COPY(unique_23B00:1)
```

### `0x14000B012` `CMP CL,byte ptr [RAX + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
unique_79D00:1 = COPY(unique_23B00:1)
CF = INT_LESS(CL, unique_79D00:1)
OF = INT_SBORROW(CL, unique_79D00:1)
unique_79F00:1 = INT_SUB(CL, unique_79D00:1)
SF = INT_SLESS(unique_79F00:1, 0x0:1)
ZF = INT_EQUAL(unique_79F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B015` `JNZ 0x14000b021`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B021]:8, unique_24F00:1)
```

### `0x14000B017` `INC RAX`

```text
OF = INT_SCARRY(RAX, 0x1:8)
RAX = INT_ADD(RAX, 0x1:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B01A` `TEST CL,CL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(CL, CL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B01C` `JNZ 0x14000b010`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B010]:8, unique_24F00:1)
```

### `0x14000B01E` `XOR EAX,EAX`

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

### `0x14000B020` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000B021` `SBB EAX,EAX`

```text
unique_57700:4 = INT_ZEXT(CF)
CF = INT_LESS(EAX, EAX)
OF = INT_SBORROW(EAX, EAX)
unique_57B00:4 = INT_SUB(EAX, EAX)
unique_57C00:1 = INT_LESS(unique_57B00:4, unique_57700:4)
CF = BOOL_OR(CF, unique_57C00:1)
unique_57E00:1 = INT_SBORROW(unique_57B00:4, unique_57700:4)
OF = BOOL_XOR(OF, unique_57E00:1)
EAX = INT_SUB(unique_57B00:4, unique_57700:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B023` `OR EAX,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_OR(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B026` `RET`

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
| Parameter `param_1`<br>Parameter `param_2` | `PdbFunctionType_8549` |

## Decompiled C

```c
#include "functions/FUN_14000B000/FUN_14000B000.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"


int4 __cdecl __std_type_info_compare(::__std_type_info_data* param_1, ::__std_type_info_data* param_2)

{
  uint1 *puVar1;
  uint1 uVar2;
  int8 iVar3;

  if (param_1 != param_2) {
    puVar1 = &param_1->field_0x9;
    iVar3 = 9 - (int8)puVar1;
    do {
      uVar2 = *puVar1;
      if (uVar2 != puVar1[(int8)param_2 + iVar3]) {
        return -(uint4)(uVar2 < puVar1[(int8)param_2 + iVar3]) | 1;
      }
      puVar1 = puVar1 + 1;
    } while (uVar2 != 0);
  }
  return 0;
}
```
