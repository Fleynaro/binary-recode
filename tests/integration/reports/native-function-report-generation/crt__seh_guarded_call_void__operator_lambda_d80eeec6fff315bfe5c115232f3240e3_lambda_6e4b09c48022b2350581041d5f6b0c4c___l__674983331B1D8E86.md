# Function `crt::seh_guarded_call_void::operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__` at `0x140003198`

## Function information

- **Entry address:** `0x140003198`
- **Name:** `crt::seh_guarded_call_void::operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__`
- **Namespace:** `crt::seh_guarded_call_void`
- **Signature:** `void_t __thiscall operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__(::crt::seh_guarded_call_void_* this, ::acrt::lock_and_call::__l2::_lambda_d80eeec6fff315bfe5c115232f3240e3* param_1, ::common::exit::__l2::_lambda_6e4b09c48022b2350581041d5f6b0c4c* param_2, ::acrt::lock_and_call::__l2::_lambda_2358e3775559c9db80273638284d5e45* param_3)`
- **Body ranges:** `0x140003198-0x1400031CF`
- **Body address count:** `56`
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

- [_lambda_6e4b09c48022b2350581041d5f6b0c4c__operator.md](_lambda_6e4b09c48022b2350581041d5f6b0c4c__operator.md) — `_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__` at `0x1400031D0`
- [acrt__lock.md](acrt__lock.md) — `lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`

### Calling functions

- [common__exit.md](common__exit.md) — `common::exit_` at `0x140003290`

</details>

## Low p-code

- **Original instructions:** `18`
- **P-code instructions (operations):** `55`

<details>
<summary>Expand low p-code</summary>

### `0x140003198` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000319D` `MOV qword ptr [RSP + 0x20],R9`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(R9)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x1400031A2` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400031A3` `SUB RSP,0x20`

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

### `0x1400031A7` `MOV RBX,R9`

```text
RBX = COPY(R9)
```

### `0x1400031AA` `MOV RDI,R8`

```text
RDI = COPY(R8)
```

### `0x1400031AD` `MOV ECX,dword ptr [RDX]`

```text
unique_23D00:4 = LOAD(ram, RDX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400031AF` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400031B4:8)
CALL(ram[0x140003B74]:8)
```

### `0x1400031B4` `NOP`

```text
<instruction has no p-code operations>
```

### `0x1400031B5` `MOV RCX,RDI`

```text
RCX = COPY(RDI)
```

### `0x1400031B8` `CALL 0x1400031d0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400031BD:8)
CALL(ram[0x1400031D0]:8)
```

### `0x1400031BD` `NOP`

```text
<instruction has no p-code operations>
```

### `0x1400031BE` `MOV ECX,dword ptr [RBX]`

```text
unique_23D00:4 = LOAD(ram, RBX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x1400031C0` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400031C5:8)
CALL(ram[0x140003B90]:8)
```

### `0x1400031C5` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400031CA` `ADD RSP,0x20`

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

### `0x1400031CE` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400031CF` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbSignaturePointer_23` |
| Parameter `this` | `PdbSignaturePointer_13` |
| Parameter `param_3` | `PdbSignaturePointer_24` |
| Parameter `param_2` | `PdbSignaturePointer_25` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140003198/FUN_140003198.h"
#include "types/builtins.h"
#include "functions/FUN_1400031D0/FUN_1400031D0.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"


void_t __thiscall crt::seh_guarded_call_void::operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__(::crt::seh_guarded_call_void_* this_, ::acrt::lock_and_call::__l2::_lambda_d80eeec6fff315bfe5c115232f3240e3* param_1, ::common::exit::__l2::_lambda_6e4b09c48022b2350581041d5f6b0c4c* param_2, ::acrt::lock_and_call::__l2::_lambda_2358e3775559c9db80273638284d5e45* param_3)

{
  acrt::lock(param_1->lock_id);
  ::_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(param_2);
  acrt::unlock(param_3->lock_id);
  return;
}
```
