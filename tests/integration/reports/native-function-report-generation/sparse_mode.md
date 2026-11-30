# Function `sparse_mode` at `0x140001260`

## Function information

- **Entry address:** `0x140001260`
- **Name:** `sparse_mode`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl sparse_mode(int4 param_1)`
- **Body ranges:** `0x140001260-0x140001286`
- **Body address count:** `39`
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

- **Original instructions:** `13`
- **P-code instructions (operations):** `60`

<details>
<summary>Expand low p-code</summary>

### `0x140001260` `CMP ECX,-0x64`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFF9C:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFF9C:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFF9C:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001263` `JZ 0x140001281`

```text
CBRANCH(ram[0x140001281]:8, ZF)
```

### `0x140001265` `CMP ECX,0x4d`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0x4D:4)
OF = INT_SBORROW(unique_78B00:4, 0x4D:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x4D:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001268` `JZ 0x14000127b`

```text
CBRANCH(ram[0x14000127B]:8, ZF)
```

### `0x14000126A` `XOR EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_XOR(EDX, EDX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000126C` `MOV EAX,0x3`

```text
RAX = COPY(0x3:8)
```

### `0x140001271` `CMP ECX,0x3e8`

```text
unique_78200:4 = COPY(ECX)
CF = INT_LESS(unique_78200:4, 0x3E8:4)
OF = INT_SBORROW(unique_78200:4, 0x3E8:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x3E8:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001277` `CMOVNZ EAX,EDX`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
unique_77000:4 = COPY(EDX)
RAX = INT_ZEXT(EAX)
unique_77100:1 = BOOL_NEGATE(unique_24F00:1)
CBRANCH(ram[0x14000127A]:8, unique_77100:1)
EAX = COPY(unique_77000:4)
```

### `0x14000127A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000127B` `MOV EAX,0x2`

```text
RAX = COPY(0x2:8)
```

### `0x140001280` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140001281` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x140001286` `RET`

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
#include "functions/FUN_140001260/FUN_140001260.h"
#include "types/builtins.h"


int4 __cdecl sparse_mode(int4 param_1)

{
  int4 iVar1;

  if (param_1 == -100) {
    return 1;
  }
  if (param_1 == 0x4d) {
    return 2;
  }
  iVar1 = 3;
  if (param_1 != 1000) {
    iVar1 = 0;
  }
  return iVar1;
}
```
