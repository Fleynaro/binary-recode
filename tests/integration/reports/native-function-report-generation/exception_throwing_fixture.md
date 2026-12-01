# Function `exception_throwing_fixture` at `0x140002220`

## Function information

- **Entry address:** `0x140002220`
- **Name:** `exception_throwing_fixture`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl exception_throwing_fixture(int4 param_1)`
- **Body ranges:** `0x140002220-0x140002243`
- **Body address count:** `36`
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

- [_CxxThrowException.md](_CxxThrowException.md) — `_CxxThrowException` at `0x140005D1C`

### Calling functions

- [exception_handling_fixture.md](exception_handling_fixture.md) — `exception_handling_fixture` at `0x140002250`

</details>

## Low p-code

- **Original instructions:** `10`
- **P-code instructions (operations):** `42`

<details>
<summary>Expand low p-code</summary>

### `0x140002220` `SUB RSP,0x28`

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

### `0x140002224` `TEST ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(ECX, ECX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002226` `JS 0x14000222f`

```text
CBRANCH(ram[0x14000222F]:8, SF)
```

### `0x140002228` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x14000222A` `ADD RSP,0x28`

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

### `0x14000222E` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000222F` `MOV dword ptr [RSP + 0x30],ECX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140002233` `LEA RDX,[0x140017878]`

```text
RDX = COPY(0x140017878:8)
```

### `0x14000223A` `LEA RCX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x14000223F` `CALL 0x140005d1c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002244:8)
CALL(ram[0x140005D1C]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`int4`](types/int4.md) |

## Decompiled C

```c
#include "functions/FUN_140002220/FUN_140002220.h"
#include "types/builtins.h"
#include "functions/FUN_140005D1C/FUN_140005D1C.h"


int4 __cdecl exception_throwing_fixture(int4 param_1)

{
  int4 local_res8 [8];

  if (param_1 < 0) {
    local_res8[0] = param_1;
                    /* WARNING: Subroutine does not return */
    _CxxThrowException(local_res8,(_s__ThrowInfo*)0x140017878);
  }
  return param_1;
}
```
