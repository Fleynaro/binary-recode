# Function `exception_handling_fixture` at `0x140002250`

## Function information

- **Entry address:** `0x140002250`
- **Name:** `exception_handling_fixture`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl exception_handling_fixture(int4 param_1)`
- **Body ranges:** `0x140002250-0x14000225A, 0x140002266-0x14000226A`
- **Body address count:** `16`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [exception_throwing_fixture.md](exception_throwing_fixture.md) — `exception_throwing_fixture` at `0x140002220`

### Calling functions

- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `5`
- **P-code instructions (operations):** `25`

<details>
<summary>Expand low p-code</summary>

### `0x140002250` `SUB RSP,0x38`

```text
CF = INT_LESS(RSP, 0x38:8)
OF = INT_SBORROW(RSP, 0x38:8)
RSP = INT_SUB(RSP, 0x38:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002254` `CALL 0x140002220`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002259:8)
CALL(ram[0x140002220]:8)
```

### `0x140002259` `JMP 0x140002266`

```text
BRANCH(ram[0x140002266]:8)
```

### `0x140002266` `ADD RSP,0x38`

```text
CF = INT_CARRY(RSP, 0x38:8)
OF = INT_SCARRY(RSP, 0x38:8)
RSP = INT_ADD(RSP, 0x38:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000226A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`int4`](types/int4.md) |

## Decompiled C

```c
#include "functions/FUN_140002250/FUN_140002250.h"
#include "types/builtins.h"
#include "functions/FUN_140002220/FUN_140002220.h"


int4 __cdecl exception_handling_fixture(int4 param_1)

{
  int4 iVar1;

  iVar1 = exception_throwing_fixture(param_1);
  return iVar1;
}
```
