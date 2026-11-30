# Function `_IsNonwritableInCurrentImagefilt0` at `0x14000DDD0`

## Function information

- **Entry address:** `0x14000DDD0`
- **Name:** `_IsNonwritableInCurrentImagefilt0`
- **Namespace:** `Global`
- **Signature:** `bool _IsNonwritableInCurrentImagefilt0(undefined8* param_1)`
- **Body ranges:** `0x14000DDD0-0x14000DDEE`
- **Body address count:** `31`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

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

- **Original instructions:** `11`
- **P-code instructions (operations):** `55`

<details>
<summary>Expand low p-code</summary>

### `0x14000DDD0` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DDD2` `SUB RSP,0x20`

```text
CF = INT_LESS(RSP, 0x20:8)
OF = INT_SBORROW(RSP, 0x20:8)
RSP = INT_SUB(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DDD6` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DDD9` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x14000DDDC` `XOR ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, ECX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DDDE` `CMP dword ptr [RAX],0xc0000005`

```text
unique_23D00:4 = LOAD(ram, RAX)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xC0000005:4)
OF = INT_SBORROW(unique_78200:4, 0xC0000005:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xC0000005:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DDE4` `SETZ CL`

```text
CL = COPY(ZF)
```

### `0x14000DDE7` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x14000DDE9` `ADD RSP,0x20`

```text
CF = INT_CARRY(RSP, 0x20:8)
OF = INT_SCARRY(RSP, 0x20:8)
RSP = INT_ADD(RSP, 0x20:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DDED` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DDEE` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_14000DDD0/FUN_14000DDD0.h"
#include "types/builtins.h"


bool _IsNonwritableInCurrentImagefilt0(undefined8 *param_1)

{
  return *(int4 *)*param_1 == -0x3ffffffb;
}
```
