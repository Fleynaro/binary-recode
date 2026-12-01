# Function `acrt::locale::free_numeric` at `0x140004C2C`

## Function information

- **Entry address:** `0x140004C2C`
- **Name:** `acrt::locale::free_numeric`
- **Namespace:** `acrt::locale`
- **Signature:** `void_t __cdecl free_numeric(::lconv* param_1)`
- **Body ranges:** `0x140004C2C-0x140004C97`
- **Body address count:** `108`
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

- **Original instructions:** `28`
- **P-code instructions (operations):** `123`

<details>
<summary>Expand low p-code</summary>

### `0x140004C2C` `TEST RCX,RCX`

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

### `0x140004C2F` `JZ 0x140004c97`

```text
CBRANCH(ram[0x140004C97]:8, ZF)
```

### `0x140004C31` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140004C32` `SUB RSP,0x20`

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

### `0x140004C36` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140004C39` `MOV RCX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RCX = COPY(unique_23E00:8)
```

### `0x140004C3C` `CMP RCX,qword ptr [0x140019720]`

```text
unique_7A900:8 = COPY(ram[0x140019720]:8)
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

### `0x140004C43` `JZ 0x140004c4a`

```text
CBRANCH(ram[0x140004C4A]:8, ZF)
```

### `0x140004C45` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004C4A:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004C4A` `MOV RCX,qword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004C4E` `CMP RCX,qword ptr [0x140019728]`

```text
unique_7A900:8 = COPY(ram[0x140019728]:8)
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

### `0x140004C55` `JZ 0x140004c5c`

```text
CBRANCH(ram[0x140004C5C]:8, ZF)
```

### `0x140004C57` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004C5C:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004C5C` `MOV RCX,qword ptr [RBX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004C60` `CMP RCX,qword ptr [0x140019730]`

```text
unique_7A900:8 = COPY(ram[0x140019730]:8)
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

### `0x140004C67` `JZ 0x140004c6e`

```text
CBRANCH(ram[0x140004C6E]:8, ZF)
```

### `0x140004C69` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004C6E:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004C6E` `MOV RCX,qword ptr [RBX + 0x58]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x58:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004C72` `CMP RCX,qword ptr [0x140019778]`

```text
unique_7A900:8 = COPY(ram[0x140019778]:8)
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

### `0x140004C79` `JZ 0x140004c80`

```text
CBRANCH(ram[0x140004C80]:8, ZF)
```

### `0x140004C7B` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004C80:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004C80` `MOV RCX,qword ptr [RBX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x60:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140004C84` `CMP RCX,qword ptr [0x140019780]`

```text
unique_7A900:8 = COPY(ram[0x140019780]:8)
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

### `0x140004C8B` `JZ 0x140004c92`

```text
CBRANCH(ram[0x140004C92]:8, ZF)
```

### `0x140004C8D` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004C92:8)
CALL(ram[0x140002C00]:8)
```

### `0x140004C92` `ADD RSP,0x20`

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

### `0x140004C96` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140004C97` `RET`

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
#include "functions/FUN_140004C2C/FUN_140004C2C.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "globals/data/acrt/default.h"

namespace acrt {
namespace locale {

void_t __cdecl free_numeric(::lconv* param_1)

{
  if (param_1 != 0) {
    if (param_1->decimal_point != lconv_c.decimal_point) {
      _free_base(param_1->decimal_point);
    }
    if (param_1->thousands_sep != lconv_c.thousands_sep) {
      _free_base(param_1->thousands_sep);
    }
    if (param_1->grouping != lconv_c.grouping) {
      _free_base(param_1->grouping);
    }
    if (param_1->_W_decimal_point != lconv_c._W_decimal_point) {
      _free_base(param_1->_W_decimal_point);
    }
    if (param_1->_W_thousands_sep != lconv_c._W_thousands_sep) {
      _free_base(param_1->_W_thousands_sep);
    }
  }
  return;
}
} // namespace locale
} // namespace acrt
```
