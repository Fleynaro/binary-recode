# Function `crt::seh_guarded_call_void::operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___lambda_38119f0e861e05405d8a144b9b982f0a__` at `0x140003080`

## Function information

- **Entry address:** `0x140003080`
- **Name:** `crt::seh_guarded_call_void::operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___lambda_38119f0e861e05405d8a144b9b982f0a__`
- **Namespace:** `crt::seh_guarded_call_void`
- **Signature:** `void_t __thiscall operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___lambda_38119f0e861e05405d8a144b9b982f0a__(::crt::seh_guarded_call_void_* this, ::acrt::lock_and_call::__l2::_lambda_410d79af7f07d98d83a3f525b3859a53* param_1, ::acrt::uninitialize_locale::__l2::_lambda_3e16ef9562a7dcce91392c22ab16ea36* param_2, ::acrt::lock_and_call::__l2::_lambda_38119f0e861e05405d8a144b9b982f0a* param_3)`
- **Body ranges:** `0x140003080-0x1400030ED`
- **Body address count:** `110`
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

- [_updatetlocinfoEx_nolock.md](_updatetlocinfoEx_nolock.md) — `_updatetlocinfoEx_nolock` at `0x140003B0C`
- [acrt__lock.md](acrt__lock.md) — `lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`

### Calling functions

- [acrt__uninitialize_locale.md](acrt__uninitialize_locale.md) — `acrt::uninitialize_locale_` at `0x1400030FC`

</details>

## Low p-code

- **Original instructions:** `30`
- **P-code instructions (operations):** `102`

<details>
<summary>Expand low p-code</summary>

### `0x140003080` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003085` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000308A` `MOV qword ptr [RSP + 0x20],R9`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000308F` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140003090` `SUB RSP,0x30`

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

### `0x140003094` `MOV RDI,R9`

```text
RDI = COPY(R9)
```

### `0x140003097` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140003099` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000309E:8)
CALL(ram[0x140003B74]:8)
```

### `0x14000309E` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000309F` `LEA RBX,[0x140019af0]`

```text
RBX = COPY(0x140019AF0:8)
```

### `0x1400030A6` `LEA RSI,[0x140019070]`

```text
RSI = COPY(0x140019070:8)
```

### `0x1400030AD` `MOV qword ptr [RSP + 0x20],RBX`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400030B2` `LEA RAX,[0x140019af8]`

```text
RAX = COPY(0x140019AF8:8)
```

### `0x1400030B9` `CMP RBX,RAX`

```text
unique_7A900:8 = COPY(RAX)
CF = INT_LESS(RBX, unique_7A900:8)
OF = INT_SBORROW(RBX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RBX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400030BC` `JZ 0x1400030d7`

```text
CBRANCH(ram[0x1400030D7]:8, ZF)
```

### `0x1400030BE` `CMP qword ptr [RBX],RSI`

```text
unique_23E00:8 = LOAD(ram, RBX)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RSI)
OF = INT_SBORROW(unique_79A00:8, RSI)
unique_79C00:8 = INT_SUB(unique_79A00:8, RSI)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400030C1` `JZ 0x1400030d1`

```text
CBRANCH(ram[0x1400030D1]:8, ZF)
```

### `0x1400030C3` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x1400030C6` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x1400030C9` `CALL 0x140003b0c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400030CE:8)
CALL(ram[0x140003B0C]:8)
```

### `0x1400030CE` `MOV qword ptr [RBX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RBX, unique_D500:8)
```

### `0x1400030D1` `ADD RBX,0x8`

```text
CF = INT_CARRY(RBX, 0x8:8)
OF = INT_SCARRY(RBX, 0x8:8)
RBX = INT_ADD(RBX, 0x8:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400030D5` `JMP 0x1400030ad`

```text
BRANCH(ram[0x1400030AD]:8)
```

### `0x1400030D7` `MOV ECX,dword ptr [RDI]`

```text
unique_23D00:4 = LOAD(ram, RDI)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400030D9` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400030DE:8)
CALL(ram[0x140003B90]:8)
```

### `0x1400030DE` `MOV RBX,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400030E3` `MOV RSI,qword ptr [RSP + 0x48]`

```text
unique_9D00:8 = INT_ADD(0x48:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400030E8` `ADD RSP,0x30`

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

### `0x1400030EC` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400030ED` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `this` | `PdbSignaturePointer_13` |
| Parameter `param_2` | `PdbSignaturePointer_20` |
| Parameter `param_3` | `PdbSignaturePointer_21` |
| Parameter `param_1` | `PdbSignaturePointer_22` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140003080/FUN_140003080.h"
#include "types/builtins.h"
#include "types/pdb/crt/locale/locale.h"
#include "functions/FUN_140003B0C/FUN_140003B0C.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"
#include "globals/data/acrt/default.h"


void_t __thiscall crt::seh_guarded_call_void::operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___lambda_38119f0e861e05405d8a144b9b982f0a__(::crt::seh_guarded_call_void_* this_, ::acrt::lock_and_call::__l2::_lambda_410d79af7f07d98d83a3f525b3859a53* param_1, ::acrt::uninitialize_locale::__l2::_lambda_3e16ef9562a7dcce91392c22ab16ea36* param_2, ::acrt::lock_and_call::__l2::_lambda_38119f0e861e05405d8a144b9b982f0a* param_3)

{
  crt::locale::data* pcVar1;
  crt::locale::data** ppcVar2;

  acrt::lock(param_1->lock_id);
  for (ppcVar2 = (crt::locale::data**)0x140019af0; ppcVar2 != (crt::locale::data**)0x140019af8;
      ppcVar2 = ppcVar2 + 1) {
    if (*ppcVar2 != (crt::locale::data*)0x140019070) {
      pcVar1 = _updatetlocinfoEx_nolock(ppcVar2,(crt::locale::data*)0x140019070);
      *ppcVar2 = pcVar1;
    }
  }
  acrt::unlock(param_3->lock_id);
  return;
}
```
