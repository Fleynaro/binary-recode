# Function `_msize_base` at `0x140005C50`

## Function information

- **Entry address:** `0x140005C50`
- **Name:** `_msize_base`
- **Namespace:** `Global`
- **Signature:** `uint8 __cdecl _msize_base(void_t* param_1)`
- **Body ranges:** `0x140005C50-0x140005C88`
- **Body address count:** `57`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_invalid_parameter_noinfo.md](_invalid_parameter_noinfo.md) — `_invalid_parameter_noinfo` at `0x140002A3C`
- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`

### Calling functions

- [_recalloc_base.md](_recalloc_base.md) — `_recalloc_base` at `0x140005AA0`
- [_msize.md](_msize.md) — `_msize` at `0x140005C90`

</details>

## Low p-code

- **Original instructions:** `14`
- **P-code instructions (operations):** `71`

<details>
<summary>Expand low p-code</summary>

### `0x140005C50` `SUB RSP,0x28`

```text
CF = INT_LESS(RSP, 0x28:8)
OF = INT_SBORROW(RSP, 0x28:8)
RSP = INT_SUB(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005C54` `TEST RCX,RCX`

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

### `0x140005C57` `JNZ 0x140005c72`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005C72]:8, unique_24F00:1)
```

### `0x140005C59` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005C5E:8)
CALL(ram[0x140002BBC]:8)
```

### `0x140005C5E` `MOV dword ptr [RAX],0x16`

```text
unique_D400:4 = COPY(0x16:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x140005C64` `CALL 0x140002a3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005C69:8)
CALL(ram[0x140002A3C]:8)
```

### `0x140005C69` `OR RAX,-0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_OR(RAX, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005C6D` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005C71` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140005C72` `MOV R8,RCX`

```text
R8 = COPY(RCX)
```

### `0x140005C75` `XOR EDX,EDX`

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

### `0x140005C77` `MOV RCX,qword ptr [0x140019af8]`

```text
RCX = COPY(ram[0x140019AF8]:8)
```

### `0x140005C7E` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005C82` `JMP qword ptr [0x14000e148]`

```text
BRANCHIND(ram[0x14000E148]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbVoidPointer` |
| Return type | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140005C50/FUN_140005C50.h"
#include "types/builtins.h"
#include "functions/FUN_140002A3C/FUN_140002A3C.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "globals/data/acrt/default.h"


uint8 __cdecl _msize_base(void_t* param_1) noexcept

{
  int4* piVar1;
  uint8 uVar2;

  if (param_1 == 0) {
    piVar1 = _errno();
    *piVar1 = 0x16;
    _invalid_parameter_noinfo();
    return 0xffffffffffffffff;
  }
  uVar2 = HeapSize(acrt::heap,0,param_1);
  return uVar2;
}
```
