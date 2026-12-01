# Function `acrt::get_sigabrt_handler_` at `0x14000345C`

## Function information

- **Entry address:** `0x14000345C`
- **Name:** `acrt::get_sigabrt_handler_`
- **Namespace:** `acrt`
- **Signature:** `::PdbFunctionType_4414 __cdecl get_sigabrt_handler_(void)`
- **Body ranges:** `0x14000345C-0x140003489`
- **Body address count:** `46`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [crt__seh_guarded_call_void____cdecl_int__operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d__79E6EE6E01232965.md](crt__seh_guarded_call_void____cdecl_int__operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d__79E6EE6E01232965.md) — `crt::seh_guarded_call_void____cdecl_int::operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__` at `0x140003414`

### Calling functions

- [abort.md](abort.md) — `abort` at `0x140002C58`

</details>

## Low p-code

- **Original instructions:** `12`
- **P-code instructions (operations):** `40`

<details>
<summary>Expand low p-code</summary>

### `0x14000345C` `MOV R11,RSP`

```text
R11 = COPY(RSP)
```

### `0x14000345F` `SUB RSP,0x28`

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

### `0x140003463` `MOV EAX,0x3`

```text
RAX = COPY(0x3:8)
```

### `0x140003468` `LEA R9,[R11 + 0x10]`

```text
unique_8F00:8 = INT_ADD(R11, 0x10:8)
R9 = COPY(unique_8F00:8)
```

### `0x14000346C` `LEA R8,[R11 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R11, 0x8:8)
R8 = COPY(unique_8F00:8)
```

### `0x140003470` `MOV dword ptr [RSP + 0x38],EAX`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x140003474` `LEA RDX,[R11 + 0x18]`

```text
unique_8F00:8 = INT_ADD(R11, 0x18:8)
RDX = COPY(unique_8F00:8)
```

### `0x140003478` `MOV dword ptr [RSP + 0x40],EAX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000347C` `LEA RCX,[R11 + 0x8]`

```text
unique_8F00:8 = INT_ADD(R11, 0x8:8)
RCX = COPY(unique_8F00:8)
```

### `0x140003480` `CALL 0x140003414`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003485:8)
CALL(ram[0x140003414]:8)
```

### `0x140003485` `ADD RSP,0x28`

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

### `0x140003489` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbFunctionType_4417` |

## Decompiled C

```c
#include "functions/FUN_14000345C/FUN_14000345C.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "functions/FUN_140003414/FUN_140003414.h"

namespace acrt {

::PdbFunctionType_4414 __cdecl get_sigabrt_handler_(void)

{
  PdbFunctionType_4414* pPVar1;
  undefined1 local_res8 [8];
  undefined4 local_res10 [2];
  undefined4 local_res18 [4];

  local_res10[0] = 3;
  local_res18[0] = 3;
  pPVar1 = (PdbFunctionType_4414*)
           crt::seh_guarded_call_void____cdecl_int::operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__
                     (reinterpret_cast<undefined8>(local_res8),
                      static_cast<acrt::lock_id *>(static_cast<void *>(local_res18)),
                      reinterpret_cast<undefined8>(local_res8),
                      static_cast<acrt::lock_id *>(static_cast<void *>(local_res10)));
  return pPVar1;
}
} // namespace acrt
```
