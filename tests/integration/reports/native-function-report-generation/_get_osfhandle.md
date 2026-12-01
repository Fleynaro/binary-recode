# Function `_get_osfhandle` at `0x14000C1B4`

## Function information

- **Entry address:** `0x14000C1B4`
- **Name:** `_get_osfhandle`
- **Namespace:** `Global`
- **Signature:** `int8 __cdecl _get_osfhandle(int4 param_1)`
- **Body ranges:** `0x14000C1B4-0x14000C228`
- **Body address count:** `117`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_invalid_parameter_noinfo.md](_invalid_parameter_noinfo.md) — `_invalid_parameter_noinfo` at `0x140002A3C`
- [__doserrno.md](__doserrno.md) — `__doserrno` at `0x140002B98`
- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`

### Calling functions

- [crt__seh_guarded_call_int__operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___la__97DFA68C2D0A1A84.md](crt__seh_guarded_call_int__operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___la__97DFA68C2D0A1A84.md) — `crt::seh_guarded_call_int::operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__` at `0x14000C3EC`
- [common__lseek_nolock___int64.md](common__lseek_nolock___int64.md) — `lseek_nolock___int64` at `0x14000D188`
- [_close_nolock_internal.md](_close_nolock_internal.md) — `_close_nolock_internal` at `0x14000D440`

</details>

## Low p-code

- **Original instructions:** `31`
- **P-code instructions (operations):** `193`

<details>
<summary>Expand low p-code</summary>

### `0x14000C1B4` `SUB RSP,0x28`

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

### `0x14000C1B8` `CMP ECX,-0x2`

```text
unique_78B00:4 = COPY(ECX)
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

### `0x14000C1BB` `JNZ 0x14000c1d2`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000C1D2]:8, unique_24F00:1)
```

### `0x14000C1BD` `CALL 0x140002b98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C1C2:8)
CALL(ram[0x140002B98]:8)
```

### `0x14000C1C2` `AND dword ptr [RAX],0x0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, RAX)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, RAX, unique_D400:4)
unique_D400:4 = LOAD(ram, RAX)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RAX)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RAX)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C1C5` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C1CA:8)
CALL(ram[0x140002BBC]:8)
```

### `0x14000C1CA` `MOV dword ptr [RAX],0x9`

```text
unique_D400:4 = COPY(0x9:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x14000C1D0` `JMP 0x14000c220`

```text
BRANCH(ram[0x14000C220]:8)
```

### `0x14000C1D2` `TEST ECX,ECX`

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

### `0x14000C1D4` `JS 0x14000c208`

```text
CBRANCH(ram[0x14000C208]:8, SF)
```

### `0x14000C1D6` `CMP ECX,dword ptr [0x14001a9d0]`

```text
unique_7A600:4 = COPY(ram[0x14001A9D0]:4)
CF = INT_LESS(ECX, unique_7A600:4)
OF = INT_SBORROW(ECX, unique_7A600:4)
unique_7A800:4 = INT_SUB(ECX, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C1DC` `JNC 0x14000c208`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x14000C208]:8, unique_24D00:1)
```

### `0x14000C1DE` `MOVSXD RCX,ECX`

```text
RCX = INT_SEXT(ECX)
```

### `0x14000C1E1` `LEA R8,[0x14001a5d0]`

```text
R8 = COPY(0x14001A5D0:8)
```

### `0x14000C1E8` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x14000C1EB` `AND ECX,0x3f`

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

### `0x14000C1EE` `SHR RAX,0x6`

```text
unique_CF800:4 = INT_AND(0x6:4, 0x3F:4)
unique_CF900:8 = COPY(RAX)
RAX = INT_RIGHT(RAX, unique_CF800:4)
unique_5BE00:1 = INT_EQUAL(unique_CF800:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CF800:4, 0x1:4)
unique_5C000:8 = INT_RIGHT(unique_CF900:8, unique_5BF00:4)
unique_5C100:8 = INT_AND(unique_5C000:8, 0x1:8)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:8, 0x0:8)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CF800:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CF900:8, 0x0:8)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CF800:4, 0x0:4)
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

### `0x14000C1F2` `LEA RDX,[RCX + RCX*0x8]`

```text
unique_9300:8 = INT_MULT(RCX, 0x8:8)
unique_9500:8 = INT_ADD(RCX, unique_9300:8)
RDX = COPY(unique_9500:8)
```

### `0x14000C1F6` `MOV RAX,qword ptr [R8 + RAX*0x8]`

```text
unique_9300:8 = INT_MULT(RAX, 0x8:8)
unique_9500:8 = INT_ADD(R8, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C1FA` `TEST byte ptr [RAX + RDX*0x8 + 0x38],0x1`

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

### `0x14000C1FF` `JZ 0x14000c208`

```text
CBRANCH(ram[0x14000C208]:8, ZF)
```

### `0x14000C201` `MOV RAX,qword ptr [RAX + RDX*0x8 + 0x28]`

```text
unique_9E00:8 = INT_ADD(0x28:8, RAX)
unique_9F00:8 = INT_MULT(RDX, 0x8:8)
unique_A100:8 = INT_ADD(unique_9E00:8, unique_9F00:8)
unique_23E00:8 = LOAD(ram, unique_A100:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000C206` `JMP 0x14000c224`

```text
BRANCH(ram[0x14000C224]:8)
```

### `0x14000C208` `CALL 0x140002b98`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C20D:8)
CALL(ram[0x140002B98]:8)
```

### `0x14000C20D` `AND dword ptr [RAX],0x0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, RAX)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, RAX, unique_D400:4)
unique_D400:4 = LOAD(ram, RAX)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RAX)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, RAX)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C210` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C215:8)
CALL(ram[0x140002BBC]:8)
```

### `0x14000C215` `MOV dword ptr [RAX],0x9`

```text
unique_D400:4 = COPY(0x9:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x14000C21B` `CALL 0x140002a3c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000C220:8)
CALL(ram[0x140002A3C]:8)
```

### `0x14000C220` `OR RAX,-0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_OR(RAX, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000C224` `ADD RSP,0x28`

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

### `0x14000C228` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | [`int4`](types/int4.md) |
| Return type | [`int8`](types/int8.md) |

## Decompiled C

```c
#include "functions/FUN_14000C1B4/FUN_14000C1B4.h"
#include "types/builtins.h"
#include "functions/FUN_140002A3C/FUN_140002A3C.h"
#include "functions/FUN_140002B98/FUN_140002B98.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "globals/data/_global/default.h"


int8 __cdecl _get_osfhandle(int4 param_1)

{
  uint4* puVar1;
  int4* piVar2;

  if (param_1 == -2) {
    puVar1 = __doserrno();
    *puVar1 = 0;
    piVar2 = _errno();
    *piVar2 = 9;
  }
  else {
    if ((-1 < param_1) && ((uint4)param_1 < (uint4)_nhandle)) {
      if ((__pioinfo[(uint8)(int8)param_1 >> 6][param_1 & 0x3fU].osfile & 1) != 0) {
        return __pioinfo[(uint8)(int8)param_1 >> 6][param_1 & 0x3fU].osfhnd;
      }
    }
    puVar1 = __doserrno();
    *puVar1 = 0;
    piVar2 = _errno();
    *piVar2 = 9;
    _invalid_parameter_noinfo();
  }
  return -1;
}
```
