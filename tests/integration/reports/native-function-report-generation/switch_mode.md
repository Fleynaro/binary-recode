# Function `switch_mode` at `0x1400011E0`

## Function information

- **Entry address:** `0x1400011E0`
- **Name:** `switch_mode`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl switch_mode(int4 param_1)`
- **Body ranges:** `0x1400011E0-0x140001230`
- **Body address count:** `81`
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

- [engine__tick.md](engine__tick.md) — `tick` at `0x1400018B0`

</details>

## Low p-code

- **Original instructions:** `25`
- **P-code instructions (operations):** `67`

<details>
<summary>Expand low p-code</summary>

### `0x1400011E0` `CMP ECX,0x7`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0x7:4)
OF = INT_SBORROW(unique_78B00:4, 0x7:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x7:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400011E3` `JA 0x14000122b`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000122B]:8, unique_25400:1)
```

### `0x1400011E5` `MOVSXD RAX,ECX`

```text
RAX = INT_SEXT(ECX)
```

### `0x1400011E8` `LEA RDX,[0x140000000]`

```text
RDX = COPY(0x140000000:8)
```

### `0x1400011EF` `MOV ECX,dword ptr [RDX + RAX*0x4 + 0x1234]`

```text
unique_A700:8 = INT_ADD(0x1234:8, RDX)
unique_A800:8 = INT_MULT(RAX, 0x4:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23D00:4 = LOAD(ram, unique_AA00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400011F6` `ADD RCX,RDX`

```text
CF = INT_CARRY(RCX, RDX)
OF = INT_SCARRY(RCX, RDX)
RCX = INT_ADD(RCX, RDX)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400011F9` `JMP RCX`

```text
BRANCHIND(RCX)
```

### `0x1400011FB` `MOV EAX,0xa`

```text
RAX = COPY(0xA:8)
```

### `0x140001200` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140001201` `MOV EAX,0x14`

```text
RAX = COPY(0x14:8)
```

### `0x140001206` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140001207` `MOV EAX,0x1e`

```text
RAX = COPY(0x1E:8)
```

### `0x14000120C` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000120D` `MOV EAX,0x28`

```text
RAX = COPY(0x28:8)
```

### `0x140001212` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140001213` `MOV EAX,0x32`

```text
RAX = COPY(0x32:8)
```

### `0x140001218` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140001219` `MOV EAX,0x3c`

```text
RAX = COPY(0x3C:8)
```

### `0x14000121E` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000121F` `MOV EAX,0x46`

```text
RAX = COPY(0x46:8)
```

### `0x140001224` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140001225` `MOV EAX,0x50`

```text
RAX = COPY(0x50:8)
```

### `0x14000122A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000122B` `MOV EAX,0xffffffff`

```text
RAX = COPY(0xFFFFFFFF:8)
```

### `0x140001230` `RET`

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
#include "functions/FUN_1400011E0/FUN_1400011E0.h"
#include "types/builtins.h"


int4 __cdecl switch_mode(int4 param_1)

{
  switch(param_1) {
  case 0:
    return 10;
  case 1:
    return 0x14;
  case 2:
    return 0x1e;
  case 3:
    return 0x28;
  case 4:
    return 0x32;
  case 5:
    return 0x3c;
  case 6:
    return 0x46;
  case 7:
    return 0x50;
  default:
    return -1;
  }
}
```
