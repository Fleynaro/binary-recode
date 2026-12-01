# Function `__FrameHandler3::SetState` at `0x140007A68`

## Function information

- **Entry address:** `0x140007A68`
- **Name:** `__FrameHandler3::SetState`
- **Namespace:** `__FrameHandler3`
- **Signature:** `void_t __cdecl SetState(uint8* param_1, ::_s_FuncInfo* param_2, int4 param_3)`
- **Body ranges:** `0x140007A68-0x140007A73`
- **Body address count:** `12`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [__FrameHandler3__FrameUnwindToState.md](__FrameHandler3__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A2E4`
- [__FrameHandler3__GetHandlerSearchState.md](__FrameHandler3__GetHandlerSearchState.md) — `GetHandlerSearchState` at `0x14000A76C`

</details>

## Low p-code

- **Original instructions:** `4`
- **P-code instructions (operations):** `12`

<details>
<summary>Expand low p-code</summary>

### `0x140007A68` `MOVSXD RDX,dword ptr [RDX + 0x1c]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x1C:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x140007A6C` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x140007A6F` `MOV dword ptr [RDX + RAX*0x1],R8D`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
unique_D400:4 = COPY(R8D)
STORE(ram, unique_9500:8, unique_D400:4)
```

### `0x140007A73` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_3` | [`int4`](types/int4.md) |
| Parameter `param_2` | `PdbFunctionType_8486` |
| Parameter `param_1` | `PdbSimplePointer_6` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140007A68/FUN_140007A68.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"

namespace __FrameHandler3 {

void_t __cdecl SetState(uint8* param_1, ::_s_FuncInfo* param_2, int4 param_3)

{
  *(int4 *)((int8)param_2->dispUwindHelp + *param_1) = param_3;
  return;
}
} // namespace __FrameHandler3
```
