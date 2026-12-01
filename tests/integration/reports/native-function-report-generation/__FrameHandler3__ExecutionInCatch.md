# Function `__FrameHandler3::ExecutionInCatch` at `0x140005FEC`

## Function information

- **Entry address:** `0x140005FEC`
- **Name:** `__FrameHandler3::ExecutionInCatch`
- **Namespace:** `__FrameHandler3`
- **Signature:** `bool __cdecl ExecutionInCatch(::_xDISPATCHER_CONTEXT* param_1, ::_s_FuncInfo* param_2)`
- **Body ranges:** `0x140005FEC-0x140006015`
- **Body address count:** `42`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__FrameHandler3__CatchTryBlock.md](__FrameHandler3__CatchTryBlock.md) — `__FrameHandler3::CatchTryBlock` at `0x140005E64`
- [__FrameHandler3__StateFromControlPc.md](__FrameHandler3__StateFromControlPc.md) — `StateFromControlPc` at `0x140007AB0`

### Calling functions

- [FindHandler___FrameHandler3.md](FindHandler___FrameHandler3.md) — `FindHandler___FrameHandler3` at `0x140008348`

</details>

## Low p-code

- **Original instructions:** `14`
- **P-code instructions (operations):** `51`

<details>
<summary>Expand low p-code</summary>

### `0x140005FEC` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005FEE` `SUB RSP,0x20`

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

### `0x140005FF2` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x140005FF5` `MOV RDX,RCX`

```text
RDX = COPY(RCX)
```

### `0x140005FF8` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140005FFB` `CALL 0x140007ab0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140006000:8)
CALL(ram[0x140007AB0]:8)
```

### `0x140006000` `MOV EDX,EAX`

```text
EDX = COPY(EAX)
RDX = INT_ZEXT(EDX)
```

### `0x140006002` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140006005` `CALL 0x140005e64`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000600A:8)
CALL(ram[0x140005E64]:8)
```

### `0x14000600A` `TEST RAX,RAX`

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

### `0x14000600D` `SETNZ AL`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
AL = COPY(unique_24F00:1)
```

### `0x140006010` `ADD RSP,0x20`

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

### `0x140006014` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140006015` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`bool`](types/bool.md) |
| Parameter `param_2` | `PdbFunctionType_8486` |
| Parameter `param_1` | `PdbFunctionType_8495` |

## Decompiled C

```c
#include "functions/FUN_140005FEC/FUN_140005FEC.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140005E64/FUN_140005E64.h"
#include "functions/FUN_140007AB0/FUN_140007AB0.h"

namespace __FrameHandler3 {

bool __cdecl ExecutionInCatch(::_xDISPATCHER_CONTEXT* param_1, ::_s_FuncInfo* param_2)

{
  int4 iVar1;
  _s_TryBlockMapEntry* p_Var2;

  iVar1 = FrameHandler3_ns::StateFromControlPc(param_2,param_1);
  p_Var2 = FrameHandler3_ns::CatchTryBlock(param_2,iVar1);
  return p_Var2 != 0;
}
} // namespace __FrameHandler3
```
