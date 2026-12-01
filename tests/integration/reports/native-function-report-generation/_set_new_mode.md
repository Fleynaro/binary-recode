# Function `_set_new_mode` at `0x1400054F0`

## Function information

- **Entry address:** `0x1400054F0`
- **Name:** `_set_new_mode`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _set_new_mode(int4 param_1)`
- **Body ranges:** `0x1400054F0-0x14000551A`
- **Body address count:** `43`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_invalid_parameter_noinfo.md](_invalid_parameter_noinfo.md) — `_invalid_parameter_noinfo` at `0x140002A3C`
- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `12`
- **P-code instructions (operations):** `59`

<details>
<summary>Expand low p-code</summary>

### `0x1400054F0` `SUB RSP,0x28`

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

### `0x1400054F4` `CMP ECX,0x1`

```text
unique_78B00:4 = COPY(ECX)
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

### `0x1400054F7` `JBE 0x14000550e`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000550E]:8, unique_25100:1)
```

### `0x1400054F9` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400054FE:8)
CALL(ram[0x140002BBC]:8)
```

### `0x1400054FE` `MOV dword ptr [RAX],0x16`

```text
unique_D400:4 = COPY(0x16:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x140005504` `CALL 0x140002a3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005509:8)
CALL(ram[0x140002A3C]:8)
```

### `0x140005509` `OR EAX,0xffffffff`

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

### `0x14000550C` `JMP 0x140005516`

```text
BRANCH(ram[0x140005516]:8)
```

### `0x14000550E` `XCHG dword ptr [0x140019eb8],ECX`

```text
CALLOTHER(0x11:4)
unique_19DB00:4 = COPY(ram[0x140019EB8]:4)
ram[0x140019EB8]:4 = COPY(ECX)
ECX = COPY(unique_19DB00:4)
CALLOTHER(0x12:4)
```

### `0x140005514` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x140005516` `ADD RSP,0x28`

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

### `0x14000551A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`int4`](types/int4.md) |

## Decompiled C

```c
#include "functions/FUN_1400054F0/FUN_1400054F0.h"
#include "types/builtins.h"
#include "functions/FUN_140002A3C/FUN_140002A3C.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "globals/data/acrt/default.h"


int4 __cdecl _set_new_mode(int4 param_1)

{
  int4 iVar1;
  int4* piVar2;
  int4 iVar3;

  if ((uint4)param_1 < 2) {
    LOCK();
    UNLOCK();
    iVar3 = param_1;
    iVar1 = acrt::global_new_mode;
  }
  else {
    piVar2 = _errno();
    *piVar2 = 0x16;
    _invalid_parameter_noinfo();
    iVar3 = acrt::global_new_mode;
    iVar1 = -1;
  }
  acrt::global_new_mode = iVar3;
  return iVar1;
}
```
