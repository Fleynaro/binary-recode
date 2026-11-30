# Function `BuildCatchObjectInternal___FrameHandler3` at `0x14000801C`

## Function information

- **Entry address:** `0x14000801C`
- **Name:** `BuildCatchObjectInternal___FrameHandler3`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl BuildCatchObjectInternal___FrameHandler3(::EHExceptionRecord_* param_1, void_t* param_2, ::_s_HandlerType* param_3, ::_s_CatchableType* param_4)`
- **Body ranges:** `0x14000801C-0x1400080D5`
- **Body address count:** `186`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `5`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_GetThrowImageBase.md](_GetThrowImageBase.md) — `_GetThrowImageBase` at `0x1400068E0`
- [__AdjustPointer.md](__AdjustPointer.md) — `__AdjustPointer` at `0x140006ECC`
- [BuildCatchObjectHelperInternal___FrameHandler3.md](BuildCatchObjectHelperInternal___FrameHandler3.md) — `BuildCatchObjectHelperInternal___FrameHandler3` at `0x140007C18`
- [_CallMemberFunction1.md](_CallMemberFunction1.md) — `_CallMemberFunction1` at `0x14000AA18`
- [_CallMemberFunction2.md](_CallMemberFunction2.md) — `_CallMemberFunction2` at `0x14000AA24`

### Calling functions

- [CatchIt___FrameHandler3.md](CatchIt___FrameHandler3.md) — `CatchIt___FrameHandler3` at `0x1400081A0`

</details>

## Low p-code

- **Original instructions:** `54`
- **P-code instructions (operations):** `202`

<details>
<summary>Expand low p-code</summary>

### `0x14000801C` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008021` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140008026` `MOV qword ptr [RSP + 0x18],RDI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000802B` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000802D` `SUB RSP,0x20`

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

### `0x140008031` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x140008034` `MOV R14,RCX`

```text
R14 = COPY(RCX)
```

### `0x140008037` `XOR EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_XOR(EBX, EBX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008039` `CMP dword ptr [R8],EBX`

```text
unique_23D00:4 = LOAD(ram, R8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EBX)
OF = INT_SBORROW(unique_79700:4, EBX)
unique_79900:4 = INT_SUB(unique_79700:4, EBX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000803C` `JGE 0x140008043`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x140008043]:8, unique_25C00:1)
```

### `0x14000803E` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x140008041` `JMP 0x14000804a`

```text
BRANCH(ram[0x14000804A]:8)
```

### `0x140008043` `MOVSXD RSI,dword ptr [R8 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RSI = INT_SEXT(unique_23D00:4)
```

### `0x140008047` `ADD RSI,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
CF = INT_CARRY(RSI, unique_23E00:8)
unique_23E00:8 = LOAD(ram, RDX)
OF = INT_SCARRY(RSI, unique_23E00:8)
unique_23E00:8 = LOAD(ram, RDX)
RSI = INT_ADD(RSI, unique_23E00:8)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000804A` `CALL 0x140007c18`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000804F:8)
CALL(ram[0x140007C18]:8)
```

### `0x14000804F` `SUB EAX,0x1`

```text
CF = INT_LESS(EAX, 0x1:4)
OF = INT_SBORROW(EAX, 0x1:4)
EAX = INT_SUB(EAX, 0x1:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008052` `JZ 0x140008090`

```text
CBRANCH(ram[0x140008090]:8, ZF)
```

