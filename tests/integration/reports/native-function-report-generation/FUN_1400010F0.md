# Function `callback_rotate` at `0x1400010F0`

## Function information

- **Entry address:** `0x1400010F0`
- **Name:** `callback_rotate`
- **Namespace:** `Global`
- **Signature:** `uint4 __cdecl callback_rotate(uint4 param_1)`
- **Body ranges:** `0x1400010F0-0x1400010F5`
- **Body address count:** `6`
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

- **Original instructions:** `3`
- **P-code instructions (operations):** `29`

<details>
<summary>Expand low p-code</summary>

### `0x1400010F0` `ROL ECX,0x3`

```text
unique_B9200:4 = INT_AND(0x3:4, 0x1F:4)
unique_B9300:4 = INT_LEFT(ECX, unique_B9200:4)
unique_B9400:4 = INT_SUB(0x20:4, unique_B9200:4)
unique_B9500:4 = INT_RIGHT(ECX, unique_B9400:4)
ECX = INT_OR(unique_B9300:4, unique_B9500:4)
unique_5A500:1 = INT_EQUAL(unique_B9200:4, 0x0:4)
unique_5A600:4 = INT_AND(ECX, 0x1:4)
unique_5A700:1 = INT_NOTEQUAL(unique_5A600:4, 0x0:4)
unique_0:1 = COPY(unique_5A500:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5A500:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5A700:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5A800:1 = INT_EQUAL(unique_B9200:4, 0x1:4)
unique_5A900:1 = INT_SLESS(ECX, 0x0:4)
unique_5AA00:1 = INT_XOR(CF, unique_5A900:1)
unique_0:1 = COPY(unique_5A800:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5AA00:1)
unique_200:1 = BOOL_NEGATE(unique_5A800:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
RCX = INT_ZEXT(ECX)
```

### `0x1400010F3` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x1400010F5` `RET`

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
#include "functions/FUN_1400010F0/FUN_1400010F0.h"
#include "types/builtins.h"


uint4 __cdecl callback_rotate(uint4 param_1)

{
  return param_1 << 3 | param_1 >> 0x1d;
}
```
