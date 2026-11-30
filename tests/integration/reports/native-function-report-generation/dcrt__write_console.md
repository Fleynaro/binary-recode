# Function `dcrt::write_console` at `0x14000D5DC`

## Function information

- **Entry address:** `0x14000D5DC`
- **Name:** `dcrt::write_console`
- **Namespace:** `dcrt`
- **Signature:** `int4 __cdecl write_console(void_t* param_1, uint4 param_2, uint4* param_3)`
- **Body ranges:** `0x14000D5DC-0x14000D699`
- **Body address count:** `190`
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

- **Original instructions:** `48`
- **P-code instructions (operations):** `201`

<details>
<summary>Expand low p-code</summary>

### `0x14000D5DC` `MOV RAX,RSP`

```text
RAX = COPY(RSP)
```

### `0x14000D5DF` `MOV qword ptr [RAX + 0x8],RBX`

```text
unique_8F00:8 = INT_ADD(RAX, 0x8:8)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D5E3` `MOV qword ptr [RAX + 0x10],RBP`

```text
unique_8F00:8 = INT_ADD(RAX, 0x10:8)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D5E7` `MOV qword ptr [RAX + 0x18],RSI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x18:8)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_8F00:8, unique_D500:8)
```

### `0x14000D5EB` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000D5EC` `SUB RSP,0x40`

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

### `0x14000D5F0` `AND qword ptr [RAX + -0x28],0x0`

```text
unique_8F00:8 = INT_ADD(RAX, 0xFFFFFFFFFFFFFFD8:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_8F00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_8F00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D5F5` `MOV RDI,R8`

```text
RDI = COPY(R8)
```

### `0x14000D5F8` `MOV R9,R8`

```text
R9 = COPY(R8)
```

### `0x14000D5FB` `MOV ESI,EDX`

```text
ESI = COPY(EDX)
RSI = INT_ZEXT(ESI)
```

### `0x14000D5FD` `MOV R8D,EDX`

```text
R8D = COPY(EDX)
R8 = INT_ZEXT(R8D)
```

### `0x14000D600` `MOV RBP,RCX`

```text
RBP = COPY(RCX)
```

### `0x14000D603` `MOV RDX,RCX`

```text
RDX = COPY(RCX)
```

### `0x14000D606` `MOV RCX,qword ptr [0x140019a20]`

```text
RCX = COPY(ram[0x140019A20]:8)
```

### `0x14000D60D` `CALL qword ptr [0x14000e1c8]`

```text
unique_75000:8 = COPY(ram[0x14000E1C8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D613:8)
CALLIND(unique_75000:8)
```

### `0x14000D613` `MOV EBX,EAX`

```text
EBX = COPY(EAX)
RBX = INT_ZEXT(EBX)
```

