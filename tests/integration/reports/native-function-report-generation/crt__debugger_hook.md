# Function `crt::debugger_hook` at `0x14000B250`

## Function information

- **Entry address:** `0x14000B250`
- **Name:** `crt::debugger_hook`
- **Namespace:** `crt`
- **Signature:** `void_t __cdecl debugger_hook(int4 param_1)`
- **Body ranges:** `0x14000B250-0x14000B257`
- **Body address count:** `8`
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

- [acrt__call_reportfault.md](acrt__call_reportfault.md) — `call_reportfault` at `0x140002778`

</details>

## Low p-code

- **Original instructions:** `2`
- **P-code instructions (operations):** `12`

<details>
<summary>Expand low p-code</summary>

### `0x14000B250` `AND dword ptr [0x14001a5a0],0x0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ram[0x14001A5A0]:4 = INT_AND(ram[0x14001A5A0]:4, 0x0:4)
SF = INT_SLESS(ram[0x14001A5A0]:4, 0x0:4)
ZF = INT_EQUAL(ram[0x14001A5A0]:4, 0x0:4)
unique_58300:4 = INT_AND(ram[0x14001A5A0]:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B257` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`int4`](types/int4.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000B250/FUN_14000B250.h"
#include "types/builtins.h"
#include "globals/data/scrt/default.h"

namespace crt {

void_t __cdecl debugger_hook(int4 param_1)

{
  scrt::debugger_hook_flag = 0;
  return;
}
} // namespace crt
```
