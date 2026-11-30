# Function `acrt::MultiByteToWideChar` at `0x140005004`

## Function information

- **Entry address:** `0x140005004`
- **Name:** `acrt::MultiByteToWideChar`
- **Namespace:** `acrt`
- **Signature:** `int4 __cdecl MultiByteToWideChar(uint4 param_1, uint4 param_2, int1* param_3, int4 param_4, wchar_t* param_5, int4 param_6)`
- **Body ranges:** `0x140005004-0x140005093`
- **Body address count:** `144`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [acrt__GetStringTypeA.md](acrt__GetStringTypeA.md) — `acrt::GetStringTypeA` at `0x140004E74`
- [acrt__LCMapStringA_stat.md](acrt__LCMapStringA_stat.md) — `LCMapStringA_stat` at `0x1400055C4`
- [_mbtowc_internal.md](_mbtowc_internal.md) — `_mbtowc_internal` at `0x14000B4C0`

</details>

## Low p-code

- **Original instructions:** `51`
- **P-code instructions (operations):** `258`

<details>
<summary>Expand low p-code</summary>

### `0x140005004` `MOV EAX,0xdeac`

```text
RAX = COPY(0xDEAC:8)
```

### `0x140005009` `CMP ECX,EAX`

```text
unique_7A300:4 = COPY(EAX)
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

### `0x14000500B` `JA 0x14000505c`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000505C]:8, unique_25400:1)
```

### `0x14000500D` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x14000500F` `MOV EAX,0xc433`

```text
RAX = COPY(0xC433:8)
```

### `0x140005014` `CMP ECX,EAX`

```text
unique_7A300:4 = COPY(EAX)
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

### `0x140005016` `JA 0x140005037`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140005037]:8, unique_25400:1)
```

### `0x140005018` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x14000501A` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x14000501C` `SUB EAX,0x2a`

```text
CF = INT_LESS(EAX, 0x2A:4)
OF = INT_SBORROW(EAX, 0x2A:4)
EAX = INT_SUB(EAX, 0x2A:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000501F` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x140005021` `SUB EAX,0xc402`

```text
CF = INT_LESS(EAX, 0xC402:4)
OF = INT_SBORROW(EAX, 0xC402:4)
EAX = INT_SUB(EAX, 0xC402:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005026` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x140005028` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000502B` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x14000502D` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005030` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x140005032` `CMP EAX,0x3`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x3:4)
OF = INT_SBORROW(unique_78B00:4, 0x3:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x3:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005035` `JMP 0x140005051`

```text
BRANCH(ram[0x140005051]:8)
```

### `0x140005037` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x140005039` `SUB EAX,0xc435`

```text
CF = INT_LESS(EAX, 0xC435:4)
OF = INT_SBORROW(EAX, 0xC435:4)
EAX = INT_SUB(EAX, 0xC435:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000503E` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x140005040` `SUB EAX,0x1263`

```text
CF = INT_LESS(EAX, 0x1263:4)
OF = INT_SBORROW(EAX, 0x1263:4)
EAX = INT_SUB(EAX, 0x1263:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005045` `JZ 0x14000508f`

```text
CBRANCH(ram[0x14000508F]:8, ZF)
```

### `0x140005047` `SUB EAX,0x812`

```text
CF = INT_LESS(EAX, 0x812:4)
OF = INT_SBORROW(EAX, 0x812:4)
EAX = INT_SUB(EAX, 0x812:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000504C` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x14000504E` `CMP EAX,0x1`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x1:4)
OF = INT_SBORROW(unique_78B00:4, 0x1:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x1:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005051` `JNZ 0x140005055`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005055]:8, unique_24F00:1)
```

### `0x140005053` `XOR EDX,EDX`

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

### `0x140005055` `JMP qword ptr [0x14000e138]`

```text
BRANCHIND(ram[0x14000E138]:8)
```

### `0x14000505C` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x14000505E` `SUB EAX,0xdead`

```text
CF = INT_LESS(EAX, 0xDEAD:4)
OF = INT_SBORROW(EAX, 0xDEAD:4)
EAX = INT_SUB(EAX, 0xDEAD:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005063` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x140005065` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005068` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x14000506A` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000506D` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x14000506F` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005072` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x140005074` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005077` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x140005079` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000507C` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x14000507E` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005081` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x140005083` `SUB EAX,0x1f35`

```text
CF = INT_LESS(EAX, 0x1F35:4)
OF = INT_SBORROW(EAX, 0x1F35:4)
EAX = INT_SUB(EAX, 0x1F35:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005088` `JZ 0x140005053`

```text
CBRANCH(ram[0x140005053]:8, ZF)
```

### `0x14000508A` `CMP EAX,0x1`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x1:4)
OF = INT_SBORROW(unique_78B00:4, 0x1:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x1:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000508D` `JNZ 0x140005055`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005055]:8, unique_24F00:1)
```

### `0x14000508F` `AND EDX,0x8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_AND(EDX, 0x8:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005092` `JMP 0x140005055`

```text
BRANCH(ram[0x140005055]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_4`<br>Parameter `param_6`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_4178` |
| Parameter `param_5` | `PdbSimplePointer_10` |
| Parameter `param_1`<br>Parameter `param_2` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140005004/FUN_140005004.h"
#include "types/builtins.h"

namespace acrt {

int4 __cdecl MultiByteToWideChar(uint4 param_1, uint4 param_2, int1* param_3, int4 param_4, wchar_t* param_5, int4 param_6)

{
  int4 iVar1;
  bool bVar2;

  if (param_1 < 0xdead) {
    if (param_1 != 0xdeac) {
      if (param_1 < 0xc434) {
        if ((((param_1 != 0xc433) && (param_1 != 0x2a)) && (param_1 != 0xc42c)) &&
           ((param_1 != 0xc42d && (param_1 != 0xc42e)))) {
          bVar2 = param_1 == 0xc431;
code_r0x000140005051:
          if (!bVar2) goto code_r0x000140005055;
        }
      }
      else if (param_1 != 0xc435) {
        if (param_1 == 0xd698) goto code_r0x00014000508f;
        if (param_1 != 0xdeaa) {
          bVar2 = param_1 == 0xdeab;
          goto code_r0x000140005051;
        }
      }
    }
  }
  else if ((((param_1 != 0xdead) && (param_1 != 0xdeae)) && (param_1 != 0xdeaf)) &&
          (((param_1 != 0xdeb0 && (param_1 != 0xdeb1)) &&
           ((param_1 != 0xdeb2 && ((param_1 != 0xdeb3 && (param_1 != 65000)))))))) {
    if (param_1 != 0xfde9) goto code_r0x000140005055;
code_r0x00014000508f:
    param_2 = param_2 & 8;
    goto code_r0x000140005055;
  }
  param_2 = 0;
code_r0x000140005055:
  iVar1 = ::MultiByteToWideChar(param_1,param_2,param_3,param_4,param_5,param_6);
  return iVar1;
}
} // namespace acrt
```
