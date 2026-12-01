# Function `__security_check_cookie` at `0x14000D790`

## Function information

- **Entry address:** `0x14000D790`
- **Name:** `__security_check_cookie`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl __security_check_cookie(void)`
- **Body ranges:** `0x14000D790-0x14000D7AD`
- **Body address count:** `30`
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

- [__report_gsfailure.md](__report_gsfailure.md) — `__report_gsfailure` at `0x14000B060`

### Calling functions

- [qsort.md](qsort.md) — `qsort` at `0x1400022B0`
- [acrt__call_reportfault.md](acrt__call_reportfault.md) — `call_reportfault` at `0x140002778`
- [setSBUpLow.md](setSBUpLow.md) — `setSBUpLow` at `0x1400042BC`
- [_setmbcp_nolock.md](_setmbcp_nolock.md) — `_setmbcp_nolock` at `0x140004858`
- [acrt__GetStringTypeA.md](acrt__GetStringTypeA.md) — `GetStringTypeA` at `0x140004E74`
- [acrt__LCMapStringA_stat.md](acrt__LCMapStringA_stat.md) — `LCMapStringA_stat` at `0x1400055C4`
- [__FrameHandler3__UnwindNestedFrames.md](__FrameHandler3__UnwindNestedFrames.md) — `UnwindNestedFrames` at `0x140006454`
- [__FrameHandler4__UnwindNestedFrames.md](__FrameHandler4__UnwindNestedFrames.md) — `UnwindNestedFrames` at `0x140006558`
- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`
- [FindHandlerForForeignException___FrameHandler4.md](FindHandlerForForeignException___FrameHandler4.md) — `FindHandlerForForeignException___FrameHandler4` at `0x140008F38`
- [__FrameHandler4__FrameUnwindToState.md](__FrameHandler4__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A470`
- [GS__HandlerCheckCommon.md](GS__HandlerCheckCommon.md) — `HandlerCheckCommon` at `0x14000B1F4`
- [crt__mbstring____mbrtoc32_utf8.md](crt__mbstring____mbrtoc32_utf8.md) — `__mbrtoc32_utf8` at `0x14000B670`
- [write_double_translated_ansi_nolock.md](write_double_translated_ansi_nolock.md) — `write_double_translated_ansi_nolock` at `0x14000C50C`
- [write_text_ansi_nolock.md](write_text_ansi_nolock.md) — `write_text_ansi_nolock` at `0x14000C9A0`
- [write_text_utf16le_nolock.md](write_text_utf16le_nolock.md) — `write_text_utf16le_nolock` at `0x14000CAA8`
- [write_text_utf8_nolock.md](write_text_utf8_nolock.md) — `write_text_utf8_nolock` at `0x14000CBC4`

</details>

## Low p-code

- **Original instructions:** `8`
- **P-code instructions (operations):** `73`

<details>
<summary>Expand low p-code</summary>

### `0x14000D790` `CMP RCX,qword ptr [0x1400197e0]`

```text
unique_7A900:8 = COPY(ram[0x1400197E0]:8)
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

### `0x14000D797` `JNZ 0x14000d7a9`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D7A9]:8, unique_24F00:1)
```

### `0x14000D799` `ROL RCX,0x10`

```text
unique_BA400:4 = INT_AND(0x10:4, 0x3F:4)
unique_BA500:8 = INT_LEFT(RCX, unique_BA400:4)
unique_BA600:4 = INT_SUB(0x40:4, unique_BA400:4)
unique_BA700:8 = INT_RIGHT(RCX, unique_BA600:4)
RCX = INT_OR(unique_BA500:8, unique_BA700:8)
unique_5A500:1 = INT_EQUAL(unique_BA400:4, 0x0:4)
unique_5A600:8 = INT_AND(RCX, 0x1:8)
unique_5A700:1 = INT_NOTEQUAL(unique_5A600:8, 0x0:8)
unique_0:1 = COPY(unique_5A500:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5A500:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5A700:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5A800:1 = INT_EQUAL(unique_BA400:4, 0x1:4)
unique_5A900:1 = INT_SLESS(RCX, 0x0:8)
unique_5AA00:1 = INT_XOR(CF, unique_5A900:1)
unique_0:1 = COPY(unique_5A800:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5AA00:1)
unique_200:1 = BOOL_NEGATE(unique_5A800:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
```

### `0x14000D79D` `TEST CX,0xffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2900:2 = INT_AND(CX, 0xFFFF:2)
SF = INT_SLESS(unique_D2900:2, 0x0:2)
ZF = INT_EQUAL(unique_D2900:2, 0x0:2)
unique_58300:2 = INT_AND(unique_D2900:2, 0xFF:2)
unique_58400:1 = POPCOUNT(unique_58300:2)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D7A2` `JNZ 0x14000d7a5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D7A5]:8, unique_24F00:1)
```

### `0x14000D7A4` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000D7A5` `ROR RCX,0x10`

```text
unique_C0000:4 = INT_AND(0x10:4, 0x3F:4)
unique_C0100:8 = INT_RIGHT(RCX, unique_C0000:4)
unique_C0200:4 = INT_SUB(0x40:4, unique_C0000:4)
unique_C0300:8 = INT_LEFT(RCX, unique_C0200:4)
RCX = INT_OR(unique_C0100:8, unique_C0300:8)
unique_5AB00:1 = INT_EQUAL(unique_C0000:4, 0x0:4)
unique_5AC00:1 = INT_SLESS(RCX, 0x0:8)
unique_0:1 = COPY(unique_5AB00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5AB00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5AC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5AD00:1 = INT_EQUAL(unique_C0000:4, 0x1:4)
unique_5AE00:8 = INT_LEFT(RCX, 0x1:4)
unique_5AF00:1 = INT_SLESS(unique_5AE00:8, 0x0:8)
unique_5B000:1 = INT_XOR(CF, unique_5AF00:1)
unique_0:1 = COPY(unique_5AD00:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B000:1)
unique_200:1 = BOOL_NEGATE(unique_5AD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
```

### `0x14000D7A9` `JMP 0x14000b060`

```text
BRANCH(ram[0x14000B060]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000D790/FUN_14000D790.h"
#include "types/builtins.h"
#include "functions/FUN_14000B060/FUN_14000B060.h"
#include "globals/data/_global/default.h"


/* WARNING: This is an inlined function */

void_t __cdecl __security_check_cookie(void)

{
  uint8 in_RCX;

  if ((in_RCX != recode_global___security_cookie) || ((int2)(in_RCX >> 0x30) != 0)) {
                    /* WARNING: Subroutine does not return */
    __report_gsfailure(in_RCX);
  }
  return;
}
```
