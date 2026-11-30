# Function `__AdjustPointer` at `0x140006ECC`

## Function information

- **Entry address:** `0x140006ECC`
- **Name:** `__AdjustPointer`
- **Namespace:** `Global`
- **Signature:** `void_t* __cdecl __AdjustPointer(void_t* param_1, ::PMD* param_2)`
- **Body ranges:** `0x140006ECC-0x140006EEE`
- **Body address count:** `35`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `4`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [BuildCatchObjectHelperInternal___FrameHandler3.md](BuildCatchObjectHelperInternal___FrameHandler3.md) — `BuildCatchObjectHelperInternal___FrameHandler3` at `0x140007C18`
- [BuildCatchObjectHelperInternal___FrameHandler4.md](BuildCatchObjectHelperInternal___FrameHandler4.md) — `BuildCatchObjectHelperInternal___FrameHandler4` at `0x140007E18`
- [BuildCatchObjectInternal___FrameHandler3.md](BuildCatchObjectInternal___FrameHandler3.md) — `BuildCatchObjectInternal___FrameHandler3` at `0x14000801C`
- [BuildCatchObjectInternal___FrameHandler4.md](BuildCatchObjectInternal___FrameHandler4.md) — `BuildCatchObjectInternal___FrameHandler4` at `0x1400080DC`

</details>

## Low p-code

- **Original instructions:** `11`
- **P-code instructions (operations):** `60`

<details>
<summary>Expand low p-code</summary>

### `0x140006ECC` `MOVSXD RAX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x140006ECF` `ADD RAX,RCX`

```text
CF = INT_CARRY(RAX, RCX)
OF = INT_SCARRY(RAX, RCX)
RAX = INT_ADD(RAX, RCX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006ED2` `CMP dword ptr [RDX + 0x4],0x0`

```text
unique_8F00:8 = INT_ADD(RDX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x0:4)
OF = INT_SBORROW(unique_78B00:4, 0x0:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x0:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006ED6` `JL 0x140006eee`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x140006EEE]:8, unique_25A00:1)
```

### `0x140006ED8` `MOVSXD R9,dword ptr [RDX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R9 = INT_SEXT(unique_23D00:4)
```

### `0x140006EDC` `MOVSXD RDX,dword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x140006EE0` `MOV RCX,qword ptr [R9 + RCX*0x1]`

```text
unique_9300:8 = INT_MULT(RCX, 0x1:8)
unique_9500:8 = INT_ADD(R9, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x140006EE4` `MOVSXD R8,dword ptr [RDX + RCX*0x1]`

```text
unique_9300:8 = INT_MULT(RCX, 0x1:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
unique_23D00:4 = LOAD(ram, unique_9500:8)
R8 = INT_SEXT(unique_23D00:4)
```

### `0x140006EE8` `ADD R8,R9`

```text
CF = INT_CARRY(R8, R9)
OF = INT_SCARRY(R8, R9)
R8 = INT_ADD(R8, R9)
SF = INT_SLESS(R8, 0x0:8)
ZF = INT_EQUAL(R8, 0x0:8)
unique_58300:8 = INT_AND(R8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006EEB` `ADD RAX,R8`

```text
CF = INT_CARRY(RAX, R8)
OF = INT_SCARRY(RAX, R8)
RAX = INT_ADD(RAX, R8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006EEE` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2` | `PdbFunctionType_9315` |
| Parameter `param_1`<br>Return type | `PdbVoidPointer` |

## Decompiled C

```c
#include "functions/FUN_140006ECC/FUN_140006ECC.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"


void_t* __cdecl __AdjustPointer(void_t* param_1, ::PMD* param_2)

{
  void_t* pvVar1;

  pvVar1 = (void_t*)((int8)param_2->mdisp + (int8)param_1);
  if (-1 < param_2->pdisp) {
    pvVar1 = (void_t*)((int8)pvVar1 +
                      (int8)*(int4 *)((int8)param_2->vdisp +
                                     *(int8 *)((int8)param_2->pdisp + (int8)param_1)) +
                      (int8)param_2->pdisp);
  }
  return pvVar1;
}
```
