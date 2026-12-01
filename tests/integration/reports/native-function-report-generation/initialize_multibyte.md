# Function `initialize_multibyte` at `0x140005990`

## Function information

- **Entry address:** `0x140005990`
- **Name:** `initialize_multibyte`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl initialize_multibyte(void)`
- **Body ranges:** `0x140005990-0x1400059A3`
- **Body address count:** `20`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__initialize_multibyte.md](acrt__initialize_multibyte.md) — `initialize_multibyte` at `0x1400047DC`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `6`
- **P-code instructions (operations):** `36`

<details>
<summary>Expand low p-code</summary>

### `0x140005990` `SUB RSP,0x28`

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

### `0x140005994` `CALL 0x1400047dc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005999:8)
CALL(ram[0x1400047DC]:8)
```

### `0x140005999` `MOVZX EAX,AL`

```text
EAX = INT_ZEXT(AL)
RAX = INT_ZEXT(EAX)
```

### `0x14000599C` `XOR EAX,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000599F` `ADD RSP,0x28`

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

### `0x1400059A3` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |

## Decompiled C

```c
#include "functions/FUN_140005990/FUN_140005990.h"
#include "types/builtins.h"
#include "functions/FUN_1400047DC/FUN_1400047DC.h"


int4 __cdecl initialize_multibyte(void)

{
  bool bVar1;

  bVar1 = acrt::initialize_multibyte();
  return (uint4)bVar1 ^ 1;
}
```
