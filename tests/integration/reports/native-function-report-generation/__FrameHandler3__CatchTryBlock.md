# Function `__FrameHandler3::CatchTryBlock` at `0x140005E64`

## Function information

- **Entry address:** `0x140005E64`
- **Name:** `__FrameHandler3::CatchTryBlock`
- **Namespace:** `__FrameHandler3`
- **Signature:** `::_s_TryBlockMapEntry* __cdecl CatchTryBlock(::_s_FuncInfo* param_1, int4 param_2)`
- **Body ranges:** `0x140005E64-0x140005EC5`
- **Body address count:** `98`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`

### Calling functions

- [__FrameHandler3__ExecutionInCatch.md](__FrameHandler3__ExecutionInCatch.md) — `__FrameHandler3::ExecutionInCatch` at `0x140005FEC`
- [__FrameHandler3__FrameUnwindToEmptyState.md](__FrameHandler3__FrameUnwindToEmptyState.md) — `__FrameHandler3::FrameUnwindToEmptyState` at `0x140006020`

</details>

## Low p-code

- **Original instructions:** `31`
- **P-code instructions (operations):** `142`

<details>
<summary>Expand low p-code</summary>

### `0x140005E64` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005E69` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005E6E` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005E73` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005E74` `SUB RSP,0x20`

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

### `0x140005E78` `MOV EDI,dword ptr [RCX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RCX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x140005E7B` `MOV ESI,EDX`

```text
ESI = COPY(EDX)
RSI = INT_ZEXT(ESI)
```

### `0x140005E7D` `TEST EDI,EDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EDI, EDI)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005E7F` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x140005E82` `JZ 0x140005eaf`

```text
CBRANCH(ram[0x140005EAF]:8, ZF)
```

### `0x140005E84` `LEA EBX,[RDI + -0x1]`

```text
unique_8F00:8 = INT_ADD(RDI, 0xFFFFFFFFFFFFFFFF:8)
EBX = SUBPIECE(unique_8F00:8, 0x0:4)
RBX = INT_ZEXT(EBX)
```

### `0x140005E87` `MOV EDI,EBX`

```text
EDI = COPY(EBX)
RDI = INT_ZEXT(EDI)
```

### `0x140005E89` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005E8E:8)
CALL(ram[0x140007938]:8)
```

### `0x140005E8E` `LEA RDX,[RBX + RBX*0x4]`

```text
unique_9300:8 = INT_MULT(RBX, 0x4:8)
unique_9500:8 = INT_ADD(RBX, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x140005E92` `MOV RAX,qword ptr [RAX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140005E96` `LEA RCX,[RAX + RDX*0x4]`

```text
unique_9300:8 = INT_MULT(RDX, 0x4:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x140005E9A` `MOVSXD RAX,dword ptr [RBP + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RAX = INT_SEXT(unique_23D00:4)
```

### `0x140005E9E` `ADD RAX,RCX`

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

### `0x140005EA1` `CMP ESI,dword ptr [RAX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x4:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(ESI, unique_7A600:4)
OF = INT_SBORROW(ESI, unique_7A600:4)
unique_7A800:4 = INT_SUB(ESI, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005EA4` `JLE 0x140005eab`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x140005EAB]:8, unique_25F00:1)
```

### `0x140005EA6` `CMP ESI,dword ptr [RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(ESI, unique_7A600:4)
OF = INT_SBORROW(ESI, unique_7A600:4)
unique_7A800:4 = INT_SUB(ESI, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005EA9` `JLE 0x140005eb1`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x140005EB1]:8, unique_25F00:1)
```

### `0x140005EAB` `TEST EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EBX, EBX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005EAD` `JMP 0x140005e82`

```text
BRANCH(ram[0x140005E82]:8)
```

### `0x140005EAF` `XOR EAX,EAX`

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

### `0x140005EB1` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140005EB6` `MOV RBP,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140005EBB` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140005EC0` `ADD RSP,0x20`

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

### `0x140005EC4` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140005EC5` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2` | [`int4`](types/int4.md) |
| Return type | `PdbFunctionType_8480` |
| Parameter `param_1` | `PdbFunctionType_8486` |

## Decompiled C

```c
#include "functions/FUN_140005E64/FUN_140005E64.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140007938/FUN_140007938.h"

namespace __FrameHandler3 {

::_s_TryBlockMapEntry* __cdecl CatchTryBlock(::_s_FuncInfo* param_1, int4 param_2)

{
  vcrt::ptd* pvVar1;
  _s_TryBlockMapEntry* p_Var2;
  uint4 uVar3;

  uVar3 = param_1->nTryBlocks;
  do {
    if (uVar3 == 0) {
      return 0;
    }
    uVar3 = uVar3 - 1;
    pvVar1 = vcrt::getptd();
    p_Var2 = (_s_TryBlockMapEntry*)
             ((int8)param_1->dispTryBlockMap + pvVar1->_ImageBase + (uint8)uVar3 * 0x14);
  } while ((param_2 <= p_Var2->tryHigh) || (p_Var2->catchHigh < param_2));
  return p_Var2;
}
} // namespace __FrameHandler3
```
