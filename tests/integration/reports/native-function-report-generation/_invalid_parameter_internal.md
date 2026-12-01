# Function `_invalid_parameter_internal` at `0x140002984`

## Function information

- **Entry address:** `0x140002984`
- **Name:** `_invalid_parameter_internal`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _invalid_parameter_internal(wchar_t* param_1, wchar_t* param_2, wchar_t* param_3, uint4 param_4, uint8 param_5, ::crt::cached_ptd_host_* param_6)`
- **Body ranges:** `0x140002984-0x140002A39`
- **Body address count:** `182`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `6`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [crt__cached_ptd_host__get_raw_ptd_noexit.md](crt__cached_ptd_host__get_raw_ptd_noexit.md) — `crt::cached_ptd_host::get_raw_ptd_noexit` at `0x1400026C0`
- [crt__state_management__dual__state__global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsig__AF384D8FA9C97C0C.md](crt__state_management__dual__state__global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsig__AF384D8FA9C97C0C.md) — `crt::state_management::dual::state::global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64::value` at `0x14000272C`
- [_invoke_watson.md](_invoke_watson.md) — `_invoke_watson` at `0x140002A5C`
- [guard__dispatch_icall.md](guard__dispatch_icall.md) — `dispatch_icall` at `0x14000D730`

### Calling functions

- [_invalid_parameter.md](_invalid_parameter.md) — `_invalid_parameter` at `0x1400028E8`
- [_fclose_internal.md](_fclose_internal.md) — `_fclose_internal_` at `0x14000C230`
- [_fclose_nolock_internal.md](_fclose_nolock_internal.md) — `_fclose_nolock_internal` at `0x14000C2AC`
- [_write_internal.md](_write_internal.md) — `_write_internal` at `0x14000CD38`
- [_write_nolock.md](_write_nolock.md) — `_write_nolock` at `0x14000CE58`
- [_close_internal.md](_close_internal.md) — `_close_internal_` at `0x14000D37C`

</details>

## Low p-code

- **Original instructions:** `49`
- **P-code instructions (operations):** `174`

<details>
<summary>Expand low p-code</summary>

### `0x140002984` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002989` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000298E` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002993` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002994` `SUB RSP,0x30`

```text
CF = INT_LESS(RSP, 0x30:8)
OF = INT_SBORROW(RSP, 0x30:8)
RSP = INT_SUB(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002998` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x14000299B` `MOV EBX,R9D`

```text
EBX = COPY(R9D)
RBX = INT_ZEXT(EBX)
```

### `0x14000299E` `MOV RCX,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400029A3` `MOV RDI,R8`

```text
RDI = COPY(R8)
```

### `0x1400029A6` `MOV RSI,RDX`

```text
RSI = COPY(RDX)
```

### `0x1400029A9` `CALL 0x1400026c0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400029AE:8)
CALL(ram[0x1400026C0]:8)
```

### `0x1400029AE` `TEST RAX,RAX`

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

### `0x1400029B1` `JZ 0x1400029ef`

```text
CBRANCH(ram[0x1400029EF]:8, ZF)
```

### `0x1400029B3` `MOV RAX,qword ptr [RAX + 0x3b8]`

```text
unique_9100:8 = INT_ADD(RAX, 0x3B8:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RAX = COPY(unique_23E00:8)
```

### `0x1400029BA` `TEST RAX,RAX`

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

### `0x1400029BD` `JZ 0x1400029ef`

```text
CBRANCH(ram[0x1400029EF]:8, ZF)
```

### `0x1400029BF` `MOV R9D,EBX`

```text
R9D = COPY(EBX)
R9 = INT_ZEXT(R9D)
```

### `0x1400029C2` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x1400029C5` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x1400029C8` `MOV RCX,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RCX = COPY(unique_23E00:8)
```

### `0x1400029CD` `MOV qword ptr [RSP + 0x20],RCX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400029D2` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x1400029D5` `CALL 0x14000d730`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400029DA:8)
CALL(ram[0x14000D730]:8)
```

### `0x1400029DA` `MOV RBX,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400029DF` `MOV RBP,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x1400029E4` `MOV RSI,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400029E9` `ADD RSP,0x30`

```text
CF = INT_CARRY(RSP, 0x30:8)
OF = INT_SCARRY(RSP, 0x30:8)
RSP = INT_ADD(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400029ED` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400029EE` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400029EF` `MOV RDX,qword ptr [RSP + 0x68]`

```text
unique_9D00:8 = INT_ADD(0x68:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDX = COPY(unique_23E00:8)
```

### `0x1400029F4` `LEA RCX,[0x140019ae0]`

```text
RCX = COPY(0x140019AE0:8)
```

### `0x1400029FB` `CALL 0x14000272c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002A00:8)
CALL(ram[0x14000272C]:8)
```

### `0x140002A00` `MOV R9D,EBX`

```text
R9D = COPY(EBX)
R9 = INT_ZEXT(R9D)
```

### `0x140002A03` `MOV R8,RDI`

```text
R8 = COPY(RDI)
```

### `0x140002A06` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x140002A09` `MOV R10,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
R10 = COPY(unique_23E00:8)
```

### `0x140002A0C` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x140002A13` `XOR R10,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R10 = INT_XOR(R10, RAX)
SF = INT_SLESS(R10, 0x0:8)
ZF = INT_EQUAL(R10, 0x0:8)
unique_58300:8 = INT_AND(R10, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002A16` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x140002A18` `AND ECX,0x3f`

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

### `0x140002A1B` `ROR R10,CL`

```text
unique_BFA00:1 = INT_AND(CL, 0x3F:1)
unique_BFB00:8 = INT_RIGHT(R10, unique_BFA00:1)
unique_BFC00:1 = INT_SUB(0x40:1, unique_BFA00:1)
unique_BFD00:8 = INT_LEFT(R10, unique_BFC00:1)
R10 = INT_OR(unique_BFB00:8, unique_BFD00:8)
unique_5AB00:1 = INT_EQUAL(unique_BFA00:1, 0x0:1)
unique_5AC00:1 = INT_SLESS(R10, 0x0:8)
unique_0:1 = COPY(unique_5AB00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5AB00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5AC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5AD00:1 = INT_EQUAL(unique_BFA00:1, 0x1:1)
unique_5AE00:8 = INT_LEFT(R10, 0x1:4)
unique_5AF00:1 = INT_SLESS(unique_5AE00:8, 0x0:8)
unique_5B000:1 = INT_XOR(CF, unique_5AF00:1)
unique_0:1 = COPY(unique_5AD00:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B000:1)
unique_200:1 = BOOL_NEGATE(unique_5AD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
```

### `0x140002A1E` `TEST R10,R10`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(R10, R10)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002A21` `JZ 0x140002a28`

```text
CBRANCH(ram[0x140002A28]:8, ZF)
```

### `0x140002A23` `MOV RAX,R10`

```text
RAX = COPY(R10)
```

### `0x140002A26` `JMP 0x1400029c8`

```text
BRANCH(ram[0x1400029C8]:8)
```

### `0x140002A28` `MOV RAX,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002A2D` `MOV RCX,RBP`

```text
RCX = COPY(RBP)
```

### `0x140002A30` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002A35` `CALL 0x140002a5c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002A3A:8)
CALL(ram[0x140002A5C]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2`<br>Parameter `param_3` | `PdbFunctionType_4254` |
| Parameter `param_6` | `PdbFunctionType_4266` |
| Parameter `param_4` | [`uint4`](types/uint4.md) |
| Parameter `param_5` | [`uint8`](types/uint8.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002984/FUN_140002984.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_1400026C0/FUN_1400026C0.h"
#include "functions/FUN_14000272C/FUN_14000272C.h"
#include "functions/FUN_140002A5C/FUN_140002A5C.h"
#include "functions/FUN_14000D730/FUN_14000D730.h"
#include "globals/data/_global/default.h"
#include "globals/data/acrt/default.h"


/* WARNING: Function: dispatch_icall replaced with injection: guard_dispatch_icall */

void_t __cdecl _invalid_parameter_internal(wchar_t* param_1, wchar_t* param_2, wchar_t* param_3, uint4 param_4, uint8 param_5, ::crt::cached_ptd_host_* param_6)

{
  acrt::ptd* paVar1;
  uint8 *puVar2;
  uint1 uVar3;
  PdbFunctionType_4257* pPVar4;

  paVar1 = crt::cached_ptd_host::get_raw_ptd_noexit(param_6);
  if ((paVar1 == 0) || (pPVar4 = paVar1->_thread_local_iph, pPVar4 == 0)) {
    puVar2 = (uint8 *)crt::state_management::dual::state::
                      global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64
                      ::value(0x140019ae0,param_6);
    uVar3 = (uint1)recode_global___security_cookie & 0x3f;
    pPVar4 = (PdbFunctionType_4257*)
             ((*puVar2 ^ recode_global___security_cookie) >> uVar3 | (*puVar2 ^ recode_global___security_cookie) << 0x40 - uVar3
             );
    if (pPVar4 == 0) {
                    /* WARNING: Subroutine does not return */
      _invoke_watson(param_1,param_2,param_3,param_4,param_5);
    }
  }
  (*reinterpret_cast<void (*)(...)>(::re::unverified_call_target(pPVar4)))(param_1,param_2,param_3,param_4,param_5);
  return;
}
```
