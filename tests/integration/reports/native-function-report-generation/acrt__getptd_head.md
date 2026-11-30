# Function `acrt::getptd_head` at `0x140002F44`

## Function information

- **Entry address:** `0x140002F44`
- **Name:** `acrt::getptd_head`
- **Namespace:** `acrt`
- **Signature:** `::acrt::ptd* __cdecl getptd_head(void)`
- **Body ranges:** `0x140002F44-0x140002F84`
- **Body address count:** `65`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [abort.md](abort.md) — `abort` at `0x140002C58`
- [internal_get_ptd_head_slow.md](internal_get_ptd_head_slow.md) — `internal_get_ptd_head_slow` at `0x140002E08`
- [acrt__FlsGetValue.md](acrt__FlsGetValue.md) — `FlsGetValue` at `0x140003DBC`

### Calling functions

- [acrt__initialize_multibyte.md](acrt__initialize_multibyte.md) — `initialize_multibyte` at `0x1400047DC`

</details>

## Low p-code

- **Original instructions:** `19`
- **P-code instructions (operations):** `90`

<details>
<summary>Expand low p-code</summary>

### `0x140002F44` `SUB RSP,0x38`

```text
CF = INT_LESS(RSP, 0x38:8)
OF = INT_SBORROW(RSP, 0x38:8)
RSP = INT_SUB(RSP, 0x38:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002F48` `MOV qword ptr [RSP + 0x20],-0x2`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(0xFFFFFFFFFFFFFFFE:8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002F51` `MOV ECX,dword ptr [0x14001906c]`

```text
ECX = COPY(ram[0x14001906C]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002F57` `CMP ECX,-0x1`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0xFFFFFFFF:4)
OF = INT_SBORROW(unique_78B00:4, 0xFFFFFFFF:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0xFFFFFFFF:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002F5A` `JNZ 0x140002f60`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002F60]:8, unique_24F00:1)
```

### `0x140002F5C` `XOR EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_XOR(EAX, EAX)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002F5E` `JMP 0x140002f66`

```text
BRANCH(ram[0x140002F66]:8)
```

### `0x140002F60` `CALL 0x140003dbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002F65:8)
CALL(ram[0x140003DBC]:8)
```

### `0x140002F65` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140002F66` `CMP RAX,-0x1`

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

### `0x140002F6A` `JZ 0x140002f80`

```text
CBRANCH(ram[0x140002F80]:8, ZF)
```

### `0x140002F6C` `TEST RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002F6F` `JNZ 0x140002f7b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002F7B]:8, unique_24F00:1)
```

### `0x140002F71` `CALL 0x140002e08`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002F76:8)
CALL(ram[0x140002E08]:8)
```

### `0x140002F76` `TEST RAX,RAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RAX, RAX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002F79` `JZ 0x140002f80`

```text
CBRANCH(ram[0x140002F80]:8, ZF)
```

### `0x140002F7B` `ADD RSP,0x38`

```text
CF = INT_CARRY(RSP, 0x38:8)
OF = INT_SCARRY(RSP, 0x38:8)
RSP = INT_ADD(RSP, 0x38:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002F7F` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140002F80` `CALL 0x140002c58`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002F85:8)
CALL(ram[0x140002C58]:8)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbFunctionType_4508` |

## Decompiled C

```c
#include "functions/FUN_140002F44/FUN_140002F44.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "functions/FUN_140002C58/FUN_140002C58.h"
#include "functions/FUN_140002E08/FUN_140002E08.h"
#include "functions/FUN_140003DBC/FUN_140003DBC.h"
#include "globals/data/acrt/default.h"

namespace acrt {

::acrt::ptd* __cdecl getptd_head(void)

{
  acrt::ptd* paVar1;

  if (flsindex == 0xffffffff) {
    paVar1 = 0;
  }
  else {
    paVar1 = static_cast<acrt::ptd*>(acrt::FlsGetValue(flsindex));
  }
  if ((paVar1 == (acrt::ptd*)0xffffffffffffffff) ||
     ((paVar1 == 0 && (paVar1 = internal_get_ptd_head_slow(), paVar1 == 0)))) {
                    /* WARNING: Subroutine does not return */
    abort();
  }
  return paVar1;
}
} // namespace acrt
```
