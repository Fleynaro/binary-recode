# Function `_close_internal_` at `0x14000D37C`

## Function information

- **Entry address:** `0x14000D37C`
- **Name:** `_close_internal_`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl _close_internal_(int4 param_1, ::crt::cached_ptd_host_* param_2)`
- **Body ranges:** `0x14000D37C-0x14000D43C`
- **Body address count:** `193`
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

- [_invalid_parameter_internal.md](_invalid_parameter_internal.md) — `_invalid_parameter_internal` at `0x140002984`
- [crt__seh_guarded_call_int__operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___la__A80E391984D19A9D.md](crt__seh_guarded_call_int__operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___la__A80E391984D19A9D.md) — `crt::seh_guarded_call_int::operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___lambda_2f1ebd5d68526518146ae959c9e734c8__` at `0x14000D304`

### Calling functions

- [_fclose_nolock_internal.md](_fclose_nolock_internal.md) — `_fclose_nolock_internal` at `0x14000C2AC`

</details>

## Low p-code

- **Original instructions:** `48`
- **P-code instructions (operations):** `243`

<details>
<summary>Expand low p-code</summary>

### `0x14000D37C` `MOV dword ptr [RSP + 0x8],ECX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000D380` `SUB RSP,0x58`

```text
CF = INT_LESS(RSP, 0x58:8)
OF = INT_SBORROW(RSP, 0x58:8)
RSP = INT_SUB(RSP, 0x58:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D384` `MOVSXD R8,ECX`

```text
R8 = INT_SEXT(ECX)
```

### `0x14000D387` `XOR R9D,R9D`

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

### `0x14000D38A` `CMP R8D,-0x2`

```text
unique_78B00:4 = COPY(R8D)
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

### `0x14000D38E` `JNZ 0x14000d3a8`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D3A8]:8, unique_24F00:1)
```

### `0x14000D390` `MOV byte ptr [RDX + 0x38],0x1`

```text
unique_8F00:8 = INT_ADD(RDX, 0x38:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000D394` `MOV dword ptr [RDX + 0x34],R9D`

```text
unique_8F00:8 = INT_ADD(RDX, 0x34:8)
unique_D400:4 = COPY(R9D)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D398` `MOV byte ptr [RDX + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(RDX, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000D39C` `MOV dword ptr [RDX + 0x2c],0x9`

```text
unique_8F00:8 = INT_ADD(RDX, 0x2C:8)
unique_D400:4 = COPY(0x9:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D3A3` `JMP 0x14000d435`

```text
BRANCH(ram[0x14000D435]:8)
```

### `0x14000D3A8` `TEST ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(ECX, ECX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D3AA` `JS 0x14000d40c`

```text
CBRANCH(ram[0x14000D40C]:8, SF)
```

### `0x14000D3AC` `CMP R8D,dword ptr [0x14001a9d0]`

```text
unique_7A600:4 = COPY(ram[0x14001A9D0]:4)
CF = INT_LESS(R8D, unique_7A600:4)
OF = INT_SBORROW(R8D, unique_7A600:4)
unique_7A800:4 = INT_SUB(R8D, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D3B3` `JNC 0x14000d40c`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000D40C]:8, unique_24D00:1)
```

### `0x14000D3B5` `MOV RCX,R8`

```text
RCX = COPY(R8)
```

### `0x14000D3B8` `LEA R10,[0x14001a5d0]`

```text
R10 = COPY(0x14001A5D0:8)
```

### `0x14000D3BF` `AND ECX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0x3F:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D3C2` `MOV RAX,R8`

```text
RAX = COPY(R8)
```

### `0x14000D3C5` `SAR RAX,0x6`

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

### `0x14000D3C9` `LEA RCX,[RCX + RCX*0x8]`

```text
unique_9300:8 = INT_MULT(RCX, 0x8:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x14000D3CD` `MOV RAX,qword ptr [R10 + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(R10, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000D3D1` `TEST byte ptr [RAX + RCX*0x8 + 0x38],0x1`

```text
unique_9E00:8 = INT_ADD(0x38:8, RAX)
unique_9F00:8 = INT_MULT(RCX, 0x8:8)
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

### `0x14000D3D6` `JZ 0x14000d40c`

```text
CBRANCH(ram[0x14000D40C]:8, ZF)
```

### `0x14000D3D8` `LEA RAX,[RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
RAX = COPY(unique_9D00:8)
```

### `0x14000D3DD` `MOV qword ptr [RSP + 0x40],RDX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D3E2` `MOV dword ptr [RSP + 0x78],R8D`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
unique_D400:4 = COPY(R8D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000D3E7` `LEA RDX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RDX = COPY(unique_9D00:8)
```

### `0x14000D3EC` `MOV dword ptr [RSP + 0x30],R8D`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(R8D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000D3F1` `LEA R9,[RSP + 0x78]`

```text
unique_9D00:8 = INT_ADD(0x78:8, RSP)
R9 = COPY(unique_9D00:8)
```

### `0x14000D3F6` `LEA R8,[RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
R8 = COPY(unique_9D00:8)
```

### `0x14000D3FB` `MOV qword ptr [RSP + 0x38],RAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D400` `LEA RCX,[RSP + 0x70]`

```text
unique_9D00:8 = INT_ADD(0x70:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x14000D405` `CALL 0x14000d304`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D40A:8)
CALL(ram[0x14000D304]:8)
```

### `0x14000D40A` `JMP 0x14000d438`

```text
BRANCH(ram[0x14000D438]:8)
```

### `0x14000D40C` `MOV byte ptr [RDX + 0x38],0x1`

```text
unique_8F00:8 = INT_ADD(RDX, 0x38:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000D410` `XOR R8D,R8D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R8D = INT_XOR(R8D, R8D)
R8 = INT_ZEXT(R8D)
SF = INT_SLESS(R8D, 0x0:4)
ZF = INT_EQUAL(R8D, 0x0:4)
unique_58300:4 = INT_AND(R8D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D413` `MOV dword ptr [RDX + 0x34],R9D`

```text
unique_8F00:8 = INT_ADD(RDX, 0x34:8)
unique_D400:4 = COPY(R9D)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D417` `XOR ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, ECX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D419` `MOV byte ptr [RDX + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(RDX, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000D41D` `MOV qword ptr [RSP + 0x28],RDX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RDX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D422` `MOV dword ptr [RDX + 0x2c],0x9`

```text
unique_8F00:8 = INT_ADD(RDX, 0x2C:8)
unique_D400:4 = COPY(0x9:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000D429` `XOR EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_XOR(EDX, EDX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D42B` `MOV qword ptr [RSP + 0x20],R9`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D430` `CALL 0x140002984`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D435:8)
CALL(ram[0x140002984]:8)
```

### `0x14000D435` `OR EAX,0xffffffff`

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

### `0x14000D438` `ADD RSP,0x58`

```text
CF = INT_CARRY(RSP, 0x58:8)
OF = INT_SCARRY(RSP, 0x58:8)
RSP = INT_ADD(RSP, 0x58:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D43C` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | [`int4`](types/int4.md) |
| Parameter `param_2` | `PdbFunctionType_4266` |

## Decompiled C

```c
#include "functions/FUN_14000D37C/FUN_14000D37C.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002984/FUN_140002984.h"
#include "functions/FUN_14000D304/FUN_14000D304.h"
#include "globals/data/_global/default.h"


int4 __cdecl _close_internal_(int4 param_1, ::crt::cached_ptd_host_* param_2)

{
  int4 iVar1;
  int4 local_res8 [4];
  crt::seh_guarded_call_int_ local_res18 [8];
  acrt::lowio_lock_fh_and_call::__l2::_lambda_2f1ebd5d68526518146ae959c9e734c8 local_res20 [2];
  acrt::lowio_lock_fh_and_call::__l2::_lambda_ad8af0d99a0adf03d037d7dffe354bb5 local_28 [2];
  _close_internal::__l2::_lambda_c9ba49e555ba839a7b07aa3fbecb7617 a_Stack_20 [2];

  if (param_1 == -2) {
    (param_2->_current_doserrno)._valid = true;
    (param_2->_current_doserrno)._value = 0;
    (param_2->_current_errno)._valid = true;
    (param_2->_current_errno)._value = 9;
  }
  else {
    local_res8[0] = param_1;
    if (((-1 < param_1) && ((uint4)param_1 < (uint4)_nhandle)) &&
       ((__pioinfo[(int8)param_1 >> 6][param_1 & 0x3f].osfile & 1) != 0)) {
      a_Stack_20[0].fh = local_res8;
      local_res20[0].fh = param_1;
      local_28[0].fh = param_1;
      a_Stack_20[0].ptd = param_2;
      iVar1 = crt::seh_guarded_call_int::operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___lambda_2f1ebd5d68526518146ae959c9e734c8__
                        (local_res18,local_28,a_Stack_20,local_res20);
      return iVar1;
    }
    (param_2->_current_doserrno)._valid = true;
    (param_2->_current_doserrno)._value = 0;
    (param_2->_current_errno)._valid = true;
    (param_2->_current_errno)._value = 9;
    _invalid_parameter_internal
              (static_cast<wchar_t*>(nullptr),static_cast<wchar_t*>(nullptr),
               static_cast<wchar_t*>(nullptr),0,0,param_2);
  }
  return -1;
}
```
