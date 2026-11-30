# Function `acrt::stdio::flush_nolock` at `0x14000BE9C`

## Function information

- **Entry address:** `0x14000BE9C`
- **Name:** `acrt::stdio::flush_nolock`
- **Namespace:** `acrt::stdio`
- **Signature:** `int4 __cdecl flush_nolock(::_iobuf* param_1, ::crt::cached_ptd_host_* param_2)`
- **Body ranges:** `0x14000BE9C-0x14000BF27`
- **Body address count:** `140`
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

- [_fileno.md](_fileno.md) — `_fileno` at `0x14000BA30`
- [_write_internal.md](_write_internal.md) — `_write_internal` at `0x14000CD38`

### Calling functions

- [_fflush_nolock.md](_fflush_nolock.md) — `_fflush_nolock` at `0x14000BF28`
- [_fclose_nolock_internal.md](_fclose_nolock_internal.md) — `_fclose_nolock_internal` at `0x14000C2AC`

</details>

## Low p-code

- **Original instructions:** `47`
- **P-code instructions (operations):** `268`

<details>
<summary>Expand low p-code</summary>

### `0x14000BE9C` `MOV qword ptr [RSP + 0x8],RBX`

```text
unique_9D00:8 = INT_ADD(0x8:8, RSP)
unique_D500:8 = COPY(RBX)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BEA1` `MOV qword ptr [RSP + 0x10],RBP`

```text
unique_9D00:8 = INT_ADD(0x10:8, RSP)
unique_D500:8 = COPY(RBP)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BEA6` `MOV qword ptr [RSP + 0x18],RSI`

```text
unique_9D00:8 = INT_ADD(0x18:8, RSP)
unique_D500:8 = COPY(RSI)
STORE(ram, unique_9D00:8, unique_D500:8)
```

### `0x14000BEAB` `PUSH RDI`

```text
unique_4F900:8 = COPY(RDI)
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, unique_4F900:8)
```

### `0x14000BEAC` `SUB RSP,0x20`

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

### `0x14000BEB0` `MOV RBX,RCX`

```text
RBX = COPY(RCX)
```

### `0x14000BEB3` `MOV RBP,RDX`

```text
RBP = COPY(RDX)
```

### `0x14000BEB6` `MOV ECX,dword ptr [RCX + 0x14]`

```text
unique_8F00:8 = INT_ADD(RCX, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
ECX = COPY(unique_23D00:4)
RCX = INT_ZEXT(ECX)
```

### `0x14000BEB9` `MOV EAX,ECX`

```text
EAX = COPY(ECX)
RAX = INT_ZEXT(EAX)
```

