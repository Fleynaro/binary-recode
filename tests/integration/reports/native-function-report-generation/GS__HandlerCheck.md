# Function `GS::HandlerCheck` at `0x14000B1D4`

## Function information

- **Entry address:** `0x14000B1D4`
- **Name:** `GS::HandlerCheck`
- **Namespace:** `GS`
- **Signature:** `::_EXCEPTION_DISPOSITION __cdecl HandlerCheck(::_EXCEPTION_RECORD* param_1, void_t* param_2, ::_CONTEXT* param_3, ::_DISPATCHER_CONTEXT* param_4)`
- **Body ranges:** `0x14000B1D4-0x14000B1F0`
- **Body address count:** `29`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [GS__HandlerCheckCommon.md](GS__HandlerCheckCommon.md) — `GS::HandlerCheckCommon` at `0x14000B1F4`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `8`
- **P-code instructions (operations):** `30`

<details>
<summary>Expand low p-code</summary>

### `0x14000B1D4` `SUB RSP,0x28`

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

### `0x14000B1D8` `MOV R8,qword ptr [R9 + 0x38]`

```text
unique_8F00:8 = INT_ADD(R9, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x14000B1DC` `MOV RCX,RDX`

```text
RCX = COPY(RDX)
```

### `0x14000B1DF` `MOV RDX,R9`

```text
RDX = COPY(R9)
```

### `0x14000B1E2` `CALL 0x14000b1f4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000B1E7:8)
CALL(ram[0x14000B1F4]:8)
```

### `0x14000B1E7` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x14000B1EC` `ADD RSP,0x28`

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

### `0x14000B1F0` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`_EXCEPTION_DISPOSITION`](types/_exception_disposition.md) |
| Parameter `param_3` | `PdbFunctionType_4364` |
| Parameter `param_1` | `PdbFunctionType_4457` |
| Parameter `param_4` | `PdbFunctionType_7787` |
| Parameter `param_2` | `PdbVoidPointer` |

## Decompiled C

```c
#include "functions/FUN_14000B1D4/FUN_14000B1D4.h"
#include "types/builtins.h"
#include "types/pdb/GS/GS.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_14000B1F4/FUN_14000B1F4.h"

namespace GS {

::_EXCEPTION_DISPOSITION __cdecl HandlerCheck(::_EXCEPTION_RECORD* param_1, void_t* param_2, ::_CONTEXT* param_3, ::_DISPATCHER_CONTEXT* param_4)

{
  GS::HandlerCheckCommon(param_2,param_4,
                     static_cast<GS::HANDLER_DATA*>
                               (static_cast<GS::HANDLER_DATA*>(param_4->HandlerData)));
  return ::_EXCEPTION_DISPOSITION::ExceptionContinueSearch;
}
} // namespace GS
```
