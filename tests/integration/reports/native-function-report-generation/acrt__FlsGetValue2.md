# Function `acrt::FlsGetValue2` at `0x140003DC4`

## Function information

- **Entry address:** `0x140003DC4`
- **Name:** `acrt::FlsGetValue2`
- **Namespace:** `acrt`
- **Signature:** `void_t* __cdecl FlsGetValue2(uint4 param_1)`
- **Body ranges:** `0x140003DC4-0x140003DCD`
- **Body address count:** `10`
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

- [acrt__getptd_noexit.md](acrt__getptd_noexit.md) — `getptd_noexit` at `0x140002F88`

</details>

## Low p-code

- **Original instructions:** `2`
- **P-code instructions (operations):** `2`

<details>
<summary>Expand low p-code</summary>

### `0x140003DC4` `MOV RAX,qword ptr [0x14001c018]`

```text
RAX = COPY(ram[0x14001C018]:8)
```

### `0x140003DCB` `JMP RAX`

```text
BRANCHIND(RAX)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbVoidPointer` |
| Parameter `param_1` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140003DC4/FUN_140003DC4.h"
#include "types/builtins.h"
#include "globals/fptable/_global/default.h"

namespace acrt {

void_t* __cdecl FlsGetValue2(uint4 param_1)

{
  void_t* pvVar1;

                    /* WARNING: Could not recover jumptable at 0x000140003dcb. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  pvVar1 = (void_t*)(*::re::unverified_call_target
                                (reinterpret_cast<undefined8 (*)(void)>(function_pointers_2[3])))();
  return pvVar1;
}
} // namespace acrt
```
