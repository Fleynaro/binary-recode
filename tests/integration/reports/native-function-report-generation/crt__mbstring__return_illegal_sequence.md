# Function `crt::mbstring::return_illegal_sequence` at `0x14000BBF4`

## Function information

- **Entry address:** `0x14000BBF4`
- **Name:** `crt::mbstring::return_illegal_sequence`
- **Namespace:** `crt::mbstring`
- **Signature:** `uint8 __cdecl return_illegal_sequence(::_Mbstatet* param_1, ::crt::cached_ptd_host_* param_2)`
- **Body ranges:** `0x14000BBF4-0x14000BC07`
- **Body address count:** `20`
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

- [crt__mbstring____mbrtoc32_utf8.md](crt__mbstring____mbrtoc32_utf8.md) — `crt::mbstring::__mbrtoc32_utf8` at `0x14000B670`

</details>

## Low p-code

- **Original instructions:** `5`
- **P-code instructions (operations):** `32`

<details>
<summary>Expand low p-code</summary>

### `0x14000BBF4` `AND qword ptr [RCX],0x0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, RCX)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, RCX, unique_D500:8)
unique_D500:8 = LOAD(ram, RCX)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, RCX)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, RCX)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BBF8` `OR RAX,-0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RAX = INT_OR(RAX, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(RAX, 0x0:8)
ZF = INT_EQUAL(RAX, 0x0:8)
unique_58300:8 = INT_AND(RAX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BBFC` `MOV byte ptr [RDX + 0x30],0x1`

```text
unique_8F00:8 = INT_ADD(RDX, 0x30:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000BC00` `MOV dword ptr [RDX + 0x2c],0x2a`

```text
unique_8F00:8 = INT_ADD(RDX, 0x2C:8)
unique_D400:4 = COPY(0x2A:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000BC07` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_10892` |
| Parameter `param_2` | `PdbFunctionType_4266` |
| Return type | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_14000BBF4/FUN_14000BBF4.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/crt/crt.h"

namespace crt {
namespace mbstring {

uint8 __cdecl return_illegal_sequence(::_Mbstatet* param_1, ::crt::cached_ptd_host_* param_2)

{
  param_1->_Wchar = 0;
  param_1->_Byte = 0;
  param_1->_State = 0;
  (param_2->_current_errno)._valid = true;
  (param_2->_current_errno)._value = 0x2a;
  return 0xffffffffffffffff;
}
} // namespace mbstring
} // namespace crt
```
