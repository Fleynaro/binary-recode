# Function `_CallMemberFunction1` at `0x14000AA18`

## Function information

- **Entry address:** `0x14000AA18`
- **Name:** `_CallMemberFunction1`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _CallMemberFunction1(void_t* param_1, void_t* param_2, void_t* param_3)`
- **Body ranges:** `0x14000AA18-0x14000AA20`
- **Body address count:** `9`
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

- [BuildCatchObjectInternal___FrameHandler3.md](BuildCatchObjectInternal___FrameHandler3.md) — `BuildCatchObjectInternal___FrameHandler3` at `0x14000801C`
- [BuildCatchObjectInternal___FrameHandler4.md](BuildCatchObjectInternal___FrameHandler4.md) — `BuildCatchObjectInternal___FrameHandler4` at `0x1400080DC`

</details>

## Low p-code

- **Original instructions:** `3`
- **P-code instructions (operations):** `3`

<details>
<summary>Expand low p-code</summary>

### `0x14000AA18` `MOV RAX,RDX`

```text
RAX = COPY(RDX)
```

### `0x14000AA1B` `MOV RDX,R8`

```text
RDX = COPY(R8)
```

### `0x14000AA1E` `JMP RAX`

```text
BRANCHIND(RAX)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2`<br>Parameter `param_3` | `PdbFunctionType_4314` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000AA18/FUN_14000AA18.h"
#include "types/builtins.h"


void_t __cdecl _CallMemberFunction1(void_t* param_1, void_t* param_2, void_t* param_3)

{
                    /* WARNING: Could not recover jumptable at 0x00014000aa1e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*::re::unverified_call_target(reinterpret_cast<void (*)(void_t*,void_t*)>(param_2)))
            (param_1,param_3);
  return;
}
```
