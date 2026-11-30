# Function `replace_current_thread_locale_nolock` at `0x140002EC0`

## Function information

- **Entry address:** `0x140002EC0`
- **Name:** `replace_current_thread_locale_nolock`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl replace_current_thread_locale_nolock(::acrt::ptd* param_1, ::crt::locale::data* param_2)`
- **Body ranges:** `0x140002EC0-0x140002F26`
- **Body address count:** `103`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__add_locale_ref.md](acrt__add_locale_ref.md) — `add_locale_ref` at `0x140003768`
- [acrt__free_locale.md](acrt__free_locale.md) — `free_locale` at `0x1400037F4`
- [acrt__release_locale_ref.md](acrt__release_locale_ref.md) — `release_locale_ref` at `0x1400039F4`

### Calling functions

- [crt__seh_guarded_call_void__operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___l__5E4413EF41150612.md](crt__seh_guarded_call_void__operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___l__5E4413EF41150612.md) — `crt::seh_guarded_call_void::operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___lambda_6992ecaafeb10aed2b74cb1fae11a551__` at `0x140002CF0`

</details>

## Low p-code

- **Original instructions:** `27`
- **P-code instructions (operations):** `112`

<details>
<summary>Expand low p-code</summary>

### `0x140002EC0` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002EC5` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002EC6` `SUB RSP,0x20`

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

### `0x140002ECA` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x140002ECD` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x140002ED0` `MOV RCX,qword ptr [RCX + 0x90]`

```text
unique_9100:8 = INT_ADD(RCX, 0x90:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140002ED7` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002EDA` `JZ 0x140002f08`

```text
CBRANCH(ram[0x140002F08]:8, ZF)
```

### `0x140002EDC` `CALL 0x1400039f4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002EE1:8)
CALL(ram[0x1400039F4]:8)
```

### `0x140002EE1` `MOV RCX,qword ptr [RDI + 0x90]`

```text
unique_9100:8 = INT_ADD(RDI, 0x90:8)
unique_23E00:8 = LOAD(ram, unique_9100:8)
RCX = COPY(unique_23E00:8)
```

### `0x140002EE8` `CMP RCX,qword ptr [0x140019af0]`

```text
unique_7A900:8 = COPY(ram[0x140019AF0]:8)
CF = INT_LESS(RCX, unique_7A900:8)
OF = INT_SBORROW(RCX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RCX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002EEF` `JZ 0x140002f08`

```text
CBRANCH(ram[0x140002F08]:8, ZF)
```

### `0x140002EF1` `LEA RAX,[0x140019070]`

```text
RAX = COPY(0x140019070:8)
```

### `0x140002EF8` `CMP RCX,RAX`

```text
unique_7A900:8 = COPY(RAX)
CF = INT_LESS(RCX, unique_7A900:8)
OF = INT_SBORROW(RCX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RCX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002EFB` `JZ 0x140002f08`

```text
CBRANCH(ram[0x140002F08]:8, ZF)
```

### `0x140002EFD` `CMP dword ptr [RCX + 0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x10:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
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

### `0x140002F01` `JNZ 0x140002f08`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002F08]:8, unique_24F00:1)
```

### `0x140002F03` `CALL 0x1400037f4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002F08:8)
CALL(ram[0x1400037F4]:8)
```

### `0x140002F08` `MOV qword ptr [RDI + 0x90],RBX`

```text
unique_9100:8 = INT_ADD(RDI, 0x90:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9100:8, unique_D500:8)
```

### `0x140002F0F` `TEST RBX,RBX`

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

### `0x140002F12` `JZ 0x140002f1c`

```text
CBRANCH(ram[0x140002F1C]:8, ZF)
```

### `0x140002F14` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x140002F17` `CALL 0x140003768`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002F1C:8)
CALL(ram[0x140003768]:8)
```

### `0x140002F1C` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140002F21` `ADD RSP,0x20`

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

### `0x140002F25` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140002F26` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4687` |
| Parameter `param_2` | `PdbFunctionType_4743` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002EC0/FUN_140002EC0.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140003768/FUN_140003768.h"
#include "functions/FUN_1400037F4/FUN_1400037F4.h"
#include "functions/FUN_1400039F4/FUN_1400039F4.h"
#include "globals/data/acrt/default.h"


void_t __cdecl replace_current_thread_locale_nolock(::acrt::ptd* param_1, ::crt::locale::data* param_2)

{
  crt::locale::data* pcVar1;

  if (param_1->_locale_info != 0) {
    acrt::release_locale_ref(param_1->_locale_info);
    pcVar1 = param_1->_locale_info;
    if (((pcVar1 != reinterpret_cast<crt::locale::data*>(acrt::current_locale_data)) &&
        (pcVar1 != (crt::locale::data*)0x140019070)) && (pcVar1->refcount == 0)) {
      acrt::free_locale(pcVar1);
    }
  }
  param_1->_locale_info = param_2;
  if (param_2 != 0) {
    acrt::add_locale_ref(param_2);
  }
  return;
}
```
