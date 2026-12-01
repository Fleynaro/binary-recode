# Function `_invalid_parameter` at `0x1400028E8`

## Function information

- **Entry address:** `0x1400028E8`
- **Name:** `_invalid_parameter`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _invalid_parameter(wchar_t* param_1, wchar_t* param_2, wchar_t* param_3, uint4 param_4, uint8 param_5)`
- **Body ranges:** `0x1400028E8-0x140002982`
- **Body address count:** `155`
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

- [crt__cached_ptd_host__get_raw_ptd.md](crt__cached_ptd_host__get_raw_ptd.md) — `crt::cached_ptd_host::get_raw_ptd` at `0x140002658`
- [_invalid_parameter_internal.md](_invalid_parameter_internal.md) — `_invalid_parameter_internal` at `0x140002984`

### Calling functions

- [_invalid_parameter_noinfo.md](_invalid_parameter_noinfo.md) — `_invalid_parameter_noinfo` at `0x140002A3C`

</details>

## Low p-code

- **Original instructions:** `39`
- **P-code instructions (operations):** `181`

<details>
<summary>Expand low p-code</summary>

### `0x1400028E8` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400028ED` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400028EE` `MOV RBP,RSP`

```text
RBP = COPY(RSP)
```

### `0x1400028F1` `SUB RSP,0x70`

```text
CF = INT_LESS(RSP, 0x70:8)
OF = INT_SBORROW(RSP, 0x70:8)
RSP = INT_SUB(RSP, 0x70:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400028F5` `AND qword ptr [RBP + -0x40],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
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

### `0x1400028FA` `CMP dword ptr [0x140019aec],0x0`

```text
unique_78B00:4 = COPY(ram[0x140019AEC]:4)
CF = INT_LESS(unique_78B00:4, 0x0:4)
OF = INT_SBORROW(unique_78B00:4, 0x0:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x0:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002901` `MOV byte ptr [RBP + -0x30],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD0:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140002905` `MOV byte ptr [RBP + -0x18],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140002909` `MOV byte ptr [RBP + -0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000290D` `MOV byte ptr [RBP + -0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140002911` `JNZ 0x140002923`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002923]:8, unique_24F00:1)
```

### `0x140002913` `MOVUPS XMM0, xmmword ptr [0x1400191c8]`

```text
unique_10F400:16 = COPY(ram[0x1400191C8]:16)
XMM0_Da = COPY(unique_10F400:4)
XMM0_Db = COPY(unique_10F404:4)
XMM0_Dc = COPY(unique_10F408:4)
XMM0_Dd = COPY(unique_10F40C:4)
```

### `0x14000291A` `MOV byte ptr [RBP + -0x18],0x1`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000291E` `MOVDQU xmmword ptr [RBP + -0x28], XMM0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFD8:8)
unique_D700:16 = COPY(XMM0)
STORE(ram, unique_8F00:8, unique_D700:16)
```

