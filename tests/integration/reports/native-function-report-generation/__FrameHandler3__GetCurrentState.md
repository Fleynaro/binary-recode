# Function `__FrameHandler3::GetCurrentState` at `0x140007A14`

## Function information

- **Entry address:** `0x140007A14`
- **Name:** `__FrameHandler3::GetCurrentState`
- **Namespace:** `__FrameHandler3`
- **Signature:** `int4 __cdecl GetCurrentState(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3)`
- **Body ranges:** `0x140007A14-0x140007A3A`
- **Body address count:** `39`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__FrameHandler3__StateFromIp.md](__FrameHandler3__StateFromIp.md) — `__FrameHandler3::StateFromIp` at `0x140007AC0`

### Calling functions

- [__FrameHandler3__FrameUnwindToState.md](__FrameHandler3__FrameUnwindToState.md) — `FrameUnwindToState_` at `0x14000A2E4`

</details>

## Low p-code

- **Original instructions:** `12`
- **P-code instructions (operations):** `50`

<details>
<summary>Expand low p-code</summary>

### `0x140007A14` `SUB RSP,0x28`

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

### `0x140007A18` `MOVSXD R9,dword ptr [R8 + 0x1c]`

```text
unique_8F00:8 = INT_ADD(R8, 0x1C:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R9 = INT_SEXT(unique_23D00:4)
```

### `0x140007A1C` `MOV R10,R8`

```text
R10 = COPY(R8)
```

### `0x140007A1F` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x140007A22` `MOV EAX,dword ptr [R9 + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(R9, unique_9300:8)
unique_23D00:4 = LOAD(ram, unique_9500:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140007A26` `CMP EAX,-0x2`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFE:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFE:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFE:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007A29` `JNZ 0x140007a36`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140007A36]:8, unique_24F00:1)
```

### `0x140007A2B` `MOV R8,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
R8 = COPY(unique_23E00:8)
```

### `0x140007A2E` `MOV RCX,R10`

```text
RCX = COPY(R10)
```

### `0x140007A31` `CALL 0x140007ac0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007A36:8)
CALL(ram[0x140007AC0]:8)
```

### `0x140007A36` `ADD RSP,0x28`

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

### `0x140007A3A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_3` | `PdbFunctionType_8486` |
| Parameter `param_2` | `PdbFunctionType_8495` |
| Parameter `param_1` | `PdbSimplePointer_6` |

## Decompiled C

```c
#include "functions/FUN_140007A14/FUN_140007A14.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140007AC0/FUN_140007AC0.h"

namespace __FrameHandler3 {

int4 __cdecl GetCurrentState(uint8* param_1, ::_xDISPATCHER_CONTEXT* param_2, ::_s_FuncInfo* param_3)

{
  int4 iVar1;

  iVar1 = *(int4 *)((int8)param_3->dispUwindHelp + *param_1);
  if (iVar1 == -2) {
    iVar1 = FrameHandler3_ns::StateFromIp(param_3,param_2,param_2->ControlPc);
  }
  return iVar1;
}
} // namespace __FrameHandler3
```
