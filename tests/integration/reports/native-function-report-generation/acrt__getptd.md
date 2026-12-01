# Function `acrt::getptd` at `0x140002F28`

## Function information

- **Entry address:** `0x140002F28`
- **Name:** `acrt::getptd`
- **Namespace:** `acrt`
- **Signature:** `::acrt::ptd* __cdecl getptd(void)`
- **Body ranges:** `0x140002F28-0x140002F3F`
- **Body address count:** `24`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `5`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [acrt__getptd_noexit.md](acrt__getptd_noexit.md) — `acrt::getptd_noexit` at `0x140002F88`

### Calling functions

- [raise.md](raise.md) — `raise` at `0x14000348C`
- [acrt__update_thread_locale_data.md](acrt__update_thread_locale_data.md) — `update_thread_locale_data` at `0x140003A9C`
- [_LocaleUpdate___LocaleUpdate.md](_LocaleUpdate___LocaleUpdate.md) — `_LocaleUpdate` at `0x140004108`
- [acrt__update_thread_multibyte_data.md](acrt__update_thread_multibyte_data.md) — `update_thread_multibyte_data` at `0x14000483C`
- [terminate.md](terminate.md) — `terminate` at `0x140005350`

</details>

## Low p-code

- **Original instructions:** `7`
- **P-code instructions (operations):** `37`

<details>
<summary>Expand low p-code</summary>

### `0x140002F28` `SUB RSP,0x28`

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

### `0x140002F2C` `CALL 0x140002f88`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002F31:8)
CALL(ram[0x140002F88]:8)
```

### `0x140002F31` `TEST RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002F34` `JZ 0x140002f3b`

```text
CBRANCH(ram[0x140002F3B]:8, ZF)
```

### `0x140002F36` `ADD RSP,0x28`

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

### `0x140002F3A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140002F3B` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002F40:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbFunctionType_4508` |

## Decompiled C

```c
#include "functions/FUN_140002F28/FUN_140002F28.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140002F88/FUN_140002F88.h"

namespace acrt {

::acrt::ptd* __cdecl getptd(void)

{
  acrt::ptd* paVar1;

  paVar1 = acrt::getptd_noexit();
  if (paVar1 == 0) {
                    /* WARNING: Subroutine does not return */
    abort();
  }
  return paVar1;
}
} // namespace acrt
```
