# Function `_free_base` at `0x140002C00`

## Function information

- **Entry address:** `0x140002C00`
- **Name:** `_free_base`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _free_base(void_t* param_1)`
- **Body ranges:** `0x140002C00-0x140002C3B`
- **Body address count:** `60`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `20`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__errno_from_os_error.md](acrt__errno_from_os_error.md) — `acrt::errno_from_os_error` at `0x140002AA4`
- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`

### Calling functions

- [free.md](free.md) — `free` at `0x140002650`
- [internal_get_ptd_head_slow.md](internal_get_ptd_head_slow.md) — `internal_get_ptd_head_slow` at `0x140002E08`
- [acrt__free_locale.md](acrt__free_locale.md) — `free_locale` at `0x1400037F4`
- [acrt__locale__free_lc_time_if_unreferenced.md](acrt__locale__free_lc_time_if_unreferenced.md) — `free_lc_time_if_unreferenced` at `0x140003994`
- [crt__seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___l__8E919DACE4C44628.md](crt__seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___l__8E919DACE4C44628.md) — `operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__` at `0x140003F38`
- [setmbcp_internal.md](setmbcp_internal.md) — `setmbcp_internal_` at `0x1400044B4`
- [update_thread_multibyte_data_internal.md](update_thread_multibyte_data_internal.md) — `update_thread_multibyte_data_internal_` at `0x140004724`
- [acrt__locale__free_monetary.md](acrt__locale__free_monetary.md) — `free_monetary` at `0x140004B20`
- [acrt__locale__free_numeric.md](acrt__locale__free_numeric.md) — `free_numeric` at `0x140004C2C`
- [free_crt_array_internal.md](free_crt_array_internal.md) — `free_crt_array_internal` at `0x140004C98`
- [acrt__locale__free_time.md](acrt__locale__free_time.md) — `free_time` at `0x140004CCC`
- [acrt__GetStringTypeA.md](acrt__GetStringTypeA.md) — `GetStringTypeA` at `0x140004E74`
- [_lambda_f03950bc5685219e0bcd2087efbe011e__operator.md](_lambda_f03950bc5685219e0bcd2087efbe011e__operator.md) — `operator_` at `0x1400051F4`
- [acrt__LCMapStringA_stat.md](acrt__LCMapStringA_stat.md) — `LCMapStringA_stat` at `0x1400055C4`
- [_realloc_base.md](_realloc_base.md) — `_realloc_base` at `0x140005CA0`
- [acrt__initialize_stdio.md](acrt__initialize_stdio.md) — `initialize_stdio` at `0x14000BA58`
- [acrt__uninitialize_stdio.md](acrt__uninitialize_stdio.md) — `uninitialize_stdio` at `0x14000BB78`
- [_fcloseall.md](_fcloseall.md) — `_fcloseall` at `0x14000BC08`
- [acrt__stdio__free_buffer_nolock.md](acrt__stdio__free_buffer_nolock.md) — `free_buffer_nolock` at `0x14000C004`
- [_fclose_nolock_internal.md](_fclose_nolock_internal.md) — `_fclose_nolock_internal` at `0x14000C2AC`

</details>

## Low p-code

- **Original instructions:** `19`
- **P-code instructions (operations):** `81`

<details>
<summary>Expand low p-code</summary>

### `0x140002C00` `TEST RCX,RCX`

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

### `0x140002C03` `JZ 0x140002c3b`

```text
CBRANCH(ram[0x140002C3B]:8, ZF)
```

### `0x140002C05` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002C06` `SUB RSP,0x20`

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

### `0x140002C0A` `MOV R8,RCX`

```text
R8 = COPY(RCX)
```

### `0x140002C0D` `XOR EDX,EDX`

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

### `0x140002C0F` `MOV RCX,qword ptr [0x140019af8]`

```text
RCX = COPY(ram[0x140019AF8]:8)
```

### `0x140002C16` `CALL qword ptr [0x14000e090]`

```text
unique_75000:8 = COPY(ram[0x14000E090]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002C1C:8)
CALLIND(unique_75000:8)
```

### `0x140002C1C` `TEST EAX,EAX`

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

### `0x140002C1E` `JNZ 0x140002c36`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002C36]:8, unique_24F00:1)
```

### `0x140002C20` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002C26:8)
CALLIND(unique_75000:8)
```

### `0x140002C26` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x140002C28` `CALL 0x140002aa4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002C2D:8)
CALL(ram[0x140002AA4]:8)
```

### `0x140002C2D` `MOV EBX,EAX`

```text
EBX = COPY(EAX)
RBX = INT_ZEXT(EBX)
```

### `0x140002C2F` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002C34:8)
CALL(ram[0x140002BBC]:8)
```

### `0x140002C34` `MOV dword ptr [RAX],EBX`

```text
unique_D400:4 = COPY(EBX)
STORE(ram, RAX, unique_D400:4)
```

### `0x140002C36` `ADD RSP,0x20`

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

### `0x140002C3A` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140002C3B` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbVoidPointer` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "types/builtins.h"
#include "functions/FUN_140002AA4/FUN_140002AA4.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "globals/data/acrt/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

extern "C" void_t __cdecl _free_base(void_t* param_1)

{
  int4 iVar1;
  uint4 uVar2;
  int4* piVar3;

  if ((param_1 != 0) && (iVar1 = __imp_HeapFree(acrt::heap,0,param_1), iVar1 == 0)) {
    uVar2 = __imp_GetLastError();
    iVar1 = acrt::errno_from_os_error(uVar2);
    piVar3 = _errno();
    *piVar3 = iVar1;
  }
  return;
}
```
