# Function `acrt::uninitialize_locale_` at `0x1400030FC`

## Function information

- **Entry address:** `0x1400030FC`
- **Name:** `acrt::uninitialize_locale_`
- **Namespace:** `acrt`
- **Signature:** `void_t __cdecl uninitialize_locale_(void)`
- **Body ranges:** `0x1400030FC-0x140003129`
- **Body address count:** `46`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [crt__seh_guarded_call_void__operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___l__D50540C1AECF862F.md](crt__seh_guarded_call_void__operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___l__D50540C1AECF862F.md) — `crt::seh_guarded_call_void::operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___lambda_38119f0e861e05405d8a144b9b982f0a__` at `0x140003080`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `12`
- **P-code instructions (operations):** `40`

<details>
<summary>Expand low p-code</summary>

### `0x1400030FC` `MOV R11,RSP`

```text
R11 = COPY(RSP)
```

### `0x1400030FF` `SUB RSP,0x28`

```text
CF = INT_LESS(RSP, 0x28:8)
OF = INT_SBORROW(RSP, 0x28:8)
RSP = INT_SUB(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003103` `MOV EAX,0x4`

```text
RAX = COPY(0x4:8)
```

### `0x140003108` `LEA R9,[R11 + 0x10]`

```text
unique_8F00:8 = INT_ADD(R11, 0x10:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000310C` `LEA R8,[R11 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R11, 0x8:8)
R8 = COPY(unique_8F00:8)
```

### `0x140003110` `MOV dword ptr [RSP + 0x38],EAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140003114` `LEA RDX,[R11 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R11, 0x18:8)
RDX = COPY(unique_8F00:8)
```

### `0x140003118` `MOV dword ptr [RSP + 0x40],EAX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000311C` `LEA RCX,[R11 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R11, 0x8:8)
RCX = COPY(unique_8F00:8)
```

### `0x140003120` `CALL 0x140003080`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003125:8)
CALL(ram[0x140003080]:8)
```

### `0x140003125` `ADD RSP,0x28`

```text
CF = INT_CARRY(RSP, 0x28:8)
OF = INT_SCARRY(RSP, 0x28:8)
RSP = INT_ADD(RSP, 0x28:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003129` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_1400030FC/FUN_1400030FC.h"
#include "types/builtins.h"
#include "functions/FUN_140003080/FUN_140003080.h"

namespace acrt {

void_t __cdecl uninitialize_locale_(void)

{
  acrt::uninitialize_locale::__l2::_lambda_3e16ef9562a7dcce91392c22ab16ea36 local_res8 [8];
  acrt::lock_and_call::__l2::_lambda_38119f0e861e05405d8a144b9b982f0a local_res10 [2];
  acrt::lock_and_call::__l2::_lambda_410d79af7f07d98d83a3f525b3859a53 local_res18 [4];

  local_res10[0].lock_id = ::acrt::lock_id::__acrt_locale_lock;
  local_res18[0].lock_id = ::acrt::lock_id::__acrt_locale_lock;
  crt::seh_guarded_call_void::operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___lambda_38119f0e861e05405d8a144b9b982f0a__
            ((crt::seh_guarded_call_void_*)local_res8,local_res18,local_res8,local_res10);
  return;
}
} // namespace acrt
```
