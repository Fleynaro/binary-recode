# Function `crt::seh_guarded_call_int::operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___lambda_2f1ebd5d68526518146ae959c9e734c8__` at `0x14000D304`

## Function information

- **Entry address:** `0x14000D304`
- **Name:** `crt::seh_guarded_call_int::operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___lambda_2f1ebd5d68526518146ae959c9e734c8__`
- **Namespace:** `crt::seh_guarded_call_int`
- **Signature:** `int4 __thiscall operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___lambda_2f1ebd5d68526518146ae959c9e734c8__(::crt::seh_guarded_call_int_* this, ::acrt::lowio_lock_fh_and_call::__l2::_lambda_ad8af0d99a0adf03d037d7dffe354bb5* param_1, ::_close_internal::__l2::_lambda_c9ba49e555ba839a7b07aa3fbecb7617* param_2, ::acrt::lowio_lock_fh_and_call::__l2::_lambda_2f1ebd5d68526518146ae959c9e734c8* param_3)`
- **Body ranges:** `0x14000D304-0x14000D37A`
- **Body address count:** `119`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__lowio_lock_fh.md](acrt__lowio_lock_fh.md) — `lowio_lock_fh` at `0x14000C0A8`
- [acrt__lowio_unlock_fh.md](acrt__lowio_unlock_fh.md) — `lowio_unlock_fh` at `0x14000C0D0`
- [_close_nolock_internal.md](_close_nolock_internal.md) — `_close_nolock_internal` at `0x14000D440`

### Calling functions

- [_close_internal.md](_close_internal.md) — `_close_internal_` at `0x14000D37C`

</details>

## Low p-code

- **Original instructions:** `34`
- **P-code instructions (operations):** `156`

<details>
<summary>Expand low p-code</summary>

### `0x14000D304` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D309` `MOV qword ptr [RSP + 0x20],R9`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D30E` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000D30F` `SUB RSP,0x20`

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

### `0x14000D313` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x14000D316` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x14000D319` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000D31B` `CALL 0x14000c0a8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D320:8)
CALL(ram[0x14000C0A8]:8)
```

### `0x14000D320` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000D321` `MOV RAX,qword ptr [RBX]`

```text
unique_23E00:8 = LOAD(ram, RBX)
RAX = COPY(unique_23E00:8)
```

### `0x14000D324` `MOVSXD RCX,dword ptr [RAX]`

```text
unique_23D00:4 = LOAD(ram, RAX)
RCX = INT_SEXT(unique_23D00:4)
```

### `0x14000D327` `MOV R10,RCX`

```text
R10 = COPY(RCX)
```

### `0x14000D32A` `MOV RDX,qword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000D32E` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x14000D331` `SAR RAX,0x6`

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

### `0x14000D335` `LEA R9,[0x14001a5d0]`

```text
R9 = COPY(0x14001A5D0:8)
```

### `0x14000D33C` `AND R10D,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R10D = INT_AND(R10D, 0x3F:4)
R10 = INT_ZEXT(R10D)
SF = INT_SLESS(R10D, 0x0:4)
ZF = INT_EQUAL(R10D, 0x0:4)
unique_58300:4 = INT_AND(R10D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D340` `LEA R8,[R10 + R10*0x8]`

```text
unique_9300:8 = INT_MULT(R10, 0x8:8)
unique_9500:8 = INT_ADD(R10, unique_9300:8)
R8 = COPY(unique_9500:8)
```

### `0x14000D344` `MOV RAX,qword ptr [R9 + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(R9, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000D348` `TEST byte ptr [RAX + R8*0x8 + 0x38],0x1`

```text
unique_9E00:8 = INT_ADD(0x38:8, RAX)
unique_9F00:8 = INT_MULT(R8, 0x8:8)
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

### `0x14000D34E` `JZ 0x14000d359`

```text
CBRANCH(ram[0x14000D359]:8, ZF)
```

### `0x14000D350` `CALL 0x14000d440`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D355:8)
CALL(ram[0x14000D440]:8)
```

### `0x14000D355` `MOV EBX,EAX`

```text
EBX = COPY(EAX)
RBX = INT_ZEXT(EBX)
```

### `0x14000D357` `JMP 0x14000d367`

```text
BRANCH(ram[0x14000D367]:8)
```

### `0x14000D359` `MOV byte ptr [RDX + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(RDX, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000D35D` `MOV dword ptr [RDX + 0x2c],0x9`

```text
unique_8F00:8 = INT_ADD(RDX, 0x2C:8)
unique_D400:4 = COPY(0x9:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D364` `OR EBX,0xffffffff`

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

### `0x14000D367` `MOV ECX,dword ptr [RDI]`

```text
unique_23D00:4 = LOAD(ram, RDI)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000D369` `CALL 0x14000c0d0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D36E:8)
CALL(ram[0x14000C0D0]:8)
```

### `0x14000D36E` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x14000D370` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000D375` `ADD RSP,0x20`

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

### `0x14000D379` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000D37A` `RET`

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
| Parameter `param_3` | `PdbSignaturePointer_51` |
| Parameter `param_1` | `PdbSignaturePointer_52` |
| Parameter `param_2` | `PdbSignaturePointer_53` |

## Decompiled C

```c
#include "functions/FUN_14000D304/FUN_14000D304.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_14000C0A8/FUN_14000C0A8.h"
#include "functions/FUN_14000C0D0/FUN_14000C0D0.h"
#include "functions/FUN_14000D440/FUN_14000D440.h"
#include "globals/data/_global/default.h"


int4 __thiscall crt::seh_guarded_call_int::operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___lambda_2f1ebd5d68526518146ae959c9e734c8__(::crt::seh_guarded_call_int_* this_, ::acrt::lowio_lock_fh_and_call::__l2::_lambda_ad8af0d99a0adf03d037d7dffe354bb5* param_1, ::_close_internal::__l2::_lambda_c9ba49e555ba839a7b07aa3fbecb7617* param_2, ::acrt::lowio_lock_fh_and_call::__l2::_lambda_2f1ebd5d68526518146ae959c9e734c8* param_3)

{
  int4 iVar1;
  uint4 uVar2;
  crt::cached_ptd_host_* pcVar3;

  acrt::lowio_lock_fh(param_1->fh);
  uVar2 = *param_2->fh;
  pcVar3 = param_2->ptd;
  if ((__pioinfo[(int8)(int4)uVar2 >> 6][uVar2 & 0x3f].osfile & 1) == 0) {
    (pcVar3->_current_errno)._valid = true;
    (pcVar3->_current_errno)._value = 9;
    iVar1 = -1;
  }
  else {
    iVar1 = _close_nolock_internal(uVar2,pcVar3);
  }
  acrt::lowio_unlock_fh(param_3->fh);
  return iVar1;
}
```
