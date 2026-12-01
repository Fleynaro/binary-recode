# Function `_set_new_handler` at `0x140005470`

## Function information

- **Entry address:** `0x140005470`
- **Name:** `_set_new_handler`
- **Namespace:** `Global`
- **Signature:** `::PdbFunctionType_5863 __cdecl _set_new_handler(::PdbFunctionType_5863 param_1)`
- **Body ranges:** `0x140005470-0x1400054C8`
- **Body address count:** `89`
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

- [acrt__lock.md](acrt__lock.md) — `lock` at `0x140003B74`
- [acrt__unlock.md](acrt__unlock.md) — `unlock` at `0x140003B90`

### Calling functions

- [_set_new_handler__1400054D0.md](_set_new_handler__1400054D0.md) — `_set_new_handler_` at `0x1400054D0`

</details>

## Low p-code

- **Original instructions:** `26`
- **P-code instructions (operations):** `154`

<details>
<summary>Expand low p-code</summary>

### `0x140005470` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005475` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005476` `SUB RSP,0x20`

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

### `0x14000547A` `MOV RDI,RCX`

```text
RDI = COPY(RCX)
```

### `0x14000547D` `XOR ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, ECX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000547F` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005484:8)
CALL(ram[0x140003B74]:8)
```

### `0x140005484` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140005485` `MOV RDX,qword ptr [0x1400197e0]`

```text
RDX = COPY(ram[0x1400197E0]:8)
```

### `0x14000548C` `MOV EAX,EDX`

```text
EAX = COPY(EDX)
RAX = INT_ZEXT(EAX)
```

### `0x14000548E` `AND EAX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_AND(EAX, 0x3F:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005491` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x140005494` `XOR RBX,qword ptr [0x140019eb0]`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RBX = INT_XOR(RBX, ram[0x140019EB0]:8)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000549B` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x14000549D` `ROR RBX,CL`

```text
unique_BFA00:1 = INT_AND(CL, 0x3F:1)
unique_BFB00:8 = INT_RIGHT(RBX, unique_BFA00:1)
unique_BFC00:1 = INT_SUB(0x40:1, unique_BFA00:1)
unique_BFD00:8 = INT_LEFT(RBX, unique_BFC00:1)
RBX = INT_OR(unique_BFB00:8, unique_BFD00:8)
unique_5AB00:1 = INT_EQUAL(unique_BFA00:1, 0x0:1)
unique_5AC00:1 = INT_SLESS(RBX, 0x0:8)
unique_0:1 = COPY(unique_5AB00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5AB00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5AC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5AD00:1 = INT_EQUAL(unique_BFA00:1, 0x1:1)
unique_5AE00:8 = INT_LEFT(RBX, 0x1:4)
unique_5AF00:1 = INT_SLESS(unique_5AE00:8, 0x0:8)
unique_5B000:1 = INT_XOR(CF, unique_5AF00:1)
unique_0:1 = COPY(unique_5AD00:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B000:1)
unique_200:1 = BOOL_NEGATE(unique_5AD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
```

### `0x1400054A0` `MOV ECX,0x40`

```text
RCX = COPY(0x40:8)
```

### `0x1400054A5` `SUB ECX,EAX`

```text
CF = INT_LESS(ECX, EAX)
OF = INT_SBORROW(ECX, EAX)
ECX = INT_SUB(ECX, EAX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400054A7` `ROR RDI,CL`

```text
unique_BFA00:1 = INT_AND(CL, 0x3F:1)
unique_BFB00:8 = INT_RIGHT(RDI, unique_BFA00:1)
unique_BFC00:1 = INT_SUB(0x40:1, unique_BFA00:1)
unique_BFD00:8 = INT_LEFT(RDI, unique_BFC00:1)
RDI = INT_OR(unique_BFB00:8, unique_BFD00:8)
unique_5AB00:1 = INT_EQUAL(unique_BFA00:1, 0x0:1)
unique_5AC00:1 = INT_SLESS(RDI, 0x0:8)
unique_0:1 = COPY(unique_5AB00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5AB00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5AC00:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5AD00:1 = INT_EQUAL(unique_BFA00:1, 0x1:1)
unique_5AE00:8 = INT_LEFT(RDI, 0x1:4)
unique_5AF00:1 = INT_SLESS(unique_5AE00:8, 0x0:8)
unique_5B000:1 = INT_XOR(CF, unique_5AF00:1)
unique_0:1 = COPY(unique_5AD00:1)
unique_100:1 = INT_MULT(unique_0:1, unique_5B000:1)
unique_200:1 = BOOL_NEGATE(unique_5AD00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, OF)
OF = INT_OR(unique_100:1, unique_400:1)
```

### `0x1400054AA` `XOR RDI,RDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RDI = INT_XOR(RDI, RDX)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400054AD` `MOV qword ptr [0x140019eb0],RDI`

```text
ram[0x140019EB0]:8 = COPY(RDI)
```

### `0x1400054B4` `XOR ECX,ECX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_XOR(ECX, ECX)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x1400054B6` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x1400054BB:8)
CALL(ram[0x140003B90]:8)
```

### `0x1400054BB` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x1400054BE` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400054C3` `ADD RSP,0x20`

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

### `0x1400054C7` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400054C8` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | `PdbFunctionType_7188` |

## Decompiled C

```c
#include "functions/FUN_140005470/FUN_140005470.h"
#include "types/builtins.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"
#include "globals/data/_global/default.h"
#include "globals/data/acrt/default.h"


::PdbFunctionType_5863 __cdecl _set_new_handler(::PdbFunctionType_5863 param_1)

{
  uint1 uVar1;
  uint8 uVar2;
  uint1 uVar3;

  acrt::lock(::acrt::lock_id::__acrt_heap_lock);
  uVar1 = (uint1)recode_global___security_cookie & 0x3f;
  uVar2 = recode_global___security_cookie ^ acrt::new_handler;
  uVar3 = 0x40 - uVar1 & 0x3f;
  acrt::new_handler = ((uint8)param_1 >> uVar3 | (int8)param_1 << 0x40 - uVar3) ^ recode_global___security_cookie;
  acrt::unlock(::acrt::lock_id::__acrt_heap_lock);
  return (PdbFunctionType_5863*)(uVar2 >> uVar1 | uVar2 << 0x40 - uVar1);
}
```
