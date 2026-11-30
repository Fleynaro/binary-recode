# Function `crt::seh_guarded_call_int::operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__` at `0x14000C3EC`

## Function information

- **Entry address:** `0x14000C3EC`
- **Name:** `crt::seh_guarded_call_int::operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__`
- **Namespace:** `crt::seh_guarded_call_int`
- **Signature:** `int4 __thiscall operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__(::crt::seh_guarded_call_int_* this, ::acrt::lowio_lock_fh_and_call::__l2::_lambda_a37b2b86f63e897a80ea819b0eb08c01* param_1, ::_commit::__l2::_lambda_38ce7e780aa69e748d6df282ebc68efe* param_2, ::acrt::lowio_lock_fh_and_call::__l2::_lambda_99fb1378e971ab6e7edea83e3a7a83a2* param_3)`
- **Body ranges:** `0x14000C3EC-0x14000C476`
- **Body address count:** `139`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `5`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [__doserrno.md](__doserrno.md) — `__doserrno` at `0x140002B98`
- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`
- [acrt__lowio_lock_fh.md](acrt__lowio_lock_fh.md) — `acrt::lowio_lock_fh` at `0x14000C0A8`
- [acrt__lowio_unlock_fh.md](acrt__lowio_unlock_fh.md) — `acrt::lowio_unlock_fh` at `0x14000C0D0`
- [_get_osfhandle.md](_get_osfhandle.md) — `_get_osfhandle` at `0x14000C1B4`

### Calling functions

- [_commit.md](_commit.md) — `_commit_` at `0x14000C478`

</details>

## Low p-code

- **Original instructions:** `40`
- **P-code instructions (operations):** `186`

<details>
<summary>Expand low p-code</summary>

### `0x14000C3EC` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C3F1` `MOV qword ptr [RSP + 0x20],R9`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000C3F6` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000C3F7` `SUB RSP,0x20`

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

### `0x14000C3FB` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x14000C3FE` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x14000C401` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000C403` `CALL 0x14000c0a8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C408:8)
CALL(ram[0x14000C0A8]:8)
```

### `0x14000C408` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000C409` `MOV RAX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RAX = COPY(unique_23E00:8)
```

### `0x14000C40C` `MOVSXD RCX,dword ptr [RAX]`

```text
unique_23D00:4 = LOAD(ram, RAX)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000C40F` `MOV RDX,RCX`

```text
RDX = COPY(RCX)
```

### `0x14000C412` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x14000C415` `SAR RAX,0x6`

```text
unique_C3A00:4 = INT_AND(0x6:4, 0x3F:4)
unique_C3B00:8 = COPY(RAX)
RAX = INT_SRIGHT(RAX, unique_C3A00:4)
unique_5B800:1 = INT_EQUAL(unique_C3A00:4, 0x0:4)
unique_5B900:4 = INT_SUB(unique_C3A00:4, 0x1:4)
unique_5BA00:8 = INT_SRIGHT(unique_C3B00:8, unique_5B900:4)
unique_5BB00:8 = INT_AND(unique_5BA00:8, 0x1:8)
unique_5BC00:1 = INT_NOTEQUAL(unique_5BB00:8, 0x0:8)
unique_0:1 = COPY(unique_5B800:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5B800:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5BC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5BD00:1 = INT_EQUAL(unique_C3A00:4, 0x1:4)
unique_0:1 = COPY(unique_5BD00:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5BD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_C3A00:4, 0x0:4)
unique_58A00:1 = INT_SLESS(RAX, 0x0:8)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(RAX, 0x0:8)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:8 = INT_AND(RAX, 0xFF:8)
unique_59600:1 = POPCOUNT(unique_59500:8)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000C419` `LEA R8,[0x14001a5d0]`

```text
R8 = COPY(0x14001A5D0:8)
```

### `0x14000C420` `AND EDX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_AND(EDX, 0x3F:4)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C423` `LEA RDX,[RDX + RDX*0x8]`

```text
unique_9300:8 = INT_MULT(RDX, 0x8:8)
unique_9500:8 = INT_ADD(RDX, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x14000C427` `MOV RAX,qword ptr [R8 + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C42B` `TEST byte ptr [RAX + RDX*0x8 + 0x38],0x1`

