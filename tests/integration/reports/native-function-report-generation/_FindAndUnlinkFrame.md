# Function `_FindAndUnlinkFrame` at `0x140006878`

## Function information

- **Entry address:** `0x140006878`
- **Name:** `_FindAndUnlinkFrame`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _FindAndUnlinkFrame(::FrameInfo* param_1)`
- **Body ranges:** `0x140006878-0x1400068C9`
- **Body address count:** `82`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `4`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`

### Calling functions

- [__FrameHandler3__CxxCallCatchBlock.md](__FrameHandler3__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009C5C`
- [__FrameHandler4__CxxCallCatchBlock.md](__FrameHandler4__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009E48`
- [__FrameHandler3__CxxCallCatchBlock____l1__fin1.md](__FrameHandler3__CxxCallCatchBlock____l1__fin1.md) — `fin1` at `0x14000DC17`
- [__FrameHandler4__CxxCallCatchBlock____l1__fin1.md](__FrameHandler4__CxxCallCatchBlock____l1__fin1.md) — `fin1` at `0x14000DCCC`

</details>

## Low p-code

- **Original instructions:** `25`
- **P-code instructions (operations):** `103`

<details>
<summary>Expand low p-code</summary>

### `0x140006878` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000687D` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000687E` `SUB RSP,0x20`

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

### `0x140006882` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x140006885` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000688A:8)
CALL(ram[0x140007938]:8)
```

### `0x14000688A` `CMP RDI,qword ptr [RAX + 0x58]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x58:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RDI, unique_7A900:8)
OF = INT_SBORROW(RDI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000688E` `JNZ 0x1400068c5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400068C5]:8, unique_24F00:1)
```

### `0x140006890` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006895:8)
CALL(ram[0x140007938]:8)
```

### `0x140006895` `MOV RDX,qword ptr [RAX + 0x58]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x58:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x140006899` `TEST RDX,RDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDX, RDX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000689C` `JZ 0x1400068c5`

```text
CBRANCH(ram[0x1400068C5]:8, ZF)
```

### `0x14000689E` `MOV RBX,qword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400068A2` `CMP RDI,RDX`

```text
unique_7A900:8 = COPY(RDX)
CF = INT_LESS(RDI, unique_7A900:8)
OF = INT_SBORROW(RDI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400068A5` `JZ 0x1400068b1`

```text
CBRANCH(ram[0x1400068B1]:8, ZF)
```

### `0x1400068A7` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x1400068AA` `TEST RBX,RBX`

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

### `0x1400068AD` `JZ 0x1400068c5`

```text
CBRANCH(ram[0x1400068C5]:8, ZF)
```

### `0x1400068AF` `JMP 0x14000689e`

```text
BRANCH(ram[0x14000689E]:8)
```

### `0x1400068B1` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400068B6:8)
CALL(ram[0x140007938]:8)
```

### `0x1400068B6` `MOV qword ptr [RAX + 0x58],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x58:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400068BA` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400068BF` `ADD RSP,0x20`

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

### `0x1400068C3` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400068C4` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400068C5` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400068CA:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_8978` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140006878/FUN_140006878.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140007938/FUN_140007938.h"


void_t __cdecl _FindAndUnlinkFrame(::FrameInfo* param_1)

{
  vcrt::ptd* pvVar1;
  bool bVar2;
  FrameInfo* pFVar3;
  FrameInfo* pFVar4;

  pvVar1 = vcrt::getptd();
  if (param_1 == static_cast<FrameInfo*>(pvVar1->_pFrameInfoChain)) {
    pvVar1 = vcrt::getptd();
    pFVar4 = static_cast<FrameInfo*>(static_cast<FrameInfo*>(pvVar1->_pFrameInfoChain));
    while (pFVar4 != 0) {
      pFVar3 = pFVar4->pNext;
      bVar2 = param_1 == pFVar4;
      pFVar4 = pFVar3;
      if (bVar2) {
        pvVar1 = vcrt::getptd();
        pvVar1->_pFrameInfoChain = pFVar3;
        return;
      }
    }
  }
                    /* WARNING: Subroutine does not return */
  abort();
}
```
