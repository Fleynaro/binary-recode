# Function `__DestructExceptionObject` at `0x140006E28`

## Function information

- **Entry address:** `0x140006E28`
- **Name:** `__DestructExceptionObject`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl __DestructExceptionObject(::EHExceptionRecord_* param_1, uint1 param_2)`
- **Body ranges:** `0x140006E28-0x140006E6F, 0x140006E72-0x140006E94`
- **Body address count:** `107`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `6`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_CallMemberFunction0.md](_CallMemberFunction0.md) — `_CallMemberFunction0` at `0x140006E98`

### Calling functions

- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`
- [FindHandler___FrameHandler4.md](FindHandler___FrameHandler4.md) — `FindHandler___FrameHandler4` at `0x140008820`
- [__FrameHandler3__CxxCallCatchBlock.md](__FrameHandler3__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009C5C`
- [__FrameHandler4__CxxCallCatchBlock.md](__FrameHandler4__CxxCallCatchBlock.md) — `CxxCallCatchBlock_` at `0x140009E48`
- [__FrameHandler3__CxxCallCatchBlock____l1__fin1.md](__FrameHandler3__CxxCallCatchBlock____l1__fin1.md) — `fin1` at `0x14000DC17`
- [__FrameHandler4__CxxCallCatchBlock____l1__fin1.md](__FrameHandler4__CxxCallCatchBlock____l1__fin1.md) — `fin1` at `0x14000DCCC`

</details>

## Low p-code

- **Original instructions:** `33`
- **P-code instructions (operations):** `169`

<details>
<summary>Expand low p-code</summary>

### `0x140006E28` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006E2B` `JZ 0x140006e94`

```text
CBRANCH(ram[0x140006E94]:8, ZF)
```

### `0x140006E2D` `MOV byte ptr [RSP + 0x10],DL`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D200:1 = COPY(DL)
STORE(ram, unique_9D00:8, unique_D200:1)
```

### `0x140006E31` `SUB RSP,0x48`

```text
CF = INT_LESS(RSP, 0x48:8)
OF = INT_SBORROW(RSP, 0x48:8)
RSP = INT_SUB(RSP, 0x48:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006E35` `CMP dword ptr [RCX],0xe06d7363`

```text
unique_23D00:4 = LOAD(ram, RCX)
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

### `0x140006E3B` `JNZ 0x140006e90`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140006E90]:8, unique_24F00:1)
```

### `0x140006E3D` `CMP dword ptr [RCX + 0x18],0x4`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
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

### `0x140006E41` `JNZ 0x140006e90`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140006E90]:8, unique_24F00:1)
```

### `0x140006E43` `MOV EAX,dword ptr [RCX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140006E46` `SUB EAX,0x19930520`

```text
CF = INT_LESS(EAX, 0x19930520:4)
OF = INT_SBORROW(EAX, 0x19930520:4)
EAX = INT_SUB(EAX, 0x19930520:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006E4B` `CMP EAX,0x2`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x2:4)
OF = INT_SBORROW(unique_78B00:4, 0x2:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x2:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006E4E` `JA 0x140006e90`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x140006E90]:8, unique_25400:1)
```

### `0x140006E50` `MOV RAX,qword ptr [RCX + 0x30]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140006E54` `TEST RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006E57` `JZ 0x140006e90`

```text
CBRANCH(ram[0x140006E90]:8, ZF)
```

### `0x140006E59` `MOVSXD RDX,dword ptr [RAX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x140006E5D` `TEST EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EDX, EDX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006E5F` `JZ 0x140006e72`

```text
CBRANCH(ram[0x140006E72]:8, ZF)
```

### `0x140006E61` `ADD RDX,qword ptr [RCX + 0x38]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x38:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
CF = INT_CARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
OF = INT_SCARRY(RDX, unique_23E00:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = INT_ADD(RDX, unique_23E00:8)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006E65` `MOV RCX,qword ptr [RCX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140006E69` `CALL 0x140006e98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006E6E:8)
CALL(ram[0x140006E98]:8)
```

### `0x140006E6E` `JMP 0x140006e90`

```text
BRANCH(ram[0x140006E90]:8)
```

### `0x140006E72` `TEST byte ptr [RAX],0x10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, RAX)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x10:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006E75` `JZ 0x140006e90`

```text
CBRANCH(ram[0x140006E90]:8, ZF)
```

### `0x140006E77` `MOV RAX,qword ptr [RCX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140006E7B` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x140006E7E` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006E81` `JZ 0x140006e90`

```text
CBRANCH(ram[0x140006E90]:8, ZF)
```

### `0x140006E83` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x140006E86` `MOV RAX,qword ptr [RAX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140006E8A` `CALL qword ptr [0x14000e1f0]`

```text
unique_75000:8 = COPY(ram[0x14000E1F0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006E90:8)
CALLIND(unique_75000:8)
```

### `0x140006E90` `ADD RSP,0x48`

```text
CF = INT_CARRY(RSP, 0x48:8)
OF = INT_SCARRY(RSP, 0x48:8)
RSP = INT_ADD(RSP, 0x48:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006E94` `RET`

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
| Parameter `param_2` | [`uint1`](types/uint1.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140006E28/FUN_140006E28.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140006E98/FUN_140006E98.h"
#include "globals/rdata/guard/default.h"


void_t __cdecl __DestructExceptionObject(::EHExceptionRecord_* param_1, uint1 param_2)

{
  _s_ThrowInfo* p_Var1;

  if ((((param_1 != 0) && (param_1->ExceptionCode == 0xe06d7363)) &&
      (param_1->NumberParameters == 4)) &&
     (((param_1->params).magicNumber + 0xe66cfae0 < 3 &&
      (p_Var1 = (param_1->params).pThrowInfo, p_Var1 != 0)))) {
    if (p_Var1->pmfnUnwind == 0) {
      if (((p_Var1->attributes & 0x10) != 0) && (*(int8 *)(param_1->params).pExceptionObject != 0))
      {
        (*::re::unverified_call_target(reinterpret_cast<void (*)(void)>(guard::dispatch_icall_fptr))
        )();
      }
    }
    else {
      _CallMemberFunction0
                ((param_1->params).pExceptionObject,
                 (void_t*)((int8)p_Var1->pmfnUnwind + (int8)(param_1->params).pThrowImageBase));
    }
  }
  return;
}
```
