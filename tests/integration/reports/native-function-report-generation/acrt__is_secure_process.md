# Function `acrt::is_secure_process` at `0x14000538C`

## Function information

- **Entry address:** `0x14000538C`
- **Name:** `acrt::is_secure_process`
- **Namespace:** `acrt`
- **Signature:** `bool __cdecl is_secure_process(void)`
- **Body ranges:** `0x14000538C-0x1400053A3`
- **Body address count:** `24`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [acrt__get_process_end_policy.md](acrt__get_process_end_policy.md) — `acrt::get_process_end_policy_` at `0x1400053A4`

</details>

## Low p-code

- **Original instructions:** `6`
- **P-code instructions (operations):** `58`

<details>
<summary>Expand low p-code</summary>

### `0x14000538C` `MOV RAX,qword ptr GS:[0x30]`

```text
unique_C900:8 = INT_ADD(GS_OFFSET, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_C900:8)
RAX = COPY(unique_23E00:8)
```

### `0x140005395` `MOV RCX,qword ptr [RAX + 0x60]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x60:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x140005399` `MOV RAX,qword ptr [RCX + 0x20]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x20:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000539D` `MOV EAX,dword ptr [RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400053A0` `SHR EAX,0x1f`

```text
unique_CEC00:4 = INT_AND(0x1F:4, 0x1F:4)
unique_CED00:4 = COPY(EAX)
EAX = INT_RIGHT(EAX, unique_CEC00:4)
RAX = INT_ZEXT(EAX)
unique_5BE00:1 = INT_EQUAL(unique_CEC00:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CEC00:4, 0x1:4)
unique_5C000:4 = INT_RIGHT(unique_CED00:4, unique_5BF00:4)
unique_5C100:4 = INT_AND(unique_5C000:4, 0x1:4)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:4, 0x0:4)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CEC00:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CED00:4, 0x0:4)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CEC00:4, 0x0:4)
unique_58A00:1 = INT_SLESS(EAX, 0x0:4)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(EAX, 0x0:4)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:4 = INT_AND(EAX, 0xFF:4)
unique_59600:1 = POPCOUNT(unique_59500:4)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x1400053A3` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`bool`](types/bool.md) |

## Decompiled C

```c
#include "functions/FUN_14000538C/FUN_14000538C.h"
#include "types/builtins.h"

namespace acrt {

bool __cdecl is_secure_process(void)

{
  int8 unaff_GS_OFFSET;

  return SUB41((uint4)*(undefined4 *)
                       (*(int8 *)(*(int8 *)(*(int8 *)(unaff_GS_OFFSET + 0x30) + 0x60) + 0x20) + 8)
               >> 0x1f,0);
}
} // namespace acrt
```
