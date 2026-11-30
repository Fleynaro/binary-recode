# Function `__DestructExceptionObjectfilt0` at `0x14000DB40`

## Function information

- **Entry address:** `0x14000DB40`
- **Name:** `__DestructExceptionObjectfilt0`
- **Namespace:** `Global`
- **Signature:** `::undefined4 __DestructExceptionObjectfilt0(::undefined8 param_1, int8 param_2)`
- **Body ranges:** `0x14000DB40-0x14000DBC2, 0x14000DBC4-0x14000DBD4`
- **Body address count:** `148`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `unknown`

## Call relationships

- **Called functions:** `2`
- **Calling functions:** `0`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [terminate.md](terminate.md) — `terminate` at `0x140005350`
- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`

### Calling functions

- None

</details>

## Low p-code

- **Original instructions:** `40`
- **P-code instructions (operations):** `176`

<details>
<summary>Expand low p-code</summary>

### `0x14000DB40` `PUSH RBX`

```text
unique_4F900:8 = COPY(RBX)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DB42` `PUSH RBP`

```text
unique_4F900:8 = COPY(RBP)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000DB43` `SUB RSP,0x28`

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

### `0x14000DB47` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000DB4A` `MOV qword ptr [RBP + 0x38],RCX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x38:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DB4E` `MOV qword ptr [RBP + 0x30],RCX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x30:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DB52` `CMP byte ptr [RBP + 0x58],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0x58:8)
unique_23B00:1 = LOAD(ram, unique_8F00:8)
unique_77C00:1 = COPY(unique_23B00:1)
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

### `0x14000DB56` `JZ 0x14000dbc4`

```text
CBRANCH(ram[0x14000DBC4]:8, ZF)
```

### `0x14000DB58` `MOV RAX,qword ptr [RBP + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000DB5C` `MOV RCX,qword ptr [RAX]`

```text
unique_23E00:8 = LOAD(ram, RAX)
RCX = COPY(unique_23E00:8)
```

### `0x14000DB5F` `MOV qword ptr [RBP + 0x28],RCX`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DB63` `MOV RAX,qword ptr [RBP + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000DB67` `CMP dword ptr [RAX],0xe06d7363`

```text
unique_23D00:4 = LOAD(ram, RAX)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0xE06D7363:4)
OF = INT_SBORROW(unique_78200:4, 0xE06D7363:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0xE06D7363:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DB6D` `JNZ 0x14000dbc4`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000DBC4]:8, unique_24F00:1)
```

### `0x14000DB6F` `MOV RAX,qword ptr [RBP + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000DB73` `CMP dword ptr [RAX + 0x18],0x4`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78B00:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78B00:4, 0x4:4)
OF = INT_SBORROW(unique_78B00:4, 0x4:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x4:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DB77` `JNZ 0x14000dbc4`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000DBC4]:8, unique_24F00:1)
```

### `0x14000DB79` `MOV RAX,qword ptr [RBP + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000DB7D` `CMP dword ptr [RAX + 0x20],0x19930520`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0x19930520:4)
OF = INT_SBORROW(unique_78200:4, 0x19930520:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x19930520:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DB84` `JZ 0x14000dba0`

```text
CBRANCH(ram[0x14000DBA0]:8, ZF)
```

### `0x14000DB86` `MOV RAX,qword ptr [RBP + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000DB8A` `CMP dword ptr [RAX + 0x20],0x19930521`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0x19930521:4)
OF = INT_SBORROW(unique_78200:4, 0x19930521:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x19930521:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DB91` `JZ 0x14000dba0`

```text
CBRANCH(ram[0x14000DBA0]:8, ZF)
```

### `0x14000DB93` `MOV RAX,qword ptr [RBP + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000DB97` `CMP dword ptr [RAX + 0x20],0x19930522`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
unique_78200:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_78200:4, 0x19930522:4)
OF = INT_SBORROW(unique_78200:4, 0x19930522:4)
unique_78400:4 = INT_SUB(unique_78200:4, 0x19930522:4)
SF = INT_SLESS(unique_78400:4, 0x0:4)
ZF = INT_EQUAL(unique_78400:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000DB9E` `JNZ 0x14000dbc4`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000DBC4]:8, unique_24F00:1)
```

### `0x14000DBA0` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DBA5:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DBA5` `MOV RCX,qword ptr [RBP + 0x28]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RCX = COPY(unique_23E00:8)
```

### `0x14000DBA9` `MOV qword ptr [RAX + 0x20],RCX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x20:8)
unique_D500:8 = COPY(RCX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DBAD` `MOV RAX,qword ptr [RBP + 0x30]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000DBB1` `MOV RBX,qword ptr [RAX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000DBB5` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DBBA:8)
CALL(ram[0x140007938]:8)
```

### `0x14000DBBA` `MOV qword ptr [RAX + 0x28],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x28:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000DBBE` `CALL 0x140005350`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000DBC3:8)
CALL(ram[0x140005350]:8)
```

### `0x14000DBC4` `MOV dword ptr [RBP + 0x20],0x0`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
unique_D400:4 = COPY(0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000DBCB` `MOV EAX,dword ptr [RBP + 0x20]`

```text
unique_8F00:8 = INT_ADD(RBP, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000DBCE` `ADD RSP,0x28`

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

### `0x14000DBD2` `POP RBP`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBP = COPY(unique_A7200:8)
```

### `0x14000DBD3` `POP RBX`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RBX = COPY(unique_A7200:8)
```

### `0x14000DBD4` `RET`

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
#include "functions/FUN_14000DB40/FUN_14000DB40.h"
#include "types/builtins.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140005350/FUN_140005350.h"
#include "functions/FUN_140007938/FUN_140007938.h"


::undefined4 __DestructExceptionObjectfilt0(::undefined8 param_1, int8 param_2)

{
  vcrt::ptd* pvVar1;
  void_t* pvVar2;

  *(undefined8 *)(param_2 + 0x38) = param_1;
  *(undefined8 *)(param_2 + 0x30) = param_1;
  if ((((*(char *)(param_2 + 0x58) != '\0') &&
       (*(undefined8 *)(param_2 + 0x28) = **(undefined8 **)(param_2 + 0x30),
       **(int4 **)(param_2 + 0x28) == -0x1f928c9d)) &&
      (*(int4 *)(*(int8 *)(param_2 + 0x28) + 0x18) == 4)) &&
     (((*(int4 *)(*(int8 *)(param_2 + 0x28) + 0x20) == 0x19930520 ||
       (*(int4 *)(*(int8 *)(param_2 + 0x28) + 0x20) == 0x19930521)) ||
      (*(int4 *)(*(int8 *)(param_2 + 0x28) + 0x20) == 0x19930522)))) {
    pvVar1 = vcrt::getptd();
    pvVar1->_curexception = *(void_t* *)(param_2 + 0x28);
    pvVar2 = *(void_t* *)(*(int8 *)(param_2 + 0x30) + 8);
    pvVar1 = vcrt::getptd();
    pvVar1->_curcontext = pvVar2;
                    /* WARNING: Subroutine does not return */
    terminate();
  }
  *(undefined4 *)(param_2 + 0x20) = 0;
  return *(undefined4 *)(param_2 + 0x20);
}
```
