# Function `acrt::locale::free_time` at `0x140004CCC`

## Function information

- **Entry address:** `0x140004CCC`
- **Name:** `acrt::locale::free_time`
- **Namespace:** `acrt::locale`
- **Signature:** `void_t __cdecl free_time(::crt::lc_time_data* param_1)`
- **Body ranges:** `0x140004CCC-0x140004DD3`
- **Body address count:** `264`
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

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [free_crt_array_internal.md](free_crt_array_internal.md) — `free_crt_array_internal` at `0x140004C98`

### Calling functions

- [acrt__locale__free_lc_time_if_unreferenced.md](acrt__locale__free_lc_time_if_unreferenced.md) — `free_lc_time_if_unreferenced` at `0x140003994`

</details>

## Low p-code

- **Original instructions:** `57`
- **P-code instructions (operations):** `167`

<details>
<summary>Expand low p-code</summary>

### `0x140004CCC` `TEST RCX,RCX`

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

### `0x140004CCF` `JZ 0x140004dd3`

```text
CBRANCH(ram[0x140004DD3]:8, ZF)
```

### `0x140004CD5` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140004CDA` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140004CDF` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004CE0` `SUB RSP,0x20`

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

### `0x140004CE4` `MOV EBP,0x7`

```text
RBP = COPY(0x7:8)
```

### `0x140004CE9` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140004CEC` `MOV EDX,EBP`

```text
EDX = COPY(EBP)
RDX = INT_ZEXT(EDX)
```

