# Function `crt::state_management::dual::state::global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64::value` at `0x14000272C`

## Function information

- **Entry address:** `0x14000272C`
- **Name:** `crt::state_management::dual::state::global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64::value`
- **Namespace:** `crt::state_management::dual::state::global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64`
- **Signature:** `int8 value(int8 param_1, int8 param_2)`
- **Body ranges:** `0x14000272C-0x140002777`
- **Body address count:** `76`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `0`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- None

### Calling functions

- [_invalid_parameter_internal.md](_invalid_parameter_internal.md) — `_invalid_parameter_internal` at `0x140002984`

</details>

## Low p-code

- **Original instructions:** `22`
- **P-code instructions (operations):** `89`

<details>
<summary>Expand low p-code</summary>

### `0x14000272C` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002731` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002736` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002737` `SUB RSP,0x20`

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

### `0x14000273B` `XOR EBX,EBX`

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

### `0x14000273D` `MOV RDI,RDX`

```text
RDI = COPY(RDX)
```

### `0x140002740` `MOV RSI,RCX`

```text
RSI = COPY(RCX)
```

### `0x140002743` `CMP byte ptr [RDX + 0x10],BL`

```text
unique_8F00:8 = INT_ADD(RDX, 0x10:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_79100:1 = COPY(unique_23B00:1)
CF = INT_LESS(unique_79100:1, BL)
OF = INT_SBORROW(unique_79100:1, BL)
unique_79300:1 = INT_SUB(unique_79100:1, BL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002746` `JNZ 0x140002760`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002760]:8, unique_24F00:1)
```

### `0x140002748` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000274E:8)
CALLIND(unique_75000:8)
```

### `0x14000274E` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x140002750` `MOV qword ptr [RDI + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RDI, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x140002754` `MOV byte ptr [RDI + 0x10],0x1`

```text
unique_8F00:8 = INT_ADD(RDI, 0x10:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x140002758` `CALL qword ptr [0x14000e070]`

```text
unique_75000:8 = COPY(ram[0x14000E070]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000275E:8)
CALLIND(unique_75000:8)
```

### `0x14000275E` `JMP 0x140002764`

```text
BRANCH(ram[0x140002764]:8)
```

### `0x140002760` `MOV RBX,qword ptr [RDX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140002764` `LEA RAX,[RSI + RBX*0x8]`

```text
unique_9300:8 = INT_MULT(RBX, 0x8:8)
unique_9500:8 = INT_ADD(RSI, unique_9300:8)
RAX = COPY(unique_9500:8)
```

### `0x140002768` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000276D` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140002772` `ADD RSP,0x20`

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

### `0x140002776` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140002777` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

No current types are assigned to this function.

## Decompiled C

```c
#include "functions/FUN_14000272C/FUN_14000272C.h"
#include "types/builtins.h"

namespace crt {
namespace state_management {
namespace dual {
namespace state {
namespace global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64 {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int8 value(int8 param_1, int8 param_2)

{
  undefined4 xVar1;
  int8 iVar2;

  iVar2 = 0;
  if (*(char *)(param_2 + 0x10) == '\0') {
    xVar1 = __imp_GetLastError();
    *(undefined8 *)(param_2 + 8) = 0;
    *(undefined1 *)(param_2 + 0x10) = 1;
    __imp_SetLastError(xVar1);
  }
  else {
    iVar2 = *(int8 *)(param_2 + 8);
  }
  return param_1 + iVar2 * 8;
}
} // namespace global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64
} // namespace state
} // namespace dual
} // namespace state_management
} // namespace crt
```
