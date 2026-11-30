# Function `crt::mbstring::__mblen_utf8` at `0x14000B638`

## Function information

- **Entry address:** `0x14000B638`
- **Name:** `crt::mbstring::__mblen_utf8`
- **Namespace:** `crt::mbstring`
- **Signature:** `int4 __cdecl __mblen_utf8(int1* param_1)`
- **Body ranges:** `0x14000B638-0x14000B66F`
- **Body address count:** `56`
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

- [crt__mbstring____mbrtoc32_utf8.md](crt__mbstring____mbrtoc32_utf8.md) — `crt::mbstring::__mbrtoc32_utf8` at `0x14000B670`

</details>

## Low p-code

- **Original instructions:** `24`
- **P-code instructions (operations):** `117`

<details>
<summary>Expand low p-code</summary>

### `0x14000B638` `MOV DL,byte ptr [RCX]`

```text
unique_23B00:1 = LOAD(ram, RCX)
DL = COPY(unique_23B00:1)
```

### `0x14000B63A` `XOR EAX,EAX`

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

### `0x14000B63C` `TEST DL,DL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(DL, DL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B63E` `JS 0x14000b644`

```text
CBRANCH(ram[0x14000B644]:8, SF)
```

### `0x14000B640` `SETNZ AL`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
AL = COPY(unique_24F00:1)
```

### `0x14000B643` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000B644` `MOV AL,DL`

```text
AL = COPY(DL)
```

### `0x14000B646` `AND AL,0xe0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_AND(AL, 0xE0:1)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B648` `CMP AL,0xc0`

```text
CF = INT_LESS(AL, 0xC0:1)
OF = INT_SBORROW(AL, 0xC0:1)
unique_77500:1 = INT_SUB(AL, 0xC0:1)
SF = INT_SLESS(unique_77500:1, 0x0:1)
ZF = INT_EQUAL(unique_77500:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77500:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B64A` `JNZ 0x14000b652`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B652]:8, unique_24F00:1)
```

### `0x14000B64C` `MOV EAX,0x2`

```text
RAX = COPY(0x2:8)
```

### `0x14000B651` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000B652` `MOV AL,DL`

```text
AL = COPY(DL)
```

### `0x14000B654` `AND AL,0xf0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_AND(AL, 0xF0:1)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B656` `CMP AL,0xe0`

```text
CF = INT_LESS(AL, 0xE0:1)
OF = INT_SBORROW(AL, 0xE0:1)
unique_77500:1 = INT_SUB(AL, 0xE0:1)
SF = INT_SLESS(unique_77500:1, 0x0:1)
ZF = INT_EQUAL(unique_77500:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77500:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B658` `JNZ 0x14000b660`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B660]:8, unique_24F00:1)
```

### `0x14000B65A` `MOV EAX,0x3`

```text
RAX = COPY(0x3:8)
```

### `0x14000B65F` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000B660` `OR EAX,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_OR(EAX, 0xFFFFFFFF:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B663` `AND DL,0xf8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
DL = INT_AND(DL, 0xF8:1)
SF = INT_SLESS(DL, 0x0:1)
ZF = INT_EQUAL(DL, 0x0:1)
unique_58300:1 = INT_AND(DL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B666` `CMP DL,0xf0`

```text
unique_77C00:1 = COPY(DL)
CF = INT_LESS(unique_77C00:1, 0xF0:1)
OF = INT_SBORROW(unique_77C00:1, 0xF0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0xF0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B669` `LEA ECX,[RAX + 0x5]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x5:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000B66C` `CMOVZ EAX,ECX`

```text
unique_77000:4 = COPY(ECX)
RAX = INT_ZEXT(EAX)
unique_77100:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000B66F]:8, unique_77100:1)
EAX = COPY(unique_77000:4)
```

### `0x14000B66F` `RET`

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
| Parameter `param_1` | `PdbFunctionType_4178` |

## Decompiled C

```c
#include "functions/FUN_14000B638/FUN_14000B638.h"
#include "types/builtins.h"

namespace crt {
namespace mbstring {

int4 __cdecl __mblen_utf8(int1* param_1)

{
  int4 iVar1;
  uint1 uVar2;

  uVar2 = *param_1;
  if (-1 < (char)uVar2) {
    return (int4)(uVar2 != 0);
  }
  if ((uVar2 & 0xe0) == 0xc0) {
    return 2;
  }
  if ((uVar2 & 0xf0) == 0xe0) {
    return 3;
  }
  iVar1 = -1;
  if ((uVar2 & 0xf8) == 0xf0) {
    iVar1 = 4;
  }
  return iVar1;
}
} // namespace mbstring
} // namespace crt
```
