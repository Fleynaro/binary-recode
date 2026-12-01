# Function `__ascii_wcsnicmp` at `0x140005A30`

## Function information

- **Entry address:** `0x140005A30`
- **Name:** `__ascii_wcsnicmp`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl __ascii_wcsnicmp(wchar_t* param_1, wchar_t* param_2, uint8 param_3)`
- **Body ranges:** `0x140005A30-0x140005A40, 0x140005A50-0x140005A96`
- **Body address count:** `88`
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

- [acrt__DownlevelLocaleNameToLCID.md](acrt__DownlevelLocaleNameToLCID.md) — `acrt::DownlevelLocaleNameToLCID` at `0x14000551C`

</details>

## Low p-code

- **Original instructions:** `31`
- **P-code instructions (operations):** `136`

<details>
<summary>Expand low p-code</summary>

### `0x140005A30` `MOV R9,R8`

```text
R9 = COPY(R8)
```

### `0x140005A33` `MOV R11,RDX`

```text
R11 = COPY(RDX)
```

### `0x140005A36` `MOV R10,RCX`

```text
R10 = COPY(RCX)
```

### `0x140005A39` `TEST R8,R8`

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

### `0x140005A3C` `JNZ 0x140005a50`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005A50]:8, unique_24F00:1)
```

### `0x140005A3E` `XOR EAX,EAX`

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

### `0x140005A40` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140005A50` `MOVZX ECX,word ptr [R10]`

```text
unique_23C00:2 = LOAD(ram, R10)
ECX = INT_ZEXT(unique_23C00:2)
RCX = INT_ZEXT(ECX)
```

### `0x140005A54` `LEA R10,[R10 + 0x2]`

```text
unique_8F00:8 = INT_ADD(R10, 0x2:8)
R10 = COPY(unique_8F00:8)
```

### `0x140005A58` `MOVZX R8D,word ptr [R11]`

```text
unique_23C00:2 = LOAD(ram, R11)
R8D = INT_ZEXT(unique_23C00:2)
R8 = INT_ZEXT(R8D)
```

### `0x140005A5C` `LEA R11,[R11 + 0x2]`

```text
unique_8F00:8 = INT_ADD(R11, 0x2:8)
R11 = COPY(unique_8F00:8)
```

### `0x140005A60` `CMP ECX,R8D`

```text
unique_7A300:4 = COPY(R8D)
CF = INT_LESS(ECX, unique_7A300:4)
OF = INT_SBORROW(ECX, unique_7A300:4)
unique_7A500:4 = INT_SUB(ECX, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005A63` `JZ 0x140005a85`

```text
CBRANCH(ram[0x140005A85]:8, ZF)
```

### `0x140005A65` `LEA EAX,[RCX + -0x41]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xFFFFFFFFFFFFFFBF:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005A68` `CMP EAX,0x19`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x19:4)
OF = INT_SBORROW(unique_78B00:4, 0x19:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x19:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005A6B` `LEA EDX,[RCX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x140005A6E` `LEA EAX,[R8 + -0x41]`

```text
unique_8F00:8 = INT_ADD(R8, 0xFFFFFFFFFFFFFFBF:8)
EAX = SUBPIECE(unique_8F00:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005A72` `CMOVA EDX,ECX`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
unique_77000:4 = COPY(ECX)
RDX = INT_ZEXT(EDX)
unique_77100:1 = BOOL_NEGATE(unique_25400:1)
CBRANCH(ram[0x140005A75]:8, unique_77100:1)
EDX = COPY(unique_77000:4)
```

### `0x140005A75` `CMP EAX,0x19`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x19:4)
OF = INT_SBORROW(unique_78B00:4, 0x19:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x19:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005A78` `MOV ECX,EDX`

```text
ECX = COPY(EDX)
RCX = INT_ZEXT(ECX)
```

### `0x140005A7A` `LEA EDX,[R8 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R8, 0x20:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x140005A7E` `CMOVA EDX,R8D`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
unique_77000:4 = COPY(R8D)
RDX = INT_ZEXT(EDX)
unique_77100:1 = BOOL_NEGATE(unique_25400:1)
CBRANCH(ram[0x140005A82]:8, unique_77100:1)
EDX = COPY(unique_77000:4)
```

### `0x140005A82` `MOV R8D,EDX`

```text
R8D = COPY(EDX)
R8 = INT_ZEXT(R8D)
```

### `0x140005A85` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x140005A87` `SUB EAX,R8D`

```text
CF = INT_LESS(EAX, R8D)
OF = INT_SBORROW(EAX, R8D)
EAX = INT_SUB(EAX, R8D)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005A8A` `JNZ 0x140005a96`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005A96]:8, unique_24F00:1)
```

### `0x140005A8C` `TEST ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(ECX, ECX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005A8E` `JZ 0x140005a96`

```text
CBRANCH(ram[0x140005A96]:8, ZF)
```

### `0x140005A90` `SUB R9,0x1`

```text
CF = INT_LESS(R9, 0x1:8)
OF = INT_SBORROW(R9, 0x1:8)
R9 = INT_SUB(R9, 0x1:8)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005A94` `JNZ 0x140005a50`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005A50]:8, unique_24F00:1)
```

### `0x140005A96` `RET`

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
| Parameter `param_1`<br>Parameter `param_2` | `PdbFunctionType_4254` |
| Parameter `param_3` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140005A30/FUN_140005A30.h"
#include "types/builtins.h"


int4 __cdecl __ascii_wcsnicmp(wchar_t* param_1,wchar_t* param_2,uint8 param_3)

{
  uint4 uVar1;
  uint4 uVar2;
  uint2 uVar3;
  uint2 uVar4;

  if (param_3 == 0) {
    return 0;
  }
  do {
    uVar3 = *param_1;
    uVar1 = (uint4)uVar3;
    param_1 = param_1 + 1;
    uVar4 = *param_2;
    uVar2 = (uint4)uVar4;
    param_2 = param_2 + 1;
    if ((uint4)uVar3 != (uint4)uVar4) {
      uVar1 = (uint4)uVar3 + 0x20;
      if (0x19 < (uint4)uVar3 - 0x41) {
        uVar1 = (uint4)uVar3;
      }
      uVar2 = (uint4)uVar4 + 0x20;
      if (0x19 < (uint4)uVar4 - 0x41) {
        uVar2 = (uint4)uVar4;
      }
    }
  } while (((uVar1 - uVar2 == 0) && (uVar1 != 0)) && (param_3 = param_3 - 1, param_3 != 0));
  return uVar1 - uVar2;
}
```
