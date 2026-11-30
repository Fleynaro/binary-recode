# Function `_recalloc_base` at `0x140005AA0`

## Function information

- **Entry address:** `0x140005AA0`
- **Name:** `_recalloc_base`
- **Namespace:** `Global`
- **Signature:** `void_t* __cdecl _recalloc_base(void_t* param_1, uint8 param_2, uint8 param_3)`
- **Body ranges:** `0x140005AA0-0x140005B34`
- **Body address count:** `149`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `4`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [_errno.md](_errno.md) — `_errno` at `0x140002BBC`
- [_msize_base.md](_msize_base.md) — `_msize_base` at `0x140005C50`
- [_realloc_base.md](_realloc_base.md) — `_realloc_base` at `0x140005CA0`
- [memset.md](memset.md) — `memset` at `0x140006AA0`

### Calling functions

- [_recalloc.md](_recalloc.md) — `_recalloc` at `0x140005B40`

</details>

## Low p-code

- **Original instructions:** `46`
- **P-code instructions (operations):** `196`

<details>
<summary>Expand low p-code</summary>

### `0x140005AA0` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005AA5` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005AAA` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140005AAF` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x140005AB0` `SUB RSP,0x20`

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

### `0x140005AB4` `MOV RBP,R8`

```text
RBP = COPY(R8)
```

### `0x140005AB7` `MOV RBX,RDX`

```text
RBX = COPY(RDX)
```

### `0x140005ABA` `MOV RSI,RCX`

```text
RSI = COPY(RCX)
```

### `0x140005ABD` `TEST RDX,RDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RDX, RDX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005AC0` `JZ 0x140005adf`

```text
CBRANCH(ram[0x140005ADF]:8, ZF)
```

### `0x140005AC2` `XOR EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_XOR(EDX, EDX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005AC4` `LEA RAX,[RDX + -0x20]`

```text
unique_8F00:8 = INT_ADD(RDX, 0xFFFFFFFFFFFFFFE0:8)
RAX = COPY(unique_8F00:8)
```

### `0x140005AC8` `DIV RBX`

```text
unique_83F00:16 = INT_ZEXT(RBX)
unique_84000:16 = INT_ZEXT(RDX)
unique_84100:16 = INT_LEFT(unique_84000:16, 0x40:4)
unique_84200:16 = INT_ZEXT(RAX)
unique_84400:16 = INT_OR(unique_84100:16, unique_84200:16)
unique_84600:16 = INT_DIV(unique_84400:16, unique_83F00:16)
RAX = SUBPIECE(unique_84600:16, 0x0:4)
unique_84900:16 = INT_REM(unique_84400:16, unique_83F00:16)
RDX = SUBPIECE(unique_84900:16, 0x0:4)
```

### `0x140005ACB` `CMP RAX,R8`

```text
unique_7A900:8 = COPY(R8)
CF = INT_LESS(RAX, unique_7A900:8)
OF = INT_SBORROW(RAX, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RAX, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005ACE` `JNC 0x140005adf`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140005ADF]:8, unique_24D00:1)
```

### `0x140005AD0` `CALL 0x140002bbc`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005AD5:8)
CALL(ram[0x140002BBC]:8)
```

### `0x140005AD5` `MOV dword ptr [RAX],0xc`

```text
unique_D400:4 = COPY(0xC:4)
STORE(ram, RAX, unique_D400:4)
```

### `0x140005ADB` `XOR EAX,EAX`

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

### `0x140005ADD` `JMP 0x140005b20`

```text
BRANCH(ram[0x140005B20]:8)
```

### `0x140005ADF` `TEST RSI,RSI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RSI, RSI)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005AE2` `JZ 0x140005aee`

```text
CBRANCH(ram[0x140005AEE]:8, ZF)
```

