# Function `shutdown_engine` at `0x140001890`

## Function information

- **Entry address:** `0x140001890`
- **Name:** `shutdown_engine`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl shutdown_engine(void)`
- **Body ranges:** `0x140001890-0x1400018A0`
- **Body address count:** `17`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `true`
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

- **Original instructions:** `4`
- **P-code instructions (operations):** `18`

<details>
<summary>Expand low p-code</summary>

### `0x140001890` `SUB RSP,0x28`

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

### `0x140001894` `MOV ECX,dword ptr [0x140019ac4]`

```text
ECX = COPY(ram[0x140019AC4]:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000189A` `CALL qword ptr [0x14000e028]`

```text
unique_75000:8 = COPY(ram[0x14000E028]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400018A0:8)
CALLIND(unique_75000:8)
```

### `0x1400018A0` `INT3`

```text
unique_97F00:8 = CALLOTHER(0x10:4, 0x3:1)
CALLIND(unique_97F00:8)
RETURN(0x0:1)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140001890/FUN_140001890.h"
#include "types/builtins.h"
#include "globals/data/engine/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

[[noreturn]] void_t __cdecl shutdown_engine(void)

{
                    /* WARNING: Subroutine does not return */
  __imp_ExitProcess(engine::state);
}
```
