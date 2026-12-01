# Function `_fileno` at `0x14000BA30`

## Function information

- **Entry address:** `0x14000BA30`
- **Name:** `_fileno`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _fileno(::_iobuf* param_1)`
- **Body ranges:** `0x14000BA30-0x14000BA56`
- **Body address count:** `39`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_invalid_parameter_noinfo.md](_invalid_parameter_noinfo.md) — `_invalid_parameter_noinfo` at `0x140002A3C`
- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`

### Calling functions

- [acrt__stdio__flush_nolock.md](acrt__stdio__flush_nolock.md) — `flush_nolock` at `0x14000BE9C`
- [_fflush_nolock.md](_fflush_nolock.md) — `_fflush_nolock` at `0x14000BF28`
- [_fclose_nolock_internal.md](_fclose_nolock_internal.md) — `_fclose_nolock_internal` at `0x14000C2AC`

</details>

## Low p-code

- **Original instructions:** `12`
- **P-code instructions (operations):** `55`

<details>
<summary>Expand low p-code</summary>

### `0x14000BA30` `SUB RSP,0x28`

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

### `0x14000BA34` `TEST RCX,RCX`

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

### `0x14000BA37` `JNZ 0x14000ba4e`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BA4E]:8, unique_24F00:1)
```

### `0x14000BA39` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BA3E:8)
CALL(ram[0x140002BBC]:8)
```

### `0x14000BA3E` `MOV dword ptr [RAX],0x16`

```text
unique_D400:4 = COPY(0x16:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x14000BA44` `CALL 0x140002a3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BA49:8)
CALL(ram[0x140002A3C]:8)
```

### `0x14000BA49` `OR EAX,0xffffffff`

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

### `0x14000BA4C` `JMP 0x14000ba52`

```text
BRANCH(ram[0x14000BA52]:8)
```

### `0x14000BA4E` `MOV EAX,dword ptr [RCX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000BA51` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000BA52` `ADD RSP,0x28`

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

### `0x14000BA56` `RET`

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
| Parameter `param_1` | `PdbFunctionType_11068` |

## Decompiled C

```c
#include "functions/FUN_14000BA30/FUN_14000BA30.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140002A3C/FUN_140002A3C.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"


int4 __cdecl _fileno(::_iobuf* param_1)

{
  int4 iVar1;
  int4* piVar2;

  if (param_1 == 0) {
    piVar2 = _errno();
    *piVar2 = 0x16;
    _invalid_parameter_noinfo();
    iVar1 = -1;
  }
  else {
    iVar1 = *(int4 *)&param_1[3]._Placeholder;
  }
  return iVar1;
}
```
