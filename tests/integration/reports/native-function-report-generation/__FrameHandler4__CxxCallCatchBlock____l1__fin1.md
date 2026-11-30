# Function `__FrameHandler4::CxxCallCatchBlock::__l1::fin1` at `0x14000DCCC`

## Function information

- **Entry address:** `0x14000DCCC`
- **Name:** `__FrameHandler4::CxxCallCatchBlock::__l1::fin1`
- **Namespace:** `__FrameHandler4::CxxCallCatchBlock::__l1`
- **Signature:** `void_t fin1(::undefined8 param_1, int8 param_2)`
- **Body ranges:** `0x14000DCCC-0x14000DD5B`
- **Body address count:** `144`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_FindAndUnlinkFrame.md](_FindAndUnlinkFrame.md) — `_FindAndUnlinkFrame` at `0x140006878`
- [__DestructExceptionObject.md](__DestructExceptionObject.md) — `__DestructExceptionObject` at `0x140006E28`
- [_IsExceptionObjectToBeDestroyed.md](_IsExceptionObjectToBeDestroyed.md) — `_IsExceptionObjectToBeDestroyed` at `0x140006E9C`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `40`
- **P-code instructions (operations):** `175`

<details>
<summary>Expand low p-code</summary>

### `0x14000DCCC` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DCCE` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DCCF` `SUB RSP,0x28`

```text
CF = INT_LESS(RSP, 0x28:8)
OF = INT_SBORROW(RSP, 0x28:8)
RSP = INT_SUB(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DCD3` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DCD6` `MOV RCX,qword ptr [RBP + 0x48]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x48:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DCDA` `CALL 0x140006878`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DCDF:8)
CALL(ram[0x140006878]:8)
```

### `0x14000DCDF` `CMP dword ptr [RBP + 0x20],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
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

### `0x14000DCE3` `JNZ 0x14000dd2d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000DD2D]:8, unique_24F00:1)
```

### `0x14000DCE5` `MOV RBX,qword ptr [RBP + 0xf8]`

```text
unique_9100:8 = INT_ADD(RBP, 0xF8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000DCEC` `CMP dword ptr [RBX],0xe06d7363`

```text
unique_23D00:4 = LOAD(ram, RBX)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xE06D7363:4)
OF = INT_SBORROW(unique_78200:4, 0xE06D7363:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xE06D7363:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DCF2` `JNZ 0x14000dd2d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000DD2D]:8, unique_24F00:1)
```

### `0x14000DCF4` `CMP dword ptr [RBX + 0x18],0x4`

```text
unique_8F00:8 = INT_ADD(RBX, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x4:4)
OF = INT_SBORROW(unique_78B00:4, 0x4:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x4:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DCF8` `JNZ 0x14000dd2d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000DD2D]:8, unique_24F00:1)
```

### `0x14000DCFA` `CMP dword ptr [RBX + 0x20],0x19930520`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0x19930520:4)
OF = INT_SBORROW(unique_78200:4, 0x19930520:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x19930520:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DD01` `JZ 0x14000dd15`

```text
CBRANCH(ram[0x14000DD15]:8, ZF)
```

### `0x14000DD03` `CMP dword ptr [RBX + 0x20],0x19930521`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0x19930521:4)
OF = INT_SBORROW(unique_78200:4, 0x19930521:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x19930521:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DD0A` `JZ 0x14000dd15`

```text
CBRANCH(ram[0x14000DD15]:8, ZF)
```

### `0x14000DD0C` `CMP dword ptr [RBX + 0x20],0x19930522`

```text
unique_8F00:8 = INT_ADD(RBX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0x19930522:4)
OF = INT_SBORROW(unique_78200:4, 0x19930522:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x19930522:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DD13` `JNZ 0x14000dd2d`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000DD2D]:8, unique_24F00:1)
```

### `0x14000DD15` `MOV RCX,qword ptr [RBX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DD19` `CALL 0x140006e9c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DD1E:8)
CALL(ram[0x140006E9C]:8)
```

### `0x14000DD1E` `TEST EAX,EAX`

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

### `0x14000DD20` `JZ 0x14000dd2d`

```text
CBRANCH(ram[0x14000DD2D]:8, ZF)
```

### `0x14000DD22` `MOV DL,0x1`

```text
DL = COPY(0x1:1)
```

### `0x14000DD24` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000DD27` `CALL 0x140006e28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DD2C:8)
CALL(ram[0x140006E28]:8)
```

### `0x14000DD2C` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000DD2D` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DD32:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DD32` `MOV RCX,qword ptr [RBP + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DD36` `MOV qword ptr [RAX + 0x20],RCX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DD3A` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DD3F:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DD3F` `MOV RCX,qword ptr [RBP + 0x38]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DD43` `MOV qword ptr [RAX + 0x28],RCX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DD47` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DD4C:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DD4C` `MOV ECX,dword ptr [RBP + 0xe0]`

```text
unique_9100:8 = INT_ADD(RBP, 0xE0:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000DD52` `MOV dword ptr [RAX + 0x78],ECX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x78:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000DD55` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DD59` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DD5A` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000DD5B` `RET`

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
#include "functions/FUN_14000DCCC/FUN_14000DCCC.h"
#include "types/builtins.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140006878/FUN_140006878.h"
#include "functions/FUN_140006E28/FUN_140006E28.h"
#include "functions/FUN_140006E9C/FUN_140006E9C.h"
#include "functions/FUN_140007938/FUN_140007938.h"

namespace __FrameHandler4 {
namespace CxxCallCatchBlock {
namespace __l1 {

void_t fin1(::undefined8 param_1, int8 param_2)

{
  int4 iVar1;
  vcrt::ptd* pvVar2;
  EHExceptionRecord_* pEVar3;

  _FindAndUnlinkFrame(*(FrameInfo* *)(param_2 + 0x48));
  if (((((*(int4 *)(param_2 + 0x20) == 0) &&
        (pEVar3 = *(EHExceptionRecord_* *)(param_2 + 0xf8), pEVar3->ExceptionCode == 0xe06d7363)) &&
       (pEVar3->NumberParameters == 4)) &&
      ((((pEVar3->params).magicNumber == 0x19930520 || ((pEVar3->params).magicNumber == 0x19930521))
       || ((pEVar3->params).magicNumber == 0x19930522)))) &&
     (iVar1 = _IsExceptionObjectToBeDestroyed((pEVar3->params).pExceptionObject), iVar1 != 0)) {
    __DestructExceptionObject(pEVar3,1);
  }
  pvVar2 = vcrt::getptd();
  pvVar2->_curexception = *(void_t* *)(param_2 + 0x30);
  pvVar2 = vcrt::getptd();
  pvVar2->_curcontext = *(void_t* *)(param_2 + 0x38);
  pvVar2 = vcrt::getptd();
  pvVar2->_CatchStateInParent = *(int4 *)(param_2 + 0xe0);
  return;
}
} // namespace __l1
} // namespace CxxCallCatchBlock
} // namespace __FrameHandler4
```
