# Function `acrt::errno_map_os_error_ptd` at `0x140002B74`

## Function information

- **Entry address:** `0x140002B74`
- **Name:** `acrt::errno_map_os_error_ptd`
- **Namespace:** `acrt`
- **Signature:** `void_t __cdecl errno_map_os_error_ptd(uint4 param_1, ::crt::cached_ptd_host_* param_2)`
- **Body ranges:** `0x140002B74-0x140002B95`
- **Body address count:** `34`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `3`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [acrt__errno_from_os_error.md](acrt__errno_from_os_error.md) — `acrt::errno_from_os_error` at `0x140002AA4`

### Calling functions

- [_write_nolock.md](_write_nolock.md) — `_write_nolock` at `0x14000CE58`
- [common__lseek_nolock___int64.md](common__lseek_nolock___int64.md) — `lseek_nolock___int64` at `0x14000D188`
- [_close_nolock_internal.md](_close_nolock_internal.md) — `_close_nolock_internal` at `0x14000D440`

</details>

## Low p-code

- **Original instructions:** `11`
- **P-code instructions (operations):** `44`

<details>
<summary>Expand low p-code</summary>

### `0x140002B74` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002B76` `SUB RSP,0x20`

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

### `0x140002B7A` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x140002B7D` `MOV byte ptr [RDX + 0x38],0x1`

```text
unique_8F00:8 = INT_ADD(RDX, 0x38:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140002B81` `MOV dword ptr [RDX + 0x34],ECX`

```text
unique_8F00:8 = INT_ADD(RDX, 0x34:8)
unique_D400:4 = COPY(ECX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140002B84` `CALL 0x140002aa4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002B89:8)
CALL(ram[0x140002AA4]:8)
```

### `0x140002B89` `MOV dword ptr [RBX + 0x2c],EAX`

```text
unique_8F00:8 = INT_ADD(RBX, 0x2C:8)
unique_D400:4 = COPY(EAX)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x140002B8C` `MOV byte ptr [RBX + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(RBX, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140002B90` `ADD RSP,0x20`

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

### `0x140002B94` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140002B95` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2` | `PdbFunctionType_4266` |
| Parameter `param_1` | [`uint4`](types/uint4.md) |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_140002B74/FUN_140002B74.h"
#include "types/builtins.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002AA4/FUN_140002AA4.h"

namespace acrt {

void_t __cdecl errno_map_os_error_ptd(uint4 param_1, ::crt::cached_ptd_host_* param_2)

{
  int4 iVar1;

  (param_2->_current_doserrno)._valid = true;
  (param_2->_current_doserrno)._value = param_1;
  iVar1 = acrt::errno_from_os_error(param_1);
  (param_2->_current_errno)._value = iVar1;
  (param_2->_current_errno)._valid = true;
  return;
}
} // namespace acrt
```
