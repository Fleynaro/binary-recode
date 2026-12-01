# Function `dcrt::lowio_ensure_console_output_initialized` at `0x14000D56C`

## Function information

- **Entry address:** `0x14000D56C`
- **Name:** `dcrt::lowio_ensure_console_output_initialized`
- **Namespace:** `dcrt`
- **Signature:** `int4 __cdecl lowio_ensure_console_output_initialized(void)`
- **Body ranges:** `0x14000D56C-0x14000D5BD`
- **Body address count:** `82`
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

- [_putwch_nolock.md](_putwch_nolock.md) — `_putwch_nolock` at `0x14000D52C`

</details>

## Low p-code

- **Original instructions:** `21`
- **P-code instructions (operations):** `94`

<details>
<summary>Expand low p-code</summary>

### `0x14000D56C` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000D56E` `SUB RSP,0x40`

```text
CF = INT_LESS(RSP, 0x40:8)
OF = INT_SBORROW(RSP, 0x40:8)
RSP = INT_SUB(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D572` `MOV RAX,qword ptr [0x140019a20]`

```text
RAX = COPY(ram[0x140019A20]:8)
```

### `0x14000D579` `XOR EBX,EBX`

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

### `0x14000D57B` `CMP RAX,-0x2`

```text
unique_78E00:8 = COPY(RAX)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFFE:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFFE:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFFE:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D57F` `JNZ 0x14000d5af`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D5AF]:8, unique_24F00:1)
```

### `0x14000D581` `MOV qword ptr [RSP + 0x30],RBX`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000D586` `LEA R8D,[RBX + 0x3]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x3:8)
R8D = SUBPIECE(unique_8F00:8, 0x0:4)
R8 = INT_ZEXT(R8D)
```

### `0x14000D58A` `MOV dword ptr [RSP + 0x28],EBX`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
unique_D400:4 = COPY(EBX)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000D58E` `LEA RCX,[0x1400158f0]`

```text
RCX = COPY(0x1400158F0:8)
```

### `0x14000D595` `XOR R9D,R9D`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
R9D = INT_XOR(R9D, R9D)
R9 = INT_ZEXT(R9D)
SF = INT_SLESS(R9D, 0x0:4)
ZF = INT_EQUAL(R9D, 0x0:4)
unique_58300:4 = INT_AND(R9D, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D598` `MOV dword ptr [RSP + 0x20],R8D`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(R8D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000D59D` `MOV EDX,0x40000000`

```text
RDX = COPY(0x40000000:8)
```

### `0x14000D5A2` `CALL qword ptr [0x14000e030]`

```text
unique_75000:8 = COPY(ram[0x14000E030]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D5A8:8)
CALLIND(unique_75000:8)
```

### `0x14000D5A8` `MOV qword ptr [0x140019a20],RAX`

```text
ram[0x140019A20]:8 = COPY(RAX)
```

### `0x14000D5AF` `CMP RAX,-0x1`

```text
unique_78E00:8 = COPY(RAX)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D5B3` `SETNZ BL`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
BL = COPY(unique_24F00:1)
```

### `0x14000D5B6` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x14000D5B8` `ADD RSP,0x40`

```text
CF = INT_CARRY(RSP, 0x40:8)
OF = INT_SCARRY(RSP, 0x40:8)
RSP = INT_ADD(RSP, 0x40:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D5BC` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000D5BD` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | [`int4`](types/int4.md) |

## Decompiled C

```c
#include "functions/FUN_14000D56C/FUN_14000D56C.h"
#include "types/builtins.h"
#include "globals/data/dcrt/default.h"

namespace dcrt {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int4 __cdecl lowio_ensure_console_output_initialized(void)

{
  if (lowio_console_output_handle == (void_t*)0xfffffffffffffffe) {
    lowio_console_output_handle = (void_t*)__imp_CreateFileW(L"CONOUT$",0x40000000,3,0,3,0,0);
  }
  return (uint4)(lowio_console_output_handle != (void_t*)0xffffffffffffffff);
}
} // namespace dcrt
```
