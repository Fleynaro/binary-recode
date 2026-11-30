# Function `crt::mbstring::__mbrtowc_utf8` at `0x14000B830`

## Function information

- **Entry address:** `0x14000B830`
- **Name:** `crt::mbstring::__mbrtowc_utf8`
- **Namespace:** `crt::mbstring`
- **Signature:** `uint8 __cdecl __mbrtowc_utf8(wchar_t* param_1, int1* param_2, uint8 param_3, ::_Mbstatet* param_4, ::crt::cached_ptd_host_* param_5)`
- **Body ranges:** `0x14000B830-0x14000B876`
- **Body address count:** `71`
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

- [crt__mbstring____mbrtoc32_utf8.md](crt__mbstring____mbrtoc32_utf8.md) — `crt::mbstring::__mbrtoc32_utf8` at `0x14000B670`

### Calling functions

- [_mbtowc_internal.md](_mbtowc_internal.md) — `_mbtowc_internal` at `0x14000B4C0`

</details>

## Low p-code

- **Original instructions:** `20`
- **P-code instructions (operations):** `97`

<details>
<summary>Expand low p-code</summary>

### `0x14000B830` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B832` `SUB RSP,0x40`

```text
CF = INT_LESS(RSP, 0x40:8)
OF = INT_SBORROW(RSP, 0x40:8)
RSP = INT_SUB(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B836` `MOV RAX,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000B83B` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000B83E` `AND dword ptr [RSP + 0x30],0x0`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_9D00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B843` `LEA RCX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x14000B848` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000B84D` `CALL 0x14000b670`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B852:8)
CALL(ram[0x14000B670]:8)
```

### `0x14000B852` `CMP RAX,0x4`

```text
unique_78E00:8 = COPY(RAX)
CF = INT_LESS(unique_78E00:8, 0x4:8)
OF = INT_SBORROW(unique_78E00:8, 0x4:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x4:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B856` `JA 0x14000b871`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000B871]:8, unique_25400:1)
```

### `0x14000B858` `MOV ECX,dword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000B85C` `CMP ECX,0xffff`

```text
unique_78200:4 = COPY(ECX)
CF = INT_LESS(unique_78200:4, 0xFFFF:4)
OF = INT_SBORROW(unique_78200:4, 0xFFFF:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xFFFF:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B862` `JBE 0x14000b869`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000B869]:8, unique_25100:1)
```

### `0x14000B864` `MOV ECX,0xfffd`

```text
RCX = COPY(0xFFFD:8)
```

### `0x14000B869` `TEST RBX,RBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RBX, RBX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B86C` `JZ 0x14000b871`

```text
CBRANCH(ram[0x14000B871]:8, ZF)
```

### `0x14000B86E` `MOV word ptr [RBX],CX`

```text
unique_D300:2 = COPY(CX)
STORE(ram, RBX, unique_D300:2)
```

### `0x14000B871` `ADD RSP,0x40`

```text
CF = INT_CARRY(RSP, 0x40:8)
OF = INT_SCARRY(RSP, 0x40:8)
RSP = INT_ADD(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B875` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000B876` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_4` | `PdbFunctionType_10892` |
| Parameter `param_2` | `PdbFunctionType_4178` |
| Parameter `param_5` | `PdbFunctionType_4266` |
| Parameter `param_1` | `PdbSimplePointer_10` |
| Parameter `param_3`<br>Return type | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_14000B830/FUN_14000B830.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_14000B670/FUN_14000B670.h"

namespace crt {
namespace mbstring {

uint8 __cdecl __mbrtowc_utf8(wchar_t* param_1, int1* param_2, uint8 param_3, ::_Mbstatet* param_4, ::crt::cached_ptd_host_* param_5)

{
  uint8 uVar1;
  char32_t local_18 [4];

  local_18[0] = 0;
  uVar1 = crt::mbstring::__mbrtoc32_utf8(local_18,param_2,param_3,param_4,param_5);
  if (uVar1 < 5) {
    if (0xffff < local_18[0]) {
      local_18[0] = 0xfffd;
    }
    if (param_1 != 0) {
      *param_1 = (wchar_t)local_18[0];
    }
  }
  return uVar1;
}
} // namespace mbstring
} // namespace crt
```
