# Function `__FrameHandler4::ExecutionInCatch` at `0x140006018`

## Function information

- **Entry address:** `0x140006018`
- **Name:** `__FrameHandler4::ExecutionInCatch`
- **Namespace:** `__FrameHandler4`
- **Signature:** `bool __cdecl ExecutionInCatch(::_xDISPATCHER_CONTEXT* param_1, ::FH4::FuncInfo4* param_2)`
- **Body ranges:** `0x140006018-0x14000601C`
- **Body address count:** `5`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`

</details>

## Low p-code

- **Original instructions:** `3`
- **P-code instructions (operations):** `14`

<details>
<summary>Expand low p-code</summary>

### `0x140006018` `MOV AL,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
AL = COPY(unique_23B00:1)
```

### `0x14000601A` `AND AL,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_AND(AL, 0x1:1)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000601C` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`bool`](types/bool.md) |
| Parameter `param_1` | `PdbFunctionType_8495` |
| Parameter `param_2` | `PdbFunctionType_8899` |

## Decompiled C

```c
#include "functions/FUN_140006018/FUN_140006018.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"

namespace __FrameHandler4 {

bool __cdecl ExecutionInCatch(::_xDISPATCHER_CONTEXT* param_1, ::FH4::FuncInfo4* param_2)

{
  return (bool)((uint1)param_2->header & 1);
}
} // namespace __FrameHandler4
```
