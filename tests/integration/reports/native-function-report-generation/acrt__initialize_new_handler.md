# Function `acrt::initialize_new_handler` at `0x140005420`

## Function information

- **Entry address:** `0x140005420`
- **Name:** `acrt::initialize_new_handler`
- **Namespace:** `acrt`
- **Signature:** `void_t __cdecl initialize_new_handler(void_t* param_1)`
- **Body ranges:** `0x140005420-0x140005427`
- **Body address count:** `8`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `2`
- **P-code instructions (operations):** `4`

<details>
<summary>Expand low p-code</summary>

### `0x140005420` `MOV qword ptr [0x140019eb0],RCX`

```text
ram[0x140019EB0]:8 = COPY(RCX)
```

### `0x140005427` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbVoidPointer` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140005420/FUN_140005420.h"
#include "types/builtins.h"
#include "globals/data/acrt/default.h"

namespace acrt {

void_t __cdecl initialize_new_handler(void_t* param_1)

{
  new_handler = param_1;
  return;
}
} // namespace acrt
```
