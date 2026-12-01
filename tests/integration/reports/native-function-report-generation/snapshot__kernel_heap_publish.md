# Function `snapshot::kernel_heap_publish` at `0x140001500`

## Function information

- **Entry address:** `0x140001500`
- **Name:** `snapshot::kernel_heap_publish`
- **Namespace:** `snapshot`
- **Signature:** `uint4 __cdecl kernel_heap_publish(void)`
- **Body ranges:** `0x140001500-0x14000153C`
- **Body address count:** `61`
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

- **Original instructions:** `16`
- **P-code instructions (operations):** `74`

<details>
<summary>Expand low p-code</summary>

### `0x140001500` `SUB RSP,0x28`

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

### `0x140001504` `MOV EDX,0x8`

```text
RDX = COPY(0x8:8)
```

### `0x140001509` `LEA ECX,[RDX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x38:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000150C` `CALL qword ptr [0x14000e018]`

```text
unique_75000:8 = COPY(ram[0x14000E018]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001512:8)
CALLIND(unique_75000:8)
```

### `0x140001512` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x140001515` `TEST RAX,RAX`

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

### `0x140001518` `JNZ 0x14000151f`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000151F]:8, unique_24F00:1)
```

### `0x14000151A` `ADD RSP,0x28`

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

### `0x14000151E` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000151F` `MOV dword ptr [RAX],0x345`

```text
unique_D400:4 = COPY(0x345:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x140001525` `MOV dword ptr [RAX + 0x4],0x789`

```text
unique_8F00:8 = INT_ADD(RAX, 0x4:8)
unique_D400:4 = COPY(0x789:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000152C` `MOV qword ptr [0x140019ab0],RCX`

```text
ram[0x140019AB0]:8 = COPY(RCX)
```

### `0x140001533` `MOV EAX,dword ptr [RAX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140001536` `XOR EAX,dword ptr [RCX]`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23D00:4 = LOAD(ram, RCX)
EAX = INT_XOR(EAX, unique_23D00:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001538` `ADD RSP,0x28`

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

### `0x14000153C` `RET`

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
#include "functions/FUN_140001500/FUN_140001500.h"
#include "types/builtins.h"
#include "globals/data/snapshot/default.h"

namespace snapshot {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint4 __cdecl kernel_heap_publish(void)

{
  SnapshotFileTime* pSVar1;

  pSVar1 = static_cast<SnapshotFileTime*>(__imp_LocalAlloc(0x40,8));
  if (pSVar1 == 0) {
    return 0;
  }
  pSVar1->low_date_time = 0x345;
  pSVar1->high_date_time = 0x789;
  _bss = pSVar1;
  return pSVar1->high_date_time ^ pSVar1->low_date_time;
}
} // namespace snapshot
```
