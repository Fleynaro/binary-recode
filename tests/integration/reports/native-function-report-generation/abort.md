# Function `abort` at `0x140002C58`

## Function information

- **Entry address:** `0x140002C58`
- **Name:** `abort`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl abort(void)`
- **Body ranges:** `0x140002C58-0x140002CAC`
- **Body address count:** `85`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `true`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `23`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__call_reportfault.md](acrt__call_reportfault.md) — `call_reportfault` at `0x140002778`
- [_exit.md](_exit.md) — `_exit` at `0x140003408`
- [acrt__get_sigabrt_handler.md](acrt__get_sigabrt_handler.md) — `get_sigabrt_handler_` at `0x14000345C`
- [raise.md](raise.md) — `raise` at `0x14000348C`

### Calling functions

- [crt__cached_ptd_host__get_raw_ptd.md](crt__cached_ptd_host__get_raw_ptd.md) — `get_raw_ptd` at `0x140002658`
- [acrt__getptd.md](acrt__getptd.md) — `acrt::getptd` at `0x140002F28`
- [acrt__getptd_head.md](acrt__getptd_head.md) — `acrt::getptd_head` at `0x140002F44`
- [acrt__update_thread_locale_data.md](acrt__update_thread_locale_data.md) — `update_thread_locale_data` at `0x140003A9C`
- [try_get_function_slow.md](try_get_function_slow.md) — `try_get_function_slow` at `0x140003BAC`
- [update_thread_multibyte_data_internal.md](update_thread_multibyte_data_internal.md) — `update_thread_multibyte_data_internal_` at `0x140004724`
- [terminate.md](terminate.md) — `terminate` at `0x140005350`
- [__FrameHandler3__GetRangeOfTrysToCheck.md](__FrameHandler3__GetRangeOfTrysToCheck.md) — `GetRangeOfTrysToCheck` at `0x1400061A8`
- [_FindAndUnlinkFrame.md](_FindAndUnlinkFrame.md) — `_FindAndUnlinkFrame` at `0x140006878`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [__FrameHandler3__StateFromIp.md](__FrameHandler3__StateFromIp.md) — `StateFromIp` at `0x140007AC0`
- [BuildCatchObjectHelperInternal___FrameHandler3.md](BuildCatchObjectHelperInternal___FrameHandler3.md) — `BuildCatchObjectHelperInternal___FrameHandler3` at `0x140007C18`
- [BuildCatchObjectHelperInternal___FrameHandler4.md](BuildCatchObjectHelperInternal___FrameHandler4.md) — `BuildCatchObjectHelperInternal___FrameHandler4` at `0x140007E18`
- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`
- [FindHandlerForForeignException___FrameHandler3.md](FindHandlerForForeignException___FrameHandler3.md) — `FindHandlerForForeignException___FrameHandler3` at `0x140008D1C`
- [FindHandlerForForeignException___FrameHandler4.md](FindHandlerForForeignException___FrameHandler4.md) — `FindHandlerForForeignException___FrameHandler4` at `0x140008F38`
- [__InternalCxxFrameHandler___FrameHandler3.md](__InternalCxxFrameHandler___FrameHandler3.md) — `__InternalCxxFrameHandler___FrameHandler3` at `0x1400094AC`
- [__InternalCxxFrameHandler___FrameHandler4.md](__InternalCxxFrameHandler___FrameHandler4.md) — `__InternalCxxFrameHandler___FrameHandler4` at `0x1400096E4`
- [__FrameHandler4__CxxCallCatchBlock.md](__FrameHandler4__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009E48`
- [__FrameHandler3__FrameUnwindToState.md](__FrameHandler3__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A2E4`
- [__FrameHandler4__FrameUnwindToState.md](__FrameHandler4__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A470`
- [IsInExceptionSpec.md](IsInExceptionSpec.md) — `IsInExceptionSpec` at `0x14000A804`

</details>

## Low p-code

- **Original instructions:** `20`
- **P-code instructions (operations):** `66`

<details>
<summary>Expand low p-code</summary>

### `0x140002C58` `SUB RSP,0x28`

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

### `0x140002C5C` `CALL 0x14000345c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002C61:8)
CALL(ram[0x14000345C]:8)
```

### `0x140002C61` `TEST RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002C64` `JZ 0x140002c70`

```text
CBRANCH(ram[0x140002C70]:8, ZF)
```

### `0x140002C66` `MOV ECX,0x16`

```text
RCX = COPY(0x16:8)
```

### `0x140002C6B` `CALL 0x14000348c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002C70:8)
CALL(ram[0x14000348C]:8)
```

### `0x140002C70` `TEST byte ptr [0x140019068],0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(ram[0x140019068]:1, 0x2:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002C77` `JZ 0x140002ca3`

```text
CBRANCH(ram[0x140002CA3]:8, ZF)
```

### `0x140002C79` `MOV ECX,0x17`

```text
RCX = COPY(0x17:8)
```

### `0x140002C7E` `CALL qword ptr [0x14000e088]`

```text
unique_75000:8 = COPY(ram[0x14000E088]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002C84:8)
CALLIND(unique_75000:8)
```

### `0x140002C84` `TEST EAX,EAX`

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

### `0x140002C86` `JZ 0x140002c8f`

```text
CBRANCH(ram[0x140002C8F]:8, ZF)
```

### `0x140002C88` `MOV ECX,0x7`

```text
RCX = COPY(0x7:8)
```

### `0x140002C8D` `INT 0x29`

```text
unique_98200:8 = CALLOTHER(0x10:4, 0x29:1)
CALLIND(unique_98200:8)
```

### `0x140002C8F` `MOV R8D,0x1`

```text
R8 = COPY(0x1:8)
```

### `0x140002C95` `MOV EDX,0x40000015`

```text
RDX = COPY(0x40000015:8)
```

### `0x140002C9A` `LEA ECX,[R8 + 0x2]`

```text
unique_8F00:8 = INT_ADD(R8, 0x2:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002C9E` `CALL 0x140002778`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002CA3:8)
CALL(ram[0x140002778]:8)
```

### `0x140002CA3` `MOV ECX,0x3`

```text
RCX = COPY(0x3:8)
```

### `0x140002CA8` `CALL 0x140003408`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002CAD:8)
CALL(ram[0x140003408]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "types/builtins.h"
#include "functions/FUN_140002778/FUN_140002778.h"
#include "functions/FUN_140003408/FUN_140003408.h"
#include "functions/FUN_14000345C/FUN_14000345C.h"
#include "functions/FUN_14000348C/FUN_14000348C.h"
#include "globals/data/_global/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

extern "C" [[noreturn]] void_t __cdecl abort(void)

{
  int4 iVar1;
  PdbFunctionType_4414* pPVar2;
  code *pcVar3;

  pPVar2 = acrt::get_sigabrt_handler_();
  if (pPVar2 != 0) {
    raise(0x16);
  }
  if (((uint1)__abort_behavior & 2) != 0) {
    iVar1 = __imp_IsProcessorFeaturePresent(0x17);
    if (iVar1 != 0) {
      pcVar3 = (code *)swi(0x29);
      (*::re::unverified_call_target(reinterpret_cast<void (*)(undefined8)>(pcVar3)))(7);
    }
    acrt::call_reportfault(3,0x40000015,1);
  }
                    /* WARNING: Subroutine does not return */
  _exit(3);
}
```
