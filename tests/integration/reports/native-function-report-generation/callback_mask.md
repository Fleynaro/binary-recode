# Function `callback_mask` at `0x140001100`

## Function information

- **Entry address:** `0x140001100`
- **Name:** `callback_mask`
- **Namespace:** `Global`
- **Signature:** `uint4 __cdecl callback_mask(uint4 param_1)`
- **Body ranges:** `0x140001100-0x14000110E`
- **Body address count:** `15`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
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
- **P-code instructions (operations):** `25`

<details>
<summary>Expand low p-code</summary>

### `0x140001100` `XOR ECX,0xffa5a5a5`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, 0xFFA5A5A5:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001106` `AND ECX,0xffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0xFFFFFF:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000110C` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x14000110E` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140001100/FUN_140001100.h"
#include "types/builtins.h"


uint4 __cdecl callback_mask(uint4 param_1)

{
  return (param_1 ^ 0xffa5a5a5) & 0xffffff;
}
```
