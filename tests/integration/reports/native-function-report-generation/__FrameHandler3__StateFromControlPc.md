# Function `__FrameHandler3::StateFromControlPc` at `0x140007AB0`

## Function information

- **Entry address:** `0x140007AB0`
- **Name:** `__FrameHandler3::StateFromControlPc`
- **Namespace:** `__FrameHandler3`
- **Signature:** `int4 __cdecl StateFromControlPc(::_s_FuncInfo* param_1, ::_xDISPATCHER_CONTEXT* param_2)`
- **Body ranges:** `0x140007AB0-0x140007AB7`
- **Body address count:** `8`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `5`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__FrameHandler3__StateFromIp.md](__FrameHandler3__StateFromIp.md) — `__FrameHandler3::StateFromIp` at `0x140007AC0`

### Calling functions

- [__FrameHandler3__ExecutionInCatch.md](__FrameHandler3__ExecutionInCatch.md) — `ExecutionInCatch` at `0x140005FEC`
- [__FrameHandler3__FrameUnwindToEmptyState.md](__FrameHandler3__FrameUnwindToEmptyState.md) — `FrameUnwindToEmptyState` at `0x140006020`
- [__FrameHandler3__GetEstablisherFrame.md](__FrameHandler3__GetEstablisherFrame.md) — `GetEstablisherFrame` at `0x1400060B8`
- [__FrameHandler3__GetRangeOfTrysToCheck.md](__FrameHandler3__GetRangeOfTrysToCheck.md) — `GetRangeOfTrysToCheck` at `0x1400061A8`
- [__FrameHandler3__GetHandlerSearchState.md](__FrameHandler3__GetHandlerSearchState.md) — `GetHandlerSearchState` at `0x14000A76C`

</details>

## Low p-code

- **Original instructions:** `2`
- **P-code instructions (operations):** `3`

<details>
<summary>Expand low p-code</summary>

### `0x140007AB0` `MOV R8,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
R8 = COPY(unique_23E00:8)
```

### `0x140007AB3` `JMP 0x140007ac0`

```text
BRANCH(ram[0x140007AC0]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbFunctionType_8486` |
| Parameter `param_2` | `PdbFunctionType_8495` |

## Decompiled C

```c
#include "functions/FUN_140007AB0/FUN_140007AB0.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140007AC0/FUN_140007AC0.h"

namespace __FrameHandler3 {

int4 __cdecl StateFromControlPc(::_s_FuncInfo* param_1, ::_xDISPATCHER_CONTEXT* param_2)

{
  int4 iVar1;

  iVar1 = FrameHandler3_ns::StateFromIp(param_1,param_2,param_2->ControlPc);
  return iVar1;
}
} // namespace __FrameHandler3
```