### `0x140004CEE` `CALL 0x140004c98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004CF3:8)
CALL(ram[0x140004C98]:8)
```

### `0x140004CF3` `LEA RCX,[RBX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x38:8)
RCX = COPY(unique_8F00:8)
```

### `0x140004CF7` `MOV EDX,EBP`

```text
EDX = COPY(EBP)
RDX = INT_ZEXT(EDX)
```

### `0x140004CF9` `CALL 0x140004c98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004CFE:8)
CALL(ram[0x140004C98]:8)
```

### `0x140004CFE` `LEA ESI,[RBP + 0x5]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x5:8)
ESI = SUBPIECE(unique_8F00:8, 0x0:4)
RSI = INT_ZEXT(ESI)
```

### `0x140004D01` `MOV EDX,ESI`

```text
EDX = COPY(ESI)
RDX = INT_ZEXT(EDX)
```

### `0x140004D03` `LEA RCX,[RBX + 0x70]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x70:8)
RCX = COPY(unique_8F00:8)
```

### `0x140004D07` `CALL 0x140004c98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004D0C:8)
CALL(ram[0x140004C98]:8)
```

### `0x140004D0C` `LEA RCX,[RBX + 0xd0]`

```text
unique_9100:8 = INT_ADD(RBX, 0xD0:8)
RCX = COPY(unique_9100:8)
```

### `0x140004D13` `MOV EDX,ESI`

```text
EDX = COPY(ESI)
RDX = INT_ZEXT(EDX)
```

### `0x140004D15` `CALL 0x140004c98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004D1A:8)
CALL(ram[0x140004C98]:8)
```

### `0x140004D1A` `LEA RCX,[RBX + 0x130]`

```text
unique_9100:8 = INT_ADD(RBX, 0x130:8)
RCX = COPY(unique_9100:8)
```

### `0x140004D21` `LEA EDX,[RBP + -0x5]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFFB:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x140004D24` `CALL 0x140004c98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004D29:8)
CALL(ram[0x140004C98]:8)
```

### `0x140004D29` `MOV RCX,qword ptr [RBX + 0x140]`

```text
unique_9100:8 = INT_ADD(RBX, 0x140:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004D30` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004D35:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004D35` `MOV RCX,qword ptr [RBX + 0x148]`

```text
unique_9100:8 = INT_ADD(RBX, 0x148:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004D3C` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004D41:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004D41` `MOV RCX,qword ptr [RBX + 0x150]`

```text
unique_9100:8 = INT_ADD(RBX, 0x150:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004D48` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004D4D:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004D4D` `LEA RCX,[RBX + 0x160]`

```text
unique_9100:8 = INT_ADD(RBX, 0x160:8)
RCX = COPY(unique_9100:8)
```

### `0x140004D54` `MOV EDX,EBP`

```text
EDX = COPY(EBP)
RDX = INT_ZEXT(EDX)
```

### `0x140004D56` `CALL 0x140004c98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004D5B:8)
CALL(ram[0x140004C98]:8)
```

### `0x140004D5B` `LEA RCX,[RBX + 0x198]`

```text
unique_9100:8 = INT_ADD(RBX, 0x198:8)
RCX = COPY(unique_9100:8)
```

### `0x140004D62` `MOV EDX,EBP`

```text
EDX = COPY(EBP)
RDX = INT_ZEXT(EDX)
```

### `0x140004D64` `CALL 0x140004c98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004D69:8)
CALL(ram[0x140004C98]:8)
```

### `0x140004D69` `LEA RCX,[RBX + 0x1d0]`

```text
unique_9100:8 = INT_ADD(RBX, 0x1D0:8)
RCX = COPY(unique_9100:8)
```

### `0x140004D70` `MOV EDX,ESI`

```text
EDX = COPY(ESI)
RDX = INT_ZEXT(EDX)
```

### `0x140004D72` `CALL 0x140004c98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004D77:8)
CALL(ram[0x140004C98]:8)
```

### `0x140004D77` `LEA RCX,[RBX + 0x230]`

```text
unique_9100:8 = INT_ADD(RBX, 0x230:8)
RCX = COPY(unique_9100:8)
```

### `0x140004D7E` `MOV EDX,ESI`

```text
EDX = COPY(ESI)
RDX = INT_ZEXT(EDX)
```

### `0x140004D80` `CALL 0x140004c98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004D85:8)
CALL(ram[0x140004C98]:8)
```

### `0x140004D85` `LEA RCX,[RBX + 0x290]`

```text
unique_9100:8 = INT_ADD(RBX, 0x290:8)
RCX = COPY(unique_9100:8)
```

### `0x140004D8C` `LEA EDX,[RBP + -0x5]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFFB:8)
EDX = SUBPIECE(unique_8F00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x140004D8F` `CALL 0x140004c98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004D94:8)
CALL(ram[0x140004C98]:8)
```

### `0x140004D94` `MOV RCX,qword ptr [RBX + 0x2a0]`

```text
unique_9100:8 = INT_ADD(RBX, 0x2A0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004D9B` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004DA0:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004DA0` `MOV RCX,qword ptr [RBX + 0x2a8]`

```text
unique_9100:8 = INT_ADD(RBX, 0x2A8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004DA7` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004DAC:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004DAC` `MOV RCX,qword ptr [RBX + 0x2b0]`

```text
unique_9100:8 = INT_ADD(RBX, 0x2B0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004DB3` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004DB8:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004DB8` `MOV RCX,qword ptr [RBX + 0x2b8]`

```text
unique_9100:8 = INT_ADD(RBX, 0x2B8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004DBF` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004DC4:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004DC4` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140004DC9` `MOV RBP,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140004DCE` `ADD RSP,0x20`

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

### `0x140004DD2` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x140004DD3` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_5875` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140004CCC/FUN_140004CCC.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_140004C98/FUN_140004C98.h"

namespace acrt {
namespace locale {

void_t __cdecl free_time(::crt::lc_time_data* param_1)

{
  if (param_1 != 0) {
    free_crt_array_internal(static_cast<void_t**>(static_cast<void *>(param_1->wday_abbr)),7);
    free_crt_array_internal(static_cast<void_t**>(static_cast<void *>(param_1->wday)),7);
    free_crt_array_internal(static_cast<void_t**>(static_cast<void *>(param_1->month_abbr)),0xc);
    free_crt_array_internal(static_cast<void_t**>(static_cast<void *>(param_1->month)),0xc);
    free_crt_array_internal(static_cast<void_t**>(static_cast<void *>(param_1->ampm)),2);
    _free_base(param_1->ww_sdatefmt);
    _free_base(param_1->ww_ldatefmt);
    _free_base(param_1->ww_timefmt);
    free_crt_array_internal(static_cast<void_t**>(static_cast<void *>(param_1->_W_wday_abbr)),7);
    free_crt_array_internal(static_cast<void_t**>(static_cast<void *>(param_1->_W_wday)),7);
    free_crt_array_internal(static_cast<void_t**>(static_cast<void *>(param_1->_W_month_abbr)),0xc);
    free_crt_array_internal(static_cast<void_t**>(static_cast<void *>(param_1->_W_month)),0xc);
    free_crt_array_internal(static_cast<void_t**>(static_cast<void *>(param_1->_W_ampm)),2);
    _free_base(param_1->_W_ww_sdatefmt);
    _free_base(param_1->_W_ww_ldatefmt);
    _free_base(param_1->_W_ww_timefmt);
    _free_base(param_1->_W_ww_locale_name);
  }
  return;
}
} // namespace locale
} // namespace acrt
```
