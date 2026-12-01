# Function `__doserrno` at `0x140002B98`

## Function information

- **Entry address:** `0x140002B98`
- **Name:** `__doserrno`
- **Namespace:** `Global`
- **Signature:** `uint4* __cdecl __doserrno(void)`
- **Body ranges:** `0x140002B98-0x140002BBA`
- **Body address count:** `35`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__getptd_noexit.md](acrt__getptd_noexit.md) — `getptd_noexit` at `0x140002F88`

### Calling functions

- [_free_osfhnd.md](_free_osfhnd.md) — `_free_osfhnd` at `0x14000C0F8`
- [_get_osfhandle.md](_get_osfhandle.md) — `_get_osfhandle` at `0x14000C1B4`
- [crt__seh_guarded_call_int__operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___la__97DFA68C2D0A1A84.md](crt__seh_guarded_call_int__operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___la__97DFA68C2D0A1A84.md) — `operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__` at `0x14000C3EC`

</details>

## Low p-code

- **Original instructions:** `9`
- **P-code instructions (operations):** `48`

<details>
<summary>Expand low p-code</summary>

### `0x140002B98` `SUB RSP,0x28`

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

### `0x140002B9C` `CALL 0x140002f88`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002BA1:8)
CALL(ram[0x140002F88]:8)
```

### `0x140002BA1` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x140002BA4` `LEA RDX,[0x140019064]`

```text
RDX = COPY(0x140019064:8)
```

### `0x140002BAB` `ADD RAX,0x24`

```text
CF = INT_CARRY(RAX, 0x24:8)
OF = INT_SCARRY(RAX, 0x24:8)
RAX = INT_ADD(RAX, 0x24:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002BAF` `TEST RCX,RCX`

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

### `0x140002BB2` `CMOVZ RAX,RDX`

```text
unique_77200:8 = COPY(RDX)
unique_77300:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002BB6]:8, unique_77300:1)
RAX = COPY(unique_77200:8)
```

### `0x140002BB6` `ADD RSP,0x28`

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

### `0x140002BBA` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbSimplePointer_5` |

## Decompiled C

```c
#include "functions/FUN_140002B98/FUN_140002B98.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "functions/FUN_140002F88/FUN_140002F88.h"
#include "globals/data/_global/default.h"


uint4* __cdecl __doserrno(void)

{
  acrt::ptd* paVar1;
  uint4 *puVar2;

  paVar1 = acrt::getptd_noexit();
  puVar2 = &paVar1->_tdoserrno;
  if (paVar1 == 0) {
    puVar2 = (uint4 *)0x140019064;
  }
  return puVar2;
}
```
