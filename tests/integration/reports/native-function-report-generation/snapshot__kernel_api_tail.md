# Function `snapshot::kernel_api_tail` at `0x1400015C0`

## Function information

- **Entry address:** `0x1400015C0`
- **Name:** `snapshot::kernel_api_tail`
- **Namespace:** `snapshot`
- **Signature:** `uint4 __cdecl kernel_api_tail(void)`
- **Body ranges:** `0x1400015C0-0x1400015C6`
- **Body address count:** `7`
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

- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `1`
- **P-code instructions (operations):** `1`

<details>
<summary>Expand low p-code</summary>

### `0x1400015C0` `JMP qword ptr [0x14000e010]`

```text
BRANCHIND(ram[0x14000E010]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_1400015C0/FUN_1400015C0.h"
#include "types/builtins.h"

namespace snapshot {

uint4 __cdecl kernel_api_tail(void)

{
  uint4 uVar1;

  uVar1 = GetCurrentProcessId();
  return uVar1;
}
} // namespace snapshot
```