### `0x140008054` `CMP EAX,0x1`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x1:4)
OF = INT_SBORROW(unique_78B00:4, 0x1:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x1:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140008057` `JNZ 0x1400080c0`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400080C0]:8, unique_24F00:1)
```

### `0x140008059` `LEA RDX,[RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000805D` `MOV RCX,qword ptr [R14 + 0x28]`

```text
unique_8F00:8 = INT_ADD(R14, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140008061` `CALL 0x140006ecc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008066:8)
CALL(ram[0x140006ECC]:8)
```

### `0x140008066` `MOV R14,RAX`

```text
R14 = COPY(RAX)
```

### `0x140008069` `CMP dword ptr [RDI + 0x18],EBX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EBX)
OF = INT_SBORROW(unique_79700:4, EBX)
unique_79900:4 = INT_SUB(unique_79700:4, EBX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000806C` `JZ 0x14000807a`

```text
CBRANCH(ram[0x14000807A]:8, ZF)
```

### `0x14000806E` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140008073:8)
CALL(ram[0x1400068E0]:8)
```

### `0x140008073` `MOVSXD RBX,dword ptr [RDI + 0x18]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RBX = INT_SEXT(unique_23D00:4)
```

### `0x140008077` `ADD RBX,RAX`

```text
CF = INT_CARRY(RBX, RAX)
OF = INT_SCARRY(RBX, RAX)
RBX = INT_ADD(RBX, RAX)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000807A` `MOV R9D,0x1`

```text
R9 = COPY(0x1:8)
```

### `0x140008080` `MOV R8,R14`

```text
R8 = COPY(R14)
```

### `0x140008083` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x140008086` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140008089` `CALL 0x14000aa24`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000808E:8)
CALL(ram[0x14000AA24]:8)
```

### `0x14000808E` `JMP 0x1400080c0`

```text
BRANCH(ram[0x1400080C0]:8)
```

### `0x140008090` `LEA RDX,[RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
RDX = COPY(unique_8F00:8)
```

### `0x140008094` `MOV RCX,qword ptr [R14 + 0x28]`

```text
unique_8F00:8 = INT_ADD(R14, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140008098` `CALL 0x140006ecc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000809D:8)
CALL(ram[0x140006ECC]:8)
```

### `0x14000809D` `MOV R14,RAX`

```text
R14 = COPY(RAX)
```

### `0x1400080A0` `CMP dword ptr [RDI + 0x18],EBX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EBX)
OF = INT_SBORROW(unique_79700:4, EBX)
unique_79900:4 = INT_SUB(unique_79700:4, EBX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400080A3` `JZ 0x1400080b1`

```text
CBRANCH(ram[0x1400080B1]:8, ZF)
```

### `0x1400080A5` `CALL 0x1400068e0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400080AA:8)
CALL(ram[0x1400068E0]:8)
```

### `0x1400080AA` `MOVSXD RBX,dword ptr [RDI + 0x18]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RBX = INT_SEXT(unique_23D00:4)
```

### `0x1400080AE` `ADD RBX,RAX`

```text
CF = INT_CARRY(RBX, RAX)
OF = INT_SCARRY(RBX, RAX)
RBX = INT_ADD(RBX, RAX)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400080B1` `MOV R8,R14`

```text
R8 = COPY(R14)
```

### `0x1400080B4` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x1400080B7` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x1400080BA` `CALL 0x14000aa18`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400080BF:8)
CALL(ram[0x14000AA18]:8)
```

### `0x1400080BF` `NOP`

```text
<instruction has no p-code operations>
```

### `0x1400080C0` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400080C5` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400080CA` `MOV RDI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x1400080CF` `ADD RSP,0x20`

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

### `0x1400080D3` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x1400080D5` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_7579` |
| Parameter `param_3` | `PdbFunctionType_8519` |
| Parameter `param_4` | `PdbFunctionType_8523` |
| Parameter `param_2` | `PdbVoidPointer` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000801C/FUN_14000801C.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_1400068E0/FUN_1400068E0.h"
#include "functions/FUN_140006ECC/FUN_140006ECC.h"
#include "functions/FUN_140007C18/FUN_140007C18.h"
#include "functions/FUN_14000AA18/FUN_14000AA18.h"
#include "functions/FUN_14000AA24/FUN_14000AA24.h"


void_t __cdecl BuildCatchObjectInternal___FrameHandler3(::EHExceptionRecord_* param_1, void_t* param_2, ::_s_HandlerType* param_3, ::_s_CatchableType* param_4)

{
  int4 iVar1;
  void_t* pvVar2;
  uint8 uVar3;
  void_t* pvVar4;
  void_t* pvVar5;

  pvVar4 = 0;
  if ((int4)param_3->adjectives < 0) {
    pvVar5 = param_2;
  }
  else {
    pvVar5 = (void_t*)((int8)param_3->dispCatchObj + *(int8 *)param_2);
  }
  iVar1 = BuildCatchObjectHelperInternal___FrameHandler3(param_1,param_2,param_3,param_4);
  if (iVar1 == 1) {
    pvVar2 = __AdjustPointer((param_1->params).pExceptionObject,&param_4->thisDisplacement);
    if (param_4->copyFunction != 0) {
      uVar3 = _GetThrowImageBase();
      pvVar4 = (void_t*)((int8)param_4->copyFunction + uVar3);
    }
    _CallMemberFunction1(pvVar5,pvVar4,pvVar2);
  }
  else if (iVar1 == 2) {
    pvVar2 = __AdjustPointer((param_1->params).pExceptionObject,&param_4->thisDisplacement);
    if (param_4->copyFunction != 0) {
      uVar3 = _GetThrowImageBase();
      pvVar4 = (void_t*)((int8)param_4->copyFunction + uVar3);
    }
    _CallMemberFunction2(pvVar5,pvVar4,pvVar2,1);
  }
  return;
}
```
