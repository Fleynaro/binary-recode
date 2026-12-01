# Function `ExFilterRethrow` at `0x14000A22C`

## Function information

- **Entry address:** `0x14000A22C`
- **Name:** `ExFilterRethrow`
- **Namespace:** `Global`
- **Signature:** `int4 __cdecl ExFilterRethrow(::_EXCEPTION_POINTERS* param_1, ::EHExceptionRecord_* param_2, int4* param_3)`
- **Body ranges:** `0x14000A22C-0x14000A2B1`
- **Body address count:** `134`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `2`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [vcrt__getptd.md](vcrt__getptd.md) — `getptd` at `0x140007938`

### Calling functions

- [ExFilterRethrowFH4.md](ExFilterRethrowFH4.md) — `ExFilterRethrowFH4` at `0x14000A2B4`
- [__FrameHandler3__CxxCallCatchBlock____l1__filt0.md](__FrameHandler3__CxxCallCatchBlock____l1__filt0.md) — `filt0` at `0x14000DBF2`

</details>

## Low p-code

- **Original instructions:** `42`
- **P-code instructions (operations):** `222`

<details>
<summary>Expand low p-code</summary>

### `0x14000A22C` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000A231` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000A232` `SUB RSP,0x20`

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

### `0x14000A236` `MOV R9,qword ptr [RCX]`

```text
unique_23E00:8 = LOAD(ram, RCX)
R9 = COPY(unique_23E00:8)
```

### `0x14000A239` `MOV RBX,R8`

```text
RBX = COPY(R8)
```

### `0x14000A23C` `AND dword ptr [R8],0x0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, R8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, R8, unique_D400:4)
unique_D400:4 = LOAD(ram, R8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, R8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, R8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A240` `MOV R8D,0xe06d7363`

```text
R8 = COPY(0xE06D7363:8)
```

### `0x14000A246` `CMP dword ptr [R9],R8D`

```text
unique_23D00:4 = LOAD(ram, R9)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, R8D)
OF = INT_SBORROW(unique_79700:4, R8D)
unique_79900:4 = INT_SUB(unique_79700:4, R8D)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A249` `JNZ 0x14000a2a5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A2A5]:8, unique_24F00:1)
```

### `0x14000A24B` `CMP dword ptr [R9 + 0x18],0x4`

```text
unique_8F00:8 = INT_ADD(R9, 0x18:8)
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

### `0x14000A250` `MOV EDI,0x1`

```text
RDI = COPY(0x1:8)
```

### `0x14000A255` `MOV R10D,0x19930520`

```text
R10 = COPY(0x19930520:8)
```

