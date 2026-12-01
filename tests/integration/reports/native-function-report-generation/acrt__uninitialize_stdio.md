# Function `acrt::uninitialize_stdio` at `0x14000BB78`

## Function information

- **Entry address:** `0x14000BB78`
- **Name:** `acrt::uninitialize_stdio`
- **Namespace:** `acrt`
- **Signature:** `void_t __cdecl uninitialize_stdio(void)`
- **Body ranges:** `0x14000BB78-0x14000BBD2`
- **Body address count:** `91`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_free_base.md](_free_base.md) — `_free_base` at `0x140002C00`
- [_fcloseall.md](_fcloseall.md) — `_fcloseall` at `0x14000BC08`
- [_flushall.md](_flushall.md) — `_flushall` at `0x14000BFFC`
- [acrt__stdio__free_buffer_nolock.md](acrt__stdio__free_buffer_nolock.md) — `free_buffer_nolock` at `0x14000C004`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `21`
- **P-code instructions (operations):** `104`

<details>
<summary>Expand low p-code</summary>

### `0x14000BB78` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000BB7A` `SUB RSP,0x20`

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

### `0x14000BB7E` `CALL 0x14000bffc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BB83:8)
CALL(ram[0x14000BFFC]:8)
```

### `0x14000BB83` `CALL 0x14000bc08`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BB88:8)
CALL(ram[0x14000BC08]:8)
```

### `0x14000BB88` `XOR EBX,EBX`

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

### `0x14000BB8A` `MOV RCX,qword ptr [0x14001a5c0]`

```text
RCX = COPY(ram[0x14001A5C0]:8)
```

### `0x14000BB91` `MOV RCX,qword ptr [RBX + RCX*0x1]`

```text
unique_9300:8 = INT_MULT(RCX, 0x1:8)
unique_9500:8 = INT_ADD(RBX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000BB95` `CALL 0x14000c004`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BB9A:8)
CALL(ram[0x14000C004]:8)
```

### `0x14000BB9A` `MOV RAX,qword ptr [0x14001a5c0]`

```text
RAX = COPY(ram[0x14001A5C0]:8)
```

### `0x14000BBA1` `MOV RCX,qword ptr [RBX + RAX*0x1]`

```text
unique_9300:8 = INT_MULT(RAX, 0x1:8)
unique_9500:8 = INT_ADD(RBX, unique_9300:8)
unique_23E00:8 = LOAD(ram, unique_9500:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000BBA5` `ADD RCX,0x30`

```text
CF = INT_CARRY(RCX, 0x30:8)
OF = INT_SCARRY(RCX, 0x30:8)
RCX = INT_ADD(RCX, 0x30:8)
SF = INT_SLESS(RCX, 0x0:8)
ZF = INT_EQUAL(RCX, 0x0:8)
unique_58300:8 = INT_AND(RCX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BBA9` `CALL qword ptr [0x14000e0d8]`

```text
unique_75000:8 = COPY(ram[0x14000E0D8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BBAF:8)
CALLIND(unique_75000:8)
```

### `0x14000BBAF` `ADD RBX,0x8`

```text
CF = INT_CARRY(RBX, 0x8:8)
OF = INT_SCARRY(RBX, 0x8:8)
RBX = INT_ADD(RBX, 0x8:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BBB3` `CMP RBX,0x18`

```text
unique_78E00:8 = COPY(RBX)
CF = INT_LESS(unique_78E00:8, 0x18:8)
OF = INT_SBORROW(unique_78E00:8, 0x18:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x18:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BBB7` `JNZ 0x14000bb8a`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BB8A]:8, unique_24F00:1)
```

### `0x14000BBB9` `MOV RCX,qword ptr [0x14001a5c0]`

```text
RCX = COPY(ram[0x14001A5C0]:8)
```

### `0x14000BBC0` `CALL 0x140002c00`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BBC5:8)
CALL(ram[0x140002C00]:8)
```

### `0x14000BBC5` `AND qword ptr [0x14001a5c0],0x0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ram[0x14001A5C0]:8 = INT_AND(ram[0x14001A5C0]:8, 0x0:8)
SF = INT_SLESS(ram[0x14001A5C0]:8, 0x0:8)
ZF = INT_EQUAL(ram[0x14001A5C0]:8, 0x0:8)
unique_58300:8 = INT_AND(ram[0x14001A5C0]:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BBCD` `ADD RSP,0x20`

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

### `0x14000BBD1` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000BBD2` `RET`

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
#include "functions/FUN_14000BB78/FUN_14000BB78.h"
#include "types/builtins.h"
#include "functions/FUN_140002C00/FUN_140002C00.h"
#include "functions/FUN_14000BC08/FUN_14000BC08.h"
#include "functions/FUN_14000BFFC/FUN_14000BFFC.h"
#include "functions/FUN_14000C004/FUN_14000C004.h"
#include "globals/data/_global/default.h"

namespace acrt {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void_t __cdecl uninitialize_stdio(void)

{
  int8 iVar1;

  _flushall();
  _fcloseall();
  iVar1 = 0;
  do {
    acrt::stdio::free_buffer_nolock(*(_iobuf* *)(iVar1 + (int8)__piob));
    __imp_DeleteCriticalSection((void_t*)(*(int8 *)(iVar1 + (int8)__piob) + 0x30));
    iVar1 = iVar1 + 8;
  } while (iVar1 != 0x18);
  _free_base(__piob);
  __piob = 0;
  return;
}
} // namespace acrt
```
