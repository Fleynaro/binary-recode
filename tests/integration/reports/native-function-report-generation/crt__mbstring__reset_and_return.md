# Function `crt::mbstring::reset_and_return` at `0x14000BBEC`

## Function information

- **Entry address:** `0x14000BBEC`
- **Name:** `crt::mbstring::reset_and_return`
- **Namespace:** `crt::mbstring`
- **Signature:** `uint8 __cdecl reset_and_return(uint8 param_1, ::_Mbstatet* param_2)`
- **Body ranges:** `0x14000BBEC-0x14000BBF3`
- **Body address count:** `8`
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

- **Original instructions:** `3`
- **P-code instructions (operations):** `18`

<details>
<summary>Expand low p-code</summary>

### `0x14000BBEC` `AND qword ptr [RDX],0x0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, RDX)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, RDX, unique_D500:8)
unique_D500:8 = LOAD(ram, RDX)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, RDX)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, RDX)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BBF0` `MOV RAX,RCX`

```text
RAX = COPY(RCX)
```

### `0x14000BBF3` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_2` | `PdbFunctionType_10892` |
| Parameter `param_1`<br>Return type | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_14000BBEC/FUN_14000BBEC.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"

namespace crt {
namespace mbstring {

uint8 __cdecl reset_and_return(uint8 param_1, ::_Mbstatet* param_2)

{
  param_2->_Wchar = 0;
  param_2->_Byte = 0;
  param_2->_State = 0;
  return param_1;
}
} // namespace mbstring
} // namespace crt
```