### `0x14000BEBB` `AND AL,0x3`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
AL = INT_AND(AL, 0x3:1)
SF = INT_SLESS(AL, 0x0:1)
ZF = INT_EQUAL(AL, 0x0:1)
unique_58300:1 = INT_AND(AL, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BEBD` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000BEBE` `CMP AL,0x2`

```text
CF = INT_LESS(AL, 0x2:1)
OF = INT_SBORROW(AL, 0x2:1)
unique_77500:1 = INT_SUB(AL, 0x2:1)
SF = INT_SLESS(unique_77500:1, 0x0:1)
ZF = INT_EQUAL(unique_77500:1, 0x0:1)
unique_58300:1 = INT_AND(unique_77500:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BEC0` `JNZ 0x14000bf11`

```text
unique_24F00:1 = BOOL_NEGATE(ZF)
CBRANCH(ram[0x14000BF11]:8, unique_24F00:1)
```

### `0x14000BEC2` `TEST CL,0xc0`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D2700:1 = INT_AND(CL, 0xC0:1)
SF = INT_SLESS(unique_D2700:1, 0x0:1)
ZF = INT_EQUAL(unique_D2700:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D2700:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BEC5` `JZ 0x14000bf11`

```text
CBRANCH(ram[0x14000BF11]:8, ZF)
```

### `0x14000BEC7` `MOV EDI,dword ptr [RBX]`

```text
unique_23D00:4 = LOAD(ram, RBX)
EDI = COPY(unique_23D00:4)
RDI = INT_ZEXT(EDI)
```

### `0x14000BEC9` `SUB EDI,dword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
CF = INT_LESS(EDI, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
OF = INT_SBORROW(EDI, unique_23D00:4)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EDI = INT_SUB(EDI, unique_23D00:4)
RDI = INT_ZEXT(EDI)
SF = INT_SLESS(EDI, 0x0:4)
ZF = INT_EQUAL(EDI, 0x0:4)
unique_58300:4 = INT_AND(EDI, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BECC` `AND dword ptr [RBX + 0x10],0x0`

```text
unique_8F00:8 = INT_ADD(RBX, 0x10:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0x0:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BED0` `MOV RSI,qword ptr [RBX + 0x8]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x8:8)
unique_23E00:8 = LOAD(ram, unique_8F00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000BED4` `MOV qword ptr [RBX],RSI`

```text
unique_D500:8 = COPY(RSI)
STORE(ram, RBX, unique_D500:8)
```

### `0x14000BED7` `TEST EDI,EDI`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D3300:4 = INT_AND(EDI, EDI)
SF = INT_SLESS(unique_D3300:4, 0x0:4)
ZF = INT_EQUAL(unique_D3300:4, 0x0:4)
unique_58300:4 = INT_AND(unique_D3300:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BED9` `JLE 0x14000bf11`

```text
unique_25D00:1 = INT_NOTEQUAL(OF, SF)
unique_25F00:1 = BOOL_OR(ZF, unique_25D00:1)
CBRANCH(ram[0x14000BF11]:8, unique_25F00:1)
```

### `0x14000BEDB` `MOV RCX,RBX`

```text
RCX = COPY(RBX)
```

### `0x14000BEDE` `CALL 0x14000ba30`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BEE3:8)
CALL(ram[0x14000BA30]:8)
```

### `0x14000BEE3` `MOV R9,RBP`

```text
R9 = COPY(RBP)
```

### `0x14000BEE6` `MOV R8D,EDI`

```text
R8D = COPY(EDI)
R8 = INT_ZEXT(R8D)
```

### `0x14000BEE9` `MOV RDX,RSI`

```text
RDX = COPY(RSI)
```

### `0x14000BEEC` `MOV ECX,EAX`

```text
ECX = COPY(EAX)
RCX = INT_ZEXT(ECX)
```

### `0x14000BEEE` `CALL 0x14000cd38`

```text
RSP = INT_SUB(RSP, 0x8:8)
STORE(ram, RSP, 0x14000BEF3:8)
CALL(ram[0x14000CD38]:8)
```

### `0x14000BEF3` `CMP EDI,EAX`

```text
unique_7A300:4 = COPY(EAX)
CF = INT_LESS(EDI, unique_7A300:4)
OF = INT_SBORROW(EDI, unique_7A300:4)
unique_7A500:4 = INT_SUB(EDI, unique_7A300:4)
SF = INT_SLESS(unique_7A500:4, 0x0:4)
ZF = INT_EQUAL(unique_7A500:4, 0x0:4)
unique_58300:4 = INT_AND(unique_7A500:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BEF5` `JZ 0x14000bf01`

```text
CBRANCH(ram[0x14000BF01]:8, ZF)
```

### `0x14000BEF7` `OR.LOCK dword ptr [RBX + 0x14],0x10`

```text
CALLOTHER(0x11:4)
unique_8F00:8 = INT_ADD(RBX, 0x14:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_OR(unique_D400:4, 0x10:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
CALLOTHER(0x12:4)
```

### `0x14000BEFC` `OR EAX,0xffffffff`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
EAX = INT_OR(EAX, 0xFFFFFFFF:4)
RAX = INT_ZEXT(EAX)
SF = INT_SLESS(EAX, 0x0:4)
ZF = INT_EQUAL(EAX, 0x0:4)
unique_58300:4 = INT_AND(EAX, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BEFF` `JMP 0x14000bf13`

```text
BRANCH(ram[0x14000BF13]:8)
```

### `0x14000BF01` `MOV EAX,dword ptr [RBX + 0x14]`

```text
unique_8F00:8 = INT_ADD(RBX, 0x14:8)
unique_23D00:4 = LOAD(ram, unique_8F00:8)
EAX = COPY(unique_23D00:4)
RAX = INT_ZEXT(EAX)
```

### `0x14000BF04` `NOP`

```text
<instruction has no p-code operations>
```

### `0x14000BF05` `SHR EAX,0x2`

```text
unique_CEC00:4 = INT_AND(0x2:4, 0x1F:4)
unique_CED00:4 = COPY(EAX)
EAX = INT_RIGHT(EAX, unique_CEC00:4)
RAX = INT_ZEXT(EAX)
unique_5BE00:1 = INT_EQUAL(unique_CEC00:4, 0x0:4)
unique_5BF00:4 = INT_SUB(unique_CEC00:4, 0x1:4)
unique_5C000:4 = INT_RIGHT(unique_CED00:4, unique_5BF00:4)
unique_5C100:4 = INT_AND(unique_5C000:4, 0x1:4)
unique_5C200:1 = INT_NOTEQUAL(unique_5C100:4, 0x0:4)
unique_0:1 = COPY(unique_5BE00:1)
unique_100:1 = INT_MULT(unique_0:1, CF)
unique_200:1 = BOOL_NEGATE(unique_5BE00:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C200:1)
CF = INT_OR(unique_100:1, unique_400:1)
unique_5C300:1 = INT_EQUAL(unique_CEC00:4, 0x1:4)
unique_5C400:1 = INT_SLESS(unique_CED00:4, 0x0:4)
unique_0:1 = COPY(unique_5C300:1)
unique_100:1 = INT_MULT(unique_0:1, 0x0:1)
unique_200:1 = BOOL_NEGATE(unique_5C300:1)
unique_300:1 = COPY(unique_200:1)
unique_400:1 = INT_MULT(unique_300:1, unique_5C400:1)
OF = INT_OR(unique_100:1, unique_400:1)
unique_58800:1 = INT_NOTEQUAL(unique_CEC00:4, 0x0:4)
unique_58A00:1 = INT_SLESS(EAX, 0x0:4)
unique_58B00:1 = BOOL_NEGATE(unique_58800:1)
unique_58C00:1 = INT_AND(unique_58B00:1, SF)
unique_58D00:1 = INT_AND(unique_58800:1, unique_58A00:1)
SF = INT_OR(unique_58C00:1, unique_58D00:1)
unique_59000:1 = INT_EQUAL(EAX, 0x0:4)
unique_59100:1 = BOOL_NEGATE(unique_58800:1)
unique_59200:1 = INT_AND(unique_59100:1, ZF)
unique_59300:1 = INT_AND(unique_58800:1, unique_59000:1)
ZF = INT_OR(unique_59200:1, unique_59300:1)
unique_59500:4 = INT_AND(EAX, 0xFF:4)
unique_59600:1 = POPCOUNT(unique_59500:4)
unique_59700:1 = INT_AND(unique_59600:1, 0x1:1)
unique_59900:1 = INT_EQUAL(unique_59700:1, 0x0:1)
unique_59A00:1 = BOOL_NEGATE(unique_58800:1)
unique_59B00:1 = INT_AND(unique_59A00:1, PF)
unique_59C00:1 = INT_AND(unique_58800:1, unique_59900:1)
PF = INT_OR(unique_59B00:1, unique_59C00:1)
```

### `0x14000BF08` `TEST AL,0x1`

```text
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D1F00:1 = INT_AND(AL, 0x1:1)
SF = INT_SLESS(unique_D1F00:1, 0x0:1)
ZF = INT_EQUAL(unique_D1F00:1, 0x0:1)
unique_58300:1 = INT_AND(unique_D1F00:1, 0xFF:1)
unique_58400:1 = POPCOUNT(unique_58300:1)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
```

### `0x14000BF0A` `JZ 0x14000bf11`

```text
CBRANCH(ram[0x14000BF11]:8, ZF)
```

### `0x14000BF0C` `AND.LOCK dword ptr [RBX + 0x14],0xfffffffd`

```text
CALLOTHER(0x11:4)
unique_8F00:8 = INT_ADD(RBX, 0x14:8)
CF = COPY(0x0:1)
OF = COPY(0x0:1)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_D400:4 = INT_AND(unique_D400:4, 0xFFFFFFFD:4)
STORE(ram, unique_8F00:8, unique_D400:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
SF = INT_SLESS(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
ZF = INT_EQUAL(unique_D400:4, 0x0:4)
unique_D400:4 = LOAD(ram, unique_8F00:8)
unique_58300:4 = INT_AND(unique_D400:4, 0xFF:4)
unique_58400:1 = POPCOUNT(unique_58300:4)
unique_58500:1 = INT_AND(unique_58400:1, 0x1:1)
PF = INT_EQUAL(unique_58500:1, 0x0:1)
CALLOTHER(0x12:4)
```

### `0x14000BF11` `XOR EAX,EAX`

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

### `0x14000BF13` `MOV RBX,qword ptr [RSP + 0x30]`

```text
unique_9D00:8 = INT_ADD(0x30:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBX = COPY(unique_23E00:8)
```

### `0x14000BF18` `MOV RBP,qword ptr [RSP + 0x38]`

```text
unique_9D00:8 = INT_ADD(0x38:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RBP = COPY(unique_23E00:8)
```

### `0x14000BF1D` `MOV RSI,qword ptr [RSP + 0x40]`

```text
unique_9D00:8 = INT_ADD(0x40:8, RSP)
unique_23E00:8 = LOAD(ram, unique_9D00:8)
RSI = COPY(unique_23E00:8)
```

### `0x14000BF22` `ADD RSP,0x20`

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

### `0x14000BF26` `POP RDI`

```text
unique_A7200:8 = COPY(0x0:8)
unique_A7200:8 = LOAD(ram, RSP)
RSP = INT_ADD(RSP, 0x8:8)
RDI = COPY(unique_A7200:8)
```

### `0x14000BF27` `RET`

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
| Parameter `param_1` | `PdbFunctionType_11068` |
| Parameter `param_2` | `PdbFunctionType_4266` |

## Decompiled C

```c
#include "functions/FUN_14000BE9C/FUN_14000BE9C.h"
#include "types/builtins.h"
#include "types/pdb/_global/_global.h"
#include "types/pdb/crt/crt.h"
#include "functions/FUN_14000BA30/FUN_14000BA30.h"
#include "functions/FUN_14000CD38/FUN_14000CD38.h"

namespace acrt {
namespace stdio {

int4 __cdecl flush_nolock(::_iobuf* param_1, ::crt::cached_ptd_host_* param_2)

{
  int4 iVar1;
  uint4 uVar2;
  uint4 uVar3;
  uint4 *puVar4;
  void_t* pvVar5;

  uVar3 = *(uint4 *)((int8)&param_1[2]._Placeholder + 4);
  if ((((uint1)uVar3 & 3) == 2) && ((uVar3 & 0xc0) != 0)) {
    uVar3 = *(int4 *)&param_1->_Placeholder - *(int4 *)&param_1[1]._Placeholder;
    *(undefined4 *)&param_1[2]._Placeholder = 0;
    pvVar5 = param_1[1]._Placeholder;
    param_1->_Placeholder = pvVar5;
    if (0 < (int4)uVar3) {
      iVar1 = _fileno(param_1);
      uVar2 = _write_internal(iVar1,pvVar5,uVar3,param_2);
      if (uVar3 != uVar2) {
        LOCK();
        puVar4 = (uint4 *)((int8)&param_1[2]._Placeholder + 4);
        *puVar4 = *puVar4 | 0x10;
        UNLOCK();
        return -1;
      }
      if ((*(uint4 *)((int8)&param_1[2]._Placeholder + 4) >> 2 & 1) != 0) {
        LOCK();
        puVar4 = (uint4 *)((int8)&param_1[2]._Placeholder + 4);
        *puVar4 = *puVar4 & 0xfffffffd;
        UNLOCK();
      }
    }
  }
  return 0;
}
} // namespace stdio
} // namespace acrt
```
