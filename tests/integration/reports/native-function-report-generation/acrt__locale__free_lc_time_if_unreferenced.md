# Function `acrt::locale::free_lc_time_if_unreferenced` at `0x140003994`

## Function information

- **Entry address:** `0x140003994`
- **Name:** `acrt::locale::free_lc_time_if_unreferenced`
- **Namespace:** `acrt::locale`
- **Signature:** `void_t __cdecl free_lc_time_if_unreferenced(::crt::lc_time_data* param_1)`
- **Body ranges:** `0x140003994-0x1400039CA`
- **Body address count:** `55`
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
- [acrt__locale__free_time.md](acrt__locale__free_time.md) — `free_time` at `0x140004CCC`

### Calling functions

- [acrt__free_locale.md](acrt__free_locale.md) — `acrt::free_locale` at `0x1400037F4`

</details>

## Low p-code

- **Original instructions:** `18`
- **P-code instructions (operations):** `73`

<details>
<summary>Expand low p-code</summary>

### `0x140003994` `TEST RCX,RCX`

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

### `0x140003997` `JZ 0x1400039ca`

```text
CBRANCH(ram[0x1400039CA]:8, ZF)
```

### `0x140003999` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000399A` `SUB RSP,0x20`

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

### `0x14000399E` `LEA RAX,[0x14000e5a0]`

```text
RAX = COPY(0x14000E5A0:8)
```

### `0x1400039A5` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x1400039A8` `CMP RCX,RAX`

```text
unique_7A900:8 = COPY(RAX)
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

### `0x1400039AB` `JZ 0x1400039c5`

```text
CBRANCH(ram[0x1400039C5]:8, ZF)
```

### `0x1400039AD` `MOV EAX,dword ptr [RCX + 0x15c]`

```text
unique_9100:8 = INT_ADD(RCX, 0x15C:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400039B3` `NOP`

```text
<instruction has no p-code operations>
```

### `0x1400039B4` `TEST EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400039B6` `JNZ 0x1400039c5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400039C5]:8, unique_24F00:1)
```

### `0x1400039B8` `CALL 0x140004ccc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400039BD:8)
CALL(ram[0x140004CCC]:8)
```

### `0x1400039BD` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x1400039C0` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400039C5:8)
CALL(ram[0x140002C00]:8)
```

### `0x1400039C5` `ADD RSP,0x20`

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

### `0x1400039C9` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x1400039CA` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4665` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140003994/FUN_140003994.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_140004CCC/FUN_140004CCC.h"

namespace acrt {
namespace locale {

void_t __cdecl free_lc_time_if_unreferenced(::crt::lc_time_data* param_1)

{
  if (((param_1 != 0) && (param_1 != (crt::lc_time_data*)0x14000e5a0)) && (param_1->refcount == 0))
  {
    acrt::locale::free_time(param_1);
    _free_base(param_1);
  }
  return;
}
} // namespace locale
} // namespace acrt
```
