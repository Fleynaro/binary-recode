# Function `_unlock_file` at `0x14000BBE0`

## Function information

- **Entry address:** `0x14000BBE0`
- **Name:** `_unlock_file`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl _unlock_file(::_iobuf* param_1)`
- **Body ranges:** `0x14000BBE0-0x14000BBEA`
- **Body address count:** `11`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `4`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [crt__seh_guarded_call_void__operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___l__1B162F63AC84C615.md](crt__seh_guarded_call_void__operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___l__1B162F63AC84C615.md) — `operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__` at `0x14000BCBC`
- [_fclose_internal.md](_fclose_internal.md) — `_fclose_internal_` at `0x14000C230`
- [__crt_seh_guarded_call_void__operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee_____6086E4868789AFB6.md](__crt_seh_guarded_call_void__operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee_____6086E4868789AFB6.md) — `fin0` at `0x14000DE09`
- [_fclose_internal____l1__fin0.md](_fclose_internal____l1__fin0.md) — `fin0` at `0x14000DE41`

</details>

## Low p-code

- **Original instructions:** `2`
- **P-code instructions (operations):** `10`

<details>
<summary>Expand low p-code</summary>

### `0x14000BBE0` `ADD RCX,0x30`

```text
CF = INT_CARRY(RCX, 0x30:8)
OF = INT_SCARRY(RCX, 0x30:8)
RCX = INT_ADD(RCX, 0x30:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BBE4` `JMP qword ptr [0x14000e0d0]`

```text
BRANCHIND(ram[0x14000E0D0]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_11068` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000BBE0/FUN_14000BBE0.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"


void_t __cdecl _unlock_file(::_iobuf* param_1)

{
  LeaveCriticalSection(param_1 + 6);
  return;
}
```
