# Function `acrt::set_locale_changed` at `0x1400030F0`

## Function information

- **Entry address:** `0x1400030F0`
- **Name:** `acrt::set_locale_changed`
- **Namespace:** `acrt`
- **Signature:** `void_t __cdecl set_locale_changed(void)`
- **Body ranges:** `0x1400030F0-0x1400030FB`
- **Body address count:** `12`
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

- [setmbcp_internal.md](setmbcp_internal.md) — `setmbcp_internal_` at `0x1400044B4`

</details>

## Low p-code

- **Original instructions:** `3`
- **P-code instructions (operations):** `9`

<details>
<summary>Expand low p-code</summary>

### `0x1400030F0` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x1400030F5` `XCHG dword ptr [0x140019aec],EAX`

```text
CALLOTHER(0x11:4)
unique_19DB00:4 = COPY(ram[0x140019AEC]:4)
ram[0x140019AEC]:4 = COPY(EAX)
EAX = COPY(unique_19DB00:4)
CALLOTHER(0x12:4)
```

### `0x1400030FB` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400030F0/FUN_1400030F0.h"
#include "types/builtins.h"
#include "globals/data/acrt/locale/default.h"

namespace acrt {

void_t __cdecl set_locale_changed(void)

{
  LOCK();
  locale::changed_data = 1;
  UNLOCK();
  return;
}
} // namespace acrt
```