### `0x14000D615` `TEST EAX,EAX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EAX, EAX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D617` `JNZ 0x14000d683`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D683]:8, unique_24F00:1)
```

### `0x14000D619` `CALL qword ptr [0x14000e068]`

```text
unique_75000:8 = COPY(ram[0x14000E068]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D61F:8)
CALLIND(unique_75000:8)
```

### `0x14000D61F` `CMP EAX,0x6`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x6:4)
OF = INT_SBORROW(unique_78B00:4, 0x6:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x6:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D622` `JNZ 0x14000d683`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000D683]:8, unique_24F00:1)
```

### `0x14000D624` `MOV RCX,qword ptr [0x140019a20]`

```text
RCX = COPY(ram[0x140019A20]:8)
```

### `0x14000D62B` `CMP RCX,-0x3`

```text
unique_78E00:8 = COPY(RCX)
CF = INT_LESS(unique_78E00:8, 0xFFFFFFFFFFFFFFFD:8)
OF = INT_SBORROW(unique_78E00:8, 0xFFFFFFFFFFFFFFFD:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0xFFFFFFFFFFFFFFFD:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D62F` `JA 0x14000d637`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000D637]:8, unique_25400:1)
```

### `0x14000D631` `CALL qword ptr [0x14000e1c0]`

```text
unique_75000:8 = COPY(ram[0x14000E1C0]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D637:8)
CALLIND(unique_75000:8)
```

### `0x14000D637` `AND qword ptr [RSP + 0x30],0x0`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D63D` `LEA RCX,[0x1400158f0]`

```text
RCX = COPY(0x1400158F0:8)
```

### `0x14000D644` `AND dword ptr [RSP + 0x28],0x0`

```text
unique_9D00:8 = INT_ADD(0x28:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_9D00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_9D00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D649` `MOV R8D,0x3`

```text
R8 = COPY(0x3:8)
```

### `0x14000D64F` `XOR R9D,R9D`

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

### `0x14000D652` `MOV dword ptr [RSP + 0x20],R8D`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
unique_D400:4 = COPY(R8D)
STORE(ram, unique_9D00:8, unique_D400:4)
```

### `0x14000D657` `MOV EDX,0x40000000`

```text
RDX = COPY(0x40000000:8)
```

### `0x14000D65C` `CALL qword ptr [0x14000e030]`

```text
unique_75000:8 = COPY(ram[0x14000E030]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D662:8)
CALLIND(unique_75000:8)
```

### `0x14000D662` `AND qword ptr [RSP + 0x20],0x0`

```text
unique_9D00:8 = INT_ADD(0x20:8, RSP)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_D500:8 = INT_AND(unique_D500:8, 0x0:8)
STORE(ram, unique_9D00:8, unique_D500:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
SF = INT_SLESS(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
ZF = INT_EQUAL(unique_D500:8, 0x0:8)
unique_D500:8 = LOAD(ram, unique_9D00:8)
unique_58300:8 = INT_AND(unique_D500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000D668` `MOV R9,RDI`

```text
R9 = COPY(RDI)
```

### `0x14000D66B` `MOV RCX,RAX`

```text
RCX = COPY(RAX)
```

### `0x14000D66E` `MOV qword ptr [0x140019a20],RAX`

```text
ram[0x140019A20]:8 = COPY(RAX)
```

### `0x14000D675` `MOV R8D,ESI`

```text
R8D = COPY(ESI)
R8 = INT_ZEXT(R8D)
```

### `0x14000D678` `MOV RDX,RBP`

```text
RDX = COPY(RBP)
```

### `0x14000D67B` `CALL qword ptr [0x14000e1c8]`

```text
unique_75000:8 = COPY(ram[0x14000E1C8]:8)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000D681:8)
CALLIND(unique_75000:8)
```

### `0x14000D681` `MOV EBX,EAX`

```text
EBX = COPY(EAX)
RBX = INT_ZEXT(EBX)
```

### `0x14000D683` `MOV RBP,qword ptr [RSP + 0x58]`

```text
unique_9D00:8 = INT_ADD(0x58:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000D688` `MOV EAX,EBX`

```text
EAX = COPY(EBX)
RAX = INT_ZEXT(EAX)
```

### `0x14000D68A` `MOV RBX,qword ptr [RSP + 0x50]`

```text
unique_9D00:8 = INT_ADD(0x50:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000D68F` `MOV RSI,qword ptr [RSP + 0x60]`

```text
unique_9D00:8 = INT_ADD(0x60:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000D694` `ADD RSP,0x40`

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

### `0x14000D698` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000D699` `RET`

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
| Parameter `param_1` | `PdbFunctionType_4216` |
| Parameter `param_3` | `PdbSimplePointer_5` |
| Parameter `param_2` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_14000D5DC/FUN_14000D5DC.h"
#include "types/builtins.h"
#include "globals/data/dcrt/default.h"

namespace dcrt {

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int4 __cdecl write_console(void_t* param_1, uint4 param_2, uint4* param_3)

{
  int4 iVar1;
  int4 iVar2;

  iVar1 = __imp_WriteConsoleW(lowio_console_output_handle,param_1,param_2,param_3,0);
  if ((iVar1 == 0) && (iVar2 = __imp_GetLastError(), iVar2 == 6)) {
    if (lowio_console_output_handle < (void_t*)0xfffffffffffffffe) {
      __imp_CloseHandle(lowio_console_output_handle);
    }
    lowio_console_output_handle = (void_t*)__imp_CreateFileW(L"CONOUT$",0x40000000,3,0,3,0,0);
    iVar1 = __imp_WriteConsoleW(lowio_console_output_handle,param_1,param_2,param_3,0);
  }
  return iVar1;
}
} // namespace dcrt
```