### `0x140002923` `LEA RAX,[RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
RAX = COPY(unique_8F00:8)
```

### `0x140002927` `MOV qword ptr [RSP + 0x28],RAX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000292C` `MOV RAX,qword ptr [RBP + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002930` `MOV qword ptr [RSP + 0x20],RAX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RAX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002935` `CALL 0x140002984`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000293A:8)
CALL(ram[0x140002984]:8)
```

### `0x14000293A` `CMP byte ptr [RBP + -0x18],0x2`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFE8:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_77C00:1, 0x2:1)
OF = INT_SBORROW(unique_77C00:1, 0x2:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x2:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000293E` `JNZ 0x14000294b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000294B]:8, unique_24F00:1)
```

### `0x140002940` `MOV RAX,qword ptr [RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002944` `AND dword ptr [RAX + 0x3a8],0xfffffffd`

```text
unique_9100:8 = INT_ADD(RAX, 0x3A8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_D400:4 = INT_AND(unique_D400:4, 0xFFFFFFFD:4)
STORE(ram, unique_9100:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9100:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000294B` `CMP byte ptr [RBP + -0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF0:8)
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

### `0x14000294F` `JZ 0x140002960`

```text
CBRANCH(ram[0x140002960]:8, ZF)
```

### `0x140002951` `MOV EBX,dword ptr [RBP + -0x14]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFEC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EBX = COPY(unique_23D00:4)
RBX = INT_ZEXT(EBX)
```

### `0x140002954` `LEA RCX,[RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
RCX = COPY(unique_8F00:8)
```

### `0x140002958` `CALL 0x140002658`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000295D:8)
CALL(ram[0x140002658]:8)
```

### `0x14000295D` `MOV dword ptr [RAX + 0x20],EBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140002960` `CMP byte ptr [RBP + -0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF8:8)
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

### `0x140002964` `JZ 0x140002975`

```text
CBRANCH(ram[0x140002975]:8, ZF)
```

### `0x140002966` `MOV EBX,dword ptr [RBP + -0xc]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFF4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EBX = COPY(unique_23D00:4)
RBX = INT_ZEXT(EBX)
```

### `0x140002969` `LEA RCX,[RBP + -0x40]`

```text
unique_8F00:8 = INT_ADD(RBP, 0xFFFFFFFFFFFFFFC0:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000296D` `CALL 0x140002658`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002972:8)
CALL(ram[0x140002658]:8)
```

### `0x140002972` `MOV dword ptr [RAX + 0x24],EBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x24:8)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140002975` `MOV RBX,qword ptr [RSP + 0x80]`

```text
unique_A600:8 = INT_ADD(0x80:8, RSP)
unique_23E00:8 = LOAD(ram, unique_A600:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000297D` `ADD RSP,0x70`

```text
CF = INT_CARRY(RSP, 0x70:8)
OF = INT_SCARRY(RSP, 0x70:8)
RSP = INT_ADD(RSP, 0x70:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002981` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x140002982` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Parameter `param_2`<br>Parameter `param_3` | `PdbFunctionType_4724` |
| Parameter `param_4` | [`uint4`](types/uint4.md) |
| Parameter `param_5` | [`uint8`](types/uint8.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400028E8/FUN_1400028E8.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002658/FUN_140002658.h"
#include "functions/FUN_140002984/FUN_140002984.h"
#include "globals/data/acrt/default.h"
#include "globals/data/acrt/locale/default.h"


void_t __cdecl _invalid_parameter(wchar_t* param_1, wchar_t* param_2, wchar_t* param_3, uint4 param_4, uint8 param_5)

{
  acrt::ptd* paVar1;
  crt::cached_ptd_host_ cStack_48;

  cStack_48._ptd = 0;
  cStack_48._locale_status = acrt::locale::changed_data == 0;
  cStack_48._current_global_state_index_valid = false;
  cStack_48._current_errno._valid = false;
  cStack_48._current_doserrno._valid = false;
  if ((bool)cStack_48._locale_status) {
    cStack_48._locale_pointers = acrt::initial_locale_pointers;
  }
  _invalid_parameter_internal(param_1,param_2,param_3,param_4,param_5,&cStack_48);
  if (cStack_48._locale_status == ::crt::cached_ptd_host::locale_status::updated_via_ptd) {
    (cStack_48._ptd)->_own_locale = (cStack_48._ptd)->_own_locale & 0xfffffffd;
  }
  if (cStack_48._current_errno._valid != false) {
    paVar1 = crt::cached_ptd_host::get_raw_ptd(&cStack_48);
    paVar1->_terrno = cStack_48._current_errno._value;
  }
  if (cStack_48._current_doserrno._valid != false) {
    paVar1 = crt::cached_ptd_host::get_raw_ptd(&cStack_48);
    paVar1->_tdoserrno = cStack_48._current_doserrno._value;
  }
  return;
}
```
