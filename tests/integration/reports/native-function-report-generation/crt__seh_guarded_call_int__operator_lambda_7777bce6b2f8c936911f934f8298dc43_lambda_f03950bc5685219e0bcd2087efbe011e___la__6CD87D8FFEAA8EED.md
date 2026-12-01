# Function `crt::seh_guarded_call_int::operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___lambda_3883c3dff614d5e0c5f61bb1ac94921c__` at `0x1400051B8`

## Function information

- **Entry address:** `0x1400051B8`
- **Name:** `crt::seh_guarded_call_int::operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___lambda_3883c3dff614d5e0c5f61bb1ac94921c__`
- **Namespace:** `crt::seh_guarded_call_int`
- **Signature:** `int4 __thiscall operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___lambda_3883c3dff614d5e0c5f61bb1ac94921c__(::crt::seh_guarded_call_int_* this, ::acrt::lock_and_call::__l2::_lambda_7777bce6b2f8c936911f934f8298dc43* param_1, ::_execute_onexit_table::__l2::_lambda_f03950bc5685219e0bcd2087efbe011e* param_2, ::acrt::lock_and_call::__l2::_lambda_3883c3dff614d5e0c5f61bb1ac94921c* param_3)`
- **Body ranges:** `0x1400051B8-0x1400051F2`
- **Body address count:** `59`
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

- [acrt__lock.md](acrt__lock.md) — `lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`
- [_lambda_f03950bc5685219e0bcd2087efbe011e__operator.md](_lambda_f03950bc5685219e0bcd2087efbe011e__operator.md) — `_lambda_f03950bc5685219e0bcd2087efbe011e::operator_` at `0x1400051F4`

### Calling functions

- [_execute_onexit_table.md](_execute_onexit_table.md) — `_execute_onexit_table_` at `0x14000530C`

</details>

## Low p-code

- **Original instructions:** `19`
- **P-code instructions (operations):** `59`

<details>
<summary>Expand low p-code</summary>

### `0x1400051B8` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400051BD` `MOV qword ptr [RSP + 0x20],R9`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400051C2` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400051C3` `SUB RSP,0x20`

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

### `0x1400051C7` `MOV RBX,R9`

```text
RBX = COPY(R9)
```

### `0x1400051CA` `MOV RDI,R8`

```text
RDI = COPY(R8)
```

### `0x1400051CD` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400051CF` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400051D4:8)
CALL(ram[0x140003B74]:8)
```

### `0x1400051D4` `NOP`

```text
<instruction has no p-code operations>
```

### `0x1400051D5` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x1400051D8` `CALL 0x1400051f4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400051DD:8)
CALL(ram[0x1400051F4]:8)
```

### `0x1400051DD` `MOV EDI,EAX`

```text
EDI = COPY(EAX)
RDI = INT_ZEXT(EDI)
```

### `0x1400051DF` `MOV ECX,dword ptr [RBX]`

```text
unique_23D00:4 = LOAD(ram, RBX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400051E1` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400051E6:8)
CALL(ram[0x140003B90]:8)
```

### `0x1400051E6` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x1400051E8` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400051ED` `ADD RSP,0x20`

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

### `0x1400051F1` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400051F2` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |
| Parameter `this` | `PdbSignaturePointer_31` |
| Parameter `param_1` | `PdbSignaturePointer_32` |
| Parameter `param_2` | `PdbSignaturePointer_33` |
| Parameter `param_3` | `PdbSignaturePointer_34` |

## Decompiled C

```c
#include "functions/FUN_1400051B8/FUN_1400051B8.h"
#include "types/builtins.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"
#include "functions/FUN_1400051F4/FUN_1400051F4.h"


int4 __thiscall crt::seh_guarded_call_int::operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___lambda_3883c3dff614d5e0c5f61bb1ac94921c__(::crt::seh_guarded_call_int_* this_, ::acrt::lock_and_call::__l2::_lambda_7777bce6b2f8c936911f934f8298dc43* param_1, ::_execute_onexit_table::__l2::_lambda_f03950bc5685219e0bcd2087efbe011e* param_2, ::acrt::lock_and_call::__l2::_lambda_3883c3dff614d5e0c5f61bb1ac94921c* param_3)

{
  int4 iVar1;

  acrt::lock(param_1->lock_id);
  iVar1 = ::_lambda_f03950bc5685219e0bcd2087efbe011e::operator_(param_2);
  acrt::unlock(param_3->lock_id);
  return iVar1;
}
```
