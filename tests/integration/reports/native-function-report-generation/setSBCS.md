# Function `setSBCS` at `0x140004224`

## Function information

- **Entry address:** `0x140004224`
- **Name:** `setSBCS`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl setSBCS(::crt::multibyte_data* param_1)`
- **Body ranges:** `0x140004224-0x1400042BB`
- **Body address count:** `152`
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

- [memset.md](memset.md) — `memset` at `0x140006AA0`

### Calling functions

- [_setmbcp_nolock.md](_setmbcp_nolock.md) — `_setmbcp_nolock` at `0x140004858`

</details>

## Low p-code

- **Original instructions:** `38`
- **P-code instructions (operations):** `178`

<details>
<summary>Expand low p-code</summary>

### `0x140004224` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140004229` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000422A` `SUB RSP,0x20`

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

### `0x14000422E` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140004231` `XOR EDX,EDX`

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

### `0x140004233` `ADD RCX,0x18`

```text
CF = INT_CARRY(RCX, 0x18:8)
OF = INT_SCARRY(RCX, 0x18:8)
RCX = INT_ADD(RCX, 0x18:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004237` `MOV R8D,0x101`

```text
R8 = COPY(0x101:8)
```

### `0x14000423D` `CALL 0x140006aa0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004242:8)
CALL(ram[0x140006AA0]:8)
```

### `0x140004242` `XOR EDX,EDX`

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

### `0x140004244` `LEA RDI,[RBX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RBX, 0xC:8)
RDI = COPY(unique_8F00:8)
```

### `0x140004248` `MOVZX EAX,DX`

```text
EAX = INT_ZEXT(DX)
RAX = INT_ZEXT(EAX)
```

### `0x14000424B` `LEA R9,[0x1400191e0]`

```text
R9 = COPY(0x1400191E0:8)
```

### `0x140004252` `MOV qword ptr [RBX + 0x4],RDX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140004256` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x140004259` `MOV qword ptr [RBX + 0x220],RDX`

```text
unique_9100:8 = INT_ADD(RBX, 0x220:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x140004260` `LEA ECX,[RDX + 0x6]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x6:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140004263` `STOSW.REP RDI`

```text
unique_26800:1 = INT_EQUAL(RCX, 0x0:8)
CBRANCH(ram[0x140004266]:8, unique_26800:1)
RCX = INT_SUB(RCX, 0x1:8)
unique_22900:8 = COPY(RDI)
unique_22A00:8 = INT_ADD(RDI, 0x2:8)
unique_22B00:8 = INT_ZEXT(DF)
unique_22C00:8 = INT_MULT(0x4:8, unique_22B00:8)
RDI = INT_SUB(unique_22A00:8, unique_22C00:8)
unique_22E00:2 = COPY(AX)
STORE(ram, unique_22900:8, unique_22E00:2)
BRANCH(ram[0x140004263]:8)
```

### `0x140004266` `LEA RAX,[0x1400191f8]`

```text
RAX = COPY(0x1400191F8:8)
```

### `0x14000426D` `MOV EDI,EDX`

```text
EDI = COPY(EDX)
RDI = INT_ZEXT(EDI)
```

### `0x14000426F` `SUB R8,RAX`

```text
CF = INT_LESS(R8, RAX)
OF = INT_SBORROW(R8, RAX)
R8 = INT_SUB(R8, RAX)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004272` `LEA RCX,[RDI + R9*0x1]`

```text
unique_9300:8 = INT_MULT(R9, 0x1:8)
unique_9500:8 = INT_ADD(RDI, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x140004276` `INC RDI`

```text
OF = INT_SCARRY(RDI, 0x1:8)
RDI = INT_ADD(RDI, 0x1:8)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004279` `MOV AL,byte ptr [RCX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
AL = COPY(unique_23B00:1)
```

### `0x14000427C` `MOV byte ptr [R8 + RCX*0x1 + 0x30],AL`

```text
unique_9E00:8 = INT_ADD(0x30:8, R8)
unique_9F00:8 = INT_MULT(RCX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_A100:8, unique_D200:1)
```

### `0x140004281` `CMP RDI,0x101`

```text
unique_78500:8 = COPY(RDI)
CF = INT_LESS(unique_78500:8, 0x101:8)
OF = INT_SBORROW(unique_78500:8, 0x101:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x101:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004288` `JL 0x140004272`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x140004272]:8, unique_25A00:1)
```

### `0x14000428A` `LEA RAX,[0x1400192f9]`

```text
RAX = COPY(0x1400192F9:8)
```

### `0x140004291` `SUB RBX,RAX`

```text
CF = INT_LESS(RBX, RAX)
OF = INT_SBORROW(RBX, RAX)
RBX = INT_SUB(RBX, RAX)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140004294` `LEA RCX,[RDX + R9*0x1]`

```text
unique_9300:8 = INT_MULT(R9, 0x1:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x140004298` `INC RDX`

```text
OF = INT_SCARRY(RDX, 0x1:8)
RDX = INT_ADD(RDX, 0x1:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000429B` `MOV AL,byte ptr [RCX + 0x119]`

```text
unique_9100:8 = INT_ADD(RCX, 0x119:8)
unique_23B00:1 = LOAD(ram, unique_9100:8)
AL = COPY(unique_23B00:1)
```

### `0x1400042A1` `MOV byte ptr [RBX + RCX*0x1 + 0x232],AL`

```text
unique_A700:8 = INT_ADD(0x232:8, RBX)
unique_A800:8 = INT_MULT(RCX, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_AA00:8, unique_D200:1)
```

### `0x1400042A8` `CMP RDX,0x100`

```text
unique_78500:8 = COPY(RDX)
CF = INT_LESS(unique_78500:8, 0x100:8)
OF = INT_SBORROW(unique_78500:8, 0x100:8)
unique_78700:8 = INT_SUB(unique_78500:8, 0x100:8)
SF = INT_SLESS(unique_78700:8, 0x0:8)
ZF = INT_EQUAL(unique_78700:8, 0x0:8)
unique_58300:8 = INT_AND(unique_78700:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400042AF` `JL 0x140004294`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x140004294]:8, unique_25A00:1)
```

### `0x1400042B1` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400042B6` `ADD RSP,0x20`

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

### `0x1400042BA` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400042BB` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4227` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140004224/FUN_140004224.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140006AA0/FUN_140006AA0.h"
#include "globals/data/acrt/default.h"


void_t __cdecl setSBCS(::crt::multibyte_data* param_1)

{
  int8 iVar1;
  int8 iVar2;
  uint2 *puVar3;
  int8 iVar4;

  memset();
  iVar2 = 0;
  param_1->mbcodepage = 0;
  param_1->ismbcodepage = 0;
  param_1->mblocalename = 0;
  puVar3 = param_1->mbulinfo;
  for (iVar1 = 6; iVar1 != 0; iVar1 = iVar1 + -1) {
    *puVar3 = 0;
    puVar3 = puVar3 + 1;
  }
  iVar1 = 0;
  do {
    iVar4 = iVar1 + 1;
    param_1->mbctype[iVar1] = *(uint1 *)(iVar1 + 0x1400191f8);
    iVar1 = iVar4;
  } while (iVar4 < 0x101);
  do {
    iVar1 = iVar2 + 1;
    param_1->mbcasemap[iVar2] = *(uint1 *)(iVar2 + 0x1400192f9);
    iVar2 = iVar1;
  } while (iVar1 < 0x100);
  return;
}
```
