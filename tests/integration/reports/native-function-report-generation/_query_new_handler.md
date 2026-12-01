# Function `_query_new_handler` at `0x140005430`

## Function information

- **Entry address:** `0x140005430`
- **Name:** `_query_new_handler`
- **Namespace:** `Global`
- **Signature:** `::PdbFunctionType_5863 __cdecl _query_new_handler(void)`
- **Body ranges:** `0x140005430-0x140005466`
- **Body address count:** `55`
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

- [_callnewh.md](_callnewh.md) — `_callnewh` at `0x1400053E0`

</details>

## Low p-code

- **Original instructions:** `17`
- **P-code instructions (operations):** `101`

<details>
<summary>Expand low p-code</summary>

### `0x140005430` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005432` `SUB RSP,0x20`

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

### `0x140005436` `XOR ECX,ECX`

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

### `0x140005438` `CALL 0x140003b74`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000543D:8)
CALL(ram[0x140003B74]:8)
```

### `0x14000543D` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000543E` `MOV RAX,qword ptr [0x1400197e0]`

```text
RAX = COPY(ram[0x1400197E0]:8)
```

### `0x140005445` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x140005447` `AND ECX,0x3f`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
ECX = INT_AND(ECX, 0x3F:4)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000544A` `MOV RBX,qword ptr [0x140019eb0]`

```text
RBX = COPY(ram[0x140019EB0]:8)
```

### `0x140005451` `XOR RBX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RBX = INT_XOR(RBX, RAX)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005454` `ROR RBX,CL`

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

### `0x140005457` `XOR ECX,ECX`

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

### `0x140005459` `CALL 0x140003b90`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000545E:8)
CALL(ram[0x140003B90]:8)
```

### `0x14000545E` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140005461` `ADD RSP,0x20`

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

### `0x140005465` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x140005466` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbFunctionType_7188` |

## Decompiled C

```c
#include "functions/FUN_140005430/FUN_140005430.h"
#include "types/builtins.h"
#include "functions/FUN_140003B74/FUN_140003B74.h"
#include "functions/FUN_140003B90/FUN_140003B90.h"
#include "globals/data/_global/default.h"
#include "globals/data/acrt/default.h"


::PdbFunctionType_5863 __cdecl _query_new_handler(void)

{
  uint1 uVar1;
  uint8 uVar2;

  acrt::lock(::acrt::lock_id::__acrt_heap_lock);
  uVar1 = (uint1)recode_global___security_cookie & 0x3f;
  uVar2 = acrt::new_handler ^ recode_global___security_cookie;
  acrt::unlock(::acrt::lock_id::__acrt_heap_lock);
  return (PdbFunctionType_5863*)(uVar2 >> uVar1 | uVar2 << 0x40 - uVar1);
}
```
