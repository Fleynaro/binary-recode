# Function `filler_engine_a` at `0x140001000`

## Function information

- **Entry address:** `0x140001000`
- **Name:** `filler_engine_a`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl filler_engine_a(void)`
- **Body ranges:** `0x140001000-0x14000100F`
- **Body address count:** `16`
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

- **Original instructions:** `4`
- **P-code instructions (operations):** `16`

<details>
<summary>Expand low p-code</summary>

### `0x140001000` `MOV EAX,dword ptr [0x140019ac4]`

```text
EAX = COPY(ram[0x140019AC4]:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001006` `ADD EAX,0x11`

```text
CF = INT_CARRY(EAX, 0x11:4)
OF = INT_SCARRY(EAX, 0x11:4)
EAX = INT_ADD(EAX, 0x11:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001009` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x14000100F` `RET`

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
#include "functions/FUN_140001000/FUN_140001000.h"
#include "types/builtins.h"
#include "globals/data/engine/default.h"


void_t __cdecl filler_engine_a(void)

{
  engine::state = engine::state + 0x11;
  return;
}
```
