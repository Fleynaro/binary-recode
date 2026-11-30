# Function `strcpy_s` at `0x14000B440`

## Function information

- **Entry address:** `0x14000B440`
- **Name:** `strcpy_s`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl strcpy_s(int1* param_1, uint8 param_2, int1* param_3)`
- **Body ranges:** `0x14000B440-0x14000B4BD`
- **Body address count:** `126`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_invalid_parameter_noinfo.md](_invalid_parameter_noinfo.md) — `_invalid_parameter_noinfo` at `0x140002A3C`
- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`

### Calling functions

- [__std_exception_copy.md](__std_exception_copy.md) — `__std_exception_copy` at `0x14000AF48`

</details>

## Low p-code

- **Original instructions:** `36`
- **P-code instructions (operations):** `161`

<details>
<summary>Expand low p-code</summary>

### `0x14000B440` `SUB RSP,0x28`

```text
CF = INT_LESS(RSP, 0x28:8)
OF = INT_SBORROW(RSP, 0x28:8)
RSP = INT_SUB(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B444` `MOV R9,RCX`

```text
R9 = COPY(RCX)
```

### `0x14000B447` `TEST RCX,RCX`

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

### `0x14000B44A` `JZ 0x14000b459`

```text
CBRANCH(ram[0x14000B459]:8, ZF)
```

### `0x14000B44C` `TEST RDX,RDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDX, RDX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B44F` `JZ 0x14000b459`

```text
CBRANCH(ram[0x14000B459]:8, ZF)
```

### `0x14000B451` `TEST R8,R8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R8, R8)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B454` `JNZ 0x14000b473`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B473]:8, unique_24F00:1)
```

### `0x14000B456` `MOV byte ptr [RCX],R8B`

```text
unique_D200:1 = COPY(R8B)
STORE(ram, RCX, unique_D200:1)
```

### `0x14000B459` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B45E:8)
CALL(ram[0x140002BBC]:8)
```

### `0x14000B45E` `MOV dword ptr [RAX],0x16`

```text
unique_D400:4 = COPY(0x16:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x14000B464` `CALL 0x140002a3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B469:8)
CALL(ram[0x140002A3C]:8)
```

### `0x14000B469` `MOV EAX,0x16`

```text
RAX = COPY(0x16:8)
```

### `0x14000B46E` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B472` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000B473` `SUB R8,R9`

```text
CF = INT_LESS(R8, R9)
OF = INT_SBORROW(R8, R9)
R8 = INT_SUB(R8, R9)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B476` `NOP dword ptr [RAX + RAX*0x1]`

```text
unique_AB00:8 = INT_MULT(RAX, 0x1:8)
unique_AD00:8 = INT_ADD(RAX, unique_AB00:8)
```

### `0x14000B480` `MOVZX EAX,byte ptr [R8 + RCX*0x1]`

```text
unique_9300:8 = INT_MULT(RCX, 0x1:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x14000B485` `MOV byte ptr [RCX],AL`

```text
unique_D200:1 = COPY(AL)
STORE(ram, RCX, unique_D200:1)
```

### `0x14000B487` `LEA RCX,[RCX + 0x1]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x1:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000B48B` `TEST AL,AL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(AL, AL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B48D` `JZ 0x14000b4b7`

```text
CBRANCH(ram[0x14000B4B7]:8, ZF)
```

### `0x14000B48F` `SUB RDX,0x1`

```text
CF = INT_LESS(RDX, 0x1:8)
OF = INT_SBORROW(RDX, 0x1:8)
RDX = INT_SUB(RDX, 0x1:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B493` `JNZ 0x14000b480`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B480]:8, unique_24F00:1)
```

### `0x14000B495` `TEST RDX,RDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDX, RDX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B498` `JNZ 0x14000b4b7`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B4B7]:8, unique_24F00:1)
```

### `0x14000B49A` `MOV byte ptr [R9],DL`

```text
unique_D200:1 = COPY(DL)
STORE(ram, R9, unique_D200:1)
```

### `0x14000B49D` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B4A2:8)
CALL(ram[0x140002BBC]:8)
```

### `0x14000B4A2` `MOV dword ptr [RAX],0x22`

```text
unique_D400:4 = COPY(0x22:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x14000B4A8` `CALL 0x140002a3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B4AD:8)
CALL(ram[0x140002A3C]:8)
```

### `0x14000B4AD` `MOV EAX,0x22`

```text
RAX = COPY(0x22:8)
```

### `0x14000B4B2` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B4B6` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000B4B7` `XOR EAX,EAX`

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

### `0x14000B4B9` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B4BD` `RET`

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
| Parameter `param_3` | `PdbFunctionType_4178` |
| Parameter `param_1` | `PdbSimplePointer_9` |
| Parameter `param_2` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_14000B440/FUN_14000B440.h"
#include "types/builtins.h"
#include "functions/FUN_140002A3C/FUN_140002A3C.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"


int4 __cdecl strcpy_s(int1* param_1,uint8 param_2,int1* param_3)

{
  int4* piVar1;
  int1* piVar2;
  int1 iVar3;

  if ((param_1 != 0) && (param_2 != 0)) {
    if (param_3 != 0) {
      piVar2 = param_1;
      do {
        iVar3 = piVar2[(int8)param_3 - (int8)param_1];
        *piVar2 = iVar3;
        piVar2 = piVar2 + 1;
        if (iVar3 == 0) {
          return 0;
        }
        param_2 = param_2 - 1;
      } while (param_2 != 0);
      *param_1 = 0;
      piVar1 = _errno();
      *piVar1 = 0x22;
      _invalid_parameter_noinfo();
      return 0x22;
    }
    *param_1 = 0;
  }
  piVar1 = _errno();
  *piVar1 = 0x16;
  _invalid_parameter_noinfo();
  return 0x16;
}
```
