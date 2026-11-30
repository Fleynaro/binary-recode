# Function `acrt::getptd_noexit` at `0x140002F88`

## Function information

- **Entry address:** `0x140002F88`
- **Name:** `acrt::getptd_noexit`
- **Namespace:** `acrt`
- **Signature:** `::acrt::ptd* __cdecl getptd_noexit(void)`
- **Body ranges:** `0x140002F88-0x140003017`
- **Body address count:** `144`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `4`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [internal_get_ptd_head_slow.md](internal_get_ptd_head_slow.md) — `internal_get_ptd_head_slow` at `0x140002E08`
- [acrt__FlsGetValue.md](acrt__FlsGetValue.md) — `FlsGetValue` at `0x140003DBC`
- [acrt__FlsGetValue2.md](acrt__FlsGetValue2.md) — `FlsGetValue2` at `0x140003DC4`

### Calling functions

- [__doserrno.md](__doserrno.md) — `__doserrno` at `0x140002B98`
- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`
- [acrt__getptd.md](acrt__getptd.md) — `acrt::getptd` at `0x140002F28`
- [raise.md](raise.md) — `raise` at `0x14000348C`

</details>

## Low p-code

- **Original instructions:** `43`
- **P-code instructions (operations):** `163`

<details>
<summary>Expand low p-code</summary>

### `0x140002F88` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140002F8A` `SUB RSP,0x30`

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

### `0x140002F8E` `MOV qword ptr [RSP + 0x20],-0x2`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D500:8 = COPY(0xFFFFFFFFFFFFFFFE:8)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002F97` `MOV qword ptr [RSP + 0x40],RBX`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140002F9C` `XOR EDI,EDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDI = INT_XOR(EDI, EDI)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002F9E` `CMP byte ptr [0x140019ae8],DIL`

```text
unique_79100:1 = COPY(ram[0x140019AE8]:1)
CF = INT_LESS(unique_79100:1, DIL)
OF = INT_SBORROW(unique_79100:1, DIL)
unique_79300:1 = INT_SUB(unique_79100:1, DIL)
SF = INT_SLESS(unique_79300:1, 0x0:1)
ZF = INT_EQUAL(unique_79300:1, 0x0:1)
unique_58300:1 = INT_AND(unique_79300:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140002FA5` `JZ 0x140002fd1`

```text
CBRANCH(ram[0x140002FD1]:8, ZF)
```

### `0x140002FA7` `MOV ECX,dword ptr [0x14001906c]`

```text
ECX = COPY(ram[0x14001906C]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002FAD` `CMP ECX,-0x1`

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

### `0x140002FB0` `JNZ 0x140002fb6`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002FB6]:8, unique_24F00:1)
```

### `0x140002FB2` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x140002FB4` `JMP 0x140002fbc`

```text
BRANCH(ram[0x140002FBC]:8)
```

### `0x140002FB6` `CALL 0x140003dc4`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002FBB:8)
CALL(ram[0x140003DC4]:8)
```

### `0x140002FBB` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140002FBC` `CMP RAX,-0x1`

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

### `0x140002FC0` `JZ 0x14000300a`

```text
CBRANCH(ram[0x14000300A]:8, ZF)
```

### `0x140002FC2` `TEST RAX,RAX`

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

### `0x140002FC5` `JNZ 0x140002fcc`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002FCC]:8, unique_24F00:1)
```

### `0x140002FC7` `CALL 0x140002e08`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002FCC:8)
CALL(ram[0x140002E08]:8)
```

### `0x140002FCC` `MOV RDI,RAX`

```text
RDI = COPY(RAX)
```

### `0x140002FCF` `JMP 0x14000300a`

```text
BRANCH(ram[0x14000300A]:8)
```

### `0x140002FD1` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002FD7:8)
CALLIND(unique_75000:8)
```

### `0x140002FD7` `MOV EBX,EAX`

```text
EBX = COPY(EAX)
RBX = INT_ZEXT(EBX)
```

### `0x140002FD9` `MOV ECX,dword ptr [0x14001906c]`

```text
ECX = COPY(ram[0x14001906C]:4)
RCX = INT_ZEXT(ECX)
```

### `0x140002FDF` `CMP ECX,-0x1`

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

### `0x140002FE2` `JNZ 0x140002fe9`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002FE9]:8, unique_24F00:1)
```

### `0x140002FE4` `MOV RAX,RDI`

```text
RAX = COPY(RDI)
```

### `0x140002FE7` `JMP 0x140002fef`

```text
BRANCH(ram[0x140002FEF]:8)
```

### `0x140002FE9` `CALL 0x140003dbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002FEE:8)
CALL(ram[0x140003DBC]:8)
```

### `0x140002FEE` `NOP`

```text
<instruction has no p-code operations>
```

### `0x140002FEF` `CMP RAX,-0x1`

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

### `0x140002FF3` `JZ 0x140003002`

```text
CBRANCH(ram[0x140003002]:8, ZF)
```

### `0x140002FF5` `TEST RAX,RAX`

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

### `0x140002FF8` `JNZ 0x140002fff`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x140002FFF]:8, unique_24F00:1)
```

### `0x140002FFA` `CALL 0x140002e08`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140002FFF:8)
CALL(ram[0x140002E08]:8)
```

### `0x140002FFF` `MOV RDI,RAX`

```text
RDI = COPY(RAX)
```

### `0x140003002` `MOV ECX,EBX`

```text
ECX = COPY(EBX)
RCX = INT_ZEXT(ECX)
```

### `0x140003004` `CALL qword ptr [0x14000e070]`

```text
unique_75000:8 = COPY(ram[0x14000E070]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000300A:8)
CALLIND(unique_75000:8)
```

### `0x14000300A` `MOV RAX,RDI`

```text
RAX = COPY(RDI)
```

### `0x14000300D` `MOV RBX,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140003012` `ADD RSP,0x30`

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

### `0x140003016` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140003017` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Return type | `PdbFunctionType_4508` |

## Decompiled C

```c
#include "functions/FUN_140002F88/FUN_140002F88.h"
#include "types/builtins.h"
#include "types/pdb/acrt/acrt.h"
#include "functions/FUN_140002E08/FUN_140002E08.h"
#include "functions/FUN_140003DBC/FUN_140003DBC.h"
#include "functions/FUN_140003DC4/FUN_140003DC4.h"
#include "globals/data/acrt/default.h"

namespace acrt {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

::acrt::ptd* __cdecl getptd_noexit(void)

{
  undefined4 xVar1;
  acrt::ptd* paVar2;
  acrt::ptd* paVar3;

  paVar3 = 0;
  if (___acrt_use_tls2_apis_3_NA) {
    if (flsindex == 0xffffffff) {
      paVar2 = 0;
    }
    else {
      paVar2 = static_cast<acrt::ptd*>(acrt::FlsGetValue2(flsindex));
    }
    if (paVar2 != (acrt::ptd*)0xffffffffffffffff) {
      if (paVar2 == 0) {
        paVar2 = internal_get_ptd_head_slow();
      }
      paVar3 = paVar2;
    }
  }
  else {
    xVar1 = __imp_GetLastError();
    if (flsindex == 0xffffffff) {
      paVar2 = 0;
    }
    else {
      paVar2 = static_cast<acrt::ptd*>(acrt::FlsGetValue(flsindex));
    }
    if (paVar2 != (acrt::ptd*)0xffffffffffffffff) {
      if (paVar2 == 0) {
        paVar2 = internal_get_ptd_head_slow();
      }
      paVar3 = paVar2;
    }
    __imp_SetLastError(xVar1);
  }
  return paVar3;
}
} // namespace acrt
```
