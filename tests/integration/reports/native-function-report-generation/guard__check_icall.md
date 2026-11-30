# Function `guard::check_icall` at `0x140002BE0`

## Function information

- **Entry address:** `0x140002BE0`
- **Name:** `guard::check_icall`
- **Namespace:** `guard`
- **Signature:** `void_t __cdecl check_icall(uint8 param_1)`
- **Body ranges:** `0x140002BE0-0x140002BF4`
- **Body address count:** `21`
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

- [qsort.md](qsort.md) — `qsort` at `0x1400022B0`

</details>

## Low p-code

- **Original instructions:** `6`
- **P-code instructions (operations):** `26`

<details>
<summary>Expand low p-code</summary>

### `0x140002BE0` `SUB RSP,0x28`

```text
CF = INT_LESS(RSP, 0x28:8)
OF = INT_SBORROW(RSP, 0x28:8)
RSP = INT_SUB(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002BE4` `MOV RAX,qword ptr [0x14000e1e8]`

```text
RAX = COPY(ram[0x14000E1E8]:8)
```

### `0x140002BEB` `CALL RAX`

```text
unique_75000:8 = COPY(RAX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002BED:8)
CALLIND(unique_75000:8)
```

### `0x140002BED` `NOP dword ptr [RAX]`

```text
<instruction has no p-code operations>
```

### `0x140002BF0` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002BF4` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`uint8`](types/uint8.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002BE0/FUN_140002BE0.h"
#include "types/builtins.h"
#include "globals/rdata/guard/default.h"

namespace guard {

void_t __cdecl check_icall(uint8 param_1)

{
  (*::re::unverified_call_target(reinterpret_cast<void (*)(void)>(check_icall_fptr)))();
  return;
}
} // namespace guard
```
