# Function `abort_path_three` at `0x1400013C0`

## Function information

- **Entry address:** `0x1400013C0`
- **Name:** `abort_path_three`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl abort_path_three(void)`
- **Body ranges:** `0x1400013C0-0x1400013E7`
- **Body address count:** `40`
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

- [engine__abort.md](engine__abort.md) — `engine::abort` at `0x140001340`

### Calling functions

- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `10`
- **P-code instructions (operations):** `50`

<details>
<summary>Expand low p-code</summary>

### `0x1400013C0` `SUB RSP,0x28`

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

### `0x1400013C4` `MOV EAX,dword ptr [0x140019000]`

```text
EAX = COPY(ram[0x140019000]:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400013CA` `CMP EAX,-0x3`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFD:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFD:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFD:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400013CD` `JZ 0x1400013e3`

```text
CBRANCH(ram[0x1400013E3]:8, ZF)
```

### `0x1400013CF` `MOV EAX,dword ptr [0x140019ac4]`

```text
EAX = COPY(ram[0x140019AC4]:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400013D5` `ADD EAX,0x3`

```text
CF = INT_CARRY(EAX, 0x3:4)
OF = INT_SCARRY(EAX, 0x3:4)
EAX = INT_ADD(EAX, 0x3:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400013D8` `MOV dword ptr [0x140019ac4],EAX`

```text
ram[0x140019AC4]:4 = COPY(EAX)
```

### `0x1400013DE` `ADD RSP,0x28`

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

### `0x1400013E2` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400013E3` `CALL 0x140001340`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400013E8:8)
CALL(ram[0x140001340]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400013C0/FUN_1400013C0.h"
#include "types/builtins.h"
#include "functions/FUN_140001340/FUN_140001340.h"
#include "globals/data/engine/default.h"


void_t __cdecl abort_path_three(void)

{
  if (_data == -3) {
                    /* WARNING: Subroutine does not return */
    engine::abort();
  }
  engine::state = engine::state + 3;
  return;
}
```
