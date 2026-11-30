# Function `snapshot::static_qsort` at `0x140001630`

## Function information

- **Entry address:** `0x140001630`
- **Name:** `snapshot::static_qsort`
- **Namespace:** `snapshot`
- **Signature:** `int4 __cdecl static_qsort(int4* param_1, uint4 param_2, uint4 param_3)`
- **Body ranges:** `0x140001630-0x1400016C5`
- **Body address count:** `150`
- **Function kind:** `ordinary`
- **Thunk:** `false`
- **No return:** `false`
- **Calling convention:** `__cdecl`

## Call relationships

- **Called functions:** `1`
- **Calling functions:** `1`

<details>
<summary>Show called and calling functions</summary>

### Functions called

- [qsort.md](qsort.md) — `qsort` at `0x1400022B0`

### Calling functions

- [fixture_entry.md](fixture_entry.md) — `fixture_entry` at `0x140001C30`

</details>

## Low p-code

- **Original instructions:** `49`
- **P-code instructions (operations):** `227`

<details>
<summary>Expand low p-code</summary>

### `0x140001630` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x140001635` `MOV qword ptr [RSP + 0x10],RSI`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000163A` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000163B` `SUB RSP,0x20`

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

### `0x14000163F` `MOV EDI,EDX`

```text
EDI = COPY(EDX)
RDI = INT_ZEXT(EDI)
```

### `0x140001641` `MOV ESI,R8D`

```text
ESI = COPY(R8D)
RSI = INT_ZEXT(ESI)
```

### `0x140001644` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x140001647` `TEST RCX,RCX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3500:8 = INT_AND(RCX, RCX)
SF = INT_SLESS(unique_D3500:8, 0x0:8)
ZF = INT_EQUAL(unique_D3500:8, 0x0:8)
unique_58300:8 = INT_AND(unique_D3500:8, 0xFF:8)
unique_58400:1 = POPCOUNT(unique_58300:8)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000164A` `JZ 0x1400016b1`

```text
CBRANCH(ram[0x1400016B1]:8, ZF)
```

### `0x14000164C` `TEST EDX,EDX`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EDX, EDX)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000164E` `JZ 0x1400016b1`

```text
CBRANCH(ram[0x1400016B1]:8, ZF)
```

### `0x140001650` `MOV EDX,EDI`

```text
EDX = COPY(EDI)
RDX = INT_ZEXT(EDX)
```

### `0x140001652` `LEA R9,[0x140001610]`

```text
R9 = COPY(0x140001610:8)
```

### `0x140001659` `MOV R8D,0x4`

```text
R8 = COPY(0x4:8)
```

