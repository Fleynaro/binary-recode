# Function `acrt::update_thread_locale_data` at `0x140003A9C`

## Function information

- **Entry address:** `0x140003A9C`
- **Name:** `acrt::update_thread_locale_data`
- **Namespace:** `acrt`
- **Signature:** `::crt::locale::data* __cdecl update_thread_locale_data(void)`
- **Body ranges:** `0x140003A9C-0x140003B08`
- **Body address count:** `109`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `5`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [acrt__getptd.md](acrt__getptd.md) — `getptd` at `0x140002F28`
- [_updatetlocinfoEx_nolock.md](_updatetlocinfoEx_nolock.md) — `_updatetlocinfoEx_nolock` at `0x140003B0C`
- [acrt__lock.md](acrt__lock.md) — `acrt::lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `acrt::unlock` at `0x140003B90`

### Calling functions

- [acrt__update_locale_info.md](acrt__update_locale_info.md) — `update_locale_info` at `0x140005094`
- [acrt__update_locale_info_explicit.md](acrt__update_locale_info_explicit.md) — `update_locale_info_explicit` at `0x1400050C8`

</details>

## Low p-code

- **Original instructions:** `29`
- **P-code instructions (operations):** `96`

<details>
<summary>Expand low p-code</summary>

### `0x140003A9C` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003AA1` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003AA2` `SUB RSP,0x20`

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

### `0x140003AA6` `CALL 0x140002f28`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003AAB:8)
CALL(ram[0x140002F28]:8)
```

### `0x140003AAB` `LEA RDI,[RAX + 0x90]`

```text
unique_9100:8 = INT_ADD(RAX, 0x90:8)
RDI = COPY(unique_9100:8)
```

### `0x140003AB2` `MOV ECX,dword ptr [RAX + 0x3a8]`

```text
unique_9100:8 = INT_ADD(RAX, 0x3A8:8)
unique_23D00:4 = LOAD(ram, unique_9100:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140003AB8` `MOV EAX,dword ptr [0x1400197c0]`

```text
EAX = COPY(ram[0x1400197C0]:4)
RAX = INT_ZEXT(EAX)
```

### `0x140003ABE` `TEST EAX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EAX, ECX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003AC0` `JZ 0x140003aca`

```text
CBRANCH(ram[0x140003ACA]:8, ZF)
```

### `0x140003AC2` `MOV RBX,qword ptr [RDI]`

```text
unique_23E00:8 = LOAD(ram, RDI)
RBX = COPY(unique_23E00:8)
```

### `0x140003AC5` `TEST RBX,RBX`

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

### `0x140003AC8` `JNZ 0x140003af6`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003AF6]:8, unique_24F00:1)
```

### `0x140003ACA` `MOV ECX,0x4`

```text
RCX = COPY(0x4:8)
```

### `0x140003ACF` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003AD4:8)
CALL(ram[0x140003B74]:8)
```

### `0x140003AD4` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140003AD5` `MOV RDX,qword ptr [0x140019af0]`

```text
RDX = COPY(ram[0x140019AF0]:8)
```

### `0x140003ADC` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x140003ADF` `CALL 0x140003b0c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003AE4:8)
CALL(ram[0x140003B0C]:8)
```

### `0x140003AE4` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x140003AE7` `MOV ECX,0x4`

```text
RCX = COPY(0x4:8)
```

### `0x140003AEC` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003AF1:8)
CALL(ram[0x140003B90]:8)
```

### `0x140003AF1` `TEST RBX,RBX`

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

### `0x140003AF4` `JZ 0x140003b04`

```text
CBRANCH(ram[0x140003B04]:8, ZF)
```

### `0x140003AF6` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140003AF9` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140003AFE` `ADD RSP,0x20`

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

### `0x140003B02` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140003B03` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140003B04` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003B09:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbFunctionType_4221` |

## Decompiled C

```c
#include "functions/FUN_140003A9C/FUN_140003A9C.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140002F28/FUN_140002F28.h"
#include "functions/FUN_140003B0C/FUN_140003B0C.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"
#include "globals/data/_global/default.h"
#include "globals/data/acrt/default.h"

namespace acrt {

::crt::locale::data* __cdecl update_thread_locale_data(void)

{
  acrt::ptd* paVar1;
  crt::locale::data* pcVar2;

  paVar1 = acrt::getptd();
  if (((__globallocalestatus & paVar1->_own_locale) == 0) ||
     (pcVar2 = paVar1->_locale_info, pcVar2 == 0)) {
    acrt::lock(::acrt::lock_id::__acrt_locale_lock);
    pcVar2 = _updatetlocinfoEx_nolock
                       (&paVar1->_locale_info,
                        reinterpret_cast<crt::locale::data*>(current_locale_data));
    acrt::unlock(::acrt::lock_id::__acrt_locale_lock);
    if (pcVar2 == 0) {
                    /* WARNING: Subroutine does not return */
      abort();
    }
  }
  return pcVar2;
}
} // namespace acrt
```
