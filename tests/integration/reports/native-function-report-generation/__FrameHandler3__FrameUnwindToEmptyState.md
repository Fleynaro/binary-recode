# Function `__FrameHandler3::FrameUnwindToEmptyState` at `0x140006020`

## Function information

- **Entry address:** `0x140006020`
- **Name:** `__FrameHandler3::FrameUnwindToEmptyState`
- **Namespace:** `__FrameHandler3`
- **Signature:** `void_t __cdecl FrameUnwindToEmptyState(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3)`
- **Body ranges:** `0x140006020-0x140006083`
- **Body address count:** `100`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__FrameHandler3__CatchTryBlock.md](__FrameHandler3__CatchTryBlock.md) — `__FrameHandler3::CatchTryBlock` at `0x140005E64`
- [__FrameHandler3__GetEstablisherFrame.md](__FrameHandler3__GetEstablisherFrame.md) — `__FrameHandler3::GetEstablisherFrame` at `0x1400060B8`
- [__FrameHandler3__StateFromControlPc.md](__FrameHandler3__StateFromControlPc.md) — `StateFromControlPc` at `0x140007AB0`
- [__FrameHandler3__FrameUnwindToState.md](__FrameHandler3__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A2E4`

### Calling functions

- [__InternalCxxFrameHandler___FrameHandler3.md](__InternalCxxFrameHandler___FrameHandler3.md) — `__InternalCxxFrameHandler___FrameHandler3` at `0x1400094AC`

</details>

## Low p-code

- **Original instructions:** `29`
- **P-code instructions (operations):** `91`

<details>
<summary>Expand low p-code</summary>

### `0x140006020` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140006025` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000602A` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000602B` `SUB RSP,0x20`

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

### `0x14000602F` `LEA R9,[RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x140006034` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x140006037` `MOV RDI,RDX`

```text
RDI = COPY(RDX)
```

### `0x14000603A` `CALL 0x1400060b8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000603F:8)
CALL(ram[0x1400060B8]:8)
```

### `0x14000603F` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x140006042` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140006045` `MOV RSI,RAX`

```text
RSI = COPY(RAX)
```

### `0x140006048` `CALL 0x140007ab0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000604D:8)
CALL(ram[0x140007AB0]:8)
```

### `0x14000604D` `MOV EDX,EAX`

```text
EDX = COPY(EAX)
RDX = INT_ZEXT(EDX)
```

### `0x14000604F` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140006052` `CALL 0x140005e64`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006057:8)
CALL(ram[0x140005E64]:8)
```

### `0x140006057` `TEST RAX,RAX`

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

### `0x14000605A` `JNZ 0x140006062`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140006062]:8, unique_24F00:1)
```

### `0x14000605C` `OR R9D,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9D = INT_OR(R9D, 0xFFFFFFFF:4)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140006060` `JMP 0x140006066`

```text
BRANCH(ram[0x140006066]:8)
```

### `0x140006062` `MOV R9D,dword ptr [RAX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R9D = COPY(unique_23D00:4)
R9 = INT_ZEXT(R9D)
```

### `0x140006066` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x140006069` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x14000606C` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x14000606F` `CALL 0x14000a2e4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006074:8)
CALL(ram[0x14000A2E4]:8)
```

### `0x140006074` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140006079` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000607E` `ADD RSP,0x20`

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

### `0x140006082` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140006083` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_3` | `PdbFunctionType_8486` |
| Parameter `param_2` | `PdbFunctionType_8495` |
| Parameter `param_1` | `PdbSimplePointer_6` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140006020/FUN_140006020.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140005E64/FUN_140005E64.h"
#include "functions/FUN_1400060B8/FUN_1400060B8.h"
#include "functions/FUN_140007AB0/FUN_140007AB0.h"
#include "functions/FUN_14000A2E4/FUN_14000A2E4.h"

namespace __FrameHandler3 {

void_t __cdecl FrameUnwindToEmptyState(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3)

{
  int4 iVar1;
  uint8* puVar2;
  _s_TryBlockMapEntry* p_Var3;
  uint8 local_res20;

  puVar2 = FrameHandler3_ns::GetEstablisherFrame(param_1,param_2,param_3,&local_res20);
  iVar1 = FrameHandler3_ns::StateFromControlPc(param_3,param_2);
  p_Var3 = FrameHandler3_ns::CatchTryBlock(param_3,iVar1);
  if (p_Var3 == 0) {
    iVar1 = -1;
  }
  else {
    iVar1 = p_Var3->tryHigh;
  }
  FrameHandler3_ns::FrameUnwindToState_(puVar2,param_2,param_3,iVar1);
  return;
}
} // namespace __FrameHandler3
```