### `0x14000165F` `CALL 0x1400022b0`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x140001664:8)
CALL(ram[0x1400022B0]:8)
```

### `0x140001664` `CMP EDI,0x5`

```text
unique_78B00:4 = COPY(EDI)
CF = INT_LESS(unique_78B00:4, 0x5:4)
OF = INT_SBORROW(unique_78B00:4, 0x5:4)
unique_78D00:4 = INT_SUB(unique_78B00:4, 0x5:4)
SF = INT_SLESS(unique_78D00:4, 0x0:4)
ZF = INT_EQUAL(unique_78D00:4, 0x0:4)
unique_58300:4 = INT_AND(unique_78D00:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001667` `JC 0x140001698`

```text
CBRANCH(ram[0x140001698]:8, CF)
```

### `0x140001669` `MOV EAX,dword ptr [RBX + 0x4]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x4:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000166C` `CMP dword ptr [RBX],EAX`

```text
unique_23D00:4 = LOAD(ram, RBX)
unique_79700:4 = COPY(unique_23D00:4)
CF = INT_LESS(unique_79700:4, EAX)
OF = INT_SBORROW(unique_79700:4, EAX)
unique_79900:4 = INT_SUB(unique_79700:4, EAX)
SF = INT_SLESS(unique_79900:4, 0x0:4)
ZF = INT_EQUAL(unique_79900:4, 0x0:4)
unique_58300:4 = INT_AND(unique_79900:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000166E` `JG 0x140001683`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x140001683]:8, unique_26300:1)
```

### `0x140001670` `MOV ECX,dword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x140001673` `CMP EAX,ECX`

```text
unique_7A300:4 = COPY(ECX)
CF = INT_LESS(EAX, unique_7A300:4)
OF = INT_SBORROW(EAX, unique_7A300:4)
unique_7A500:4 = INT_SUB(EAX, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001675` `JG 0x140001683`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x140001683]:8, unique_26300:1)
```

### `0x140001677` `MOV EAX,dword ptr [RBX + 0xc]`

```text
unique_8F00:8 = INT_ADD(RBX, 0xC:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000167A` `CMP ECX,EAX`

```text
unique_7A300:4 = COPY(EAX)
CF = INT_LESS(ECX, unique_7A300:4)
OF = INT_SBORROW(ECX, unique_7A300:4)
unique_7A500:4 = INT_SUB(ECX, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000167C` `JG 0x140001683`

```text
unique_26000:1 = BOOL_NEGATE(ZF)
unique_26100:1 = INT_EQUAL(OF, SF)
unique_26300:1 = BOOL_AND(unique_26000:1, unique_26100:1)
CBRANCH(ram[0x140001683]:8, unique_26300:1)
```

### `0x14000167E` `CMP EAX,dword ptr [RBX + 0x10]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_7A600:4 = COPY(unique_D400:4)
CF = INT_LESS(EAX, unique_7A600:4)
OF = INT_SBORROW(EAX, unique_7A600:4)
unique_7A800:4 = INT_SUB(EAX, unique_7A600:4)
SF = INT_SLESS(unique_7A800:4, 0x0:4)
ZF = INT_EQUAL(unique_7A800:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A800:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x140001681` `JLE 0x140001698`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x140001698]:8, unique_25F00:1)
```

### `0x140001683` `MOV EAX,0xfffffffe`

```text
RAX = COPY(0xFFFFFFFE:8)
```

### `0x140001688` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000168D` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x140001692` `ADD RSP,0x20`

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

### `0x140001696` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x140001697` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x140001698` `XOR EDX,EDX`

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

### `0x14000169A` `MOV EAX,ESI`

```text
EAX = COPY(ESI)
RAX = INT_ZEXT(EAX)
```

### `0x14000169C` `DIV EDI`

```text
unique_83200:8 = INT_ZEXT(EDI)
unique_83300:8 = INT_ZEXT(EDX)
unique_83400:8 = INT_LEFT(unique_83300:8, 0x20:4)
unique_83500:8 = INT_ZEXT(EAX)
unique_83700:8 = INT_OR(unique_83400:8, unique_83500:8)
unique_83900:8 = INT_DIV(unique_83700:8, unique_83200:8)
EAX = SUBPIECE(unique_83900:8, 0x0:4)
RAX = INT_ZEXT(EAX)
unique_83C00:8 = INT_REM(unique_83700:8, unique_83200:8)
EDX = SUBPIECE(unique_83C00:8, 0x0:4)
RDX = INT_ZEXT(EDX)
```

### `0x14000169E` `MOV EAX,dword ptr [RBX + RDX*0x4]`

```text
unique_9300:8 = INT_MULT(RDX, 0x4:8)
unique_9500:8 = INT_ADD(RBX, unique_9300:8)
unique_23D00:4 = LOAD(ram, unique_9500:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x1400016A1` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400016A6` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400016AB` `ADD RSP,0x20`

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

### `0x1400016AF` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400016B0` `RET`

```text
RIP = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RETURN(RIP)
```

### `0x1400016B1` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x1400016B6` `MOV EAX,0xffffffff`

```text
RAX = COPY(0xFFFFFFFF:8)
```

### `0x1400016BB` `MOV RSI,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x1400016C0` `ADD RSP,0x20`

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

### `0x1400016C4` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x1400016C5` `RET`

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
| Parameter `param_1` | `PdbSimplePointer_11` |
| Parameter `param_2`<br>Parameter `param_3` | [`uint4`](types/uint4.md) |

## Decompiled C

```c
#include "functions/FUN_140001630/FUN_140001630.h"
#include "types/builtins.h"
#include "functions/FUN_1400022B0/FUN_1400022B0.h"

namespace snapshot {

int4 __cdecl static_qsort(int4* param_1, uint4 param_2, uint4 param_3)

{
  if ((param_1 == 0) || (param_2 == 0)) {
    return -1;
  }
  qsort(param_1,(uint8)param_2,4,(PdbFunctionType_4219*)0x140001610);
  if ((param_2 < 5) ||
     ((((*param_1 <= param_1[1] && (param_1[1] <= param_1[2])) && (param_1[2] <= param_1[3])) &&
      (param_1[3] <= param_1[4])))) {
    return param_1[(uint8)param_3 % (uint8)param_2];
  }
  return -2;
}
} // namespace snapshot
```
