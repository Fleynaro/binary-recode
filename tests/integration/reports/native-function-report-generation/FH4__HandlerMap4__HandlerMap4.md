# Function `FH4::HandlerMap4::HandlerMap4` at `0x1400099DC`

## Function information

- **Entry address:** `0x1400099DC`
- **Name:** `FH4::HandlerMap4::HandlerMap4`
- **Namespace:** `FH4::HandlerMap4`
- **Signature:** `::FH4::HandlerMap4_* __thiscall HandlerMap4(::FH4::HandlerMap4_* this, ::FH4::TryBlockMapEntry4* param_1, uint8 param_2, int4 param_3)`
- **Body ranges:** `0x1400099DC-0x140009A55`
- **Body address count:** `122`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [FH4__HandlerMap4__DecompHandler.md](FH4__HandlerMap4__DecompHandler.md) — `FH4::HandlerMap4::DecompHandler` at `0x14000A098`

### Calling functions

- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`
- [FindHandlerForForeignException___FrameHandler4.md](FindHandlerForForeignException___FrameHandler4.md) — `FindHandlerForForeignException___FrameHandler4` at `0x140008F38`

</details>

## Low p-code

- **Original instructions:** `35`
- **P-code instructions (operations):** `184`

<details>
<summary>Expand low p-code</summary>

### `0x1400099DC` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400099DE` `SUB RSP,0x20`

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

### `0x1400099E2` `XOR EAX,EAX`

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

### `0x1400099E4` `XORPS XMM0, XMM0`

```text
XMM0_Da = INT_XOR(XMM0_Da, XMM0_Da)
XMM0_Db = INT_XOR(XMM0_Db, XMM0_Db)
XMM0_Dc = INT_XOR(XMM0_Dc, XMM0_Dc)
XMM0_Dd = INT_XOR(XMM0_Dd, XMM0_Dd)
```

### `0x1400099E7` `MOV byte ptr [RCX + 0x18],AL`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_D200:1 = COPY(AL)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x1400099EA` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x1400099ED` `MOV qword ptr [RCX + 0x1c],RAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x1C:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400099F1` `MOV qword ptr [RCX + 0x24],RAX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x24:8)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400099F5` `MOVUPS xmmword ptr [RCX + 0x30], XMM0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x30:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x1400099F9` `MOV qword ptr [RCX + 0x40],R8`

```text
unique_8F00:8 = INT_ADD(RCX, 0x40:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400099FD` `MOV dword ptr [RCX + 0x48],R9D`

```text
unique_8F00:8 = INT_ADD(RCX, 0x48:8)
unique_D400:4 = COPY(R9D)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140009A01` `CMP dword ptr [RDX + 0xc],EAX`

```text
unique_8F00:8 = INT_ADD(RDX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EAX)
OF = INT_SBORROW(unique_79700:4, EAX)
unique_79900:4 = INT_SUB(unique_79700:4, EAX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009A04` `JZ 0x140009a4b`

```text
CBRANCH(ram[0x140009A4B]:8, ZF)
```

### `0x140009A06` `MOVSXD RDX,dword ptr [RDX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x140009A0A` `ADD RDX,R8`

```text
CF = INT_CARRY(RDX, R8)
OF = INT_SCARRY(RDX, R8)
RDX = INT_ADD(RDX, R8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009A0D` `LEA R8,[0x140000000]`

```text
R8 = COPY(0x140000000:8)
```

### `0x140009A14` `MOV qword ptr [RCX + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009A18` `MOVZX ECX,byte ptr [RDX]`

```text
unique_23B00:1 = LOAD(ram, RDX)
ECX = INT_ZEXT(unique_23B00:1)
RCX = INT_ZEXT(ECX)
```

### `0x140009A1B` `AND ECX,0xf`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0xF:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009A1E` `MOVSX RAX,byte ptr [RCX + R8*0x1 + 0x12dc8]`

```text
unique_A700:8 = INT_ADD(0x12DC8:8, RCX)
unique_A800:8 = INT_MULT(R8, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
RAX = INT_SEXT(unique_23B00:1)
```

### `0x140009A27` `MOV CL,byte ptr [RCX + R8*0x1 + 0x12dd8]`