### `0x140005AE4` `CALL 0x140005c50`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005AE9:8)
CALL(ram[0x140005C50]:8)
```

### `0x140005AE9` `MOV RDI,RAX`

```text
RDI = COPY(RAX)
```

### `0x140005AEC` `JMP 0x140005af0`

```text
BRANCH(ram[0x140005AF0]:8)
```

### `0x140005AEE` `XOR EDI,EDI`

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

### `0x140005AF0` `IMUL RBX,RBP`

```text
unique_92C00:16 = INT_SEXT(RBX)
unique_92D00:16 = INT_SEXT(RBP)
unique_92F00:16 = INT_MULT(unique_92C00:16, unique_92D00:16)
RBX = INT_MULT(RBX, RBP)
unique_93200:8 = SUBPIECE(unique_92F00:16, 0x8:4)
unique_5A200:16 = INT_SEXT(RBX)
CF = INT_NOTEQUAL(unique_5A200:16, unique_92F00:16)
OF = COPY(CF)
```

### `0x140005AF4` `MOV RCX,RSI`

```text
RCX = COPY(RSI)
```

### `0x140005AF7` `MOV RDX,RBX`

```text
RDX = COPY(RBX)
```

### `0x140005AFA` `CALL 0x140005ca0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005AFF:8)
CALL(ram[0x140005CA0]:8)
```

### `0x140005AFF` `MOV RSI,RAX`

```text
RSI = COPY(RAX)
```

### `0x140005B02` `TEST RAX,RAX`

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

### `0x140005B05` `JZ 0x140005b1d`

```text
CBRANCH(ram[0x140005B1D]:8, ZF)
```

### `0x140005B07` `CMP RDI,RBX`

```text
unique_7A900:8 = COPY(RBX)
CF = INT_LESS(RDI, unique_7A900:8)
OF = INT_SBORROW(RDI, unique_7A900:8)
unique_7AB00:8 = INT_SUB(RDI, unique_7A900:8)
SF = INT_SLESS(unique_7AB00:8, 0x0:8)
ZF = INT_EQUAL(unique_7AB00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_7AB00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005B0A` `JNC 0x140005b1d`

```text
unique_24D00:1 = BOOL_NEGATE(CF)
CBRANCH(ram[0x140005B1D]:8, unique_24D00:1)
```

### `0x140005B0C` `SUB RBX,RDI`

```text
CF = INT_LESS(RBX, RDI)
OF = INT_SBORROW(RBX, RDI)
RBX = INT_SUB(RBX, RDI)
SF = INT_SLESS(RBX, 0x0:8)
ZF = INT_EQUAL(RBX, 0x0:8)
unique_58300:8 = INT_AND(RBX, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005B0F` `LEA RCX,[RAX + RDI*0x1]`

```text
unique_9300:8 = INT_MULT(RDI, 0x1:8)
unique_9500:8 = INT_ADD(RAX, unique_9300:8)
RCX = COPY(unique_9500:8)
```

### `0x140005B13` `MOV R8,RBX`

```text
R8 = COPY(RBX)
```

### `0x140005B16` `XOR EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EDX = INT_XOR(EDX, EDX)
RDX = INT_ZEXT(EDX)
SF = INT_SLESS(EDX, 0x0:4)
ZF = INT_EQUAL(EDX, 0x0:4)
unique_58300:4 = INT_AND(EDX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140005B18` `CALL 0x140006aa0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140005B1D:8)
CALL(ram[0x140006AA0]:8)
```

### `0x140005B1D` `MOV RAX,RSI`

```text
RAX = COPY(RSI)
```

### `0x140005B20` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x140005B25` `MOV RBP,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x140005B2A` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140005B2F` `ADD RSP,0x20`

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

### `0x140005B33` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140005B34` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

</details>

## Types

| Usage | Type |
| --- | --- |
| Parameter `param_1`<br>Return type | `PdbVoidPointer` |
| Parameter `param_2`<br>Parameter `param_3` | [`uint8`](types/uint8.md) |

## Decompiled C

```c
#include "functions/FUN_140005AA0/FUN_140005AA0.h"
#include "types/builtins.h"
#include "functions/FUN_140002BBC/FUN_140002BBC.h"
#include "functions/FUN_140005C50/FUN_140005C50.h"
#include "functions/FUN_140005CA0/FUN_140005CA0.h"
#include "functions/FUN_140006AA0/FUN_140006AA0.h"


void_t* __cdecl _recalloc_base(void_t* param_1,uint8 param_2,uint8 param_3)

{
  int4* piVar1;
  uint8 uVar2;
  void_t* pvVar3;

  if ((param_2 == 0) || (param_3 <= 0xffffffffffffffe0 / param_2)) {
    if (param_1 == 0) {
      uVar2 = 0;
    }
    else {
      uVar2 = _msize_base(param_1);
    }
    pvVar3 = _realloc_base(param_1,param_2 * param_3);
    if ((pvVar3 != 0) && (uVar2 < param_2 * param_3)) {
      memset();
    }
  }
  else {
    piVar1 = _errno();
    *piVar1 = 0xc;
    pvVar3 = 0;
  }
  return pvVar3;
}
```
