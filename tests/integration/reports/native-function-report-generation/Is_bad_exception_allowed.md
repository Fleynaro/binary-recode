# Function `Is_bad_exception_allowed` at `0x14000A8F4`

## Function information

- **Entry address:** `0x14000A8F4`
- **Name:** `Is_bad_exception_allowed`
- **Namespace:** `Global`
- **Signature:** `uint1 __cdecl Is_bad_exception_allowed(::_s_ESTypeList* param_1)`
- **Body ranges:** `0x14000A8F4-0x14000A97B`
- **Body address count:** `136`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_GetImageBase.md](_GetImageBase.md) — `_GetImageBase` at `0x1400068CC`
- [__std_type_info_compare.md](__std_type_info_compare.md) — `__std_type_info_compare` at `0x14000B000`

### Calling functions

- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`

</details>

## Low p-code

- **Original instructions:** `41`
- **P-code instructions (operations):** `212`

<details>
<summary>Expand low p-code</summary>

### `0x14000A8F4` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A8F9` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A8FE` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A903` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A904` `SUB RSP,0x20`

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

### `0x14000A908` `XOR EBP,EBP`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBP = INT_XOR(EBP, EBP)
RBP = INT_ZEXT(EBP)
SF = INT_SLESS(EBP, 0x0:4)
ZF = INT_EQUAL(EBP, 0x0:4)
unique_58300:4 = INT_AND(EBP, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A90A` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x14000A90D` `CMP dword ptr [RCX],EBP`

```text
unique_23D00:4 = LOAD(ram, RCX)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EBP)
OF = INT_SBORROW(unique_79700:4, EBP)
unique_79900:4 = INT_SUB(unique_79700:4, EBP)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A90F` `JLE 0x14000a961`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000A961]:8, unique_25F00:1)
```

### `0x14000A911` `XOR ESI,ESI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ESI = INT_XOR(ESI, ESI)
RSI = INT_ZEXT(ESI)
SF = INT_SLESS(ESI, 0x0:4)
ZF = INT_EQUAL(ESI, 0x0:4)
unique_58300:4 = INT_AND(ESI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A913` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A918:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A918` `MOVSXD RCX,dword ptr [RDI + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000A91C` `ADD RAX,RSI`

```text
CF = INT_CARRY(RAX, RSI)
OF = INT_SCARRY(RAX, RSI)
RAX = INT_ADD(RAX, RSI)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A91F` `CMP dword ptr [RCX + RAX*0x1 + 0x4],0x0`

```text
unique_9E00:8 = INT_ADD(0x4:8, RCX)
unique_9F00:8 = INT_MULT(RAX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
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

### `0x14000A924` `JZ 0x14000a941`

```text
CBRANCH(ram[0x14000A941]:8, ZF)
```

### `0x14000A926` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A92B:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A92B` `MOVSXD RCX,dword ptr [RDI + 0x4]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000A92F` `ADD RAX,RSI`

```text
CF = INT_CARRY(RAX, RSI)
OF = INT_SCARRY(RAX, RSI)
RAX = INT_ADD(RAX, RSI)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A932` `MOVSXD RBX,dword ptr [RCX + RAX*0x1 + 0x4]`

```text
unique_9E00:8 = INT_ADD(0x4:8, RCX)
unique_9F00:8 = INT_MULT(RAX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
RBX = INT_SEXT(unique_23D00:4)
```

### `0x14000A937` `CALL 0x1400068cc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A93C:8)
CALL(ram[0x1400068CC]:8)
```

### `0x14000A93C` `ADD RAX,RBX`

```text
CF = INT_CARRY(RAX, RBX)
OF = INT_SCARRY(RAX, RBX)
RAX = INT_ADD(RAX, RBX)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A93F` `JMP 0x14000a943`

```text
BRANCH(ram[0x14000A943]:8)
```

### `0x14000A941` `XOR EAX,EAX`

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

### `0x14000A943` `LEA RCX,[RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000A947` `LEA RDX,[0x140019a48]`

```text
RDX = COPY(0x140019A48:8)
```

### `0x14000A94E` `CALL 0x14000b000`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A953:8)
CALL(ram[0x14000B000]:8)
```

### `0x14000A953` `TEST EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A955` `JZ 0x14000a978`

```text
CBRANCH(ram[0x14000A978]:8, ZF)
```

### `0x14000A957` `INC EBP`

```text
OF = INT_SCARRY(EBP, 0x1:4)
EBP = INT_ADD(EBP, 0x1:4)
RBP = INT_ZEXT(EBP)
SF = INT_SLESS(EBP, 0x0:4)
ZF = INT_EQUAL(EBP, 0x0:4)
unique_58300:4 = INT_AND(EBP, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A959` `ADD RSI,0x14`

```text
CF = INT_CARRY(RSI, 0x14:8)
OF = INT_SCARRY(RSI, 0x14:8)
RSI = INT_ADD(RSI, 0x14:8)
SF = INT_SLESS(RSI, 0x0:8)
ZF = INT_EQUAL(RSI, 0x0:8)
unique_58300:8 = INT_AND(RSI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A95D` `CMP EBP,dword ptr [RDI]`

```text
unique_D400:4 = LOAD(ram, RDI)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EBP, unique_7A600:4)
OF = INT_SBORROW(EBP, unique_7A600:4)
unique_7A800:4 = INT_SUB(EBP, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A95F` `JL 0x14000a913`

```text
unique_25A00:1 = INT_NOTEQUAL(OF, SF)
CBRANCH(ram[0x14000A913]:8, unique_25A00:1)
```

### `0x14000A961` `XOR AL,AL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_XOR(AL, AL)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A963` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000A968` `MOV RBP,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000A96D` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000A972` `ADD RSP,0x20`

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

### `0x14000A976` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000A977` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x14000A978` `MOV AL,0x1`

```text
AL = COPY(0x1:1)
```

### `0x14000A97A` `JMP 0x14000a963`

```text
BRANCH(ram[0x14000A963]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_8548` |
| Return type | [`uint1`](types/uint1.md) |

## Decompiled C

```c
#include "functions/FUN_14000A8F4/FUN_14000A8F4.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_1400068CC/FUN_1400068CC.h"
#include "functions/FUN_14000B000/FUN_14000B000.h"


uint1 __cdecl Is_bad_exception_allowed(::_s_ESTypeList* param_1)

{
  int4 iVar1;
  uint8 uVar2;
  int8 iVar3;
  int4 iVar4;
  int8 iVar5;

  iVar4 = 0;
  if (0 < param_1->nCount) {
    iVar5 = 0;
    do {
      uVar2 = _GetImageBase();
      if (*(int4 *)((int8)param_1->dispTypeArray + 4 + uVar2 + iVar5) == 0) {
        iVar3 = 0;
      }
      else {
        uVar2 = _GetImageBase();
        iVar1 = *(int4 *)((int8)param_1->dispTypeArray + 4 + uVar2 + iVar5);
        uVar2 = _GetImageBase();
        iVar3 = uVar2 + (int8)iVar1;
      }
      iVar1 = __std_type_info_compare
                        ((__std_type_info_data*)(iVar3 + 8),(__std_type_info_data*)0x140019a48);
      if (iVar1 == 0) {
        return 1;
      }
      iVar4 = iVar4 + 1;
      iVar5 = iVar5 + 0x14;
    } while (iVar4 < param_1->nCount);
  }
  return 0;
}
```
