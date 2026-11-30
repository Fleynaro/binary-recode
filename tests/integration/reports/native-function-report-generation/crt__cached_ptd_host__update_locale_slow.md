# Function `crt::cached_ptd_host::update_locale_slow` at `0x1400059B0`

## Function information

- **Entry address:** `0x1400059B0`
- **Name:** `crt::cached_ptd_host::update_locale_slow`
- **Namespace:** `crt::cached_ptd_host`
- **Signature:** `void_t __thiscall update_locale_slow(::crt::cached_ptd_host_* this)`
- **Body ranges:** `0x1400059B0-0x140005A25`
- **Body address count:** `118`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__thiscall`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [crt__cached_ptd_host__get_raw_ptd.md](crt__cached_ptd_host__get_raw_ptd.md) — `get_raw_ptd` at `0x140002658`
- [acrt__update_locale_info_explicit.md](acrt__update_locale_info_explicit.md) — `update_locale_info_explicit` at `0x1400050C8`
- [acrt__update_multibyte_info_explicit.md](acrt__update_multibyte_info_explicit.md) — `update_multibyte_info_explicit` at `0x140005134`

### Calling functions

- [_mbtowc_internal.md](_mbtowc_internal.md) — `_mbtowc_internal` at `0x14000B4C0`
- [write_double_translated_ansi_nolock.md](write_double_translated_ansi_nolock.md) — `write_double_translated_ansi_nolock` at `0x14000C50C`
- [_write_nolock.md](_write_nolock.md) — `_write_nolock` at `0x14000CE58`

</details>

## Low p-code

- **Original instructions:** `30`
- **P-code instructions (operations):** `105`

<details>
<summary>Expand low p-code</summary>

### `0x1400059B0` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400059B5` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400059BA` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400059BB` `SUB RSP,0x20`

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

### `0x1400059BF` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x1400059C2` `CALL 0x140002658`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400059C7:8)
CALL(ram[0x140002658]:8)
```

### `0x1400059C7` `LEA RDX,[RDI + 0x18]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x18:8)
RDX = COPY(unique_8F00:8)
```

### `0x1400059CB` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x1400059CE` `MOV RSI,RAX`

```text
RSI = COPY(RAX)
```

### `0x1400059D1` `MOV R8,qword ptr [RAX + 0x90]`

```text
unique_9100:8 = INT_ADD(RAX, 0x90:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
R8 = COPY(unique_23E00:8)
```

### `0x1400059D8` `MOV qword ptr [RDX],R8`

```text
unique_D500:8 = COPY(R8)
STORE(ram, RDX, unique_D500:8)
```

### `0x1400059DB` `MOV R8,qword ptr [RAX + 0x88]`

```text
unique_9100:8 = INT_ADD(RAX, 0x88:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
R8 = COPY(unique_23E00:8)
```

### `0x1400059E2` `MOV qword ptr [RDI + 0x20],R8`

```text
unique_8F00:8 = INT_ADD(RDI, 0x20:8)
unique_D500:8 = COPY(R8)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x1400059E6` `MOV R8,qword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x1400059EA` `CALL 0x1400050c8`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400059EF:8)
CALL(ram[0x1400050C8]:8)
```

### `0x1400059EF` `MOV R8,qword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
R8 = COPY(unique_23E00:8)
```

### `0x1400059F3` `LEA RDX,[RDI + 0x20]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x20:8)
RDX = COPY(unique_8F00:8)
```

### `0x1400059F7` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x1400059FA` `CALL 0x140005134`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400059FF:8)
CALL(ram[0x140005134]:8)
```

### `0x1400059FF` `MOV EAX,dword ptr [RSI + 0x3a8]`

```text
unique_9100:8 = INT_ADD(RSI, 0x3A8:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x140005A05` `TEST AL,0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D1F00:1 = INT_AND(AL, 0x2:1)
SF = INT_SLESS(unique_D1F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D1F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D1F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005A07` `JNZ 0x140005a16`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140005A16]:8, unique_24F00:1)
```

### `0x140005A09` `OR EAX,0x2`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_OR(EAX, 0x2:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005A0C` `MOV dword ptr [RSI + 0x3a8],EAX`

```text
unique_9100:8 = INT_ADD(RSI, 0x3A8:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9100:8, unique_D400:4)
```

### `0x140005A12` `MOV byte ptr [RDI + 0x28],0x2`

```text
unique_8F00:8 = INT_ADD(RDI, 0x28:8)
unique_D200:1 = COPY(0x2:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140005A16` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140005A1B` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140005A20` `ADD RSP,0x20`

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

### `0x140005A24` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140005A25` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_12` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400059B0/FUN_1400059B0.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002658/FUN_140002658.h"
#include "functions/FUN_1400050C8/FUN_1400050C8.h"
#include "functions/FUN_140005134/FUN_140005134.h"


void_t __thiscall crt::cached_ptd_host::update_locale_slow(::crt::cached_ptd_host_* this_)

{
  acrt::ptd* paVar1;

  paVar1 = crt::cached_ptd_host::get_raw_ptd(this_);
  (this_->_locale_pointers).locinfo = paVar1->_locale_info;
  (this_->_locale_pointers).mbcinfo = paVar1->_multibyte_info;
  acrt::update_locale_info_explicit
            (paVar1,&(this_->_locale_pointers).locinfo,this_->_current_global_state_index);
  acrt::update_multibyte_info_explicit
            (paVar1,&(this_->_locale_pointers).mbcinfo,this_->_current_global_state_index);
  if ((paVar1->_own_locale & 2U) == 0) {
    paVar1->_own_locale = paVar1->_own_locale | 2;
    this_->_locale_status = ::crt::cached_ptd_host::locale_status::updated_via_ptd;
  }
  return;
}
```
