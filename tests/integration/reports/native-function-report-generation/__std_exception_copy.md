# Function `__std_exception_copy` at `0x14000AF48`

## Function information

- **Entry address:** `0x14000AF48`
- **Name:** `__std_exception_copy`
- **Namespace:** `Global`
- **Signature:** `void_t __cdecl __std_exception_copy(::__std_exception_data* param_1, ::__std_exception_data* param_2)`
- **Body ranges:** `0x14000AF48-0x14000AFD4`
- **Body address count:** `141`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `3`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [free.md](free.md) — `free` at `0x140002650`
- [malloc.md](malloc.md) — `malloc` at `0x14000B430`
- [strcpy_s.md](strcpy_s.md) — `strcpy_s` at `0x14000B440`

### Calling functions

- [std__bad__exception__exception__140009B30.md](std__bad__exception__exception__140009B30.md) — `exception` at `0x140009B30`
- [std__exception__exception.md](std__exception__exception.md) — `exception` at `0x140009B8C`

</details>

## Low p-code

- **Original instructions:** `41`
- **P-code instructions (operations):** `157`

<details>
<summary>Expand low p-code</summary>

### `0x14000AF48` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AF4D` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AF52` `MOV qword ptr [RSP + 0x18],RDI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RDI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000AF57` `PUSH R14`

```text
unique_4F900:8 = COPY(R14)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000AF59` `SUB RSP,0x20`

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

### `0x14000AF5D` `CMP byte ptr [RCX + 0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RCX, 0x8:8)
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

### `0x14000AF61` `MOV R14,RDX`

```text
R14 = COPY(RDX)
```

### `0x14000AF64` `MOV RSI,RCX`

```text
RSI = COPY(RCX)
```

### `0x14000AF67` `JZ 0x14000afb5`

```text
CBRANCH(ram[0x14000AFB5]:8, ZF)
```

### `0x14000AF69` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x14000AF6C` `TEST RAX,RAX`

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

### `0x14000AF6F` `JZ 0x14000afb5`

```text
CBRANCH(ram[0x14000AFB5]:8, ZF)
```

### `0x14000AF71` `OR RDI,-0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
RDI = INT_OR(RDI, 0xFFFFFFFFFFFFFFFF:8)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AF75` `INC RDI`

```text
OF = INT_SCARRY(RDI, 0x1:8)
RDI = INT_ADD(RDI, 0x1:8)
SF = INT_SLESS(RDI, 0x0:8)
ZF = INT_EQUAL(RDI, 0x0:8)
unique_58300:8 = INT_AND(RDI, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000AF78` `CMP byte ptr [RAX + RDI*0x1],0x0`

```text
unique_9300:8 = INT_MULT(RDI, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
unique_23B00:1 = LOAD(ram, unique_9500:8)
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

### `0x14000AF7C` `JNZ 0x14000af75`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000AF75]:8, unique_24F00:1)
```

### `0x14000AF7E` `LEA RCX,[RDI + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x1:8)
RCX = COPY(unique_8F00:8)
```

### `0x14000AF82` `CALL 0x14000b430`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AF87:8)
CALL(ram[0x14000B430]:8)
```

### `0x14000AF87` `MOV RBX,RAX`

```text
RBX = COPY(RAX)
```

### `0x14000AF8A` `TEST RAX,RAX`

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

### `0x14000AF8D` `JZ 0x14000afab`

```text
CBRANCH(ram[0x14000AFAB]:8, ZF)
```

### `0x14000AF8F` `MOV R8,qword ptr [RSI]`

```text
unique_23E00:8 = LOAD(ram, RSI)
R8 = COPY(unique_23E00:8)
```

### `0x14000AF92` `LEA RDX,[RDI + 0x1]`

```text
unique_8F00:8 = INT_ADD(RDI, 0x1:8)
RDX = COPY(unique_8F00:8)
```

### `0x14000AF96` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x14000AF99` `CALL 0x14000b440`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AF9E:8)
CALL(ram[0x14000B440]:8)
```

### `0x14000AF9E` `MOV RAX,RBX`

```text
RAX = COPY(RBX)
```

### `0x14000AFA1` `MOV byte ptr [R14 + 0x8],0x1`

```text
unique_8F00:8 = INT_ADD(R14, 0x8:8)
unique_D200:1 = COPY(0x1:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000AFA6` `MOV qword ptr [R14],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, R14, unique_D500:8)
```

### `0x14000AFA9` `XOR EBX,EBX`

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

### `0x14000AFAB` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000AFAE` `CALL 0x140002650`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000AFB3:8)
CALL(ram[0x140002650]:8)
```

### `0x14000AFB3` `JMP 0x14000afbf`

```text
BRANCH(ram[0x14000AFBF]:8)
```

### `0x14000AFB5` `MOV RAX,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
RAX = COPY(unique_23E00:8)
```

### `0x14000AFB8` `MOV qword ptr [RDX],RAX`

```text
unique_D500:8 = COPY(RAX)
STORE(ram, RDX, unique_D500:8)
```

### `0x14000AFBB` `MOV byte ptr [RDX + 0x8],0x0`

```text
unique_8F00:8 = INT_ADD(RDX, 0x8:8)
unique_D200:1 = COPY(0x0:1)
STORE(ram, unique_8F00:8, unique_D200:1)
```

### `0x14000AFBF` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000AFC4` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000AFC9` `MOV RDI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RDI = COPY(unique_23E00:8)
```

### `0x14000AFCE` `ADD RSP,0x20`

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

### `0x14000AFD2` `POP R14`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
R14 = COPY(unique_A7200:8)
```

### `0x14000AFD4` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1` | `PdbFunctionType_9244` |
| Parameter `param_2` | `PdbFunctionType_9246` |
| Return type | [`void_t`](types/void_t.md) |

## Decompiled C

```c
#include "functions/FUN_14000AF48/FUN_14000AF48.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "functions/FUN_140002650/FUN_140002650.h"
#include "functions/FUN_14000B430/FUN_14000B430.h"
#include "functions/FUN_14000B440/FUN_14000B440.h"


void_t __cdecl __std_exception_copy(::__std_exception_data* param_1, ::__std_exception_data* param_2)

{
  int1* piVar1;
  int8 iVar2;
  int8 iVar3;

  if ((param_1->_DoFree == false) || (param_1->_What == 0)) {
    param_2->_What = param_1->_What;
    param_2->_DoFree = false;
  }
  else {
    iVar3 = -1;
    do {
      iVar2 = iVar3;
      iVar3 = iVar2 + 1;
    } while (param_1->_What[iVar2 + 1] != 0);
    piVar1 = static_cast<int1*>(malloc(iVar2 + 2));
    if (piVar1 != 0) {
      strcpy_s(piVar1,iVar2 + 2,param_1->_What);
      param_2->_DoFree = true;
      param_2->_What = piVar1;
    }
    free(static_cast<void_t*>(nullptr));
  }
  return;
}
```
