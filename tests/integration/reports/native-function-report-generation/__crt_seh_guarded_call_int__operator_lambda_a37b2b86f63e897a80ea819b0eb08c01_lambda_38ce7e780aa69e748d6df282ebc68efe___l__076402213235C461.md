# Function `__crt_seh_guarded_call_int::operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__::__l1::fin0` at `0x14000DE59`

## Function information

- **Entry address:** `0x14000DE59`
- **Name:** `__crt_seh_guarded_call_int::operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__::__l1::fin0`
- **Namespace:** `__crt_seh_guarded_call_int::operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__::__l1`
- **Signature:** `void_t fin0(::undefined8 param_1, int8 param_2)`
- **Body ranges:** `0x14000DE59-0x14000DE71`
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

- [acrt__lowio_unlock_fh.md](acrt__lowio_unlock_fh.md) — `lowio_unlock_fh` at `0x14000C0D0`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `8`
- **P-code instructions (operations):** `33`

<details>
<summary>Expand low p-code</summary>

### `0x14000DE59` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DE5B` `SUB RSP,0x20`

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

### `0x14000DE5F` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DE62` `MOV RCX,qword ptr [RBP + 0x48]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x48:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DE66` `MOV ECX,dword ptr [RCX]`

```text
unique_23D00:4 = LOAD(ram, RCX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000DE68` `ADD RSP,0x20`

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

### `0x14000DE6C` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DE6D` `JMP 0x14000c0d0`

```text
BRANCH(ram[0x14000C0D0]:8)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_14000DE59/FUN_14000DE59.h"
#include "types/builtins.h"
#include "functions/FUN_14000C0D0/FUN_14000C0D0.h"

namespace __crt_seh_guarded_call_int {
namespace operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__ {
namespace __l1 {

void_t fin0(::undefined8 param_1, int8 param_2)

{
  acrt::lowio_unlock_fh(**(int4 **)(param_2 + 0x48));
  return;
}
} // namespace __l1
} // namespace operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__
} // namespace __crt_seh_guarded_call_int
```