### `0x14000A25B` `JNZ 0x14000a278`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A278]:8, unique_24F00:1)
```

### `0x14000A25D` `MOV EAX,dword ptr [R9 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R9, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000A261` `SUB EAX,R10D`

```text
CF = INT_LESS(EAX, R10D)
OF = INT_SBORROW(EAX, R10D)
EAX = INT_SUB(EAX, R10D)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A264` `CMP EAX,0x2`

```text
unique_78B00:4 = COPY(EAX)
CF = INT_LESS(unique_78B00:4, 0x2:4)
OF = INT_SBORROW(unique_78B00:4, 0x2:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x2:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A267` `JA 0x14000a278`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000A278]:8, unique_25400:1)
```

### `0x14000A269` `MOV RAX,qword ptr [RDX + 0x28]`

```text
unique_8F00:8 = INT_ADD(RDX, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RAX = COPY(unique_23E00:8)
```

### `0x14000A26D` `CMP qword ptr [R9 + 0x28],RAX`

```text
unique_8F00:8 = INT_ADD(R9, 0x28:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_79A00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_79A00:8, RAX)
OF = INT_SBORROW(unique_79A00:8, RAX)
unique_79C00:8 = INT_SUB(unique_79A00:8, RAX)
SF = INT_SLESS(unique_79C00:8, 0x0:8)
ZF = INT_EQUAL(unique_79C00:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79C00:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A271` `MOV ECX,dword ptr [RBX]`

```text
unique_23D00:4 = LOAD(ram, RBX)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000A273` `CMOVZ ECX,EDI`

```text
unique_77000:4 = COPY(EDI)
RCX = INT_ZEXT(ECX)
unique_77100:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A276]:8, unique_77100:1)
ECX = COPY(unique_77000:4)
```

### `0x14000A276` `MOV dword ptr [RBX],ECX`

```text
unique_D400:4 = COPY(ECX)
STORE(ram, RBX, unique_D400:4)
```

### `0x14000A278` `CMP dword ptr [R9],R8D`

```text
unique_23D00:4 = LOAD(ram, R9)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, R8D)
OF = INT_SBORROW(unique_79700:4, R8D)
unique_79900:4 = INT_SUB(unique_79700:4, R8D)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A27B` `JNZ 0x14000a2a5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A2A5]:8, unique_24F00:1)
```

### `0x14000A27D` `CMP dword ptr [R9 + 0x18],0x4`

```text
unique_8F00:8 = INT_ADD(R9, 0x18:8)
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

### `0x14000A282` `JNZ 0x14000a2a5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A2A5]:8, unique_24F00:1)
```

### `0x14000A284` `MOV ECX,dword ptr [R9 + 0x20]`

```text
unique_8F00:8 = INT_ADD(R9, 0x20:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000A288` `SUB ECX,R10D`

```text
CF = INT_LESS(ECX, R10D)
OF = INT_SBORROW(ECX, R10D)
ECX = INT_SUB(ECX, R10D)
RCX = INT_ZEXT(ECX)
SF = INT_SLESS(ECX, 0x0:4)
ZF = INT_EQUAL(ECX, 0x0:4)
unique_58300:4 = INT_AND(ECX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A28B` `CMP ECX,0x2`

```text
unique_78B00:4 = COPY(ECX)
CF = INT_LESS(unique_78B00:4, 0x2:4)
OF = INT_SBORROW(unique_78B00:4, 0x2:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x2:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A28E` `JA 0x14000a2a5`

```text
unique_25200:1 = BOOL_OR(CF, ZF)
unique_25400:1 = BOOL_NEGATE(unique_25200:1)
CBRANCH(ram[0x14000A2A5]:8, unique_25400:1)
```

### `0x14000A290` `CMP qword ptr [R9 + 0x30],0x0`

```text
unique_8F00:8 = INT_ADD(R9, 0x30:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
unique_78E00:8 = COPY(unique_23E00:8)
CF = INT_LESS(unique_78E00:8, 0x0:8)
OF = INT_SBORROW(unique_78E00:8, 0x0:8)
unique_79000:8 = INT_SUB(unique_78E00:8, 0x0:8)
SF = INT_SLESS(unique_79000:8, 0x0:8)
ZF = INT_EQUAL(unique_79000:8, 0x0:8)
unique_58300:8 = INT_AND(unique_79000:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000A295` `JNZ 0x14000a2a5`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000A2A5]:8, unique_24F00:1)
```

### `0x14000A297` `CALL 0x140007938`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000A29C:8)
CALL(ram[0x140007938]:8)
```

### `0x14000A29C` `MOV dword ptr [RAX + 0x40],EDI`

```text
unique_8F00:8 = INT_ADD(RAX, 0x40:8)
unique_D400:4 = COPY(EDI)
STORE(ram, unique_8F00:8, unique_D400:4)
```

### `0x14000A29F` `MOV EAX,EDI`

```text
EAX = COPY(EDI)
RAX = INT_ZEXT(EAX)
```

### `0x14000A2A1` `MOV dword ptr [RBX],EDI`

```text
unique_D400:4 = COPY(EDI)
STORE(ram, RBX, unique_D400:4)
```

### `0x14000A2A3` `JMP 0x14000a2a7`

```text
BRANCH(ram[0x14000A2A7]:8)
```

### `0x14000A2A5` `XOR EAX,EAX`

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

### `0x14000A2A7` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000A2AC` `ADD RSP,0x20`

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

### `0x14000A2B0` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000A2B1` `RET`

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
| Parameter `param_1` | `PdbFunctionType_4339` |
| Parameter `param_2` | `PdbFunctionType_7579` |
| Parameter `param_3` | `PdbSimplePointer_11` |

## Decompiled C

```c
#include "functions/FUN_14000A22C/FUN_14000A22C.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/vcrt/vcrt.h"
#include "functions/FUN_140007938/FUN_140007938.h"


int4 __cdecl ExFilterRethrow(::_EXCEPTION_POINTERS* param_1, ::EHExceptionRecord_* param_2, int4* param_3)

{
  vcrt::ptd* pvVar1;
  int4 iVar2;
  _EXCEPTION_RECORD* p_Var3;

  p_Var3 = param_1->ExceptionRecord;
  *param_3 = 0;
  if (p_Var3->ExceptionCode == 0xe06d7363) {
    if ((p_Var3->NumberParameters == 4) && ((int4)p_Var3->ExceptionInformation[0] + 0xe66cfae0U < 3)
       ) {
      iVar2 = *param_3;
      if ((void_t*)p_Var3->ExceptionInformation[1] == (param_2->params).pExceptionObject) {
        iVar2 = 1;
      }
      *param_3 = iVar2;
    }
    if ((((p_Var3->ExceptionCode == 0xe06d7363) && (p_Var3->NumberParameters == 4)) &&
        ((int4)p_Var3->ExceptionInformation[0] + 0xe66cfae0U < 3)) &&
       (p_Var3->ExceptionInformation[2] == 0)) {
      pvVar1 = vcrt::getptd();
      pvVar1->_cxxReThrow = 1;
      *param_3 = 1;
      return 1;
    }
  }
  return 0;
}
```
