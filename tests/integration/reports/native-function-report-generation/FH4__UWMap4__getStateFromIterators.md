# Function `FH4::UWMap4::getStateFromIterators` at `0x14000AB04`

## Function information

- **Entry address:** `0x14000AB04`
- **Name:** `FH4::UWMap4::getStateFromIterators`
- **Namespace:** `FH4::UWMap4`
- **Signature:** `int4 __cdecl getStateFromIterators(::FH4::UWMap4::iterator* param_1, int4 param_2, ::FH4::UWMap4::iterator* param_3, int4 param_4, ::FH4::UWMap4::iterator* param_5)`
- **Body ranges:** `0x14000AB04-0x14000ABB3`
- **Body address count:** `176`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [FH4__UWMap4__ReadEntry.md](FH4__UWMap4__ReadEntry.md) — `FH4::UWMap4::ReadEntry` at `0x14000A97C`

### Calling functions

- [__FrameHandler4__FrameUnwindToState.md](__FrameHandler4__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A470`

</details>

## Low p-code

- **Original instructions:** `51`
- **P-code instructions (operations):** `250`

<details>
<summary>Expand low p-code</summary>

### `0x14000AB04` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AB09` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AB0E` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AB0F` `SUB RSP,0x30`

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

### `0x14000AB13` `MOV RDI,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x14000AB18` `MOV EBX,EDX`

```text
EBX = COPY(EDX)
RBX = INT_ZEXT(EBX)
```

### `0x14000AB1A` `MOV RSI,R8`

```text
RSI = COPY(R8)
```

### `0x14000AB1D` `MOV R10,RCX`

```text
R10 = COPY(RCX)
```

### `0x14000AB20` `MOV RDX,qword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000AB24` `CMP RDX,qword ptr [R8 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RDX, unique_7A900:8)
OF = INT_SBORROW(RDX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AB28` `JA 0x14000aba1`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000ABA1]:8, unique_25400:1)
```

### `0x14000AB2A` `CMP qword ptr [RCX + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RDX)
OF = INT_SBORROW(unique_79A00:8, RDX)
unique_79C00:8 = INT_SUB(unique_79A00:8, RDX)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AB2E` `JA 0x14000aba1`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000ABA1]:8, unique_25400:1)
```

### `0x14000AB30` `MOV RAX,qword ptr [R8 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000AB34` `MOV RCX,RDX`

```text
RCX = COPY(RDX)
```

### `0x14000AB37` `SUB RCX,qword ptr [R10 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R10, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
CF = INT_LESS(RCX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
OF = INT_SBORROW(RCX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = INT_SUB(RCX, unique_23E00:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AB3B` `SUB RAX,RDX`

```text
CF = INT_LESS(RAX, RDX)
OF = INT_SBORROW(RAX, RDX)
RAX = INT_SUB(RAX, RDX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AB3E` `CMP RCX,RAX`

```text
unique_7A900:8 = COPY(RAX)
CF = INT_LESS(RCX, unique_7A900:8)
OF = INT_SBORROW(RCX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RCX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AB41` `JGE 0x14000ab70`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x14000AB70]:8, unique_25C00:1)
```

### `0x14000AB43` `MOVUPS XMM0, xmmword ptr [R10]`

```text
unique_D700:16 = LOAD(ram, R10)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000AB47` `MOVUPS xmmword ptr [RSP + 0x20], XMM0`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_9D00:8, unique_D700:16)
```

### `0x14000AB4C` `CMP RDX,qword ptr [R10 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R10, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_7A900:8 = COPY(unique_23E00:8)
CF = INT_LESS(RDX, unique_7A900:8)
OF = INT_SBORROW(RDX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AB50` `JBE 0x14000ab9d`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000AB9D]:8, unique_25100:1)
```

### `0x14000AB52` `MOV RCX,qword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000AB57` `LEA RDX,[RSP + 0x28]`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x14000AB5C` `CALL 0x14000a97c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AB61:8)
CALL(ram[0x14000A97C]:8)
```

### `0x14000AB61` `MOV RAX,qword ptr [RSP + 0x28]`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000AB66` `INC EBX`

```text
OF = INT_SCARRY(EBX, 0x1:4)
EBX = INT_ADD(EBX, 0x1:4)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AB68` `CMP qword ptr [RDI + 0x8],RAX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RAX)
OF = INT_SBORROW(unique_79A00:8, RAX)
unique_79C00:8 = INT_SUB(unique_79A00:8, RAX)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AB6C` `JA 0x14000ab52`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000AB52]:8, unique_25400:1)
```

### `0x14000AB6E` `JMP 0x14000ab9d`

```text
BRANCH(ram[0x14000AB9D]:8)
```

### `0x14000AB70` `MOV EBX,R9D`

```text
EBX = COPY(R9D)
RBX = INT_ZEXT(EBX)
```

### `0x14000AB73` `MOVUPS XMM0, xmmword ptr [RDI]`

```text
unique_D700:16 = LOAD(ram, RDI)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000AB76` `MOVUPS xmmword ptr [RSP + 0x20], XMM0`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_9D00:8, unique_D700:16)
```

### `0x14000AB7B` `CMP qword ptr [R8 + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RDX)
OF = INT_SBORROW(unique_79A00:8, RDX)
unique_79C00:8 = INT_SUB(unique_79A00:8, RDX)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AB7F` `JBE 0x14000ab9d`

```text
unique_25100:1 = BOOL_OR(CF, ZF)
CBRANCH(ram[0x14000AB9D]:8, unique_25100:1)
```

### `0x14000AB81` `MOV RCX,qword ptr [RSP + 0x20]`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000AB86` `LEA RDX,[RSP + 0x28]`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x14000AB8B` `CALL 0x14000a97c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AB90:8)
CALL(ram[0x14000A97C]:8)
```

### `0x14000AB90` `MOV RCX,qword ptr [RSP + 0x28]`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000AB95` `DEC EBX`

```text
OF = INT_SBORROW(EBX, 0x1:4)
EBX = INT_SUB(EBX, 0x1:4)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AB97` `CMP qword ptr [RSI + 0x8],RCX`

```text
unique_8F00:8 = INT_ADD(RSI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RCX)
OF = INT_SBORROW(unique_79A00:8, RCX)
unique_79C00:8 = INT_SUB(unique_79A00:8, RCX)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AB9B` `JA 0x14000ab81`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000AB81]:8, unique_25400:1)
```

### `0x14000AB9D` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x14000AB9F` `JMP 0x14000aba4`

```text
BRANCH(ram[0x14000ABA4]:8)
```

### `0x14000ABA1` `OR EAX,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_OR(EAX, 0xFFFFFFFF:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000ABA4` `MOV RBX,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000ABA9` `MOV RSI,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000ABAE` `ADD RSP,0x30`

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

### `0x14000ABB2` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000ABB3` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2`<br>Parameter `param_4`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_1`<br>Parameter `param_3`<br>Parameter `param_5` | `PdbFunctionType_8407` |

## Decompiled C

```c
#include "functions/FUN_14000AB04/FUN_14000AB04.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "functions/FUN_14000A97C/FUN_14000A97C.h"

namespace FH4 {
namespace UWMap4 {

int4 __cdecl getStateFromIterators(::FH4::UWMap4::iterator* param_1, int4 param_2, ::FH4::UWMap4::iterator* param_3, int4 param_4, ::FH4::UWMap4::iterator* param_5)

{
  uint1* puVar1;
  FH4::UWMap4_* pFVar2;
  uint1* puStack_10;

  puVar1 = param_5->_currEntry;
  if ((param_3->_currEntry < puVar1) || (puVar1 < param_1->_currEntry)) {
    param_2 = -1;
  }
  else if ((int8)puVar1 - (int8)param_1->_currEntry < (int8)param_3->_currEntry - (int8)puVar1) {
    pFVar2 = param_1->_UWMap;
    puStack_10 = param_1->_currEntry;
    if (param_1->_currEntry < puVar1) {
      do {
        FH4::UWMap4::ReadEntry(pFVar2,&puStack_10);
        param_2 = param_2 + 1;
      } while (puStack_10 < param_5->_currEntry);
    }
  }
  else {
    pFVar2 = param_5->_UWMap;
    puStack_10 = param_5->_currEntry;
    param_2 = param_4;
    if (puVar1 < param_3->_currEntry) {
      do {
        FH4::UWMap4::ReadEntry(pFVar2,&puStack_10);
        param_2 = param_4 + -1;
        param_4 = param_2;
      } while (puStack_10 < param_3->_currEntry);
    }
  }
  return param_2;
}
} // namespace UWMap4
} // namespace FH4
```
