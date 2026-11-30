# Function `__FrameHandler3::StateFromIp` at `0x140007AC0`

## Function information

- **Entry address:** `0x140007AC0`
- **Name:** `__FrameHandler3::StateFromIp`
- **Namespace:** `__FrameHandler3`
- **Signature:** `int4 __cdecl StateFromIp(::_s_FuncInfo* param_1, ::_xDISPATCHER_CONTEXT* param_2, uint8 param_3)`
- **Body ranges:** `0x140007AC0-0x140007B24`
- **Body address count:** `101`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`

### Calling functions

- [__FrameHandler3__GetCurrentState.md](__FrameHandler3__GetCurrentState.md) — `__FrameHandler3::GetCurrentState` at `0x140007A14`
- [__FrameHandler3__StateFromControlPc.md](__FrameHandler3__StateFromControlPc.md) — `__FrameHandler3::StateFromControlPc` at `0x140007AB0`
- [__InternalCxxFrameHandler___FrameHandler3.md](__InternalCxxFrameHandler___FrameHandler3.md) — `__InternalCxxFrameHandler___FrameHandler3` at `0x1400094AC`

</details>

## Low p-code

- **Original instructions:** `33`
- **P-code instructions (operations):** `165`

<details>
<summary>Expand low p-code</summary>

### `0x140007AC0` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140007AC2` `SUB RSP,0x20`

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

### `0x140007AC6` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x140007AC9` `TEST RCX,RCX`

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

### `0x140007ACC` `JZ 0x140007b20`

```text
CBRANCH(ram[0x140007B20]:8, ZF)
```

### `0x140007ACE` `MOVSXD R11,dword ptr [RCX + 0x18]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R11 = INT_SEXT(unique_23D00:4)
```

### `0x140007AD2` `MOV R10,qword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R10 = COPY(unique_23E00:8)
```

### `0x140007AD6` `LEA RAX,[R10 + R11*0x1]`

```text
unique_9300:8 = INT_MULT(R11, 0x1:8)
unique_9500:8 = INT_ADD(R10, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x140007ADA` `TEST RAX,RAX`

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

### `0x140007ADD` `JZ 0x140007b20`

```text
CBRANCH(ram[0x140007B20]:8, ZF)
```

### `0x140007ADF` `MOV R8D,dword ptr [RCX + 0x14]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R8D = COPY(unique_23D00:4)
R8 = INT_ZEXT(R8D)
```

### `0x140007AE3` `XOR R9D,R9D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9D = INT_XOR(R9D, R9D)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007AE6` `TEST R8D,R8D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R8D, R8D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007AE9` `JZ 0x140007b1b`

```text
CBRANCH(ram[0x140007B1B]:8, ZF)
```

### `0x140007AEB` `LEA RCX,[R11 + R9*0x8]`

```text
unique_9300:8 = INT_MULT(R9, 0x8:8)
unique_9500:8 = INT_ADD(R11, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x140007AEF` `MOVSXD RDX,dword ptr [RCX + R10*0x1]`

```text
unique_9300:8 = INT_MULT(R10, 0x1:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
unique_23D00:4 = LOAD(ram, unique_9500:8)
RDX = INT_SEXT(unique_23D00:4)
```

### `0x140007AF3` `ADD RDX,R10`

```text
CF = INT_CARRY(RDX, R10)
OF = INT_SCARRY(RDX, R10)
RDX = INT_ADD(RDX, R10)
SF = INT_SLESS(RDX, 0x0:8)
ZF = INT_EQUAL(RDX, 0x0:8)
unique_58300:8 = INT_AND(RDX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007AF6` `CMP RBX,RDX`

```text
unique_7A900:8 = COPY(RDX)
CF = INT_LESS(RBX, unique_7A900:8)
OF = INT_SBORROW(RBX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RBX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007AF9` `JC 0x140007b03`

```text
CBRANCH(ram[0x140007B03]:8, CF)
```

### `0x140007AFB` `INC R9D`

```text
OF = INT_SCARRY(R9D, 0x1:4)
R9D = INT_ADD(R9D, 0x1:4)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007AFE` `CMP R9D,R8D`

```text
unique_7A300:4 = COPY(R8D)
CF = INT_LESS(R9D, unique_7A300:4)
OF = INT_SBORROW(R9D, unique_7A300:4)
unique_7A500:4 = INT_SUB(R9D, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007B01` `JC 0x140007aeb`

```text
CBRANCH(ram[0x140007AEB]:8, CF)
```

### `0x140007B03` `TEST R9D,R9D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(R9D, R9D)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007B06` `JZ 0x140007b1b`

```text
CBRANCH(ram[0x140007B1B]:8, ZF)
```

### `0x140007B08` `LEA ECX,[R9 + -0x1]`

```text
unique_8F00:8 = INT_ADD(R9, 0xFFFFFFFFFFFFFFFF:8)
ECX = SUBPIECE(unique_8F00:8, 0x0:4)
RCX = INT_ZEXT(ECX)
```

### `0x140007B0C` `LEA RAX,[R10 + RCX*0x8]`

```text
unique_9300:8 = INT_MULT(RCX, 0x8:8)
unique_9500:8 = INT_ADD(R10, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x140007B10` `MOV EAX,dword ptr [RAX + R11*0x1 + 0x4]`

```text
unique_9E00:8 = INT_ADD(0x4:8, RAX)
unique_9F00:8 = INT_MULT(R11, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23D00:4 = LOAD(ram, unique_A100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140007B15` `ADD RSP,0x20`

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

### `0x140007B19` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140007B1A` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140007B1B` `OR EAX,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_OR(EAX, 0xFFFFFFFF:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140007B1E` `JMP 0x140007b15`

```text
BRANCH(ram[0x140007B15]:8)
```

### `0x140007B20` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140007B25:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `param_1` | `PdbFunctionType_8486` |
| Parameter `param_2` | `PdbFunctionType_8495` |
| Parameter `param_3` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140007AC0/FUN_140007AC0.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"

namespace __FrameHandler3 {

int4 __cdecl StateFromIp(::_s_FuncInfo* param_1, ::_xDISPATCHER_CONTEXT* param_2, uint8 param_3)

{
  uint4 uVar1;
  uint8 uVar2;
  int8 iVar3;
  int8 iVar4;

  if (param_1 != 0) {
    iVar3 = (int8)param_1->dispIPtoStateMap;
    iVar4 = param_2->ImageBase;
    if (iVar4 + iVar3 != 0) {
      uVar2 = 0;
      if (param_1->nIPMapEntries != 0) {
        do {
          if (param_3 < (uint8)(*(int4 *)(iVar3 + uVar2 * 8 + iVar4) + iVar4)) break;
          uVar1 = (int4)uVar2 + 1;
          uVar2 = (uint8)uVar1;
        } while (uVar1 < param_1->nIPMapEntries);
        if ((int4)uVar2 != 0) {
          return *(int4 *)(iVar4 + (uint8)((int4)uVar2 - 1) * 8 + 4 + iVar3);
        }
      }
      return -1;
    }
  }
                    /* WARNING: Subroutine does not return */
  abort();
}
} // namespace __FrameHandler3
```
