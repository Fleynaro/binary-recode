# Function `FH4::UWMap4::getStartStop` at `0x14000AA34`

## Function information

- **Entry address:** `0x14000AA34`
- **Name:** `FH4::UWMap4::getStartStop`
- **Namespace:** `FH4::UWMap4`
- **Signature:** `void_t __thiscall getStartStop(::FH4::UWMap4_* this, int4 param_1, int4 param_2, ::FH4::UWMap4::iterator* param_3, ::FH4::UWMap4::iterator* param_4)`
- **Body ranges:** `0x14000AA34-0x14000AB01`
- **Body address count:** `206`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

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

- **Original instructions:** `69`
- **P-code instructions (operations):** `275`

<details>
<summary>Expand low p-code</summary>

### `0x14000AA34` `MOV R11,RSP`

```text
R11 = COPY(RSP)
```

### `0x14000AA37` `MOV qword ptr [R11 + 0x18],RBX`

```text
unique_8F00:8 = INT_ADD(R11, 0x18:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000AA3B` `MOV qword ptr [R11 + 0x20],R9`

```text
unique_8F00:8 = INT_ADD(R11, 0x20:8)
unique_D500:8 = COPY(R9)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000AA3F` `MOV dword ptr [RSP + 0x10],EDX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D400:4 = COPY(EDX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000AA43` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AA44` `PUSH RSI`

```text
unique_4F900:8 = COPY(RSI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AA45` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AA46` `PUSH R12`

```text
unique_4F900:8 = COPY(R12)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AA48` `PUSH R13`

```text
unique_4F900:8 = COPY(R13)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AA4A` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AA4C` `PUSH R15`

```text
unique_4F900:8 = COPY(R15)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AA4E` `SUB RSP,0x20`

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

### `0x14000AA52` `MOV RAX,qword ptr [RCX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000AA56` `XOR BPL,BPL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
BPL = INT_XOR(BPL, BPL)
SF = INT_SLESS(BPL, 0x0:1)
ZF = INT_EQUAL(BPL, 0x0:1)
unique_58300:1 = INT_AND(BPL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AA59` `XOR R14B,R14B`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R14B = INT_XOR(R14B, R14B)
SF = INT_SLESS(R14B, 0x0:1)
ZF = INT_EQUAL(R14B, 0x0:1)
unique_58300:1 = INT_AND(R14B, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AA5C` `MOV qword ptr [R11 + 0x8],RAX`

```text
unique_8F00:8 = INT_ADD(R11, 0x8:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000AA60` `XOR EDI,EDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDI = INT_XOR(EDI, EDI)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AA62` `MOV R12,R9`

```text
R12 = COPY(R9)
```

### `0x14000AA65` `MOV R13D,R8D`

```text
R13D = COPY(R8D)
R13 = INT_ZEXT(R13D)
```

### `0x14000AA68` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000AA6B` `LEA RSI,[RAX + -0x1]`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFFF:8)
RSI = COPY(unique_8F00:8)
```

### `0x14000AA6F` `MOV R15,RSI`

```text
R15 = COPY(RSI)
```

### `0x14000AA72` `CMP dword ptr [RCX],EDI`

```text
unique_23D00:4 = LOAD(ram, RCX)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EDI)
OF = INT_SBORROW(unique_79700:4, EDI)
unique_79900:4 = INT_SUB(unique_79700:4, EDI)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AA74` `JLE 0x14000aab9`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000AAB9]:8, unique_25F00:1)
```

### `0x14000AA76` `MOV R12D,dword ptr [R11 + 0x10]`

```text
unique_8F00:8 = INT_ADD(R11, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R12D = COPY(unique_23D00:4)
R12 = INT_ZEXT(R12D)
```

### `0x14000AA7A` `CMP EDI,R12D`

```text
unique_7A300:4 = COPY(R12D)
CF = INT_LESS(EDI, unique_7A300:4)
OF = INT_SBORROW(EDI, unique_7A300:4)
unique_7A500:4 = INT_SUB(EDI, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AA7D` `JNZ 0x14000aa85`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000AA85]:8, unique_24F00:1)
```

### `0x14000AA7F` `MOV RSI,RAX`

```text
RSI = COPY(RAX)
```

### `0x14000AA82` `MOV BPL,0x1`

```text
BPL = COPY(0x1:1)
```

### `0x14000AA85` `CMP EDI,R13D`

```text
unique_7A300:4 = COPY(R13D)
CF = INT_LESS(EDI, unique_7A300:4)
OF = INT_SBORROW(EDI, unique_7A300:4)
unique_7A500:4 = INT_SUB(EDI, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AA88` `JNZ 0x14000aa90`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000AA90]:8, unique_24F00:1)
```

### `0x14000AA8A` `MOV R15,RAX`

```text
R15 = COPY(RAX)
```

### `0x14000AA8D` `MOV R14B,0x1`

```text
R14B = COPY(0x1:1)
```

### `0x14000AA90` `TEST BPL,BPL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(BPL, BPL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AA93` `JZ 0x14000aa9a`

```text
CBRANCH(ram[0x14000AA9A]:8, ZF)
```

### `0x14000AA95` `TEST R14B,R14B`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(R14B, R14B)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AA98` `JNZ 0x14000aab4`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000AAB4]:8, unique_24F00:1)
```

### `0x14000AA9A` `LEA RDX,[RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x14000AA9F` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000AAA2` `CALL 0x14000a97c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AAA7:8)
CALL(ram[0x14000A97C]:8)
```

### `0x14000AAA7` `INC EDI`

```text
OF = INT_SCARRY(EDI, 0x1:4)
EDI = INT_ADD(EDI, 0x1:4)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AAA9` `CMP EDI,dword ptr [RBX]`

```text
unique_D400:4 = LOAD(ram, RBX)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EDI, unique_7A600:4)
OF = INT_SBORROW(EDI, unique_7A600:4)
unique_7A800:4 = INT_SUB(EDI, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AAAB` `JGE 0x14000aab4`

```text
unique_25C00:1 = INT_EQUAL(OF, SF)
CBRANCH(ram[0x14000AAB4]:8, unique_25C00:1)
```

### `0x14000AAAD` `MOV RAX,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000AAB2` `JMP 0x14000aa7a`

```text
BRANCH(ram[0x14000AA7A]:8)
```

### `0x14000AAB4` `MOV R12,qword ptr [RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
R12 = COPY(unique_23E00:8)
```

### `0x14000AAB9` `MOV RAX,qword ptr [R12]`

```text
unique_23E00:8 = LOAD(ram, R12)
RAX = COPY(unique_23E00:8)
```

### `0x14000AABD` `MOV qword ptr [R12 + 0x8],RSI`

```text
unique_9D00:8 = INT_ADD(0x8:8, R12)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AAC2` `MOVUPS XMM0, xmmword ptr [RBX]`

```text
unique_D700:16 = LOAD(ram, RBX)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000AAC5` `MOVUPS xmmword ptr [RAX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RAX, unique_D700:16)
```

### `0x14000AAC8` `MOVUPS XMM1, xmmword ptr [RBX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x14000AACC` `MOVUPS xmmword ptr [RAX + 0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000AAD0` `MOV RAX,qword ptr [RSP + 0x80]`

```text
unique_A600:8 = INT_ADD(0x80:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000AAD8` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x14000AADB` `MOV qword ptr [RAX + 0x8],R15`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(R15)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000AADF` `MOVUPS XMM0, xmmword ptr [RBX]`

```text
unique_D700:16 = LOAD(ram, RBX)
unique_10F400:16 = COPY(unique_D700:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000AAE2` `MOVUPS xmmword ptr [RCX], XMM0`

```text
unique_D700:16 = COPY(XMM0)
STORE(ram, RCX, unique_D700:16)
```

### `0x14000AAE5` `MOVUPS XMM1, xmmword ptr [RBX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_D700:16 = LOAD(ram, unique_8F00:8)
unique_10F400:16 = COPY(unique_D700:16)
XMM1_Da = COPY(unique_10F400:4)
XMM1_Db = COPY(unique_10F404:4)
XMM1_Dc = COPY(unique_10F408:4)
XMM1_Dd = COPY(unique_10F40C:4)
```

### `0x14000AAE9` `MOV RBX,qword ptr [RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000AAEE` `MOVUPS xmmword ptr [RCX + 0x10], XMM1`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_D700:16 = COPY(XMM1)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x14000AAF2` `ADD RSP,0x20`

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

### `0x14000AAF6` `POP R15`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R15 = COPY(unique_A7200:8)
```

### `0x14000AAF8` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000AAFA` `POP R13`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R13 = COPY(unique_A7200:8)
```

### `0x14000AAFC` `POP R12`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R12 = COPY(unique_A7200:8)
```

### `0x14000AAFE` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000AAFF` `POP RSI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RSI = COPY(unique_A7200:8)
```

### `0x14000AB00` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000AB01` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2` | [`int4`](types/int4.md) |
| Parameter `this` | `PdbSignaturePointer_42` |
| Parameter `param_3`<br>Parameter `param_4` | `PdbSignaturePointer_44` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000AA34/FUN_14000AA34.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "functions/FUN_14000A97C/FUN_14000A97C.h"


void_t __thiscall FH4::UWMap4::getStartStop(::FH4::UWMap4_* this_, int4 param_1, int4 param_2, ::FH4::UWMap4::iterator* param_3, ::FH4::UWMap4::iterator* param_4)

{
  uint1* puVar1;
  int4 iVar2;
  uint1* puVar3;
  FH4::UWMap4_* pFVar4;
  bool bVar5;
  bool bVar6;
  undefined4 xVar7;
  FH4::UnwindMapEntry4::Type FVar8;
  uint4 uVar9;
  uint1* local_res8;
  int4 local_res10;

  local_res8 = this_->_bufferStart;
  bVar5 = false;
  bVar6 = false;
  iVar2 = 0;
  puVar1 = local_res8 + -1;
  puVar3 = puVar1;
  local_res10 = param_1;
  if (0 < this_->_numEntries) {
    do {
      if (iVar2 == param_1) {
        bVar5 = true;
        puVar1 = local_res8;
      }
      if (iVar2 == param_2) {
        bVar6 = true;
        puVar3 = local_res8;
      }
      if ((bVar5) && (bVar6)) break;
      FH4::UWMap4::ReadEntry(this_,&local_res8);
      iVar2 = iVar2 + 1;
    } while (iVar2 < this_->_numEntries);
  }
  pFVar4 = param_3->_UWMap;
  param_3->_currEntry = puVar1;
  xVar7 = *(undefined4 *)&this_->field_0x4;
  puVar1 = this_->_bufferStart;
  pFVar4->_numEntries = this_->_numEntries;
  *(undefined4 *)&pFVar4->field_0x4 = xVar7;
  pFVar4->_bufferStart = puVar1;
  FVar8 = (this_->_UWEntry).type;
  iVar2 = (this_->_UWEntry).action;
  uVar9 = (this_->_UWEntry).object;
  (pFVar4->_UWEntry).nextOffset = (this_->_UWEntry).nextOffset;
  (pFVar4->_UWEntry).type = FVar8;
  (pFVar4->_UWEntry).action = iVar2;
  (pFVar4->_UWEntry).object = uVar9;
  pFVar4 = param_4->_UWMap;
  param_4->_currEntry = puVar3;
  xVar7 = *(undefined4 *)&this_->field_0x4;
  puVar1 = this_->_bufferStart;
  pFVar4->_numEntries = this_->_numEntries;
  *(undefined4 *)&pFVar4->field_0x4 = xVar7;
  pFVar4->_bufferStart = puVar1;
  FVar8 = (this_->_UWEntry).type;
  iVar2 = (this_->_UWEntry).action;
  uVar9 = (this_->_UWEntry).object;
  (pFVar4->_UWEntry).nextOffset = (this_->_UWEntry).nextOffset;
  (pFVar4->_UWEntry).type = FVar8;
  (pFVar4->_UWEntry).action = iVar2;
  (pFVar4->_UWEntry).object = uVar9;
  return;
}
```