```text
unique_9E00:8 = INT_ADD(0x38:8, RAX)
unique_9F00:8 = INT_MULT(RDX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_23B00:1 = LOAD(ram, unique_A100:8)
unique_D2700:1 = INT_AND(unique_23B00:1, 0x1:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C430` `JZ 0x14000c455`

```text
CBRANCH(ram[0x14000C455]:8, ZF)
```

### `0x14000C432` `CALL 0x14000c1b4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C437:8)
CALL(ram[0x14000C1B4]:8)
```

### `0x14000C437` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x14000C43A` `CALL qword ptr [0x14000e1a0]`

```text
unique_75000:8 = COPY(ram[0x14000E1A0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C440:8)
CALLIND(unique_75000:8)
```

### `0x14000C440` `XOR EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_XOR(EBX, EBX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C442` `TEST EAX,EAX`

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

### `0x14000C444` `JNZ 0x14000c463`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000C463]:8, unique_24F00:1)
```

### `0x14000C446` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C44C:8)
CALLIND(unique_75000:8)
```

### `0x14000C44C` `MOV EBX,EAX`

```text
EBX = COPY(EAX)
RBX = INT_ZEXT(EBX)
```

### `0x14000C44E` `CALL 0x140002b98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C453:8)
CALL(ram[0x140002B98]:8)
```

### `0x14000C453` `MOV dword ptr [RAX],EBX`

```text
unique_D400:4 = COPY(EBX)
STORE(ram, RAX, unique_D400:4)
```

### `0x14000C455` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C45A:8)
CALL(ram[0x140002BBC]:8)
```

### `0x14000C45A` `MOV dword ptr [RAX],0x9`

```text
unique_D400:4 = COPY(0x9:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x14000C460` `OR EBX,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_OR(EBX, 0xFFFFFFFF:4)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C463` `MOV ECX,dword ptr [RDI]`

```text
unique_23D00:4 = LOAD(ram, RDI)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000C465` `CALL 0x14000c0d0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C46A:8)
CALL(ram[0x14000C0D0]:8)
```

### `0x14000C46A` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x14000C46C` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000C471` `ADD RSP,0x20`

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

### `0x14000C475` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000C476` `RET`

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
| Parameter `this` | `PdbSignaturePointer_31` |
| Parameter `param_3` | `PdbSignaturePointer_48` |
| Parameter `param_2` | `PdbSignaturePointer_49` |
| Parameter `param_1` | `PdbSignaturePointer_50` |

## Decompiled C

```c
#include "functions/FUN_14000C3EC/FUN_14000C3EC.h"
#include "types/builtins.h"
#include "functions/FUN_140002B98/FUN_140002B98.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "functions/FUN_14000C0A8/FUN_14000C0A8.h"
#include "functions/FUN_14000C0D0/FUN_14000C0D0.h"
#include "functions/FUN_14000C1B4/FUN_14000C1B4.h"
#include "globals/data/_global/default.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int4 __thiscall crt::seh_guarded_call_int::operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__(::crt::seh_guarded_call_int_* this_, ::acrt::lowio_lock_fh_and_call::__l2::_lambda_a37b2b86f63e897a80ea819b0eb08c01* param_1, ::_commit::__l2::_lambda_38ce7e780aa69e748d6df282ebc68efe* param_2, ::acrt::lowio_lock_fh_and_call::__l2::_lambda_99fb1378e971ab6e7edea83e3a7a83a2* param_3)

{
  int4 iVar1;
  uint4 uVar2;
  int8 iVar3;
  uint4* puVar4;
  int4* piVar5;
  int4 iVar6;

  acrt::lowio_lock_fh(param_1->fh);
  uVar2 = *param_2->fh;
  if ((__pioinfo[(int8)(int4)uVar2 >> 6][uVar2 & 0x3f].osfile & 1) != 0) {
    iVar3 = _get_osfhandle(uVar2);
    iVar1 = __imp_FlushFileBuffers(iVar3);
    iVar6 = 0;
    if (iVar1 != 0) goto code_r0x00014000c463;
    uVar2 = __imp_GetLastError();
    puVar4 = __doserrno();
    *puVar4 = uVar2;
  }
  piVar5 = _errno();
  *piVar5 = 9;
  iVar6 = -1;
code_r0x00014000c463:
  acrt::lowio_unlock_fh(param_3->fh);
  return iVar6;
}
```
