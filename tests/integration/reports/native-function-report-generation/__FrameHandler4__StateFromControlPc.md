# Function `__FrameHandler4::StateFromControlPc` at `0x140007AB8`

## Function information

- **Entry address:** `0x140007AB8`
- **Name:** `__FrameHandler4::StateFromControlPc`
- **Namespace:** `__FrameHandler4`
- **Signature:** `int4 __cdecl StateFromControlPc(::FH4::FuncInfo4* param_1, ::_xDISPATCHER_CONTEXT* param_2)`
- **Body ranges:** `0x140007AB8-0x140007ABF`
- **Body address count:** `8`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__FrameHandler4__StateFromIp.md](__FrameHandler4__StateFromIp.md) — `__FrameHandler4::StateFromIp` at `0x140007B28`

### Calling functions

- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`
- [__FrameHandler4__FrameUnwindToState.md](__FrameHandler4__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A470`

</details>

## Low p-code

- **Original instructions:** `2`
- **P-code instructions (operations):** `3`

<details>
<summary>Expand low p-code</summary>

### `0x140007AB8` `MOV R8,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
R8 = COPY(unique_23E00:8)
```

### `0x140007ABB` `JMP 0x140007b28`

```text
BRANCH(ram[0x140007B28]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_2` | `PdbFunctionType_8495` |
| Parameter `param_1` | `PdbFunctionType_8899` |

## Decompiled C

```c
#include "functions/FUN_140007AB8/FUN_140007AB8.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140007B28/FUN_140007B28.h"

namespace __FrameHandler4 {

int4 __cdecl StateFromControlPc(::FH4::FuncInfo4* param_1, ::_xDISPATCHER_CONTEXT* param_2)

{
  int4 iVar1;

  iVar1 = __FrameHandler4::StateFromIp(param_1,param_2,param_2->ControlPc);
  return iVar1;
}
} // namespace __FrameHandler4
```
