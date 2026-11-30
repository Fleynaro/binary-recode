# Function `_GetImageBase` at `0x1400068CC`

## Function information

- **Entry address:** `0x1400068CC`
- **Name:** `_GetImageBase`
- **Namespace:** `Global`
- **Signature:** `uint8 __cdecl _GetImageBase(void)`
- **Body ranges:** `0x1400068CC-0x1400068DD`
- **Body address count:** `18`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `14`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`

### Calling functions

- [BuildCatchObjectHelperInternal___FrameHandler3.md](BuildCatchObjectHelperInternal___FrameHandler3.md) — `BuildCatchObjectHelperInternal___FrameHandler3` at `0x140007C18`
- [BuildCatchObjectHelperInternal___FrameHandler4.md](BuildCatchObjectHelperInternal___FrameHandler4.md) — `BuildCatchObjectHelperInternal___FrameHandler4` at `0x140007E18`
- [CatchIt___FrameHandler3.md](CatchIt___FrameHandler3.md) — `CatchIt___FrameHandler3` at `0x1400081A0`
- [CatchIt___FrameHandler4.md](CatchIt___FrameHandler4.md) — `CatchIt___FrameHandler4` at `0x140008274`
- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [FindHandlerForForeignException___FrameHandler3.md](FindHandlerForForeignException___FrameHandler3.md) — `FindHandlerForForeignException___FrameHandler3` at `0x140008D1C`
- [FindHandlerForForeignException___FrameHandler4.md](FindHandlerForForeignException___FrameHandler4.md) — `FindHandlerForForeignException___FrameHandler4` at `0x140008F38`
- [TypeMatchHelper___FrameHandler3.md](TypeMatchHelper___FrameHandler3.md) — `TypeMatchHelper___FrameHandler3` at `0x140009228`
- [TypeMatchHelper___FrameHandler4.md](TypeMatchHelper___FrameHandler4.md) — `TypeMatchHelper___FrameHandler4` at `0x140009368`
- [__InternalCxxFrameHandler___FrameHandler3.md](__InternalCxxFrameHandler___FrameHandler3.md) — `__InternalCxxFrameHandler___FrameHandler3` at `0x1400094AC`
- [__FrameHandler3__FrameUnwindToState.md](__FrameHandler3__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A2E4`
- [__FrameHandler4__FrameUnwindToState.md](__FrameHandler4__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A470`
- [IsInExceptionSpec.md](IsInExceptionSpec.md) — `IsInExceptionSpec` at `0x14000A804`
- [Is_bad_exception_allowed.md](Is_bad_exception_allowed.md) — `Is_bad_exception_allowed` at `0x14000A8F4`

</details>

## Low p-code

- **Original instructions:** `5`
- **P-code instructions (operations):** `27`

<details>
<summary>Expand low p-code</summary>

### `0x1400068CC` `SUB RSP,0x28`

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

### `0x1400068D0` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400068D5:8)
CALL(ram[0x140007938]:8)
```

### `0x1400068D5` `MOV RAX,qword ptr [RAX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400068D9` `ADD RSP,0x28`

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

### `0x1400068DD` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "types/builtins.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140007938/FUN_140007938.h"


uint8 __cdecl _GetImageBase(void)

{
  vcrt::ptd* pvVar1;

  pvVar1 = vcrt::getptd();
  return pvVar1->_ImageBase;
}
```
