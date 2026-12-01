# Function `GS::HandlerCheckCommon` at `0x14000B1F4`

## Function information

- **Entry address:** `0x14000B1F4`
- **Name:** `GS::HandlerCheckCommon`
- **Namespace:** `GS`
- **Signature:** `void_t __cdecl HandlerCheckCommon(void_t* param_1, ::_DISPATCHER_CONTEXT* param_2, ::GS::HANDLER_DATA* param_3)`
- **Body ranges:** `0x14000B1F4-0x14000B24E`
- **Body address count:** `91`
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

- [__security_check_cookie.md](__security_check_cookie.md) — `__security_check_cookie` at `0x14000D790`

### Calling functions

- [GS__HandlerCheck.md](GS__HandlerCheck.md) — `GS::HandlerCheck` at `0x14000B1D4`
- [GS__HandlerCheck_SEH.md](GS__HandlerCheck_SEH.md) — `GS::HandlerCheck_SEH` at `0x14000B38C`
- [GS__HandlerCheck_EH.md](GS__HandlerCheck_EH.md) — `HandlerCheck_EH` at `0x14000D69C`

</details>

## Low p-code

- **Original instructions:** `28`
- **P-code instructions (operations):** `135`

<details>
<summary>Expand low p-code</summary>

### `0x14000B1F4` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000B1F6` `MOV R11D,dword ptr [R8]`

```text
unique_23D00:4 = LOAD(ram, R8)
R11D = COPY(unique_23D00:4)
R11 = INT_ZEXT(R11D)
```

### `0x14000B1F9` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x14000B1FC` `AND R11D,0xfffffff8`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R11D = INT_AND(R11D, 0xFFFFFFF8:4)
R11 = INT_ZEXT(R11D)
SF = INT_SLESS(R11D, 0x0:4)
ZF = INT_EQUAL(R11D, 0x0:4)
unique_58300:4 = INT_AND(R11D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B200` `MOV R9,RCX`

```text
R9 = COPY(RCX)
```

### `0x14000B203` `TEST byte ptr [R8],0x4`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, R8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x4:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B207` `MOV R10,RCX`

```text
R10 = COPY(RCX)
```

### `0x14000B20A` `JZ 0x14000b21f`

```text
CBRANCH(ram[0x14000B21F]:8, ZF)
```

### `0x14000B20C` `MOV EAX,dword ptr [R8 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R8, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000B210` `MOVSXD R10,dword ptr [R8 + 0x4]`

```text
unique_8F00:8 = INT_ADD(R8, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
R10 = INT_SEXT(unique_23D00:4)
```

### `0x14000B214` `NEG EAX`

```text
CF = INT_NOTEQUAL(EAX, 0x0:4)
OF = INT_SBORROW(0x0:4, EAX)
EAX = INT_2COMP(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
RAX = INT_ZEXT(EAX)
```

### `0x14000B216` `ADD R10,RCX`

```text
CF = INT_CARRY(R10, RCX)
OF = INT_SCARRY(R10, RCX)
R10 = INT_ADD(R10, RCX)
SF = INT_SLESS(R10, 0x0:8)
ZF = INT_EQUAL(R10, 0x0:8)
unique_58300:8 = INT_AND(R10, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B219` `MOVSXD RCX,EAX`

```text
RCX = INT_SEXT(EAX)
```

### `0x14000B21C` `AND R10,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R10 = INT_AND(R10, RCX)
SF = INT_SLESS(R10, 0x0:8)
ZF = INT_EQUAL(R10, 0x0:8)
unique_58300:8 = INT_AND(R10, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B21F` `MOVSXD RAX,R11D`

```text
RAX = INT_SEXT(R11D)
```

### `0x14000B222` `MOV RDX,qword ptr [RAX + R10*0x1]`

```text
unique_9300:8 = INT_MULT(R10, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000B226` `MOV RAX,qword ptr [RBX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000B22A` `MOV ECX,dword ptr [RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000B22D` `MOV RAX,qword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000B231` `TEST byte ptr [RCX + RAX*0x1 + 0x3],0xf`

```text
unique_9E00:8 = INT_ADD(0x3:8, RCX)
unique_9F00:8 = INT_MULT(RAX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_A100:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0xF:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B236` `JZ 0x14000b243`

```text
CBRANCH(ram[0x14000B243]:8, ZF)
```

### `0x14000B238` `MOVZX EAX,byte ptr [RCX + RAX*0x1 + 0x3]`

```text
unique_9E00:8 = INT_ADD(0x3:8, RCX)
unique_9F00:8 = INT_MULT(RAX, 0x1:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23B00:1 = LOAD(ram, unique_A100:8)
EAX = INT_ZEXT(unique_23B00:1)
RAX = INT_ZEXT(EAX)
```

### `0x14000B23D` `AND EAX,0xfffffff0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_AND(EAX, 0xFFFFFFF0:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B240` `ADD R9,RAX`

```text
CF = INT_CARRY(R9, RAX)
OF = INT_SCARRY(R9, RAX)
R9 = INT_ADD(R9, RAX)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B243` `XOR R9,RDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9 = INT_XOR(R9, RDX)
SF = INT_SLESS(R9, 0x0:8)
ZF = INT_EQUAL(R9, 0x0:8)
unique_58300:8 = INT_AND(R9, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000B246` `MOV RCX,R9`

```text
RCX = COPY(R9)
```

### `0x14000B249` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000B24A` `JMP 0x14000d790`

```text
BRANCH(ram[0x14000D790]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_3` | `PdbFunctionType_10130` |
| Parameter `param_2` | `PdbFunctionType_7787` |
| Parameter `param_1` | `PdbVoidPointer` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000B1F4/FUN_14000B1F4.h"
#include "types/builtins.h"
#include "types/pdb/GS/GS.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_14000D790/FUN_14000D790.h"

namespace GS {

/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void_t __cdecl HandlerCheckCommon(void_t* param_1, ::_DISPATCHER_CONTEXT* param_2, ::GS::HANDLER_DATA* param_3)

{
  return;
}
} // namespace GS
```
