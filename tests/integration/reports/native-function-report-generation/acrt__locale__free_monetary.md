# Function `acrt::locale::free_monetary` at `0x140004B20`

## Function information

- **Entry address:** `0x140004B20`
- **Name:** `acrt::locale::free_monetary`
- **Namespace:** `acrt::locale`
- **Signature:** `void_t __cdecl free_monetary(::lconv* param_1)`
- **Body ranges:** `0x140004B20-0x140004C29`
- **Body address count:** `266`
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

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`

### Calling functions

- [acrt__free_locale.md](acrt__free_locale.md) — `free_locale` at `0x1400037F4`

</details>

## Low p-code

- **Original instructions:** `60`
- **P-code instructions (operations):** `260`

<details>
<summary>Expand low p-code</summary>

### `0x140004B20` `TEST RCX,RCX`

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

### `0x140004B23` `JZ 0x140004c29`

```text
CBRANCH(ram[0x140004C29]:8, ZF)
```

### `0x140004B29` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004B2A` `SUB RSP,0x20`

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

### `0x140004B2E` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140004B31` `MOV RCX,qword ptr [RCX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004B35` `CMP RCX,qword ptr [0x140019738]`

```text
unique_7A900:8 = COPY(ram[0x140019738]:8)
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

### `0x140004B3C` `JZ 0x140004b43`

```text
CBRANCH(ram[0x140004B43]:8, ZF)
```

### `0x140004B3E` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004B43:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004B43` `MOV RCX,qword ptr [RBX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004B47` `CMP RCX,qword ptr [0x140019740]`

```text
unique_7A900:8 = COPY(ram[0x140019740]:8)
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

### `0x140004B4E` `JZ 0x140004b55`

```text
CBRANCH(ram[0x140004B55]:8, ZF)
```

### `0x140004B50` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004B55:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004B55` `MOV RCX,qword ptr [RBX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004B59` `CMP RCX,qword ptr [0x140019748]`

```text
unique_7A900:8 = COPY(ram[0x140019748]:8)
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

### `0x140004B60` `JZ 0x140004b67`

```text
CBRANCH(ram[0x140004B67]:8, ZF)
```

### `0x140004B62` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004B67:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004B67` `MOV RCX,qword ptr [RBX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004B6B` `CMP RCX,qword ptr [0x140019750]`

```text
unique_7A900:8 = COPY(ram[0x140019750]:8)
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

### `0x140004B72` `JZ 0x140004b79`

```text
CBRANCH(ram[0x140004B79]:8, ZF)
```

### `0x140004B74` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004B79:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004B79` `MOV RCX,qword ptr [RBX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004B7D` `CMP RCX,qword ptr [0x140019758]`

```text
unique_7A900:8 = COPY(ram[0x140019758]:8)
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

### `0x140004B84` `JZ 0x140004b8b`

```text
CBRANCH(ram[0x140004B8B]:8, ZF)
```

### `0x140004B86` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004B8B:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004B8B` `MOV RCX,qword ptr [RBX + 0x40]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004B8F` `CMP RCX,qword ptr [0x140019760]`

```text
unique_7A900:8 = COPY(ram[0x140019760]:8)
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

### `0x140004B96` `JZ 0x140004b9d`

```text
CBRANCH(ram[0x140004B9D]:8, ZF)
```

### `0x140004B98` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004B9D:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004B9D` `MOV RCX,qword ptr [RBX + 0x48]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x48:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004BA1` `CMP RCX,qword ptr [0x140019768]`

```text
unique_7A900:8 = COPY(ram[0x140019768]:8)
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

### `0x140004BA8` `JZ 0x140004baf`

```text
CBRANCH(ram[0x140004BAF]:8, ZF)
```

### `0x140004BAA` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004BAF:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004BAF` `MOV RCX,qword ptr [RBX + 0x68]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x68:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004BB3` `CMP RCX,qword ptr [0x140019788]`

```text
unique_7A900:8 = COPY(ram[0x140019788]:8)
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

### `0x140004BBA` `JZ 0x140004bc1`

```text
CBRANCH(ram[0x140004BC1]:8, ZF)
```

### `0x140004BBC` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004BC1:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004BC1` `MOV RCX,qword ptr [RBX + 0x70]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x70:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004BC5` `CMP RCX,qword ptr [0x140019790]`

