# Function `dcrt::terminate_console_output` at `0x14000D5C0`

## Function information

- **Entry address:** `0x14000D5C0`
- **Name:** `dcrt::terminate_console_output`
- **Namespace:** `dcrt`
- **Signature:** `void_t __cdecl terminate_console_output(void)`
- **Body ranges:** `0x14000D5C0-0x14000D5DB`
- **Body address count:** `28`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `7`
- **P-code instructions (operations):** `39`

<details>
<summary>Expand low p-code</summary>

### `0x14000D5C0` `SUB RSP,0x28`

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

### `0x14000D5C4` `MOV RCX,qword ptr [0x140019a20]`

```text
RCX = COPY(ram[0x140019A20]:8)
```

### `0x14000D5CB` `CMP RCX,-0x3`

```text
unique_78E00:8 = COPY(RCX)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFFD:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFFD:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFFD:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D5CF` `JA 0x14000d5d7`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000D5D7]:8, unique_25400:1)
```

### `0x14000D5D1` `CALL qword ptr [0x14000e1c0]`

```text
unique_75000:8 = COPY(ram[0x14000E1C0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D5D7:8)
CALLIND(unique_75000:8)
```

### `0x14000D5D7` `ADD RSP,0x28`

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

### `0x14000D5DB` `RET`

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
#include "functions/FUN_14000D5C0/FUN_14000D5C0.h"
#include "types/builtins.h"
#include "globals/data/dcrt/default.h"

namespace dcrt {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t __cdecl terminate_console_output(void)

{
  if (lowio_console_output_handle < (void_t*)0xfffffffffffffffe) {
    __imp_CloseHandle(lowio_console_output_handle);
  }
  return;
}
} // namespace dcrt
```
