# Function `crt::cached_ptd_host::get_raw_ptd` at `0x140002658`

## Function information

- **Entry address:** `0x140002658`
- **Name:** `crt::cached_ptd_host::get_raw_ptd`
- **Namespace:** `crt::cached_ptd_host`
- **Signature:** `::acrt::ptd* __thiscall get_raw_ptd(::crt::cached_ptd_host_* this)`
- **Body ranges:** `0x140002658-0x1400026BD`
- **Body address count:** `102`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `4`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [acrt__getptd_noexit_explicit.md](acrt__getptd_noexit_explicit.md) — `getptd_noexit_explicit` at `0x140003018`

### Calling functions

- [_invalid_parameter.md](_invalid_parameter.md) — `_invalid_parameter` at `0x1400028E8`
- [crt__cached_ptd_host__update_locale_slow.md](crt__cached_ptd_host__update_locale_slow.md) — `update_locale_slow` at `0x1400059B0`
- [_fflush_nolock.md](_fflush_nolock.md) — `_fflush_nolock` at `0x14000BF28`
- [fclose.md](fclose.md) — `fclose` at `0x14000C354`

</details>

## Low p-code

- **Original instructions:** `29`
- **P-code instructions (operations):** `132`

<details>
<summary>Expand low p-code</summary>

### `0x140002658` `MOV qword ptr [RSP + 0x10],RBX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000265D` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000265E` `SUB RSP,0x20`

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

### `0x140002662` `CMP qword ptr [RCX],0x0`

```text
unique_23E00:8 = LOAD(ram, RCX)
unique_78E00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_78E00:8, 0x0:8)
OF = INT_SBORROW(unique_78E00:8, 0x0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002666` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x140002669` `JNZ 0x1400026ab`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400026AB]:8, unique_24F00:1)
```

### `0x14000266B` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002671:8)
CALLIND(unique_75000:8)
```

### `0x140002671` `CMP byte ptr [RDI + 0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RDI, 0x10:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x0:1)
OF = INT_SBORROW(unique_77C00:1, 0x0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002675` `MOV dword ptr [RSP + 0x30],EAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140002679` `JNZ 0x140002688`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002688]:8, unique_24F00:1)
```

### `0x14000267B` `AND qword ptr [RDI + 0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_8F00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002680` `XOR EDX,EDX`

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

### `0x140002682` `MOV byte ptr [RDI + 0x10],0x1`

```text
unique_8F00:8 = INT_ADD(RDI, 0x10:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140002686` `JMP 0x14000268c`

```text
BRANCH(ram[0x14000268C]:8)
```

### `0x140002688` `MOV RDX,qword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDX = COPY(unique_23E00:8)
```

### `0x14000268C` `LEA RCX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140002691` `CALL 0x140003018`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002696:8)
CALL(ram[0x140003018]:8)
```

### `0x140002696` `MOV ECX,dword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000269A` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x14000269D` `MOV qword ptr [RDI],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RDI, unique_D500:8)
```

### `0x1400026A0` `CALL qword ptr [0x14000e070]`

```text
unique_75000:8 = COPY(ram[0x14000E070]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400026A6:8)
CALLIND(unique_75000:8)
```

### `0x1400026A6` `TEST RBX,RBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RBX, RBX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400026A9` `JZ 0x1400026b9`

```text
CBRANCH(ram[0x1400026B9]:8, ZF)
```

### `0x1400026AB` `MOV RAX,qword ptr [RDI]`

```text
unique_23E00:8 = LOAD(ram, RDI)
RAX = COPY(unique_23E00:8)
```

### `0x1400026AE` `MOV RBX,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400026B3` `ADD RSP,0x20`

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

### `0x1400026B7` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400026B8` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400026B9` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400026BE:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbSignaturePointer_11` |
| Parameter `this` | `PdbSignaturePointer_12` |

## Decompiled C

```c
#include "functions/FUN_140002658/FUN_140002658.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140003018/FUN_140003018.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

::acrt::ptd* __thiscall crt::cached_ptd_host::get_raw_ptd(::crt::cached_ptd_host_* this_)

{
  acrt::ptd* paVar1;
  uint8 uVar2;
  crt::scoped_get_last_error_reset local_res8 [2];

  if (this_->_ptd == 0) {
    local_res8[0]._old_last_error = __imp_GetLastError();
    if (this_->_current_global_state_index_valid == false) {
      this_->_current_global_state_index = 0;
      uVar2 = 0;
      this_->_current_global_state_index_valid = true;
    }
    else {
      uVar2 = this_->_current_global_state_index;
    }
    paVar1 = acrt::getptd_noexit_explicit(local_res8,uVar2);
    this_->_ptd = paVar1;
    __imp_SetLastError(local_res8[0]._old_last_error);
    if (paVar1 == 0) {
                    /* WARNING: Subroutine does not return */
      abort();
    }
  }
  return this_->_ptd;
}
```
