# Function `_errno` at `0x140002BBC`

## Function information

- **Entry address:** `0x140002BBC`
- **Name:** `_errno`
- **Namespace:** `Global`
- **Signature:** `int4* __cdecl _errno(void)`
- **Body ranges:** `0x140002BBC-0x140002BDE`
- **Body address count:** `35`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `18`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__getptd_noexit.md](acrt__getptd_noexit.md) — `getptd_noexit` at `0x140002F88`

### Calling functions

- [qsort.md](qsort.md) — `qsort` at `0x1400022B0`
- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [raise.md](raise.md) — `raise` at `0x14000348C`
- [_calloc_base.md](_calloc_base.md) — `_calloc_base` at `0x1400036F0`
- [crt__seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___l__8E919DACE4C44628.md](crt__seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___l__8E919DACE4C44628.md) — `operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__` at `0x140003F38`
- [setmbcp_internal.md](setmbcp_internal.md) — `setmbcp_internal_` at `0x1400044B4`
- [_malloc_base.md](_malloc_base.md) — `_malloc_base` at `0x140004DE0`
- [_set_new_mode.md](_set_new_mode.md) — `_set_new_mode` at `0x1400054F0`
- [_recalloc_base.md](_recalloc_base.md) — `_recalloc_base` at `0x140005AA0`
- [_msize_base.md](_msize_base.md) — `_msize_base` at `0x140005C50`
- [_realloc_base.md](_realloc_base.md) — `_realloc_base` at `0x140005CA0`
- [strcpy_s.md](strcpy_s.md) — `strcpy_s` at `0x14000B440`
- [_fileno.md](_fileno.md) — `_fileno` at `0x14000BA30`
- [_isatty.md](_isatty.md) — `_isatty` at `0x14000C048`
- [_free_osfhnd.md](_free_osfhnd.md) — `_free_osfhnd` at `0x14000C0F8`
- [_get_osfhandle.md](_get_osfhandle.md) — `_get_osfhandle` at `0x14000C1B4`
- [crt__seh_guarded_call_int__operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___la__97DFA68C2D0A1A84.md](crt__seh_guarded_call_int__operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___la__97DFA68C2D0A1A84.md) — `operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__` at `0x14000C3EC`
- [_commit.md](_commit.md) — `_commit_` at `0x14000C478`

</details>

## Low p-code

- **Original instructions:** `9`
- **P-code instructions (operations):** `48`

<details>
<summary>Expand low p-code</summary>

### `0x140002BBC` `SUB RSP,0x28`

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

### `0x140002BC0` `CALL 0x140002f88`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002BC5:8)
CALL(ram[0x140002F88]:8)
```

### `0x140002BC5` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x140002BC8` `LEA RDX,[0x140019060]`

```text
RDX = COPY(0x140019060:8)
```

### `0x140002BCF` `ADD RAX,0x20`

```text
CF = INT_CARRY(RAX, 0x20:8)
OF = INT_SCARRY(RAX, 0x20:8)
RAX = INT_ADD(RAX, 0x20:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002BD3` `TEST RCX,RCX`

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

### `0x140002BD6` `CMOVZ RAX,RDX`

```text
unique_77200:8 = COPY(RDX)
unique_77300:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002BDA]:8, unique_77300:1)
RAX = COPY(unique_77200:8)
```

### `0x140002BDA` `ADD RSP,0x28`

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

### `0x140002BDE` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbSimplePointer_11` |

## Decompiled C

```c
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "functions/FUN_140002F88/FUN_140002F88.h"
#include "globals/data/_global/default.h"


int4* __cdecl _errno(void)

{
  acrt::ptd* paVar1;
  int4 *piVar2;

  paVar1 = acrt::getptd_noexit();
  piVar2 = &paVar1->_terrno;
  if (paVar1 == 0) {
    piVar2 = (int4 *)0x140019060;
  }
  return piVar2;
}
```
