# Function `system_calls` at `0x140001470`

## Function information

- **Entry address:** `0x140001470`
- **Name:** `system_calls`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl system_calls(void)`
- **Body ranges:** `0x140001470-0x14000149E`
- **Body address count:** `47`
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

- **Original instructions:** `10`
- **P-code instructions (operations):** `43`

<details>
<summary>Expand low p-code</summary>

### `0x140001470` `SUB RSP,0x28`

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

### `0x140001474` `LEA RCX,[0x14000e290]`

```text
RCX = COPY(0x14000E290:8)
```

### `0x14000147B` `CALL qword ptr [0x14000e000]`

```text
unique_75000:8 = COPY(ram[0x14000E000]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001481:8)
CALLIND(unique_75000:8)
```

### `0x140001481` `CALL qword ptr [0x14000e008]`

```text
unique_75000:8 = COPY(ram[0x14000E008]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001487:8)
CALLIND(unique_75000:8)
```

### `0x140001487` `MOV RCX,qword ptr [0x140019ad0]`

```text
RCX = COPY(ram[0x140019AD0]:8)
```

### `0x14000148E` `MOV EAX,EAX`

```text
EAX = COPY(EAX)
RAX = INT_ZEXT(EAX)
```

### `0x140001490` `ADD RCX,RAX`

```text
CF = INT_CARRY(RCX, RAX)
OF = INT_SCARRY(RCX, RAX)
RCX = INT_ADD(RCX, RAX)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001493` `MOV qword ptr [0x140019ad0],RCX`

```text
ram[0x140019AD0]:8 = COPY(RCX)
```

### `0x14000149A` `ADD RSP,0x28`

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

### `0x14000149E` `RET`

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
#include "functions/FUN_140001470/FUN_140001470.h"
#include "types/builtins.h"
#include "globals/data/engine/default.h"
#include "globals/rdata/engine/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t __cdecl system_calls(void)

{
  uint4 uVar1;

  _idata5("GTA-like native analysis integration fixture");
  uVar1 = __imp_GetTickCount();
  engine::global_ticks = engine::global_ticks + uVar1;
  return;
}
```
