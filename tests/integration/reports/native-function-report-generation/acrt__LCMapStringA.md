# Function `acrt::LCMapStringA` at `0x1400058F8`

## Function information

- **Entry address:** `0x1400058F8`
- **Name:** `acrt::LCMapStringA`
- **Namespace:** `acrt`
- **Signature:** `int4 __cdecl LCMapStringA(::crt::locale::pointers* param_1, wchar_t* param_2, uint4 param_3, int1* param_4, int4 param_5, int1* param_6, int4 param_7, int4 param_8, int4 param_9)`
- **Body ranges:** `0x1400058F8-0x14000598D`
- **Body address count:** `150`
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

- [_LocaleUpdate___LocaleUpdate.md](_LocaleUpdate___LocaleUpdate.md) — `_LocaleUpdate` at `0x140004108`
- [acrt__LCMapStringA_stat.md](acrt__LCMapStringA_stat.md) — `acrt::LCMapStringA_stat` at `0x1400055C4`

### Calling functions

- [setSBUpLow.md](setSBUpLow.md) — `setSBUpLow` at `0x1400042BC`

</details>

## Low p-code

- **Original instructions:** `35`
- **P-code instructions (operations):** `118`

<details>
<summary>Expand low p-code</summary>

### `0x1400058F8` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400058FD` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005902` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005903` `SUB RSP,0x70`

```text
CF = INT_LESS(RSP, 0x70:8)
OF = INT_SBORROW(RSP, 0x70:8)
RSP = INT_SUB(RSP, 0x70:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005907` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x14000590A` `MOV RBX,R9`

```text
RBX = COPY(R9)
```

### `0x14000590D` `MOV RDX,RCX`

```text
RDX = COPY(RCX)
```

### `0x140005910` `MOV EDI,R8D`

```text
EDI = COPY(R8D)
RDI = INT_ZEXT(EDI)
```

### `0x140005913` `LEA RCX,[RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140005918` `CALL 0x140004108`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000591D:8)
CALL(ram[0x140004108]:8)
```

### `0x14000591D` `MOV EAX,dword ptr [RSP + 0xc0]`

```text
unique_A600:8 = INT_ADD(0xC0:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005924` `LEA RCX,[RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140005929` `MOV dword ptr [RSP + 0x40],EAX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000592D` `MOV R9,RBX`

```text
R9 = COPY(RBX)
```

### `0x140005930` `MOV EAX,dword ptr [RSP + 0xb8]`

```text
unique_A600:8 = INT_ADD(0xB8:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005937` `MOV R8D,EDI`

```text
R8D = COPY(EDI)
R8 = INT_ZEXT(R8D)
```

### `0x14000593A` `MOV dword ptr [RSP + 0x38],EAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000593E` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x140005941` `MOV EAX,dword ptr [RSP + 0xb0]`

```text
unique_A600:8 = INT_ADD(0xB0:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005948` `MOV dword ptr [RSP + 0x30],EAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000594C` `MOV RAX,qword ptr [RSP + 0xa8]`

```text
unique_A600:8 = INT_ADD(0xA8:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RAX = COPY(unique_23E00:8)
```

### `0x140005954` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005959` `MOV EAX,dword ptr [RSP + 0xa0]`

```text
unique_A600:8 = INT_ADD(0xA0:8, RSP)
unique_23D00:4 = LOAD(ram, unique_A600:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005960` `MOV dword ptr [RSP + 0x20],EAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140005964` `CALL 0x1400055c4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005969:8)
CALL(ram[0x1400055C4]:8)
```

### `0x140005969` `CMP byte ptr [RSP + 0x68],0x0`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23B00:1 = LOAD(ram, unique_9D00:8)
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

### `0x14000596E` `JZ 0x14000597c`

```text
CBRANCH(ram[0x14000597C]:8, ZF)
```

### `0x140005970` `MOV RCX,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140005975` `AND dword ptr [RCX + 0x3a8],0xfffffffd`

```text
unique_9100:8 = INT_ADD(RCX, 0x3A8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_D400:4 = INT_AND(unique_D400:4, 0xFFFFFFFD:4)
STORE(ram, unique_9100:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000597C` `LEA R11,[RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
R11 = COPY(unique_9D00:8)
```

### `0x140005981` `MOV RBX,qword ptr [R11 + 0x10]`

```text
unique_8F00:8 = INT_ADD(R11, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140005985` `MOV RSI,qword ptr [R11 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R11, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140005989` `MOV RSP,R11`

```text
RSP = COPY(R11)
```

### `0x14000598C` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000598D` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_5`<br>Parameter `param_7`<br>Parameter `param_8`<br>Parameter `param_9`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_4` | `PdbFunctionType_4178` |
| Parameter `param_2` | `PdbFunctionType_4254` |
| Parameter `param_1` | `PdbFunctionType_4466` |
| Parameter `param_6` | `PdbSimplePointer_9` |
| Parameter `param_3` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_1400058F8/FUN_1400058F8.h"
#include "types/builtins.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140004108/FUN_140004108.h"
#include "functions/FUN_1400055C4/FUN_1400055C4.h"

namespace acrt {

int4 __cdecl LCMapStringA(::crt::locale::pointers* param_1, wchar_t* param_2, uint4 param_3, int1* param_4, int4 param_5, int1* param_6, int4 param_7, int4 param_8, int4 param_9)

{
  int4 iVar1;
  _LocaleUpdate_ _Stack_28;

  LocaleUpdate_ns::_LocaleUpdate(&_Stack_28,param_1);
  iVar1 = acrt::LCMapStringA_stat(&_Stack_28._locale_pointers,param_2,param_3,param_4,param_5,param_6,
                            param_7,param_8,param_9);
  if (_Stack_28._updated != false) {
    (_Stack_28._ptd)->_own_locale = (_Stack_28._ptd)->_own_locale & 0xfffffffd;
  }
  return iVar1;
}
} // namespace acrt
```
