# Function `memset_repstos` at `0x140006A80`

## Function information

- **Entry address:** `0x140006A80`
- **Name:** `memset_repstos`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl memset_repstos(void)`
- **Body ranges:** `0x140006A80-0x140006A8F`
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

- [memset.md](memset.md) — `memset` at `0x140006AA0`

</details>

## Low p-code

- **Original instructions:** `8`
- **P-code instructions (operations):** `26`

<details>
<summary>Expand low p-code</summary>

### `0x140006A80` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140006A81` `MOV EAX,EDX`

```text
EAX = COPY(EDX)
RAX = INT_ZEXT(EAX)
```

### `0x140006A83` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x140006A86` `MOV RCX,R8`

```text
RCX = COPY(R8)
```

### `0x140006A89` `STOSB.REP RDI`

```text
unique_26800:1 = INT_EQUAL(RCX, 0x0:8)
CBRANCH(ram[0x140006A8B]:8, unique_26800:1)
RCX = INT_SUB(RCX, 0x1:8)
unique_22300:8 = COPY(RDI)
unique_22400:8 = INT_ADD(RDI, 0x1:8)
unique_22500:8 = INT_ZEXT(DF)
unique_22600:8 = INT_MULT(0x2:8, unique_22500:8)
RDI = INT_SUB(unique_22400:8, unique_22600:8)
unique_22800:1 = COPY(AL)
STORE(ram, unique_22300:8, unique_22800:1)
BRANCH(ram[0x140006A89]:8)
```

### `0x140006A8B` `MOV RAX,R9`

```text
RAX = COPY(R9)
```

### `0x140006A8E` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140006A8F` `RET`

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
#include "functions/FUN_140006A80/FUN_140006A80.h"
#include "types/builtins.h"


void_t __cdecl memset_repstos(void)

{
  undefined1 *in_RCX;
  undefined1 in_RDX;
  int8 in_R8;

  for (; in_R8 != 0; in_R8 = in_R8 + -1) {
    *in_RCX = in_RDX;
    in_RCX = in_RCX + 1;
  }
  return;
}
```
