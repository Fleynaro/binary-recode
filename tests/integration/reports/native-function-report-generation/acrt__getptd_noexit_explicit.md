# Function `acrt::getptd_noexit_explicit` at `0x140003018`

## Function information

- **Entry address:** `0x140003018`
- **Name:** `acrt::getptd_noexit_explicit`
- **Namespace:** `acrt`
- **Signature:** `::acrt::ptd* __cdecl getptd_noexit_explicit(::crt::scoped_get_last_error_reset* param_1, uint8 param_2)`
- **Body ranges:** `0x140003018-0x140003072`
- **Body address count:** `91`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [internal_get_ptd_head_slow.md](internal_get_ptd_head_slow.md) — `internal_get_ptd_head_slow` at `0x140002E08`
- [acrt__FlsGetValue.md](acrt__FlsGetValue.md) — `FlsGetValue` at `0x140003DBC`

### Calling functions

- [crt__cached_ptd_host__get_raw_ptd.md](crt__cached_ptd_host__get_raw_ptd.md) — `get_raw_ptd` at `0x140002658`
- [crt__cached_ptd_host__get_raw_ptd_noexit.md](crt__cached_ptd_host__get_raw_ptd_noexit.md) — `get_raw_ptd_noexit` at `0x1400026C0`

</details>

## Low p-code

- **Original instructions:** `27`
- **P-code instructions (operations):** `122`

<details>
<summary>Expand low p-code</summary>

### `0x140003018` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000301A` `SUB RSP,0x30`

```text
CF = INT_LESS(RSP, 0x30:8)
OF = INT_SBORROW(RSP, 0x30:8)
RSP = INT_SUB(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000301E` `MOV qword ptr [RSP + 0x20],-0x2`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(0xFFFFFFFFFFFFFFFE:8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140003027` `MOV qword ptr [RSP + 0x40],RBX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000302C` `MOV RDI,RDX`

```text
RDI = COPY(RDX)
```

### `0x14000302F` `XOR EBX,EBX`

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

### `0x140003031` `MOV ECX,dword ptr [0x14001906c]`

```text
ECX = COPY(ram[0x14001906C]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140003037` `CMP ECX,-0x1`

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

### `0x14000303A` `JNZ 0x140003040`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140003040]:8, unique_24F00:1)
```

### `0x14000303C` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x14000303E` `JMP 0x140003046`

```text
BRANCH(ram[0x140003046]:8)
```

### `0x140003040` `CALL 0x140003dbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003045:8)
CALL(ram[0x140003DBC]:8)
```

### `0x140003045` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140003046` `CMP RAX,-0x1`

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

### `0x14000304A` `JZ 0x140003065`

```text
CBRANCH(ram[0x140003065]:8, ZF)
```

### `0x14000304C` `TEST RAX,RAX`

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

### `0x14000304F` `JNZ 0x14000305b`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000305B]:8, unique_24F00:1)
```

### `0x140003051` `CALL 0x140002e08`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140003056:8)
CALL(ram[0x140002E08]:8)
```

### `0x140003056` `TEST RAX,RAX`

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

### `0x140003059` `JZ 0x140003065`

```text
CBRANCH(ram[0x140003065]:8, ZF)
```

### `0x14000305B` `IMUL RBX,RDI,0x3c8`

```text
unique_95600:16 = INT_SEXT(RDI)
unique_95700:16 = INT_SEXT(0x3C8:4)
unique_95900:16 = INT_MULT(unique_95600:16, unique_95700:16)
unique_95A00:8 = INT_SEXT(0x3C8:4)
RBX = INT_MULT(RDI, unique_95A00:8)
unique_95D00:8 = SUBPIECE(unique_95900:16, 0x8:4)
unique_5A200:16 = INT_SEXT(RBX)
CF = INT_NOTEQUAL(unique_5A200:16, unique_95900:16)
OF = COPY(CF)
```

### `0x140003062` `ADD RBX,RAX`

```text
CF = INT_CARRY(RBX, RAX)
OF = INT_SCARRY(RBX, RAX)
RBX = INT_ADD(RBX, RAX)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003065` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x140003068` `MOV RBX,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000306D` `ADD RSP,0x30`

```text
CF = INT_CARRY(RSP, 0x30:8)
OF = INT_SCARRY(RSP, 0x30:8)
RSP = INT_ADD(RSP, 0x30:8)
SF = INT_SLESS(RSP, 0x0:8)
ZF = INT_EQUAL(RSP, 0x0:8)
unique_58300:8 = INT_AND(RSP, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140003071` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140003072` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_4392` |
| Return type | `PdbFunctionType_4508` |
| Parameter `param_2` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140003018/FUN_140003018.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_140002E08/FUN_140002E08.h"
#include "functions/FUN_140003DBC/FUN_140003DBC.h"
#include "globals/data/acrt/default.h"

namespace acrt {

::acrt::ptd* __cdecl getptd_noexit_explicit(::crt::scoped_get_last_error_reset* param_1, uint8 param_2)

{
  acrt::ptd* paVar1;
  acrt::ptd* paVar2;

  paVar2 = 0;
  if (flsindex == 0xffffffff) {
    paVar1 = 0;
  }
  else {
    paVar1 = static_cast<acrt::ptd*>(acrt::FlsGetValue(flsindex));
  }
  if ((paVar1 != (acrt::ptd*)0xffffffffffffffff) &&
     ((paVar1 != 0 || (paVar1 = internal_get_ptd_head_slow(), paVar1 != 0)))) {
    paVar2 = paVar1 + param_2;
  }
  return paVar2;
}
} // namespace acrt
```
