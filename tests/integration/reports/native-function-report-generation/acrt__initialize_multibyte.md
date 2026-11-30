# Function `acrt::initialize_multibyte` at `0x1400047DC`

## Function information

- **Entry address:** `0x1400047DC`
- **Name:** `acrt::initialize_multibyte`
- **Namespace:** `acrt`
- **Signature:** `bool __cdecl initialize_multibyte(void)`
- **Body ranges:** `0x1400047DC-0x14000483B`
- **Body address count:** `96`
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

- [acrt__getptd_head.md](acrt__getptd_head.md) — `getptd_head` at `0x140002F44`
- [setmbcp_internal.md](setmbcp_internal.md) — `setmbcp_internal_` at `0x1400044B4`

### Calling functions

- [initialize_multibyte.md](initialize_multibyte.md) — `initialize_multibyte` at `0x140005990`

</details>

## Low p-code

- **Original instructions:** `19`
- **P-code instructions (operations):** `51`

<details>
<summary>Expand low p-code</summary>

### `0x1400047DC` `SUB RSP,0x28`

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

### `0x1400047E0` `CMP byte ptr [0x140019e74],0x0`

```text
unique_77C00:1 = COPY(ram[0x140019E74]:1)
CF = INT_LESS(unique_77C00:1, 0x0:1)
OF = INT_SBORROW(unique_77C00:1, 0x0:1)
unique_77E00:1 = INT_SUB(unique_77C00:1, 0x0:1)
SF = INT_SLESS(unique_77E00:1, 0x0:1)
ZF = INT_EQUAL(unique_77E00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77E00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400047E7` `JNZ 0x140004835`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140004835]:8, unique_24F00:1)
```

### `0x1400047E9` `LEA RCX,[0x140019520]`

```text
RCX = COPY(0x140019520:8)
```

### `0x1400047F0` `MOV qword ptr [0x140019e60],RCX`

```text
ram[0x140019E60]:8 = COPY(RCX)
```

### `0x1400047F7` `LEA RAX,[0x1400191e0]`

```text
RAX = COPY(0x1400191E0:8)
```

### `0x1400047FE` `LEA RCX,[0x140019410]`

```text
RCX = COPY(0x140019410:8)
```

### `0x140004805` `MOV qword ptr [0x140019e68],RAX`

```text
ram[0x140019E68]:8 = COPY(RAX)
```

### `0x14000480C` `MOV qword ptr [0x140019e58],RCX`

```text
ram[0x140019E58]:8 = COPY(RCX)
```

### `0x140004813` `CALL 0x140002f44`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140004818:8)
CALL(ram[0x140002F44]:8)
```

### `0x140004818` `LEA R9,[0x140019e68]`

```text
R9 = COPY(0x140019E68:8)
```

### `0x14000481F` `MOV R8,RAX`

```text
R8 = COPY(RAX)
```

### `0x140004822` `MOV DL,0x1`

```text
DL = COPY(0x1:1)
```

### `0x140004824` `MOV ECX,0xfffffffd`

```text
RCX = COPY(0xFFFFFFFD:8)
```

### `0x140004829` `CALL 0x1400044b4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000482E:8)
CALL(ram[0x1400044B4]:8)
```

### `0x14000482E` `MOV byte ptr [0x140019e74],0x1`

```text
ram[0x140019E74]:1 = COPY(0x1:1)
```

### `0x140004835` `MOV AL,0x1`

```text
AL = COPY(0x1:1)
```

### `0x140004837` `ADD RSP,0x28`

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

### `0x14000483B` `RET`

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
#include "functions/FUN_1400047DC/FUN_1400047DC.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002F44/FUN_140002F44.h"
#include "functions/FUN_1400044B4/FUN_1400044B4.h"
#include "globals/data/_global/default.h"
#include "globals/data/acrt/default.h"

namespace acrt {

bool __cdecl initialize_multibyte(void)

{
  acrt::ptd* paVar1;

  if (!initialized) {
    _mbcasemap = static_cast<undefined8>(_mbcasemaps);
    current_multibyte_data = 0x1400191e0;
    _mbctype = static_cast<undefined8>(_mbctypes);
    paVar1 = acrt::getptd_head();
    setmbcp_internal_(-3,true,paVar1,(crt::multibyte_data**)0x140019e68);
    initialized = true;
  }
  return true;
}
} // namespace acrt
```