```text
unique_A700:8 = INT_ADD(0x12DD8:8, RCX)
unique_A800:8 = INT_MULT(R8, 0x1:8)
unique_AA00:8 = INT_ADD(unique_A700:8, unique_A800:8)
unique_23B00:1 = LOAD(ram, unique_AA00:8)
CL = COPY(unique_23B00:1)
```

### `0x140009A2F` `SUB RDX,RAX`

```text
CF = INT_LESS(RDX, RAX)
OF = INT_SBORROW(RDX, RAX)
RDX = INT_SUB(RDX, RAX)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140009A32` `MOV EAX,dword ptr [RDX + -0x4]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFFC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140009A35` `SHR EAX,CL`

```text
unique_CE800:1 = INT_AND(CL, 0x1F:1)
unique_CE900:4 = COPY(EAX)
EAX = INT_RIGHT(EAX, unique_CE800:1)
RAX = INT_ZEXT(EAX)
unique_5BE00:1 = INT_EQUAL(unique_CE800:1, 0x0:1)
unique_5BF00:1 = INT_SUB(unique_CE800:1, 0x1:1)
unique_5C000:4 = INT_RIGHT(unique_CE900:4, unique_5BF00:1)
unique_5C100:4 = INT_AND(unique_5C000:4, 0x1:4)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:4, 0x0:4)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CE800:1, 0x1:1)
unique_5C400:1 = INT_SLESS(unique_CE900:4, 0x0:4)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CE800:1, 0x0:1)
unique_58A00:1 = INT_SLESS(EAX, 0x0:4)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(EAX, 0x0:4)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:4 = INT_AND(EAX, 0xFF:4)
unique_59600:1 = POPCOUNT(unique_59500:4)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x140009A37` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140009A3A` `MOV dword ptr [RBX],EAX`

```text
unique_D400:4 = COPY(EAX)
STORE(ram, RBX, unique_D400:4)
```

### `0x140009A3C` `MOV qword ptr [RBX + 0x8],RDX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009A40` `MOV qword ptr [RBX + 0x10],RDX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140009A44` `CALL 0x14000a098`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140009A49:8)
CALL(ram[0x14000A098]:8)
```

### `0x140009A49` `JMP 0x140009a4d`

```text
BRANCH(ram[0x140009A4D]:8)
```

### `0x140009A4B` `MOV dword ptr [RCX],EAX`

```text
unique_D400:4 = COPY(EAX)
STORE(ram, RCX, unique_D400:4)
```

### `0x140009A4D` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140009A50` `ADD RSP,0x20`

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

### `0x140009A54` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140009A55` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_3` | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbSignaturePointer_36` |
| Parameter `this`<br>Return type | `PdbSignaturePointer_37` |
| Parameter `param_2` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_1400099DC/FUN_1400099DC.h"
#include "types/builtins.h"
#include "types/pdb/FH4/FH4.h"
#include "functions/FUN_14000A098/FUN_14000A098.h"
#include "globals/rdata/FH4/default.h"


::FH4::HandlerMap4_* __thiscall FH4::HandlerMap4::HandlerMap4(::FH4::HandlerMap4_* this_, ::FH4::TryBlockMapEntry4* param_1, uint8 param_2, int4 param_3)

{
  uint1* puVar1;
  uint1* puVar2;

  (this_->_handler).header = FH4::HandlerTypeHeader_{};
  (this_->_handler).adjectives = 0;
  (this_->_handler).dispType = 0;
  (this_->_handler).dispCatchObj = 0;
  (this_->_handler).dispOfHandler = 0;
  (this_->_handler).continuationAddress[0] = 0;
  (this_->_handler).continuationAddress[1] = 0;
  this_->_imageBase = param_2;
  this_->_functionStart = param_3;
  if (param_1->dispHandlerArray == 0) {
    this_->_numHandlers = 0;
  }
  else {
    puVar1 = (uint1*)((int8)param_1->dispHandlerArray + param_2);
    this_->_buffer = puVar1;
    puVar2 = puVar1 + -(int8)*(char *)((uint8)((uint4)*puVar1 & 0xf) + 0x140012dc8);
    this_->_numHandlers =
         *(uint4 *)(puVar2 + -4) >> (*(uint1 *)((uint8)((uint4)*puVar1 & 0xf) + 0x140012dd8) & 0x1f)
    ;
    this_->_buffer = puVar2;
    this_->_bufferStart = puVar2;
    FH4::HandlerMap4::DecompHandler(this_);
  }
  return this_;
}
```
