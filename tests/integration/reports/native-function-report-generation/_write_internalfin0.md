# Function `_write_internalfin0` at `0x14000DE73`

## Function information

- **Entry address:** `0x14000DE73`
- **Name:** `_write_internalfin0`
- **Namespace:** `Global`
- **Signature:** `void_t _write_internalfin0(::undefined8 param_1, int8 param_2)`
- **Body ranges:** `0x14000DE73-0x14000DE88`
- **Body address count:** `22`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__lowio_unlock_fh.md](acrt__lowio_unlock_fh.md) — `lowio_unlock_fh` at `0x14000C0D0`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `7`
- **P-code instructions (operations):** `31`

<details>
<summary>Expand low p-code</summary>

### `0x14000DE73` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DE75` `SUB RSP,0x30`

```text
CF = INT_LESS(RSP, 0x30:8)
OF = INT_SBORROW(RSP, 0x30:8)
RSP = INT_SUB(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DE79` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DE7C` `MOV ECX,dword ptr [RBP + 0x60]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x60:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000DE7F` `ADD RSP,0x30`

```text
CF = INT_CARRY(RSP, 0x30:8)
OF = INT_SCARRY(RSP, 0x30:8)
RSP = INT_ADD(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DE83` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DE84` `JMP 0x14000c0d0`

```text
BRANCH(ram[0x14000C0D0]:8)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_14000DE73/FUN_14000DE73.h"
#include "types/builtins.h"
#include "functions/FUN_14000C0D0/FUN_14000C0D0.h"


void_t _write_internalfin0(::undefined8 param_1, int8 param_2)

{
  acrt::lowio_unlock_fh(*(int4 *)(param_2 + 0x60));
  return;
}
```
