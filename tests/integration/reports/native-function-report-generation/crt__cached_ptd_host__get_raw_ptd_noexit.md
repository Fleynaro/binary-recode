# Function `crt::cached_ptd_host::get_raw_ptd_noexit` at `0x1400026C0`

## Function information

- **Entry address:** `0x1400026C0`
- **Name:** `crt::cached_ptd_host::get_raw_ptd_noexit`
- **Namespace:** `crt::cached_ptd_host`
- **Signature:** `::acrt::ptd* __thiscall get_raw_ptd_noexit(::crt::cached_ptd_host_* this)`
- **Body ranges:** `0x1400026C0-0x140002729`
- **Body address count:** `106`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__getptd_noexit_explicit.md](acrt__getptd_noexit_explicit.md) — `getptd_noexit_explicit` at `0x140003018`

### Calling functions

- [_invalid_parameter_internal.md](_invalid_parameter_internal.md) — `_invalid_parameter_internal` at `0x140002984`

</details>

## Low p-code

- **Original instructions:** `30`
- **P-code instructions (operations):** `113`

<details>
<summary>Expand low p-code</summary>

### `0x1400026C0` `MOV qword ptr [RSP + 0x10],RBX`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400026C5` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400026CA` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400026CB` `SUB RSP,0x20`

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

### `0x1400026CF` `MOV RSI,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RSI = COPY(unique_23E00:8)
```

### `0x1400026D2` `XOR EDI,EDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDI = INT_XOR(EDI, EDI)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400026D4` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x1400026D7` `TEST RSI,RSI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RSI, RSI)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400026DA` `JNZ 0x140002717`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002717]:8, unique_24F00:1)
```

### `0x1400026DC` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400026E2:8)
CALLIND(unique_75000:8)
```

### `0x1400026E2` `MOV dword ptr [RSP + 0x30],EAX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400026E6` `CMP byte ptr [RBX + 0x10],DIL`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, DIL)
OF = INT_SBORROW(unique_79100:1, DIL)
unique_79300:1 = INT_SUB(unique_79100:1, DIL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400026EA` `JNZ 0x1400026f6`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400026F6]:8, unique_24F00:1)
```

### `0x1400026EC` `MOV qword ptr [RBX + 0x8],RDI`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400026F0` `MOV byte ptr [RBX + 0x10],0x1`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x1400026F4` `JMP 0x1400026fa`

```text
BRANCH(ram[0x1400026FA]:8)
```

### `0x1400026F6` `MOV RDI,qword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RDI = COPY(unique_23E00:8)
```

### `0x1400026FA` `MOV RDX,RDI`

```text
RDX = COPY(RDI)
```

### `0x1400026FD` `LEA RCX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x140002702` `CALL 0x140003018`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002707:8)
CALL(ram[0x140003018]:8)
```

### `0x140002707` `MOV ECX,dword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000270B` `MOV RSI,RAX`

```text
RSI = COPY(RAX)
```

### `0x14000270E` `MOV qword ptr [RBX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RBX, unique_D500:8)
```

### `0x140002711` `CALL qword ptr [0x14000e070]`

```text
unique_75000:8 = COPY(ram[0x14000E070]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002717:8)
CALLIND(unique_75000:8)
```

### `0x140002717` `MOV RBX,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000271C` `MOV RAX,RSI`

```text
RAX = COPY(RSI)
```

### `0x14000271F` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140002724` `ADD RSP,0x20`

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

### `0x140002728` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140002729` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbSignaturePointer_11` |
| Parameter `this` | `PdbSignaturePointer_12` |

## Decompiled C

```c
#include "functions/FUN_1400026C0/FUN_1400026C0.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140003018/FUN_140003018.h"


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

::acrt::ptd* __thiscall crt::cached_ptd_host::get_raw_ptd_noexit(::crt::cached_ptd_host_* this_)

{
  acrt::ptd* paVar1;
  uint8 uVar2;
  crt::scoped_get_last_error_reset local_res8 [2];

  paVar1 = this_->_ptd;
  uVar2 = 0;
  if (paVar1 == 0) {
    local_res8[0]._old_last_error = __imp_GetLastError();
    if (this_->_current_global_state_index_valid == false) {
      this_->_current_global_state_index = 0;
      this_->_current_global_state_index_valid = true;
    }
    else {
      uVar2 = this_->_current_global_state_index;
    }
    paVar1 = acrt::getptd_noexit_explicit(local_res8,uVar2);
    this_->_ptd = paVar1;
    __imp_SetLastError(local_res8[0]._old_last_error);
  }
  return paVar1;
}
```
