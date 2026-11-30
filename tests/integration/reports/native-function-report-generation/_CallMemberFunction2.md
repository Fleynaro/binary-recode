# Function `_CallMemberFunction2` at `0x14000AA24`

## Function information

- **Entry address:** `0x14000AA24`
- **Name:** `_CallMemberFunction2`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _CallMemberFunction2(void_t* param_1, void_t* param_2, void_t* param_3, int4 param_4)`
- **Body ranges:** `0x14000AA24-0x14000AA32`
- **Body address count:** `15`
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

- **Original instructions:** `5`
- **P-code instructions (operations):** `6`

<details>
<summary>Expand low p-code</summary>

### `0x14000AA24` `MOV RAX,R8`

```text
RAX = COPY(R8)
```

### `0x14000AA27` `MOV R10,RDX`

```text
R10 = COPY(RDX)
```

### `0x14000AA2A` `MOV RDX,RAX`

```text
RDX = COPY(RAX)
```

### `0x14000AA2D` `MOV R8D,R9D`

```text
R8D = COPY(R9D)
R8 = INT_ZEXT(R8D)
```

### `0x14000AA30` `JMP R10`

```text
BRANCHIND(R10)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_4` | [`int4`](types/int4.md) |
| Parameter `param_1`<br>Parameter `param_2`<br>Parameter `param_3` | `PdbFunctionType_4314` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000AA24/FUN_14000AA24.h"
#include "types/builtins.h"


void_t __cdecl _CallMemberFunction2(void_t* param_1, void_t* param_2, void_t* param_3, int4 param_4)

{
                    /* WARNING: Could not recover jumptable at 0x00014000aa30. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*::re::unverified_call_target(reinterpret_cast<void (*)(void_t*,void_t*,int4)>(param_2)))
            (param_1,param_3,param_4);
  return;
}
```
