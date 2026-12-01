# Function `acrt::get_process_end_policy_` at `0x1400053A4`

## Function information

- **Entry address:** `0x1400053A4`
- **Name:** `acrt::get_process_end_policy_`
- **Namespace:** `acrt`
- **Signature:** `::process_end_policy __cdecl get_process_end_policy_(void)`
- **Body ranges:** `0x1400053A4-0x1400053D2`
- **Body address count:** `47`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__AppPolicyGetProcessTerminationMethodInternal.md](acrt__AppPolicyGetProcessTerminationMethodInternal.md) — `AppPolicyGetProcessTerminationMethodInternal` at `0x140003D60`
- [acrt__is_secure_process.md](acrt__is_secure_process.md) — `acrt::is_secure_process` at `0x14000538C`

### Calling functions

- [common__exit.md](common__exit.md) — `exit_` at `0x140003290`

</details>

## Low p-code

- **Original instructions:** `15`
- **P-code instructions (operations):** `76`

<details>
<summary>Expand low p-code</summary>

### `0x1400053A4` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x1400053A6` `SUB RSP,0x20`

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

### `0x1400053AA` `XOR EBX,EBX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EBX = INT_XOR(EBX, EBX)
RBX = INT_ZEXT(EBX)
SF = INT_SLESS(EBX, 0x0:4)
ZF = INT_EQUAL(EBX, 0x0:4)
unique_58300:4 = INT_AND(EBX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400053AC` `MOV dword ptr [RSP + 0x30],EBX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x1400053B0` `CALL 0x14000538c`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400053B5:8)
CALL(ram[0x14000538C]:8)
```

### `0x1400053B5` `TEST AL,AL`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2F00:1 = INT_AND(AL, AL)
SF = INT_SLESS(unique_D2F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D2F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400053B7` `JNZ 0x1400053c3`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x1400053C3]:8, unique_24F00:1)
```

### `0x1400053B9` `LEA RCX,[RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
RCX = COPY(unique_9D00:8)
```

### `0x1400053BE` `CALL 0x140003d60`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400053C3:8)
CALL(ram[0x140003D60]:8)
```

### `0x1400053C3` `CMP dword ptr [RSP + 0x30],0x1`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23D00:4 = LOAD(ram, unique_9D00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x1:4)
OF = INT_SBORROW(unique_78B00:4, 0x1:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x1:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400053C8` `SETNZ BL`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
BL = COPY(unique_24F00:1)
```

### `0x1400053CB` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x1400053CD` `ADD RSP,0x20`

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

### `0x1400053D1` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x1400053D2` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`process_end_policy`](types/process_end_policy.md) |

## Decompiled C

```c
#include "functions/FUN_1400053A4/FUN_1400053A4.h"
#include "types/builtins.h"
#include "functions/FUN_140003D60/FUN_140003D60.h"
#include "functions/FUN_14000538C/FUN_14000538C.h"

namespace acrt {

::process_end_policy __cdecl get_process_end_policy_(void)

{
  bool bVar1;
  AppPolicyProcessTerminationMethod local_res8 [8];

  local_res8[0] = ::AppPolicyProcessTerminationMethod::AppPolicyProcessTerminationMethod_ExitProcess
  ;
  bVar1 = acrt::is_secure_process();
  if (!bVar1) {
    acrt::AppPolicyGetProcessTerminationMethodInternal(local_res8);
  }
  return (uint4)(local_res8[0] !=
                ::AppPolicyProcessTerminationMethod::AppPolicyProcessTerminationMethod_TerminateProcess
                );
}
} // namespace acrt
```