```text
unique_7A900:8 = COPY(ram[0x140019790]:8)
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

### `0x140004BCC` `JZ 0x140004bd3`

```text
CBRANCH(ram[0x140004BD3]:8, ZF)
```

### `0x140004BCE` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004BD3:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004BD3` `MOV RCX,qword ptr [RBX + 0x78]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x78:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004BD7` `CMP RCX,qword ptr [0x140019798]`

```text
unique_7A900:8 = COPY(ram[0x140019798]:8)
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

### `0x140004BDE` `JZ 0x140004be5`

```text
CBRANCH(ram[0x140004BE5]:8, ZF)
```

### `0x140004BE0` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004BE5:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004BE5` `MOV RCX,qword ptr [RBX + 0x80]`

```text
unique_9100:8 = INT_ADD(RBX, 0x80:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004BEC` `CMP RCX,qword ptr [0x1400197a0]`

```text
unique_7A900:8 = COPY(ram[0x1400197A0]:8)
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

### `0x140004BF3` `JZ 0x140004bfa`

```text
CBRANCH(ram[0x140004BFA]:8, ZF)
```

### `0x140004BF5` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004BFA:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004BFA` `MOV RCX,qword ptr [RBX + 0x88]`

```text
unique_9100:8 = INT_ADD(RBX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004C01` `CMP RCX,qword ptr [0x1400197a8]`

```text
unique_7A900:8 = COPY(ram[0x1400197A8]:8)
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

### `0x140004C08` `JZ 0x140004c0f`

```text
CBRANCH(ram[0x140004C0F]:8, ZF)
```

### `0x140004C0A` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004C0F:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004C0F` `MOV RCX,qword ptr [RBX + 0x90]`

```text
unique_9100:8 = INT_ADD(RBX, 0x90:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004C16` `CMP RCX,qword ptr [0x1400197b0]`

```text
unique_7A900:8 = COPY(ram[0x1400197B0]:8)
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

### `0x140004C1D` `JZ 0x140004c24`

```text
CBRANCH(ram[0x140004C24]:8, ZF)
```

### `0x140004C1F` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004C24:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004C24` `ADD RSP,0x20`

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

### `0x140004C28` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140004C29` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4661` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140004B20/FUN_140004B20.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"

namespace acrt {
namespace locale {

void_t __cdecl free_monetary(::lconv* param_1)

{
  if (param_1 != 0) {
    if (param_1->int_curr_symbol != lconv_c.int_curr_symbol) {
      _free_base(param_1->int_curr_symbol);
    }
    if (param_1->currency_symbol != lconv_c.currency_symbol) {
      _free_base(param_1->currency_symbol);
    }
    if (param_1->mon_decimal_point != lconv_c.mon_decimal_point) {
      _free_base(param_1->mon_decimal_point);
    }
    if (param_1->mon_thousands_sep != lconv_c.mon_thousands_sep) {
      _free_base(param_1->mon_thousands_sep);
    }
    if (param_1->mon_grouping != lconv_c.mon_grouping) {
      _free_base(param_1->mon_grouping);
    }
    if (param_1->positive_sign != lconv_c.positive_sign) {
      _free_base(param_1->positive_sign);
    }
    if (param_1->negative_sign != lconv_c.negative_sign) {
      _free_base(param_1->negative_sign);
    }
    if (param_1->_W_int_curr_symbol != lconv_c._W_int_curr_symbol) {
      _free_base(param_1->_W_int_curr_symbol);
    }
    if (param_1->_W_currency_symbol != lconv_c._W_currency_symbol) {
      _free_base(param_1->_W_currency_symbol);
    }
    if (param_1->_W_mon_decimal_point != lconv_c._W_mon_decimal_point) {
      _free_base(param_1->_W_mon_decimal_point);
    }
    if (param_1->_W_mon_thousands_sep != lconv_c._W_mon_thousands_sep) {
      _free_base(param_1->_W_mon_thousands_sep);
    }
    if (param_1->_W_positive_sign != lconv_c._W_positive_sign) {
      _free_base(param_1->_W_positive_sign);
    }
    if (param_1->_W_negative_sign != lconv_c._W_negative_sign) {
      _free_base(param_1->_W_negative_sign);
    }
  }
  return;
}
} // namespace locale
} // namespace acrt
```
