# Function `_CallSETranslator___FrameHandler4::__l1::filt0` at `0x14000DA8F`

## Function information

- **Entry address:** `0x14000DA8F`
- **Name:** `_CallSETranslator___FrameHandler4::__l1::filt0`
- **Namespace:** `_CallSETranslator___FrameHandler4::__l1`
- **Signature:** `::undefined8 filt0(::undefined8 param_1, int8 param_2)`
- **Body ranges:** `0x14000DA8F-0x14000DB3E`
- **Body address count:** `176`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`
- [__InternalCxxFrameHandlerWrapper___FrameHandler4.md](__InternalCxxFrameHandlerWrapper___FrameHandler4.md) — `__InternalCxxFrameHandlerWrapper___FrameHandler4_` at `0x140009980`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `42`
- **P-code instructions (operations):** `170`

<details>
<summary>Expand low p-code</summary>

### `0x14000DA8F` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DA91` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DA92` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DA93` `SUB RSP,0x40`

```text
CF = INT_LESS(RSP, 0x40:8)
OF = INT_SBORROW(RSP, 0x40:8)
RSP = INT_SUB(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DA97` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DA9A` `MOV qword ptr [RBP + 0x50],RCX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x50:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DA9E` `MOV qword ptr [RBP + 0x48],RCX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x48:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DAA2` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DAA7:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DAA7` `MOV RCX,qword ptr [RBP + 0x80]`

```text
unique_9100:8 = INT_ADD(RBP, 0x80:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DAAE` `MOV qword ptr [RAX + 0x70],RCX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x70:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DAB2` `MOV RDI,qword ptr [RBP + 0x98]`

```text
unique_9100:8 = INT_ADD(RBP, 0x98:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RDI = COPY(unique_23E00:8)
```

### `0x14000DAB9` `MOV RBX,qword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000DABD` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DAC2:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DAC2` `MOV qword ptr [RAX + 0x60],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DAC6` `MOV RAX,qword ptr [RBP + 0x48]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x48:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000DACA` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x14000DACD` `MOV RBX,qword ptr [RCX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000DAD1` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DAD6:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DAD6` `MOV qword ptr [RAX + 0x68],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x68:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DADA` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DADF:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DADF` `MOV ECX,dword ptr [RBP + 0xb8]`

```text
unique_9100:8 = INT_ADD(RBP, 0xB8:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000DAE5` `MOV dword ptr [RAX + 0x78],ECX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x78:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000DAE8` `MOV RCX,qword ptr [RBP + 0x48]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x48:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DAEC` `MOV byte ptr [RSP + 0x38],0x1`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x14000DAF1` `AND qword ptr [RSP + 0x30],0x0`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DAF7` `AND dword ptr [RSP + 0x28],0x0`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_9D00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DAFC` `MOV RAX,qword ptr [RBP + 0xa0]`

```text
unique_9100:8 = INT_ADD(RBP, 0xA0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000DB03` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000DB08` `MOV R9,RDI`

```text
R9 = COPY(RDI)
```

### `0x14000DB0B` `MOV R8,qword ptr [RBP + 0x90]`

```text
unique_9100:8 = INT_ADD(RBP, 0x90:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
R8 = COPY(unique_23E00:8)
```

### `0x14000DB12` `MOV RDX,qword ptr [RBP + 0x88]`

```text
unique_9100:8 = INT_ADD(RBP, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000DB19` `MOV RCX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RCX = COPY(unique_23E00:8)
```

### `0x14000DB1C` `CALL 0x140009980`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DB21:8)
CALL(ram[0x140009980]:8)
```

### `0x14000DB21` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DB26:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DB26` `AND qword ptr [RAX + 0x70],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0x70:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_8F00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DB2B` `MOV dword ptr [RBP + 0x40],0x1`

```text
unique_8F00:8 = INT_ADD(RBP, 0x40:8)
unique_D400:4 = COPY(0x1:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000DB32` `MOV EAX,0x1`

```text
RAX = COPY(0x1:8)
```

### `0x14000DB37` `ADD RSP,0x40`

```text
CF = INT_CARRY(RSP, 0x40:8)
OF = INT_SCARRY(RSP, 0x40:8)
RSP = INT_ADD(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DB3B` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000DB3C` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DB3D` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000DB3E` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_14000DA8F/FUN_14000DA8F.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140007938/FUN_140007938.h"
#include "functions/FUN_140009980/FUN_140009980.h"

namespace _CallSETranslator___FrameHandler4 {
namespace __l1 {

::undefined8 filt0(::undefined8 param_1, int8 param_2)

{
  vcrt::ptd* pvVar1;
  _xDISPATCHER_CONTEXT* p_Var2;
  uint8 uVar3;

  *(undefined8 *)(param_2 + 0x50) = param_1;
  *(undefined8 *)(param_2 + 0x48) = param_1;
  pvVar1 = vcrt::getptd();
  pvVar1->_pForeignException = *(void_t* *)(param_2 + 0x80);
  p_Var2 = *(_xDISPATCHER_CONTEXT* *)(param_2 + 0x98);
  uVar3 = p_Var2->ImageBase;
  pvVar1 = vcrt::getptd();
  pvVar1->_ImageBase = uVar3;
  uVar3 = *(uint8 *)(**(int8 **)(param_2 + 0x48) + 0x38);
  pvVar1 = vcrt::getptd();
  pvVar1->_ThrowImageBase = uVar3;
  pvVar1 = vcrt::getptd();
  pvVar1->_CatchStateInParent = *(int4 *)(param_2 + 0xb8);
  __InternalCxxFrameHandlerWrapper___FrameHandler4_
            ((EHExceptionRecord_*)**(undefined8 **)(param_2 + 0x48),*(uint8* *)(param_2 + 0x88),
             *(_CONTEXT* *)(param_2 + 0x90),p_Var2,*(FH4::FuncInfo4* *)(param_2 + 0xa0),0,
             static_cast<uint8*>(nullptr),1);
  pvVar1 = vcrt::getptd();
  pvVar1->_pForeignException = 0;
  *(undefined4 *)(param_2 + 0x40) = 1;
  return 1;
}
} // namespace __l1
} // namespace _CallSETranslator___FrameHandler4
```
