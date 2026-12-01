# Function `snapshot::kernel_heap_graph_publish` at `0x140001550`

## Function information

- **Entry address:** `0x140001550`
- **Name:** `snapshot::kernel_heap_graph_publish`
- **Namespace:** `snapshot`
- **Signature:** `uint4 __cdecl kernel_heap_graph_publish(void)`
- **Body ranges:** `0x140001550-0x1400015AB`
- **Body address count:** `92`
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

- **Original instructions:** `27`
- **P-code instructions (operations):** `116`

<details>
<summary>Expand low p-code</summary>

### `0x140001550` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140001552` `SUB RSP,0x20`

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

### `0x140001556` `MOV EDX,0x10`

```text
RDX = COPY(0x10:8)
```

### `0x14000155B` `LEA ECX,[RDX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x30:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000155E` `CALL qword ptr [0x14000e018]`

```text
unique_75000:8 = COPY(ram[0x14000E018]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001564:8)
CALLIND(unique_75000:8)
```

### `0x140001564` `MOV EDX,0x10`

```text
RDX = COPY(0x10:8)
```

### `0x140001569` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x14000156C` `LEA ECX,[RDX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x30:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000156F` `CALL qword ptr [0x14000e018]`

```text
unique_75000:8 = COPY(ram[0x14000E018]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001575:8)
CALLIND(unique_75000:8)
```

### `0x140001575` `TEST RBX,RBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RBX, RBX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001578` `JZ 0x1400015a4`

```text
CBRANCH(ram[0x1400015A4]:8, ZF)
```

### `0x14000157A` `TEST RAX,RAX`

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

### `0x14000157D` `JZ 0x1400015a4`

```text
CBRANCH(ram[0x1400015A4]:8, ZF)
```

### `0x14000157F` `MOV dword ptr [RBX],0x135`

```text
unique_D400:4 = COPY(0x135:4)
STORE(ram, RBX, unique_D400:4)
```

### `0x140001585` `MOV dword ptr [RAX],0x246`

```text
unique_D400:4 = COPY(0x246:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x14000158B` `MOV qword ptr [RBX + 0x8],RAX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000158F` `MOV qword ptr [0x140019ab8],RBX`

```text
ram[0x140019AB8]:8 = COPY(RBX)
```

### `0x140001596` `MOV RAX,qword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000159A` `MOV EAX,dword ptr [RAX]`

```text
unique_23D00:4 = LOAD(ram, RAX)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000159C` `XOR EAX,dword ptr [RBX]`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23D00:4 = LOAD(ram, RBX)
EAX = INT_XOR(EAX, unique_23D00:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000159E` `ADD RSP,0x20`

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

### `0x1400015A2` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x1400015A3` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400015A4` `XOR EAX,EAX`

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

### `0x1400015A6` `ADD RSP,0x20`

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

### `0x1400015AA` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x1400015AB` `RET`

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
#include "functions/FUN_140001550/FUN_140001550.h"
#include "types/builtins.h"
#include "globals/data/snapshot/default.h"

namespace snapshot {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint4 __cdecl kernel_heap_graph_publish(void)

{
  SnapshotHeapNode* pSVar1;
  SnapshotHeapNode* pSVar2;

  pSVar1 = static_cast<SnapshotHeapNode*>(__imp_LocalAlloc(0x40,0x10));
  pSVar2 = static_cast<SnapshotHeapNode*>(__imp_LocalAlloc(0x40,0x10));
  if ((pSVar1 == 0) || (pSVar2 == 0)) {
    return 0;
  }
  pSVar1->value = 0x135;
  pSVar2->value = 0x246;
  pSVar1->next = pSVar2;
  heap_graph_published = pSVar1;
  return pSVar1->next->value ^ pSVar1->value;
}
} // namespace snapshot
```
