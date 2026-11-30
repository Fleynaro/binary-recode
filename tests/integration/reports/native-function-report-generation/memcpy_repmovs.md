# Function `memcpy_repmovs` at `0x1400072A0`

## Function information

- **Entry address:** `0x1400072A0`
- **Name:** `memcpy_repmovs`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl memcpy_repmovs(void)`
- **Body ranges:** `0x1400072A0-0x1400072AF`
- **Body address count:** `16`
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

- [memcpy.md](memcpy.md) — `memcpy` at `0x1400072C0`

</details>

## Low p-code

- **Original instructions:** `9`
- **P-code instructions (operations):** `37`

<details>
<summary>Expand low p-code</summary>

### `0x1400072A0` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400072A1` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400072A2` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x1400072A5` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x1400072A8` `MOV RCX,R8`

```text
RCX = COPY(R8)
```

### `0x1400072AB` `MOVSB.REP RDI,RSI`

```text
unique_26800:1 = INT_EQUAL(RCX, 0x0:8)
CBRANCH(ram[0x1400072AD]:8, unique_26800:1)
RCX = INT_SUB(RCX, 0x1:8)
unique_22300:8 = COPY(RDI)
unique_22400:8 = INT_ADD(RDI, 0x1:8)
unique_22500:8 = INT_ZEXT(DF)
unique_22600:8 = INT_MULT(0x2:8, unique_22500:8)
RDI = INT_SUB(unique_22400:8, unique_22600:8)
unique_20B00:8 = COPY(RSI)
unique_20C00:8 = INT_ADD(RSI, 0x1:8)
unique_20D00:8 = INT_ZEXT(DF)
unique_20E00:8 = INT_MULT(0x2:8, unique_20D00:8)
RSI = INT_SUB(unique_20C00:8, unique_20E00:8)
unique_21000:1 = LOAD(ram, unique_20B00:8)
unique_22800:1 = COPY(unique_21000:1)
STORE(ram, unique_22300:8, unique_22800:1)
BRANCH(ram[0x1400072AB]:8)
```

### `0x1400072AD` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x1400072AE` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400072AF` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400072A0/FUN_1400072A0.h"
#include "types/builtins.h"


void_t __cdecl memcpy_repmovs(void)

{
  undefined1 *in_RCX;
  undefined1 *in_RDX;
  int8 in_R8;

  for (; in_R8 != 0; in_R8 = in_R8 + -1) {
    *in_RCX = *in_RDX;
    in_RDX = in_RDX + 1;
    in_RCX = in_RCX + 1;
  }
  return;
}
```
