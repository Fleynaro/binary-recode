# Function `crt::seh_guarded_call_void::operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___lambda_6992ecaafeb10aed2b74cb1fae11a551__` at `0x140002CF0`

## Function information

- **Entry address:** `0x140002CF0`
- **Name:** `crt::seh_guarded_call_void::operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___lambda_6992ecaafeb10aed2b74cb1fae11a551__`
- **Namespace:** `crt::seh_guarded_call_void`
- **Signature:** `void_t __thiscall operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___lambda_6992ecaafeb10aed2b74cb1fae11a551__(::crt::seh_guarded_call_void_* this, ::acrt::lock_and_call::__l2::_lambda_aa87e3671a710a21b5dc78c0bdf72e11* param_1, ::construct_ptd::__l2::_lambda_92619d2358a28f41a33ba319515a20b9* param_2, ::acrt::lock_and_call::__l2::_lambda_6992ecaafeb10aed2b74cb1fae11a551* param_3)`
- **Body ranges:** `0x140002CF0-0x140002D34`
- **Body address count:** `69`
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

- [replace_current_thread_locale_nolock.md](replace_current_thread_locale_nolock.md) — `replace_current_thread_locale_nolock` at `0x140002EC0`
- [acrt__lock.md](acrt__lock.md) — `lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`

### Calling functions

- [construct_ptd_array.md](construct_ptd_array.md) — `construct_ptd_array` at `0x140002D38`

</details>

## Low p-code

- **Original instructions:** `22`
- **P-code instructions (operations):** `65`

<details>
<summary>Expand low p-code</summary>

### `0x140002CF0` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002CF5` `MOV qword ptr [RSP + 0x20],R9`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002CFA` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002CFB` `SUB RSP,0x20`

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

### `0x140002CFF` `MOV RBX,R9`

```text
RBX = COPY(R9)
```

### `0x140002D02` `MOV RDI,R8`

```text
RDI = COPY(R8)
```

### `0x140002D05` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002D07` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002D0C:8)
CALL(ram[0x140003B74]:8)
```

### `0x140002D0C` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140002D0D` `MOV RAX,qword ptr [RDI + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x140002D11` `MOV RDX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RDX = COPY(unique_23E00:8)
```

### `0x140002D14` `MOV RCX,qword ptr [RDI]`

```text
unique_23E00:8 = LOAD(ram, RDI)
RCX = COPY(unique_23E00:8)
```

### `0x140002D17` `MOV RDX,qword ptr [RDX]`

```text
unique_23E00:8 = LOAD(ram, RDX)
RDX = COPY(unique_23E00:8)
```

### `0x140002D1A` `MOV RCX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RCX = COPY(unique_23E00:8)
```

### `0x140002D1D` `CALL 0x140002ec0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002D22:8)
CALL(ram[0x140002EC0]:8)
```

### `0x140002D22` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140002D23` `MOV ECX,dword ptr [RBX]`

```text
unique_23D00:4 = LOAD(ram, RBX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002D25` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002D2A:8)
CALL(ram[0x140003B90]:8)
```

### `0x140002D2A` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140002D2F` `ADD RSP,0x20`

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

### `0x140002D33` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140002D34` `RET`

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
| Parameter `param_3` | `PdbSignaturePointer_17` |
| Parameter `param_2` | `PdbSignaturePointer_18` |
| Parameter `param_1` | `PdbSignaturePointer_19` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002CF0/FUN_140002CF0.h"
#include "types/builtins.h"
#include "functions/FUN_140002EC0/FUN_140002EC0.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"


void_t __thiscall crt::seh_guarded_call_void::operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___lambda_6992ecaafeb10aed2b74cb1fae11a551__(::crt::seh_guarded_call_void_* this_, ::acrt::lock_and_call::__l2::_lambda_aa87e3671a710a21b5dc78c0bdf72e11* param_1, ::construct_ptd::__l2::_lambda_92619d2358a28f41a33ba319515a20b9* param_2, ::acrt::lock_and_call::__l2::_lambda_6992ecaafeb10aed2b74cb1fae11a551* param_3)

{
  acrt::lock(param_1->lock_id);
  replace_current_thread_locale_nolock(*param_2->ptd,**param_2->locale_data);
  acrt::unlock(param_3->lock_id);
  return;
}
```
