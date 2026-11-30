# Function `__FrameHandler3::CxxCallCatchBlock::__l1::fin1` at `0x14000DC17`

## Function information

- **Entry address:** `0x14000DC17`
- **Name:** `__FrameHandler3::CxxCallCatchBlock::__l1::fin1`
- **Namespace:** `__FrameHandler3::CxxCallCatchBlock::__l1`
- **Signature:** `void_t fin1(::undefined8 param_1, int8 param_2)`
- **Body ranges:** `0x14000DC17-0x14000DC9B`
- **Body address count:** `133`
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

- **Original instructions:** `37`
- **P-code instructions (operations):** `165`

<details>
<summary>Expand low p-code</summary>

### `0x14000DC17` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DC19` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DC1A` `SUB RSP,0x28`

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

### `0x14000DC1E` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DC21` `MOV RCX,qword ptr [RBP + 0x38]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DC25` `CALL 0x140006878`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DC2A:8)
CALL(ram[0x140006878]:8)
```

### `0x14000DC2A` `CMP dword ptr [RBP + 0x20],0x0`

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

### `0x14000DC2E` `JNZ 0x14000dc78`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000DC78]:8, unique_24F00:1)
```

### `0x14000DC30` `MOV RBX,qword ptr [RBP + 0xb8]`

```text
unique_9100:8 = INT_ADD(RBP, 0xB8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000DC37` `CMP dword ptr [RBX],0xe06d7363`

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

### `0x14000DC3D` `JNZ 0x14000dc78`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000DC78]:8, unique_24F00:1)
```

### `0x14000DC3F` `CMP dword ptr [RBX + 0x18],0x4`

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

### `0x14000DC43` `JNZ 0x14000dc78`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000DC78]:8, unique_24F00:1)
```

### `0x14000DC45` `CMP dword ptr [RBX + 0x20],0x19930520`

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

### `0x14000DC4C` `JZ 0x14000dc60`

```text
CBRANCH(ram[0x14000DC60]:8, ZF)
```

### `0x14000DC4E` `CMP dword ptr [RBX + 0x20],0x19930521`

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

### `0x14000DC55` `JZ 0x14000dc60`

```text
CBRANCH(ram[0x14000DC60]:8, ZF)
```

### `0x14000DC57` `CMP dword ptr [RBX + 0x20],0x19930522`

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

### `0x14000DC5E` `JNZ 0x14000dc78`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000DC78]:8, unique_24F00:1)
```

### `0x14000DC60` `MOV RCX,qword ptr [RBX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DC64` `CALL 0x140006e9c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DC69:8)
CALL(ram[0x140006E9C]:8)
```

### `0x14000DC69` `TEST EAX,EAX`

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

### `0x14000DC6B` `JZ 0x14000dc78`

```text
CBRANCH(ram[0x14000DC78]:8, ZF)
```

### `0x14000DC6D` `MOV DL,0x1`

```text
DL = COPY(0x1:1)
```

### `0x14000DC6F` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000DC72` `CALL 0x140006e28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DC77:8)
CALL(ram[0x140006E28]:8)
```

### `0x14000DC77` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000DC78` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DC7D:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DC7D` `MOV RCX,qword ptr [RBP + 0xc0]`

```text
unique_9100:8 = INT_ADD(RBP, 0xC0:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DC84` `MOV qword ptr [RAX + 0x20],RCX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DC88` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DC8D:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DC8D` `MOV RCX,qword ptr [RBP + 0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x40:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DC91` `MOV qword ptr [RAX + 0x28],RCX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DC95` `ADD RSP,0x28`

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

### `0x14000DC99` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DC9A` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000DC9B` `RET`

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
#include "functions/FUN_14000DC17/FUN_14000DC17.h"
#include "types/builtins.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140006878/FUN_140006878.h"
#include "functions/FUN_140006E28/FUN_140006E28.h"
#include "functions/FUN_140006E9C/FUN_140006E9C.h"
#include "functions/FUN_140007938/FUN_140007938.h"

namespace __FrameHandler3 {
namespace CxxCallCatchBlock {
namespace __l1 {

void_t fin1(::undefined8 param_1, int8 param_2)

{
  int4 iVar1;
  vcrt::ptd* pvVar2;
  EHExceptionRecord_* pEVar3;

  _FindAndUnlinkFrame(*(FrameInfo* *)(param_2 + 0x38));
  if (((((*(int4 *)(param_2 + 0x20) == 0) &&
        (pEVar3 = *(EHExceptionRecord_* *)(param_2 + 0xb8), pEVar3->ExceptionCode == 0xe06d7363)) &&
       (pEVar3->NumberParameters == 4)) &&
      ((((pEVar3->params).magicNumber == 0x19930520 || ((pEVar3->params).magicNumber == 0x19930521))
       || ((pEVar3->params).magicNumber == 0x19930522)))) &&
     (iVar1 = _IsExceptionObjectToBeDestroyed((pEVar3->params).pExceptionObject), iVar1 != 0)) {
    __DestructExceptionObject(pEVar3,1);
  }
  pvVar2 = vcrt::getptd();
  pvVar2->_curexception = *(void_t* *)(param_2 + 0xc0);
  pvVar2 = vcrt::getptd();
  pvVar2->_curcontext = *(void_t* *)(param_2 + 0x40);
  return;
}
} // namespace __l1
} // namespace CxxCallCatchBlock
} // namespace __FrameHandler3
```
