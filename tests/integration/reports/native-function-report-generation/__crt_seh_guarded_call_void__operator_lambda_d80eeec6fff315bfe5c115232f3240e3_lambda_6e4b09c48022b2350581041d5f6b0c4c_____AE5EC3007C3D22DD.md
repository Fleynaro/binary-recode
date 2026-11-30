# Function `__crt_seh_guarded_call_void::operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__::__l1::fin0` at `0x14000D8CA`

## Function information

- **Entry address:** `0x14000D8CA`
- **Name:** `__crt_seh_guarded_call_void::operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__::__l1::fin0`
- **Namespace:** `__crt_seh_guarded_call_void::operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__::__l1`
- **Signature:** `void_t fin0(::undefined8 param_1, int8 param_2)`
- **Body ranges:** `0x14000D8CA-0x14000D8E2`
- **Body address count:** `25`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `8`
- **P-code instructions (operations):** `33`

<details>
<summary>Expand low p-code</summary>

### `0x14000D8CA` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000D8CC` `SUB RSP,0x20`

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

### `0x14000D8D0` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000D8D3` `MOV RCX,qword ptr [RBP + 0x48]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x48:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000D8D7` `MOV ECX,dword ptr [RCX]`

```text
unique_23D00:4 = LOAD(ram, RCX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000D8D9` `ADD RSP,0x20`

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

### `0x14000D8DD` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000D8DE` `JMP 0x140003b90`

```text
BRANCH(ram[0x140003B90]:8)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_14000D8CA/FUN_14000D8CA.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"

namespace __crt_seh_guarded_call_void {
namespace operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__ {
namespace __l1 {

void_t fin0(::undefined8 param_1, int8 param_2)

{
  acrt::unlock(**(acrt::lock_id **)(param_2 + 0x48));
  return;
}
} // namespace __l1
} // namespace operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__
} // namespace __crt_seh_guarded_call_void
```
