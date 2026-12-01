# Function `snapshot::pointer_retarget` at `0x140001840`

## Function information

- **Entry address:** `0x140001840`
- **Name:** `snapshot::pointer_retarget`
- **Namespace:** `snapshot`
- **Signature:** `uint4 __cdecl pointer_retarget(void)`
- **Body ranges:** `0x140001840-0x14000187A`
- **Body address count:** `59`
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

- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `17`
- **P-code instructions (operations):** `77`

<details>
<summary>Expand low p-code</summary>

### `0x140001840` `MOV RAX,qword ptr [0x140019030]`

```text
RAX = COPY(ram[0x140019030]:8)
```

### `0x140001847` `MOV RCX,qword ptr [0x140019028]`

```text
RCX = COPY(ram[0x140019028]:8)
```

### `0x14000184E` `TEST RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001851` `JZ 0x140001878`

```text
CBRANCH(ram[0x140001878]:8, ZF)
```

### `0x140001853` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001856` `JZ 0x140001878`

```text
CBRANCH(ram[0x140001878]:8, ZF)
```

### `0x140001858` `MOV EDX,dword ptr [RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDX = COPY(unique_23D00:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000185B` `MOV R8D,dword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R8D = COPY(unique_23D00:4)
R8 = INT_ZEXT(R8D)
```

### `0x14000185F` `CMP EDX,0x11`

```text
unique_78B00:4 = COPY(EDX)
CF = INT_LESS(unique_78B00:4, 0x11:4)
OF = INT_SBORROW(unique_78B00:4, 0x11:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x11:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001862` `JNZ 0x140001873`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140001873]:8, unique_24F00:1)
```

### `0x140001864` `CMP R8D,0x2b`

```text
unique_78B00:4 = COPY(R8D)
CF = INT_LESS(unique_78B00:4, 0x2B:4)
OF = INT_SBORROW(unique_78B00:4, 0x2B:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x2B:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001868` `CMOVZ RAX,RCX`

```text
unique_77200:8 = COPY(RCX)
unique_77300:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000186C]:8, unique_77300:1)
RAX = COPY(unique_77200:8)
```

### `0x14000186C` `MOV qword ptr [0x140019030],RAX`

```text
ram[0x140019030]:8 = COPY(RAX)
```

### `0x140001873` `LEA EAX,[R8 + RDX*0x1]`

```text
unique_9300:8 = INT_MULT(RDX, 0x1:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
EAX = SUBPIECE(unique_9500:8, 0x0:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001877` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140001878` `XOR EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, EAX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000187A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140001840/FUN_140001840.h"
#include "types/builtins.h"
#include "globals/data/snapshot/default.h"

namespace snapshot {

uint4 __cdecl pointer_retarget(void)

{
  uint4 *puVar1;

  if ((retarget_root.next == 0) || (retarget_replacement == 0)) {
    return 0;
  }
  puVar1 = &(retarget_root.next)->value;
  if ((*puVar1 == 0x11) && (retarget_replacement->value == 0x2b)) {
    retarget_root.next = retarget_replacement;
  }
  return retarget_replacement->value + *puVar1;
}
} // namespace snapshot
```
